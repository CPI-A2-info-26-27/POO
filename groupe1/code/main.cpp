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

// mode console
// ./life [fichier] [nb max de generations]  (sans fichier = grille aleatoire 50x50)
int main(int argc, char* argv[])
{
#ifdef _WIN32
    // sinon les emojis s'affichent mal sous windows
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::srand(std::time(nullptr));

    int maxGenerations = 100;

    // 2e argument (optionnel) : nombre max de generations
    if (argc > 2) {
        maxGenerations = std::atoi(argv[2]);
        if (maxGenerations <= 0) {
            std::cerr << "Le nombre de générations doit être un entier positif.\n";
            return 1;
        }
    }

    Game game;
    game.getOrganism().setStones(true);
    game.setMaxSteps(maxGenerations);

    // planeur.txt -> dossier planeur_out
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

    std::filesystem::path outDir = baseName + "_out";
    if (argc > 1)
        outDir = std::filesystem::path(argv[1]).parent_path() / outDir;
    std::filesystem::create_directories(outDir);

    // a chaque generation on affiche et on ecrit gen_<n>.txt, jusqu'a ce que game.step() renvoie false
    do {
        const Organism& grid = game.getOrganism();
        std::cout << "Generation " << game.getGeneration() << ":\n";
        grid.print();
        std::cout << '\n';

        std::filesystem::path outFile = outDir / ("gen_" + std::to_string(game.getGeneration()) + ".txt");
        if (!grid.saveToFile(outFile.string())) {
            std::cerr << "Impossible d'écrire " << outFile.string() << '\n';
            return 1;
        }
    } while (game.step());

    if (game.isStable())
        std::cout << "Cette génération a déjà eu lieu : la grille est figée ou boucle (période "
                  << game.getPeriod() << ").\n";

    std::cout << "Résultats écrits dans le dossier " << outDir.string() << '\n';
    return 0;
}
