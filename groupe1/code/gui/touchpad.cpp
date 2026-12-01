#ifndef TOUCHPAD_CPP
#define TOUCHPAD_CPP

#include <string>
#include <vector>
#include "buttons.cpp"
#include "screen.cpp"

// Un bouton dessiné sur un écran tactile (le 2e écran de la DS).
// Toucher la zone (cliquer avec la souris = le stylet) revient à appuyer sur "button".
struct TouchButton {
    int x, y, w, h;
    std::string label;
    Button button;
};

// Un ensemble de boutons tactiles : on sait les dessiner et trouver
// lequel est sous le stylet.
class TouchPad {
private:
    std::vector<TouchButton> buttons;

public:
    void add(int x, int y, int w, int h, const std::string& label, Button b) {
        buttons.push_back({x, y, w, h, label, b});
    }

    void draw(Screen& s) const {
        for (const TouchButton& t : buttons) {
            s.fillRect(t.x, t.y, t.w, t.h, LIGHT);
            s.frameRect(t.x, t.y, t.w, t.h, DARK);
            int textW = PixelFont::textWidth(t.label);
            s.drawText(t.x + (t.w - textW) / 2, t.y + (t.h - PixelFont::HEIGHT) / 2, t.label, DARKEST);
        }
    }

    // Renvoie true (et le bouton) si le point (x, y) touche un bouton.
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
