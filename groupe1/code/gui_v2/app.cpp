#ifndef APP_V2_CPP
#define APP_V2_CPP

#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
#include <memory>
#include "../gui/console.cpp"
#include "../gui/console_picker.cpp"
#include "../gui/scene_boot.cpp"
#include "../gui/scene_editor.cpp"
#include "../gui/scene_files.cpp"
#include "../gui/scene_menu.cpp"
#include "../gui/scene_replay.cpp"
#include "../gui/scene_settings.cpp"
#include "../gui/scene_simulation.cpp"
#include "ds_home.cpp"
#include "gameboy_home.cpp"
#include "launcher.cpp"
#include "switch_home.cpp"
#include "game_window.cpp"

// meme principe que gui/app.cpp mais avec l'accueil et les autres jeux en plus
class App {
private:
    std::unique_ptr<Console> console;
    int consoleIndex = 0;
    Settings settings;
    Game game;
    Screen screen;
    Screen second;
    std::unique_ptr<Scene> scene;
    std::unique_ptr<HomeMenu> home;
    bool inHome = false;
    sf::RenderTexture homeImage;
    sf::RenderTexture secondImage;
    sf::Texture blackScreen;
    GameLauncher launcher;
    GameWindow gameWindow;
    bool inOtherGame = false;
    std::string otherTitle;
    bool mouseTriggerDown = false;
    Pad mouseTrigger = Pad::L;
    ConsolePicker picker;
    bool picking = true;
    bool fullscreen = true;
    sf::RenderWindow window;
    bool mouseButtonDown = false;
    Button mouseButton = Button::A;
    bool stickHeld[2] = {false, false};
    Button stickButton[2] = {Button::Left, Button::Up};
    float stickTime[2] = {0, 0};
    float stickNext[2] = {0, 0};
    int stickSide[2] = {0, 0};
    int povSide[2] = {0, 0};
    int padId = -1;
    float comboTime = 0;
    SceneId currentId = SceneId::None;
    int lastGeneration = -1;
    float blipClock = 0;
    float muteMessageTime = 0;
    bool muted = false;

    // fabrique des scenes du jeu de la vie
    std::unique_ptr<Scene> makeScene(SceneId id) {
        switch (id) {
            case SceneId::Menu:       return std::make_unique<MenuScene>(settings, game);
            case SceneId::Settings:   return std::make_unique<SettingsScene>(settings);
            case SceneId::Editor:     return std::make_unique<EditorScene>(settings, game);
            case SceneId::Simulation: return std::make_unique<SimulationScene>(settings, game);
            case SceneId::Replay:     return std::make_unique<ReplayScene>(game);
            case SceneId::Files:      return std::make_unique<FilesScene>(settings, game);
            case SceneId::Boot:       return std::make_unique<BootScene>(settings, game);
            default:                  return std::make_unique<MenuScene>(settings, game);
        }
    }

    // change de scene (si id vaut None on reste sur la meme)
    void goTo(SceneId id) {
        if (id != SceneId::None) {
            scene = makeScene(id);
            scene->setScreenSize(screen.width(), screen.height());
            currentId = id;
            if (id == SceneId::Boot)
                SoundBank::get().playJingle();
        }
    }

    // adapte les ecrans a la console choisie (resolution et couleurs)
    void applyConsole() {
        screen.configure(console->getResolution(), console->getPalette());
        second.configure(console->getResolution(), console->getPalette());
        if (scene)
            scene->setScreenSize(screen.width(), screen.height());

        resizeWindow(console->getSize());
        window.setTitle("Conway " + console->getName() + " - Jeu de la vie");
    }

    // redimensionne la fenetre a la taille de la console, sans depasser l'ecran du pc
    void resizeWindow(sf::Vector2f size) {
        if (fullscreen) {
            fitView();
            return;
        }
        float maxHeight = sf::VideoMode::getDesktopMode().height * 0.9f;
        float scale = std::min(1.f, maxHeight / size.y);
        window.setSize({(unsigned)(size.x * scale), (unsigned)(size.y * scale)});
        fitView();
    }

    // appele quand le joueur a choisi sa console au lancement
    void choose(int index) {
        consoleIndex = index;
        console = makeConsole(index);
        picking = false;
        applyConsole();
        openHome();
    }

