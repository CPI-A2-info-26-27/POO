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

// L'application V2 : la même que la V1 (dossier gui/), avec en plus
// l'écran d'accueil de chaque console (HomeMenu), d'où l'on choisit le jeu.
// Elle relie quatre choses qui ne se connaissent pas entre elles :
//   la Console (le dessin de la coque), le HomeMenu (l'accueil),
//   la Scene (l'écran du jeu de la vie) et le Game (la logique).
// Les lignes ajoutées par rapport à la V1 sont marquées "V2".
class App {
private:
    std::unique_ptr<Console> console;
    int consoleIndex = 0;             // position de la console actuelle dans la liste
    Settings settings;
    Game game;
    Screen screen;                    // écran principal (celui du haut sur la DS)
    Screen second;                    // 2e écran : l'écran tactile de la DS
    std::unique_ptr<Scene> scene;     // V2 : vide tant que le jeu de la vie n'est pas lancé
    std::unique_ptr<HomeMenu> home;   // V2 : accueil de la console (vide si elle n'en a pas encore)
    bool inHome = false;              // V2 : true quand on est sur l'accueil
    sf::RenderTexture homeImage;      // V2 : image haute définition de l'accueil
    sf::RenderTexture secondImage;    // V2 : pareil pour le 2e écran (DS)
    sf::Texture blackScreen;          // V2 : écran éteint, affiché sous l'accueil
    GameLauncher launcher;            // V2 : lance les autres jeux (chemins dans games.txt)
    ConsolePicker picker;             // écran de choix de la console au lancement
    bool picking = true;              // true tant que la console n'est pas choisie
    bool fullscreen = true;           // plein écran au lancement (F11 pour passer en fenêtre)
    sf::RenderWindow window;
    bool mouseButtonDown = false;
    Button mouseButton = Button::A;   // bouton de la console enfoncé à la souris
    // Direction tenue sur le stick de la manette : [0] = horizontale, [1] = verticale
    bool stickHeld[2] = {false, false};
    Button stickButton[2] = {Button::Left, Button::Up};

    // "Fabrique" : crée la scène demandée.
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

    void goTo(SceneId id) {
        if (id != SceneId::None) {
            scene = makeScene(id);
            scene->setScreenSize(screen.width(), screen.height());
        }
    }

    // Prépare l'écran, la scène et la fenêtre pour la console actuelle.
    void applyConsole() {
        screen.configure(console->getResolution(), console->getPalette());
        second.configure(console->getResolution(), console->getPalette());
        if (scene)
            scene->setScreenSize(screen.width(), screen.height());

        // Taille de la fenêtre : celle de la console, réduite si l'écran est trop petit.
        resizeWindow(console->getSize());
        window.setTitle("Conway " + console->getName() + " - Jeu de la vie");
    }

    // Donne à la fenêtre la taille du dessin, réduite si l'écran du PC est trop petit.
    void resizeWindow(sf::Vector2f size) {
        if (fullscreen) {             // en plein écran, la fenêtre garde la taille de l'écran
            fitView();
            return;
        }
        float maxHeight = sf::VideoMode::getDesktopMode().height * 0.9f;
        float scale = std::min(1.f, maxHeight / size.y);
        window.setSize({(unsigned)(size.x * scale), (unsigned)(size.y * scale)});
        fitView();
    }

    // Le joueur a validé une console sur l'écran de choix : on l'allume.
    void choose(int index) {
        consoleIndex = index;
        console = makeConsole(index);
        picking = false;
        applyConsole();
        openHome();
    }

    // V2 : la "fabrique" des accueils (même ordre que makeConsole).
    static std::unique_ptr<HomeMenu> makeHome(int index) {
        if (index == 0)
            return std::make_unique<GameBoyHome>();
        if (index == 1)
            return std::make_unique<DSHome>();
        if (index == 2)
            return std::make_unique<SwitchHome>();
        return nullptr;
    }

    // V2 : la console s'allume. Si elle a un accueil, on l'affiche ;
    // sinon on démarre directement le jeu de la vie, comme dans la V1.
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

    // V2 : l'accueil a demandé quelque chose.
    void doHomeAction(HomeAction action) {
        if (action == HomeAction::RestartLife) {
            inHome = false;
            goTo(SceneId::Boot);         // on repart de l'écran de démarrage du jeu
        }
        else if (action == HomeAction::StartLife) {
            inHome = false;
            if (!scene)
                goTo(SceneId::Boot);     // premier lancement : écran de démarrage du jeu
        }                                // sinon on reprend la partie là où elle était
        else if (action == HomeAction::StartOther) {
            // Un autre jeu : on lance son .exe, il s'ouvre dans sa propre fenêtre.
            const std::string& title = gameList()[home->getSelectedGame()].title;
            if (launcher.launch(title))
                home->showMessage(title + " est lancé", false);
            else
                home->showMessage("Jeu non installé (voir games.txt)", true);
        }
    }

