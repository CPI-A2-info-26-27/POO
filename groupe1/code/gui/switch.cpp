#ifndef SWITCH_CPP
#define SWITCH_CPP

#include <map>
#include "console.cpp"

// la Switch, ecran 16:9 en couleur avec les 2 Joy-Con
class Switch : public Console {
private:
    const sf::Color blueTop{40, 190, 225}, blueBottom{0, 140, 180};
    const sf::Color redTop{255, 100, 100}, redBottom{215, 50, 60};
    const sf::Color buttonTop{78, 78, 86}, buttonBottom{38, 38, 44};
    const sf::Color ring{22, 22, 26};
    const sf::Color icon{215, 215, 225};
    const sf::Color hint{0, 0, 0, 130};

    const sf::FloatRect leftJoyCon{10, 30, 150, 600};
    const sf::FloatRect rightJoyCon{1160, 30, 150, 600};
    const sf::FloatRect tabletRect{158, 30, 1004, 600};
    const sf::Vector2f minusCenter{130, 72};
    const sf::Vector2f leftStick{85, 185};
    const sf::Vector2f arrowsCenter{85, 350};
    const sf::Vector2f captureCenter{110, 490};
    const sf::Vector2f plusCenter{1190, 72};
    const sf::Vector2f faceCenter{1235, 185};
    const sf::Vector2f rightStick{1235, 350};
    const sf::Vector2f homeCenter{1208, 490};
    const float spread = 38;
    const float radius = 19;

    std::map<Button, sf::FloatRect> hitboxes;

    // decale un bouton de 2 pixels vers le bas quand il est appuye
    sf::Vector2f offset(Button b) const {
        return isPressed(b) ? sf::Vector2f(0, 2) : sf::Vector2f(0, 0);
    }

    // dessine le corps d'une Joy-Con avec un degrade
    void drawJoyCon(sf::RenderTarget& t, sf::FloatRect r, sf::Color top, sf::Color bottom, bool left) const {
        float big = 72, small = 3;
        float tl = left ? big : small, bl = left ? big : small;
        float tr = left ? small : big, br = left ? small : big;
        t.draw(roundedRect({r.left + 5, r.top + 8, r.width, r.height}, tl, tr, br, bl, sf::Color(0, 0, 0, 90)));
        t.draw(roundedRect({r.left, r.top - 8, r.width, 120}, tl, tr, small, small, sf::Color(30, 30, 34)));
        t.draw(gradient(roundedRect(r, tl, tr, br, bl, sf::Color::White), top, bottom));
        sf::Color shine(255, 255, 255, 45);
        t.draw(gradient(roundedRect({left ? r.left + 6 : r.left + r.width - 22, r.top + 30, 16, r.height - 60},
                                    8, 8, 8, 8, sf::Color::White), shine, sf::Color(255, 255, 255, 0)));
    }

    // dessine un bouton rond
    void drawRoundButton(sf::RenderTarget& t, Button b, sf::Vector2f c) const {
        t.draw(circle(c + sf::Vector2f(0, 1), radius + 3, ring));
        bool down = isPressed(b);
        t.draw(gradient(circle(c + offset(b), radius, sf::Color::White),
                        down ? buttonBottom : buttonTop, down ? buttonTop : buttonBottom));
    }

    // dessine une fleche (pour les boutons de direction)
    void drawArrow(sf::RenderTarget& t, sf::Vector2f c, sf::Vector2f dir) const {
        sf::Vector2f side(-dir.y, dir.x);
        sf::ConvexShape tri(3);
        tri.setPoint(0, c + dir * 7.f);
        tri.setPoint(1, c - dir * 5.f + side * 7.f);
        tri.setPoint(2, c - dir * 5.f - side * 7.f);
        tri.setFillColor(icon);
        t.draw(tri);
    }

    // dessine un stick
    void drawStick(sf::RenderTarget& t, sf::Vector2f c) const {
        t.draw(circle(c + sf::Vector2f(0, 2), 36, sf::Color(0, 0, 0, 80)));
        t.draw(circle(c, 35, ring));
        t.draw(gradient(circle(c, 29, sf::Color::White), sf::Color(90, 90, 98), sf::Color(35, 35, 40)));
        t.draw(gradient(circle(c, 21, sf::Color::White), sf::Color(40, 40, 46), sf::Color(70, 70, 78)));
    }

