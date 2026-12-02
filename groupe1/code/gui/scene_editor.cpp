#ifndef SCENE_EDITOR_CPP
#define SCENE_EDITOR_CPP

#include <string>
#include <vector>
#include "gridview.cpp"
#include "patterns.cpp"
#include "scene.cpp"
#include "settings.cpp"

// editeur : on dessine sa grille ou on pose des motifs, B annule
class EditorScene : public Scene {
private:
    Settings& settings;
    Game& game;
    std::vector<int> cells;
    std::vector<Pattern> patterns = allPatterns();
    int current = 0;
    int cursorRow, cursorCol;
    float time = 0;

    std::vector<std::vector<int>> undoStack;

    GridView view() const {
        return GridView(settings.rows, settings.cols, 1, 1, W - 2, H - 14);
    }

    int& cellAt(int r, int c) {
        return cells[r * settings.cols + c];
    }

    // pose le motif choisi sous le curseur (on garde l'ancienne grille pour pouvoir annuler)
    void place() {
        undoStack.push_back(cells);
        const Pattern& p = patterns[current];
        if (p.width() == 1 && p.height() == 1) {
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
                    return SceneId::Menu;
                cells = undoStack.back();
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
    void drawGrid(Screen& s, const GridView& v) {
        v.drawBackground(s, settings.toroidal);
        for (int r = 0; r < settings.rows; r++)
            for (int c = 0; c < settings.cols; c++) {
                int value = cellAt(r, c);
                v.drawCell(s, r, c, value == 1 ? DARKEST : value == 2 ? DARK : LIGHTEST);
            }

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
