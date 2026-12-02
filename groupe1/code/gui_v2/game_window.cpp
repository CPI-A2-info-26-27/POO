#ifndef GAME_WINDOW_CPP
#define GAME_WINDOW_CPP

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include "game_keys.cpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

// windows seulement : on met la fenetre du jeu lance par dessus l'ecran de la console
class GameWindow {
#ifdef _WIN32
private:
    PROCESS_INFORMATION process{};
    bool started = false;
    HWND game = nullptr;
    HWND owner = nullptr;
    sf::Clock searchClock;
    RECT lastRect{};
    GameKeys keys{};
    bool homeKeyDown = false;
    bool closing = false;
    sf::Clock closeClock;

    static const int HOME_KEY = VK_PAUSE;

    struct Search {
        DWORD processId;
        HWND found;
    };

    // appele pour chaque fenetre ouverte, on garde celle qui appartient au jeu lance
    static BOOL CALLBACK checkWindow(HWND hwnd, LPARAM data) {
        Search* search = reinterpret_cast<Search*>(data);
        DWORD processId = 0;
        GetWindowThreadProcessId(hwnd, &processId);
        if (processId == search->processId && IsWindowVisible(hwnd) && GetWindow(hwnd, GW_OWNER) == nullptr) {
            search->found = hwnd;
            return FALSE;
        }
        return TRUE;
    }

    // cherche la fenetre du jeu lance
    HWND findGameWindow() const {
        Search search{process.dwProcessId, nullptr};
        EnumWindows(checkWindow, reinterpret_cast<LPARAM>(&search));
        return search.found;
    }

    // enleve la barre de titre pour qu'on ne voie que le jeu
    void removeBorder() {
        LONG_PTR style = GetWindowLongPtr(game, GWL_STYLE);
        style &= ~(LONG_PTR)(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
        style |= WS_POPUP;
        SetWindowLongPtr(game, GWL_STYLE, style);
        attachToOwner();
    }

    // place la fenetre du jeu exactement sur l'ecran de la console
    void showAt(const RECT& target) {
        WINDOWPLACEMENT placement{};
        placement.length = sizeof(placement);
        GetWindowPlacement(game, &placement);
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        GetMonitorInfo(MonitorFromRect(&target, MONITOR_DEFAULTTONEAREST), &monitor);
        int dx = monitor.rcWork.left - monitor.rcMonitor.left;
        int dy = monitor.rcWork.top - monitor.rcMonitor.top;
        placement.rcNormalPosition = {target.left - dx, target.top - dy, target.right - dx, target.bottom - dy};
        placement.showCmd = SW_SHOWNORMAL;
        SetWindowPlacement(game, &placement);
        SetWindowPos(game, nullptr, target.left, target.top, target.right - target.left,
                     target.bottom - target.top, SWP_NOZORDER | SWP_FRAMECHANGED);
        SetForegroundWindow(game);
        lastRect = target;
    }

    // attache la fenetre du jeu a la notre (elle reste devant)
    void attachToOwner() {
        SetWindowLongPtr(game, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(owner));
    }

    static inline WNDPROC sfmlProc = nullptr;
    static inline HWND hooked = nullptr;
    static inline bool noActivate = false;

    // empeche notre fenetre de prendre le focus quand on clique (sinon le jeu ne recoit plus les touches)
    static LRESULT CALLBACK ownerProc(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
        if (message == WM_MOUSEACTIVATE && noActivate)
            return MA_NOACTIVATE;
        return CallWindowProc(sfmlProc, hwnd, message, w, l);
    }

    // active ou desactive ce comportement
    static void setNoActivate(HWND window, bool on) {
        if (window == nullptr)
            return;
        noActivate = on;
        if (hooked != window) {
            sfmlProc = reinterpret_cast<WNDPROC>(
                SetWindowLongPtr(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(ownerProc)));
            hooked = window;
        }
    }

    // on simule les touches du clavier pour piloter le jeu
    void sendKey(Key key, bool down) {
        if (key.kind == KeyKind::None || game == nullptr)
            return;
        SetForegroundWindow(game);
        if (GetForegroundWindow() != game)
            return;
        INPUT input{};
        if (key.kind == KeyKind::MouseLeft || key.kind == KeyKind::MouseRight) {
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
                input.ki.wScan = key.code;
                input.ki.dwFlags = KEYEVENTF_SCANCODE;
            }
            else {
                input.ki.wVk = key.code;
                input.ki.wScan = (WORD)MapVirtualKey(key.code, MAPVK_VK_TO_VSC);
                if (key.code >= VK_LEFT && key.code <= VK_DOWN)
                    input.ki.dwFlags = KEYEVENTF_EXTENDEDKEY;
            }
            if (!down)
                input.ki.dwFlags |= KEYEVENTF_KEYUP;
        }
        SendInput(1, &input, sizeof(INPUT));
    }

