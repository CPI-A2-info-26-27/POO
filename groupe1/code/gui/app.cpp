#ifndef APP_CPP
#define APP_CPP

#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
#include <memory>
#include "console.cpp"
#include "console_picker.cpp"
#include "scene_boot.cpp"
#include "scene_editor.cpp"
#include "scene_files.cpp"
#include "scene_menu.cpp"
#include "scene_replay.cpp"
#include "scene_settings.cpp"
#include "scene_simulation.cpp"

// l'application : fenetre, boucle principale, console et scene actuelles
class App {
private:
    std::unique_ptr<Console> console;
    int consoleIndex = 0;
    Settings settings;
    Game game;
    Screen screen;
    Screen second;
    std::unique_ptr<Scene> scene;
    ConsolePicker picker;
    bool picking = true;
    bool fullscreen = true;
    sf::RenderWindow window;
    bool mouseButtonDown = false;
    Button mouseButton = Button::A;
    bool stickHeld[2] = {false, false};
    Button stickButton[2] = {Button::Left, Button::Up};

    // fabrique des scenes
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
        }
    }

    // adapte l'ecran a la console choisie (resolution et couleurs)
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
        goTo(SceneId::Boot);
    }

    // un bouton est appuye : on le donne au selecteur de console ou a la scene actuelle
    void pressButton(Button b) {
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
        goTo(scene->onButton(b));
    }

    // un bouton est relache (pour que la console le redessine normalement)
    void releaseButton(Button b) {
        if (!picking)
            console->release(b);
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

    // numeros des boutons de la manette, a ajuster si besoin (ils s'affichent dans le terminal)
    static bool joystickToButton(unsigned number, Button& b) {
        switch (number) {
            case 0:  b = Button::A; return true;
            case 1:  b = Button::X; return true;
            case 2:  b = Button::B; return true;
            case 3:  b = Button::Y; return true;
            case 8:  b = Button::Select; return true;
            case 9:  b = Button::Start; return true;
            default: return false;
        }
    }

    // gere les evenements de la manette (boutons et croix)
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
            sf::Joystick::Axis axis = e.joystickMove.axis;
            float value = e.joystickMove.position;
            int k;
            if (axis == sf::Joystick::X || axis == sf::Joystick::PovX)
                k = 0;
            else if (axis == sf::Joystick::Y || axis == sf::Joystick::PovY)
                k = 1;
            else
                return;
            if (std::abs(value) < 30) {
                if (stickHeld[k])
                    releaseButton(stickButton[k]);
                stickHeld[k] = false;
                return;
            }
            Button dir = k == 0 ? (value < 0 ? Button::Left : Button::Right)
                                : (value < 0 ? Button::Up : Button::Down);
            if (stickHeld[k] && stickButton[k] == dir)
                return;
            if (stickHeld[k])
                releaseButton(stickButton[k]);
            stickHeld[k] = true;
            stickButton[k] = dir;
            pressButton(dir);
        }
    }

    // gere un evenement de la fenetre : fermeture, touches, clics...
    void handleEvent(const sf::Event& e) {
        Button b;
        if (e.type == sf::Event::Closed ||
            (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape))
            window.close();
        else if (e.type == sf::Event::Resized)
            fitView();
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::F11) {
            fullscreen = !fullscreen;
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
        else if (e.type == sf::Event::KeyPressed && keyToButton(e.key.code, b))
            pressButton(b);
        else if (e.type == sf::Event::KeyReleased && keyToButton(e.key.code, b))
            releaseButton(b);
        else if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f p = window.mapPixelToCoords({e.mouseButton.x, e.mouseButton.y});
            int sx, sy;
            if (console->buttonAt(p, b)) {
                console->press(b);
                mouseButtonDown = true;
                mouseButton = b;
                goTo(scene->onButton(b));
            }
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

    // garde les proportions de la console quand la fenetre change de taille (bandes noires sinon)
    void fitView() {
        sf::Vector2f size = picking ? picker.getSize() : console->getSize();
        sf::Vector2u win = window.getSize();
        float sx = win.x / size.x, sy = win.y / size.y;
        float scale = std::min(sx, sy);
        float w = size.x * scale / win.x, h = size.y * scale / win.y;
        sf::View view(sf::FloatRect(0, 0, size.x, size.y));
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

public:
    // constructeur : commence par la premiere console et ouvre la fenetre
    explicit App(const Settings& s) : console(makeConsole(0)), settings(s) {
        createWindow();
    }

    // boucle principale : evenements, update de la scene, puis dessin
    void run() {
        sf::Clock clock;
        while (window.isOpen()) {
            sf::Event e;
            while (window.pollEvent(e))
                handleEvent(e);

            float dt = clock.restart().asSeconds();
            window.clear(sf::Color(28, 28, 34));
            if (picking)
                picker.draw(window);
            else {
                goTo(scene->update(dt));
                scene->draw(screen);
                if (console->getScreenCount() == 2)
                    scene->drawSecondScreen(second);
                console->draw(window, screen.getTexture(), second.getTexture());
            }
            window.display();
        }
    }
};

#endif
