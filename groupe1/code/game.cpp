#ifndef GAME_CPP
#define GAME_CPP

#include <string>
#include <vector>
#include "organism.cpp"

// Le "Jeu" : il pilote une partie.
// - Organism = la grille et ses cellules (le "quoi")
// - Game     = le déroulement de la partie (le "quand s'arrêter")
// L'interface graphique et le mode console passent tous les deux par Game.
class Game {
private:
    ConwayRules rules;      // déclaré AVANT organism : il doit exister quand organism est construit
    Organism organism;
    int maxSteps = 0;       // 0 = pas de limite
    bool stable = false;    // true quand la grille revient dans un état déjà vu

public:
    Game() : organism("partie", 1, 1, rules) {}

    // Accès à la grille (réglages avant création, puis lecture pour l'affichage).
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
        stable = false;
    }

    void newFromValues(int rows, int cols, const std::vector<int>& values) {
        organism.init_from_values(rows, cols, values);
        stable = false;
    }

    bool loadFile(const std::string& path, std::string& error) {
        stable = false;
        return organism.init_from_file(path, error);
    }

    // Avance d'une génération. Renvoie false si la partie était déjà finie.
    bool step() {
        if (isFinished())
            return false;
        organism.nextstep();
        stable = organism.alreadySeen();
        return true;
    }

    bool isStable() const {
        return stable;
    }

    bool isFinished() const {
        return stable || (maxSteps > 0 && organism.getStep() >= maxSteps);
    }

    int getGeneration() const {
        return organism.getStep();
    }
};

#endif
