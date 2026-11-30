#ifndef SCENE_EDITOR_CPP
#define SCENE_EDITOR_CPP

#include <string>
#include <vector>
#include "gridview.cpp"
#include "patterns.cpp"
#include "scene.cpp"
#include "settings.cpp"

// Éditeur : on dessine la grille de départ avant de lancer la simulation.
//   Croix  : déplacer le curseur      A      : poser le motif (ou basculer une case)
//   SELECT : motif suivant            START  : lancer la simulation
//   B      : annuler la dernière pose (ou retour au menu s'il n'y a rien à annuler)
//   Clic sur l'écran : poser à cet endroit
class EditorScene : public Scene {
private:
    Settings& settings;
    Game& game;
    std::vector<int> cells;          // 0 = morte, 1 = vivante, 2 = pierre
    std::vector<Pattern> patterns = allPatterns();
    int current = 0;                 // motif choisi
    int cursorRow, cursorCol;
    float time = 0;

    // Pile d'annulation : avant chaque pose, on garde une copie de la grille.
    // B reprend la dernière copie (comme Ctrl+Z).
    std::vector<std::vector<int>> undoStack;

    GridView view() const {
        return GridView(settings.rows, settings.cols, 1, 1, W - 2, H - 14);
    }

    int& cellAt(int r, int c) {
        return cells[r * settings.cols + c];
    }

    // Pose le motif courant avec son coin haut gauche sous le curseur.
    void place() {
        undoStack.push_back(cells);     // sauvegarde avant de modifier
        const Pattern& p = patterns[current];
        if (p.width() == 1 && p.height() == 1) {
            // Une seule case : on fait tourner morte -> vivante -> pierre -> morte
            int& v = cellAt(cursorRow, cursorCol);
            int maxValue = settings.stones ? 2 : 1;
            v = (v + 1) % (maxValue + 1);
            return;
        }
        for (int r = 0; r < p.height(); r++)
            for (int c = 0; c < p.width(); c++) {
                int rr = cursorRow + r, cc = cursorCol + c;
                if (p.isOn(r, c) && rr < settings.rows && cc < settings.cols)
                    cellAt(rr, cc) = 1;
            }
    }

public:
    EditorScene(Settings& s, Game& g)
        : settings(s), game(g), cells(s.rows * s.cols, 0),
          cursorRow(s.rows / 2), cursorCol(s.cols / 2) {}

    SceneId onButton(Button b) override {
        switch (b) {
            case Button::Up:     cursorRow = (cursorRow + settings.rows - 1) % settings.rows; break;
            case Button::Down:   cursorRow = (cursorRow + 1) % settings.rows; break;
            case Button::Left:   cursorCol = (cursorCol + settings.cols - 1) % settings.cols; break;
            case Button::Right:  cursorCol = (cursorCol + 1) % settings.cols; break;
            case Button::A:      place(); break;
            case Button::Select: current = (current + 1) % (int)patterns.size(); break;
            case Button::B:
                if (undoStack.empty())
                    return SceneId::Menu;       // rien à annuler : on quitte l'éditeur
                cells = undoStack.back();       // on remet la grille d'avant
                undoStack.pop_back();
                break;
            case Button::Start:
                settings.applyTo(game);
                game.newFromValues(settings.rows, settings.cols, cells);
                return SceneId::Simulation;
            default: break;
        }
        return SceneId::None;
    }

    SceneId onScreenClick(int x, int y) override {
        int r, c;
        if (view().cellAt(x, y, r, c)) {
            cursorRow = r;
            cursorCol = c;
            place();
        }
        return SceneId::None;
    }

    SceneId update(float dt) override {
        time += dt;
        return SceneId::None;
    }

    // ----- 2e écran de la DS : on dessine directement au stylet -----

    // Sur l'écran tactile, la grille laisse la place à une barre de boutons en bas.
    GridView touchView() const {
        return GridView(settings.rows, settings.cols, 1, 1, W - 2, H - 24);
    }

    TouchPad touchButtons() const override {
        TouchPad pad;
        int y = H - 21, w = (W - 16) / 3;
        pad.add(4, y, w, 18, "MOTIF", Button::Select);
        pad.add(8 + w, y, w, 18, "ANNULER", Button::B);
        pad.add(12 + 2 * w, y, w, 18, "LANCER", Button::Start);
        return pad;
    }

    void drawSecondScreen(Screen& s) override {
        s.clear(LIGHTEST);
        drawGrid(s, touchView());
        touchButtons().draw(s);
    }

    // Toucher un bouton, ou toucher une case pour y poser le motif.
    SceneId onSecondScreenClick(int x, int y) override {
        Button b;
        if (touchButtons().hit(x, y, b))
            return onButton(b);
        int r, c;
        if (touchView().cellAt(x, y, r, c)) {
            cursorRow = r;
            cursorCol = c;
            place();
        }
        return SceneId::None;
    }

    void draw(Screen& s) override {
        s.clear(LIGHTEST);
        drawGrid(s, view());

        s.fillRect(0, H - 11, W, 11, DARKEST);
        s.drawText(2, H - 9, patterns[current].name, LIGHTEST);
        std::string hint = undoStack.empty() ? "START" : "B:ANNULER";
        s.drawText(W - 2 - PixelFont::textWidth(hint), H - 9, hint, LIGHT);
    }

private:
    // Dessine la grille, l'aperçu du motif et le curseur dans la zone "v".
    void drawGrid(Screen& s, const GridView& v) {
        v.drawBackground(s, settings.toroidal);
        for (int r = 0; r < settings.rows; r++)
            for (int c = 0; c < settings.cols; c++) {
                int value = cellAt(r, c);
                v.drawCell(s, r, c, value == 1 ? DARKEST : value == 2 ? DARK : LIGHTEST);
            }

        // Aperçu "fantôme" du motif sous le curseur
        const Pattern& p = patterns[current];
        for (int r = 0; r < p.height(); r++)
            for (int c = 0; c < p.width(); c++) {
                int rr = cursorRow + r, cc = cursorCol + c;
                if (p.isOn(r, c) && rr < settings.rows && cc < settings.cols && cellAt(rr, cc) == 0)
                    v.drawCell(s, rr, cc, LIGHT);
            }
        if ((int)(time * 3) % 2 == 0)
            v.drawCursor(s, cursorRow, cursorCol, DARKEST);
    }
};

#endif