    // dessine le bouton - ou +
    void drawMinusPlus(sf::RenderTarget& t, Button b, sf::Vector2f c, bool plus) const {
        sf::Vector2f p = c + offset(b);
        t.draw(gradient(roundedRect({p.x - 12, p.y - 3.5f, 24, 7}, 3, 3, 3, 3, sf::Color::White),
                        buttonTop, buttonBottom));
        if (plus)
            t.draw(gradient(roundedRect({p.x - 3.5f, p.y - 12, 7, 24}, 3, 3, 3, 3, sf::Color::White),
                            buttonTop, buttonBottom));
    }

    // dessine la Joy-Con bleue (gauche) avec ses boutons
    void drawLeftJoyCon(sf::RenderTarget& t) const {
        drawJoyCon(t, leftJoyCon, blueTop, blueBottom, true);
        drawMinusPlus(t, Button::Select, minusCenter, false);
        drawLabel(t, "(SHIFT)", {minusCenter.x - 12, minusCenter.y + 14}, 1.5f, hint);
        drawStick(t, leftStick);
        const Button arrows[4] = {Button::Up, Button::Right, Button::Down, Button::Left};
        const sf::Vector2f dir[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        for (int k = 0; k < 4; k++) {
            sf::Vector2f c = arrowsCenter + dir[k] * spread;
            drawRoundButton(t, arrows[k], c);
            drawArrow(t, c + offset(arrows[k]), dir[k]);
        }
        drawLabel(t, "(FLECHES)", {arrowsCenter.x, arrowsCenter.y + 64}, 1.5f, hint);
        t.draw(roundedRect({captureCenter.x - 13, captureCenter.y - 13, 26, 26}, 5, 5, 5, 5, ring));
        t.draw(gradient(roundedRect({captureCenter.x - 11, captureCenter.y - 11, 22, 22}, 4, 4, 4, 4,
                                    sf::Color::White), buttonTop, buttonBottom));
        t.draw(circle(captureCenter, 6, ring));
    }

    // dessine la Joy-Con rouge (droite) avec ses boutons
    void drawRightJoyCon(sf::RenderTarget& t) const {
        drawJoyCon(t, rightJoyCon, redTop, redBottom, false);
        drawMinusPlus(t, Button::Start, plusCenter, true);
        drawLabel(t, "(ENTREE)", {plusCenter.x + 24, plusCenter.y + 18}, 1.5f, hint);
        const Button face[4] = {Button::X, Button::A, Button::B, Button::Y};
        const char* letters[4] = {"X", "A", "B", "Y"};
        const char* keys[4] = {"(V)", "(X)", "(C)", "(B)"};
        const sf::Vector2f dir[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        for (int k = 0; k < 4; k++) {
            sf::Vector2f c = faceCenter + dir[k] * spread;
            drawRoundButton(t, face[k], c);
            drawLabel(t, letters[k], c + offset(face[k]) + sf::Vector2f(0, -7), 2.f, icon);
            drawLabel(t, keys[k], c + sf::Vector2f(0, radius + 4), 1.5f, hint);
        }
        drawStick(t, rightStick);
        t.draw(circle(homeCenter, 17, sf::Color(160, 160, 168)));
        t.draw(gradient(circle(homeCenter, 14, sf::Color::White), buttonTop, buttonBottom));
        sf::ConvexShape roof(3);
        roof.setPoint(0, homeCenter + sf::Vector2f(0, -8));
        roof.setPoint(1, homeCenter + sf::Vector2f(8, -1));
        roof.setPoint(2, homeCenter + sf::Vector2f(-8, -1));
        roof.setFillColor(icon);
        t.draw(roof);
        sf::RectangleShape house({10, 7});
        house.setPosition(homeCenter.x - 5, homeCenter.y - 1);
        house.setFillColor(icon);
        t.draw(house);
    }

    // dessine la tablette du milieu avec l'ecran
    void drawTablet(sf::RenderTarget& t, const sf::Texture& screen) const {
        sf::FloatRect r = tabletRect;
        t.draw(roundedRect({220, 22, 26, 12}, 3, 3, 0, 0, sf::Color(55, 55, 60)));
        t.draw(roundedRect({262, 22, 22, 12}, 3, 3, 0, 0, sf::Color(55, 55, 60)));
        t.draw(roundedRect({290, 22, 22, 12}, 3, 3, 0, 0, sf::Color(55, 55, 60)));
        t.draw(gradient(roundedRect(r, 8, 8, 8, 8, sf::Color::White), sf::Color(62, 62, 68), sf::Color(26, 26, 30)));
        for (int i = 0; i < 14; i++) {
            sf::RectangleShape slot({3, 9});
            slot.setPosition(700 + i * 9, r.top + 2);
            slot.setFillColor(sf::Color(18, 18, 20));
            t.draw(slot);
        }
        t.draw(roundedRect({r.left + 8, r.top + 8, r.width - 16, r.height - 16}, 14, 14, 14, 14,
                           sf::Color(8, 8, 10)));
        drawScreenImage(t, screen, getScreenArea(), sf::Color(0, 0, 0));
        sf::ConvexShape glare(4);
        glare.setPoint(0, {r.left + 22, r.top + 30});
        glare.setPoint(1, {r.left + 330, r.top + 30});
        glare.setPoint(2, {r.left + 140, r.top + r.height - 30});
        glare.setPoint(3, {r.left + 22, r.top + r.height - 30});
        glare.setFillColor(sf::Color(255, 255, 255, 10));
        t.draw(glare);
        drawLabel(t, "CONWAY SWITCH", {r.left + r.width / 2, r.top + r.height - 22}, 1.f, sf::Color(110, 110, 120));
        sf::RectangleShape rail({2, r.height - 20});
        rail.setFillColor(sf::Color(10, 10, 12));
        rail.setPosition(r.left - 1, r.top + 10);
        t.draw(rail);
        rail.setPosition(r.left + r.width - 1, r.top + 10);
        t.draw(rail);
    }

public:
    // constructeur : place les zones cliquables de chaque bouton
    Switch() {
        const Button arrows[4] = {Button::Up, Button::Right, Button::Down, Button::Left};
        const Button face[4] = {Button::X, Button::A, Button::B, Button::Y};
        const sf::Vector2f dir[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        for (int k = 0; k < 4; k++) {
            sf::Vector2f a = arrowsCenter + dir[k] * spread;
            sf::Vector2f f = faceCenter + dir[k] * spread;
            hitboxes[arrows[k]] = {a.x - radius, a.y - radius, 2 * radius, 2 * radius};
            hitboxes[face[k]] = {f.x - radius, f.y - radius, 2 * radius, 2 * radius};
        }
        hitboxes[Button::Select] = {minusCenter.x - 16, minusCenter.y - 14, 32, 28};
        hitboxes[Button::Start]  = {plusCenter.x - 16, plusCenter.y - 16, 32, 32};
    }

    // nom de la console
    std::string getName() const override {
        return "SWITCH";
    }

    // taille de la console dessinee
    sf::Vector2f getSize() const override {
        return {1320, 700};
    }

    // resolution de l'ecran (16:9)
    sf::Vector2i getResolution() const override {
        return {320, 180};
    }

    // couleurs de l'ecran
    Palette getPalette() const override {
        return {{sf::Color(245, 246, 250), sf::Color(120, 210, 235),
                 sf::Color(230, 50, 65), sf::Color(25, 28, 40)}};
    }

    // position de l'ecran
    sf::FloatRect getScreenArea() const override {
        return {180, 60, 960, 540};
    }

    // dessine toute la Switch
    void draw(sf::RenderTarget& t, const sf::Texture& screen, const sf::Texture&) const override {
        drawLeftJoyCon(t);
        drawRightJoyCon(t);
        drawTablet(t, screen);
        drawLabel(t, "TAB : CHANGER DE CONSOLE      P / F11 : PLEIN ECRAN      ECHAP : QUITTER",
                  {660, 668}, 1.5f, sf::Color(120, 120, 135));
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
