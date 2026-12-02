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

// la grille : elle cree les cellules, les relie entre elles et garde l'historique
class Organism {
private:
    std::string name;
    int length;
    int width;
    bool withStones;
    bool toroidal = false;
    int alivePercent = 10;
    int stonePercent = 11;
    std::vector<Cell*> grid;
    const Rules& rules;
    std::vector<std::vector<bool>> history;

    // la grille est stockee dans un vector 1D, donc on convertit (ligne, colonne) en indice
    Cell* at(int row, int col) const {
        return grid[row * width + col];
    }

    // on donne a chaque cellule ses 8 voisines (moins sur les bords si la grille n'est pas torique)
    void linkNeighbors(int row, int col) {
        for (int dr = -1; dr <= 1; ++dr)
            for (int dc = -1; dc <= 1; ++dc) {
                if (dr == 0 && dc == 0)
                    continue;
                int r = row + dr;
                int c = col + dc;
                if (toroidal) {
                    // en torique on fait le tour : -1 devient la derniere ligne
                    r = (r + length) % length;
                    c = (c + width) % width;
                    at(row, col)->addNeighbor(at(r, c));
                }
                else if (r >= 0 && r < length && c >= 0 && c < width)
                    at(row, col)->addNeighbor(at(r, c));
            }
    }

    // supprime l'ancienne grille et en refait une avec les etats donnes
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

public:
    int step;

    // constructeur : nom, taille, regles a utiliser et pierres oui/non
    // la grille n'est pas encore creee, il faut appeler init_organism ou init_from_file
    Organism(const std::string& n, int l, int w, const Rules& r, bool useStones = false)
        : name(n), length(l), width(w), withStones(useStones), rules(r), step(0) {}

    // destructeur : on supprime les cellules creees avec new
    ~Organism() {
        for (Cell* c : grid)
            delete c;
    }

    // grille aleatoire (pierres et vivantes selon les pourcentages)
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

    // pareil mais en changeant la taille de la grille avant
    void init_organism(int rows, int cols) {
        length = rows;
        width = cols;
        init_organism();
    }

    // utilise par l'editeur de la gui : 0 morte, 1 vivante, 2 pierre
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

    // lecture du fichier : la 1ere ligne c'est lignes colonnes, ensuite les 0/1/2
    // si le fichier est mauvais on met le message dans error et on renvoie false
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

        // on ne touche a la grille qu'une fois tout le fichier lu
        length = rows;
        width = cols;
        buildGrid(states);
        return true;
    }

    // a appeler avant de creer la grille sinon ca ne change rien
    void setToroidal(bool t) {
        toroidal = t;
    }

    // regle les pourcentages de vivantes et de pierres pour la grille aleatoire
    void setSpawnRates(int alivePct, int stonePct) {
        alivePercent = alivePct;
        stonePercent = stonePct;
    }

    // true si la grille est torique
    bool isToroidal() const {
        return toroidal;
    }

    // active ou desactive les pierres
    void setStones(bool s) {
        withStones = s;
    }

    // true si la case (row, col) est vivante
    bool isAliveAt(int row, int col) const {
        return at(row, col)->isAlive();
    }

    // true si la case (row, col) est une pierre
    bool isStoneAt(int row, int col) const {
        return at(row, col)->getState()->isStone();
    }

    // nombre de generations gardees dans l'historique
    int historySize() const {
        return (int)history.size();
    }

    // nombre de lignes
    int getLength() const {
        return length;
    }

    // nombre de colonnes
    int getWidth() const {
        return width;
    }

    // numero de la generation actuelle
    int getStep() const {
        return step;
    }

    // deux boucles : d'abord tout le monde calcule, ensuite tout le monde change
    // sinon les cellules verraient deja le nouvel etat de leurs voisines
    void nextstep() {
        step++;
        for (Cell* c : grid)
            c->computeNext(rules);
        for (Cell* c : grid)
            c->applyNext();
        saveGrid();
    }

    // ajoute une copie de la grille actuelle (vivante ou non pour chaque case) a l'historique
    void saveGrid() {
        std::vector<bool> snapshot;
        for (const Cell* c : grid)
            snapshot.push_back(c->isAlive());
        history.push_back(snapshot);
    }

    // renvoie la grille de la generation s, prise dans l'historique
    const std::vector<bool>& getGrid(int s) const {
        return history[s];
    }

    // renvoie pour chaque case si c'est une pierre ou pas
    std::vector<bool> getStones() const {
        std::vector<bool> stones;
        for (const Cell* c : grid)
            stones.push_back(c->getState()->isStone());
        return stones;
    }

    // meme format que les fichiers d'entree
    bool saveToFile(const std::string& path) const {
        std::ofstream file(path);
        if (!file)
            return false;

        file << length << ' ' << width << '\n';
        for (int row = 0; row < length; ++row) {
            for (int col = 0; col < width; ++col) {
                int value = 0;
                if (isStoneAt(row, col))      value = 2;
                else if (isAliveAt(row, col)) value = 1;
                file << value;
                if (col < width - 1)
                    file << ' ';
            }
            file << '\n';
        }
        return true;
    }

    // true si la grille actuelle existe deja dans l'historique (figee ou cycle)
    bool alreadySeen() const {
        auto last = history.end() - 1;
        return std::find(history.begin(), last, history[step]) != last;
    }

    // affichage console avec les emojis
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
