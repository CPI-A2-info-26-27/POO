#ifndef SCREEN_CPP
#define SCREEN_CPP

#include <SFML/Graphics.hpp>
#include <cctype>
#include <string>
#include "pixelfont.cpp"

// 4 nuances, la vraie couleur depend de la palette de la console
enum Shade { LIGHTEST = 0, LIGHT = 1, DARK = 2, DARKEST = 3 };

struct Palette {
    sf::Color colors[4];
};

// le petit ecran de la console (ex 160x144), qu'on agrandit ensuite a l'affichage
class Screen {
private:
    sf::Image image;
    sf::Texture texture;
    PixelFont font;
    Palette palette;
    int w = 0, h = 0;

public:
    void configure(sf::Vector2i size, const Palette& p) {
        w = size.x;
        h = size.y;
        palette = p;
        image.create(w, h, palette.colors[LIGHTEST]);
        texture.create(w, h);
    }

    int width() const {
        return w;
    }

    int height() const {
        return h;
    }

    void clear(Shade s = LIGHTEST) {
        fillRect(0, 0, w, h, s);
    }

    void setPixel(int x, int y, Shade s) {
        if (x >= 0 && x < w && y >= 0 && y < h)
            image.setPixel(x, y, palette.colors[s]);
    }

    void fillRect(int x, int y, int w, int h, Shade s) {
        for (int j = y; j < y + h; j++)
            for (int i = x; i < x + w; i++)
                setPixel(i, j, s);
    }

    void frameRect(int x, int y, int w, int h, Shade s) {
        fillRect(x, y, w, 1, s);
        fillRect(x, y + h - 1, w, 1, s);
        fillRect(x, y, 1, h, s);
        fillRect(x + w - 1, y, 1, h, s);
    }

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

    void drawTextCentered(int y, const std::string& text, Shade s, int scale = 1) {
        int textW = PixelFont::textWidth(text) * scale;
        drawText((w - textW) / 2, y, text, s, scale);
    }

    const sf::Texture& getTexture() {
        texture.update(image);
        return texture;
    }

    sf::Color colorOf(Shade s) const {
        return palette.colors[s];
    }
};

#endif
