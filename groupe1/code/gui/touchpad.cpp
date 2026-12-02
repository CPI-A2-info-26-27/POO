#ifndef TOUCHPAD_CPP
#define TOUCHPAD_CPP

#include <string>
#include <vector>
#include "buttons.cpp"
#include "screen.cpp"

struct TouchButton {
    int x, y, w, h;
    std::string label;
    Button button;
};

// boutons dessines sur l'ecran tactile de la DS
class TouchPad {
private:
    std::vector<TouchButton> buttons;

public:
    // ajoute un bouton tactile (position, taille, texte et bouton logique associe)
    void add(int x, int y, int w, int h, const std::string& label, Button b) {
        buttons.push_back({x, y, w, h, label, b});
    }

    // dessine tous les boutons tactiles
    void draw(Screen& s) const {
        for (const TouchButton& t : buttons) {
            s.fillRect(t.x, t.y, t.w, t.h, LIGHT);
            s.frameRect(t.x, t.y, t.w, t.h, DARK);
            int textW = PixelFont::textWidth(t.label);
            s.drawText(t.x + (t.w - textW) / 2, t.y + (t.h - PixelFont::HEIGHT) / 2, t.label, DARKEST);
        }
    }

    // true si (x, y) est sur un bouton, et result recoit ce bouton
    bool hit(int x, int y, Button& result) const {
        for (const TouchButton& t : buttons)
            if (x >= t.x && x < t.x + t.w && y >= t.y && y < t.y + t.h) {
                result = t.button;
                return true;
            }
        return false;
    }
};

#endif
