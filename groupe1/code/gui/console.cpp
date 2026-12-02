#ifndef CONSOLE_CPP
#define CONSOLE_CPP

#include <SFML/Graphics.hpp>
#include <cctype>
#include <cmath>
#include <set>
#include <string>
#include "buttons.cpp"
#include "pixelfont.cpp"
#include "screen.cpp"

// classe abstraite : la coque de la console (boitier, boutons, place de l'ecran)
// GameBoy, DS et Switch heritent de celle-ci
class Console {
protected:
    std::set<Button> pressed;
    PixelFont font;

    // rectangle avec des coins arrondis (un rayon different possible pour chaque coin)
    static sf::ConvexShape roundedRect(sf::FloatRect r, float tl, float tr, float br, float bl,
                                       sf::Color color) {
        const int STEPS = 10;
        const float PI = 3.14159265f;
        sf::ConvexShape shape;
        shape.setPointCount(4 * STEPS);
        struct Corner { float cx, cy, radius, startAngle; };
        Corner corners[4] = {
            {r.left + tl,           r.top + tl,            tl, PI},
            {r.left + r.width - tr, r.top + tr,            tr, 1.5f * PI},
            {r.left + r.width - br, r.top + r.height - br, br, 0.f},
            {r.left + bl,           r.top + r.height - bl, bl, 0.5f * PI},
        };
        int k = 0;
        for (const Corner& c : corners)
            for (int i = 0; i < STEPS; i++) {
                float a = c.startAngle + (PI / 2) * i / (STEPS - 1);
                shape.setPoint(k++, {c.cx + c.radius * std::cos(a), c.cy + c.radius * std::sin(a)});
            }
        shape.setFillColor(color);
        return shape;
    }

    // forme de gelule (rectangle arrondi aux deux bouts), tournee de angleDeg degres
    static sf::ConvexShape capsule(sf::Vector2f center, float length, float thickness,
                                   float angleDeg, sf::Color color) {
        float r = thickness / 2;
        sf::ConvexShape shape = roundedRect({-length / 2, -r, length, thickness}, r, r, r, r, color);
        shape.setRotation(angleDeg);
        shape.setPosition(center);
        return shape;
    }

    // degrade de haut en bas pour le boitier
    static sf::VertexArray gradient(const sf::Shape& shape, sf::Color top, sf::Color bottom) {
        sf::FloatRect b = shape.getGlobalBounds();
        auto colorAt = [&](float y) {
            float k = (y - b.top) / b.height;
            return sf::Color(top.r + (bottom.r - top.r) * k, top.g + (bottom.g - top.g) * k,
                             top.b + (bottom.b - top.b) * k, top.a + (bottom.a - top.a) * k);
        };
        sf::VertexArray fan(sf::TriangleFan);
        sf::Vector2f center(b.left + b.width / 2, b.top + b.height / 2);
        fan.append({center, colorAt(center.y)});
        size_t n = shape.getPointCount();
        for (size_t i = 0; i <= n; i++) {
            sf::Vector2f p = shape.getTransform().transformPoint(shape.getPoint(i % n));
            fan.append({p, colorAt(p.y)});
        }
        return fan;
    }

    // cercle centre sur center
    static sf::CircleShape circle(sf::Vector2f center, float radius, sf::Color color) {
        sf::CircleShape c(radius, 40);
        c.setOrigin(radius, radius);
        c.setPosition(center);
        c.setFillColor(color);
        return c;
    }

public:
    virtual ~Console() = default;

    // ecrit du texte avec la police pixel, a la position pos
    void drawLabel(sf::RenderTarget& target, const std::string& text, sf::Vector2f pos,
                   float pixel, sf::Color color, bool centered = true) const {
        float width = PixelFont::textWidth(text) * pixel;
        float x0 = centered ? pos.x - width / 2 : pos.x;
        sf::VertexArray quads(sf::Quads);
        for (size_t k = 0; k < text.size(); k++) {
            char c = (char)std::toupper((unsigned char)text[k]);
            float left = x0 + k * (PixelFont::WIDTH + 1) * pixel;
            for (int py = 0; py < PixelFont::HEIGHT; py++)
                for (int px = 0; px < PixelFont::WIDTH; px++)
                    if (font.isOn(c, px, py)) {
                        float x = left + px * pixel, y = pos.y + py * pixel;
                        quads.append({{x, y}, color});
                        quads.append({{x + pixel, y}, color});
                        quads.append({{x + pixel, y + pixel}, color});
                        quads.append({{x, y + pixel}, color});
                    }
        }
        target.draw(quads);
    }

    // nom de la console
    virtual std::string getName() const = 0;

    // taille de la console dessinee
    virtual sf::Vector2f getSize() const = 0;

    // resolution de l'ecran en pixels
    virtual sf::Vector2i getResolution() const = 0;

    // les 4 couleurs de l'ecran
    virtual Palette getPalette() const = 0;

    // ou se trouve l'ecran sur le dessin de la console
    virtual sf::FloatRect getScreenArea() const = 0;

    // nombre d'ecrans (2 seulement pour la DS)
    virtual int getScreenCount() const {
        return 1;
    }

    // zone du 2e ecran (vide si la console n'en a qu'un)
    virtual sf::FloatRect getSecondScreenArea() const {
        return {0, 0, 0, 0};
    }

    // dessine toute la console avec l'image de l'ecran dedans
    virtual void draw(sf::RenderTarget& target, const sf::Texture& screen,
                      const sf::Texture& second) const = 0;

    // dit quel bouton se trouve au point p (pour les clics souris)
    virtual bool buttonAt(sf::Vector2f p, Button& result) const = 0;

    // note qu'un bouton est appuye
    void press(Button b) {
        pressed.insert(b);
    }

    // note qu'un bouton est relache
    void release(Button b) {
        pressed.erase(b);
    }

    // true si le bouton est appuye en ce moment
    bool isPressed(Button b) const {
        return pressed.count(b) > 0;
    }

    // convertit un point de la fenetre en pixel de l'ecran
    bool screenPixelAt(sf::Vector2f p, int& x, int& y) const {
        sf::FloatRect area = getScreenArea();
        if (!area.contains(p))
            return false;
        sf::Vector2i res = getResolution();
        x = (int)((p.x - area.left) * res.x / area.width);
        y = (int)((p.y - area.top) * res.y / area.height);
        return true;
    }

    // pareil que screenPixelAt mais pour le 2e ecran
    bool secondScreenPixelAt(sf::Vector2f p, int& x, int& y) const {
        sf::FloatRect area = getSecondScreenArea();
        if (getScreenCount() < 2 || !area.contains(p))
            return false;
        sf::Vector2i res = getResolution();
        x = (int)((p.x - area.left) * res.x / area.width);
        y = (int)((p.y - area.top) * res.y / area.height);
        return true;
    }

    // colle l'image de l'ecran dans la zone area avec un cadre autour
    void drawScreenImage(sf::RenderTarget& t, const sf::Texture& image, sf::FloatRect area,
                         sf::Color frame) const {
        sf::RectangleShape border({area.width + 4, area.height + 4});
        border.setPosition(area.left - 2, area.top - 2);
        border.setFillColor(frame);
        t.draw(border);
        sf::Sprite sprite(image);
        sprite.setPosition(area.left, area.top);
        sprite.setScale(area.width / getResolution().x, area.height / getResolution().y);
        t.draw(sprite);
    }
};

#endif
