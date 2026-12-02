#ifndef GAME_CPP
#define GAME_CPP

#include <string>
#include <vector>
#include "organism.cpp"

// Game gere la partie : avancer et savoir quand s'arreter
// Organism c'est juste la grille
class Game {
private:
    // rules doit etre declare avant organism car organism en garde une reference
    Rules rules;
    Organism organism;
    int maxSteps = 0;
    bool stable = false;
    int period = 0;
    bool ignoreCycles = false;

public:
    Game() : organism("partie", 1, 1, rules) {}

    Organism& getOrganism() {
        return organism;
    }

    const Organism& getOrganism() const {
        return organism;
    }

    void setMaxSteps(int n) {
        maxSteps = n;
    }

    void newRandom(int rows, int cols) {
        organism.init_organism(rows, cols);
        resetState();
    }

    void newFromValues(int rows, int cols, const std::vector<int>& values) {
        organism.init_from_values(rows, cols, values);
        resetState();
    }

    bool loadFile(const std::string& path, std::string& error) {
        resetState();
        return organism.init_from_file(path, error);
    }

    void resetState() {
        stable = false;
        period = 0;
        ignoreCycles = false;
    }

    // pour continuer meme si on a detecte un cycle (ex le pulsar)
    void keepGoing() {
        stable = false;
        ignoreCycles = true;
    }

    // renvoie false si la partie etait deja finie
    bool step() {
        if (isFinished())
            return false;
        organism.nextstep();
        if (!ignoreCycles && organism.alreadySeen()) {
            stable = true;
            period = computePeriod();
        }
        return true;
    }

    // on cherche depuis combien de generations la grille n'avait pas ete la meme
    int computePeriod() const {
        int now = organism.getStep();
        for (int s = now - 1; s >= 0; s--)
            if (organism.getGrid(s) == organism.getGrid(now))
                return now - s;
        return 0;
    }

    bool isStable() const {
        return stable;
    }

    int getPeriod() const {
        return period;
    }

    // maxSteps a 0 = pas de limite
    bool isFinished() const {
        return stable || (maxSteps > 0 && organism.getStep() >= maxSteps);
    }

    int getGeneration() const {
        return organism.getStep();
    }
};

#endif
