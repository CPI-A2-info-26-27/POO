// Interface graphique V2 du jeu de la vie : la V1 (dossier gui/) + l'écran
// d'accueil de chaque console, d'où l'on choisit son jeu.
// La V1 n'est pas modifiée : la V2 réutilise ses fichiers tels quels.
// Utilisation : ./gameboy_v2 [fichier_grille.txt]

#include <cstdlib>
#include <ctime>
#include "app.cpp"

int main(int argc, char* argv[])
{
    std::srand((unsigned)std::time(nullptr));

    Settings settings;
    if (argc > 1)
        settings.filePath = argv[1];

    App app(settings);
    app.loadGames(argv[0]);           // V2 : chemins des autres jeux (gui_v2/games.txt)
    app.run();
    return 0;
}
