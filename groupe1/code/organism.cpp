#ifndef ORGANISM_CPP
#define ORGANISM_CPP

#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <algorithm>
#include <cstdlib>

#include "cell.cpp"
#include "cellstate.cpp"
#include "rules.cpp"

class Organism {
private:
    std::string name;
    int length;
    int width;
    bool withStones;
    bool toroidal = false;   // true : les bords se rejoignent (haut/bas, gauche/droite)
    int alivePercent = 10;  // chance (en %) qu'une case soit vivante au départ
    int stonePercent = 11;  // chance (en %) qu'une case soit une pierre (si withStones)
    std::vector<Cell*> grid;
    const Rules& rules;
    std::vector<std::vector<bool>> history;

    Cell* at(int row, int col) const {
        return grid[row * width + col];
    }

    void linkNeighbors(int row, int col) {
        for (int dr = -1; dr <= 1; ++dr)
            for (int dc = -1; dc <= 1; ++dc) {
                if (dr == 0 && dc == 0)
                    continue;
                int r = row + dr;
                int c = col + dc;
                if (toroidal) {
                    // On "replie" les coordonnées : -1 devient la dernière ligne, length devient 0...
                    r = (r + length) % length;
                    c = (c + width) % width;
                    at(row, col)->addNeighbor(at(r, c));
                }
                else if (r >= 0 && r < length && c >= 0 && c < width)
                    at(row, col)->addNeighbor(at(r, c));
            }
    }

    void buildGrid(const std::vector<const CellState*>& states) {
        step = 0;
        for (Cell* c : grid)
            delete c;
        grid.clear();
        history.clear();

        for (const CellState* s : states)
            grid.push_back(new Cell(s));

        for (int row = 0; row < length; ++row)
            for (int col = 0; col < width; ++col)
                linkNeighbors(row, col);

        saveGrid();
    }

    int step;

public:

    Organism(const std::string& n, int l, int w, const Rules& r, bool useStones = false)
        : name(n), length(l), width(w), withStones(useStones), rules(r), step(0) {}

    // Organism possède ses cellules (new/delete) : on interdit la copie,
    // sinon deux Organism supprimeraient les mêmes cellules.
    Organism(const Organism&) = delete;
    Organism& operator=(const Organism&) = delete;

    ~Organism() {
        for (Cell* c : grid)
            delete c;
    }

    void init_organism() {
        std::vector<const CellState*> states;
        for (int k = 0; k < length * width; k++) {
            if (withStones && std::rand() % 100 < stonePercent)
                states.push_back(&STONE_STATE);
            else if (std::rand() % 100 < alivePercent)
                states.push_back(&ALIVE_STATE);
            else
                states.push_back(&DEAD_STATE);
        }
        buildGrid(states);
    }

    // Crée une grille aléatoire d'une nouvelle taille.
    void init_organism(int rows, int cols) {
        length = rows;
        width = cols;
        init_organism();
    }

    // Crée la grille à partir de valeurs 0 (morte), 1 (vivante), 2 (pierre).
    // Utilisé par l'éditeur de l'interface : on dessine, puis on lance.
    void init_from_values(int rows, int cols, const std::vector<int>& values) {
        std::vector<const CellState*> states;
        for (int v : values) {
            if (v == 1)                    states.push_back(&ALIVE_STATE);
            else if (v == 2 && withStones) states.push_back(&STONE_STATE);
            else                           states.push_back(&DEAD_STATE);
        }
        length = rows;
        width = cols;
        buildGrid(states);
    }

    bool init_from_file(const std::string& path, std::string& error) {
        std::ifstream file(path);
        if (!file) {
            error = "Impossible d'ouvrir le fichier : " + path;
            return false;
        }

        int rows = 0, cols = 0;
        if (!(file >> rows >> cols) || rows <= 0 || cols <= 0) {
            error = "La première ligne doit contenir : lignes colonnes (ex : 10 20)";
            return false;
        }

        const int expected = rows * cols;
        std::vector<const CellState*> states;
        char c;
        while ((int)states.size() < expected && file >> c) {
            switch (c) {
                case '0': states.push_back(&DEAD_STATE); break;
                case '1': states.push_back(&ALIVE_STATE); break;
                case '2':
                    if (withStones) states.push_back(&STONE_STATE);
                    else            states.push_back(&DEAD_STATE);
                    break;
                default:
                    error = std::string("Caractère inattendu dans le fichier : '") + c
                          + "' (seuls 0, 1 et 2 sont permis)";
                    return false;
            }
        }

        if ((int)states.size() < expected) {
            error = "Il manque des cellules : " + std::to_string(expected) + " attendues, "
                  + std::to_string(states.size()) + " trouvées";
            return false;
        }

        length = rows;
        width = cols;
        buildGrid(states);
        return true;
    }

    // À appeler avant de créer la grille (init_organism / init_from_file).
    void setToroidal(bool t) {
        toroidal = t;
    }

    // Taux d'apparition en pourcentage (0 à 100), utilisés par init_organism().
    void setSpawnRates(int alivePct, int stonePct) {
        alivePercent = alivePct;
        stonePercent = stonePct;
    }

    bool isToroidal() const {
        return toroidal;
    }

    void setStones(bool s) {
        withStones = s;
    }

    bool hasStones() const {
        return withStones;
    }

    // Lecture d'une case, pour l'affichage (l'interface ne modifie jamais la grille).
    bool isAliveAt(int row, int col) const {
        return at(row, col)->isAlive();
    }

    bool isStoneAt(int row, int col) const {
        return at(row, col)->getState()->isStone();
    }

    int historySize() const {
        return (int)history.size();
    }

    int getLength() const {
        return length;
    }

    int getWidth() const {
        return width;
    }

    int getStep() const {
        return step;
    }

    void nextstep() {
        step++;
        for (Cell* c : grid)
            c->computeNext(rules);
        for (Cell* c : grid)
            c->applyNext();
        saveGrid();
    }

    void saveGrid() {
        std::vector<bool> snapshot;
        for (const Cell* c : grid)
            snapshot.push_back(c->isAlive());
        history.push_back(snapshot);
    }

    const std::vector<bool>& getGrid(int s) const {
        return history[s];
    }

    std::vector<bool> getStones() const {
        std::vector<bool> stones;
        for (const Cell* c : grid)
            stones.push_back(c->getState()->isStone());
        return stones;
    }

    // Écrit la grille actuelle dans un fichier, au même format que l'entrée :
    // "lignes colonnes" sur la première ligne, puis une ligne de 0/1/2 par rangée.
    // Renvoie false si le fichier n'a pas pu être créé.
    bool saveToFile(const std::string& path) const {
        std::ofstream file(path);
        if (!file)
            return false;

        file << length << ' ' << width << '\n';
        for (int row = 0; row < length; ++row) {
            for (int col = 0; col < width; ++col) {
                int value = 0;                       // 0 = morte
                if (isStoneAt(row, col))      value = 2;   // 2 = pierre
                else if (isAliveAt(row, col)) value = 1;   // 1 = vivante
                file << value;
                if (col < width - 1)
                    file << ' ';
            }
            file << '\n';
        }
        return true;
    }

    bool alreadySeen() const {
        auto last = history.end() - 1;
        return std::find(history.begin(), last, history[step]) != last;
    }

    void print() const {
        for (int row = 0; row < length; ++row) {
            for (int col = 0; col < width; ++col)
                std::cout << at(row, col)->getState()->symbol();
            std::cout << '\n';
        }
        std::cout << std::flush;
    }
};

#endif
