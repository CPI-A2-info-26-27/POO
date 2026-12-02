#include <cstdlib>
#include <ctime>
#include "app.cpp"

// lance l'interface, on peut passer un fichier en argument pour demarrer direct dessus
int main(int argc, char* argv[])
{
    std::srand((unsigned)std::time(nullptr));

    Settings settings;
    if (argc > 1)
        settings.filePath = argv[1];

    App app(settings);
    app.run();
    return 0;
}
