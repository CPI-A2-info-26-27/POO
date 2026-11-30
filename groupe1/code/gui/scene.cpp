#ifndef SCENE_CPP
#define SCENE_CPP

#include "buttons.cpp"
#include "screen.cpp"

// Identifiant de chaque écran du jeu. None = "on reste sur la scène actuelle".
enum class SceneId { None, Boot, Menu, Settings, Editor, Simulation, Replay, Files };

// Classe abstraite : un écran du jeu (menu, réglages, simulation...).
// Une scène reçoit des boutons logiques et dessine dans l'écran 160x144.
// Elle ne connaît ni SFML window, ni la console : on peut donc la réutiliser
// telle quelle sur la DS ou la Switch.
// Chaque méthode renvoie la scène suivante : c'est l'App qui fait le changement.
class Scene {
protected:
    // Taille de l'écran de la console actuelle (160 x 144 sur la Game Boy).
    // Les scènes placent tout par rapport à W et H : elles s'adaptent donc
    // à n'importe quelle console.
    int W = 160;
    int H = 144;

public:
    virtual ~Scene() = default;

    // Appelée par l'App à la création de la scène et quand on change de console.
    void setScreenSize(int width, int height) {
        W = width;
        H = height;
    }

    // Le joueur a appuyé sur un bouton.
    virtual SceneId onButton(Button b) = 0;

    // Appelée à chaque image ; dt = temps écoulé en secondes.
    virtual SceneId update(float dt) {
        (void)dt;
        return SceneId::None;
    }

    // Le joueur a cliqué directement sur l'écran (pixel x, y). Facultatif.
    virtual SceneId onScreenClick(int x, int y) {
        (void)x;
        (void)y;
        return SceneId::None;
    }

    virtual void draw(Screen& screen) = 0;
};

#endif
