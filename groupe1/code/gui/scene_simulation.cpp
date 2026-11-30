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

    int population() const {
        const Organism& o = game.getOrganism();
        const std::vector<bool>& alive = o.getGrid(o.getStep());
        int count = 0;
        for (bool a : alive)
            if (a)
                count++;
        return count;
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

    void draw(Screen& s) override {
        const Organism& o = game.getOrganism();
        int gen = o.getStep();
        s.clear(LIGHTEST);

        GridView view(o.getLength(), o.getWidth(), 1, 1, Screen::WIDTH - 2, 130);
        view.drawBackground(s, o.isToroidal());
        const std::vector<bool>* before = gen > 0 ? &o.getGrid(gen - 1) : nullptr;
        view.drawGeneration(s, o.getGrid(gen), o.getStones(), before);

        // Barre d'état en bas
        s.fillRect(0, 133, Screen::WIDTH, 11, DARKEST);
        s.drawText(2, 135, "G:" + std::to_string(gen), LIGHTEST);
        s.drawText(56, 135, "P:" + std::to_string(population()), LIGHT);
        std::string right = paused ? "PAUSE" : "V" + std::to_string(settings.speedIndex + 1);
        if (!paused || (int)(time * 2) % 2 == 0)
            s.drawText(158 - PixelFont::textWidth(right), 135, right, LIGHTEST);

        // Bandeau de fin
        if (game.isFinished()) {
            std::string title = "LIMITE ATTEINTE";
            if (game.isStable())
                title = game.getPeriod() == 1 ? "FIGEE !" : "CYCLE DE " + std::to_string(game.getPeriod());
            s.fillRect(14, 40, 132, 52, LIGHTEST);
            s.frameRect(14, 40, 132, 52, DARKEST);
            s.frameRect(16, 42, 128, 48, DARK);
            s.drawTextCentered(47, title, DARKEST);
            s.drawTextCentered(58, "GENERATION " + std::to_string(gen), DARK);
            if ((int)(time * 2) % 2 == 0) {
                s.drawTextCentered(70, "A:REPLAY  B:MENU", DARKEST);
                if (game.isStable() && game.getPeriod() > 1)
                    s.drawTextCentered(80, "START:CONTINUER", DARKEST);
            }
        }
    }
};

#endif
