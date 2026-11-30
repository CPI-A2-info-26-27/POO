// Interface graphique du jeu de la vie (SFML 2.x), version orientée objet.
//
// Le fichier est organisé des plus petits éléments aux plus gros :
//   1. Thème + fonctions de dessin : couleurs, rectangles arrondis, texte
//   2. Widgets                     : Button, InputBox -> TextBox / NumberBox
//   3. Settings                    : tous les choix de l'utilisateur, dans une simple struct
//   4. Page                        : classe abstraite, une sous-classe par écran
//                                    ModePage -> SettingsPage -> (DrawPage) -> SimulationPage
//   5. App                         : possède la fenêtre, les réglages, l'organisme et la page actuelle
//   6. main()
//
// La fenêtre prend la taille de l'écran. Le bouton en haut à droite passe en plein écran
// (Échap quitte le plein écran). Comme la taille de la fenêtre peut changer, rien n'a de position fixe :
// à chaque image, chaque page place ses widgets avec layout(width, height).
//
// La logique du jeu (Cell, Organism, Rules...) vient de JDLV.cpp.
//
// Installer SFML (une fois) : sudo apt install libsfml-dev
// Compiler :                  g++ -std=c++17 -Wall affichage_main.cpp -o jeu_de_la_vie_gui -lsfml-graphics -lsfml-window -lsfml-system
// Lancer :                    ./jeu_de_la_vie_gui

#include "JDLV.cpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <ctime>
#include <functional>
#include <memory>
#include <string>
#include <vector>


// Thème + fonctions de dessin


// Thème sombre : fond bleu-gris foncé, indigo pour les éléments sélectionnés,
// vert pour les cellules vivantes et ambre pour les pierres.
namespace Theme {
    const sf::Color Background(15, 23, 42);
    const sf::Color Surface(30, 41, 59);      // boutons, zones de texte, cellules mortes
    const sf::Color SurfaceHover(51, 65, 85);
    const sf::Color Border(71, 85, 105);
    const sf::Color Text(241, 245, 249);
    const sf::Color SubText(148, 163, 184);
    const sf::Color Accent(99, 102, 241);
    const sf::Color Error(248, 113, 113);
    const sf::Color Alive(52, 211, 153);
    const sf::Color Dead(30, 41, 59);
    const sf::Color Stone(245, 158, 11);
}

// Rectangle aux coins arrondis (SFML n'en a pas).
// C'est un polygone : un quart de cercle dans chaque coin.
sf::ConvexShape roundedRect(sf::FloatRect box, float radius)
{
    const int pointsPerCorner = 8;
    const float PI = 3.14159265f;
    sf::Vector2f centers[4] = {
        {box.left + box.width - radius, box.top + radius},              // haut droite
        {box.left + box.width - radius, box.top + box.height - radius}, // bas droite
        {box.left + radius,             box.top + box.height - radius}, // bas gauche
        {box.left + radius,             box.top + radius}               // haut gauche
    };
    sf::ConvexShape shape(pointsPerCorner * 4);
    int index = 0;
    for (int c = 0; c < 4; c++)
    {
        for (int p = 0; p < pointsPerCorner; p++)
        {
            float degrees = -90.f + 90.f * c + 90.f * p / (pointsPerCorner - 1);
            float angle = degrees * PI / 180.f;
            shape.setPoint(index, {centers[c].x + radius * std::cos(angle), centers[c].y + radius * std::sin(angle)});
            index++;
        }
    }
    return shape;
}

// Écrit un texte en (x, y). Si centered vaut true, (x, y) est le centre du texte.
// fromUtf8 est nécessaire pour que les accents (é, è...) s'affichent correctement.
void drawText(sf::RenderWindow& window, const sf::Font& font, const std::string& str,
              float x, float y, unsigned size, sf::Color color, bool centered = false)
{
    sf::Text text(sf::String::fromUtf8(str.begin(), str.end()), font, size);
    text.setFillColor(color);
    if (centered)
    {
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
    }
    text.setPosition(std::round(x), std::round(y)); // pixels entiers = texte plus net
    window.draw(text);
}

// Où dessiner une grille de rows x cols cellules : aussi grande que possible dans une zone, et centrée.
// Utilisé par la page de simulation et par la page de dessin.
struct GridView {
    float x0 = 0, y0 = 0, cell = 1; // coin en haut à gauche et taille d'une cellule (en pixels)
    int rows = 1, cols = 1;

    static GridView fit(sf::FloatRect area, int rows, int cols)
    {
        GridView g;
        g.rows = rows;
        g.cols = cols;
        g.cell = std::min(area.width / cols, area.height / rows);
        g.x0 = area.left + (area.width - g.cell * cols) / 2.f;
        g.y0 = area.top + (area.height - g.cell * rows) / 2.f;
        return g;
    }

    // Quelle cellule est sous le pixel (px, py) ? false si le pixel est en dehors de la grille.
    bool cellAt(float px, float py, int& i, int& j) const
    {
        if (px < x0 || py < y0)
        {
            return false;
        }
        j = (int)((px - x0) / cell);
        i = (int)((py - y0) / cell);
        return i < rows && j < cols;
    }
};

// Dessine toutes les cellules de la grille ; colorOf(k) donne la couleur de la cellule k (k = i * cols + j).
void drawCells(sf::RenderWindow& window, const GridView& g, bool tauric, const std::function<sf::Color(int)>& colorOf)
{
    float gap = g.cell > 6.f ? 1.f : 0.f; // fine ligne entre les cellules si elles sont assez grandes

    sf::RectangleShape background({g.cell * g.cols, g.cell * g.rows});
    background.setPosition(g.x0, g.y0);
    background.setFillColor(Theme::Background);
    background.setOutlineThickness(2.f);
    background.setOutlineColor(tauric ? Theme::Accent : Theme::Border); // cadre indigo = torique
    window.draw(background);

    sf::RectangleShape shape({g.cell - gap, g.cell - gap});
    for (int i = 0; i < g.rows; i++)
    {
        for (int j = 0; j < g.cols; j++)
        {
            shape.setFillColor(colorOf(i * g.cols + j));
            shape.setPosition(g.x0 + j * g.cell, g.y0 + i * g.cell);
            window.draw(shape);
        }
    }
}


