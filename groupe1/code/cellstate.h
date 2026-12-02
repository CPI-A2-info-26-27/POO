#ifndef CELLSTATE_H
#define CELLSTATE_H

#include <string>

class CellState {
public:
    // destructeur virtuel, obligatoire quand on a des methodes virtuelles
    virtual ~CellState();
    // true si l'etat est vivant
    virtual bool isAlive() const = 0;
    // true si c'est une pierre (false par defaut)
    virtual bool isStone() const;
    // symbole a afficher dans la console
    virtual std::string symbol() const = 0;
};

class AliveState : public CellState {
public:
    // toujours true
    bool isAlive() const override;
    // carre vert
    std::string symbol() const override;
};

class DeadState : public CellState {
public:
    // toujours false
    bool isAlive() const override;
    // carre rouge
    std::string symbol() const override;
};

class StoneState : public CellState {
public:
    // toujours false
    bool isAlive() const override;
    // toujours true
    bool isStone() const override;
    // carre noir
    std::string symbol() const override;
};

// les etats partages, definis une seule fois
extern const AliveState ALIVE_STATE;
extern const DeadState  DEAD_STATE;
extern const StoneState STONE_STATE;

#endif
