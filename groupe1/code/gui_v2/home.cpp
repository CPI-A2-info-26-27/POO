#ifndef HOME_CPP
#define HOME_CPP

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "../gui/buttons.cpp"
#include "../gui/console.cpp"
#include "game_keys.cpp"
#include "sound.cpp"
#include "ui.cpp"

// un jeu de l'accueil
struct GameInfo {
    std::string title;
    std::string author;
};

enum GameId { LIFE = 0, KART = 1, TUX = 2, BLOCKS = 3, GAME_COUNT = 4 };

// liste des jeux proposes sur l'accueil (nom et auteur)
inline const std::vector<GameInfo>& gameList() {
    static const std::vector<GameInfo> games = {
        {"Jeu de la vie", "Groupe 1"},
        {"SuperTuxKart", "Équipe SuperTuxKart (libre)"},
        {"SuperTux", "Équipe SuperTux (libre)"},
        {"Luanti", "Équipe Luanti (libre)"},
    };
    return games;
}

// dessine l'image d'un jeu dans le rectangle r
inline void drawGameArt(sf::RenderTarget& t, sf::FloatRect r, int game) {
    float u = r.width / 100;
    auto at = [&](float x, float y) { return sf::Vector2f(r.left + x * u, r.top + y * u); };
    auto box = [&](float x, float y, float w, float h, sf::Color c) { ui::fill(t, {r.left + x * u, r.top + y * u, w * u, h * u}, c); };

    if (game == LIFE) {
        box(0, 0, 100, 100, sf::Color(18, 24, 38));
        for (int i = 0; i < 10; i++)
            for (int j = 0; j < 10; j++)
                box(5 + i * 9, 5 + j * 9, 8, 8, sf::Color(34, 44, 66));
        const int glider[5][2] = {{4, 2}, {5, 3}, {3, 4}, {4, 4}, {5, 4}};
        for (auto& c : glider)
            box(5 + c[0] * 9, 5 + c[1] * 9, 8, 8, sf::Color(90, 230, 140));
        box(0, 72, 100, 28, sf::Color(0, 0, 0, 150));
        ui::text(t, "CONWAY", at(50, 74), (unsigned)(13 * u), sf::Color::White, ui::Align::Center);
    }
    else if (game == KART) {
        box(0, 0, 100, 55, sf::Color(90, 180, 245));
        box(0, 55, 100, 45, sf::Color(70, 170, 80));
        sf::ConvexShape road(4);
        road.setPoint(0, at(44, 55));
        road.setPoint(1, at(56, 55));
        road.setPoint(2, at(90, 100));
        road.setPoint(3, at(10, 100));
        road.setFillColor(sf::Color(70, 70, 78));
        t.draw(road);
        for (int k = 0; k < 4; k++)
            box(49, 60 + k * 10, 2, 5, sf::Color(240, 240, 240));
        for (int i = 0; i < 6; i++)
            for (int j = 0; j < 4; j++)
                box(8 + i * 5, 8 + j * 5, 5, 5, (i + j) % 2 ? sf::Color::Black : sf::Color::White);
        box(7, 8, 1.5f, 40, sf::Color(60, 60, 60));
        ui::text(t, "KART", at(68, 12), (unsigned)(14 * u), sf::Color::White, ui::Align::Center);
    }
    else if (game == TUX) {
        box(0, 0, 100, 100, sf::Color(120, 200, 250));
        t.draw(ui::circle(at(80, 18), 9 * u, sf::Color(255, 240, 150)));
        for (int i = 0; i < 10; i++)
            box(i * 10, 82, 9.5f, 18, sf::Color(170, 110, 60));
        sf::CircleShape body(20 * u, 40);
        body.setScale(1.f, 1.3f);
        body.setOrigin(20 * u, 20 * u);
        body.setPosition(at(50, 55));
        body.setFillColor(sf::Color(25, 25, 30));
        t.draw(body);
        sf::CircleShape belly(13 * u, 40);
        belly.setScale(1.f, 1.3f);
        belly.setOrigin(13 * u, 13 * u);
        belly.setPosition(at(50, 61));
        belly.setFillColor(sf::Color(245, 245, 245));
        t.draw(belly);
        t.draw(ui::circle(at(44, 40), 3 * u, sf::Color::White));
        t.draw(ui::circle(at(56, 40), 3 * u, sf::Color::White));
        t.draw(ui::circle(at(45, 40), 1.5f * u, sf::Color::Black));
        t.draw(ui::circle(at(55, 40), 1.5f * u, sf::Color::Black));
        sf::ConvexShape beak(3);
        beak.setPoint(0, at(44, 45));
        beak.setPoint(1, at(56, 45));
        beak.setPoint(2, at(50, 51));
        beak.setFillColor(sf::Color(250, 170, 30));
        t.draw(beak);
        box(36, 78, 11, 4, sf::Color(250, 170, 30));
        box(53, 78, 11, 4, sf::Color(250, 170, 30));
    }
    else if (game == BLOCKS) {
        box(0, 0, 100, 100, sf::Color(130, 190, 250));
        sf::Vector2f top = at(50, 18), left = at(18, 36), right = at(82, 36), mid = at(50, 54);
        sf::Vector2f down(0, 40 * u);
        sf::ConvexShape face(4);
        face.setPoint(0, top); face.setPoint(1, right); face.setPoint(2, mid); face.setPoint(3, left);
        face.setFillColor(sf::Color(100, 190, 70));
        t.draw(face);
        face.setPoint(0, left); face.setPoint(1, mid); face.setPoint(2, mid + down); face.setPoint(3, left + down);
        face.setFillColor(sf::Color(140, 95, 60));
        t.draw(face);
        face.setPoint(0, mid); face.setPoint(1, right); face.setPoint(2, right + down); face.setPoint(3, mid + down);
        face.setFillColor(sf::Color(110, 72, 45));
        t.draw(face);
        face.setPoint(0, left); face.setPoint(1, mid); face.setPoint(2, mid + sf::Vector2f(0, 8 * u));
        face.setPoint(3, left + sf::Vector2f(0, 8 * u));
        face.setFillColor(sf::Color(80, 160, 55));
        t.draw(face);
        face.setPoint(0, mid); face.setPoint(1, right); face.setPoint(2, right + sf::Vector2f(0, 8 * u));
        face.setPoint(3, mid + sf::Vector2f(0, 8 * u));
        face.setFillColor(sf::Color(65, 135, 45));
        t.draw(face);
    }
}

