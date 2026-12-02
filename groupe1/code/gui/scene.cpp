#ifndef SCENE_CPP
#define SCENE_CPP

#include "buttons.cpp"
#include "screen.cpp"
#include "touchpad.cpp"

// chaque ecran du jeu a un identifiant, une scene renvoie celui de la suivante
enum class SceneId { None, Boot, Menu, Settings, Editor, Simulation, Replay, Files };

// classe abstraite pour un ecran du jeu (menu, reglages, simulation...)
// tout est place en fonction de la taille de l'ecran donc ca marche sur les 3 consoles
class Scene {
protected:
    int W = 160;
    int H = 144;

public:
    virtual ~Scene() = default;

    void setScreenSize(int width, int height) {
        W = width;
        H = height;
    }

    virtual SceneId onButton(Button b) = 0;

    virtual SceneId update(float dt) {
        (void)dt;
        return SceneId::None;
    }

    virtual SceneId onScreenClick(int x, int y) {
        (void)x;
        (void)y;
        return SceneId::None;
    }

    virtual void draw(Screen& screen) = 0;

    virtual TouchPad touchButtons() const {
        TouchPad pad;
        int cx = W / 4, cy = H / 2 - 6;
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

    virtual SceneId onSecondScreenClick(int x, int y) {
        Button b;
        if (touchButtons().hit(x, y, b))
            return onButton(b);
        return SceneId::None;
    }
};

#endif
