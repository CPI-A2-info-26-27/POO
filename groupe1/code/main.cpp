#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <string>
#include "game.cpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// Mode console.
//   ./life                       -> grille aléatoire 50x50, résultats dans aleatoire_out/
//   ./life planeur.txt           -> grille du fichier, résultats dans planeur_out/
//   ./life planeur.txt 20        -> pareil, mais 20 générations au maximum
// Chaque génération est écrite dans <nom>_out/gen_<n>.txt, au même format que l'entrée.
// Comme l'interface graphique, le mode console passe par Game pour piloter la partie.
int main(int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // la console Windows affiche l'UTF-8 (les émojis)
#endif
    std::srand(std::time(nullptr));

    int maxGenerations = 100;

    // Deuxième argument facultatif : le nombre maximum de générations.
    if (argc > 2) {
        maxGenerations = std::atoi(argv[2]);
        if (maxGenerations <= 0) {
            std::cerr << "Le nombre de générations doit être un entier positif.\n";
            return 1;
        }
    }

    // Le jeu : il contient la grille (Organism) et les règles (ConwayRules).
    Game game;
    game.getOrganism().setStones(true);   // les pierres (2) du fichier sont gardées
    game.setMaxSteps(maxGenerations);

    // Nom du dossier de sortie : "planeur.txt" donne "planeur_out".
    std::string baseName = "aleatoire";

    if (argc > 1) {
        std::string error;
        if (!game.loadFile(argv[1], error)) {
            std::cerr << error << '\n';
            return 1;
        }
        baseName = std::filesystem::path(argv[1]).stem().string();
    } else {
        game.newRandom(50, 50);
    }

    // Le dossier est créé à côté du fichier d'entrée (ou ici sans fichier).
    std::filesystem::path outDir = baseName + "_out";
    if (argc > 1)
        outDir = std::filesystem::path(argv[1]).parent_path() / outDir;
    std::filesystem::create_directories(outDir);

    // Boucle de la partie : on affiche et on sauvegarde la génération actuelle,
    // puis on demande à Game d'avancer. game.step() renvoie false quand la partie
    // est finie (grille stable ou nombre maximum de générations atteint).
    do {
        const Organism& grid = game.getOrganism();
        std::cout << "Generation " << game.getGeneration() << ":\n";
        grid.print();
        std::cout << '\n';

        // Sauvegarde de cette génération : gen_0.txt, gen_1.txt, ...
        std::filesystem::path outFile = outDir / ("gen_" + std::to_string(game.getGeneration()) + ".txt");
        if (!grid.saveToFile(outFile.string())) {
            std::cerr << "Impossible d'écrire " << outFile.string() << '\n';
            return 1;
        }
    } while (game.step());

    // Pourquoi la partie s'est arrêtée ?
    if (game.isStable())
        std::cout << "Cette génération a déjà eu lieu : la grille est figée ou boucle (période "
                  << game.getPeriod() << ").\n";

    std::cout << "Résultats écrits dans le dossier " << outDir.string() << '\n';
    return 0;
}