// Widgets


// Un rectangle cliquable avec un texte.
// Ce qu'il fait quand on clique dessus est donné au constructeur (onClick),
// donc il suffit d'UNE seule classe Button pour tous les boutons du programme.
// isSelected (facultatif) indique si le bouton doit être dessiné en surbrillance (ex : l'option choisie).
// La position est donnée plus tard avec setBox (par le layout de la page).
class Button {
    public :
        Button(std::string l, std::function<void()> click, std::function<bool()> selected = nullptr)
            : label(l), onClick(click), isSelected(selected) {}

        void setBox(sf::FloatRect b)
        {
            box = b;
        }

        void setLabel(const std::string& l)
        {
            label = l;
        }

        void handleEvent(const sf::Event& event)
        {
            if (event.type == sf::Event::MouseButtonPressed
                && event.mouseButton.button == sf::Mouse::Left
                && box.contains(event.mouseButton.x, event.mouseButton.y))
            {
                onClick();
            }
        }

        void draw(sf::RenderWindow& window, const sf::Font& font) const
        {
            bool selected = isSelected && isSelected();
            sf::Vector2i mouse = sf::Mouse::getPosition(window);
            bool hover = box.contains(mouse.x, mouse.y);

            sf::ConvexShape shape = roundedRect(box, 12.f);
            shape.setOutlineThickness(1.f);
            shape.setOutlineColor(selected ? Theme::Accent : Theme::Border);
            if (selected)
            {
                shape.setFillColor(Theme::Accent);
            }
            else
            {
                shape.setFillColor(hover ? Theme::SurfaceHover : Theme::Surface);
            }
            window.draw(shape);

            drawText(window, font, label, box.left + box.width / 2.f, box.top + box.height / 2.f,
                     20, Theme::Text, true);
        }

    private :
        sf::FloatRect box; // position (left, top) et taille (width, height)
        std::string label;
        std::function<void()> onClick;
        std::function<bool()> isSelected;
};

// Une zone où l'utilisateur peut taper du texte.
// Abstraite : les sous-classes décident quels caractères sont acceptés
// et où le texte tapé est enregistré.
class InputBox {
    public :
        InputBox(std::string l, std::string initial)
            : text(initial), label(l), focused(false) {}
        virtual ~InputBox() = default;

        void setBox(sf::FloatRect b)
        {
            box = b;
        }

        void handleEvent(const sf::Event& event)
        {
            if (event.type == sf::Event::MouseButtonPressed)
            {
                focused = box.contains(event.mouseButton.x, event.mouseButton.y); // clic à l'intérieur = focus
            }
            else if (focused && event.type == sf::Event::TextEntered)
            {
                sf::Uint32 c = event.text.unicode;
                if (c == 8) // Retour arrière
                {
                    if (!text.empty())
                    {
                        text.pop_back();
                    }
                }
                else if (c == 13) // Entrée
                {
                    focused = false;
                }
                else if (c >= 32 && c < 128 && accepts((char)c)) // seulement les caractères ASCII imprimables
                {
                    text += (char)c;
                }
                apply();
            }
        }

        void draw(sf::RenderWindow& window, const sf::Font& font) const
        {
            drawText(window, font, label, box.left, box.top - 30.f, 17, Theme::SubText);

            sf::ConvexShape shape = roundedRect(box, 12.f);
            shape.setFillColor(Theme::Surface);
            shape.setOutlineThickness(focused ? 2.f : 1.f);
            shape.setOutlineColor(focused ? Theme::Accent : Theme::Border);
            window.draw(shape);

            std::string shown = focused ? text + "|" : text; // "|" = curseur
            drawText(window, font, shown, box.left + 16.f, box.top + box.height / 2.f - 14.f, 20, Theme::Text);
        }

    protected :
        virtual bool accepts(char c) const = 0; // ce caractère peut-il être tapé ?
        virtual void apply() = 0;               // copie le texte dans le réglage qu'elle modifie
        std::string text;

    private :
        sf::FloatRect box;
        std::string label;
        bool focused;
};

// Texte libre (utilisé pour les chemins des fichiers).
// Elle garde une RÉFÉRENCE vers la chaîne qu'elle modifie : taper dans la zone change directement le réglage.
class TextBox : public InputBox {
    public :
        TextBox(std::string l, std::string& t)
            : InputBox(l, t), target(t) {}

    protected :
        bool accepts(char) const override
        {
            return text.size() < 50;
        }
        void apply() override
        {
            target = text;
        }

    private :
        std::string& target;
};

// Chiffres uniquement (utilisé pour le nombre de lignes / colonnes, d'étapes, et le délai).
class NumberBox : public InputBox {
    public :
        NumberBox(std::string l, int& t, int digits = 4)
            : InputBox(l, std::to_string(t)), target(t), maxDigits(digits) {}

    protected :
        bool accepts(char c) const override
        {
            return std::isdigit((unsigned char)c) && (int)text.size() < maxDigits;
        }
        void apply() override
        {
            target = text.empty() ? 0 : std::stoi(text);
        }

    private :
        int& target;
        int maxDigits;
};


// Réglages


