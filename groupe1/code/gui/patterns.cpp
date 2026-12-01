#ifndef PATTERNS_CPP
#define PATTERNS_CPP

#include <string>
#include <vector>

// Motifs prédéfinis que l'on peut poser dans l'éditeur.
// Même principe que la police : '#' = cellule vivante, '.' = vide.
struct Pattern {
    std::string name;
    std::vector<std::string> rows;

    int height() const { return (int)rows.size(); }
    int width() const { return (int)rows[0].size(); }
    bool isOn(int r, int c) const { return rows[r][c] == '#'; }
};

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
