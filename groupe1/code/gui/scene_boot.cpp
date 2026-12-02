#ifndef SCENE_BOOT_CPP
#define SCENE_BOOT_CPP

#include <iostream>
#include "scene.cpp"
#include "settings.cpp"

// ecran d'allumage, le logo descend
class BootScene : public Scene {
private:
    Settings& settings;
    Game& game;
    float time = 0;
    bool fileError = false;

    // fin de l'allumage : on charge le fichier donne au lancement, sinon on va au menu
    SceneId finish() {
        if (settings.filePath.empty())
            return SceneId::Menu;
        settings.applyTo(game);
        std::string error;
        if (game.loadFile(settings.filePath, error))
            return SceneId::Simulation;
        std::cerr << error << '\n';
        fileError = true;
        time = 0;
        settings.filePath.clear();
        return SceneId::None;
    }

public:
    // constructeur
    BootScene(Settings& s, Game& g) : settings(s), game(g) {}

    // n'importe quel bouton passe l'animation
    SceneId onButton(Button b) override {
        (void)b;
        return fileError ? SceneId::Menu : finish();
    }

    // fait descendre le logo, puis passe a la suite au bout de quelques secondes
    SceneId update(float dt) override {
        time += dt;
        if (fileError)
            return time > 2.5f ? SceneId::Menu : SceneId::None;
        return time > 2.8f ? finish() : SceneId::None;
    }

    // dessine le logo (ou le message d'erreur si le fichier est mauvais)
    void draw(Screen& s) override {
        s.clear(LIGHTEST);
        if (fileError) {
            s.drawTextCentered(H / 2 - 16, "ERREUR FICHIER", DARKEST);
            s.drawTextCentered(H / 2, "VOIR LE TERMINAL", DARK);
            return;
        }
        float t = std::min(time / 1.5f, 1.f);
        int y = (int)(-20 + t * (H / 2 - 2));
        s.drawTextCentered(y, "CONWAY", DARKEST, 3);
        if (time > 1.6f)
            s.drawTextCentered(H / 2 + 12, "GAME OF LIFE", DARK);
        if (time > 2.0f)
            s.drawTextCentered(H - 16, "GROUPE 1", DARK);
    }
};

#endif