// Tous les choix de l'utilisateur. Les pages les lisent et les écrivent, les widgets les modifient.
struct Settings {
    bool graphicMode = true;                 // false = la simulation tourne dans le terminal, sans pause
    bool fromFile = false;                   // false = grille aléatoire
    bool drawGrid = false;                   // true = l'utilisateur dessine la grille à la main (DrawPage)
    std::string inputPath = "exemple.txt";   // grille à lire (seulement si fromFile)
    std::string outputPath = "resultat_out"; // console + grille aléatoire seulement : dossier où chaque étape est écrite
    int length = 50;                         // nombre de lignes
    int width = 50;                          // nombre de colonnes
    bool tauric = false;                     // true = les bords sont reliés
    bool stones = false;
    bool limitSteps = false;                 // true = arrêt après maxSteps étapes
    int maxSteps = 100;
    int delayMs = 50;                        // pause entre deux étapes (mode graphique seulement)

    // Dossier où les étapes sont enregistrées (un fichier par étape) : jamais en mode graphique.
    // Console + grille aléatoire : le dossier choisi par l'utilisateur. Console + fichier : "<nom du fichier sans .txt>_out",
    // à côté du fichier d'entrée (ex : Exemple1.txt -> Exemple1_out/).
    std::string savePath() const
    {
        if (graphicMode)
        {
            return "";
        }
        return fromFile ? outputDirFor(inputPath) : outputPath;
    }

    static std::string outputDirFor(const std::string& input)
    {
        std::filesystem::path p(input);
        return (p.parent_path() / (p.stem().string() + "_out")).string();
    }
};

enum class PageId { Mode, Settings, Draw, Simulation };


// Page (abstraite)


class App; // définie plus bas ; les pages gardent seulement une référence vers elle

// Un écran du programme. Chaque sous-classe a ses propres widgets et sa propre logique.
class Page {
    public :
        explicit Page(App& a) : app(a) {}
        virtual ~Page() = default;
        virtual void layout(float width, float height) = 0; // place les widgets (appelée à chaque image)
        virtual void handleEvent(const sf::Event& event) = 0;
        virtual void update() {} // appelée à chaque image (seule la simulation en a besoin)
        virtual void draw(sf::RenderWindow& window, const sf::Font& font) = 0;

    protected :
        App& app;
};


// App


class App {
    public :
        App()
            : fullscreenButton("Plein écran", [this] { toggleFullscreenRequested = true; })
        {
            createWindow();
            goTo(PageId::Mode);
        }

        bool loadFont();
        void run();

        // La page est changée au DÉBUT de l'image suivante, pas tout de suite :
        // goTo est appelée depuis un bouton qui appartient à la page actuelle,
        // donc détruire cette page tout de suite détruirait le bouton pendant qu'il s'exécute.
        void goTo(PageId id)
        {
            nextPage = id;
            pageChangeRequested = true;
        }

        // Mode console : ferme la fenêtre, puis main() lance le jeu dans le terminal.
        void quitToConsole()
        {
            consoleRequested = true;
            window.close();
        }

        // État partagé, utilisé par les pages.
        Settings settings;
        ConwayRules rules;                   // doit être déclaré AVANT organism (organism l'utilise)
        std::unique_ptr<Organism> organism;  // créé par SettingsPage ("Démarrer") ou DrawPage ("Lancer")
        bool consoleRequested = false;

    private :
        void createWindow(); // (re)crée la fenêtre, en plein écran ou non
        void switchPage();   // définie après les pages, car elle les crée

        sf::RenderWindow window;
        sf::Font font;
        std::unique_ptr<Page> current;
        PageId nextPage = PageId::Mode;
        bool pageChangeRequested = false;

        Button fullscreenButton; // coin en haut à droite, sur chaque page
        bool fullscreen = false;
        bool toggleFullscreenRequested = false; // même idée que goTo : fait au début de l'image suivante
};

// Tailles partagées par les pages
namespace Layout {
    const float COLUMN_W = 700.f; // largeur de la colonne des réglages
    const float HALF_W = 340.f;   // largeur d'un bouton quand il y en a deux par ligne
    const float ROW_H = 54.f;     // hauteur d'un bouton / d'une zone de texte
    const float BOTTOM_H = 64.f;  // hauteur des grands boutons du bas
}


// Page 1 : choisir Console ou Graphique

class ModePage : public Page {
    public :
        explicit ModePage(App& a)
            : Page(a),
              console("Console", [this] { choose(false); }),
              graphic("Graphique", [this] { choose(true); }) {}

        void layout(float width, float height) override
        {
            centerX = width / 2;
            centerY = height / 2;
            console.setBox({centerX - 270, centerY + 20, 260, 76});
            graphic.setBox({centerX + 10, centerY + 20, 260, 76});
        }

        void handleEvent(const sf::Event& event) override
        {
            console.handleEvent(event);
            graphic.handleEvent(event);
        }

        void draw(sf::RenderWindow& window, const sf::Font& font) override
        {
            drawText(window, font, "Jeu de la vie", centerX, centerY - 140, 64, Theme::Text, true);
            drawText(window, font, "Choisissez le mode d'affichage", centerX, centerY - 55, 24, Theme::SubText, true);
            console.draw(window, font);
            graphic.draw(window, font);
        }

    private :
        void choose(bool graphicMode)
        {
            app.settings.graphicMode = graphicMode;
            app.goTo(PageId::Settings);
        }

        float centerX = 0, centerY = 0;
        Button console;
        Button graphic;
};


// Page 2 : réglages
// Certaines lignes ne sont affichées que dans certains cas (ex : le dossier de sortie, en console + grille aléatoire seulement),
// donc layout() empile seulement les lignes visibles, l'une sous l'autre.

