#ifndef SCENE_SETTINGS_CPP
#define SCENE_SETTINGS_CPP

#include <algorithm>
#include <string>
#include "scene.cpp"
#include "settings.cpp"

// reglages : haut/bas pour choisir la ligne, gauche/droite pour changer la valeur
class SettingsScene : public Scene {
private:
    Settings& settings;
    int selected = 0;
    float time = 0;
    static const int LINES = 8;

    // bloque v entre lo et hi
    static int clamp(int v, int lo, int hi) {
        return std::max(lo, std::min(hi, v));
    }

    // change la valeur de la ligne selectionnee (dir = -1 ou +1)
    void change(int dir) {
        static const int LIMITS[] = {0, 100, 200, 500, 1000};
        switch (selected) {
            case 0: settings.rows = clamp(settings.rows + 2 * dir, 10, 132); break;
            case 1: settings.cols = clamp(settings.cols + 2 * dir, 10, 160); break;
            case 2: settings.toroidal = !settings.toroidal; break;
            case 3: settings.stones = !settings.stones; break;
            case 4: settings.alivePercent = clamp(settings.alivePercent + 5 * dir, 0, 100); break;
            case 5: settings.stonePercent = clamp(settings.stonePercent + 5 * dir, 0, 100); break;
            case 6: {
                int k = 0;
                while (k < 4 && LIMITS[k] != settings.maxSteps)
                    k++;
                settings.maxSteps = LIMITS[clamp(k + dir, 0, 4)];
                break;
            }
            case 7: settings.speedIndex = clamp(settings.speedIndex + dir, 0, Settings::SPEED_COUNT - 1); break;
        }
    }

    // nom de la ligne
    std::string label(int line) const {
        static const std::string NAMES[LINES] = {"LIGNES", "COLONNES", "TORIQUE", "PIERRES",
                                                 "VIVANTES", "CAILLOUX", "LIMITE", "VITESSE"};
        return NAMES[line];
    }

    // valeur de la ligne, en texte
    std::string value(int line) const {
        switch (line) {
            case 0: return std::to_string(settings.rows);
            case 1: return std::to_string(settings.cols);
            case 2: return settings.toroidal ? "OUI" : "NON";
            case 3: return settings.stones ? "OUI" : "NON";
            case 4: return std::to_string(settings.alivePercent) + "%";
            case 5: return std::to_string(settings.stonePercent) + "%";
            case 6: return settings.maxSteps == 0 ? "AUCUNE" : std::to_string(settings.maxSteps);
            default: return std::to_string(settings.speedIndex + 1) + "/" + std::to_string(Settings::SPEED_COUNT);
        }
    }

public:
    // constructeur
    explicit SettingsScene(Settings& s) : settings(s) {}

    // haut/bas choisit la ligne, gauche/droite change la valeur, B revient au menu
    SceneId onButton(Button b) override {
        if (b == Button::Up)
            selected = (selected + LINES - 1) % LINES;
        else if (b == Button::Down)
            selected = (selected + 1) % LINES;
        else if (b == Button::Left)
            change(-1);
        else if (b == Button::Right || b == Button::A)
            change(+1);
        else if (b == Button::B || b == Button::Start)
            return SceneId::Menu;
        return SceneId::None;
    }

    // fait avancer le temps (pour l'animation)
    SceneId update(float dt) override {
        time += dt;
        return SceneId::None;
    }

    // dessine la liste des reglages
    void draw(Screen& s) override {
        s.clear(LIGHTEST);
        s.fillRect(0, 0, W, 15, DARKEST);
        s.drawTextCentered(4, "REGLAGES", LIGHTEST);

        for (int line = 0; line < LINES; line++) {
            int y = 21 + line * 13;
            bool sel = (line == selected);
            if (sel)
                s.fillRect(4, y - 3, W - 8, 13, LIGHT);
            s.drawText(10, y, label(line), sel ? DARKEST : DARK);
            std::string v = value(line);
            if (sel && (int)(time * 3) % 2 == 0)
                v = "<" + v + ">";
            s.drawText(W - 10 - PixelFont::textWidth(v), y, v, DARKEST);
        }
        if (!settings.stones)
            s.fillRect(10, 21 + 5 * 13 + 3, 140, 1, DARK);
        s.drawTextCentered(H - 9, "B: RETOUR", DARK);
    }
};

#endif
