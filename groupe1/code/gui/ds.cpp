#ifndef DS_CPP
#define DS_CPP

#include <map>
#include "console.cpp"

// La deuxième console : une DS, avec ses DEUX écrans.
//   - L'écran du haut affiche le jeu (comme sur la Game Boy).
//   - L'écran du bas est tactile : la souris joue le rôle du stylet.
// Comme pour la Game Boy, tout est dessiné avec des formes SFML.
class DS : public Console {
private:
    // Couleurs de la coque (blanc argenté)
    const sf::Color body{222, 224, 230};
    const sf::Color bodyEdge{188, 190, 198};
    const sf::Color bodyShadow{0, 0, 0, 70};
    const sf::Color screenFrame{40, 42, 48};
    const sf::Color hinge{170, 172, 180};
    const sf::Color dark{50, 52, 60};             // croix et boutons
    const sf::Color text{90, 92, 104};
    const sf::Color hint{140, 142, 156};          // rappel des touches du clavier

    // Position des éléments
    const sf::Vector2f dpadCenter{117, 680};
    const sf::Vector2f abxyCenter{783, 680};      // centre du losange A B X Y
    const float abxySpread = 40;                  // distance centre -> chaque bouton
    const sf::Vector2f startCenter{783, 790};
    const sf::Vector2f selectCenter{783, 830};

    // Zones cliquables de chaque bouton
    std::map<Button, sf::FloatRect> hitboxes;

    // Les boutons enfoncés sont dessinés 2 pixels plus bas et plus foncés.
    sf::Vector2f offset(Button b) const {
        return isPressed(b) ? sf::Vector2f(0, 2) : sf::Vector2f(0, 0);
    }

    sf::Color shade(sf::Color c, Button b) const {
        if (!isPressed(b))
            return c;
        return sf::Color(c.r * 3 / 4, c.g * 3 / 4, c.b * 3 / 4);
    }

    // Une des deux moitiés de la console (le couvercle ou la base).
    void drawHalf(sf::RenderTarget& t, sf::FloatRect r) const {
        t.draw(roundedRect({r.left + 5, r.top + 7, r.width, r.height}, 24, 24, 24, 24, bodyShadow));
        t.draw(roundedRect(r, 24, 24, 24, 24, bodyEdge));
        t.draw(roundedRect({r.left + 3, r.top + 3, r.width - 6, r.height - 6}, 22, 22, 22, 22, body));
    }

    // Haut-parleur : une petite grille de trous ronds.
    void drawSpeaker(sf::RenderTarget& t, sf::Vector2f center) const {
        for (int row = 0; row < 6; row++)
            for (int col = 0; col < 3; col++)
                t.draw(circle({center.x - 16 + col * 16, center.y - 40 + row * 16}, 3, bodyEdge));
    }

    // Le couvercle : écran du haut, haut-parleurs et logo.
    void drawTop(sf::RenderTarget& t, const sf::Texture& screen) const {
        drawHalf(t, {40, 20, 820, 470});
        // Grand cadre noir autour de l'écran, comme sur la vraie console
        t.draw(roundedRect({174, 44, 552, 418}, 10, 10, 10, 10, screenFrame));
        drawScreenImage(t, screen, getScreenArea(), sf::Color(0, 0, 0));
        drawSpeaker(t, {107, 250});
        drawSpeaker(t, {793, 250});
        drawLabel(t, "CONWAY DS", {450, 467}, 2.f, text);
    }

    // La charnière entre les deux moitiés, avec les gâchettes L et R (décoratives).
    void drawHinge(sf::RenderTarget& t) const {
        t.draw(roundedRect({70, 492, 760, 26}, 12, 12, 12, 12, hinge));
        t.draw(circle({120, 505}, 4, sf::Color(60, 200, 90)));     // voyant d'alimentation
        drawLabel(t, "POWER", {150, 502}, 1.f, text, false);
        drawLabel(t, "L", {60, 535}, 2.f, hint);
        drawLabel(t, "R", {840, 535}, 2.f, hint);
    }

    // La base : écran tactile, croix, A B X Y, START et SELECT.
    void drawBottom(sf::RenderTarget& t, const sf::Texture& second) const {
        drawHalf(t, {40, 520, 820, 460});
        t.draw(roundedRect({184, 550, 532, 404}, 6, 6, 6, 6, screenFrame));
        drawScreenImage(t, second, getSecondScreenArea(), sf::Color(0, 0, 0));
        drawLabel(t, "ECRAN TACTILE (SOURIS)", {450, 960}, 1.f, hint);
        drawDpad(t);
        drawFaceButton(t, Button::X, abxyCenter + sf::Vector2f(0, -abxySpread), "X", "(V)");
        drawFaceButton(t, Button::A, abxyCenter + sf::Vector2f(abxySpread, 0), "A", "(X)");
        drawFaceButton(t, Button::B, abxyCenter + sf::Vector2f(0, abxySpread), "B", "(C)");
        drawFaceButton(t, Button::Y, abxyCenter + sf::Vector2f(-abxySpread, 0), "Y", "(B)");
        drawSmallButton(t, Button::Start, startCenter, "START", "(ENTREE)");
        drawSmallButton(t, Button::Select, selectCenter, "SELECT", "(SHIFT)");
    }

