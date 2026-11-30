#ifndef RULES_CPP
#define RULES_CPP

#include "cellstate.cpp"

// Classe abstraite : une "règle" sait calculer le prochain état d'une cellule.
// On peut créer d'autres règles plus tard (HighLife, Seeds...) sans toucher
// à Cell ni à Organism : il suffit d'hériter de Rules.
class Rules {
public:
    virtual ~Rules() = default;
    virtual const CellState* next(const CellState& current, int aliveNeighbors) const = 0;
};

// La règle classique de Conway (B3/S23).
class ConwayRules : public Rules {
public:
    const CellState* next(const CellState& current, int aliveNeighbors) const override {
        if (current.isStone())
            return &STONE_STATE;

        bool survives = current.isAlive() && (aliveNeighbors == 2 || aliveNeighbors == 3);
        bool isBorn   = !current.isAlive() && aliveNeighbors == 3;

        if (survives || isBorn)
            return &ALIVE_STATE;
        return &DEAD_STATE;
    }
};

#endif
