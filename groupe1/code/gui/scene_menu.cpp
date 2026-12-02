#ifndef SCENE_MENU_CPP
#define SCENE_MENU_CPP

#include <string>
#include <vector>
#include "gridview.cpp"
#include "scene.cpp"
#include "settings.cpp"

// menu principal, avec un jeu de la vie qui tourne en fond
class MenuScene : public Scene {
private:
    Settings& settings;
    Game& game;
    std::vector<std::string> items = {"JOUER", "DESSINER", "FICHIER", "REGLAGES"};
    int selected = 0;
    float time = 0;

    Game background;
    float backgroundClock = 0;

    // relance une grille aleatoire pour le fond
    void restartBackground() {
        Organism& o = background.getOrganism();
        o.setToroidal(true);
        o.setSpawnRates(30, 0);
        background.newRandom(24, 27);
    }

public:
    // constructeur : lance la grille du fond
    MenuScene(Settings& s, Game& g) : settings(s), game(g) {
        restartBackground();
    }

    // haut/bas pour choisir une ligne du menu, A ou START pour valider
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
            if (selected == 2)
                return SceneId::Files;
            return SceneId::Settings;
        }
        return SceneId::None;
    }

    // fait avancer la grille du fond toutes les 0.25 s
    SceneId update(float dt) override {
        time += dt;
        backgroundClock += dt;
        if (backgroundClock > 0.25f) {
            backgroundClock = 0;
            if (!background.step())
                restartBackground();
        }
        return SceneId::None;
    }

    // dessine la grille du fond puis le menu par dessus
    void draw(Screen& s) override {
        s.clear(LIGHTEST);
        const Organism& o = background.getOrganism();
        GridView view(o.getLength(), o.getWidth(), 0, 0, W, H);
        for (int r = 0; r < o.getLength(); r++)
            for (int c = 0; c < o.getWidth(); c++)
                if (o.isAliveAt(r, c))
                    view.drawCell(s, r, c, LIGHT);

        s.fillRect((W - 132) / 2, 10, 132, 34, LIGHTEST);
        s.drawTextCentered(14, "CONWAY", DARKEST, 2);
        s.drawTextCentered(32, "GAME OF LIFE", DARK);

        int bx = (W - 88) / 2;
        s.fillRect(bx, 54, 88, 64, LIGHTEST);
        s.frameRect(bx, 54, 88, 64, DARKEST);
        for (int k = 0; k < (int)items.size(); k++) {
            int y = 62 + k * 13;
            s.drawText(bx + 18, y, items[k], k == selected ? DARKEST : DARK);
            if (k == selected && (int)(time * 4) % 2 == 0)
                s.drawText(bx + 8, y, ">", DARKEST);
        }

        s.fillRect(0, H - 14, W, 14, LIGHTEST);
        s.drawTextCentered(H - 11, "A: VALIDER", DARK);
    }
};

#endif
