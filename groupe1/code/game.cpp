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
    // constructeur : la grille fait 1x1 au debut, elle est recreee avec newRandom / loadFile...
    Game() : organism("partie", 1, 1, rules) {}

    // donne acces a la grille (pour la regler ou l'afficher)
    Organism& getOrganism() {
        return organism;
    }

    // pareil mais en lecture seule
    const Organism& getOrganism() const {
        return organism;
    }

    // nombre max de generations (0 = pas de limite)
    void setMaxSteps(int n) {
        maxSteps = n;
    }

    // nouvelle partie avec une grille aleatoire de rows x cols
    void newRandom(int rows, int cols) {
        organism.init_organism(rows, cols);
        resetState();
    }

    // nouvelle partie avec une grille dessinee dans l'editeur (0, 1 ou 2 pour chaque case)
    void newFromValues(int rows, int cols, const std::vector<int>& values) {
        organism.init_from_values(rows, cols, values);
        resetState();
    }

    // nouvelle partie a partir d'un fichier, renvoie false (et le message dans error) si ca rate
    bool loadFile(const std::string& path, std::string& error) {
        resetState();
        return organism.init_from_file(path, error);
    }

    // remet a zero l'etat de la partie (pas finie, pas de cycle)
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

    // true si la grille est revenue a un etat deja vu
    bool isStable() const {
        return stable;
    }

    // periode du cycle trouve (1 = grille figee)
    int getPeriod() const {
        return period;
    }

    // maxSteps a 0 = pas de limite
    bool isFinished() const {
        return stable || (maxSteps > 0 && organism.getStep() >= maxSteps);
    }

    // numero de la generation actuelle
    int getGeneration() const {
        return organism.getStep();
    }
};

#endif
