#ifndef RULES_H
#define RULES_H

#include "cellstate.h"

class Rules {
public:
    const CellState* next(const CellState& current, int aliveNeighbors) const;
};

#endif
