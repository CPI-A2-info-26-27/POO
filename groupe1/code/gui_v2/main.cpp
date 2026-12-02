#include <cstdlib>
#include <ctime>
#include "app.cpp"

// V2 : on arrive sur l'accueil de la console et on choisit un jeu
int main(int argc, char* argv[])
{
    std::srand((unsigned)std::time(nullptr));

    Settings settings;
    if (argc > 1)
        settings.filePath = argv[1];

    App app(settings);
    app.loadGames(argv[0]);
    app.run();
    return 0;
}
