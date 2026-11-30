#ifndef SCREEN_CPP
#define SCREEN_CPP

#include <SFML/Graphics.hpp>
#include <cctype>
#include <string>
#include "pixelfont.cpp"

// Les 4 nuances de vert de l'écran d'origine, de la plus claire à la plus foncée.
enum Shade { LIGHTEST = 0, LIGHT = 1, DARK = 2, DARKEST = 3 };

// L'écran de la console : un tableau de 160 x 144 pixels, comme la vraie Game Boy.
// Les scènes dessinent pixel par pixel dedans, sans savoir sur quelle console
// elles seront affichées. La console récupère ensuite l'image (getTexture)
// et l'affiche en grand dans sa coque.
class Screen {
private:
    sf::Image image;
    sf::Texture texture;
    PixelFont font;
    sf::Color palette[4];

public:
    static const int WIDTH = 160;
    static const int HEIGHT = 144;

    Screen() {
        palette[LIGHTEST] = sf::Color(155, 188, 15);
        palette[LIGHT]    = sf::Color(139, 172, 15);
        palette[DARK]     = sf::Color(48, 98, 48);
        palette[DARKEST]  = sf::Color(15, 56, 15);
        image.create(WIDTH, HEIGHT, palette[LIGHTEST]);
        texture.create(WIDTH, HEIGHT);
    }

    void clear(Shade s = LIGHTEST) {
        fillRect(0, 0, WIDTH, HEIGHT, s);
    }

    // Les pixels hors de l'écran sont simplement ignorés : pas de plantage.
    void setPixel(int x, int y, Shade s) {
        if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT)
            image.setPixel(x, y, palette[s]);
    }

    void fillRect(int x, int y, int w, int h, Shade s) {
        for (int j = y; j < y + h; j++)
            for (int i = x; i < x + w; i++)
                setPixel(i, j, s);
    }

    // Contour d'un rectangle (1 pixel d'épaisseur).
    void frameRect(int x, int y, int w, int h, Shade s) {
        fillRect(x, y, w, 1, s);
        fillRect(x, y + h - 1, w, 1, s);
        fillRect(x, y, 1, h, s);
        fillRect(x + w - 1, y, 1, h, s);
    }

    // Écrit un texte en majuscules avec la police pixel. scale = 2 pour du gros texte.
    void drawText(int x, int y, const std::string& text, Shade s, int scale = 1) {
        for (size_t k = 0; k < text.size(); k++) {
            char c = text[k];
            if (c != 'x')
                c = (char)std::toupper((unsigned char)c);
            int left = x + (int)k * (PixelFont::WIDTH + 1) * scale;
            for (int py = 0; py < PixelFont::HEIGHT; py++)
                for (int px = 0; px < PixelFont::WIDTH; px++)
                    if (font.isOn(c, px, py))
                        fillRect(left + px * scale, y + py * scale, scale, scale, s);
        }
    }

    // Même chose, mais centré horizontalement.
    void drawTextCentered(int y, const std::string& text, Shade s, int scale = 1) {
        int w = PixelFont::textWidth(text) * scale;
        drawText((WIDTH - w) / 2, y, text, s, scale);
    }

    // Envoie l'image à la carte graphique (une seule fois par image affichée).
    const sf::Texture& getTexture() {
        texture.update(image);
        return texture;
    }

    sf::Color colorOf(Shade s) const {
        return palette[s];
    }
};

#endif
