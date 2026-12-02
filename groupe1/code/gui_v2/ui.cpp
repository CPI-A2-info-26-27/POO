#ifndef UI_CPP
#define UI_CPP

#include <SFML/Graphics.hpp>
#include <cctype>
#include <cmath>
#include <ctime>
#include <string>
#include "../gui/pixelfont.cpp"

// Petits outils de dessin pour les écrans d'accueil de la V2.
// Les accueils sont dessinés en haute définition (1280 x 720), avec une vraie
// police d'écriture, pour ressembler à l'écran d'une vraie console moderne.
namespace ui {

// La police est chargée une seule fois, depuis les polices déjà installées
// sur le PC (aucun fichier de police à fournir avec le projet).
inline sf::Font& font() {
    static sf::Font f;
    static bool loaded = false;
    if (!loaded) {
        const char* paths[] = {
            "C:/Windows/Fonts/segoeui.ttf",                          // Windows
            "C:/Windows/Fonts/arial.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",       // Linux
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        };
        for (const char* p : paths)
            if (f.loadFromFile(p))
                break;
        loaded = true;
    }
    return f;
}

// Alignement d'un texte par rapport au point donné.
enum class Align { Left, Center, Right };

// Écrit un texte (accents acceptés : la chaîne est en UTF-8).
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

// Rectangle aux coins arrondis (même rayon pour les 4 coins).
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

inline sf::CircleShape circle(sf::Vector2f center, float radius, sf::Color color) {
    sf::CircleShape c(radius, 48);
    c.setOrigin(radius, radius);
    c.setPosition(center);
    c.setFillColor(color);
    return c;
}

// Rectangle plein sans arrondi.
inline void fill(sf::RenderTarget& t, sf::FloatRect r, sf::Color color) {
    sf::RectangleShape s({r.width, r.height});
    s.setPosition(r.left, r.top);
    s.setFillColor(color);
    t.draw(s);
}

// Courbe "douce" : 0 -> 1 en ralentissant à la fin (animations plus naturelles).
inline float easeOut(float k) {
    if (k <= 0) return 0;
    if (k >= 1) return 1;
    return 1 - (1 - k) * (1 - k) * (1 - k);
}

// Couleur avec une transparence (alpha entre 0 et 1).
inline sf::Color withAlpha(sf::Color c, float alpha) {
    c.a = (sf::Uint8)(255 * std::max(0.f, std::min(1.f, alpha)));
    return c;
}

// Heure actuelle du PC, au format "22:15".
inline std::string clockText() {
    std::time_t now = std::time(nullptr);
    std::tm* tm = std::localtime(&now);
    char buf[8];
    std::strftime(buf, sizeof buf, "%H:%M", tm);
    return buf;
}

// Date du jour en français, par exemple "lun. 30 nov.".
inline std::string dateText() {
    static const char* days[7] = {"dim.", "lun.", "mar.", "mer.", "jeu.", "ven.", "sam."};
    static const char* months[12] = {"janv.", "févr.", "mars", "avr.", "mai", "juin",
                                     "juil.", "août", "sept.", "oct.", "nov.", "déc."};
    std::time_t now = std::time(nullptr);
    std::tm* tm = std::localtime(&now);
    return std::string(days[tm->tm_wday]) + " " + std::to_string(tm->tm_mday) + " " + months[tm->tm_mon];
}

// Icône de batterie (presque pleine), à partir de son coin haut gauche.
inline void battery(sf::RenderTarget& t, sf::Vector2f p, sf::Color color) {
    sf::RectangleShape body({34, 17});
    body.setPosition(p);
    body.setFillColor(sf::Color::Transparent);
    body.setOutlineColor(color);
    body.setOutlineThickness(2);
    t.draw(body);
    fill(t, {p.x + 35, p.y + 5, 3, 7}, color);           // le petit bout
    fill(t, {p.x + 3, p.y + 3, 24, 11}, color);           // le niveau
}

// Icône Wi-Fi : 3 arcs au-dessus d'un point.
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

// Texte avec la police pixel de la V1 (pour l'écran de la Game Boy et la coque).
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

}  // namespace ui

#endif
