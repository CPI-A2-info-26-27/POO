#ifndef SCENE_CPP
#define SCENE_CPP

#include "buttons.cpp"
#include "screen.cpp"
#include "touchpad.cpp"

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

    // ----- Deuxième écran (écran tactile de la DS) -----
    // Par défaut, il affiche une manette tactile : croix, A, B, START, SELECT.
    // Une scène peut redéfinir ces méthodes pour afficher autre chose.

    virtual TouchPad touchButtons() const {
        TouchPad pad;
        int cx = W / 4, cy = H / 2 - 6;          // centre de la croix
        pad.add(cx - 18, cy - 50, 36, 34, "HAUT", Button::Up);
        pad.add(cx - 18, cy + 16, 36, 34, "BAS", Button::Down);
        pad.add(cx - 58, cy - 17, 38, 34, "<", Button::Left);
        pad.add(cx + 20, cy - 17, 38, 34, ">", Button::Right);
        pad.add(W * 3 / 4 - 10, cy - 50, 48, 40, "A", Button::A);
        pad.add(W * 3 / 4 - 50, cy + 2, 48, 40, "B", Button::B);
        pad.add(W / 2 - 62, H - 26, 58, 18, "SELECT", Button::Select);
        pad.add(W / 2 + 4, H - 26, 58, 18, "START", Button::Start);
        return pad;
    }

    virtual void drawSecondScreen(Screen& s) {
        s.clear(LIGHTEST);
        s.drawTextCentered(4, "ECRAN TACTILE", DARK);
        touchButtons().draw(s);
    }

    // Le joueur touche le 2e écran : par défaut, on regarde s'il a touché un bouton.
    virtual SceneId onSecondScreenClick(int x, int y) {
        Button b;
        if (touchButtons().hit(x, y, b))
            return onButton(b);
        return SceneId::None;
    }
};

#endif
