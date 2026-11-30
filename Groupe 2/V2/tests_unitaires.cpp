// Tests unitaires de la logique du jeu (Organism, Cell, Rules). Aucune fenêtre n'est nécessaire.
//
// Un test unitaire vérifie la grille calculée à l'itération t : il est paramétré par une grille de départ,
// un nombre d'itérations et la grille attendue après ces itérations.
//
// Programme séparé, sans SFML :
//   g++ -std=c++17 -Wall tests_unitaires.cpp -o tests_unitaires
//   ./tests_unitaires                                       tests intégrés
//   ./tests_unitaires depart.txt attendu.txt 4 [--torique]  depart.txt après 4 itérations = attendu.txt ?

#include "JDLV.cpp" // Organism, Cell, Rules... (logique du jeu)

// Vérification de base : calcule "iterations" étapes sur l'organisme, puis compare la grille obtenue
// avec la grille attendue (true = vivante). Renvoie true si elles sont identiques.
bool checkGrid(Organism& organism, const std::vector<bool>& expected, int iterations)
{
    for (int k = 0; k < iterations; k++)
    {
        organism.nextstep();
    }
    return organism.getGrid(organism.getStep()) == expected;
}

// Affiche une grille (true = vivante) dans le terminal, une ligne par rangée : '#' = vivante, '.' = morte.
void printGrid(const std::vector<bool>& cells, int width)
{
    for (int k = 0; k < (int)cells.size(); k++)
    {
        std::cout << (cells[k] ? '#' : '.');
        if ((k + 1) % width == 0)
        {
            std::cout << '\n';
        }
    }
}

// Un test unitaire écrit directement dans le code. Les grilles sont écrites ligne par ligne avec des '0' et des '1',
// comme les fichiers d'entrée, pour qu'elles soient faciles à lire.
class GridTest {
    public :
        GridTest(std::string n, std::vector<std::string> start, int it, std::vector<std::string> expected,
                 bool torus = false)
            : name(n), startRows(start), iterations(it), expectedRows(expected), tauric(torus) {}

        const std::string& getName() const
        {
            return name;
        }

        // Construit l'organisme à partir de la grille de départ, calcule les itérations et compare.
        // En cas d'échec, les grilles attendue et obtenue sont affichées.
        bool run(const Rules& rules) const
        {
            int length = (int)startRows.size();
            int width = (int)startRows[0].size();
            Organism organism(length, width, rules);
            organism.setTauric(tauric);
            organism.init_from_cells(toCells(startRows));

            std::vector<bool> expected;
            for (int v : toCells(expectedRows))
            {
                expected.push_back(v == 1);
            }
            if (checkGrid(organism, expected, iterations))
            {
                return true;
            }
            std::cout << "  Grille attendue :\n";
            printGrid(expected, width);
            std::cout << "  Grille obtenue :\n";
            printGrid(organism.getGrid(organism.getStep()), width);
            return false;
        }

    private :
        static std::vector<int> toCells(const std::vector<std::string>& rows)
        {
            std::vector<int> cells;
            for (const std::string& row : rows)
            {
                for (char c : row)
                {
                    cells.push_back(c == '1' ? 1 : 0);
                }
            }
            return cells;
        }

        std::string name;
        std::vector<std::string> startRows;
        int iterations;
        std::vector<std::string> expectedRows;
        bool tauric;
};

