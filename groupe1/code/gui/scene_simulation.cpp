#ifndef SCENE_SIMULATION_CPP
#define SCENE_SIMULATION_CPP

#include <string>
#include "gridview.cpp"
#include "scene.cpp"
#include "settings.cpp"

// La simulation elle-même.
//   START  : pause / lecture (ou continuer après un cycle)
//   HAUT/BAS : plus vite / moins vite
//   SELECT : une seule génération (en pause)
//   A      : replay                   B        : retour au menu
class SimulationScene : public Scene {
private:
    Settings& settings;
    Game& game;
    bool paused = false;
    float clock = 0;     // temps accumulé depuis la dernière génération (ms)
    float time = 0;

    // Nombre de cellules vivantes à la génération "gen".
    int populationAt(int gen) const {
        const std::vector<bool>& alive = game.getOrganism().getGrid(gen);
        int count = 0;
        for (bool a : alive)
            if (a)
                count++;
        return count;
    }

    int population() const {
        return populationAt(game.getOrganism().getStep());
    }

public:
    SimulationScene(Settings& s, Game& g) : settings(s), game(g) {}

    SceneId onButton(Button b) override {
        switch (b) {
            case Button::Start:
                if (game.isStable())
                    game.keepGoing();      // un oscillateur : on continue quand même
                else
                    paused = !paused;
                break;
            case Button::Up:     settings.speedIndex = std::min(settings.speedIndex + 1, Settings::SPEED_COUNT - 1); break;
            case Button::Down:   settings.speedIndex = std::max(settings.speedIndex - 1, 0); break;
            case Button::Select: if (paused) game.step(); break;
            case Button::A:      return SceneId::Replay;
            case Button::B:      return SceneId::Menu;
            default: break;
        }
        return SceneId::None;
    }

    SceneId update(float dt) override {
        time += dt;
        if (paused || game.isFinished())
            return SceneId::None;
        // On avance d'autant de générations que le temps écoulé le permet
        // (au maximum 5 par image pour ne pas bloquer l'affichage).
        clock += dt * 1000;
        int steps = 0;
        while (clock >= settings.delayMs() && steps < 5) {
            clock -= settings.delayMs();
            game.step();
            steps++;
        }
        if (steps == 5)
            clock = 0;
        return SceneId::None;
    }

    // ----- 2e écran de la DS : statistiques et boutons tactiles -----

    TouchPad touchButtons() const override {
        TouchPad pad;
        int y = H - 30, w = 38, gap = (W - 6 * w) / 7;
        pad.add(gap, y, w, 24, paused ? "PLAY" : "PAUSE", Button::Start);
        pad.add(gap * 2 + w, y, w, 24, "-", Button::Down);
        pad.add(gap * 3 + w * 2, y, w, 24, "+", Button::Up);
        pad.add(gap * 4 + w * 3, y, w, 24, "1 GEN", Button::Select);
        pad.add(gap * 5 + w * 4, y, w, 24, "REPLAY", Button::A);
        pad.add(gap * 6 + w * 5, y, w, 24, "MENU", Button::B);
        return pad;
    }

    void drawSecondScreen(Screen& s) override {
        int gen = game.getOrganism().getStep();
        s.clear(LIGHTEST);
        s.drawTextCentered(4, "STATISTIQUES", DARKEST);
        s.drawText(8, 18, "GENERATION " + std::to_string(gen), DARK);
        s.drawText(8, 28, "POPULATION " + std::to_string(population()), DARK);
        s.drawText(8, 38, paused ? "EN PAUSE" : "VITESSE " + std::to_string(settings.speedIndex + 1), DARK);

        // Courbe de la population : une barre par génération (les plus récentes)
        int gx = 8, gy = 52, gw = W - 16, gh = H - 92;
        s.frameRect(gx, gy, gw, gh, DARK);
        int count = std::min(gen + 1, gw - 2);       // nombre de barres qui tiennent
        int first = gen + 1 - count;
        int maxPop = 1;
        for (int g = first; g <= gen; g++)
            maxPop = std::max(maxPop, populationAt(g));
        for (int k = 0; k < count; k++) {
            int barH = populationAt(first + k) * (gh - 4) / maxPop;
            s.fillRect(gx + 1 + k, gy + gh - 2 - barH, 1, barH, k == count - 1 ? DARKEST : DARK);
        }
        std::string top = "MAX " + std::to_string(maxPop);    // échelle de la courbe
        s.drawText(W - 8 - PixelFont::textWidth(top), 38, top, DARK);

        touchButtons().draw(s);
    }

    void draw(Screen& s) override {
        const Organism& o = game.getOrganism();
        int gen = o.getStep();
        s.clear(LIGHTEST);

        GridView view(o.getLength(), o.getWidth(), 1, 1, W - 2, H - 14);
        view.drawBackground(s, o.isToroidal());
        const std::vector<bool>* before = gen > 0 ? &o.getGrid(gen - 1) : nullptr;
        view.drawGeneration(s, o.getGrid(gen), o.getStones(), before);

        // Barre d'état en bas
        s.fillRect(0, H - 11, W, 11, DARKEST);
        s.drawText(2, H - 9, "G:" + std::to_string(gen), LIGHTEST);
        s.drawText(W * 35 / 100, H - 9, "P:" + std::to_string(population()), LIGHT);
        std::string right = paused ? "PAUSE" : "V" + std::to_string(settings.speedIndex + 1);
        if (!paused || (int)(time * 2) % 2 == 0)
            s.drawText(W - 2 - PixelFont::textWidth(right), H - 9, right, LIGHTEST);

        // Bandeau de fin
        if (game.isFinished()) {
            std::string title = "LIMITE ATTEINTE";
            if (game.isStable())
                title = game.getPeriod() == 1 ? "FIGEE !" : "CYCLE DE " + std::to_string(game.getPeriod());
            int bx = (W - 132) / 2, by = H / 2 - 32;   // bandeau centré dans l'écran
            s.fillRect(bx, by, 132, 52, LIGHTEST);
            s.frameRect(bx, by, 132, 52, DARKEST);
            s.frameRect(bx + 2, by + 2, 128, 48, DARK);
            s.drawTextCentered(by + 7, title, DARKEST);
            s.drawTextCentered(by + 18, "GENERATION " + std::to_string(gen), DARK);
            if ((int)(time * 2) % 2 == 0) {
                s.drawTextCentered(by + 30, "A:REPLAY  B:MENU", DARKEST);
                if (game.isStable() && game.getPeriod() > 1)
                    s.drawTextCentered(by + 40, "START:CONTINUER", DARKEST);
            }
        }
    }
};

#endif
