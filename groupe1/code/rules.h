#ifndef RULES_H
#define RULES_H

#include "cellstate.h"

// next() renvoie l'etat suivant d'une cellule
class Rules {
public:
    const CellState* next(const CellState& current, int aliveNeighbors) const;
};

#endif
