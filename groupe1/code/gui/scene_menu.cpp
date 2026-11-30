#ifndef SCENE_MENU_CPP
#define SCENE_MENU_CPP

#include <iostream>
#include <string>
#include <vector>
#include "gridview.cpp"
#include "scene.cpp"
#include "settings.cpp"

// Menu principal. En fond, un vrai jeu de la vie tourne doucement
// (on réutilise la classe Game de la logique !).
class MenuScene : public Scene {
private:
    Settings& settings;
    Game& game;
    std::vector<std::string> items = {"JOUER", "DESSINER", "FICHIER", "REGLAGES"};
    int selected = 0;
    float time = 0;
    float message = 0;           // durée restante du message d'erreur
    std::string messageText;

    Game background;             // la petite simulation décorative
    float backgroundClock = 0;

    void restartBackground() {
        Organism& o = background.getOrganism();
        o.setToroidal(true);
        o.setSpawnRates(30, 0);
        background.newRandom(24, 27);
    }

public:
    MenuScene(Settings& s, Game& g) : settings(s), game(g) {
        restartBackground();
    }

    SceneId onButton(Button b) override {
        if (b == Button::Up)
            selected = (selected + (int)items.size() - 1) % (int)items.size();
        else if (b == Button::Down)
            selected = (selected + 1) % (int)items.size();
        else if (b == Button::A || b == Button::Start) {
            settings.applyTo(game);
            if (selected == 0) {
                game.newRandom(settings.rows, settings.cols);
                return SceneId::Simulation;
            }
            if (selected == 1)
                return SceneId::Editor;
            if (selected == 2) {
                if (settings.filePath.empty()) {
                    messageText = "AUCUN FICHIER";
                    message = 2;
                    return SceneId::None;
                }
                std::string error;
                if (game.loadFile(settings.filePath, error))
                    return SceneId::Simulation;
                std::cerr << error << '\n';
                messageText = "ERREUR FICHIER";
                message = 2;
                return SceneId::None;
            }
            return SceneId::Settings;
        }
        return SceneId::None;
    }

    SceneId update(float dt) override {
        time += dt;
        message -= dt;
        backgroundClock += dt;
        if (backgroundClock > 0.25f) {
            backgroundClock = 0;
            if (!background.step())   // devenu stable : on relance une nouvelle soupe
                restartBackground();
        }
        return SceneId::None;
    }

    void draw(Screen& s) override {
        s.clear(LIGHTEST);
        // Fond animé, en vert pâle pour ne pas gêner la lecture
        const Organism& o = background.getOrganism();
        GridView view(o.getLength(), o.getWidth(), 0, 0, Screen::WIDTH, Screen::HEIGHT);
        for (int r = 0; r < o.getLength(); r++)
            for (int c = 0; c < o.getWidth(); c++)
                if (o.isAliveAt(r, c))
                    view.drawCell(s, r, c, LIGHT);

        // Titre
        s.fillRect(14, 10, 132, 34, LIGHTEST);
        s.drawTextCentered(14, "CONWAY", DARKEST, 2);
        s.drawTextCentered(32, "GAME OF LIFE", DARK);

        // Boîte du menu
        s.fillRect(36, 54, 88, 64, LIGHTEST);
        s.frameRect(36, 54, 88, 64, DARKEST);
        for (int k = 0; k < (int)items.size(); k++) {
            int y = 62 + k * 13;
            s.drawText(54, y, items[k], k == selected ? DARKEST : DARK);
            // Le curseur clignote deux fois par seconde
            if (k == selected && (int)(time * 4) % 2 == 0)
                s.drawText(44, y, ">", DARKEST);
        }

        s.fillRect(0, 130, Screen::WIDTH, 14, LIGHTEST);
        if (message > 0)
            s.drawTextCentered(133, messageText, DARKEST);
        else
            s.drawTextCentered(133, "A: VALIDER", DARK);
    }
};

#endif