class SettingsPage : public Page {
    public :
        explicit SettingsPage(App& a)
            : Page(a),
              randomButton("Aléatoire", [this] { chooseSource(false, false); },
                           [this] { return !app.settings.fromFile && !app.settings.drawGrid; }),
              fileButton("Fichier .txt", [this] { chooseSource(true, false); }, [this] { return app.settings.fromFile; }),
              drawButton("Dessiner", [this] { chooseSource(false, true); }, [this] { return app.settings.drawGrid; }),
              lengthBox("Lignes", a.settings.length),
              widthBox("Colonnes", a.settings.width),
              inputBox("Fichier de la grille", a.settings.inputPath),
              outputBox("Dossier de sauvegarde des étapes (vide = pas de sauvegarde)", a.settings.outputPath),
              closedButton("Bords fermés", [this] { app.settings.tauric = false; }, [this] { return !app.settings.tauric; }),
              tauricButton("Torique", [this] { app.settings.tauric = true; }, [this] { return app.settings.tauric; }),
              stonesYes("Avec pierres", [this] { app.settings.stones = true; }, [this] { return app.settings.stones; }),
              stonesNo("Sans pierres", [this] { app.settings.stones = false; }, [this] { return !app.settings.stones; }),
              untilStable("Jusqu'à stabilité", [this] { app.settings.limitSteps = false; }, [this] { return !app.settings.limitSteps; }),
              fixedSteps("Nombre d'étapes fixé", [this] { app.settings.limitSteps = true; }, [this] { return app.settings.limitSteps; }),
              stepsBox("Nombre d'étapes", a.settings.maxSteps, 6),
              delayBox("Délai entre deux étapes (ms)", a.settings.delayMs),
              back("Retour", [this] { app.goTo(PageId::Mode); }),
              start("Démarrer", [this] { startGame(); }, [] { return true; }) {} // toujours en surbrillance : action principale

        void layout(float width, float height) override
        {
            const Settings& s = app.settings;
            centerX = width / 2;
            float left = (width - Layout::COLUMN_W) / 2;
            float right = left + Layout::COLUMN_W - Layout::HALF_W;
            labels.clear();

            // Lignes visibles
            bool showOutput = !s.graphicMode && !s.fromFile;
            bool showSaveNote = !s.graphicMode && s.fromFile;
            int lines = 5 + (showOutput || showSaveNote ? 1 : 0) + (s.limitSteps ? 1 : 0) + (s.graphicMode ? 1 : 0);

            // Espace entre deux lignes : le plus grand possible, mais pas plus de 105 pixels
            float top = 130;
            float bottom = height - 130;
            float lineH = std::min(105.f, (bottom - top) / lines);
            float y = top; // haut de la ligne actuelle (son titre) ; le contrôle est 28 pixels plus bas

            labels.push_back({"Grille de départ", y});
            float thirdW = (Layout::COLUMN_W - 2 * 20.f) / 3; // trois boutons sur cette ligne
            randomButton.setBox({left, y + 28, thirdW, Layout::ROW_H});
            fileButton.setBox({left + thirdW + 20.f, y + 28, thirdW, Layout::ROW_H});
            drawButton.setBox({left + 2 * (thirdW + 20.f), y + 28, thirdW, Layout::ROW_H});
            y += lineH;

            lengthBox.setBox({left, y + 28, Layout::HALF_W, Layout::ROW_H}); // InputBox dessine son propre titre
            widthBox.setBox({right, y + 28, Layout::HALF_W, Layout::ROW_H});
            inputBox.setBox({left, y + 28, Layout::COLUMN_W, Layout::ROW_H});
            y += lineH;

            if (showOutput)
            {
                outputBox.setBox({left, y + 28, Layout::COLUMN_W, Layout::ROW_H});
                y += lineH;
            }
            if (showSaveNote)
            {
                labels.push_back({"Les étapes seront enregistrées dans : " + s.savePath(), y + 40});
                y += lineH;
            }

            labels.push_back({"Bords de la grille", y});
            closedButton.setBox({left, y + 28, Layout::HALF_W, Layout::ROW_H});
            tauricButton.setBox({right, y + 28, Layout::HALF_W, Layout::ROW_H});
            y += lineH;

            labels.push_back({"Pierres (cellules qui ne changent jamais)", y});
            stonesYes.setBox({left, y + 28, Layout::HALF_W, Layout::ROW_H});
            stonesNo.setBox({right, y + 28, Layout::HALF_W, Layout::ROW_H});
            y += lineH;

            labels.push_back({"Durée de vie de l'organisme", y});
            untilStable.setBox({left, y + 28, Layout::HALF_W, Layout::ROW_H});
            fixedSteps.setBox({right, y + 28, Layout::HALF_W, Layout::ROW_H});
            y += lineH;

            if (s.limitSteps)
            {
                stepsBox.setBox({left, y + 28, Layout::COLUMN_W, Layout::ROW_H});
                y += lineH;
            }
            if (s.graphicMode)
            {
                delayBox.setBox({left, y + 28, Layout::COLUMN_W, Layout::ROW_H});
                y += lineH;
            }

            labelX = left;
            errorY = height - 115;
            back.setBox({left, height - 90, Layout::HALF_W, Layout::BOTTOM_H});
            start.setBox({right, height - 90, Layout::HALF_W, Layout::BOTTOM_H});
        }

        void handleEvent(const sf::Event& event) override
        {
            const Settings& s = app.settings;
            randomButton.handleEvent(event);
            fileButton.handleEvent(event);
            drawButton.handleEvent(event);
            if (s.fromFile)
            {
                inputBox.handleEvent(event);
            }
            else
            {
                lengthBox.handleEvent(event);
                widthBox.handleEvent(event);
                if (!s.graphicMode)
                {
                    outputBox.handleEvent(event);
                }
            }
            closedButton.handleEvent(event);
            tauricButton.handleEvent(event);
            stonesYes.handleEvent(event);
            stonesNo.handleEvent(event);
            untilStable.handleEvent(event);
            fixedSteps.handleEvent(event);
            if (s.limitSteps)
            {
                stepsBox.handleEvent(event);
            }
            if (s.graphicMode) // pas de minuteur en mode console
            {
                delayBox.handleEvent(event);
            }
            back.handleEvent(event);
            start.handleEvent(event);
        }

