#ifndef CELL_CPP
#define CELL_CPP

#include <list>
#include "cellstate.cpp"
#include "rules.cpp"

// une case de la grille : son etat, l'etat d'apres et ses voisines
class Cell {
private:
    const CellState* state;
    const CellState* nextState;
    std::list<Cell*> neighbors;

public:
    // constructeur : la cellule commence avec l'etat donne (vivante, morte ou pierre)
    explicit Cell(const CellState* initial) : state(initial), nextState(initial) {}

    // true si la cellule est vivante en ce moment
    bool isAlive() const {
        return state->isAlive();
    }

    // renvoie l'etat actuel de la cellule
    const CellState* getState() const {
        return state;
    }

    // ajoute une voisine a la liste (appele une seule fois, quand on cree la grille)
    void addNeighbor(Cell* c) {
        neighbors.push_back(c);
    }

    // on compte les voisines vivantes puis on demande aux regles le prochain etat
    void computeNext(const Rules& rules) {
        int alive = 0;
        for (const Cell* n : neighbors)
            if (n->isAlive())
                alive++;
        nextState = rules.next(*state, alive);
    }

    // appele seulement quand toutes les cellules ont calcule leur etat suivant
    void applyNext() {
        state = nextState;
    }
};

#endif
