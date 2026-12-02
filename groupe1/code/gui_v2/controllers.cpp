#ifndef CONTROLLERS_CPP
#define CONTROLLERS_CPP

#include <SFML/Graphics.hpp>
#include <fstream>
#include <sstream>
#include <string>
#include "../gui/buttons.cpp"
#include "ui.cpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <tlhelp32.h>
#endif

// V3 : 1 joueur (les 2 Joy-Con réunis en une manette) ou 2 joueurs (un Joy-Con chacun).
// Les Joy-Con passent par le programme BetterJoy. C'est lui qui les réunit ou non,
// selon une ligne de son fichier de réglages :
//     <add key="DoNotRejoinJoycons" value="none" />        -> réunis (1 joueur)
//     <add key="DoNotRejoinJoycons" value="horizontal" />  -> séparés, à l'horizontale (2 joueurs)
// Pour changer, on ferme BetterJoy, on change cette valeur, puis on le relance.

// Dossier de BetterJoy : à changer sur un autre PC.
const char* const BETTERJOY_FOLDER = "C:\\Users\\rapha\\Documents\\BetterJoy";

class BetterJoy {
public:
    static std::string configPath() {
        return std::string(BETTERJOY_FOLDER) + "\\BetterJoy.dll.config";
    }

    static std::string exePath() {
        return std::string(BETTERJOY_FOLDER) + "\\BetterJoy.exe";
    }

    // BetterJoy est-il installé à cet endroit ?
    static bool exists() {
        return std::ifstream(configPath()).good() && std::ifstream(exePath()).good();
    }

    // true si les Joy-Con sont séparés (mode 2 joueurs), d'après le fichier de réglages.
    static bool isSeparated() {
        return readValue() == "horizontal";
    }

    // Passe en 1 joueur (separated = false) ou en 2 joueurs (true).
    // Renvoie false si BetterJoy est introuvable ou si le réglage n'a pas pu être écrit.
    static bool setSeparated(bool separated) {
        if (!exists())
            return false;
        stop();
        if (!writeValue(separated ? "horizontal" : "none"))
            return false;
        return start();
    }

private:
    // Le texte entre guillemets après « key="DoNotRejoinJoycons" value=" » dans le fichier.
    static std::string readValue() {
        std::ifstream file(configPath());
        std::stringstream all;
        all << file.rdbuf();
        std::string text = all.str();
        const std::string mark = "key=\"DoNotRejoinJoycons\" value=\"";
        size_t at = text.find(mark);
        if (at == std::string::npos)
            return "";
        at += mark.size();
        return text.substr(at, text.find('"', at) - at);
    }

    // Remplace seulement cette valeur ; le reste du fichier ne change pas.
    static bool writeValue(const std::string& value) {
        std::ifstream in(configPath(), std::ios::binary);
        std::stringstream all;
        all << in.rdbuf();
        in.close();
        std::string text = all.str();
        const std::string mark = "key=\"DoNotRejoinJoycons\" value=\"";
        size_t at = text.find(mark);
        if (at == std::string::npos)
            return false;
        at += mark.size();
        size_t end = text.find('"', at);
        text.replace(at, end - at, value);
        std::ofstream out(configPath(), std::ios::binary);
        out << text;
        return out.good();
    }

#ifdef _WIN32
    // Ferme BetterJoy s'il est ouvert.
    static void stop() {
        // CreateToolhelp32Snapshot : une "photo" de la liste des programmes qui tournent
        HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (list == INVALID_HANDLE_VALUE)
            return;
        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        // Process32FirstW / Process32NextW : on parcourt la liste, programme par programme
        for (bool ok = Process32FirstW(list, &entry); ok; ok = Process32NextW(list, &entry)) {
            if (_wcsicmp(entry.szExeFile, L"BetterJoy.exe") != 0)
                continue;
            // OpenProcess + TerminateProcess : on ferme ce programme
            HANDLE process = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, entry.th32ProcessID);
            if (process != nullptr) {
                TerminateProcess(process, 0);
                WaitForSingleObject(process, 3000);   // on attend qu'il soit vraiment fermé (3 s max)
                CloseHandle(process);
            }
        }
        CloseHandle(list);
    }

    // Relance BetterJoy, dans son propre dossier.
    static bool start() {
        STARTUPINFOA startup{};
        startup.cb = sizeof(startup);
        // BetterJoy démarre RÉDUIT dans la barre des tâches, sans prendre le clavier :
        // sa fenêtre ne vient pas se mettre devant la console (STARTF_USESHOWWINDOW).
        startup.dwFlags = STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_SHOWMINNOACTIVE;
        PROCESS_INFORMATION process{};
        std::string command = "\"" + exePath() + "\"";
        // CreateProcessA : démarre le programme (BetterJoy ne demande pas les droits administrateur)
        if (!CreateProcessA(exePath().c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                            BETTERJOY_FOLDER, &startup, &process))
            return false;
        // Si sa fenêtre s'ouvre quand même en grand, on la réduit dès qu'elle apparaît
        // (on regarde pendant 5 s au plus).
        // WaitForInputIdle : attend que BetterJoy ait fini de démarrer
        WaitForInputIdle(process.hProcess, 5000);
        minimizeWindowsOf(process.dwProcessId);
        CloseHandle(process.hProcess);
        CloseHandle(process.hThread);
        return true;
    }