    // cree l'accueil qui correspond a la console
    static std::unique_ptr<HomeMenu> makeHome(int index) {
        if (index == 0)
            return std::make_unique<GameBoyHome>();
        if (index == 1)
            return std::make_unique<DSHome>();
        if (index == 2)
            return std::make_unique<SwitchHome>();
        return nullptr;
    }

    // ouvre l'accueil de la console actuelle
    void openHome() {
        home = makeHome(consoleIndex);
        inHome = home != nullptr;
        if (home) {
            sf::Vector2u size = home->getDisplaySize();
            homeImage.create(size.x, size.y);
            homeImage.setSmooth(true);
            secondImage.create(size.x, size.y);
            secondImage.setSmooth(true);
            sf::Image black;
            black.create(console->getResolution().x, console->getResolution().y, sf::Color::Black);
            blackScreen.loadFromImage(black);
        }
        else if (!scene)
            goTo(SceneId::Boot);
    }

    // ce que l'accueil demande : lancer le jeu de la vie ou un autre jeu
    void doHomeAction(HomeAction action) {
        if (action == HomeAction::RestartLife) {
            inHome = false;
            goTo(SceneId::Boot);
        }
        else if (action == HomeAction::StartLife) {
            inHome = false;
            if (!scene)
                goTo(SceneId::Boot);
        }
        else if (action == HomeAction::StartOther) {
            const std::string& title = gameList()[home->getSelectedGame()].title;
            std::filesystem::path exe = launcher.pathOf(title);
            sf::Vector2i topLeft, size;
            screenPixels(topLeft, size);
            if (exe.empty())
                home->showMessage("Jeu non installé (voir games.txt)", true);
            else if (gameWindow.start(exe, window.getSystemHandle(), title, topLeft, size, launcher.optionsOf(title))) {
                inOtherGame = true;
                otherTitle = title;
            }
            else if (launcher.launch(title))
                home->showMessage(title + " est lancé", false);
            else
                home->showMessage("Jeu non installé (voir games.txt)", true);
        }
    }

    // bouton HOME : on revient a l'accueil
    void pressHome() {
        if (home && !inHome && !picking) {
            home->returnHome(LIFE);
            inHome = true;
        }
    }

    // un bouton est appuye : on l'envoie au jeu externe, au selecteur, a l'accueil ou a la scene
    void pressButton(Button b) {
        if (inOtherGame) {
            console->press(b);
            gameWindow.pressButton(toPad(b));
            return;
        }
        if (picking) {
            if (b == Button::Left)
                picker.move(-1);
            else if (b == Button::Right)
                picker.move(1);
            else if (b == Button::A || b == Button::Start)
                choose(picker.getSelected());
            return;
        }
        console->press(b);
        if (inHome)
            doHomeAction(home->onButton(b));
        else
            goTo(scene->onButton(b));
    }

    // un bouton est relache
    void releaseButton(Button b) {
        if (!picking)
            console->release(b);
        if (inOtherGame)
            gameWindow.releaseButton(toPad(b));
    }

    // appui ou relachement d'une gachette (L, ZL, R, ZR)
    void pressTrigger(Pad p, bool down) {
        home->setTriggerPressed(p, down);
        if (down)
            gameWindow.pressButton(p);
        else
            gameWindow.releaseButton(p);
    }

    // numero de bouton de la manette -> bouton du jeu externe
    static bool joystickToPad(unsigned number, Pad& p) {
        Button b;
        if (joystickToButton(number, b)) {
            p = toPad(b);
            return true;
        }
        switch (number) {
            case 4:  p = Pad::L; return true;
            case 5:  p = Pad::R; return true;
            default: return false;
        }
    }

