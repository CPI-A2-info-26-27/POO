#ifndef LAUNCHER_CPP
#define LAUNCHER_CPP

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

// Lance les autres jeux (SuperTuxKart, SuperTux, Luanti), installés à part sur le PC.
// Aucun jeu n'est fourni avec le projet : le chemin de chaque .exe est écrit
// dans le fichier texte gui_v2/games.txt, une ligne par jeu :
//     SuperTuxKart=C:\Program Files\SuperTuxKart 1.4\supertuxkart.exe
// Les lignes qui commencent par # sont des commentaires.
// V3 : on peut ajouter des options pour le jeu après « | » :
//     Luanti=C:\...\luanti.exe|--go --worldname test
class GameLauncher {
private:
    std::map<std::string, std::string> paths;     // nom du jeu -> chemin de son .exe
    std::map<std::string, std::string> options;   // V3 : nom du jeu -> options (après « | »)

    static std::string trim(const std::string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        size_t b = s.find_last_not_of(" \t\r\n");
        return a == std::string::npos ? "" : s.substr(a, b - a + 1);
    }

public:
    // exeFolder : dossier du programme (games.txt est cherché dans exeFolder/gui_v2/).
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
            size_t bar = value.find('|');                 // V3 : options après « | »
            paths[name] = trim(value.substr(0, bar));
            options[name] = bar == std::string::npos ? "" : trim(value.substr(bar + 1));
        }
    }

    // V3 : les options d'un jeu (texte après « | » dans games.txt), vide s'il n'y en a pas.
    std::string optionsOf(const std::string& title) const {
        auto it = options.find(title);
        return it == options.end() ? "" : it->second;
    }

    // V3 : chemin du .exe d'un jeu. Chemin vide s'il n'est pas dans games.txt ou si le .exe n'existe pas.
    std::filesystem::path pathOf(const std::string& title) const {
        auto it = paths.find(title);
        if (it == paths.end())
            return {};
        std::filesystem::path exe = std::filesystem::u8path(it->second);
        std::error_code ec;
        return std::filesystem::is_regular_file(exe, ec) ? exe : std::filesystem::path();
    }

    // Lance le jeu. Renvoie false s'il n'est pas dans games.txt ou si le .exe n'existe pas.
    bool launch(const std::string& title) const {
        auto it = paths.find(title);
        if (it == paths.end())
            return false;
        std::filesystem::path exe = std::filesystem::u8path(it->second);
        std::error_code ec;
        if (!std::filesystem::is_regular_file(exe, ec))
            return false;
#ifdef _WIN32
        // "start" ouvre le jeu dans sa propre fenêtre sans bloquer notre programme ;
        // /D donne au jeu son propre dossier comme dossier de travail (pour ses données).
        std::string command = "start \"\" /D \"" + exe.parent_path().u8string() + "\" \"" + exe.u8string() + "\"";
#else
        std::string command = "cd \"" + exe.parent_path().u8string() + "\" && \"" + exe.u8string() + "\" &";
#endif
        return std::system(command.c_str()) == 0;
    }
};

#endif