// Tests intégrés : des motifs bien connus dont l'évolution est connue à l'avance.
// Renvoie le nombre de tests échoués (0 = tout est correct).
int runUnitTests()
{
    ConwayRules rules;
    std::vector<GridTest> tests = {
        // Une cellule seule meurt d'isolement après 1 itération.
        GridTest("Cellule isolée : meurt après 1 itération",
                 {"000", "010", "000"}, 1,
                 {"000", "000", "000"}),

        // Bloc : structure stable, il ne change jamais.
        GridTest("Bloc : stable après 10 itérations",
                 {"0000", "0110", "0110", "0000"}, 10,
                 {"0000", "0110", "0110", "0000"}),

        // Clignotant : oscillateur de période 2 (horizontal <-> vertical).
        GridTest("Clignotant : vertical après 1 itération",
                 {"00000", "00000", "01110", "00000", "00000"}, 1,
                 {"00000", "00100", "00100", "00100", "00000"}),
        GridTest("Clignotant : revenu à l'état initial après 2 itérations",
                 {"00000", "00000", "01110", "00000", "00000"}, 2,
                 {"00000", "00000", "01110", "00000", "00000"}),

        // Naissance : une cellule morte avec exactement 3 voisines vivantes devient vivante (le L devient un bloc).
        GridTest("Naissance : 3 voisines vivantes donnent une cellule vivante",
                 {"0000", "0110", "0100", "0000"}, 1,
                 {"0000", "0110", "0110", "0000"}),

        // Planeur : après 4 itérations, il s'est déplacé d'une case vers le bas et d'une case vers la droite.
        GridTest("Planeur : décalé d'une case en diagonale après 4 itérations",
                 {"010000", "001000", "111000", "000000", "000000", "000000"}, 4,
                 {"000000", "001000", "000100", "011100", "000000", "000000"}),

        // Tore : sur un tore de 8 x 8, le planeur traverse les bords et revient à son départ après 32 itérations.
        GridTest("Grille torique : planeur revenu à son départ après 32 itérations",
                 {"01000000", "00100000", "11100000", "00000000",
                  "00000000", "00000000", "00000000", "00000000"}, 32,
                 {"01000000", "00100000", "11100000", "00000000",
                  "00000000", "00000000", "00000000", "00000000"}, true),
    };

    int failed = 0;
    for (const GridTest& t : tests)
    {
        bool ok = t.run(rules);
        std::cout << (ok ? "[OK]     " : "[ECHEC]  ") << t.getName() << std::endl;
        if (!ok)
        {
            failed++;
        }
    }
    std::cout << (tests.size() - failed) << " / " << tests.size() << " tests réussis." << std::endl;
    return failed;
}

// Test paramétré par deux fichiers (la grille de départ et la grille attendue) et par le nombre d'itérations.
// Renvoie true si la grille calculée après "iterations" étapes est celle attendue.
bool testFromFiles(const std::string& startPath, const std::string& expectedPath, int iterations, bool tauric)
{
    ConwayRules rules;
    std::string error;

    Organism organism(0, 0, rules, true); // la taille est lue dans le fichier
    organism.setTauric(tauric);
    if (!organism.init_from_file(startPath, error))
    {
        std::cout << "[ECHEC]  " << error << std::endl;
        return false;
    }

    Organism expected(0, 0, rules, true); // sert seulement à lire la grille attendue
    if (!expected.init_from_file(expectedPath, error))
    {
        std::cout << "[ECHEC]  " << error << std::endl;
        return false;
    }
    if (expected.getLength() != organism.getLength() || expected.getWidth() != organism.getWidth())
    {
        std::cout << "[ECHEC]  Les deux grilles n'ont pas la même taille." << std::endl;
        return false;
    }

    bool ok = checkGrid(organism, expected.getGrid(0), iterations);
    std::cout << (ok ? "[OK]     " : "[ECHEC]  ") << startPath << " après " << iterations
              << " itération(s) = " << expectedPath << std::endl;
    if (!ok)
    {
        std::cout << "  Grille attendue :\n";
        printGrid(expected.getGrid(0), expected.getWidth());
        std::cout << "  Grille obtenue :\n";
        printGrid(organism.getGrid(organism.getStep()), organism.getWidth());
    }
    return ok;
}

// Sans argument : lance les tests intégrés. Sinon : <fichier de départ> <fichier attendu> <itérations> [--torique].
// Renvoie 0 si tous les tests ont réussi, 1 sinon.
int main(int argc, char* argv[])
{
    if (argc == 1)
    {
        return runUnitTests() == 0 ? 0 : 1;
    }

    bool tauric = argc == 5 && std::string(argv[4]) == "--torique";
    int iterations = -1;
    if (argc == 4 || tauric)
    {
        try
        {
            iterations = std::stoi(argv[3]);
        }
        catch (const std::exception&)
        {
        }
    }
    if (iterations < 0)
    {
        std::cerr << "Usage : " << argv[0] << " [depart.txt attendu.txt iterations [--torique]]" << std::endl;
        return 1;
    }
    return testFromFiles(argv[1], argv[2], iterations, tauric) ? 0 : 1;
}
