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

// Classe abstraite : une console (Game Boy, DS, Switch...).
// Une console sait :
//   - dessiner sa coque et y placer l'écran du jeu ;
//   - dire quel bouton se trouve sous la souris.
// Le jeu (les scènes) ne dépend jamais d'une console précise :
// pour ajouter une console, on crée une nouvelle classe fille, sans rien
// modifier d'autre (principe ouvert/fermé de SOLID).
class Console {
protected:
    std::set<Button> pressed;   // boutons actuellement enfoncés (pour l'animation)
    PixelFont font;

    // --- Petits outils de dessin partagés par toutes les consoles ---

    // Rectangle dont chaque coin a son propre arrondi
    // (la Game Boy a un coin en bas à droite très arrondi).
    static sf::ConvexShape roundedRect(sf::FloatRect r, float tl, float tr, float br, float bl,
                                       sf::Color color) {
        const int STEPS = 10;               // points par quart de cercle
        const float PI = 3.14159265f;
        sf::ConvexShape shape;
        shape.setPointCount(4 * STEPS);
        struct Corner { float cx, cy, radius, startAngle; };
        Corner corners[4] = {
            {r.left + tl,           r.top + tl,            tl, PI},          // haut gauche
            {r.left + r.width - tr, r.top + tr,            tr, 1.5f * PI},   // haut droit
            {r.left + r.width - br, r.top + r.height - br, br, 0.f},         // bas droit
            {r.left + bl,           r.top + r.height - bl, bl, 0.5f * PI},   // bas gauche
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

    // "Gélule" (rectangle aux bouts ronds), éventuellement penchée : boutons Start/Select.
    static sf::ConvexShape capsule(sf::Vector2f center, float length, float thickness,
                                   float angleDeg, sf::Color color) {
        float r = thickness / 2;
        sf::ConvexShape shape = roundedRect({-length / 2, -r, length, thickness}, r, r, r, r, color);
        shape.setRotation(angleDeg);
        shape.setPosition(center);
        return shape;
    }

    // Donne un dégradé vertical (couleur "top" en haut, "bottom" en bas) à une forme :
    // on la découpe en triangles depuis son centre, et chaque sommet reçoit
    // une couleur selon sa hauteur. Ça donne du relief sans aucune image.
    static sf::VertexArray gradient(const sf::Shape& shape, sf::Color top, sf::Color bottom) {
        sf::FloatRect b = shape.getGlobalBounds();
        auto colorAt = [&](float y) {
            float k = (y - b.top) / b.height;          // 0 en haut, 1 en bas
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

    static sf::CircleShape circle(sf::Vector2f center, float radius, sf::Color color) {
        sf::CircleShape c(radius, 40);
        c.setOrigin(radius, radius);
        c.setPosition(center);
        c.setFillColor(color);
        return c;
    }

public:
    virtual ~Console() = default;

    // Écrit du texte sur la coque avec la même police pixel que l'écran.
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

    virtual std::string getName() const = 0;

    // Taille totale du dessin de la console (la fenêtre s'adapte).
    virtual sf::Vector2f getSize() const = 0;

    // Résolution de l'écran en pixels (160 x 144 pour la Game Boy).
    virtual sf::Vector2i getResolution() const = 0;

    // Les 4 vraies couleurs de l'écran de cette console.
    virtual Palette getPalette() const = 0;

    // Où l'écran est affiché dans la coque (position et taille).
    virtual sf::FloatRect getScreenArea() const = 0;

    // Nombre d'écrans : 1 (Game Boy, Switch) ou 2 (DS).
    virtual int getScreenCount() const {
        return 1;
    }

    // Où se trouve le 2e écran (seulement pour les consoles à 2 écrans).
    virtual sf::FloatRect getSecondScreenArea() const {
        return {0, 0, 0, 0};
    }

    // Dessine la coque, les boutons et l'image des écrans
    // (une console à un seul écran ignore "second").
    virtual void draw(sf::RenderTarget& target, const sf::Texture& screen,
                      const sf::Texture& second) const = 0;

    // Quel bouton est sous le point p ? Renvoie false s'il n'y en a pas.
    virtual bool buttonAt(sf::Vector2f p, Button& result) const = 0;

    void press(Button b) {
        pressed.insert(b);
    }

    void release(Button b) {
        pressed.erase(b);
    }

    bool isPressed(Button b) const {
        return pressed.count(b) > 0;
    }

    // Convertit un point de la fenêtre en pixel de l'écran (pour cliquer sur la grille).
    bool screenPixelAt(sf::Vector2f p, int& x, int& y) const {
        sf::FloatRect area = getScreenArea();
        if (!area.contains(p))
            return false;
        sf::Vector2i res = getResolution();
        x = (int)((p.x - area.left) * res.x / area.width);
        y = (int)((p.y - area.top) * res.y / area.height);
        return true;
    }

    // Pareil pour le 2e écran (le stylet sur l'écran tactile de la DS).
    bool secondScreenPixelAt(sf::Vector2f p, int& x, int& y) const {
        sf::FloatRect area = getSecondScreenArea();
        if (getScreenCount() < 2 || !area.contains(p))
            return false;
        sf::Vector2i res = getResolution();
        x = (int)((p.x - area.left) * res.x / area.width);
        y = (int)((p.y - area.top) * res.y / area.height);
        return true;
    }

    // Affiche une image d'écran dans une zone de la coque, avec un fin cadre noir.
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