public:
    // Réduit la fenêtre de BetterJoy si elle est ouverte en grand, puis remet la console devant.
    // Appelée à chaque image pendant l'attente : BetterJoy ouvre sa fenêtre un peu après
    // son démarrage, on ne peut donc pas le faire une seule fois au lancement.
    static void hideWindow() {
        HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (list == INVALID_HANDLE_VALUE)
            return;
        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        for (bool ok = Process32FirstW(list, &entry); ok; ok = Process32NextW(list, &entry))
            if (_wcsicmp(entry.szExeFile, L"BetterJoy.exe") == 0)
                minimizeWindowsOf(entry.th32ProcessID);
        CloseHandle(list);
    }

private:
    // Réduit les fenêtres visibles (et pas déjà réduites) d'un programme, puis remet
    // notre console au premier plan.
    static void minimizeWindowsOf(DWORD processId) {
        struct Search { DWORD id; bool found; };
        Search search{processId, false};
        // EnumWindows : passe en revue toutes les fenêtres ouvertes
        EnumWindows([](HWND hwnd, LPARAM data) -> BOOL {
            Search* s = reinterpret_cast<Search*>(data);
            DWORD owner = 0;
            GetWindowThreadProcessId(hwnd, &owner);
            // IsIconic : la fenêtre est-elle déjà réduite ?
            if (owner == s->id && IsWindowVisible(hwnd) && !IsIconic(hwnd)) {
                ShowWindow(hwnd, SW_MINIMIZE);          // on la réduit dans la barre des tâches
                s->found = true;
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&search));
        if (search.found) {
            // FindWindowA("SFML_Window") : notre console ; SetForegroundWindow la remet devant
            HWND console = FindWindowA("SFML_Window", nullptr);
            if (console != nullptr)
                SetForegroundWindow(console);
        }
    }
#else
    static void stop() {}
    static bool start() { return false; }
public:
    static void hideWindow() {}
#endif
};

// ----- L'écran « Manettes », façon Switch -----
// 1. Choose : deux grandes cases, « 1 joueur » et « 2 joueurs ». A valide, B revient au HOME.
// 2. Wait   : BetterJoy redémarre ; chaque joueur montre qu'il est prêt en appuyant
//             sur SL + SR (2 joueurs) ou L + R (1 joueur). Une case se coche par joueur.
//             B pour revenir ; message clair si rien ne se passe au bout de 20 s.
// L'image fait 1280 x 720, comme l'accueil de la Switch.
class ControllerScreen {
private:
    enum class Phase { Choose, Wait };
    Phase phase = Phase::Choose;
    int choice = 0;               // 0 = 1 joueur, 1 = 2 joueurs
    bool twoPlayers = false;      // le mode choisi
    float time = 0;               // temps passé à attendre (secondes)
    bool ready[2] = {false, false};
    std::string error;            // message d'erreur (BetterJoy introuvable...)
    bool closed = false;          // true : on revient au menu HOME

    const sf::Color background{235, 235, 235};
    const sf::Color textDark{45, 45, 45};
    const sf::Color cyan{0, 195, 227};

    // Les manettes Xbox de BetterJoy (nom "Xbox" ou fabricant Microsoft 0x45E), dans l'ordre.
    static int findPads(unsigned pads[2]) {
        int count = 0;
        for (unsigned i = 0; i < sf::Joystick::Count && count < 2; i++) {
            if (!sf::Joystick::isConnected(i))
                continue;
            sf::Joystick::Identification id = sf::Joystick::getIdentification(i);
            std::string name = id.name.toAnsiString();
            if (name.find("Xbox") != std::string::npos || name.find("XBOX") != std::string::npos ||
                id.vendorId == 0x45E)
                pads[count++] = i;
        }
        return count;
    }

    // Une grande case de choix, avec un dessin de Joy-Con
    void drawChoice(sf::RenderTarget& t, int k, const std::string& title, const std::string& detail) const {
        sf::FloatRect r(170.f + k * 500, 200, 440, 300);
        t.draw(ui::roundRect({r.left + 4, r.top + 6, r.width, r.height}, 18, sf::Color(0, 0, 0, 30)));
        t.draw(ui::roundRect(r, 18, sf::Color::White));
        if (k == 0) {             // 1 joueur : les 2 Joy-Con côte à côte, à la verticale
            t.draw(ui::roundRect({r.left + 170, r.top + 40, 48, 130}, 20, sf::Color(0, 160, 200)));
            t.draw(ui::roundRect({r.left + 222, r.top + 40, 48, 130}, 20, sf::Color(230, 60, 70)));
        }
        else {                    // 2 joueurs : un Joy-Con à l'horizontale pour chacun
            t.draw(ui::roundRect({r.left + 70, r.top + 80, 130, 48}, 20, sf::Color(0, 160, 200)));
            t.draw(ui::roundRect({r.left + 240, r.top + 80, 130, 48}, 20, sf::Color(230, 60, 70)));
        }
        ui::text(t, title, {r.left + r.width / 2, r.top + 195}, 34, textDark, ui::Align::Center);
        ui::text(t, detail, {r.left + r.width / 2, r.top + 245}, 20, sf::Color(120, 120, 120), ui::Align::Center);
        if (k == choice) {        // cadre de sélection cyan
            sf::RectangleShape frame({r.width + 12, r.height + 12});
            frame.setPosition(r.left - 6, r.top - 6);
            frame.setFillColor(sf::Color::Transparent);
            frame.setOutlineColor(cyan);
            frame.setOutlineThickness(5);
            t.draw(frame);
        }
    }

