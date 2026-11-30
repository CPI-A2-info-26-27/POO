// Tests unitaires du jeu de la vie (groupe 1).
// Chaque test prépare une petite grille, fait avancer le jeu,
// puis vérifie le résultat attendu. Le programme affiche OK ou ECHEC pour chaque test.
//
// Compilation : g++ -std=c++17 -Wall -Wextra -o tests tests.cpp
// Lancement   : ./tests   (Windows : tests.exe)

#include <cstdio>
#include <iostream>
#include <string>
#include <vector>
#include "game.cpp"

int failures = 0;   // nombre de vérifications qui ont échoué

// Vérifie une condition et affiche le résultat.
void check(bool condition, const std::string& testName) {
    if (condition) {
        std::cout << "[OK]     " << testName << '\n';
    } else {
        std::cout << "[ECHEC]  " << testName << '\n';
        failures++;
    }
}

// 1. Les règles de Conway, testées directement sur ConwayRules.
void testRules() {
    ConwayRules rules;
    check(rules.next(DEAD_STATE, 3)  == &ALIVE_STATE, "regles : une morte avec 3 voisines nait");
    check(rules.next(DEAD_STATE, 2)  == &DEAD_STATE,  "regles : une morte avec 2 voisines reste morte");
    check(rules.next(ALIVE_STATE, 2) == &ALIVE_STATE, "regles : une vivante avec 2 voisines survit");
    check(rules.next(ALIVE_STATE, 1) == &DEAD_STATE,  "regles : une vivante avec 1 voisine meurt (solitude)");
    check(rules.next(ALIVE_STATE, 4) == &DEAD_STATE,  "regles : une vivante avec 4 voisines meurt (etouffement)");
    check(rules.next(STONE_STATE, 3) == &STONE_STATE, "regles : une pierre reste une pierre");
}

// 2. Un bloc 2x2 ne bouge jamais : la partie est "figee" (periode 1).
void testBlock() {
    Game game;
    game.newFromValues(4, 4, {
        0, 0, 0, 0,
        0, 1, 1, 0,
        0, 1, 1, 0,
        0, 0, 0, 0 });
    game.step();
    check(game.isStable() && game.getPeriod() == 1, "bloc 2x2 : grille figee, periode 1");
}

// 3. Le clignotant : horizontal -> vertical -> horizontal, donc periode 2.
void testBlinker() {
    Game game;
    game.newFromValues(5, 5, {
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 1, 1, 1, 0,
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0 });

    game.step();
    const Organism& o = game.getOrganism();
    bool vertical = o.isAliveAt(1, 2) && o.isAliveAt(2, 2) && o.isAliveAt(3, 2)
                 && !o.isAliveAt(2, 1) && !o.isAliveAt(2, 3);
    check(vertical, "clignotant : vertical apres 1 generation");

    game.step();
    check(game.isStable() && game.getPeriod() == 2, "clignotant : cycle de periode 2");
}

// 4. Le planeur : apres 4 generations, meme forme decalee d'une case en bas a droite.
void testGlider() {
    Game game;
    std::vector<int> start(8 * 8, 0);
    start[0 * 8 + 1] = 1;
    start[1 * 8 + 2] = 1;
    start[2 * 8 + 0] = 1;
    start[2 * 8 + 1] = 1;
    start[2 * 8 + 2] = 1;
    game.newFromValues(8, 8, start);

    for (int i = 0; i < 4; i++)
        game.step();

    // On compare chaque case avec la case de depart decalee de (1, 1).
    const Organism& o = game.getOrganism();
    bool moved = true;
    for (int row = 0; row < 8; row++)
        for (int col = 0; col < 8; col++) {
            bool expected = row >= 1 && col >= 1 && start[(row - 1) * 8 + (col - 1)] == 1;
            if (o.isAliveAt(row, col) != expected)
                moved = false;
        }
    check(moved, "planeur : decale d'une case en diagonale apres 4 generations");
}

// 5. Grille torique : les bords se touchent. Un clignotant coupe par le bord
//    droit doit quand meme osciller.
void testToroidal() {
    Game game;
    game.getOrganism().setToroidal(true);
    game.newFromValues(5, 5, {
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        1, 1, 0, 0, 1,     // colonnes 4, 0 et 1 : voisines grace au tore
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0 });
    game.step();
    const Organism& o = game.getOrganism();
    check(o.isAliveAt(1, 0) && o.isAliveAt(2, 0) && o.isAliveAt(3, 0),
          "tore : le clignotant traverse le bord et devient vertical");
}

// 6. Fichiers : un fichier absent donne une erreur, et une grille
//    sauvegardee puis rechargee est identique.
void testFiles() {
    ConwayRules rules;
    Organism o("test", 1, 1, rules);
    std::string error;
    check(!o.init_from_file("fichier_qui_n_existe_pas.txt", error) && !error.empty(),
          "fichier : un fichier absent donne un message d'erreur");

    Organism a("a", 1, 1, rules);
    a.init_from_values(3, 3, { 0, 1, 0,
                               0, 1, 0,
                               0, 1, 0 });
    bool saved = a.saveToFile("test_sauvegarde.txt");

    Organism b("b", 1, 1, rules);
    bool loaded = b.init_from_file("test_sauvegarde.txt", error);
    check(saved && loaded && a.getGrid(0) == b.getGrid(0),
          "fichier : sauvegarder puis recharger redonne la meme grille");
    std::remove("test_sauvegarde.txt");
}

int main() {
    testRules();
    testBlock();
    testBlinker();
    testGlider();
    testToroidal();
    testFiles();

    std::cout << '\n';
    if (failures == 0)
        std::cout << "Tous les tests sont passes.\n";
    else
        std::cout << failures << " test(s) en echec.\n";
    return failures == 0 ? 0 : 1;   // code 1 si un test echoue
}
