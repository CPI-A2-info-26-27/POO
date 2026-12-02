#ifndef SCENE_REPLAY_CPP
#define SCENE_REPLAY_CPP

#include <string>
#include "gridview.cpp"
#include "scene.cpp"
#include "settings.cpp"

// replay : on revoit les generations depuis l'historique (pas de 1, 10, 50 ou 100)
class ReplayScene : public Scene {
private:
    Game& game;
    int generation;
    int stepIndex = 0;
    bool playing = false;
    float clock = 0;
    static const int STEP_COUNT = 4;

    // de combien de generations on avance a chaque appui (1, 10, 50 ou 100)
    int stepSize() const {
        static const int STEPS[STEP_COUNT] = {1, 10, 50, 100};
        return STEPS[stepIndex];
    }

    // numero de la derniere generation enregistree
    int last() const {
        return game.getOrganism().historySize() - 1;
    }

    // avance ou recule de delta generations sans sortir de l'historique
    void move(int delta) {
        generation = std::max(0, std::min(last(), generation + delta));
    }

public:
    // constructeur : on commence sur la derniere generation jouee
    explicit ReplayScene(Game& g) : game(g), generation(g.getGeneration()) {}

    // gauche/droite pour bouger, haut/bas pour changer le pas, A lecture auto, B retour
    SceneId onButton(Button b) override {
        switch (b) {
            case Button::Left:  move(-stepSize()); playing = false; break;
            case Button::Right: move(+stepSize()); playing = false; break;
            case Button::Up:    stepIndex = (stepIndex + 1) % STEP_COUNT; break;
            case Button::Down:  stepIndex = (stepIndex + STEP_COUNT - 1) % STEP_COUNT; break;
            case Button::A:
            case Button::Start:
                playing = !playing;
                if (playing && generation == last())
                    generation = 0;
                break;
            case Button::B:     return SceneId::Menu;
            default: break;
        }
        return SceneId::None;
    }

    // en lecture auto on avance d'une generation toutes les 0.1 s
    SceneId update(float dt) override {
        if (!playing)
            return SceneId::None;
        clock += dt;
        if (clock > 0.1f) {
            clock = 0;
            move(1);
            if (generation == last())
                playing = false;
        }
        return SceneId::None;
    }

    // dessine la generation choisie et le bandeau du bas
    void draw(Screen& s) override {
        const Organism& o = game.getOrganism();
        s.clear(LIGHTEST);
        GridView view(o.getLength(), o.getWidth(), 1, 1, W - 2, H - 18);
        view.drawBackground(s, o.isToroidal());
        view.drawGeneration(s, o.getGrid(generation), o.getStones(), nullptr);

        int width = last() > 0 ? generation * (W - 4) / last() : W - 4;
        s.frameRect(1, H - 16, W - 2, 4, DARK);
        s.fillRect(2, H - 15, width, 2, DARKEST);

        s.fillRect(0, H - 11, W, 11, DARKEST);
        s.drawText(2, H - 9, "G:" + std::to_string(generation) + "/" + std::to_string(last()), LIGHTEST);
        std::string stepLabel = (playing ? "LECTURE" : "PAS:" + std::to_string(stepSize()));
        s.drawText(W - 2 - PixelFont::textWidth(stepLabel), H - 9, stepLabel, LIGHT);
    }
};

#endif
