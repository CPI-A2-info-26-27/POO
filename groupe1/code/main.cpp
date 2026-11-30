#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>
#include "organism.cpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main(int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // la console Windows affiche l'UTF-8 (les émojis)
#endif
    std::srand(std::time(nullptr));

    const int width = 50, length = 50;
    const int maxGenerations = 100;
    const bool withStones = false;

    ConwayRules rules;
    Organism o("test", length, width, rules, withStones);

    if (argc > 1) {
        std::string error;
        if (!o.init_from_file(argv[1], error)) {
            std::cerr << error << '\n';
            return 1;
        }
    } else {
        o.init_organism();
    }

    for (int gen = 0; gen <= maxGenerations; ++gen) {
        std::cout << "Generation " << o.getStep() << ":\n";
        o.print();
        std::cout << '\n';

        if (o.alreadySeen()) {
            std::cout << "This generation already happened: the organism is stable or looping.\n";
            break;
        }

        o.nextstep();
    }

    return 0;
}