    void drawDpad(sf::RenderTarget& t) const {
        t.draw(circle(dpadCenter, 52, bodyEdge));     // creux autour de la croix
        const float arm = 30, len = 90;
        sf::RectangleShape h({len, arm}), v({arm, len});
        h.setFillColor(dark);
        v.setFillColor(dark);
        h.setPosition(dpadCenter.x - len / 2, dpadCenter.y - arm / 2);
        v.setPosition(dpadCenter.x - arm / 2, dpadCenter.y - len / 2);
        t.draw(h);
        t.draw(v);
        const Button dirs[4] = {Button::Up, Button::Down, Button::Left, Button::Right};
        for (Button b : dirs)
            if (isPressed(b)) {
                sf::FloatRect r = hitboxes.at(b);
                sf::RectangleShape p({r.width - 6, r.height - 6});
                p.setPosition(r.left + 3, r.top + 3);
                p.setFillColor(sf::Color(90, 92, 104));
                t.draw(p);
            }
        drawLabel(t, "(FLECHES)", {dpadCenter.x, dpadCenter.y + 62}, 1.f, hint);
    }

    // Un des 4 boutons ronds A, B, X, Y (lettre gravée sur le bouton).
    void drawFaceButton(sf::RenderTarget& t, Button b, sf::Vector2f c, const std::string& label,
                        const std::string& key) const {
        t.draw(circle(c + sf::Vector2f(0, 3), 17, bodyEdge));       // ombre
        t.draw(circle(c + offset(b), 17, shade(dark, b)));
        drawLabel(t, label, c + offset(b) + sf::Vector2f(0, -7), 2.f, sf::Color(220, 222, 230));
        drawLabel(t, key, {c.x, c.y + 20}, 1.f, hint);
    }

    // START et SELECT : deux petits boutons ronds sous le losange.
    void drawSmallButton(sf::RenderTarget& t, Button b, sf::Vector2f c, const std::string& label,
                         const std::string& key) const {
        t.draw(circle(c + offset(b), 9, shade(dark, b)));
        drawLabel(t, label, {c.x + 16, c.y - 6}, 1.f, text, false);
        drawLabel(t, key, {c.x + 16, c.y + 3}, 1.f, hint, false);
    }

public:
    DS() {
        const float arm = 30;
        float cx = dpadCenter.x, cy = dpadCenter.y;
        hitboxes[Button::Up]    = {cx - arm / 2, cy - 45, arm, 30};
        hitboxes[Button::Down]  = {cx - arm / 2, cy + 15, arm, 30};
        hitboxes[Button::Left]  = {cx - 45, cy - arm / 2, 30, arm};
        hitboxes[Button::Right] = {cx + 15, cy - arm / 2, 30, arm};
        // Losange A B X Y : X en haut, A à droite, B en bas, Y à gauche
        const Button face[4] = {Button::X, Button::A, Button::B, Button::Y};
        const sf::Vector2f dir[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        for (int k = 0; k < 4; k++) {
            sf::Vector2f c = abxyCenter + dir[k] * abxySpread;
            hitboxes[face[k]] = {c.x - 19, c.y - 19, 38, 38};
        }
        hitboxes[Button::Start]  = {startCenter.x - 12, startCenter.y - 12, 24, 24};
        hitboxes[Button::Select] = {selectCenter.x - 12, selectCenter.y - 12, 24, 24};
    }

    std::string getName() const override {
        return "DS";
    }

    sf::Vector2f getSize() const override {
        return {900, 1000};
    }

    sf::Vector2i getResolution() const override {
        return {256, 192};            // la vraie résolution de chaque écran de la DS
    }

    Palette getPalette() const override {
        // Des bleus froids d'écran rétroéclairé, du plus clair au plus foncé.
        return {{sf::Color(240, 244, 250), sf::Color(196, 212, 232),
                 sf::Color(70, 110, 180), sf::Color(20, 30, 60)}};
    }

    sf::FloatRect getScreenArea() const override {
        return {194, 60, 512, 384};   // écran du haut, 256x192 agrandi 2 fois
    }

    int getScreenCount() const override {
        return 2;
    }

    sf::FloatRect getSecondScreenArea() const override {
        return {194, 560, 512, 384};  // écran tactile du bas
    }

    void draw(sf::RenderTarget& t, const sf::Texture& screen, const sf::Texture& second) const override {
        drawTop(t, screen);
        drawBottom(t, second);
        drawHinge(t);
    }

    bool buttonAt(sf::Vector2f p, Button& result) const override {
        for (const auto& entry : hitboxes)
            if (entry.second.contains(p)) {
                result = entry.first;
                return true;
            }
        return false;
    }
};

#endif
