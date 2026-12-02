#include <cstdio>
#include <iostream>
#include <string>
#include <vector>
#include "game.cpp"

int failures = 0;

// affiche [OK] ou [ECHEC] et compte les erreurs
void check(bool condition, const std::string& testName) {
    if (condition) {
        std::cout << "[OK]     " << testName << '\n';
    } else {
        std::cout << "[ECHEC]  " << testName << '\n';
        failures++;
    }
}

// grille actuelle sous forme de 0/1/2 pour pouvoir comparer facilement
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

// on part d'une grille, on avance de n generations et on compare avec celle attendue
bool gridAfter(int rows, int cols, const std::vector<int>& start, int n,
               const std::vector<int>& expected, bool toroidal = false) {
    Game game;
    game.getOrganism().setToroidal(toroidal);
    game.getOrganism().setStones(true);
    game.newFromValues(rows, cols, start);
    for (int i = 0; i < n; i++)
        game.getOrganism().nextstep();
    return currentValues(game.getOrganism()) == expected;
}

// pareil mais avec des fichiers
bool gridAfterFile(const std::string& startFile, int n, const std::string& expectedFile) {
    Rules rules;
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

// teste directement Rules::next() sur tous les cas (naissance, survie, mort)
void testRules() {
    Rules rules;
    check(rules.next(DEAD_STATE, 3)  == &ALIVE_STATE, "regles : une morte avec 3 voisines nait");
    check(rules.next(DEAD_STATE, 2)  == &DEAD_STATE,  "regles : une morte avec 2 voisines reste morte");
    check(rules.next(ALIVE_STATE, 2) == &ALIVE_STATE, "regles : une vivante avec 2 voisines survit");
    check(rules.next(ALIVE_STATE, 1) == &DEAD_STATE,  "regles : une vivante avec 1 voisine meurt (solitude)");
    check(rules.next(ALIVE_STATE, 4) == &DEAD_STATE,  "regles : une vivante avec 4 voisines meurt (etouffement)");
    check(rules.next(STONE_STATE, 3) == &STONE_STATE, "regles : une pierre reste une pierre");
}

const std::vector<int> BLOCK = {
    0, 0, 0, 0,
    0, 1, 1, 0,
    0, 1, 1, 0,
    0, 0, 0, 0 };

const std::vector<int> BLINKER_H = {
    0, 0, 0, 0, 0,
    0, 0, 0, 0, 0,
    0, 1, 1, 1, 0,
    0, 0, 0, 0, 0,
    0, 0, 0, 0, 0 };

const std::vector<int> BLINKER_V = {
    0, 0, 0, 0, 0,
    0, 0, 1, 0, 0,
    0, 0, 1, 0, 0,
    0, 0, 1, 0, 0,
    0, 0, 0, 0, 0 };

const std::vector<int> GLIDER = {
    0, 1, 0, 0, 0, 0,
    0, 0, 1, 0, 0, 0,
    1, 1, 1, 0, 0, 0,
    0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0 };

const std::vector<int> GLIDER_MOVED = {
    0, 0, 0, 0, 0, 0,
    0, 0, 1, 0, 0, 0,
    0, 0, 0, 1, 0, 0,
    0, 1, 1, 1, 0, 0,
    0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0 };

// un bloc 2x2 ne doit jamais bouger
void testBlock() {
    check(gridAfter(4, 4, BLOCK, 10, BLOCK), "bloc 2x2 : identique apres 10 generations");

    Game game;
    game.newFromValues(4, 4, BLOCK);
    game.step();
    check(game.isStable() && game.getPeriod() == 1, "bloc 2x2 : Game detecte une grille figee");
}

// le clignotant revient a son etat de depart toutes les 2 generations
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

// apres 4 generations le planeur s'est decale d'une case en diagonale
void testGlider() {
    check(gridAfter(6, 6, GLIDER, 4, GLIDER_MOVED), "planeur : decale d'une case apres 4 generations");
}

// en torique ce qui sort d'un cote revient de l'autre
void testToroidal() {
    const std::vector<int> cut = {
        0, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        1, 1, 0, 0, 1,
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

// une pierre ne change jamais, meme entouree de cellules vivantes
void testStones() {
    const std::vector<int> start = {
        0, 0, 0, 0,
        2, 2, 2, 2,
        0, 0, 0, 0,
        0, 0, 0, 0 };
    check(gridAfter(4, 4, start, 5, start), "pierres : une ligne de pierres ne change pas");
}

// fichier qui n'existe pas, sauvegarde + relecture, et un fichier exemple
void testFiles() {
    Rules rules;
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

    check(gridAfterFile("exemples/clignotant.txt", 2, "exemples/clignotant.txt"),
          "fichier : exemples/clignotant.txt apres 2 generations = depart");
}

// lance tous les tests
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
    return failures == 0 ? 0 : 1;
}
