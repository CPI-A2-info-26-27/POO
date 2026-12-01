// Tests unitaires du jeu de la vie (groupe 1).
// Les tests utilisent gridAfter(départ, n, attendu) : on donne une grille de départ,
// un nombre d'itérations et la grille attendue. Le programme affiche OK ou ECHEC pour chaque test.
//
// Compilation : g++ -std=c++17 -Wall -Wextra -o tests tests.cpp
// Lancement   : ./tests   (Windows : tests.exe), depuis le dossier groupe1/code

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

// ---------------------------------------------------------------------------
// Fonctions de test PARAMÉTRÉES (demandées par l'énoncé) :
// on donne une grille de départ, un nombre d'itérations n et la grille attendue.
// La fonction fait avancer le jeu n fois puis compare case par case.
// ---------------------------------------------------------------------------

// Convertit la grille actuelle en liste de 0/1/2 (même codage que les fichiers).
std::vector<int> currentValues(const Organism& o) {
    std::vector<int> values;
    for (int row = 0; row < o.getLength(); row++)
        for (int col = 0; col < o.getWidth(); col++) {
            if (o.isStoneAt(row, col))      values.push_back(2);
            else if (o.isAliveAt(row, col)) values.push_back(1);
            else                            values.push_back(0);
        }
    return values;
}

// Version "grilles écrites dans le code" : 0 = morte, 1 = vivante, 2 = pierre.
bool gridAfter(int rows, int cols, const std::vector<int>& start, int n,
               const std::vector<int>& expected, bool toroidal = false) {
    Game game;
    game.getOrganism().setToroidal(toroidal);
    game.getOrganism().setStones(true);
    game.newFromValues(rows, cols, start);
    for (int i = 0; i < n; i++)
        game.getOrganism().nextstep();   // on avance même si un cycle est détecté
    return currentValues(game.getOrganism()) == expected;
}

// Version "fichiers" : même format que l'entrée du programme (ex : gen_10.txt).
bool gridAfterFile(const std::string& startFile, int n, const std::string& expectedFile) {
    ConwayRules rules;
    Organism start("depart", 1, 1, rules, true);
    Organism expected("attendu", 1, 1, rules, true);
    std::string error;
    if (!start.init_from_file(startFile, error) || !expected.init_from_file(expectedFile, error)) {
        std::cout << "         " << error << '\n';
        return false;
    }
    for (int i = 0; i < n; i++)
        start.nextstep();
    return currentValues(start) == currentValues(expected);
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

// Quelques grilles utilisées par les tests.
const std::vector<int> BLOCK = {
    0, 0, 0, 0,
    0, 1, 1, 0,
    0, 1, 1, 0,
    0, 0, 0, 0 };

const std::vector<int> BLINKER_H = {   // clignotant horizontal
    0, 0, 0, 0, 0,
    0, 0, 0, 0, 0,
    0, 1, 1, 1, 0,
    0, 0, 0, 0, 0,
    0, 0, 0, 0, 0 };

const std::vector<int> BLINKER_V = {   // clignotant vertical
    0, 0, 0, 0, 0,
    0, 0, 1, 0, 0,
    0, 0, 1, 0, 0,
    0, 0, 1, 0, 0,
    0, 0, 0, 0, 0 };

const std::vector<int> GLIDER = {      // planeur en haut à gauche
    0, 1, 0, 0, 0, 0,
    0, 0, 1, 0, 0, 0,
    1, 1, 1, 0, 0, 0,
    0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0 };

const std::vector<int> GLIDER_MOVED = {   // le même, décalé d'une case en diagonale
    0, 0, 0, 0, 0, 0,
    0, 0, 1, 0, 0, 0,
    0, 0, 0, 1, 0, 0,
    0, 1, 1, 1, 0, 0,
    0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0 };

// 2. Un bloc 2x2 ne bouge jamais, et Game le détecte comme "figé" (période 1).
void testBlock() {
    check(gridAfter(4, 4, BLOCK, 10, BLOCK), "bloc 2x2 : identique apres 10 generations");

    Game game;
    game.newFromValues(4, 4, BLOCK);
    game.step();
    check(game.isStable() && game.getPeriod() == 1, "bloc 2x2 : Game detecte une grille figee");
}

// 3. Le clignotant : horizontal -> vertical -> horizontal, donc période 2.
void testBlinker() {
    check(gridAfter(5, 5, BLINKER_H, 1, BLINKER_V), "clignotant : vertical apres 1 generation");
    check(gridAfter(5, 5, BLINKER_H, 2, BLINKER_H), "clignotant : revient apres 2 generations");
    check(gridAfter(5, 5, BLINKER_H, 51, BLINKER_V), "clignotant : vertical apres 51 generations");

    Game game;
    game.newFromValues(5, 5, BLINKER_H);
    game.step();
    game.step();
    check(game.isStable() && game.getPeriod() == 2, "clignotant : Game detecte un cycle de periode 2");
}

// 4. Le planeur : après 4 générations, même forme décalée d'une case en diagonale.
void testGlider() {
    check(gridAfter(6, 6, GLIDER, 4, GLIDER_MOVED), "planeur : decale d'une case apres 4 generations");
}

// 5. Grille torique : les bords se touchent. Un clignotant coupé par le bord
//    droit doit quand même osciller.
void testToroidal() {
    const std::vector<int> cut = {
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        1, 1, 0, 0, 1,     // colonnes 4, 0 et 1 : voisines grâce au tore
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0 };
    const std::vector<int> vertical = {
        0, 0, 0, 0, 0,
        1, 0, 0, 0, 0,
        1, 0, 0, 0, 0,
        1, 0, 0, 0, 0,
        0, 0, 0, 0, 0 };
    check(gridAfter(5, 5, cut, 1, vertical, true), "tore : le clignotant traverse le bord");
}

// 6. Les pierres ne bougent jamais et bloquent les cellules.
void testStones() {
    const std::vector<int> start = {
        0, 0, 0, 0,
        2, 2, 2, 2,
        0, 0, 0, 0,
        0, 0, 0, 0 };
    check(gridAfter(4, 4, start, 5, start), "pierres : une ligne de pierres ne change pas");
}

// 7. Fichiers : un fichier absent donne une erreur, et une grille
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

    // Test paramétré par fichiers : le clignotant des exemples revient
    // à lui-même après 2 générations.
    check(gridAfterFile("exemples/clignotant.txt", 2, "exemples/clignotant.txt"),
          "fichier : exemples/clignotant.txt apres 2 generations = depart");
}

int main() {
    testRules();
    testBlock();
    testBlinker();
    testGlider();
    testToroidal();
    testStones();
    testFiles();

    std::cout << '\n';
    if (failures == 0)
        std::cout << "Tous les tests sont passes.\n";
    else
        std::cout << failures << " test(s) en echec.\n";
    return failures == 0 ? 0 : 1;   // code 1 si un test echoue
}
