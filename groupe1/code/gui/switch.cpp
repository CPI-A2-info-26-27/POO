#ifndef SWITCH_CPP
#define SWITCH_CPP

#include <map>
#include "console.cpp"

// La troisième console : une Switch.
//   - Au milieu, la tablette noire avec un grand écran 16:9 en couleur.
//   - À gauche, la Joy-Con bleue : les 4 flèches et le bouton "-" (SELECT).
//   - À droite, la Joy-Con rouge : A B X Y et le bouton "+" (START).
// Les sticks, la touche HOME et la touche de capture sont décoratifs.
// Une vraie manette branchée au PC marche aussi (voir App::handleJoystick).
class Switch : public Console {
private:
    // Couleurs
    const sf::Color blue{0, 175, 215};             // Joy-Con gauche
    const sf::Color red{255, 75, 85};              // Joy-Con droite
    const sf::Color tablet{38, 38, 42};
    const sf::Color bezel{20, 20, 22};
    const sf::Color button{45, 45, 50};            // boutons et sticks
    const sf::Color text{230, 230, 235};
    const sf::Color hint{20, 40, 60};              // rappel des touches du clavier

    // Position des éléments
    const sf::Vector2f arrowsCenter{95, 330};      // les 4 flèches (Joy-Con gauche)
    const sf::Vector2f leftStick{95, 180};
    const sf::Vector2f faceCenter{1225, 180};      // A B X Y (Joy-Con droite)
    const sf::Vector2f rightStick{1225, 330};
    const sf::Vector2f minusCenter{145, 60};       // "-" = SELECT
    const sf::Vector2f plusCenter{1175, 60};       // "+" = START
    const float spread = 36;                       // distance centre -> chaque bouton rond

    // Zones cliquables de chaque bouton
    std::map<Button, sf::FloatRect> hitboxes;

    // Les boutons enfoncés sont dessinés 2 pixels plus bas et plus clairs.
    sf::Vector2f offset(Button b) const {
        return isPressed(b) ? sf::Vector2f(0, 2) : sf::Vector2f(0, 0);
    }

    sf::Color shade(sf::Color c, Button b) const {
        if (!isPressed(b))
            return c;
        return sf::Color(c.r + 40, c.g + 40, c.b + 40);
    }

    // Une Joy-Con : un rectangle arrondi seulement du côté extérieur.
    void drawJoyCon(sf::RenderTarget& t, sf::FloatRect r, sf::Color color, bool left) const {
        float big = 70, small = 4;
        float tl = left ? big : small, bl = left ? big : small;
        float tr = left ? small : big, br = left ? small : big;
        t.draw(roundedRect({r.left + 4, r.top + 6, r.width, r.height}, tl, tr, br, bl, sf::Color(0, 0, 0, 70)));
        t.draw(roundedRect(r, tl, tr, br, bl, color));
    }

    void drawStick(sf::RenderTarget& t, sf::Vector2f c) const {
        t.draw(circle(c, 30, sf::Color(25, 25, 28)));
        t.draw(circle(c, 24, button));
        t.draw(circle(c, 18, sf::Color(60, 60, 66)));
    }

    // Un bouton rond avec son nom dessus (flèche ou lettre).
    void drawRoundButton(sf::RenderTarget& t, Button b, sf::Vector2f c, const std::string& label) const {
        t.draw(circle(c + sf::Vector2f(0, 2), 16, sf::Color(0, 0, 0, 60)));     // ombre
        t.draw(circle(c + offset(b), 16, shade(button, b)));
        drawLabel(t, label, c + offset(b) + sf::Vector2f(0, -4), 1.5f, text);
    }

    // Les boutons "-" et "+" : petits et plats.
    void drawSmallButton(sf::RenderTarget& t, Button b, sf::Vector2f c, bool plus) const {
        sf::RectangleShape bar({18, 5});
        bar.setOrigin(9, 2.5f);
        bar.setPosition(c + offset(b));
        bar.setFillColor(shade(button, b));
        t.draw(bar);
        if (plus) {
            bar.setRotation(90);
            t.draw(bar);
        }
    }