        void draw(sf::RenderWindow& window, const sf::Font& font) override
        {
            const Settings& s = app.settings;
            std::string title = s.graphicMode ? "Réglages - mode graphique" : "Réglages - mode console";
            drawText(window, font, title, centerX, 65, 42, Theme::Text, true);

            for (const std::pair<std::string, float>& label : labels)
            {
                drawText(window, font, label.first, labelX, label.second, 17, Theme::SubText);
            }

            randomButton.draw(window, font);
            fileButton.draw(window, font);
            drawButton.draw(window, font);
            if (s.fromFile)
            {
                inputBox.draw(window, font);
            }
            else
            {
                lengthBox.draw(window, font);
                widthBox.draw(window, font);
                if (!s.graphicMode)
                {
                    outputBox.draw(window, font);
                }
            }
            closedButton.draw(window, font);
            tauricButton.draw(window, font);
            stonesYes.draw(window, font);
            stonesNo.draw(window, font);
            untilStable.draw(window, font);
            fixedSteps.draw(window, font);
            if (s.limitSteps)
            {
                stepsBox.draw(window, font);
            }
            if (s.graphicMode)
            {
                delayBox.draw(window, font);
            }

            if (!error.empty())
            {
                drawText(window, font, error, centerX, errorY, 18, Theme::Error, true);
            }
            back.draw(window, font);
            start.draw(window, font);
        }

    private :
        // Vérifie les réglages, crée l'organisme, puis passe à la simulation (ou à la console).
        void startGame()
        {
            const Settings& s = app.settings;
            if (!s.fromFile && (s.length < 3 || s.width < 3 || s.length > 400 || s.width > 400))
            {
                error = "La grille doit faire entre 3 x 3 et 400 x 400";
                return;
            }
            if (s.limitSteps && s.maxSteps < 1)
            {
                error = "Le nombre d'étapes doit être au moins 1";
                return;
            }
            if (s.drawGrid)
            {
                app.goTo(PageId::Draw); // l'organisme est créé par DrawPage, une fois le dessin terminé
                return;
            }

            app.organism = std::make_unique<Organism>(s.length, s.width, app.rules, s.stones);
            app.organism->setTauric(s.tauric);        // à régler AVANT la construction de la grille
            app.organism->setOutputDir(s.savePath()); // pareil ("" en mode graphique = pas de sauvegarde)
            if (s.fromFile)
            {
                std::string message;
                if (!app.organism->init_from_file(s.inputPath, message))
                {
                    error = message;
                    app.organism.reset();
                    return;
                }
            }
            else
            {
                app.organism->init_organism();
            }

            if (s.graphicMode)
            {
                app.goTo(PageId::Simulation);
            }
            else
            {
                app.quitToConsole();
            }
        }

        void chooseSource(bool fromFile, bool drawGrid)
        {
            app.settings.fromFile = fromFile;
            app.settings.drawGrid = drawGrid;
        }

        Button randomButton;
        Button fileButton;
        Button drawButton;
        NumberBox lengthBox;
        NumberBox widthBox;
        TextBox inputBox;
        TextBox outputBox;
        Button closedButton;
        Button tauricButton;
        Button stonesYes;
        Button stonesNo;
        Button untilStable;
        Button fixedSteps;
        NumberBox stepsBox;
        NumberBox delayBox;
        Button back;
        Button start;

        std::vector<std::pair<std::string, float>> labels; // titres des lignes : (texte, y), remplis par layout
        float centerX = 0, labelX = 0, errorY = 0;
        std::string error; // affichée en rouge quand les réglages ne sont pas valides
};

// Page de dessin : l'utilisateur dessine la grille de départ ("Dessiner" dans les réglages)
// À droite : un bouton par outil (cellule seule, gomme, pierre, et les formes de "motifs").
// Cliquez sur un outil, puis sur la grille : la forme est placée centrée sur la cellule cliquée.
// Les outils d'une seule case peuvent aussi être glissés pour peindre. Clic droit = effacer une cellule.

