// Interface graphique du jeu de la vie : "Conway Boy".
// Utilisation : ./gameboy [fichier_grille.txt]
// Si un fichier est donné, la simulation démarre directement avec cette grille.

#include <cstdlib>
#include <ctime>
#include <memory>
#include "app.cpp"
#include "gameboy.cpp"

int main(int argc, char* argv[])
{
    std::srand((unsigned)std::time(nullptr));

    Settings settings;
    if (argc > 1)
        settings.filePath = argv[1];

    App app(std::make_unique<GameBoy>(), settings);
    app.run();
    return 0;
}
