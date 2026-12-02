#ifndef GAME_WINDOW_CPP
#define GAME_WINDOW_CPP

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include "game_keys.cpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX                 // sinon windows.h définit min et max, qui cassent std::min / std::max
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN      // on ne prend que l'essentiel de windows.h
#endif
#include <windows.h>
#endif

// V3 : affiche un autre jeu (SuperTuxKart...) DANS l'écran de la console.
// Le jeu est un programme à part : on ne peut pas le dessiner nous-mêmes.
// L'astuce : on lance son .exe, on retrouve sa fenêtre, on lui enlève sa bordure
// et on la pose pile sur le rectangle de l'écran de la console, à chaque image.
// La coque de la console reste visible autour : on dirait que le jeu tourne dedans.
// Les boutons de la console sont traduits en touches du clavier (voir game_keys.cpp).
// Tout ce qui suit utilise des fonctions de Windows (l'API Win32).
class GameWindow {
#ifdef _WIN32
private:
    PROCESS_INFORMATION process{};   // le processus du jeu (rempli par CreateProcess)
    bool started = false;            // true tant que le jeu tourne
    HWND game = nullptr;             // la fenêtre du jeu, une fois trouvée
    HWND owner = nullptr;            // notre fenêtre SFML, propriétaire de celle du jeu
    sf::Clock searchClock;           // temps passé à chercher la fenêtre du jeu
    RECT lastRect{};                 // dernière position donnée (pour ne pas la redonner à chaque image)
    GameKeys keys{};                 // bouton de la console -> touche du clavier, pour ce jeu
    bool homeKeyDown = false;        // la touche HOME était-elle déjà enfoncée à l'image d'avant ?
    bool closing = false;            // on a demandé au jeu de se fermer
    sf::Clock closeClock;            // depuis quand on le lui a demandé

    // Touche du bouton HOME des Joy-Con : le programme BetterJoy (qui relie les Joy-Con
    // au PC) est réglé pour envoyer la touche Pause quand on appuie sur HOME.
    // Pour utiliser une autre touche, il suffit de changer cette ligne.
    static const int HOME_KEY = VK_PAUSE;

    // Ce qu'on passe à EnumWindows : le numéro du processus cherché, et la fenêtre trouvée.
    struct Search {
        DWORD processId;
        HWND found;
    };

    // EnumWindows appelle cette fonction pour CHAQUE fenêtre ouverte sur le PC.
    // On garde la première qui appartient au processus du jeu, qui est visible
    // et qui n'a pas de propriétaire (c'est sa fenêtre principale).
    static BOOL CALLBACK checkWindow(HWND hwnd, LPARAM data) {
        Search* search = reinterpret_cast<Search*>(data);
        DWORD processId = 0;
        // GetWindowThreadProcessId : quel processus a créé cette fenêtre ?
        GetWindowThreadProcessId(hwnd, &processId);
        if (processId == search->processId && IsWindowVisible(hwnd) && GetWindow(hwnd, GW_OWNER) == nullptr) {
            search->found = hwnd;
            return FALSE;            // FALSE = on arrête l'énumération, on a trouvé
        }
        return TRUE;                 // TRUE = on continue avec la fenêtre suivante
    }

    // Cherche la fenêtre principale du jeu parmi toutes les fenêtres ouvertes.
    HWND findGameWindow() const {
        Search search{process.dwProcessId, nullptr};
        // EnumWindows : passe en revue toutes les fenêtres "du haut" (pas les boutons, etc.)
        EnumWindows(checkWindow, reinterpret_cast<LPARAM>(&search));
        return search.found;
    }