    // V2 : bouton HOME (touche H) : retour à l'accueil, le jeu reste en pause.
    void pressHome() {
        if (home && !inHome && !picking) {
            home->returnHome(LIFE);
            inHome = true;
        }
    }

    // Événements pendant l'écran de choix de la console.
    // Un bouton est appuyé (au clavier ou à la manette).
    void pressButton(Button b) {
        if (picking) {
            // Écran de choix : gauche / droite pour choisir, A ou START pour allumer
            if (b == Button::Left)
                picker.move(-1);
            else if (b == Button::Right)
                picker.move(1);
            else if (b == Button::A || b == Button::Start)
                choose(picker.getSelected());
            return;
        }
        console->press(b);
        if (inHome)                                      // V2
            doHomeAction(home->onButton(b));
        else
            goTo(scene->onButton(b));
    }

    void releaseButton(Button b) {
        if (!picking)
            console->release(b);
    }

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

    // Touche TAB : on passe à la console suivante. La partie (game) et l'écran
    // en cours (scene) sont gardés : seule la console change autour.
    void switchConsole() {
        consoleIndex = (consoleIndex + 1) % CONSOLE_COUNT;
        console = makeConsole(consoleIndex);
        mouseButtonDown = false;
        applyConsole();
        openHome();                       // V2 : la nouvelle console démarre sur son accueil
    }