class DrawPage : public Page {
    public :
        explicit DrawPage(App& a)
            : Page(a),
              cells(a.settings.length * a.settings.width, 0),
              back("Retour", [this] { app.goTo(PageId::Settings); }),
              clear("Tout effacer", [this] { std::fill(cells.begin(), cells.end(), 0); }),
              start("Lancer", [this] { startGame(); }, [] { return true; })
        {
            motifs m;
            tools.push_back({"Cellule", 1, 1, {1}, 1});
            tools.push_back({"Gomme", 1, 1, {1}, 0});
            if (a.settings.stones)
            {
                tools.push_back({"Pierre", 1, 1, {1}, 2});
            }
            addShape("Rond 7x7", 7, 7, m.round_7x7);
            addShape("Carré 9x9", 9, 9, m.square_9x9);
            addShape("Rect. 5x9", 5, 9, m.rectangle_v5x9);
            addShape("Rect. 9x5", 9, 5, m.rectangle_h9x5);
            addShape("Étoile 9x9", 9, 9, m.star_9x9);
            addShape("Étoile 7x5", 7, 5, m.star_7x5);
            addShape("Vaisseau HD", 3, 3, m.ship_tr);
            addShape("Vaisseau HG", 3, 3, m.ship_tl);
            addShape("Vaisseau BD", 3, 3, m.ship_br);
            addShape("Vaisseau BG", 3, 3, m.ship_bl);
            addShape("U 3x3", 3, 3, m.u_3x3);
            addShape("Infini 13x13", 13, 13, m.infinite_1);
            addShape("Infini 5x5", 5, 5, m.infinite_5x5);
            addShape("Bloc", 2, 2, m.block_2x2);
            addShape("Colonne 32x156", 32, 156, m.tall_32x156);
            addShape("Couronne 47x47", 47, 47, m.ring_47x47);
            addShape("Vaisseau 2c/5", 11, 19, m.ship_2c5_11x19);
            addShape("Moulinet 27x27", 27, 27, m.pinwheel_27x27);
            addShape("Clignotant", 3, 1, m.blinker_3x1);
            addShape("Crapaud", 4, 2, m.toad_4x2);
            addShape("Phare", 4, 4, m.beacon_4x4);
            addShape("Pentadécathlon", 10, 3, m.pentadecathlon_10x3);
            addShape("Planeur", 3, 3, m.glider_3x3);
            addShape("LWSS", 5, 4, m.lwss_5x4);
            addShape("MWSS", 6, 5, m.mwss_6x5);
            addShape("HWSS", 7, 5, m.hwss_7x5);
            addShape("R-pentomino", 3, 3, m.r_pentomino_3x3);
            addShape("Diehard", 8, 3, m.diehard_8x3);
            addShape("Gland", 7, 3, m.acorn_7x3);
            addShape("Canon Gosper", 36, 9, m.gosper_gun_36x9);
            addShape("Mare", 4, 4, m.pond_4x4);
            addShape("Barge", 4, 4, m.barge_4x4);
            addShape("Vaisseau c/4", 13, 12, m.ship_c4_13x12);
            addShape("Horloge", 4, 4, m.clock_4x4);
            addShape("Galaxie de Kok", 9, 9, m.kok_galaxy_9x9);
            addShape("Oiseau-tonnerre", 3, 5, m.thunderbird_3x5);

            toolButtons.reserve(tools.size()); // pas de réallocation : les boutons gardent leur adresse
            for (int t = 0; t < (int)tools.size(); t++)
            {
                toolButtons.emplace_back(tools[t].label, [this, t] { selected = t; }, [this, t] { return selected == t; });
            }
        }

        void layout(float width, float height) override
        {
            // Boutons des outils : autant de lignes que possible au-dessus des boutons du bas, puis autant de colonnes que nécessaire.
            // S'il faut plus de MAX_COLS colonnes, les boutons deviennent moins hauts pour que tout rentre.
            const float BTN_W = 200.f, GAP = 12.f, TOP = 115.f;
            const int MAX_COLS = 4;
            float btnH = 60.f;
            int n = (int)toolButtons.size();
            float available = height - 110.f - TOP; // espace entre le titre du panneau et les boutons du bas
            int rows = std::max(1, (int)((available + GAP) / (btnH + GAP)));
            int cols = (n + rows - 1) / rows;
            if (cols > MAX_COLS)
            {
                cols = MAX_COLS;
                rows = (n + cols - 1) / cols;
                btnH = std::max(30.f, (available + GAP) / rows - GAP);
            }
            float panelW = cols * BTN_W + (cols - 1) * GAP;
            float panelX = width - 40.f - panelW;
            sf::FloatRect gridArea(40.f, 80.f, panelX - 40.f - 40.f, height - 190.f);
            centerX = gridArea.left + gridArea.width / 2;
            panelTitle = {panelX, 80.f};
            for (int t = 0; t < n; t++) // remplis colonne par colonne
            {
                float x = panelX + (t / rows) * (BTN_W + GAP);
                float y = TOP + (t % rows) * (btnH + GAP);
                toolButtons[t].setBox({x, y, BTN_W, btnH});
            }
            float y = height - 86;
            back.setBox({40, y, 160, 56});
            clear.setBox({centerX - 100, y, 200, 56});
            start.setBox({width - 40 - 200, y, 200, 56});
            view = GridView::fit(gridArea, app.settings.length, app.settings.width);
        }

        void handleEvent(const sf::Event& event) override
        {
            back.handleEvent(event);
            clear.handleEvent(event);
            start.handleEvent(event);
            for (Button& b : toolButtons)
            {
                b.handleEvent(event);
            }

            int i, j;
            if (event.type == sf::Event::MouseButtonPressed
                && view.cellAt(event.mouseButton.x, event.mouseButton.y, i, j))
            {
                if (event.mouseButton.button == sf::Mouse::Left)
                {
                    stamp(tools[selected], i, j);
                    painting = tools[selected].w == 1 && tools[selected].h == 1; // case seule : on continue de peindre en glissant
                }
                else if (event.mouseButton.button == sf::Mouse::Right)
                {
                    cells[i * app.settings.width + j] = 0;
                    erasing = true;
                }
            }
            else if (event.type == sf::Event::MouseButtonReleased)
            {
                painting = false;
                erasing = false;
            }
            else if (event.type == sf::Event::MouseMoved
                     && view.cellAt(event.mouseMove.x, event.mouseMove.y, i, j))
            {
                if (painting)
                {
                    stamp(tools[selected], i, j);
                }
                else if (erasing)
                {
                    cells[i * app.settings.width + j] = 0;
                }
            }
        }

