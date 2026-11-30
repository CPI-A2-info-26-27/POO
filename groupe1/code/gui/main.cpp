// Interface graphique du jeu de la vie : "Conway Boy".
// Étape 2 : on ouvre la fenêtre avec la Game Boy et on teste les boutons.

#include <memory>
#include "app.cpp"
#include "gameboy.cpp"

int main()
{
    App app(std::make_unique<GameBoy>());
    app.run();
    return 0;
}