    // options de ligne de commande pour donner la taille de la fenetre au jeu
    static std::wstring sizeArguments(const std::string& title, sf::Vector2i size) {
        std::wstring w = std::to_wstring(size.x), h = std::to_wstring(size.y);
        if (title == "SuperTuxKart")
            return L" --windowed --screensize=" + w + L"x" + h;
        if (title == "SuperTux")
            return L" --window --geometry " + w + L"x" + h;
        return L"";
    }

public:
    // lance le jeu (exe) et retient son processus, false si ca n'a pas marche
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
        startup.dwFlags = STARTF_USESHOWWINDOW;
        startup.wShowWindow = SW_SHOWMINNOACTIVE;
        POINT corner{topLeft.x, topLeft.y};
        ClientToScreen(ownerWindow, &corner);
        std::wstring position = std::to_wstring(corner.x) + L"," + std::to_wstring(corner.y);
        SetEnvironmentVariableW(L"SDL_VIDEO_WINDOW_POS", position.c_str());
        std::wstring command = L"\"" + exe.wstring() + L"\"" + sizeArguments(title, size);
        if (!extra.empty())
            command += L" " + std::filesystem::u8path(extra).wstring();
        std::wstring folder = exe.parent_path().wstring();
        bool ok = CreateProcessW(exe.wstring().c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                                 folder.c_str(), &startup, &process);
        SetEnvironmentVariableW(L"SDL_VIDEO_WINDOW_POS", nullptr);
        if (!ok)
            return false;
        started = true;
        setNoActivate(owner, true);
        homeKeyDown = true;
        searchClock.restart();
        return true;
    }

    // true si le jeu tourne encore
    bool isRunning() const {
        return started && WaitForSingleObject(process.hProcess, 0) == WAIT_TIMEOUT;
    }

    // appele a chaque image : garde la fenetre du jeu sur l'ecran de la console
    void place(sf::WindowHandle ownerWindow, sf::Vector2i topLeft, sf::Vector2i size) {
        if (!isRunning())
            return;
        if (closing && closeClock.getElapsedTime().asSeconds() > 3) {
            TerminateProcess(process.hProcess, 0);
            return;
        }
        if (owner != ownerWindow) {
            owner = ownerWindow;
            setNoActivate(owner, true);
            if (game != nullptr)
                attachToOwner();
        }
        POINT corner{topLeft.x, topLeft.y};
        ClientToScreen(owner, &corner);
        RECT target{corner.x, corner.y, corner.x + size.x, corner.y + size.y};
        if (game == nullptr || !IsWindow(game)) {
            game = nullptr;
            if (searchClock.getElapsedTime().asSeconds() > 60)
                return;
            game = findGameWindow();
            if (game == nullptr)
                return;
            removeBorder();
            showAt(target);
            return;
        }
        RECT now{};
        GetWindowRect(game, &now);
        if (EqualRect(&now, &target) && EqualRect(&lastRect, &target))
            return;
        lastRect = target;
        SetWindowPos(game, nullptr, target.left, target.top, size.x, size.y, SWP_NOZORDER | SWP_NOACTIVATE);
    }

    // appuie sur la touche du jeu qui correspond au bouton
    void pressButton(Pad p) {
        sendKey(keys.keyOf(p), true);
    }
    // relache la touche du jeu qui correspond au bouton
    void releaseButton(Pad p) {
        sendKey(keys.keyOf(p), false);
    }

    // true si le jeu lit la manette lui-meme
    bool joystickToGame() const {
        return keys.joystickToGame;
    }

    // true si on vient d'appuyer sur H (ou HOME) dans le jeu
    bool homeKeyPressed() {
        bool down = (GetAsyncKeyState('H') & 0x8000) != 0 || (GetAsyncKeyState(HOME_KEY) & 0x8000) != 0;
        bool pressed = down && !homeKeyDown && GetForegroundWindow() == game;
        homeKeyDown = down;
        return pressed;
    }

    // demande au jeu de se fermer (on le force au bout de 3 s)
    void close() {
        if (!isRunning() || closing)
            return;
        closing = true;
        closeClock.restart();
        if (game != nullptr)
            PostMessage(game, WM_CLOSE, 0, 0);
    }

    // libere le processus une fois le jeu ferme
    void finish() {
        if (!started)
            return;
        CloseHandle(process.hProcess);
        CloseHandle(process.hThread);
        process = {};
        started = false;
        closing = false;
        game = nullptr;
        setNoActivate(owner, false);
    }

    // destructeur : ferme le jeu s'il tourne encore
    ~GameWindow() {
        close();
        finish();
    }
#else
public:
    // hors windows on ne peut pas lancer les autres jeux, ces fonctions ne font rien
    bool start(const std::filesystem::path&, sf::WindowHandle, const std::string&, sf::Vector2i, sf::Vector2i,
               const std::string&) {
        return false;
    }
    bool isRunning() const { return false; }
    void place(sf::WindowHandle, sf::Vector2i, sf::Vector2i) {}
    void pressButton(Pad) {}
    void releaseButton(Pad) {}
    bool joystickToGame() const { return false; }
    bool homeKeyPressed() { return false; }
    void close() {}
    void finish() {}
#endif
};

#endif
