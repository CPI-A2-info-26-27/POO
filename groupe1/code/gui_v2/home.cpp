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

// ----- Les jeux proposés sur l'écran d'accueil -----

// Un jeu de la liste. Le jeu de la vie est le nôtre ; les autres sont des jeux
// libres (open source) installés sur le PC et lancés à part (étape E).
struct GameInfo {
    std::string title;       // nom affiché
    std::string author;      // éditeur / équipe, affiché sous le nom
};

// Identifiant de chaque jeu (même ordre que gameList()).
enum GameId { LIFE = 0, KART = 1, TUX = 2, BLOCKS = 3, GAME_COUNT = 4 };

inline const std::vector<GameInfo>& gameList() {
    static const std::vector<GameInfo> games = {
        {"Jeu de la vie", "Groupe 1"},
        {"SuperTuxKart", "Équipe SuperTuxKart (libre)"},
        {"SuperTux", "Équipe SuperTux (libre)"},
        {"Luanti", "Équipe Luanti (libre)"},
    };
    return games;
}

// Dessine l'image (la "jaquette") d'un jeu dans le carré r.
// Tout est dessiné avec des formes simples : aucune image copiée.
inline void drawGameArt(sf::RenderTarget& t, sf::FloatRect r, int game) {
    float u = r.width / 100;                       // 1 unité = 1 % de la largeur du carré
    auto at = [&](float x, float y) { return sf::Vector2f(r.left + x * u, r.top + y * u); };
    auto box = [&](float x, float y, float w, float h, sf::Color c) { ui::fill(t, {r.left + x * u, r.top + y * u, w * u, h * u}, c); };

    if (game == LIFE) {
        // Fond sombre et une grille avec un "planeur" (le motif le plus connu du jeu de la vie)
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
        // Ciel, route en perspective et drapeau à damier
        box(0, 0, 100, 55, sf::Color(90, 180, 245));
        box(0, 55, 100, 45, sf::Color(70, 170, 80));
        sf::ConvexShape road(4);
        road.setPoint(0, at(44, 55));
        road.setPoint(1, at(56, 55));
        road.setPoint(2, at(90, 100));
        road.setPoint(3, at(10, 100));
        road.setFillColor(sf::Color(70, 70, 78));
        t.draw(road);
        for (int k = 0; k < 4; k++)                  // pointillés au milieu de la route
            box(49, 60 + k * 10, 2, 5, sf::Color(240, 240, 240));
        for (int i = 0; i < 6; i++)                  // drapeau à damier
            for (int j = 0; j < 4; j++)
                box(8 + i * 5, 8 + j * 5, 5, 5, (i + j) % 2 ? sf::Color::Black : sf::Color::White);
        box(7, 8, 1.5f, 40, sf::Color(60, 60, 60));
        ui::text(t, "KART", at(68, 12), (unsigned)(14 * u), sf::Color::White, ui::Align::Center);
    }
    else if (game == TUX) {
        // Ciel, sol en briques et un pingouin
        box(0, 0, 100, 100, sf::Color(120, 200, 250));
        t.draw(ui::circle(at(80, 18), 9 * u, sf::Color(255, 240, 150)));
        for (int i = 0; i < 10; i++)
            box(i * 10, 82, 9.5f, 18, sf::Color(170, 110, 60));
        sf::CircleShape body(20 * u, 40);            // corps noir (ovale)
        body.setScale(1.f, 1.3f);
        body.setOrigin(20 * u, 20 * u);
        body.setPosition(at(50, 55));
        body.setFillColor(sf::Color(25, 25, 30));
        t.draw(body);
        sf::CircleShape belly(13 * u, 40);           // ventre blanc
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
        box(36, 78, 11, 4, sf::Color(250, 170, 30));  // pattes
        box(53, 78, 11, 4, sf::Color(250, 170, 30));
    }
    else if (game == BLOCKS) {
        // Un bloc d'herbe en 3D (vue isométrique) sur un ciel bleu
        box(0, 0, 100, 100, sf::Color(130, 190, 250));
        sf::Vector2f top = at(50, 18), left = at(18, 36), right = at(82, 36), mid = at(50, 54);
        sf::Vector2f down(0, 40 * u);
        sf::ConvexShape face(4);
        face.setPoint(0, top); face.setPoint(1, right); face.setPoint(2, mid); face.setPoint(3, left);
        face.setFillColor(sf::Color(100, 190, 70));                   // dessus : herbe
        t.draw(face);
        face.setPoint(0, left); face.setPoint(1, mid); face.setPoint(2, mid + down); face.setPoint(3, left + down);
        face.setFillColor(sf::Color(140, 95, 60));                     // côté gauche : terre
        t.draw(face);
        face.setPoint(0, mid); face.setPoint(1, right); face.setPoint(2, right + down); face.setPoint(3, mid + down);
        face.setFillColor(sf::Color(110, 72, 45));                     // côté droit : terre à l'ombre
        t.draw(face);
        face.setPoint(0, left); face.setPoint(1, mid); face.setPoint(2, mid + sf::Vector2f(0, 8 * u));
        face.setPoint(3, left + sf::Vector2f(0, 8 * u));
        face.setFillColor(sf::Color(80, 160, 55));                     // herbe qui déborde à gauche
        t.draw(face);
        face.setPoint(0, mid); face.setPoint(1, right); face.setPoint(2, right + sf::Vector2f(0, 8 * u));
        face.setPoint(3, mid + sf::Vector2f(0, 8 * u));
        face.setFillColor(sf::Color(65, 135, 45));
        t.draw(face);
    }
}