enum class HomeAction { None, StartLife, RestartLife, StartOther };

// classe abstraite pour l'accueil de chaque console (GameBoy, DS, Switch)
class HomeMenu {
public:
    virtual ~HomeMenu() = default;

    // taille de l'image de l'ecran de l'accueil
    virtual sf::Vector2u getDisplaySize() const {
        return {1280, 720};
    }

    // fait avancer les animations, renvoie ce qu'il faut faire (lancer un jeu...)
    virtual HomeAction update(float dt) = 0;

    // un bouton est appuye
    virtual HomeAction onButton(Button b) = 0;

    // clic sur l'ecran, ne fait rien par defaut
    virtual HomeAction onScreenClick(sf::Vector2f p) {
        (void)p;
        return HomeAction::None;
    }

    // dessine l'ecran
    virtual void drawScreen(sf::RenderTarget& t) = 0;

    // clic n'importe ou sur la console, ne fait rien par defaut
    virtual HomeAction onCanvasClick(sf::Vector2f p) {
        (void)p;
        return HomeAction::None;
    }

    // dessine le 2e ecran (noir par defaut)
    virtual void drawSecondScreen(sf::RenderTarget& t) {
        t.clear(sf::Color::Black);
    }

    // clic sur le 2e ecran, ne fait rien par defaut
    virtual HomeAction onSecondScreenClick(sf::Vector2f p) {
        (void)p;
        return HomeAction::None;
    }

    // colle une image dans la zone area en l'etirant
    static void pasteScreen(sf::RenderTarget& t, const sf::Texture& image, sf::FloatRect area) {
        sf::Sprite sprite(image);
        sprite.setPosition(area.left, area.top);
        sprite.setScale(area.width / image.getSize().x, area.height / image.getSize().y);
        t.draw(sprite);
    }

    // dessine la console avec les ecrans de l'accueil
    virtual void drawConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& blank,
                             const sf::Texture& top, const sf::Texture* bottom) {
        c.draw(t, blank, blank);
        pasteScreen(t, top, c.getScreenArea());
        if (bottom)
            pasteScreen(t, *bottom, c.getSecondScreenArea());
    }

    // dessine la console pendant qu'un jeu tourne
    virtual void drawGameConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& screen,
                                 const sf::Texture& second) {
        c.draw(t, screen, second);
    }

    // zone a afficher dans la fenetre (toute la console par defaut)
    virtual sf::FloatRect getCanvas(const Console& c) const {
        return {0, 0, c.getSize().x, c.getSize().y};
    }

    // true si p est sur le bouton HOME
    virtual bool homeButtonAt(sf::Vector2f p) const {
        (void)p;
        return false;
    }

    // true si p est sur une gachette, et trigger recoit laquelle
    virtual bool triggerAt(sf::Vector2f p, Pad& trigger) const {
        (void)p;
        (void)trigger;
        return false;
    }

    // note qu'une gachette est appuyee ou relachee (pour la dessiner)
    virtual void setTriggerPressed(Pad trigger, bool down) {
        (void)trigger;
        (void)down;
    }

    // appele quand le jeu externe a ete ferme
    virtual void otherGameClosed() {}

    // appele quand on revient a l'accueil depuis un jeu
    virtual void returnHome(int running) {
        (void)running;
    }

    // affiche un message
    virtual void showMessage(const std::string& text, bool error) {
        (void)text;
        (void)error;
    }

    // jeu selectionne sur l'accueil
    virtual int getSelectedGame() const = 0;
};

#endif
