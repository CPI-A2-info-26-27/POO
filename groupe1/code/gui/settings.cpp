#ifndef SETTINGS_CPP
#define SETTINGS_CPP

#include <string>
#include "../game.cpp"

// Tous les choix du joueur, modifiés dans l'écran "REGLAGES".
struct Settings {
    int rows = 26;               // 26 x 30 : cases de 5 pixels, bien visibles
    int cols = 30;
    bool toroidal = false;
    bool stones = false;
    int alivePercent = 25;
    int stonePercent = 5;
    int maxSteps = 200;          // la partie s'arrête au plus tard à 200 générations (0 = sans limite)
    int speedIndex = 3;          // indice dans DELAYS
    std::string filePath;        // fichier passé en argument du programme (peut être vide)

    // Durée entre deux générations, en millisecondes (de la plus lente à la plus rapide).
    static const int SPEED_COUNT = 6;
    int delayMs() const {
        static const int DELAYS[SPEED_COUNT] = {800, 400, 200, 100, 50, 20};
        return DELAYS[speedIndex];
    }

    // Transmet les réglages à la partie, juste avant de créer la grille.
    void applyTo(Game& game) const {
        Organism& o = game.getOrganism();
        o.setToroidal(toroidal);
        o.setStones(stones);
        o.setSpawnRates(alivePercent, stonePercent);
        game.setMaxSteps(maxSteps);
    }
};

#endif
