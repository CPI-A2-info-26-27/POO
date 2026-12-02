#ifndef CELLSTATE_CPP
#define CELLSTATE_CPP

#include <string>

// classe abstraite pour l'etat d'une cellule, les 3 classes en dessous la redefinissent
class CellState {
public:
    virtual ~CellState() = default;

    virtual bool isAlive() const = 0;

    // par defaut ce n'est pas une pierre, seule StoneState change ca
    virtual bool isStone() const {
        return false;
    }

    virtual std::string symbol() const = 0;
};

class AliveState : public CellState {
public:
    bool isAlive() const override {
        return true;
    }

    std::string symbol() const override {
        return "🟩 ";
    }
};

class DeadState : public CellState {
public:
    bool isAlive() const override {
        return false;
    }

    std::string symbol() const override {
        return "🟥 ";
    }
};

// pierre = obstacle, elle est morte et ne bouge jamais
class StoneState : public CellState {
public:
    bool isAlive() const override {
        return false;
    }

    bool isStone() const override {
        return true;
    }

    std::string symbol() const override {
        return "⬛ ";
    }
};

// un seul objet par etat, toutes les cellules pointent dessus (pas besoin d'en recreer)
inline const AliveState ALIVE_STATE;
inline const DeadState  DEAD_STATE;
inline const StoneState STONE_STATE;

#endif