    // Clavier -> bouton de console. Renvoie false si la touche ne sert à rien.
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
            case sf::Keyboard::V:         b = Button::X; return true;   // X et Y : DS
            case sf::Keyboard::B:         b = Button::Y; return true;
            case sf::Keyboard::Enter:     b = Button::Start; return true;
            case sf::Keyboard::LShift:
            case sf::Keyboard::RShift:    b = Button::Select; return true;
            default:                      return false;
        }
    }

    // ----- Manette branchée au PC (Joy-Con en Bluetooth, ou n'importe quelle manette) -----

    // Numéro de bouton de la manette -> bouton de console.
    // Les numéros changent d'une manette à l'autre : chaque appui est affiché
    // dans le terminal, ce qui permet d'ajuster ce tableau avec la vraie Joy-Con.
    static bool joystickToButton(unsigned number, Button& b) {
        switch (number) {
            case 0:  b = Button::A; return true;
            case 1:  b = Button::X; return true;
            case 2:  b = Button::B; return true;
            case 3:  b = Button::Y; return true;
            case 8:  b = Button::Select; return true;   // bouton "-"
            case 9:  b = Button::Start; return true;    // bouton "+"
            default: return false;
        }
    }

    void handleJoystick(const sf::Event& e) {
        Button b;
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
            // Le stick (ou la croix) envoie une position entre -100 et 100 sur chaque axe.
            sf::Joystick::Axis axis = e.joystickMove.axis;
            float value = e.joystickMove.position;
            int k;                                  // 0 = horizontal, 1 = vertical
            if (axis == sf::Joystick::X || axis == sf::Joystick::PovX)
                k = 0;
            else if (axis == sf::Joystick::Y || axis == sf::Joystick::PovY)
                k = 1;
            else
                return;
            // Stick revenu au centre : on relâche la direction tenue
            if (std::abs(value) < 30) {
                if (stickHeld[k])
                    releaseButton(stickButton[k]);
                stickHeld[k] = false;
                return;
            }
            Button dir = k == 0 ? (value < 0 ? Button::Left : Button::Right)
                                : (value < 0 ? Button::Up : Button::Down);
            if (stickHeld[k] && stickButton[k] == dir)
                return;                             // déjà appuyé : on ne répète pas
            if (stickHeld[k])
                releaseButton(stickButton[k]);
            stickHeld[k] = true;
            stickButton[k] = dir;
            pressButton(dir);
        }
    }

    void handleEvent(const sf::Event& e) {
        Button b;
        if (e.type == sf::Event::Closed ||
            (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape))
            window.close();
        else if (e.type == sf::Event::Resized)
            fitView();
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::F11) {
            fullscreen = !fullscreen;  // F11 : plein écran <-> fenêtre
            mouseButtonDown = false;
            createWindow();
        }
        else if (e.type == sf::Event::JoystickButtonPressed || e.type == sf::Event::JoystickButtonReleased ||
                 e.type == sf::Event::JoystickMoved)
            handleJoystick(e);
        else if (picking)
            handlePickerEvent(e);
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Tab)
            switchConsole();
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::H)
            pressHome();                  // V2 : touche H = bouton HOME
        else if (e.type == sf::Event::KeyPressed && keyToButton(e.key.code, b))
            pressButton(b);
        else if (e.type == sf::Event::KeyReleased && keyToButton(e.key.code, b))
            releaseButton(b);
        else if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            // On convertit la position en pixels de la fenêtre en coordonnées de la console
            sf::Vector2f p = window.mapPixelToCoords({e.mouseButton.x, e.mouseButton.y});
            int sx, sy;
            sf::FloatRect area = console->getScreenArea();
            if (home && home->homeButtonAt(p))
                pressHome();                                  // V2 : clic sur le bouton HOME
            else if (console->buttonAt(p, b)) {
                console->press(b);
                mouseButtonDown = true;
                mouseButton = b;
                if (inHome)
                    doHomeAction(home->onButton(b));          // V2
                else
                    goTo(scene->onButton(b));
            }
            else if (inHome && area.contains(p))
                doHomeAction(home->onScreenClick(toHomeImage(p, area)));   // V2 : toucher l'écran
            else if (inHome && console->getScreenCount() == 2 && console->getSecondScreenArea().contains(p))
                doHomeAction(home->onSecondScreenClick(toHomeImage(p, console->getSecondScreenArea())));
            else if (inHome)
                doHomeAction(home->onCanvasClick(p));        // V2 : clic à côté (cartouches)
            else if (console->screenPixelAt(p, sx, sy))
                goTo(scene->onScreenClick(sx, sy));
            else if (console->secondScreenPixelAt(p, sx, sy))   // le stylet sur l'écran tactile
                goTo(scene->onSecondScreenClick(sx, sy));
        }
        else if (e.type == sf::Event::MouseButtonReleased && mouseButtonDown) {
            console->release(mouseButton);
            mouseButtonDown = false;
        }
    }

    // Garde les proportions de la console quand on redimensionne la fenêtre
    // (bandes noires sur les côtés si besoin).
    // V2 : la partie visible (la "caméra") peut être choisie par l'accueil.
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

    // Crée (ou recrée) la fenêtre : en plein écran, ou en fenêtre normale.
    // Dans les deux cas, fitView centre la console sans la déformer.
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

    // V2 : convertit un point de la fenêtre en coordonnées de l'image de l'accueil.
    sf::Vector2f toHomeImage(sf::Vector2f p, sf::FloatRect area) const {
        sf::Vector2u size = home->getDisplaySize();
        return {(p.x - area.left) * size.x / area.width, (p.y - area.top) * size.y / area.height};
    }

    // V2 : met à jour et dessine l'accueil, puis le colle à la place de l'écran de la console.
    void drawHome(float dt) {
        doHomeAction(home->update(dt));
        if (!inHome)
            return;
        homeImage.clear(sf::Color::Black);
        home->drawScreen(homeImage);
        homeImage.display();
        bool two = console->getScreenCount() == 2;
        if (two) {                                    // la DS : l'écran tactile aussi
            secondImage.clear(sf::Color::Black);
            home->drawSecondScreen(secondImage);
            secondImage.display();
        }
        home->drawConsole(window, *console, blackScreen, homeImage.getTexture(),
                          two ? &secondImage.getTexture() : nullptr);
    }

public:
    // V2 : lit games.txt. exePath = argv[0], le chemin du programme.
    void loadGames(const std::string& exePath) {
        launcher.load(std::filesystem::absolute(std::filesystem::u8path(exePath)).parent_path());
    }

    explicit App(const Settings& s) : console(makeConsole(0)), settings(s) {
        createWindow();               // on commence par l'écran de choix de la console
    }

    // La boucle principale : événements -> mise à jour -> dessin, 60 fois par seconde.
    void run() {
        sf::Clock clock;
        while (window.isOpen()) {
            sf::Event e;
            while (window.pollEvent(e))
                handleEvent(e);

            float dt = clock.restart().asSeconds();
            window.clear(sf::Color(28, 28, 34));
            if (home && !picking)
                fitView();                    // V2 : la caméra de l'accueil peut bouger
            if (picking)
                picker.draw(window);
            else if (inHome)
                drawHome(dt);                 // V2
            else {
                goTo(scene->update(dt));
                scene->draw(screen);
                if (console->getScreenCount() == 2)
                    scene->drawSecondScreen(second);
                if (home)                     // V2 : l'accueil peut ajouter des choses (cartouche)
                    home->drawGameConsole(window, *console, screen.getTexture(), second.getTexture());
                else
                    console->draw(window, screen.getTexture(), second.getTexture());
            }
            window.display();
        }
    }
};

#endif
