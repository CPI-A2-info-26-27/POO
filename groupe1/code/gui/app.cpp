#ifndef APP_CPP
#define APP_CPP

#include <SFML/Graphics.hpp>
#include <memory>
#include "console.cpp"
#include "gameboy.cpp"
#include "scene_boot.cpp"
#include "scene_editor.cpp"
#include "scene_files.cpp"
#include "scene_menu.cpp"
#include "scene_replay.cpp"
#include "scene_settings.cpp"
#include "scene_simulation.cpp"

// L'application : la fenêtre, la boucle principale et le changement de scène.
// Elle relie trois choses qui ne se connaissent pas entre elles :
//   la Console (le dessin de la coque), la Scene (l'écran du jeu) et le Game (la logique).
class App {
private:
    std::unique_ptr<Console> console;
    int consoleIndex = 0;             // position de la console actuelle dans la liste
    Settings settings;
    Game game;
    Screen screen;
    std::unique_ptr<Scene> scene;
    sf::RenderWindow window;
    bool mouseButtonDown = false;
    Button mouseButton = Button::A;   // bouton de la console enfoncé à la souris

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

    // "Fabrique" des consoles : la liste de toutes les consoles disponibles.
    // Pour ajouter une console, on ajoute une ligne ici (et on augmente CONSOLE_COUNT).
    static const int CONSOLE_COUNT = 1;
    static std::unique_ptr<Console> makeConsole(int index) {
        switch (index) {
            default: return std::make_unique<GameBoy>();
        }
    }

    // Prépare l'écran, la scène et la fenêtre pour la console actuelle.
    void applyConsole() {
        screen.configure(console->getResolution(), console->getPalette());
        if (scene)
            scene->setScreenSize(screen.width(), screen.height());

        // Taille de la fenêtre : celle de la console, réduite si l'écran est trop petit.
        sf::Vector2f size = console->getSize();
        float maxHeight = sf::VideoMode::getDesktopMode().height * 0.9f;
        float scale = std::min(1.f, maxHeight / size.y);
        window.setSize({(unsigned)(size.x * scale), (unsigned)(size.y * scale)});
        window.setTitle("Conway " + console->getName() + " - Jeu de la vie");
        fitView();
    }

    // Touche TAB : on passe à la console suivante. La partie (game) et l'écran
    // en cours (scene) sont gardés : seule la console change autour.
    void switchConsole() {
        consoleIndex = (consoleIndex + 1) % CONSOLE_COUNT;
        console = makeConsole(consoleIndex);
        mouseButtonDown = false;
        applyConsole();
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
            case sf::Keyboard::Enter:     b = Button::Start; return true;
            case sf::Keyboard::LShift:
            case sf::Keyboard::RShift:    b = Button::Select; return true;
            default:                      return false;
        }
    }

    void handleEvent(const sf::Event& e) {
        Button b;
        if (e.type == sf::Event::Closed ||
            (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape))
            window.close();
        else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Tab)
            switchConsole();
        else if (e.type == sf::Event::KeyPressed && keyToButton(e.key.code, b)) {
            console->press(b);
            goTo(scene->onButton(b));
        }
        else if (e.type == sf::Event::KeyReleased && keyToButton(e.key.code, b))
            console->release(b);
        else if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            // On convertit la position en pixels de la fenêtre en coordonnées de la console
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
        }
        else if (e.type == sf::Event::MouseButtonReleased && mouseButtonDown) {
            console->release(mouseButton);
            mouseButtonDown = false;
        }
        else if (e.type == sf::Event::Resized)
            fitView();
    }

    // Garde les proportions de la console quand on redimensionne la fenêtre
    // (bandes noires sur les côtés si besoin).
    void fitView() {
        sf::Vector2f size = console->getSize();
        sf::Vector2u win = window.getSize();
        float sx = win.x / size.x, sy = win.y / size.y;
        float scale = std::min(sx, sy);
        float w = size.x * scale / win.x, h = size.y * scale / win.y;
        sf::View view(sf::FloatRect(0, 0, size.x, size.y));
        view.setViewport(sf::FloatRect((1 - w) / 2, (1 - h) / 2, w, h));
        window.setView(view);
    }

public:
    explicit App(const Settings& s) : console(makeConsole(0)), settings(s) {
        sf::Vector2f size = console->getSize();
        window.create(sf::VideoMode((unsigned)size.x, (unsigned)size.y),
                      "Conway - Jeu de la vie", sf::Style::Default);
        window.setFramerateLimit(60);
        applyConsole();
        goTo(SceneId::Boot);
    }

    // La boucle principale : événements -> mise à jour -> dessin, 60 fois par seconde.
    void run() {
        sf::Clock clock;
        while (window.isOpen()) {
            sf::Event e;
            while (window.pollEvent(e))
                handleEvent(e);

            goTo(scene->update(clock.restart().asSeconds()));

            scene->draw(screen);
            window.clear(sf::Color(28, 28, 34));
            console->draw(window, screen.getTexture());
            window.display();
        }
    }
};

#endif
