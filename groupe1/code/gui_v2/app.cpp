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
    GameWindow gameWindow;            // V3 : un autre jeu affiché dans l'écran de la console
    bool inOtherGame = false;         // V3 : true pendant qu'un autre jeu tourne dans l'écran
    std::string otherTitle;           // V3 : nom de ce jeu
    bool mouseTriggerDown = false;    // V3 : une gâchette est tenue à la souris
    Pad mouseTrigger = Pad::L;
    ConsolePicker picker;             // écran de choix de la console au lancement
    bool picking = true;              // true tant que la console n'est pas choisie
    bool fullscreen = true;           // plein écran au lancement (F11 pour passer en fenêtre)
    sf::RenderWindow window;
    bool mouseButtonDown = false;
    Button mouseButton = Button::A;   // bouton de la console enfoncé à la souris
    // Direction tenue sur le stick de la manette : [0] = horizontale, [1] = verticale
    bool stickHeld[2] = {false, false};
    Button stickButton[2] = {Button::Left, Button::Up};
    float stickTime[2] = {0, 0};      // V3 : depuis quand la direction est tenue (pour répéter)
    float stickNext[2] = {0, 0};      // V3 : à quel moment (stickTime) faire le prochain pas
    int stickSide[2] = {0, 0};        // V3 : stick gauche : -1, 0 ou +1 sur chaque axe
    int povSide[2] = {0, 0};          // V3 : croix : -1, 0 ou +1 sur chaque axe
    int padId = -1;                   // V3 : numéro SFML de la manette choisie (-1 = aucune)
    float comboTime = 0;              // V3 : depuis quand - et + sont tenus ensemble
    // V3 : les sons du jeu de la vie
    SceneId currentId = SceneId::None;  // l'écran du jeu de la vie affiché en ce moment
    int lastGeneration = -1;            // dernière génération qui a fait "bip"
    float blipClock = 0;                // temps depuis le dernier bip (secondes)
    float muteMessageTime = 0;          // temps restant d'affichage de "SON COUPE"
    bool muted = false;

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
            currentId = id;                                  // V3 : pour les sons
            if (id == SceneId::Boot)
                SoundBank::get().playJingle();               // V3 : jingle de l'écran CONWAY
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
            const std::string& title = gameList()[home->getSelectedGame()].title;
            // V3 : le jeu s'affiche DANS l'écran de la console (sur la DS : l'écran du haut)
            std::filesystem::path exe = launcher.pathOf(title);
            sf::Vector2i topLeft, size;
            screenPixels(topLeft, size);
            if (exe.empty())
                home->showMessage("Jeu non installé (voir games.txt)", true);
            else if (gameWindow.start(exe, window.getSystemHandle(), title, topLeft, size, launcher.optionsOf(title))) {
                inOtherGame = true;
                otherTitle = title;
            }
            // Hors Windows : on lance son .exe, il s'ouvre dans sa propre fenêtre.
            else if (launcher.launch(title))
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
        if (inOtherGame) {                               // V3 : le bouton va au jeu
            console->press(b);
            gameWindow.pressButton(toPad(b));
            return;
        }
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
        if (inOtherGame)                                 // V3
            gameWindow.releaseButton(toPad(b));
    }

    // V3 : une gâchette (L, ZL, R, ZR) est enfoncée / relâchée pendant un autre jeu.
    void pressTrigger(Pad p, bool down) {
        home->setTriggerPressed(p, down);                // dessin : la gâchette s'enfonce
        if (down)
            gameWindow.pressButton(p);
        else
            gameWindow.releaseButton(p);
    }

    // V3 : numéro de bouton de la manette -> bouton de la Switch, gâchettes comprises.
    // Les numéros seront à vérifier avec la vraie Joy-Con (ils s'affichent dans le terminal).
    // (ZL et ZR ne sont pas des boutons pour BetterJoy mais l'axe Z : voir handleOtherGameEvent.)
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

    // V3 : événements pendant un autre jeu. Le clavier va directement au jeu (il a le focus).
    // Ici on ne reçoit que les clics sur la coque, et la manette.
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
                gameWindow.close();                  // HOME : on ferme le jeu, retour à l'accueil
            else if (console->getScreenCount() == 2 && console->getSecondScreenArea().contains(p))
                gameWindow.close();                  // DS : toucher l'écran du bas = revenir
            else if (home->triggerAt(p, trigger)) {
                pressTrigger(trigger, true);
                mouseTriggerDown = true;
                mouseTrigger = trigger;
            }
            else if (console->buttonAt(p, b)) {
                pressButton(b);                      // la touche du jeu reste enfoncée...
                mouseButtonDown = true;
                mouseButton = b;
            }
        }
        else if (e.type == sf::Event::MouseButtonReleased && mouseTriggerDown) {
            pressTrigger(mouseTrigger, false);
            mouseTriggerDown = false;
        }
        else if (e.type == sf::Event::MouseButtonReleased && mouseButtonDown) {
            releaseButton(mouseButton);              // ... jusqu'à ce qu'on relâche la souris
            mouseButtonDown = false;
        }
        // La manette : SFML la lit même quand le jeu a le focus. Les 3 jeux lisent eux-mêmes
        // la manette : on ne fait rien, sinon chaque bouton compterait deux fois.
        // Pour un jeu qui ne sait pas le faire (joystickToGame), elle passe par la table.
        else if (gameWindow.joystickToGame()) {
            Pad pad;
            if (e.type == sf::Event::JoystickMoved && (int)e.joystickMove.joystickId == padId &&
                e.joystickMove.axis == sf::Joystick::Z) {
                // ZL et ZR arrivent sur un seul axe Z : ZL pousse vers +, ZR vers -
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
                handleJoystick(e);                   // le stick = la croix
        }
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

    // V3 : les Joy-Con passent par le programme BetterJoy, qui les réunit en UNE manette
    // Xbox "virtuelle". On choisit donc la manette dont le nom contient "Xbox" (ou dont le
    // fabricant est Microsoft, numéro 0x45E), et on ignore les autres (les Joy-Con "bruts").
    // Son numéro peut changer : on la recherche à chaque branchement / débranchement.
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

    // Numéro de bouton de la manette Xbox de BetterJoy -> bouton de console.
    // (Relevé avec les vrais Joy-Con ; chaque appui s'affiche aussi dans le terminal.)
    static bool joystickToButton(unsigned number, Button& b) {
        switch (number) {
            case 1:  b = Button::A; return true;        // A : valider
            case 0:  b = Button::B; return true;        // B : retour
            case 3:  b = Button::X; return true;
            case 2:  b = Button::Y; return true;
            case 6:  b = Button::Select; return true;   // bouton "-"
            case 7:  b = Button::Start; return true;    // bouton "+"
            default: return false;                      // L = 4, R = 5, clic stick droit = 9 : rien
        }
    }

    // V3 : répétition quand on garde le stick (ou la croix) penché, comme sur une vraie
    // console : 1er pas à l'appui, 2e pas à 0,4 s, puis un pas toutes les 0,15 s.
    void repeatStick(float dt) {
        for (int k = 0; k < 2; k++) {
            if (!stickHeld[k] || inOtherGame)
                continue;
            stickTime[k] += dt;
            if (stickTime[k] >= stickNext[k]) {
                stickNext[k] += 0.15f;           // le pas d'après
                releaseButton(stickButton[k]);
                pressButton(stickButton[k]);
            }
        }
    }

    // V3 : bouton HOME de secours : - et + tenus ensemble 1 seconde.
    // (Le vrai bouton HOME des Joy-Con n'est pas transmis par BetterJoy.)
    // SFML lit la manette même quand le jeu a le focus : ça marche aussi pendant un jeu.
    void checkHomeCombo(float dt) {
        bool both = padId >= 0 && sf::Joystick::isButtonPressed(padId, 6) &&
                    sf::Joystick::isButtonPressed(padId, 7);
        if (!both) {
            comboTime = 0;
            return;
        }
        float before = comboTime;
        comboTime += dt;
        if (before < 1 && comboTime >= 1) {          // une seule fois par appui
            if (inOtherGame)
                gameWindow.close();                  // le jeu se ferme, retour à l'accueil
            else
                pressHome();
        }
    }

    void handleJoystick(const sf::Event& e) {
        Button b;
        // On n'écoute que la manette choisie (findPad)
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
            // Le stick (ou la croix) envoie une position entre -100 et 100 sur chaque axe.
            // Stick : X vers la droite = +, Y vers le haut = -.
            // Croix : PovX vers la droite = +, mais PovY vers le haut = + (sens inverse du stick).
            sf::Joystick::Axis axis = e.joystickMove.axis;
            float value = e.joystickMove.position;
            int k;                                  // 0 = horizontal, 1 = vertical
            bool pov;                               // true = croix, false = stick
            if (axis == sf::Joystick::X || axis == sf::Joystick::Y) {
                k = axis == sf::Joystick::X ? 0 : 1;
                pov = false;
            }
            else if (axis == sf::Joystick::PovX || axis == sf::Joystick::PovY) {
                k = axis == sf::Joystick::PovX ? 0 : 1;
                pov = true;
                if (axis == sf::Joystick::PovY)
                    value = -value;                 // on remet la croix dans le sens du stick
            }
            else
                return;
            // V3 : la croix et le stick sont notés à part (-1, 0 ou +1, seuil 50)...
            int side = value <= -50 ? -1 : (value >= 50 ? 1 : 0);
            (pov ? povSide : stickSide)[k] = side;
            // ... puis réunis en UNE direction par axe (la croix passe avant le stick) :
            // on n'appuie que quand cette direction change, jamais deux fois pour le même geste.
            int combined = povSide[k] != 0 ? povSide[k] : stickSide[k];
            if (combined == 0) {                    // revenu au centre : on relâche
                if (stickHeld[k])
                    releaseButton(stickButton[k]);
                stickHeld[k] = false;
                return;
            }
            Button dir = k == 0 ? (combined < 0 ? Button::Left : Button::Right)
                                : (combined < 0 ? Button::Up : Button::Down);
            if (stickHeld[k] && stickButton[k] == dir)
                return;                             // déjà appuyé : on ne répète pas ici
            if (stickHeld[k])
                releaseButton(stickButton[k]);
            stickHeld[k] = true;
            stickButton[k] = dir;
            stickTime[k] = 0;                       // V3 : pour la répétition (repeatStick) :
            stickNext[k] = 0.4f;                    // 2e pas après 0,4 s
            pressButton(dir);
        }
    }

    void handleEvent(const sf::Event& e) {
        Button b;
        // V3 : pendant un autre jeu, c'est LUI qui reçoit clavier et manette.
        // On ignore tout ici (sinon la manette ferait aussi bouger l'accueil derrière).
        if (inOtherGame) {
            handleOtherGameEvent(e);
            return;
        }
        if (e.type == sf::Event::Closed ||
            (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape))
            window.close();
        else if (e.type == sf::Event::Resized)
            fitView();
        // V3 : P aussi, car sur certains portables F11 est une touche multimédia (mise en veille)
        else if (e.type == sf::Event::KeyPressed && (e.key.code == sf::Keyboard::F11 || e.key.code == sf::Keyboard::P)) {
            fullscreen = !fullscreen;  // F11 : plein écran <-> fenêtre
            mouseButtonDown = false;
            createWindow();
        }
        else if (e.type == sf::Event::JoystickButtonPressed || e.type == sf::Event::JoystickButtonReleased ||
                 e.type == sf::Event::JoystickMoved)
            handleJoystick(e);
        else if (e.type == sf::Event::JoystickConnected || e.type == sf::Event::JoystickDisconnected)
            findPad();                    // V3 : une manette branchée / débranchée
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::M)
            toggleMute();                 // V3 : touche M = couper / remettre le son
        else if (picking)
            handlePickerEvent(e);
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Tab)
            switchConsole();
        else if (e.type == sf::Event::KeyPressed && (e.key.code == sf::Keyboard::H || e.key.code == sf::Keyboard::Pause))
            pressHome();                  // V2 : touche H = bouton HOME (V3 : Pause = HOME des Joy-Con)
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

    // V3 : un autre jeu tourne. On dessine la coque avec un écran noir,
    // et on pose la fenêtre du jeu par-dessus, pile sur l'écran.
    // V3 : le rectangle de l'écran de la console, en pixels de la fenêtre.
    // Il est en coordonnées du dessin de la console ; mapCoordsToPixel le convertit
    // (mise à l'échelle, bandes noires et plein écran compris).
    void screenPixels(sf::Vector2i& topLeft, sf::Vector2i& size) const {
        sf::FloatRect area = console->getScreenArea();
        topLeft = window.mapCoordsToPixel({area.left, area.top});
        size = window.mapCoordsToPixel({area.left + area.width, area.top + area.height}) - topLeft;
    }

    void drawOtherGame() {
        bool two = console->getScreenCount() == 2;
        if (two) {                        // la DS : l'écran du bas explique comment revenir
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
        if (gameWindow.homeKeyPressed())  // touche H = bouton HOME : on ferme le jeu
            gameWindow.close();
        if (!gameWindow.isRunning()) {    // le joueur a quitté le jeu : retour à l'accueil
            gameWindow.finish();
            inOtherGame = false;
            window.requestFocus();
            home->showMessage(otherTitle + " est fermé", false);
            home->otherGameClosed();      // ex : la Game Boy éjecte la cartouche
        }
    }

    // ----- V3 : les sons du jeu de la vie -----

    // Touche M : coupe ou remet le son, et l'affiche quelques instants.
    void toggleMute() {
        muted = SoundBank::get().toggleMute();
        muteMessageTime = 1.5f;
        if (inHome)
            home->showMessage(muted ? "Son coupé (M)" : "Son remis (M)", false);
    }

    // Appelée à chaque image : choisit les sons selon l'écran affiché.
    void updateSounds(float dt) {
        SoundBank& bank = SoundBank::get();
        bool inLife = !picking && !inHome && !inOtherGame && scene;   // on joue au jeu de la vie
        // Musique : seulement dans les menus (menu principal, réglages, fichiers)
        bool inMenus = currentId == SceneId::Menu || currentId == SceneId::Settings ||
                       currentId == SceneId::Files;
        if (inLife && inMenus)
            bank.startMusic();
        else
            bank.stopMusic();
        // Jingle : on le coupe si on quitte l'écran CONWAY avant la fin (bouton appuyé)
        if (!inLife || currentId != SceneId::Boot)
            bank.stopJingle();

        // Bips : un par nouvelle génération pendant la simulation,
        // au plus un toutes les 0,12 s (sinon, en vitesse max, ce serait un bourdonnement).
        blipClock += dt;
        int generation = game.getOrganism().getStep();
        if (!inLife || currentId != SceneId::Simulation) {
            lastGeneration = generation;              // pas de bip en arrivant sur la simulation
            return;
        }
        if (generation != lastGeneration && blipClock >= 0.12f) {
            lastGeneration = generation;
            blipClock = 0;
            // Plus il y a de cellules vivantes, plus le bip est aigu
            const std::vector<bool>& grid = game.getOrganism().getGrid(generation);
            int alive = 0;
            for (bool a : grid)
                if (a)
                    alive++;
            float ratio = grid.empty() ? 0 : (float)alive / grid.size();   // entre 0 et 1
            bank.playBlip(0.7f + 1.3f * ratio);
        }
    }

    // Bandeau "SON COUPE" / "SON REMIS" en haut de l'écran du jeu de la vie.
    void drawMuteMessage(float dt) {
        if (muteMessageTime <= 0)
            return;
        muteMessageTime -= dt;
        screen.fillRect(0, 0, screen.width(), 11, DARKEST);
        screen.drawTextCentered(2, muted ? "SON COUPE" : "SON REMIS", LIGHTEST);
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
        findPad();                            // V3 : la manette des Joy-Con, si elle est déjà là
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
            else if (inOtherGame)
                drawOtherGame();              // V3
            else if (inHome)
                drawHome(dt);                 // V2
            else {
                goTo(scene->update(dt));
                scene->draw(screen);
                drawMuteMessage(dt);          // V3
                if (console->getScreenCount() == 2)
                    scene->drawSecondScreen(second);
                if (home)                     // V2 : l'accueil peut ajouter des choses (cartouche)
                    home->drawGameConsole(window, *console, screen.getTexture(), second.getTexture());
                else
                    console->draw(window, screen.getTexture(), second.getTexture());
            }
            window.display();
            updateSounds(dt);                 // V3 : musique, jingle et bips
            repeatStick(dt);                  // V3 : stick / croix tenus = répétition
            checkHomeCombo(dt);               // V3 : - et + tenus 1 s = HOME
        }
    }
};

#endif