// ----- L'écran d'accueil d'une console -----

// Ce que l'accueil demande à l'application.
// StartLife   : lancer (ou reprendre) le jeu de la vie
// RestartLife : relancer le jeu de la vie depuis le début (cartouche réinsérée)
// StartOther  : lancer un autre jeu (étape E)
enum class HomeAction { None, StartLife, RestartLife, StartOther };

// Classe abstraite : l'écran d'accueil d'une console (V2).
// Chaque console a le sien (Switch, DS, Game Boy), avec ses animations.
// Il est dessiné dans une image haute définition (getDisplaySize), que
// l'application colle ensuite à la place de l'écran de la console.
class HomeMenu {
public:
    virtual ~HomeMenu() = default;

    // Taille de l'image dessinée (1280 x 720 pour la Switch).
    virtual sf::Vector2u getDisplaySize() const {
        return {1280, 720};
    }

    // Appelée à chaque image (dt en secondes). Renvoie une action à la fin d'une animation.
    virtual HomeAction update(float dt) = 0;

    // Un bouton de la console est appuyé.
    virtual HomeAction onButton(Button b) = 0;

    // Clic (ou doigt) sur l'écran, en coordonnées de l'image (0..1280, 0..720).
    virtual HomeAction onScreenClick(sf::Vector2f p) {
        (void)p;
        return HomeAction::None;
    }

    // Dessine l'écran d'accueil.
    virtual void drawScreen(sf::RenderTarget& t) = 0;

    // Clic de la souris ailleurs que sur un écran ou un bouton (coordonnées du dessin).
    virtual HomeAction onCanvasClick(sf::Vector2f p) {
        (void)p;
        return HomeAction::None;
    }

    // 2e écran (l'écran tactile de la DS). Par défaut : éteint.
    virtual void drawSecondScreen(sf::RenderTarget& t) {
        t.clear(sf::Color::Black);
    }

    // Toucher sur le 2e écran, en coordonnées de l'image.
    virtual HomeAction onSecondScreenClick(sf::Vector2f p) {
        (void)p;
        return HomeAction::None;
    }

    // Colle une image haute définition à la place d'un écran de la coque.
    static void pasteScreen(sf::RenderTarget& t, const sf::Texture& image, sf::FloatRect area) {
        sf::Sprite sprite(image);
        sprite.setPosition(area.left, area.top);
        sprite.setScale(area.width / image.getSize().x, area.height / image.getSize().y);
        t.draw(sprite);
    }

    // Dessine la coque de la console avec les images de l'accueil dans ses écrans.
    //   blank  : écran éteint, de la résolution de la console (pour la coque de la V1)
    //   top    : image du 1er écran ; bottom : image du 2e écran (nullptr s'il n'y en a pas)
    // Une console peut redéfinir cette méthode pour animer sa coque
    // (Joy-Con qui s'accrochent, couvercle de la DS qui s'ouvre...).
    virtual void drawConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& blank,
                             const sf::Texture& top, const sf::Texture* bottom) {
        c.draw(t, blank, blank);
        pasteScreen(t, top, c.getScreenArea());
        if (bottom)
            pasteScreen(t, *bottom, c.getSecondScreenArea());
    }

    // Pendant le jeu de la vie : dessine la coque (par défaut, comme dans la V1).
    // La Game Boy s'en sert pour garder la cartouche dans la console.
    virtual void drawGameConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& screen,
                                 const sf::Texture& second) {
        c.draw(t, screen, second);
    }

    // Partie du dessin à afficher dans la fenêtre (la "caméra").
    // Par défaut : la console seule. La Game Boy l'agrandit pour montrer ses cartouches.
    virtual sf::FloatRect getCanvas(const Console& c) const {
        return {0, 0, c.getSize().x, c.getSize().y};
    }

    // Le bouton HOME de la coque est-il sous la souris ?
    virtual bool homeButtonAt(sf::Vector2f p) const {
        (void)p;
        return false;
    }

    // V3 : une gâchette du dessus (L, ZL, R, ZR) est-elle sous la souris ?
    // Seule la Switch en a ; les autres consoles répondent false.
    virtual bool triggerAt(sf::Vector2f p, Pad& trigger) const {
        (void)p;
        (void)trigger;
        return false;
    }

    // V3 : une gâchette est enfoncée ou relâchée (pour la dessiner enfoncée).
    virtual void setTriggerPressed(Pad trigger, bool down) {
        (void)trigger;
        (void)down;
    }

    // V3 : un autre jeu (affiché dans l'écran) vient de se fermer.
    virtual void otherGameClosed() {}

    // Le joueur revient à l'accueil depuis un jeu (bouton HOME).
    // running = le jeu qui reste en pause en arrière-plan.
    virtual void returnHome(int running) {
        (void)running;
    }

    // Affiche un court message (ex : "Jeu non installé"). error = true pour une erreur.
    virtual void showMessage(const std::string& text, bool error) {
        (void)text;
        (void)error;
    }

    // Le jeu choisi sur l'accueil.
    virtual int getSelectedGame() const = 0;
};

#endif