    // Une case "joueur" qui se coche quand il est prêt
    void drawPlayer(sf::RenderTarget& t, int k, float x) const {
        t.draw(ui::roundRect({x, 300, 300, 170}, 18, sf::Color::White));
        ui::text(t, "Joueur " + std::to_string(k + 1), {x + 150, 320}, 30, textDark, ui::Align::Center);
        sf::Color color = ready[k] ? sf::Color(60, 180, 90) : sf::Color(200, 200, 200);
        t.draw(ui::circle({x + 150, 410}, 32, color));
        ui::text(t, ready[k] ? "OK" : "...", {x + 150, 394}, 26, sf::Color::White, ui::Align::Center);
    }

public:
    // On ouvre l'écran depuis le menu HOME.
    void open() {
        phase = Phase::Choose;
        choice = BetterJoy::isSeparated() ? 1 : 0;   // on part du mode actuel
        error.clear();
        closed = false;
    }

    // true quand il faut revenir au menu HOME (l'App le demande à chaque image).
    bool isClosed() const {
        return closed;
    }

    void update(float dt) {
        if (phase != Phase::Wait)
            return;
        time += dt;
        if (time < 20)
            BetterJoy::hideWindow();   // la fenêtre de BetterJoy ne doit pas cacher la console
        // Qui appuie sur SL + SR (ou L + R) ? Ce sont les boutons 4 et 5 de chaque manette.
        unsigned pads[2];
        int count = findPads(pads);
        for (int k = 0; k < count; k++)
            if (sf::Joystick::isButtonPressed(pads[k], 4) && sf::Joystick::isButtonPressed(pads[k], 5))
                ready[k] = true;
        bool allReady = ready[0] && (!twoPlayers || ready[1]);
        if (allReady && time > 1)
            closed = true;             // tout le monde est prêt : retour au menu HOME
    }

    void onButton(Button b) {
        if (phase == Phase::Choose) {
            if (b == Button::Left)
                choice = 0;
            else if (b == Button::Right)
                choice = 1;
            else if (b == Button::B)
                closed = true;
            else if (b == Button::A || b == Button::Start) {
                twoPlayers = choice == 1;
                if (!BetterJoy::setSeparated(twoPlayers)) {
                    error = "BetterJoy introuvable (voir BETTERJOY_FOLDER dans controllers.cpp)";
                    return;
                }
                phase = Phase::Wait;
                time = 0;
                ready[0] = ready[1] = false;
            }
        }
        else if (b == Button::B)
            closed = true;             // on n'attend plus : retour au menu HOME
    }

    void draw(sf::RenderTarget& t) const {
        ui::fill(t, {0, 0, 1280, 720}, background);
        ui::text(t, "Manettes", {90, 60}, 40, textDark);
        ui::fill(t, {60, 120, 1160, 2}, sf::Color(205, 205, 205));
        if (phase == Phase::Choose) {
            ui::text(t, "Changer la prise en main", {640, 140}, 28, textDark, ui::Align::Center);
            drawChoice(t, 0, "1 joueur", "Joy-Con réunis");
            drawChoice(t, 1, "2 joueurs", "un Joy-Con chacun");
            if (!error.empty())
                ui::text(t, error, {640, 560}, 22, sf::Color(220, 50, 50), ui::Align::Center);
            ui::text(t, "A : choisir      B : retour", {640, 650}, 24, textDark, ui::Align::Center);
            return;
        }
        // Attente : consignes, puis une case par joueur
        std::string how = twoPlayers ? "Tenez votre Joy-Con à l'horizontale et appuyez sur SL + SR"
                                     : "Tenez les Joy-Con réunis et appuyez sur L + R";
        ui::text(t, how, {640, 160}, 28, textDark, ui::Align::Center);
        ui::text(t, "Les Joy-Con se reconnectent (environ 15 s)...", {640, 210}, 22,
                 sf::Color(120, 120, 120), ui::Align::Center);
        if (twoPlayers) {
            drawPlayer(t, 0, 300);
            drawPlayer(t, 1, 680);
        }
        else
            drawPlayer(t, 0, 490);
        if (time > 20)
            ui::text(t, "Rien ne se passe ? Appuyez sur un bouton de chaque Joy-Con pour les réveiller.",
                     {640, 530}, 22, sf::Color(220, 50, 50), ui::Align::Center);
        ui::text(t, "B : retour", {640, 650}, 24, textDark, ui::Align::Center);
    }
};

#endif
