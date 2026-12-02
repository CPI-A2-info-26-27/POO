#ifndef DS_CPP
#define DS_CPP

#include <map>
#include "console.cpp"

// la DS : 2 ecrans, celui du bas est tactile (la souris sert de stylet)
class DS : public Console {
private:
    const sf::Color body{222, 224, 230};
    const sf::Color bodyEdge{188, 190, 198};
    const sf::Color bodyShadow{0, 0, 0, 70};
    const sf::Color screenFrame{40, 42, 48};
    const sf::Color hinge{170, 172, 180};
    const sf::Color dark{50, 52, 60};
    const sf::Color text{90, 92, 104};
    const sf::Color hint{140, 142, 156};

    const sf::Vector2f dpadCenter{117, 680};
    const sf::Vector2f abxyCenter{783, 680};
    const float abxySpread = 40;
    const sf::Vector2f startCenter{783, 790};
    const sf::Vector2f selectCenter{783, 830};

    std::map<Button, sf::FloatRect> hitboxes;

    // decale un bouton de 2 pixels vers le bas quand il est appuye
    sf::Vector2f offset(Button b) const {
        return isPressed(b) ? sf::Vector2f(0, 2) : sf::Vector2f(0, 0);
    }

    // assombrit la couleur d'un bouton quand il est appuye
    sf::Color shade(sf::Color c, Button b) const {
        if (!isPressed(b))
            return c;
        return sf::Color(c.r * 3 / 4, c.g * 3 / 4, c.b * 3 / 4);
    }

    // dessine une moitie de la DS (le boitier du haut ou du bas)
    void drawHalf(sf::RenderTarget& t, sf::FloatRect r) const {
        t.draw(roundedRect({r.left + 5, r.top + 7, r.width, r.height}, 24, 24, 24, 24, bodyShadow));
        t.draw(roundedRect(r, 24, 24, 24, 24, bodyEdge));
        t.draw(roundedRect({r.left + 3, r.top + 3, r.width - 6, r.height - 6}, 22, 22, 22, 22, body));
    }

    // dessine les petits trous du haut-parleur
    void drawSpeaker(sf::RenderTarget& t, sf::Vector2f center) const {
        for (int row = 0; row < 6; row++)
            for (int col = 0; col < 3; col++)
                t.draw(circle({center.x - 16 + col * 16, center.y - 40 + row * 16}, 3, bodyEdge));
    }

    // dessine la partie du haut avec l'ecran principal
    void drawTop(sf::RenderTarget& t, const sf::Texture& screen) const {
        drawHalf(t, {40, 20, 820, 470});
        t.draw(roundedRect({174, 44, 552, 418}, 10, 10, 10, 10, screenFrame));
        drawScreenImage(t, screen, getScreenArea(), sf::Color(0, 0, 0));
        drawSpeaker(t, {107, 250});
        drawSpeaker(t, {793, 250});
        drawLabel(t, "CONWAY DS", {450, 467}, 2.f, text);
    }

    // dessine la charniere entre les deux parties
    void drawHinge(sf::RenderTarget& t) const {
        t.draw(roundedRect({70, 492, 760, 26}, 12, 12, 12, 12, hinge));
        t.draw(circle({120, 505}, 4, sf::Color(60, 200, 90)));
        drawLabel(t, "POWER", {150, 502}, 1.f, text, false);
        drawLabel(t, "L", {60, 535}, 2.f, hint);
        drawLabel(t, "R", {840, 535}, 2.f, hint);
    }

    // dessine la partie du bas avec l'ecran tactile et les boutons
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

    // dessine la croix directionnelle
    void drawDpad(sf::RenderTarget& t) const {
        t.draw(circle(dpadCenter, 52, bodyEdge));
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

    // dessine un bouton rond (A, B, X, Y) avec sa touche clavier en dessous
    void drawFaceButton(sf::RenderTarget& t, Button b, sf::Vector2f c, const std::string& label,
                        const std::string& key) const {
        t.draw(circle(c + sf::Vector2f(0, 3), 17, bodyEdge));
        t.draw(circle(c + offset(b), 17, shade(dark, b)));
        drawLabel(t, label, c + offset(b) + sf::Vector2f(0, -7), 2.f, sf::Color(220, 222, 230));
        drawLabel(t, key, {c.x, c.y + 20}, 1.f, hint);
    }

    // dessine un petit bouton (START, SELECT)
    void drawSmallButton(sf::RenderTarget& t, Button b, sf::Vector2f c, const std::string& label,
                         const std::string& key) const {
        t.draw(circle(c + offset(b), 9, shade(dark, b)));
        drawLabel(t, label, {c.x + 16, c.y - 6}, 1.f, text, false);
        drawLabel(t, key, {c.x + 16, c.y + 3}, 1.f, hint, false);
    }

public:
    // constructeur : place les zones cliquables de chaque bouton
    DS() {
        const float arm = 30;
        float cx = dpadCenter.x, cy = dpadCenter.y;
        hitboxes[Button::Up]    = {cx - arm / 2, cy - 45, arm, 30};
        hitboxes[Button::Down]  = {cx - arm / 2, cy + 15, arm, 30};
        hitboxes[Button::Left]  = {cx - 45, cy - arm / 2, 30, arm};
        hitboxes[Button::Right] = {cx + 15, cy - arm / 2, 30, arm};
        const Button face[4] = {Button::X, Button::A, Button::B, Button::Y};
        const sf::Vector2f dir[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        for (int k = 0; k < 4; k++) {
            sf::Vector2f c = abxyCenter + dir[k] * abxySpread;
            hitboxes[face[k]] = {c.x - 19, c.y - 19, 38, 38};
        }
        hitboxes[Button::Start]  = {startCenter.x - 12, startCenter.y - 12, 24, 24};
        hitboxes[Button::Select] = {selectCenter.x - 12, selectCenter.y - 12, 24, 24};
    }

    // nom de la console
    std::string getName() const override {
        return "DS";
    }

    // taille de la console dessinee
    sf::Vector2f getSize() const override {
        return {900, 1000};
    }

    // resolution d'un ecran de DS
    sf::Vector2i getResolution() const override {
        return {256, 192};
    }

    // couleurs de l'ecran (des bleus)
    Palette getPalette() const override {
        return {{sf::Color(240, 244, 250), sf::Color(196, 212, 232),
                 sf::Color(70, 110, 180), sf::Color(20, 30, 60)}};
    }

    // position de l'ecran du haut
    sf::FloatRect getScreenArea() const override {
        return {194, 60, 512, 384};
    }

    // la DS a 2 ecrans
    int getScreenCount() const override {
        return 2;
    }

    // position de l'ecran du bas (tactile)
    sf::FloatRect getSecondScreenArea() const override {
        return {194, 560, 512, 384};
    }

    // dessine toute la DS
    void draw(sf::RenderTarget& t, const sf::Texture& screen, const sf::Texture& second) const override {
        drawTop(t, screen);
        drawBottom(t, second);
        drawHinge(t);
    }

    // cherche quel bouton est sous le point p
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
