#ifndef UI_CPP
#define UI_CPP

#include <SFML/Graphics.hpp>
#include <cctype>
#include <cmath>
#include <ctime>
#include <string>
#include "../gui/pixelfont.cpp"

namespace ui {
// petites fonctions de dessin utilisees par les accueils
inline sf::Font& font() {
    static sf::Font f;
    static bool loaded = false;
    if (!loaded) {
        const char* paths[] = {
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        };
        for (const char* p : paths)
            if (f.loadFromFile(p))
                break;
        loaded = true;
    }
    return f;
}

enum class Align { Left, Center, Right };

// ecrit un texte (aligne a gauche, au centre ou a droite)
inline void text(sf::RenderTarget& t, const std::string& str, sf::Vector2f pos, unsigned size,
                 sf::Color color, Align align = Align::Left) {
    sf::Text txt(sf::String::fromUtf8(str.begin(), str.end()), font(), size);
    txt.setFillColor(color);
    float width = txt.getLocalBounds().width;
    if (align == Align::Center)
        pos.x -= width / 2;
    else if (align == Align::Right)
        pos.x -= width;
    txt.setPosition(std::round(pos.x), std::round(pos.y));
    t.draw(txt);
}

// rectangle aux coins arrondis
inline sf::ConvexShape roundRect(sf::FloatRect r, float radius, sf::Color color) {
    const int STEPS = 8;
    const float PI = 3.14159265f;
    sf::ConvexShape s;
    s.setPointCount(4 * STEPS);
    sf::Vector2f centers[4] = {{r.left + r.width - radius, r.top + radius},
                               {r.left + r.width - radius, r.top + r.height - radius},
                               {r.left + radius, r.top + r.height - radius},
                               {r.left + radius, r.top + radius}};
    int k = 0;
    for (int c = 0; c < 4; c++)
        for (int i = 0; i < STEPS; i++) {
            float a = -PI / 2 + c * PI / 2 + (PI / 2) * i / (STEPS - 1);
            s.setPoint(k++, centers[c] + sf::Vector2f(radius * std::cos(a), radius * std::sin(a)));
        }
    s.setFillColor(color);
    return s;
}

// cercle centre sur center
inline sf::CircleShape circle(sf::Vector2f center, float radius, sf::Color color) {
    sf::CircleShape c(radius, 48);
    c.setOrigin(radius, radius);
    c.setPosition(center);
    c.setFillColor(color);
    return c;
}

// rectangle plein
inline void fill(sf::RenderTarget& t, sf::FloatRect r, sf::Color color) {
    sf::RectangleShape s({r.width, r.height});
    s.setPosition(r.left, r.top);
    s.setFillColor(color);
    t.draw(s);
}

// pour que les animations ralentissent a la fin
inline float easeOut(float k) {
    if (k <= 0) return 0;
    if (k >= 1) return 1;
    return 1 - (1 - k) * (1 - k) * (1 - k);
}

// meme couleur mais transparente (alpha entre 0 et 1)
inline sf::Color withAlpha(sf::Color c, float alpha) {
    c.a = (sf::Uint8)(255 * std::max(0.f, std::min(1.f, alpha)));
    return c;
}

// heure actuelle, ex 14:05
inline std::string clockText() {
    std::time_t now = std::time(nullptr);
    std::tm* tm = std::localtime(&now);
    char buf[8];
    std::strftime(buf, sizeof buf, "%H:%M", tm);
    return buf;
}

// date actuelle, ex mer. 2 dec.
inline std::string dateText() {
    static const char* days[7] = {"dim.", "lun.", "mar.", "mer.", "jeu.", "ven.", "sam."};
    static const char* months[12] = {"janv.", "févr.", "mars", "avr.", "mai", "juin",
                                     "juil.", "août", "sept.", "oct.", "nov.", "déc."};
    std::time_t now = std::time(nullptr);
    std::tm* tm = std::localtime(&now);
    return std::string(days[tm->tm_wday]) + " " + std::to_string(tm->tm_mday) + " " + months[tm->tm_mon];
}

// dessine l'icone de batterie
inline void battery(sf::RenderTarget& t, sf::Vector2f p, sf::Color color) {
    sf::RectangleShape body({34, 17});
    body.setPosition(p);
    body.setFillColor(sf::Color::Transparent);
    body.setOutlineColor(color);
    body.setOutlineThickness(2);
    t.draw(body);
    fill(t, {p.x + 35, p.y + 5, 3, 7}, color);
    fill(t, {p.x + 3, p.y + 3, 24, 11}, color);
}

// dessine l'icone wifi
inline void wifi(sf::RenderTarget& t, sf::Vector2f c, sf::Color color) {
    const float PI = 3.14159265f;
    for (int k = 1; k <= 3; k++) {
        float r = 6.f * k;
        sf::VertexArray arc(sf::TriangleStrip);
        for (int i = 0; i <= 12; i++) {
            float a = -PI / 2 - PI / 4 + (PI / 2) * i / 12;
            sf::Vector2f dir(std::cos(a), std::sin(a));
            arc.append({c + dir * r, color});
            arc.append({c + dir * (r - 2.5f), color});
        }
        t.draw(arc);
    }
    t.draw(circle(c + sf::Vector2f(0, -1), 2, color));
}

// ecrit un texte avec la police pixel
inline void pixelText(sf::RenderTarget& t, const std::string& str, sf::Vector2f pos, float pixel,
                      sf::Color color, bool centered = true) {
    static PixelFont font;
    float x0 = centered ? pos.x - PixelFont::textWidth(str) * pixel / 2 : pos.x;
    sf::VertexArray quads(sf::Quads);
    for (size_t k = 0; k < str.size(); k++) {
        char c = (char)std::toupper((unsigned char)str[k]);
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
    t.draw(quads);
}
}

#endif
