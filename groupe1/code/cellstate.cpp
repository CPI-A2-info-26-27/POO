#ifndef CELLSTATE_CPP
#define CELLSTATE_CPP

#include <string>

class CellState {
public:
    virtual ~CellState() = default;

    virtual bool isAlive() const = 0;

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

inline const AliveState ALIVE_STATE;
inline const DeadState  DEAD_STATE;
inline const StoneState STONE_STATE;

#endif
