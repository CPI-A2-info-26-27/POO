#ifndef RULES_CPP
#define RULES_CPP

#include "cellstate.cpp"

// regles du jeu de la vie (B3/S23)
class Rules {
public:
    // recoit l'etat actuel d'une cellule et son nombre de voisines vivantes,
    // renvoie l'etat qu'elle aura a la generation suivante
    const CellState* next(const CellState& current, int aliveNeighbors) const {
        // une pierre reste une pierre
        if (current.isStone())
            return &STONE_STATE;

        // vivante avec 2 ou 3 voisines -> survit, morte avec 3 -> nait
        bool survives = current.isAlive() && (aliveNeighbors == 2 || aliveNeighbors == 3);
        bool isBorn   = !current.isAlive() && aliveNeighbors == 3;

        if (survives || isBorn)
            return &ALIVE_STATE;
        return &DEAD_STATE;
    }
};

#endif
