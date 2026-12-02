#ifndef ORGANISM_H
#define ORGANISM_H

#include <string>
#include <vector>
#include "cell.h"
#include "rules.h"

// declarations de la grille (le code est dans organism.cpp)
class Organism {
private:
    std::string name;
    int length;
    int width;
    bool withStones;
    std::vector<Cell*> grid;
    const Rules& rules;
    std::vector<std::vector<bool>> history;

    // renvoie la cellule a la ligne row et la colonne col
    Cell* at(int row, int col) const;
    // relie une cellule a ses voisines
    void linkNeighbors(int row, int col);
    // cree les cellules a partir d'une liste d'etats
    void buildGrid(const std::vector<const CellState*>& states);

public:
    int step;

    // constructeur
    Organism(const std::string& n, int l, int w, const Rules& r, bool useStones = false);
    // destructeur, supprime les cellules
    ~Organism();

    // cree une grille aleatoire
    void init_organism();
    // cree la grille a partir d'un fichier
    bool init_from_file(const std::string& path, std::string& error);

    // nombre de lignes
    int getLength() const;
    // nombre de colonnes
    int getWidth() const;
    // numero de la generation
    int getStep() const;

    // passe a la generation suivante
    void nextstep();
    // ajoute la grille actuelle a l'historique
    void saveGrid();
    // grille d'une generation de l'historique
    const std::vector<bool>& getGrid(int s) const;
    // quelles cases sont des pierres
    std::vector<bool> getStones() const;
    // true si la grille actuelle a deja existe
    bool alreadySeen() const;
    // affiche la grille dans la console
    void tab() const;
};

#endif
