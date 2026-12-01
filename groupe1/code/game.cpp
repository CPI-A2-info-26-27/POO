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
    int period = 0;         // 1 = figée, 2 ou plus = cycle (oscillateur)
    bool ignoreCycles = false;  // le joueur a choisi de continuer malgré tout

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

    // Continuer la simulation même si un cycle a été détecté (ex : un pulsar).
    void keepGoing() {
        stable = false;
        ignoreCycles = true;
    }

    // Avance d'une génération. Renvoie false si la partie était déjà finie.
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

    // Nombre de générations entre deux états identiques.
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

    bool isFinished() const {
        return stable || (maxSteps > 0 && organism.getStep() >= maxSteps);
    }

    int getGeneration() const {
        return organism.getStep();
    }
};

#endif