        void draw(sf::RenderWindow& window, const sf::Font& font) override
        {
            drawText(window, font, "Dessin : choisissez un motif à droite, puis cliquez sur la grille  ·  clic droit = effacer",
                     centerX, 42, 22, Theme::Text, true);
            drawText(window, font, "Motifs", panelTitle.x, panelTitle.y, 17, Theme::SubText);

            drawCells(window, view, app.settings.tauric, [&](int k)
            {
                if (cells[k] == 2)
                {
                    return Theme::Stone;
                }
                return cells[k] == 1 ? Theme::Alive : Theme::Dead;
            });
            drawPreview(window);

            for (const Button& b : toolButtons)
            {
                b.draw(window, font);
            }
            back.draw(window, font);
            clear.draw(window, font);
            start.draw(window, font);
        }

    private :
        // Un outil : un motif de w x h valeurs (1 = fait partie de la forme), et la valeur qu'il écrit (0, 1 ou 2).
        struct Tool {
            std::string label;
            int w, h;
            std::vector<int> pattern;
            int value;
        };

        void addShape(const std::string& label, int w, int h, const std::vector<int>& pattern)
        {
            if ((int)pattern.size() != w * h) // mauvaise taille dans "motifs" : la forme est ignorée
            {
                std::cerr << "Motif " << label << " ignoré : " << pattern.size() << " cases au lieu de " << w * h << std::endl;
                return;
            }
            tools.push_back({label, w, h, pattern, 1});
        }

        // Case (i, j) de la grille couverte par la case (r, c) d'une forme centrée sur (ci, cj).
        // Grille torique : on repasse de l'autre côté des bords. Bords fermés : false si la case tombe dehors.
        bool target(const Tool& t, int ci, int cj, int r, int c, int& i, int& j) const
        {
            int rows = app.settings.length, cols = app.settings.width;
            i = ci - t.h / 2 + r;
            j = cj - t.w / 2 + c;
            if (app.settings.tauric)
            {
                i = ((i % rows) + rows) % rows;
                j = ((j % cols) + cols) % cols;
                return true;
            }
            return i >= 0 && i < rows && j >= 0 && j < cols;
        }

        void stamp(const Tool& t, int ci, int cj)
        {
            for (int r = 0; r < t.h; r++)
            {
                for (int c = 0; c < t.w; c++)
                {
                    int i, j;
                    if (t.pattern[r * t.w + c] == 1 && target(t, ci, cj, r, c, i, j))
                    {
                        cells[i * app.settings.width + j] = t.value;
                    }
                }
            }
        }

        // Montre où l'outil choisi sera placé, sous la souris.
        void drawPreview(sf::RenderWindow& window)
        {
            sf::Vector2i mouse = sf::Mouse::getPosition(window);
            int ci, cj;
            if (!view.cellAt(mouse.x, mouse.y, ci, cj))
            {
                return;
            }
            const Tool& t = tools[selected];
            sf::RectangleShape shape({view.cell, view.cell});
            sf::Color color = Theme::Accent;
            color.a = 150; // semi-transparent : la grille reste visible
            shape.setFillColor(color);
            for (int r = 0; r < t.h; r++)
            {
                for (int c = 0; c < t.w; c++)
                {
                    int i, j;
                    if (t.pattern[r * t.w + c] == 1 && target(t, ci, cj, r, c, i, j))
                    {
                        shape.setPosition(view.x0 + j * view.cell, view.y0 + i * view.cell);
                        window.draw(shape);
                    }
                }
            }
        }

        // Crée l'organisme à partir du dessin, puis passe à la simulation (ou à la console).
        void startGame()
        {
            const Settings& s = app.settings;
            app.organism = std::make_unique<Organism>(s.length, s.width, app.rules, s.stones);
            app.organism->setTauric(s.tauric);
            app.organism->setOutputDir(s.savePath());
            app.organism->init_from_cells(cells);
            if (s.graphicMode)
            {
                app.goTo(PageId::Simulation);
            }
            else
            {
                app.quitToConsole();
            }
        }

        std::vector<int> cells; // le dessin : 0 = morte, 1 = vivante, 2 = pierre (même numérotation que Organism)
        std::vector<Tool> tools;
        std::vector<Button> toolButtons;
        int selected = 0;       // indice de l'outil choisi
        bool painting = false;  // bouton gauche maintenu avec un outil d'une seule case
        bool erasing = false;   // bouton droit maintenu
        GridView view;
        sf::Vector2f panelTitle;
        float centerX = 0;
        Button back;
        Button clear;
        Button start;
};

// Page de simulation (mode graphique seulement)

class SimulationPage : public Page {
    public :
        explicit SimulationPage(App& a)
            : Page(a),
              org(*a.organism),
              stones(org.getStones()), // les pierres ne changent jamais : on les lit une seule fois
              back("Retour", [this] { app.goTo(PageId::Settings); }),
              previous("Précédent", [this] { showPrevious(); }),
              playPause("Pause", [this] { togglePlay(); }),
              next("Suivant", [this] { playing = false; showNext(); }) {}

        void layout(float width, float height) override
        {
            gridArea = {40.f, 80.f, width - 80.f, height - 190.f};
            centerX = width / 2;
            float y = height - 86;
            back.setBox({40, y, 160, 56});
            previous.setBox({centerX - 275, y, 180, 56});
            playPause.setBox({centerX - 80, y, 160, 56});
            next.setBox({centerX + 95, y, 180, 56});
        }

        void handleEvent(const sf::Event& event) override
        {
            back.handleEvent(event);
            previous.handleEvent(event);
            playPause.handleEvent(event);
            next.handleEvent(event);
        }

        void update() override
        {
            playPause.setLabel(playing ? "Pause" : "Lecture");
            if (playing && clock.getElapsedTime().asMilliseconds() >= app.settings.delayMs)
            {
                clock.restart();
                showNext();
            }
        }

