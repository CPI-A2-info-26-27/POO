#ifndef SETTINGS_CPP
#define SETTINGS_CPP

#include <string>
#include "../game.cpp"

// tous les reglages du joueur (taille, torique, pierres, vitesse...)
struct Settings {
    int rows = 26;
    int cols = 30;
    bool toroidal = false;
    bool stones = false;
    int alivePercent = 25;
    int stonePercent = 5;
    int maxSteps = 200;
    int speedIndex = 3;
    std::string filePath;

    static const int SPEED_COUNT = 6;
    // temps d'attente entre deux generations, en millisecondes
    int delayMs() const {
        static const int DELAYS[SPEED_COUNT] = {800, 400, 200, 100, 50, 20};
        return DELAYS[speedIndex];
    }

    // a appeler avant de creer la grille
    void applyTo(Game& game) const {
        Organism& o = game.getOrganism();
        o.setToroidal(toroidal);
        o.setStones(stones);
        o.setSpawnRates(alivePercent, stonePercent);
        game.setMaxSteps(maxSteps);
    }
};

#endif