    // gere les evenements quand un autre jeu tourne dans l'ecran de la console
    void handleOtherGameEvent(const sf::Event& e) {
        Button b;
        if (e.type == sf::Event::Closed)
            window.close();
        else if (e.type == sf::Event::Resized)
            fitView();
        else if (e.type == sf::Event::JoystickConnected || e.type == sf::Event::JoystickDisconnected)
            findPad();
        else if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f p = window.mapPixelToCoords({e.mouseButton.x, e.mouseButton.y});
            Pad trigger;
            if (home->homeButtonAt(p))
                gameWindow.close();
            else if (console->getScreenCount() == 2 && console->getSecondScreenArea().contains(p))
                gameWindow.close();
            else if (home->triggerAt(p, trigger)) {
                pressTrigger(trigger, true);
                mouseTriggerDown = true;
                mouseTrigger = trigger;
            }
            else if (console->buttonAt(p, b)) {
                pressButton(b);
                mouseButtonDown = true;
                mouseButton = b;
            }
        }
        else if (e.type == sf::Event::MouseButtonReleased && mouseTriggerDown) {
            pressTrigger(mouseTrigger, false);
            mouseTriggerDown = false;
        }
        else if (e.type == sf::Event::MouseButtonReleased && mouseButtonDown) {
            releaseButton(mouseButton);
            mouseButtonDown = false;
        }
        else if (gameWindow.joystickToGame()) {
            Pad pad;
            if (e.type == sf::Event::JoystickMoved && (int)e.joystickMove.joystickId == padId &&
                e.joystickMove.axis == sf::Joystick::Z) {
                pressTrigger(Pad::ZL, e.joystickMove.position > 50);
                pressTrigger(Pad::ZR, e.joystickMove.position < -50);
            }
            else if ((e.type == sf::Event::JoystickButtonPressed || e.type == sf::Event::JoystickButtonReleased) &&
                     (int)e.joystickButton.joystickId == padId && joystickToPad(e.joystickButton.button, pad)) {
                bool down = e.type == sf::Event::JoystickButtonPressed;
                if (pad == Pad::L || pad == Pad::ZL || pad == Pad::R || pad == Pad::ZR)
                    pressTrigger(pad, down);
                else if (down)
                    gameWindow.pressButton(pad);
                else
                    gameWindow.releaseButton(pad);
            }
            else if (e.type == sf::Event::JoystickMoved)
                handleJoystick(e);
        }
    }

    // gere le clavier et la souris pendant le choix de la console
    void handlePickerEvent(const sf::Event& e) {
        Button b;
        if (e.type == sf::Event::KeyPressed && keyToButton(e.key.code, b))
            pressButton(b);
        else if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f p = window.mapPixelToCoords({e.mouseButton.x, e.mouseButton.y});
            if (picker.click(p))
                choose(picker.getSelected());
        }
    }

    // passe a la console suivante (touche TAB)
    void switchConsole() {
        consoleIndex = (consoleIndex + 1) % CONSOLE_COUNT;
        console = makeConsole(consoleIndex);
        mouseButtonDown = false;
        applyConsole();
        openHome();
    }

    // clavier -> bouton de la console
    static bool keyToButton(sf::Keyboard::Key key, Button& b) {
        switch (key) {
            case sf::Keyboard::Up:        b = Button::Up; return true;
            case sf::Keyboard::Down:      b = Button::Down; return true;
            case sf::Keyboard::Left:      b = Button::Left; return true;
            case sf::Keyboard::Right:     b = Button::Right; return true;
            case sf::Keyboard::X:
            case sf::Keyboard::Space:     b = Button::A; return true;
            case sf::Keyboard::C:
            case sf::Keyboard::BackSpace: b = Button::B; return true;
            case sf::Keyboard::V:         b = Button::X; return true;
            case sf::Keyboard::B:         b = Button::Y; return true;
            case sf::Keyboard::Enter:     b = Button::Start; return true;
            case sf::Keyboard::LShift:
            case sf::Keyboard::RShift:    b = Button::Select; return true;
            default:                      return false;
        }
    }

    // cherche une manette branchee
    void findPad() {
        int found = -1;
        for (unsigned i = 0; i < sf::Joystick::Count; i++) {
            if (!sf::Joystick::isConnected(i))
                continue;
            sf::Joystick::Identification id = sf::Joystick::getIdentification(i);
            std::string name = id.name.toAnsiString();
            if (name.find("Xbox") != std::string::npos || name.find("XBOX") != std::string::npos ||
                id.vendorId == 0x45E) {
                found = (int)i;
                if (found != padId)
                    std::cout << "Manette choisie : " << name << " (numero " << i << ")\n";
                break;
            }
        }
        if (found == -1 && padId != -1)
            std::cout << "Manette debranchee\n";
        padId = found;
    }

    // numeros des boutons de la manette -> boutons de la console
    static bool joystickToButton(unsigned number, Button& b) {
        switch (number) {
            case 1:  b = Button::A; return true;
            case 0:  b = Button::B; return true;
            case 3:  b = Button::X; return true;
            case 2:  b = Button::Y; return true;
            case 6:  b = Button::Select; return true;
            case 7:  b = Button::Start; return true;
            default: return false;
        }
    }

    // quand on garde le stick penche, on repete le mouvement regulierement
    void repeatStick(float dt) {
        for (int k = 0; k < 2; k++) {
            if (!stickHeld[k] || inOtherGame)
                continue;
            stickTime[k] += dt;
            if (stickTime[k] >= stickNext[k]) {
                stickNext[k] += 0.15f;
                releaseButton(stickButton[k]);
                pressButton(stickButton[k]);
            }
        }
    }

    // maintenir le combo sur la manette pour revenir a l'accueil
    void checkHomeCombo(float dt) {
        bool both = padId >= 0 && sf::Joystick::isButtonPressed(padId, 6) &&
                    sf::Joystick::isButtonPressed(padId, 7);
        if (!both) {
            comboTime = 0;
            return;
        }
        float before = comboTime;
        comboTime += dt;
        if (before < 1 && comboTime >= 1) {
            if (inOtherGame)
                gameWindow.close();
            else
                pressHome();
        }
    }

    // gere les evenements de la manette (boutons et stick)
    void handleJoystick(const sf::Event& e) {
        Button b;
        unsigned id = e.type == sf::Event::JoystickMoved ? e.joystickMove.joystickId : e.joystickButton.joystickId;
        if ((int)id != padId)
            return;
        if (e.type == sf::Event::JoystickButtonPressed) {
            std::cout << "Manette : bouton " << e.joystickButton.button << '\n';
            if (joystickToButton(e.joystickButton.button, b))
                pressButton(b);
        }
        else if (e.type == sf::Event::JoystickButtonReleased) {
            if (joystickToButton(e.joystickButton.button, b))
                releaseButton(b);
        }
        else if (e.type == sf::Event::JoystickMoved) {
            sf::Joystick::Axis axis = e.joystickMove.axis;
            float value = e.joystickMove.position;
            int k;
            bool pov;
            if (axis == sf::Joystick::X || axis == sf::Joystick::Y) {
                k = axis == sf::Joystick::X ? 0 : 1;
                pov = false;
            }
            else if (axis == sf::Joystick::PovX || axis == sf::Joystick::PovY) {
                k = axis == sf::Joystick::PovX ? 0 : 1;
                pov = true;
                if (axis == sf::Joystick::PovY)
                    value = -value;
            }
            else
                return;
            int side = value <= -50 ? -1 : (value >= 50 ? 1 : 0);
            (pov ? povSide : stickSide)[k] = side;
            int combined = povSide[k] != 0 ? povSide[k] : stickSide[k];
            if (combined == 0) {
                if (stickHeld[k])
                    releaseButton(stickButton[k]);
                stickHeld[k] = false;
                return;
            }
            Button dir = k == 0 ? (combined < 0 ? Button::Left : Button::Right)
                                : (combined < 0 ? Button::Up : Button::Down);
            if (stickHeld[k] && stickButton[k] == dir)
                return;
            if (stickHeld[k])
                releaseButton(stickButton[k]);
            stickHeld[k] = true;
            stickButton[k] = dir;
            stickTime[k] = 0;
            stickNext[k] = 0.4f;
            pressButton(dir);
        }
    }

    // gere un evenement de la fenetre : fermeture, touches, clics...
    void handleEvent(const sf::Event& e) {
        Button b;
        if (inOtherGame) {
            handleOtherGameEvent(e);
            return;
        }
        if (e.type == sf::Event::Closed ||
            (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape))
            window.close();
        else if (e.type == sf::Event::Resized)
            fitView();
        else if (e.type == sf::Event::KeyPressed && (e.key.code == sf::Keyboard::F11 || e.key.code == sf::Keyboard::P)) {
            fullscreen = !fullscreen;
            mouseButtonDown = false;
            createWindow();
        }
        else if (e.type == sf::Event::JoystickButtonPressed || e.type == sf::Event::JoystickButtonReleased ||
                 e.type == sf::Event::JoystickMoved)
            handleJoystick(e);
        else if (e.type == sf::Event::JoystickConnected || e.type == sf::Event::JoystickDisconnected)
            findPad();
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::M)
            toggleMute();
        else if (picking)
            handlePickerEvent(e);
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Tab)
            switchConsole();
        else if (e.type == sf::Event::KeyPressed && (e.key.code == sf::Keyboard::H || e.key.code == sf::Keyboard::Pause))
            pressHome();
        else if (e.type == sf::Event::KeyPressed && keyToButton(e.key.code, b))
            pressButton(b);
        else if (e.type == sf::Event::KeyReleased && keyToButton(e.key.code, b))
            releaseButton(b);
        else if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f p = window.mapPixelToCoords({e.mouseButton.x, e.mouseButton.y});
            int sx, sy;
            sf::FloatRect area = console->getScreenArea();
            if (home && home->homeButtonAt(p))
                pressHome();
            else if (console->buttonAt(p, b)) {
                console->press(b);
                mouseButtonDown = true;
                mouseButton = b;
                if (inHome)
                    doHomeAction(home->onButton(b));
                else
                    goTo(scene->onButton(b));
            }
            else if (inHome && area.contains(p))
                doHomeAction(home->onScreenClick(toHomeImage(p, area)));
            else if (inHome && console->getScreenCount() == 2 && console->getSecondScreenArea().contains(p))
                doHomeAction(home->onSecondScreenClick(toHomeImage(p, console->getSecondScreenArea())));
            else if (inHome)
                doHomeAction(home->onCanvasClick(p));
            else if (console->screenPixelAt(p, sx, sy))
                goTo(scene->onScreenClick(sx, sy));
            else if (console->secondScreenPixelAt(p, sx, sy))
                goTo(scene->onSecondScreenClick(sx, sy));
        }
        else if (e.type == sf::Event::MouseButtonReleased && mouseButtonDown) {
            console->release(mouseButton);
            mouseButtonDown = false;
        }
    }

    // garde les proportions de la console quand la fenetre change de taille
    void fitView() {
        sf::FloatRect canvas(0, 0, console->getSize().x, console->getSize().y);
        if (picking)
            canvas = {0, 0, picker.getSize().x, picker.getSize().y};
        else if (home)
            canvas = home->getCanvas(*console);
        sf::Vector2f size(canvas.width, canvas.height);
        sf::Vector2u win = window.getSize();
        float sx = win.x / size.x, sy = win.y / size.y;
        float scale = std::min(sx, sy);
        float w = size.x * scale / win.x, h = size.y * scale / win.y;
        sf::View view(canvas);
        view.setViewport(sf::FloatRect((1 - w) / 2, (1 - h) / 2, w, h));
        window.setView(view);
    }

    // cree la fenetre, en plein ecran ou pas
    void createWindow() {
        sf::Vector2f size = picking ? picker.getSize() : console->getSize();
        if (fullscreen)
            window.create(sf::VideoMode::getDesktopMode(), "Conway - Jeu de la vie", sf::Style::Fullscreen);
        else
            window.create(sf::VideoMode((unsigned)size.x, (unsigned)size.y), "Conway - Jeu de la vie",
                          sf::Style::Default);
        window.setFramerateLimit(60);
        resizeWindow(size);
    }

    // convertit un point de la fenetre en point de l'image de l'accueil
    sf::Vector2f toHomeImage(sf::Vector2f p, sf::FloatRect area) const {
        sf::Vector2u size = home->getDisplaySize();
        return {(p.x - area.left) * size.x / area.width, (p.y - area.top) * size.y / area.height};
    }

    // met a jour et dessine l'accueil dans la console
    void drawHome(float dt) {
        doHomeAction(home->update(dt));
        if (!inHome)
            return;
        homeImage.clear(sf::Color::Black);
        home->drawScreen(homeImage);
        homeImage.display();
        bool two = console->getScreenCount() == 2;
        if (two) {
            secondImage.clear(sf::Color::Black);
            home->drawSecondScreen(secondImage);
            secondImage.display();
        }
        home->drawConsole(window, *console, blackScreen, homeImage.getTexture(),
                          two ? &secondImage.getTexture() : nullptr);
    }

    // position et taille de l'ecran de la console en pixels de la fenetre
    void screenPixels(sf::Vector2i& topLeft, sf::Vector2i& size) const {
        sf::FloatRect area = console->getScreenArea();
        topLeft = window.mapCoordsToPixel({area.left, area.top});
        size = window.mapCoordsToPixel({area.left + area.width, area.top + area.height}) - topLeft;
    }

    // dessine la console autour du jeu externe et place la fenetre du jeu sur l'ecran
    void drawOtherGame() {
        bool two = console->getScreenCount() == 2;
        if (two) {
            sf::Vector2f s(secondImage.getSize());
            secondImage.clear(sf::Color(20, 22, 30));
            ui::text(secondImage, otherTitle, {s.x / 2, s.y * 0.3f}, (unsigned)(s.y / 10), sf::Color::White,
                     ui::Align::Center);
            ui::text(secondImage, "En jeu", {s.x / 2, s.y * 0.45f}, (unsigned)(s.y / 16),
                     sf::Color(150, 200, 255), ui::Align::Center);
            ui::text(secondImage, "Touche cet écran ou H pour revenir", {s.x / 2, s.y * 0.65f},
                     (unsigned)(s.y / 20), sf::Color(200, 200, 210), ui::Align::Center);
            secondImage.display();
        }
        home->drawConsole(window, *console, blackScreen, blackScreen, two ? &secondImage.getTexture() : nullptr);
        sf::Vector2i topLeft, size;
        screenPixels(topLeft, size);
        gameWindow.place(window.getSystemHandle(), topLeft, size);
        if (gameWindow.homeKeyPressed())
            gameWindow.close();
        if (!gameWindow.isRunning()) {
            gameWindow.finish();
            inOtherGame = false;
            window.requestFocus();
            home->showMessage(otherTitle + " est fermé", false);
            home->otherGameClosed();
        }
    }

    // coupe ou remet le son (touche M)
    void toggleMute() {
        muted = SoundBank::get().toggleMute();
        muteMessageTime = 1.5f;
        if (inHome)
            home->showMessage(muted ? "Son coupé (M)" : "Son remis (M)", false);
    }

    // lance ou arrete la musique selon l'ecran ou on est
    void updateSounds(float dt) {
        SoundBank& bank = SoundBank::get();
        bool inLife = !picking && !inHome && !inOtherGame && scene;
        bool inMenus = currentId == SceneId::Menu || currentId == SceneId::Settings ||
                       currentId == SceneId::Files;
        if (inLife && inMenus)
            bank.startMusic();
        else
            bank.stopMusic();
        if (!inLife || currentId != SceneId::Boot)
            bank.stopJingle();

        blipClock += dt;
        int generation = game.getOrganism().getStep();
        if (!inLife || currentId != SceneId::Simulation) {
            lastGeneration = generation;
            return;
        }
        if (generation != lastGeneration && blipClock >= 0.12f) {
            lastGeneration = generation;
            blipClock = 0;
            const std::vector<bool>& grid = game.getOrganism().getGrid(generation);
            int alive = 0;
            for (bool a : grid)
                if (a)
                    alive++;
            float ratio = grid.empty() ? 0 : (float)alive / grid.size();
            bank.playBlip(0.7f + 1.3f * ratio);
        }
    }

    // affiche quelques secondes le message son coupe / son remis
    void drawMuteMessage(float dt) {
        if (muteMessageTime <= 0)
            return;
        muteMessageTime -= dt;
        screen.fillRect(0, 0, screen.width(), 11, DARKEST);
        screen.drawTextCentered(2, muted ? "SON COUPE" : "SON REMIS", LIGHTEST);
    }