    // Enlève la bordure et la barre de titre, et accroche la fenêtre du jeu à la nôtre.
    void removeBorder() {
        // GetWindowLongPtr(GWL_STYLE) : lit le "style" de la fenêtre (bordure, titre, boutons...)
        LONG_PTR style = GetWindowLongPtr(game, GWL_STYLE);
        style &= ~(LONG_PTR)(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
        style |= WS_POPUP;           // WS_POPUP = une fenêtre sans aucun décor
        // SetWindowLongPtr(GWL_STYLE) : écrit le nouveau style
        SetWindowLongPtr(game, GWL_STYLE, style);
        attachToOwner();
    }

    // Le jeu a démarré réduit (dans la barre des tâches, invisible à l'écran).
    // On le "restaure" directement à la bonne place et à la bonne taille :
    // il n'apparaît jamais ailleurs que dans l'écran de la console.
    void showAt(const RECT& target) {
        WINDOWPLACEMENT placement{};
        placement.length = sizeof(placement);
        // GetWindowPlacement : lit l'état de la fenêtre (réduite, normale...) et sa place "normale"
        GetWindowPlacement(game, &placement);
        // La place "normale" est comptée depuis la zone de travail (l'écran sans la barre des
        // tâches) : on corrige si la barre des tâches est en haut ou à gauche.
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        // GetMonitorInfo : taille de l'écran du PC et de sa zone de travail
        GetMonitorInfo(MonitorFromRect(&target, MONITOR_DEFAULTTONEAREST), &monitor);
        int dx = monitor.rcWork.left - monitor.rcMonitor.left;
        int dy = monitor.rcWork.top - monitor.rcMonitor.top;
        placement.rcNormalPosition = {target.left - dx, target.top - dy, target.right - dx, target.bottom - dy};
        placement.showCmd = SW_SHOWNORMAL;   // ni réduite, ni agrandie
        // SetWindowPlacement : place la fenêtre ET la fait réapparaître, en une seule fois
        SetWindowPlacement(game, &placement);
        // SWP_FRAMECHANGED : Windows redessine le cadre avec le nouveau style (sans bordure)
        SetWindowPos(game, nullptr, target.left, target.top, target.right - target.left,
                     target.bottom - target.top, SWP_NOZORDER | SWP_FRAMECHANGED);
        // SetForegroundWindow : le jeu passe au premier plan et reçoit le clavier
        SetForegroundWindow(game);
        lastRect = target;
    }

    // GWLP_HWNDPARENT : donne un "propriétaire" à la fenêtre du jeu.
    // Une fenêtre reste toujours AU-DESSUS de son propriétaire : quand on clique
    // sur la coque de la console, le jeu ne passe donc pas derrière.
    void attachToOwner() {
        SetWindowLongPtr(game, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(owner));
    }

    // ----- Un clic sur la coque ne doit pas enlever le focus au jeu -----
    // Sans ça, cliquer un bouton de la coque donnait le focus à NOTRE fenêtre : SuperTux
    // se mettait en pause ("pause quand la fenêtre perd le focus"), SuperTuxKart perdait
    // des touches. Quand on clique sur une fenêtre, Windows lui demande d'abord
    // "veux-tu devenir active ?" (message WM_MOUSEACTIVATE). Pendant un jeu, notre
    // fenêtre répond "non, mais traite quand même le clic" (MA_NOACTIVATE) :
    // le jeu garde le focus, et les touches qu'on lui envoie arrivent directement.
    static inline WNDPROC sfmlProc = nullptr;   // la fonction de SFML qui traite les messages
    static inline HWND hooked = nullptr;        // la fenêtre où on a branché notre fonction
    static inline bool noActivate = false;      // true pendant un jeu

    // Notre fonction, appelée par Windows pour chaque message de notre fenêtre.
    static LRESULT CALLBACK ownerProc(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
        if (message == WM_MOUSEACTIVATE && noActivate)
            return MA_NOACTIVATE;
        // Tous les autres messages : on laisse SFML les traiter comme d'habitude
        // (CallWindowProc : appelle la fonction de SFML).
        return CallWindowProc(sfmlProc, hwnd, message, w, l);
    }

    static void setNoActivate(HWND window, bool on) {
        if (window == nullptr)
            return;
        noActivate = on;
        if (hooked != window) {
            // GWLP_WNDPROC : on remplace la fonction qui traite les messages de la fenêtre
            // par la nôtre (on garde celle de SFML pour lui passer le reste).
            sfmlProc = reinterpret_cast<WNDPROC>(
                SetWindowLongPtr(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(ownerProc)));
            hooked = window;
        }
    }

    // Envoie une touche (ou un clic) au jeu, comme si on l'avait tapée au clavier.
    //   down = true : touche enfoncée ; false : touche relâchée
    void sendKey(Key key, bool down) {
        if (key.kind == KeyKind::None || game == nullptr)
            return;
        // Le clavier va toujours à la fenêtre "au premier plan" : on s'assure que c'est le jeu.
        SetForegroundWindow(game);
        // Sécurité : si Windows a refusé (une autre application est devant), on n'envoie rien,
        // sinon la touche partirait dans cette autre application.
        if (GetForegroundWindow() != game)
            return;
        INPUT input{};
        if (key.kind == KeyKind::MouseLeft || key.kind == KeyKind::MouseRight) {
            // Un clic va à la fenêtre qui est SOUS la souris : on met d'abord la souris
            // au milieu du jeu. SetCursorPos : déplace le pointeur de la souris.
            RECT r{};
            GetWindowRect(game, &r);
            SetCursorPos((r.left + r.right) / 2, (r.top + r.bottom) / 2);
            input.type = INPUT_MOUSE;
            if (key.kind == KeyKind::MouseLeft)
                input.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
            else
                input.mi.dwFlags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;
        }
        else {
            input.type = INPUT_KEYBOARD;
            if (key.kind == KeyKind::Scancode) {
                // Touche donnée par sa place (Luanti) : on envoie seulement le scancode
                input.ki.wScan = key.code;
                input.ki.dwFlags = KEYEVENTF_SCANCODE;
            }
            else {
                // Touche donnée par son nom : on envoie le nom ET le scancode (la place sur
                // le clavier), car les jeux SDL comme SuperTux ne regardent que le scancode.
                // (Les touches F13 à F24 n'ont pas de place sur ton clavier : le nom suffit.)
                input.ki.wVk = key.code;
                // MapVirtualKey : le scancode de la touche qui porte ce nom
                input.ki.wScan = (WORD)MapVirtualKey(key.code, MAPVK_VK_TO_VSC);
                if (key.code >= VK_LEFT && key.code <= VK_DOWN)
                    input.ki.dwFlags = KEYEVENTF_EXTENDEDKEY;   // les flèches sont des touches "étendues"
            }
            if (!down)
                input.ki.dwFlags |= KEYEVENTF_KEYUP;
        }
        // SendInput : ajoute l'appui (ou le clic) dans la file du clavier et de la souris de Windows
        SendInput(1, &input, sizeof(INPUT));
    }

    // Options de la ligne de commande pour que le jeu démarre en fenêtre, déjà à la taille
    // de l'écran de la console (chaque jeu a ses propres options).
    static std::wstring sizeArguments(const std::string& title, sf::Vector2i size) {
        std::wstring w = std::to_wstring(size.x), h = std::to_wstring(size.y);
        if (title == "SuperTuxKart")
            return L" --windowed --screensize=" + w + L"x" + h;
        if (title == "SuperTux")
            return L" --window --geometry " + w + L"x" + h;      // SuperTux : séparé par un espace
        return L"";
    }

public:
    // Lance le jeu. exe : chemin du .exe ; ownerWindow : notre fenêtre SFML ;
    // title : nom du jeu (pour choisir sa table de touches) ;
    // topLeft, size : le rectangle de l'écran de la console, en pixels de notre fenêtre ;
    // extra : options en plus pour ce jeu, écrites dans games.txt après « | » (peut être vide).
    // Renvoie false si le .exe n'a pas pu être lancé.
    bool start(const std::filesystem::path& exe, sf::WindowHandle ownerWindow, const std::string& title,
               sf::Vector2i topLeft, sf::Vector2i size, const std::string& extra) {
        if (started)
            return false;
        owner = ownerWindow;
        closing = false;
        game = nullptr;
        lastRect = {};
        keys = keysFor(title);
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        // On demande au jeu de démarrer RÉDUIT, sans prendre le clavier : sa fenêtre n'apparaît
        // pas toute seule à l'écran avant qu'on l'ait posée dans la console (voir showAt).
        startup.dwFlags = STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_SHOWMINNOACTIVE;
        // Ces jeux utilisent la bibliothèque SDL, qui lit la variable d'environnement
        // SDL_VIDEO_WINDOW_POS pour savoir OÙ ouvrir sa fenêtre : on lui donne la place
        // de l'écran de la console. Le jeu hérite de nos variables d'environnement.
        POINT corner{topLeft.x, topLeft.y};
        ClientToScreen(ownerWindow, &corner);
        std::wstring position = std::to_wstring(corner.x) + L"," + std::to_wstring(corner.y);
        // SetEnvironmentVariableW : crée (ou efface, avec nullptr) une variable d'environnement
        SetEnvironmentVariableW(L"SDL_VIDEO_WINDOW_POS", position.c_str());
        // La ligne de commande doit être modifiable (CreateProcess peut l'écrire) : on la copie
        std::wstring command = L"\"" + exe.wstring() + L"\"" + sizeArguments(title, size);
        if (!extra.empty())          // les options de games.txt (u8path : texte UTF-8 -> Windows)
            command += L" " + std::filesystem::u8path(extra).wstring();
        std::wstring folder = exe.parent_path().wstring();
        // CreateProcessW : démarre le .exe. On lui donne son propre dossier comme
        // dossier de travail (avant-dernier argument), pour qu'il trouve ses données.
        bool ok = CreateProcessW(exe.wstring().c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                                 folder.c_str(), &startup, &process);
        SetEnvironmentVariableW(L"SDL_VIDEO_WINDOW_POS", nullptr);   // on ne la garde pas pour nous
        if (!ok)
            return false;
        started = true;
        setNoActivate(owner, true);  // la coque ne prend plus le focus au jeu
        homeKeyDown = true;          // la touche H ne compte qu'après avoir été relâchée
        searchClock.restart();
        return true;
    }

    // Le jeu tourne-t-il encore ?
    bool isRunning() const {
        // WaitForSingleObject avec un délai de 0 : "le processus est-il fini ?", sans attendre.
        // WAIT_TIMEOUT veut dire : pas encore fini.
        return started && WaitForSingleObject(process.hProcess, 0) == WAIT_TIMEOUT;
    }

    // Appelée à chaque image : pose la fenêtre du jeu sur l'écran de la console.
    //   ownerWindow : notre fenêtre (elle change quand on passe en plein écran avec F11)
    //   topLeft, size : le rectangle de l'écran, en pixels DANS notre fenêtre
    void place(sf::WindowHandle ownerWindow, sf::Vector2i topLeft, sf::Vector2i size) {
        if (!isRunning())
            return;
        // Le jeu ne s'est pas fermé 3 s après qu'on le lui a demandé : on l'arrête de force.
        // TerminateProcess : termine le processus immédiatement (comme le gestionnaire des tâches).
        if (closing && closeClock.getElapsedTime().asSeconds() > 3) {
            TerminateProcess(process.hProcess, 0);
            return;
        }
        if (owner != ownerWindow) {  // F11 a recréé notre fenêtre : on raccroche le jeu
            owner = ownerWindow;
            setNoActivate(owner, true);
            if (game != nullptr)
                attachToOwner();
        }
        // ClientToScreen : convertit un point de NOTRE fenêtre en coordonnées de l'écran du PC
        POINT corner{topLeft.x, topLeft.y};
        ClientToScreen(owner, &corner);
        RECT target{corner.x, corner.y, corner.x + size.x, corner.y + size.y};
        // IsWindow : la fenêtre trouvée existe-t-elle encore ? (un jeu peut recréer la sienne)
        if (game == nullptr || !IsWindow(game)) {
            game = nullptr;
            if (searchClock.getElapsedTime().asSeconds() > 60)
                return;              // pas de fenêtre au bout d'une minute : on abandonne
            game = findGameWindow();
            if (game == nullptr)
                return;              // pas encore ouverte : on réessaie à l'image suivante
            removeBorder();
            showAt(target);          // première apparition : directement dans la console
            return;
        }
        // GetWindowRect : où est la fenêtre du jeu en ce moment ?
        RECT now{};
        GetWindowRect(game, &now);
        if (EqualRect(&now, &target) && EqualRect(&lastRect, &target))
            return;                  // déjà au bon endroit : rien à faire
        lastRect = target;
        // SetWindowPos : déplace et redimensionne la fenêtre du jeu (sans lui prendre le clavier)
        SetWindowPos(game, nullptr, target.left, target.top, size.x, size.y, SWP_NOZORDER | SWP_NOACTIVATE);
    }

    // Un bouton de la console est enfoncé / relâché : on envoie la touche du jeu.
    void pressButton(Pad p) {
        sendKey(keys.keyOf(p), true);
    }
    void releaseButton(Pad p) {
        sendKey(keys.keyOf(p), false);
    }

    // V3 : un bouton de la VRAIE manette est enfoncé / relâché : touche de joyKeys (s'il y en a une).
    void pressJoy(Pad p) {
        sendKey(keys.joyKeyOf(p), true);
    }
    void releaseJoy(Pad p) {
        sendKey(keys.joyKeyOf(p), false);
    }

    // La manette doit-elle passer par la table des touches pour ce jeu ?
    bool joystickToGame() const {
        return keys.joystickToGame;
    }

    // Touche H ou HOME_KEY (= bouton HOME des Joy-Con) pendant le jeu. Le clavier va au jeu,
    // pas à nous : on lit donc directement l'état des touches avec GetAsyncKeyState.
    // Renvoie true au moment où l'une est enfoncée, seulement si le jeu est au premier plan
    // (pour ne pas réagir quand on tape un H dans une autre application).
    bool homeKeyPressed() {
        // GetAsyncKeyState : la touche est-elle enfoncée en ce moment ? (bit de poids fort)
        bool down = (GetAsyncKeyState('H') & 0x8000) != 0 || (GetAsyncKeyState(HOME_KEY) & 0x8000) != 0;
        // GetForegroundWindow : quelle fenêtre a le clavier en ce moment ?
        bool pressed = down && !homeKeyDown && GetForegroundWindow() == game;
        homeKeyDown = down;
        return pressed;
    }

    // Demande au jeu de se fermer proprement, comme un clic sur sa croix.
    // S'il ne s'est pas fermé au bout de 3 s, place() l'arrête de force.
    void close() {
        if (!isRunning() || closing)
            return;
        closing = true;
        closeClock.restart();
        if (game != nullptr)
            // PostMessage(WM_CLOSE) : envoie au jeu le message "ferme-toi"
            PostMessage(game, WM_CLOSE, 0, 0);
    }

    // Le jeu est fini : on rend les "poignées" (handles) que Windows nous avait données.
    void finish() {
        if (!started)
            return;
        // CloseHandle : libère les poignées du processus (le jeu, lui, est déjà fermé)
        CloseHandle(process.hProcess);
        CloseHandle(process.hThread);
        process = {};
        started = false;
        closing = false;
        game = nullptr;
        setNoActivate(owner, false); // notre fenêtre redevient une fenêtre normale
    }

    // On quitte notre programme alors que le jeu tourne : on lui demande de se fermer.
    ~GameWindow() {
        close();
        finish();
    }
#else
public:
    // Hors Windows : pas de jeu dans l'écran, l'App garde l'ancien lancement (GameLauncher).
    bool start(const std::filesystem::path&, sf::WindowHandle, const std::string&, sf::Vector2i, sf::Vector2i,
               const std::string&) {
        return false;
    }
    bool isRunning() const { return false; }
    void place(sf::WindowHandle, sf::Vector2i, sf::Vector2i) {}
    void pressButton(Pad) {}
    void releaseButton(Pad) {}
    void pressJoy(Pad) {}
    void releaseJoy(Pad) {}
    bool joystickToGame() const { return false; }
    bool homeKeyPressed() { return false; }
    void close() {}
    void finish() {}
#endif
};

#endif
