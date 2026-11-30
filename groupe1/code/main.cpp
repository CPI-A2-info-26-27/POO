#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <string>
#include "organism.cpp"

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
int main(int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // la console Windows affiche l'UTF-8 (les émojis)
#endif
    std::srand(std::time(nullptr));

    const int width = 50, length = 50;
    int maxGenerations = 100;
    const bool withStones = true;  // les pierres (2) du fichier sont gardées

    // Deuxième argument facultatif : le nombre maximum de générations.
    if (argc > 2) {
        maxGenerations = std::atoi(argv[2]);
        if (maxGenerations <= 0) {
            std::cerr << "Le nombre de générations doit être un entier positif.\n";
            return 1;
        }
    }

    ConwayRules rules;
    Organism o("test", length, width, rules, withStones);

    // Nom du dossier de sortie : "planeur.txt" donne "planeur_out".
    std::string baseName = "aleatoire";

    if (argc > 1) {
        std::string error;
        if (!o.init_from_file(argv[1], error)) {
            std::cerr << error << '\n';
            return 1;
        }
        baseName = std::filesystem::path(argv[1]).stem().string();
    } else {
        o.init_organism();
    }

    // Le dossier est créé à côté du fichier d'entrée (ou ici sans fichier).
    std::filesystem::path outDir = baseName + "_out";
    if (argc > 1)
        outDir = std::filesystem::path(argv[1]).parent_path() / outDir;
    std::filesystem::create_directories(outDir);

    for (int gen = 0; gen <= maxGenerations; ++gen) {
        std::cout << "Generation " << o.getStep() << ":\n";
        o.print();
        std::cout << '\n';

        // Sauvegarde de cette génération : gen_0.txt, gen_1.txt, ...
        std::filesystem::path outFile = outDir / ("gen_" + std::to_string(o.getStep()) + ".txt");
        if (!o.saveToFile(outFile.string())) {
            std::cerr << "Impossible d'écrire " << outFile.string() << '\n';
            return 1;
        }

        if (o.alreadySeen()) {
            std::cout << "This generation already happened: the organism is stable or looping.\n";
            break;
        }

        o.nextstep();
    }

    std::cout << "Résultats écrits dans le dossier " << outDir.string() << '\n';
    return 0;
}