public:
    // lit la liste des jeux (games.txt) a cote de l'exe
    void loadGames(const std::string& exePath) {
        launcher.load(std::filesystem::absolute(std::filesystem::u8path(exePath)).parent_path());
    }

    // constructeur : commence par la premiere console et ouvre la fenetre
    explicit App(const Settings& s) : console(makeConsole(0)), settings(s) {
        createWindow();
    }

    // boucle principale
    void run() {
        findPad();
        sf::Clock clock;
        while (window.isOpen()) {
            sf::Event e;
            while (window.pollEvent(e))
                handleEvent(e);

            float dt = clock.restart().asSeconds();
            window.clear(sf::Color(28, 28, 34));
            if (home && !picking)
                fitView();
            if (picking)
                picker.draw(window);
            else if (inOtherGame)
                drawOtherGame();
            else if (inHome)
                drawHome(dt);
            else {
                goTo(scene->update(dt));
                scene->draw(screen);
                drawMuteMessage(dt);
                if (console->getScreenCount() == 2)
                    scene->drawSecondScreen(second);
                if (home)
                    home->drawGameConsole(window, *console, screen.getTexture(), second.getTexture());
                else
                    console->draw(window, screen.getTexture(), second.getTexture());
            }
            window.display();
            updateSounds(dt);
            repeatStick(dt);
            checkHomeCombo(dt);
        }
    }
};

#endif
