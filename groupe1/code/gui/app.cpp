#ifndef APP_CPP
#define APP_CPP

#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include "console.cpp"

// L'application : la fenêtre et la boucle principale.
// Étape 2 : on affiche seulement la console et un écran de test
// qui montre le dernier bouton appuyé.
class App {
private:
    std::unique_ptr<Console> console;
    Screen screen;
    sf::RenderWindow window;
    bool mouseButtonDown = false;
    Button mouseButton = Button::A;   // bouton de la console enfoncé à la souris
    std::string lastButton = "AUCUN";

    static std::string nameOf(Button b) {
        switch (b) {
            case Button::Up:     return "HAUT";
            case Button::Down:   return "BAS";
            case Button::Left:   return "GAUCHE";
            case Button::Right:  return "DROITE";
            case Button::A:      return "A";
            case Button::B:      return "B";
            case Button::Start:  return "START";
            default:             return "SELECT";
        }
    }

    void onButton(Button b) {
        lastButton = nameOf(b);
    }

    void drawTestScreen() {
        screen.clear(LIGHTEST);
        screen.drawTextCentered(30, "CONWAY", DARKEST, 3);
        screen.drawTextCentered(70, "DERNIER BOUTON :", DARK);
        screen.drawTextCentered(84, lastButton, DARKEST, 2);
        for (int s = 0; s < 4; s++)       // les 4 nuances de vert
            screen.fillRect(40 + s * 20, 120, 20, 10, (Shade)s);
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
        else if (e.type == sf::Event::KeyPressed && keyToButton(e.key.code, b)) {
            console->press(b);
            onButton(b);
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
                onButton(b);
            }
            else if (console->screenPixelAt(p, sx, sy))
                lastButton = "ECRAN " + std::to_string(sx) + "," + std::to_string(sy);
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
    explicit App(std::unique_ptr<Console> c) : console(std::move(c)) {
        // Taille de la fenêtre : celle de la console, réduite si l'écran est trop petit.
        sf::Vector2f size = console->getSize();
        float maxHeight = sf::VideoMode::getDesktopMode().height * 0.9f;
        float scale = std::min(1.f, maxHeight / size.y);
        window.create(sf::VideoMode((unsigned)(size.x * scale), (unsigned)(size.y * scale)),
                      "Conway Boy - Jeu de la vie", sf::Style::Default);
        window.setFramerateLimit(60);
        fitView();
    }

    // La boucle principale : événements -> mise à jour -> dessin, 60 fois par seconde.
    void run() {
        while (window.isOpen()) {
            sf::Event e;
            while (window.pollEvent(e))
                handleEvent(e);

            drawTestScreen();
            window.clear(sf::Color(28, 28, 34));
            console->draw(window, screen.getTexture());
            window.display();
        }
    }
};

#endif
