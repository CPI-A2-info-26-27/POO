#ifndef PATTERNS_CPP
#define PATTERNS_CPP

#include <string>
#include <vector>

// un motif de l'editeur (planeur, pulsar...) : son nom et ses cases vivantes
struct Pattern {
    std::string name;
    std::vector<std::string> rows;

    // hauteur du motif
    int height() const { return (int)rows.size(); }
    // largeur du motif
    int width() const { return (int)rows[0].size(); }
    // true si la case (r, c) du motif est vivante
    bool isOn(int r, int c) const { return rows[r][c] == '#'; }
};

// liste des motifs disponibles, # = cellule vivante
inline std::vector<Pattern> allPatterns() {
    return {
        {"CELLULE", {"#"}},
        {"PLANEUR", {".#.", "..#", "###"}},
        {"CLIGNOTANT", {"###"}},
        {"VAISSEAU", {".#..#", "#....", "#...#", "####."}},
        {"PULSAR", {"..###...###..",
                    ".............",
                    "#....#.#....#",
                    "#....#.#....#",
                    "#....#.#....#",
                    "..###...###..",
                    ".............",
                    "..###...###..",
                    "#....#.#....#",
                    "#....#.#....#",
                    "#....#.#....#",
                    ".............",
                    "..###...###.."}},
        {"CANON GOSPER", {"........................#...........",
                          "......................#.#...........",
                          "............##......##............##",
                          "...........#...#....##............##",
                          "##........#.....#...##..............",
                          "##........#...#.##....#.#...........",
                          "..........#.....#.......#...........",
                          "...........#...#....................",
                          "............##......................"}},
    };
}

#endif