    void drawLeftJoyCon(sf::RenderTarget& t) const {
        drawJoyCon(t, {20, 20, 150, 580}, blue, true);
        drawSmallButton(t, Button::Select, minusCenter, false);
        drawLabel(t, "(SHIFT)", {minusCenter.x - 10, minusCenter.y + 12}, 1.f, hint);
        drawStick(t, leftStick);
        drawRoundButton(t, Button::Up, arrowsCenter + sf::Vector2f(0, -spread), "^");
        drawRoundButton(t, Button::Down, arrowsCenter + sf::Vector2f(0, spread), "~");
        drawRoundButton(t, Button::Left, arrowsCenter + sf::Vector2f(-spread, 0), "<");
        drawRoundButton(t, Button::Right, arrowsCenter + sf::Vector2f(spread, 0), ">");
        drawLabel(t, "(FLECHES)", {arrowsCenter.x, arrowsCenter.y + 62}, 1.f, hint);
        // Touche de capture (décorative)
        sf::RectangleShape capture({20, 20});
        capture.setPosition(110, 450);
        capture.setFillColor(button);
        t.draw(capture);
    }

    void drawRightJoyCon(sf::RenderTarget& t) const {
        drawJoyCon(t, {1150, 20, 150, 580}, red, false);
        drawSmallButton(t, Button::Start, plusCenter, true);
        drawLabel(t, "(ENTREE)", {plusCenter.x + 12, plusCenter.y + 14}, 1.f, hint);
        drawRoundButton(t, Button::X, faceCenter + sf::Vector2f(0, -spread), "X");
        drawRoundButton(t, Button::A, faceCenter + sf::Vector2f(spread, 0), "A");
        drawRoundButton(t, Button::B, faceCenter + sf::Vector2f(0, spread), "B");
        drawRoundButton(t, Button::Y, faceCenter + sf::Vector2f(-spread, 0), "Y");
        drawLabel(t, "A(X) B(C) X(V) Y(B)", {faceCenter.x, faceCenter.y + 62}, 1.f, hint);
        drawStick(t, rightStick);
        // Touche HOME (décorative) : un rond gris avec une petite maison
        t.draw(circle({1200, 460}, 14, sf::Color(70, 70, 76)));
        drawLabel(t, "H", {1200, 455}, 1.5f, text);
    }

    void drawTablet(sf::RenderTarget& t, const sf::Texture& screen) const {
        t.draw(roundedRect({170, 20, 980, 580}, 6, 6, 6, 6, tablet));
        t.draw(roundedRect({178, 28, 964, 564}, 4, 4, 4, 4, bezel));
        drawScreenImage(t, screen, getScreenArea(), sf::Color(0, 0, 0));
        drawLabel(t, "CONWAY SWITCH", {660, 580}, 1.f, sf::Color(120, 120, 128));
    }

public:
    Switch() {
        // Flèches : 4 boutons ronds en croix
        const Button arrows[4] = {Button::Up, Button::Right, Button::Down, Button::Left};
        // A B X Y : X en haut, A à droite, B en bas, Y à gauche
        const Button face[4] = {Button::X, Button::A, Button::B, Button::Y};
        const sf::Vector2f dir[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        for (int k = 0; k < 4; k++) {
            sf::Vector2f a = arrowsCenter + dir[k] * spread;
            sf::Vector2f f = faceCenter + dir[k] * spread;
            hitboxes[arrows[k]] = {a.x - 18, a.y - 18, 36, 36};
            hitboxes[face[k]] = {f.x - 18, f.y - 18, 36, 36};
        }
        hitboxes[Button::Select] = {minusCenter.x - 16, minusCenter.y - 12, 32, 24};
        hitboxes[Button::Start]  = {plusCenter.x - 16, plusCenter.y - 16, 32, 32};
    }

    std::string getName() const override {
        return "SWITCH";
    }

    sf::Vector2f getSize() const override {
        return {1320, 620};
    }

    sf::Vector2i getResolution() const override {
        return {320, 180};            // format 16:9, agrandi 3 fois à l'affichage
    }

    Palette getPalette() const override {
        // Un écran en couleur : fond blanc, bleu et rouge des Joy-Con, texte presque noir.
        return {{sf::Color(245, 246, 250), sf::Color(120, 210, 235),
                 sf::Color(230, 50, 65), sf::Color(25, 28, 40)}};
    }

    sf::FloatRect getScreenArea() const override {
        return {180, 30, 960, 540};
    }

    void draw(sf::RenderTarget& t, const sf::Texture& screen, const sf::Texture&) const override {
        drawLeftJoyCon(t);
        drawRightJoyCon(t);
        drawTablet(t, screen);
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