        void draw(sf::RenderWindow& window, const sf::Font& font) override
        {
            std::string status = "Étape " + std::to_string(shownStep) + " / " + std::to_string(org.getStep());
            if (app.settings.limitSteps)
            {
                status += " (limite " + std::to_string(app.settings.maxSteps) + ")";
            }
            if (app.settings.tauric)
            {
                status += "   ·   torique";
            }
            if (!endReason.empty())
            {
                status += "   ·   " + endReason;
            }
            drawText(window, font, status, centerX, 42, 24, endReason.empty() ? Theme::Text : Theme::Alive, true);

            drawGrid(window);

            back.draw(window, font);
            previous.draw(window, font);
            playPause.draw(window, font);
            next.draw(window, font);
        }

    private :
        // Avance d'une étape. Si on regarde une ancienne étape, on rejoue simplement l'historique ;
        // sinon l'organisme calcule une nouvelle étape.
        void showNext()
        {
            if (shownStep < org.getStep())
            {
                shownStep++;
                return;
            }
            if (!endReason.empty()) // la simulation est terminée
            {
                playing = false;
                return;
            }
            org.nextstep();
            shownStep = org.getStep();
            if (org.alreadySeen())
            {
                endReason = "état déjà vu : l'organisme est stable";
            }
            else if (app.settings.limitSteps && org.getStep() >= app.settings.maxSteps)
            {
                endReason = "nombre d'étapes atteint";
            }
            if (!endReason.empty())
            {
                playing = false;
            }
        }

        void showPrevious()
        {
            playing = false;
            if (shownStep > 0)
            {
                shownStep--;
            }
        }

        void togglePlay()
        {
            playing = !playing;
            clock.restart();
        }

        // Dessine l'étape shownStep, aussi grande que possible dans gridArea.
        void drawGrid(sf::RenderWindow& window)
        {
            const std::vector<bool>& alive = org.getGrid(shownStep);
            GridView g = GridView::fit(gridArea, org.getLength(), org.getWidth());
            drawCells(window, g, app.settings.tauric, [&](int k) // k : même numérotation que Organism
            {
                if (stones[k])
                {
                    return Theme::Stone;
                }
                return alive[k] ? Theme::Alive : Theme::Dead;
            });
        }

        Organism& org;
        std::vector<bool> stones;
        int shownStep = 0;     // étape affichée en ce moment (peut être une ancienne)
        bool playing = true;
        std::string endReason; // vide tant que la simulation continue
        sf::Clock clock;       // temps depuis la dernière étape
        sf::FloatRect gridArea;
        float centerX = 0;
        Button back;
        Button previous;
        Button playPause;
        Button next;
};

// Méthodes de App qui ont besoin des pages

void App::createWindow()
{
    sf::VideoMode screen = sf::VideoMode::getDesktopMode(); // taille de l'écran du PC
    if (fullscreen)
    {
        window.create(screen, "Jeu de la vie", sf::Style::Fullscreen);
    }
    else
    {
        window.create(screen, "Jeu de la vie", sf::Style::Default);
        window.setPosition({0, 0});
    }
    window.setFramerateLimit(60);
    fullscreenButton.setLabel(fullscreen ? "Quitter plein écran" : "Plein écran");
}

bool App::loadFont()
{
    const char* candidates[] = {
        "/usr/share/fonts/truetype/ubuntu/UbuntuSans[wdth,wght].ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
    };
    for (const char* path : candidates)
    {
        if (font.loadFromFile(path))
        {
            return true;
        }
    }
    return false;
}

void App::switchPage()
{
    pageChangeRequested = false;
    switch (nextPage)
    {
        case PageId::Mode:       current = std::make_unique<ModePage>(*this); break;
        case PageId::Settings:   current = std::make_unique<SettingsPage>(*this); break;
        case PageId::Draw:       current = std::make_unique<DrawPage>(*this); break;
        case PageId::Simulation: current = std::make_unique<SimulationPage>(*this); break;
    }
}

// Boucle principale : à chaque image -> changements demandés, layout, événements, update, dessin.
void App::run()
{
    while (window.isOpen())
    {
        if (toggleFullscreenRequested)
        {
            toggleFullscreenRequested = false;
            fullscreen = !fullscreen;
            createWindow();
        }
        if (pageChangeRequested)
        {
            switchPage();
        }

        // Place les widgets pour la taille actuelle de la fenêtre
        float width = (float)window.getSize().x;
        float height = (float)window.getSize().y;
        fullscreenButton.setBox({width - 236, 16, 220, 44});
        current->layout(width, height);

        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window.close();
            }
            else if (event.type == sf::Event::Resized)
            {
                // Sans cela, SFML étirerait le dessin au lieu d'utiliser le nouvel espace
                window.setView(sf::View(sf::FloatRect(0, 0, (float)event.size.width, (float)event.size.height)));
            }
            else if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape && fullscreen)
            {
                toggleFullscreenRequested = true;
            }
            else
            {
                fullscreenButton.handleEvent(event);
                current->handleEvent(event);
            }
        }

        current->update();

        window.clear(Theme::Background);
        current->draw(window, font);
        fullscreenButton.draw(window, font); // dessiné en dernier : toujours au-dessus
        window.display();
    }
}

// main

int main()
{
    std::srand(std::time(nullptr));

    App app;
    if (!app.loadFont())
    {
        std::cerr << "Aucune police trouvée." << std::endl;
        return 1;
    }
    app.run();

    // "Console" a été choisi : la fenêtre est fermée, le jeu continue dans le terminal, sans pause.
    if (app.consoleRequested && app.organism)
    {
        int maxSteps = app.settings.limitSteps ? app.settings.maxSteps : 0; // 0 = jusqu'à stabilité
        runConsoleSimulation(*app.organism, maxSteps);
        if (!app.settings.savePath().empty())
        {
            std::cout << "Toutes les étapes sont dans le dossier : " << app.settings.savePath() << std::endl;
        }
    }
    return 0;
}
