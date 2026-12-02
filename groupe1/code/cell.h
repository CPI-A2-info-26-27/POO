#ifndef CELL_H
#define CELL_H

#include <list>
#include "cellstate.h"

// declaration anticipee, on a juste besoin de savoir que Rules existe
class Rules;

class Cell {
private:
    const CellState* state;
    const CellState* nextState;
    std::list<Cell*> neighbors;

public:
    // constructeur, avec l'etat de depart
    explicit Cell(const CellState* initial);

    // true si la cellule est vivante
    bool isAlive() const;
    // renvoie l'etat actuel
    const CellState* getState() const;

    // ajoute une voisine
    void addNeighbor(Cell* c);

    // calcule l'etat suivant avec les regles
    void computeNext(const Rules& rules);
    // passe a l'etat suivant
    void applyNext();
};

#endif
