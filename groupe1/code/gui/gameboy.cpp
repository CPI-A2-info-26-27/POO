#ifndef GAMEBOY_CPP
#define GAMEBOY_CPP

#include <map>
#include "console.cpp"

// La première console : une Game Boy classique, dessinée uniquement avec des
// formes SFML (aucune image à charger).
class GameBoy : public Console {
private:
    // Couleurs de la coque
    const sf::Color body{200, 200, 192};
    const sf::Color bodyShadow{0, 0, 0, 70};
    const sf::Color groove{170, 170, 162};
    const sf::Color bezel{86, 86, 104};
    const sf::Color dark{32, 32, 38};
    const sf::Color berry{150, 30, 85};          // boutons A et B
    const sf::Color navy{44, 52, 140};           // textes
    const sf::Color rubber{125, 125, 135};       // Start / Select
    const sf::Color hint{130, 130, 150};         // rappel des touches du clavier

    // Position des éléments
    const sf::Vector2f dpadCenter{130, 545};
    const sf::Vector2f aCenter{440, 515};
    const sf::Vector2f bCenter{365, 550};
    const sf::Vector2f selectCenter{215, 650};
    const sf::Vector2f startCenter{300, 650};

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

    void drawBody(sf::RenderTarget& t) const {
        sf::FloatRect r(20, 20, 480, 740);
        sf::ConvexShape shadow = roundedRect({r.left + 6, r.top + 8, r.width, r.height}, 16, 16, 80, 16, bodyShadow);
        t.draw(shadow);
        t.draw(roundedRect(r, 16, 16, 80, 16, body));
        // Rainures du haut
        sf::RectangleShape line({480, 2});
        line.setFillColor(groove);
        line.setPosition(20, 42);
        t.draw(line);
        sf::RectangleShape tick({2, 22});
        tick.setFillColor(groove);
        tick.setPosition(52, 20);
        t.draw(tick);
        tick.setPosition(466, 20);
        t.draw(tick);
        drawLabel(t, "< OFF  ON >", {110, 28}, 1.f, groove);
    }

    void drawBezel(sf::RenderTarget& t, const sf::Texture& screen) const {
        t.draw(roundedRect({50, 58, 420, 344}, 10, 10, 46, 10, bezel));

        // Bandeau du haut : deux traits de couleur et le titre au milieu
        sf::RectangleShape stripe({120, 2});
        stripe.setFillColor(sf::Color(150, 30, 85));
        stripe.setPosition(64, 70);
        t.draw(stripe);
        stripe.setPosition(336, 70);
        t.draw(stripe);
        stripe.setFillColor(sf::Color(44, 52, 140));
        stripe.setPosition(64, 75);
        t.draw(stripe);
        stripe.setPosition(336, 75);
        t.draw(stripe);
        drawLabel(t, "DOT MATRIX LIFE", {260, 69}, 1.f, sf::Color(190, 190, 200));

        // Voyant de batterie
        t.draw(circle({74, 200}, 5, sf::Color(230, 30, 40)));
        t.draw(circle({74, 200}, 2, sf::Color(255, 150, 150)));
        drawLabel(t, "POWER", {74, 212}, 1.f, sf::Color(190, 190, 200));

        // L'écran lui-même, avec un fin cadre sombre
        sf::FloatRect area = getScreenArea();
        sf::RectangleShape border({area.width + 4, area.height + 4});
        border.setPosition(area.left - 2, area.top - 2);
        border.setFillColor(sf::Color(20, 40, 20));
        t.draw(border);
        sf::Sprite sprite(screen);
        sprite.setPosition(area.left, area.top);
        sprite.setScale(area.width / getResolution().x, area.height / getResolution().y);
        t.draw(sprite);
    }

    void drawDpad(sf::RenderTarget& t) const {
        t.draw(circle(dpadCenter, 62, sf::Color(186, 186, 178)));   // creux autour de la croix
        const float arm = 36, len = 108;
        sf::RectangleShape h({len, arm}), v({arm, len});
        h.setFillColor(dark);
        v.setFillColor(dark);
        h.setPosition(dpadCenter.x - len / 2, dpadCenter.y - arm / 2);
        v.setPosition(dpadCenter.x - arm / 2, dpadCenter.y - len / 2);
        t.draw(h);
        t.draw(v);
        // Chaque direction enfoncée s'éclaircit légèrement
        const Button dirs[4] = {Button::Up, Button::Down, Button::Left, Button::Right};
        for (Button b : dirs)
            if (isPressed(b)) {
                sf::FloatRect r = hitboxes.at(b);
                sf::RectangleShape p({r.width - 6, r.height - 6});
                p.setPosition(r.left + 3, r.top + 3);
                p.setFillColor(sf::Color(70, 70, 80));
                t.draw(p);
            }
        t.draw(circle(dpadCenter, 9, sf::Color(45, 45, 52)));
        drawLabel(t, "(FLECHES)", {dpadCenter.x, dpadCenter.y + 70}, 1.f, hint);
    }

