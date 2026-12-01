#ifndef SCENE_BOOT_CPP
#define SCENE_BOOT_CPP

#include <iostream>
#include "scene.cpp"
#include "settings.cpp"

// Écran d'allumage : le logo descend du haut de l'écran, comme sur la vraie console.
// Si un fichier a été donné en argument, la simulation démarre directement après
// (l'énoncé demande que la simulation démarre au lancement du programme).
class BootScene : public Scene {
private:
    Settings& settings;
    Game& game;
    float time = 0;
    bool fileError = false;

    SceneId finish() {
        if (settings.filePath.empty())
            return SceneId::Menu;
        settings.applyTo(game);
        std::string error;
        if (game.loadFile(settings.filePath, error))
            return SceneId::Simulation;
        std::cerr << error << '\n';
        fileError = true;          // on affiche l'erreur puis on va au menu
        time = 0;
        settings.filePath.clear();
        return SceneId::None;
    }

public:
    BootScene(Settings& s, Game& g) : settings(s), game(g) {}

    SceneId onButton(Button b) override {
        (void)b;
        return fileError ? SceneId::Menu : finish();   // n'importe quel bouton passe l'intro
    }

    SceneId update(float dt) override {
        time += dt;
        if (fileError)
            return time > 2.5f ? SceneId::Menu : SceneId::None;
        return time > 2.8f ? finish() : SceneId::None;
    }

    void draw(Screen& s) override {
        s.clear(LIGHTEST);
        if (fileError) {
            s.drawTextCentered(H / 2 - 16, "ERREUR FICHIER", DARKEST);
            s.drawTextCentered(H / 2, "VOIR LE TERMINAL", DARK);
            return;
        }
        // Le logo descend pendant 1,5 s puis s'arrête au milieu.
        float t = std::min(time / 1.5f, 1.f);
        int y = (int)(-20 + t * (H / 2 - 2));   // de -20 à un peu au-dessus du milieu
        s.drawTextCentered(y, "CONWAY", DARKEST, 3);
        if (time > 1.6f)
            s.drawTextCentered(H / 2 + 12, "GAME OF LIFE", DARK);
        if (time > 2.0f)
            s.drawTextCentered(H - 16, "GROUPE 1", DARK);
    }
};

#endif
