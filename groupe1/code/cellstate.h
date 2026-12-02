#ifndef CELLSTATE_H
#define CELLSTATE_H

#include <string>

class CellState {
public:
    virtual ~CellState();
    virtual bool isAlive() const = 0;
    virtual bool isStone() const;
    virtual std::string symbol() const = 0;
};

class AliveState : public CellState {
public:
    bool isAlive() const override;
    std::string symbol() const override;
};

class DeadState : public CellState {
public:
    bool isAlive() const override;
    std::string symbol() const override;
};

class StoneState : public CellState {
public:
    bool isAlive() const override;
    bool isStone() const override;
    std::string symbol() const override;
};

// les etats partages, definis une seule fois
extern const AliveState ALIVE_STATE;
extern const DeadState  DEAD_STATE;
extern const StoneState STONE_STATE;

#endif
