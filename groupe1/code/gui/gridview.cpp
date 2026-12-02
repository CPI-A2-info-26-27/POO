#ifndef GRIDVIEW_CPP
#define GRIDVIEW_CPP

#include <algorithm>
#include <vector>
#include "screen.cpp"

// calcule la taille des cases pour que la grille rentre dans l'ecran, centree
class GridView {
private:
    int rows, cols;
    int cell;
    int ox, oy;

public:
    // constructeur : calcule la taille d'une case pour que la grille tienne dans le rectangle (x, y, w, h)
    GridView(int rows, int cols, int x, int y, int w, int h) : rows(rows), cols(cols) {
        cell = std::max(1, std::min(w / cols, h / rows));
        ox = x + (w - cols * cell) / 2;
        oy = y + (h - rows * cell) / 2;
    }

    // dessine le fond de la grille et son contour (en pointilles si torique)
    void drawBackground(Screen& s, bool toroidal) const {
        s.fillRect(ox, oy, cols * cell, rows * cell, cell >= 3 ? LIGHT : LIGHTEST);
        for (int x = ox - 1; x <= ox + cols * cell; x++)
            if (!toroidal || x % 2 == 0) {
                s.setPixel(x, oy - 1, DARK);
                s.setPixel(x, oy + rows * cell, DARK);
            }
        for (int y = oy - 1; y <= oy + rows * cell; y++)
            if (!toroidal || y % 2 == 0) {
                s.setPixel(ox - 1, y, DARK);
                s.setPixel(ox + cols * cell, y, DARK);
            }
    }

    // colorie une case
    void drawCell(Screen& s, int row, int col, Shade shade) const {
        int size = cell >= 3 ? cell - 1 : cell;
        s.fillRect(ox + col * cell, oy + row * cell, size, size, shade);
    }

    // dessine un carre autour d'une case (le curseur de l'editeur)
    void drawCursor(Screen& s, int row, int col, Shade shade) const {
        s.frameRect(ox + col * cell - 1, oy + row * cell - 1, cell + 1, cell + 1, shade);
    }

    // pixel -> case (pour les clics dans l'editeur)
    bool cellAt(int px, int py, int& row, int& col) const {
        if (px < ox || py < oy)
            return false;
        row = (py - oy) / cell;
        col = (px - ox) / cell;
        return row < rows && col < cols;
    }

    // dessine toute une generation (before = generation d'avant, pour afficher une trainee)
    void drawGeneration(Screen& s, const std::vector<bool>& alive, const std::vector<bool>& stones,
                        const std::vector<bool>* before) const {
        for (int r = 0; r < rows; r++)
            for (int c = 0; c < cols; c++) {
                int k = r * cols + c;
                if (stones[k])
                    drawCell(s, r, c, DARK);
                else if (alive[k])
                    drawCell(s, r, c, DARKEST);
                else if (before != nullptr && (*before)[k])
                    drawCell(s, r, c, LIGHT);
                else if (cell >= 3)
                    drawCell(s, r, c, LIGHTEST);
            }
    }
};

#endif
