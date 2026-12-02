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
    explicit Cell(const CellState* initial);

    bool isAlive() const;
    const CellState* getState() const;

    void addNeighbor(Cell* c);

    void computeNext(const Rules& rules);
    void applyNext();
};

#endif