    void drawRoundButton(sf::RenderTarget& t, Button b, sf::Vector2f c, const std::string& label) const {
        t.draw(circle(c + sf::Vector2f(0, 3), 28, sf::Color(110, 20, 60)));    // ombre
        t.draw(circle(c + offset(b), 28, shade(berry, b)));
        t.draw(circle(c + offset(b) + sf::Vector2f(-8, -9), 7, sf::Color(185, 70, 120)));  // reflet
        drawLabel(t, label, {c.x, c.y + 38}, 2.f, navy);
        drawLabel(t, b == Button::A ? "(X)" : "(C)", {c.x, c.y + 58}, 1.f, hint);
    }

    void drawSmallButton(sf::RenderTarget& t, Button b, sf::Vector2f c, const std::string& label) const {
        t.draw(capsule(c, 62, 22, -25, sf::Color(180, 180, 172)));
        t.draw(capsule(c + offset(b), 46, 12, -25, shade(rubber, b)));
        drawLabel(t, label, {c.x, c.y + 22}, 1.f, navy);
        drawLabel(t, b == Button::Start ? "(ENTREE)" : "(SHIFT)", {c.x, c.y + 32}, 1.f, hint);
    }

    void drawSpeaker(sf::RenderTarget& t) const {
        for (int i = 0; i < 6; i++) {
            sf::RectangleShape slot({7, 72});
            slot.setOrigin(3.5f, 36);
            slot.setRotation(-30);
            slot.setPosition(372 + i * 17, 690);
            slot.setFillColor(sf::Color(150, 150, 142));
            t.draw(slot);
        }
    }

public:
    GameBoy() {
        const float arm = 36;
        float cx = dpadCenter.x, cy = dpadCenter.y;
        hitboxes[Button::Up]    = {cx - arm / 2, cy - 54, arm, 36};
        hitboxes[Button::Down]  = {cx - arm / 2, cy + 18, arm, 36};
        hitboxes[Button::Left]  = {cx - 54, cy - arm / 2, 36, arm};
        hitboxes[Button::Right] = {cx + 18, cy - arm / 2, 36, arm};
        hitboxes[Button::A]      = {aCenter.x - 32, aCenter.y - 32, 64, 64};
        hitboxes[Button::B]      = {bCenter.x - 32, bCenter.y - 32, 64, 64};
        hitboxes[Button::Select] = {selectCenter.x - 30, selectCenter.y - 16, 60, 32};
        hitboxes[Button::Start]  = {startCenter.x - 30, startCenter.y - 16, 60, 32};
    }

    std::string getName() const override {
        return "GAME BOY";
    }

    sf::Vector2f getSize() const override {
        return {520, 790};
    }

    sf::Vector2i getResolution() const override {
        return {160, 144};            // la vraie résolution de la Game Boy
    }

    Palette getPalette() const override {
        // Les 4 verts de l'écran d'origine, du plus clair au plus foncé.
        return {{sf::Color(155, 188, 15), sf::Color(139, 172, 15),
                 sf::Color(48, 98, 48), sf::Color(15, 56, 15)}};
    }

    sf::FloatRect getScreenArea() const override {
        return {100, 88, 320, 288};   // écran 160x144 agrandi 2 fois
    }

    void draw(sf::RenderTarget& t, const sf::Texture& screen) const override {
        drawBody(t);
        drawBezel(t, screen);
        drawLabel(t, "CONWAY BOY", {52, 416}, 3.f, navy, false);
        drawDpad(t);
        drawRoundButton(t, Button::B, bCenter, "B");
        drawRoundButton(t, Button::A, aCenter, "A");
        drawSmallButton(t, Button::Select, selectCenter, "SELECT");
        drawSmallButton(t, Button::Start, startCenter, "START");
        drawSpeaker(t);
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
