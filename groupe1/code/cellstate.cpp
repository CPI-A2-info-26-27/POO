#ifndef CELLSTATE_CPP
#define CELLSTATE_CPP

#include <string>

// classe abstraite pour l'etat d'une cellule, les 3 classes en dessous la redefinissent
class CellState {
public:
    virtual ~CellState() = default;

    // chaque etat doit dire s'il est vivant ou pas (= 0 : obligatoire dans les classes filles)
    virtual bool isAlive() const = 0;

    // par defaut ce n'est pas une pierre, seule StoneState change ca
    virtual bool isStone() const {
        return false;
    }

    // le symbole affiche dans la console pour cet etat
    virtual std::string symbol() const = 0;
};

class AliveState : public CellState {
public:
    // une cellule vivante est... vivante
    bool isAlive() const override {
        return true;
    }

    // carre vert dans la console
    std::string symbol() const override {
        return "🟩 ";
    }
};

class DeadState : public CellState {
public:
    // une cellule morte n'est pas vivante
    bool isAlive() const override {
        return false;
    }

    // carre rouge dans la console
    std::string symbol() const override {
        return "🟥 ";
    }
};

// pierre = obstacle, elle est morte et ne bouge jamais
class StoneState : public CellState {
public:
    // une pierre ne compte jamais comme vivante
    bool isAlive() const override {
        return false;
    }

    // c'est le seul etat qui renvoie true ici
    bool isStone() const override {
        return true;
    }

    // carre noir dans la console
    std::string symbol() const override {
        return "⬛ ";
    }
};

// un seul objet par etat, toutes les cellules pointent dessus (pas besoin d'en recreer)
inline const AliveState ALIVE_STATE;
inline const DeadState  DEAD_STATE;
inline const StoneState STONE_STATE;

#endif
