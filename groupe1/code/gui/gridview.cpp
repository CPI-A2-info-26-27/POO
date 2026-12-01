#ifndef GRIDVIEW_CPP
#define GRIDVIEW_CPP

#include <algorithm>
#include <vector>
#include "screen.cpp"

// Calcule où dessiner une grille de rows x cols dans une zone de l'écran :
// la taille d'une case est la plus grande possible, et la grille est centrée.
// Sert à la simulation, à l'éditeur et au replay.
class GridView {
private:
    int rows, cols;
    int cell;        // taille d'une case en pixels
    int ox, oy;      // coin haut gauche de la grille

public:
    GridView(int rows, int cols, int x, int y, int w, int h) : rows(rows), cols(cols) {
        cell = std::max(1, std::min(w / cols, h / rows));
        ox = x + (w - cols * cell) / 2;
        oy = y + (h - rows * cell) / 2;
    }

    // Fond et cadre de la grille.
    void drawBackground(Screen& s, bool toroidal) const {
        s.fillRect(ox, oy, cols * cell, rows * cell, cell >= 3 ? LIGHT : LIGHTEST);
        // Cadre plein pour une grille normale, pointillé si elle est torique
        // (les bords "communiquent").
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

    // Dessine une case. Si les cases sont assez grandes, on laisse 1 pixel
    // d'écart pour voir le quadrillage.
    void drawCell(Screen& s, int row, int col, Shade shade) const {
        int size = cell >= 3 ? cell - 1 : cell;
        s.fillRect(ox + col * cell, oy + row * cell, size, size, shade);
    }

    // Contour d'une case (pour le curseur de l'éditeur).
    void drawCursor(Screen& s, int row, int col, Shade shade) const {
        s.frameRect(ox + col * cell - 1, oy + row * cell - 1, cell + 1, cell + 1, shade);
    }

    // Quelle case est sous le pixel (px, py) de l'écran ?
    bool cellAt(int px, int py, int& row, int& col) const {
        if (px < ox || py < oy)
            return false;
        row = (py - oy) / cell;
        col = (px - ox) / cell;
        return row < rows && col < cols;
    }

    // Dessine une génération complète.
    // alive  : cases vivantes (une génération de l'historique d'Organism)
    // stones : cases pierres
    // before : génération précédente (ou nullptr) ; les cellules qui viennent de
    //          mourir sont dessinées en vert pâle, ça laisse une "traînée" sympa.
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
