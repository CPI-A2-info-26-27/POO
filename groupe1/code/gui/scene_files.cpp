#ifndef SCENE_FILES_CPP
#define SCENE_FILES_CPP

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include "scene.cpp"
#include "settings.cpp"

// liste les fichiers du dossier exemples
class FilesScene : public Scene {
private:
    Settings& settings;
    Game& game;
    std::vector<std::string> paths;
    int selected = 0;
    float time = 0;
    float message = 0;
    static const int VISIBLE = 7;

    // on ne garde que les .txt
    void scanFolder(const std::string& folder) {
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(folder, ec))
            if (entry.is_regular_file() && entry.path().extension() == ".txt")
                paths.push_back(entry.path().string());
        std::sort(paths.begin(), paths.end());
    }

    // transforme un chemin en nom lisible (ex : exemples/planeur.txt -> PLANEUR)
    static std::string displayName(const std::string& path) {
        std::string name = std::filesystem::path(path).stem().string();
        for (char& c : name) {
            c = (char)std::toupper((unsigned char)c);
            if (!std::isalnum((unsigned char)c))
                c = ' ';
        }
        return name.substr(0, 16);
    }

public:
    // constructeur : met le fichier donne au lancement en premier puis lit le dossier exemples
    FilesScene(Settings& s, Game& g) : settings(s), game(g) {
        if (!settings.filePath.empty())
            paths.push_back(settings.filePath);
        scanFolder("exemples");
    }

    // haut/bas pour choisir, A pour charger le fichier et lancer la simulation, B pour revenir
    SceneId onButton(Button b) override {
        int count = (int)paths.size();
        if (b == Button::B)
            return SceneId::Menu;
        if (count == 0)
            return SceneId::None;

        if (b == Button::Up)
            selected = (selected + count - 1) % count;
        else if (b == Button::Down)
            selected = (selected + 1) % count;
        else if (b == Button::A || b == Button::Start) {
            settings.applyTo(game);
            game.getOrganism().setStones(true);
            std::string error;
            if (game.loadFile(paths[selected], error))
                return SceneId::Simulation;
            std::cerr << error << '\n';
            message = 2;
        }
        return SceneId::None;
    }

    // fait avancer le temps (et disparaitre le message d'erreur)
    SceneId update(float dt) override {
        time += dt;
        message -= dt;
        return SceneId::None;
    }

    // dessine la liste des fichiers
    void draw(Screen& s) override {
        s.clear(LIGHTEST);
        s.drawTextCentered(8, "FICHIERS", DARKEST, 2);

        if (paths.empty()) {
            s.drawTextCentered(H / 2 - 12, "AUCUN FICHIER", DARKEST);
            s.drawTextCentered(H / 2 + 2, "DANS EXEMPLES", DARK);
        } else {
            int first = std::max(0, std::min(selected - VISIBLE / 2, (int)paths.size() - VISIBLE));
            for (int k = 0; k < VISIBLE && first + k < (int)paths.size(); k++) {
                int index = first + k;
                int y = 34 + k * 12;
                s.drawText(28, y, displayName(paths[index]), index == selected ? DARKEST : DARK);
                if (index == selected && (int)(time * 4) % 2 == 0)
                    s.drawText(18, y, ">", DARKEST);
            }
        }

        s.fillRect(0, H - 14, W, 14, LIGHTEST);
        if (message > 0)
            s.drawTextCentered(H - 11, "ERREUR FICHIER", DARKEST);
        else
            s.drawTextCentered(H - 11, "A:LANCER B:MENU", DARK);
    }
};

#endif
