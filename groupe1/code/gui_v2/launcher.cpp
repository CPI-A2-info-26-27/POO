#ifndef LAUNCHER_CPP
#define LAUNCHER_CPP

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

// lance les autres jeux, la liste est dans games.txt
class GameLauncher {
private:
    std::map<std::string, std::string> paths;
    std::map<std::string, std::string> options;

    // enleve les espaces au debut et a la fin
    static std::string trim(const std::string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        size_t b = s.find_last_not_of(" \t\r\n");
        return a == std::string::npos ? "" : s.substr(a, b - a + 1);
    }

public:
    // lit games.txt (titre, chemin et options)
    void load(const std::filesystem::path& exeFolder) {
        std::ifstream file(exeFolder / "gui_v2" / "games.txt");
        if (!file)
            file.open(exeFolder / "games.txt");
        std::string line;
        while (std::getline(file, line)) {
            line = trim(line);
            size_t eq = line.find('=');
            if (line.empty() || line[0] == '#' || eq == std::string::npos)
                continue;
            std::string name = trim(line.substr(0, eq));
            std::string value = line.substr(eq + 1);
            size_t bar = value.find('|');
            paths[name] = trim(value.substr(0, bar));
            options[name] = bar == std::string::npos ? "" : trim(value.substr(bar + 1));
        }
    }

    // options de lancement d'un jeu
    std::string optionsOf(const std::string& title) const {
        auto it = options.find(title);
        return it == options.end() ? "" : it->second;
    }

    // chemin de l'exe d'un jeu (vide si le jeu n'est pas installe)
    std::filesystem::path pathOf(const std::string& title) const {
        auto it = paths.find(title);
        if (it == paths.end())
            return {};
        std::filesystem::path exe = std::filesystem::u8path(it->second);
        std::error_code ec;
        return std::filesystem::is_regular_file(exe, ec) ? exe : std::filesystem::path();
    }

    // lance un jeu tout seul, false s'il n'est pas trouve
    bool launch(const std::string& title) const {
        auto it = paths.find(title);
        if (it == paths.end())
            return false;
        std::filesystem::path exe = std::filesystem::u8path(it->second);
        std::error_code ec;
        if (!std::filesystem::is_regular_file(exe, ec))
            return false;
#ifdef _WIN32
        std::string command = "start \"\" /D \"" + exe.parent_path().u8string() + "\" \"" + exe.u8string() + "\"";
#else
        std::string command = "cd \"" + exe.parent_path().u8string() + "\" && \"" + exe.u8string() + "\" &";
#endif
        return std::system(command.c_str()) == 0;
    }
};

#endif
