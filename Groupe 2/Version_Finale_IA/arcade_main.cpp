// Jeu de la vie - version ARCADE (SFML 2.6)
// La logique du jeu (Organism, Cell, Rules...) est dans JDLV.cpp : ce fichier ne contient que l'interface.
// Style borne d'arcade : police pixel dessinée à la main, néons, effet écran CRT, petits sons 8 bits.
// Compilation : build_arcade.bat (crée le dossier arcade/ avec le .exe et les DLL nécessaires) - dossier Version_Finale_IA

#include "JDLV.cpp"

#include <SFML/Graphics.hpp>
#include <array>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
// Son : fonction de winmm.dll (fournie avec Windows), déclarée ici pour ne pas inclure <windows.h>
extern "C" __declspec(dllimport) int __stdcall PlaySoundA(const char* sound, void* module, unsigned long flags);
#endif

// Résolution "logique" : tout est dessiné en 1280 x 720, puis agrandi à la taille de la fenêtre (bandes noires si besoin)
const float W = 1280.f;
const float H = 720.f;

namespace Neon {
    const sf::Color Bg(6, 6, 20);
    const sf::Color Panel(12, 12, 36);
    const sf::Color Cyan(0, 235, 255);
    const sf::Color Magenta(255, 50, 200);
    const sf::Color Yellow(255, 225, 40);
    const sf::Color Green(60, 255, 90);
    const sf::Color Orange(255, 150, 30);
    const sf::Color Red(255, 60, 70);
    const sf::Color White(235, 240, 255);
    const sf::Color Dim(100, 100, 160);
    const sf::Color GridLine(22, 22, 55);
}

sf::Color withAlpha(sf::Color c, float a)
{
    c.a = (sf::Uint8)std::max(0.f, std::min(255.f, c.a * a));
    return c;
}


// Police pixel 5 x 7 (comme sur les vieilles bornes) : chaque caractère est une petite image de '#'


// Caractères spéciaux (codes < 32, jamais tapés au clavier)
const std::string ARROW_L = "\x01";
const std::string ARROW_R = "\x02";
const std::string COIN = "\x03";
const std::string ARROW_U = "\x04";
const std::string ARROW_D = "\x05";
const std::string BLOCK = "\x06";
const std::string BOX = "\x07";

using Glyph = std::array<const char*, 7>;

const std::map<char, Glyph>& glyphs()
{
    static const std::map<char, Glyph> table = {
        {'A', Glyph{" ### ", "#   #", "#   #", "#####", "#   #", "#   #", "#   #"}},
        {'B', Glyph{"#### ", "#   #", "#   #", "#### ", "#   #", "#   #", "#### "}},
        {'C', Glyph{" ### ", "#   #", "#    ", "#    ", "#    ", "#   #", " ### "}},
        {'D', Glyph{"#### ", "#   #", "#   #", "#   #", "#   #", "#   #", "#### "}},
        {'E', Glyph{"#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#####"}},
        {'F', Glyph{"#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#    "}},
        {'G', Glyph{" ### ", "#   #", "#    ", "# ###", "#   #", "#   #", " ####"}},
        {'H', Glyph{"#   #", "#   #", "#   #", "#####", "#   #", "#   #", "#   #"}},
        {'I', Glyph{" ### ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", " ### "}},
        {'J', Glyph{"  ###", "   # ", "   # ", "   # ", "   # ", "#  # ", " ##  "}},
        {'K', Glyph{"#   #", "#  # ", "# #  ", "##   ", "# #  ", "#  # ", "#   #"}},
        {'L', Glyph{"#    ", "#    ", "#    ", "#    ", "#    ", "#    ", "#####"}},
        {'M', Glyph{"#   #", "## ##", "# # #", "# # #", "#   #", "#   #", "#   #"}},
        {'N', Glyph{"#   #", "#   #", "##  #", "# # #", "#  ##", "#   #", "#   #"}},
        {'O', Glyph{" ### ", "#   #", "#   #", "#   #", "#   #", "#   #", " ### "}},
        {'P', Glyph{"#### ", "#   #", "#   #", "#### ", "#    ", "#    ", "#    "}},
        {'Q', Glyph{" ### ", "#   #", "#   #", "#   #", "# # #", "#  # ", " ## #"}},
        {'R', Glyph{"#### ", "#   #", "#   #", "#### ", "# #  ", "#  # ", "#   #"}},
        {'S', Glyph{" ####", "#    ", "#    ", " ### ", "    #", "    #", "#### "}},
        {'T', Glyph{"#####", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  "}},
        {'U', Glyph{"#   #", "#   #", "#   #", "#   #", "#   #", "#   #", " ### "}},
        {'V', Glyph{"#   #", "#   #", "#   #", "#   #", "#   #", " # # ", "  #  "}},
        {'W', Glyph{"#   #", "#   #", "#   #", "# # #", "# # #", "# # #", " # # "}},
        {'X', Glyph{"#   #", "#   #", " # # ", "  #  ", " # # ", "#   #", "#   #"}},
        {'Y', Glyph{"#   #", "#   #", " # # ", "  #  ", "  #  ", "  #  ", "  #  "}},
        {'Z', Glyph{"#####", "    #", "   # ", "  #  ", " #   ", "#    ", "#####"}},
        {'0', Glyph{" ### ", "#   #", "#  ##", "# # #", "##  #", "#   #", " ### "}},
        {'1', Glyph{"  #  ", " ##  ", "  #  ", "  #  ", "  #  ", "  #  ", " ### "}},
        {'2', Glyph{" ### ", "#   #", "    #", "   # ", "  #  ", " #   ", "#####"}},
        {'3', Glyph{"#####", "   # ", "  #  ", "   # ", "    #", "#   #", " ### "}},
        {'4', Glyph{"   # ", "  ## ", " # # ", "#  # ", "#####", "   # ", "   # "}},
        {'5', Glyph{"#####", "#    ", "#### ", "    #", "    #", "#   #", " ### "}},
        {'6', Glyph{"  ## ", " #   ", "#    ", "#### ", "#   #", "#   #", " ### "}},
        {'7', Glyph{"#####", "    #", "   # ", "  #  ", " #   ", " #   ", " #   "}},
        {'8', Glyph{" ### ", "#   #", "#   #", " ### ", "#   #", "#   #", " ### "}},
        {'9', Glyph{" ### ", "#   #", "#   #", " ####", "    #", "   # ", " ##  "}},
        {'.', Glyph{"     ", "     ", "     ", "     ", "     ", " ##  ", " ##  "}},
        {',', Glyph{"     ", "     ", "     ", "     ", " ##  ", "  #  ", " #   "}},
        {':', Glyph{"     ", " ##  ", " ##  ", "     ", " ##  ", " ##  ", "     "}},
        {';', Glyph{"     ", " ##  ", " ##  ", "     ", " ##  ", "  #  ", " #   "}},
        {'-', Glyph{"     ", "     ", "     ", "#####", "     ", "     ", "     "}},
        {'_', Glyph{"     ", "     ", "     ", "     ", "     ", "     ", "#####"}},
        {'/', Glyph{"    #", "    #", "   # ", "  #  ", " #   ", "#    ", "#    "}},
        {'\\', Glyph{"#    ", "#    ", " #   ", "  #  ", "   # ", "    #", "    #"}},
        {'!', Glyph{"  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "     ", "  #  "}},
        {'?', Glyph{" ### ", "#   #", "    #", "   # ", "  #  ", "     ", "  #  "}},
        {'\'', Glyph{"  #  ", "  #  ", " #   ", "     ", "     ", "     ", "     "}},
        {'"', Glyph{" # # ", " # # ", "     ", "     ", "     ", "     ", "     "}},
        {'(', Glyph{"   # ", "  #  ", " #   ", " #   ", " #   ", "  #  ", "   # "}},
        {')', Glyph{" #   ", "  #  ", "   # ", "   # ", "   # ", "  #  ", " #   "}},
        {'[', Glyph{" ### ", " #   ", " #   ", " #   ", " #   ", " #   ", " ### "}},
        {']', Glyph{" ### ", "   # ", "   # ", "   # ", "   # ", "   # ", " ### "}},
        {'<', Glyph{"   # ", "  #  ", " #   ", "#    ", " #   ", "  #  ", "   # "}},
        {'>', Glyph{" #   ", "  #  ", "   # ", "    #", "   # ", "  #  ", " #   "}},
        {'+', Glyph{"     ", "  #  ", "  #  ", "#####", "  #  ", "  #  ", "     "}},
        {'=', Glyph{"     ", "     ", "#####", "     ", "#####", "     ", "     "}},
        {'%', Glyph{"##   ", "##  #", "   # ", "  #  ", " #   ", "#  ##", "   ##"}},
        {'#', Glyph{" # # ", " # # ", "#####", " # # ", "#####", " # # ", " # # "}},
        {'*', Glyph{"     ", "# # #", " ### ", "#####", " ### ", "# # #", "     "}},
        {'|', Glyph{"  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  "}},
        {'\x01', Glyph{"   # ", "  ## ", " ### ", "#### ", " ### ", "  ## ", "   # "}},
        {'\x02', Glyph{" #   ", " ##  ", " ### ", " ####", " ### ", " ##  ", " #   "}},
        {'\x03', Glyph{"     ", " ### ", "#####", "#####", "#####", " ### ", "     "}},
        {'\x04', Glyph{"  #  ", " ### ", "#####", "  #  ", "  #  ", "  #  ", "     "}},
        {'\x05', Glyph{"     ", "  #  ", "  #  ", "  #  ", "#####", " ### ", "  #  "}},
        {'\x06', Glyph{"#####", "#####", "#####", "#####", "#####", "#####", "#####"}},
        {'\x07', Glyph{"#####", "#   #", "#   #", "#   #", "#   #", "#   #", "#####"}},
    };
    return table;
}

// Majuscules, et lettres accentuées (UTF-8) remplacées par la lettre simple : "Étape" -> "ETAPE"
std::string toArcade(const std::string& s)
{
    std::string out;
    for (size_t i = 0; i < s.size(); i++)
    {
        unsigned char c = (unsigned char)s[i];
        if (c == 0xC3 && i + 1 < s.size())
        {
            unsigned char d = (unsigned char)s[++i] | 0x20; // majuscule et minuscule donnent la même lettre
            char m = ' ';
            if (d >= 0xA0 && d <= 0xA5) m = 'A';
            else if (d == 0xA7) m = 'C';
            else if (d >= 0xA8 && d <= 0xAB) m = 'E';
            else if (d >= 0xAC && d <= 0xAF) m = 'I';
            else if (d >= 0xB2 && d <= 0xB6) m = 'O';
            else if (d >= 0xB9 && d <= 0xBC) m = 'U';
            out += m;
        }
        else if (c >= 0x80)
        {
            if ((c & 0xC0) == 0xC0) // début d'un autre caractère UTF-8 : remplacé par un espace
            {
                out += ' ';
            }
        }
        else
        {
            out += (char)std::toupper(c);
        }
    }
    return out;
}

void addQuad(sf::VertexArray& va, float x, float y, float w, float h, sf::Color c)
{
    va.append(sf::Vertex({x, y}, c));
    va.append(sf::Vertex({x + w, y}, c));
    va.append(sf::Vertex({x + w, y + h}, c));
    va.append(sf::Vertex({x, y + h}, c));
}

enum class Align { Left, Center, Right };

// px = taille d'un "pixel" de la police : un caractère fait 5 px de large et 7 px de haut (+ 1 px d'espace)
float textWidth(const std::string& s, float px)
{
    std::string a = toArcade(s);
    return a.empty() ? 0.f : (a.size() * 6.f - 1.f) * px;
}

void drawText(sf::RenderTarget& target, const std::string& str, float x, float y, float px, sf::Color color,
              Align align = Align::Left, bool glow = false)
{
    std::string s = toArcade(str);
    float w = textWidth(s, px);
    if (align == Align::Center) x -= w / 2.f;
    else if (align == Align::Right) x -= w;

    sf::VertexArray core(sf::Quads);
    sf::VertexArray halo(sf::Quads);
    for (size_t n = 0; n < s.size(); n++)
    {
        auto it = glyphs().find(s[n]);
        if (it == glyphs().end())
        {
            continue; // espace ou caractère inconnu
        }
        for (int r = 0; r < 7; r++)
        {
            const char* row = it->second[r];
            for (int c = 0; c < 5 && row[c] != '\0'; c++)
            {
                if (row[c] != '#')
                {
                    continue;
                }
                float gx = x + (n * 6 + c) * px;
                float gy = y + r * px;
                addQuad(core, gx, gy, px, px, color);
                if (glow)
                {
                    addQuad(halo, gx - px * 0.6f, gy - px * 0.6f, px * 2.2f, px * 2.2f, withAlpha(color, 0.12f));
                }
            }
        }
    }
    if (glow)
    {
        target.draw(halo, sf::BlendAdd);
    }
    target.draw(core);
}


// Petits outils de dessin


void fillRect(sf::RenderTarget& t, sf::FloatRect r, sf::Color c)
{
    sf::RectangleShape s({r.width, r.height});
    s.setPosition(r.left, r.top);
    s.setFillColor(c);
    t.draw(s);
}

// Cadre néon : un trait net et un halo plus large autour
void neonBox(sf::RenderTarget& t, sf::FloatRect r, sf::Color line, sf::Color fill = sf::Color::Transparent)
{
    sf::RectangleShape s({r.width, r.height});
    s.setPosition(r.left, r.top);
    s.setFillColor(fill);
    s.setOutlineThickness(2.f);
    s.setOutlineColor(line);
    t.draw(s);

    sf::RectangleShape halo({r.width + 6.f, r.height + 6.f});
    halo.setPosition(r.left - 3.f, r.top - 3.f);
    halo.setFillColor(sf::Color::Transparent);
    halo.setOutlineThickness(4.f);
    halo.setOutlineColor(withAlpha(line, 0.18f));
    t.draw(halo, sf::BlendAdd);
}

std::string pad(int n, int digits)
{
    std::string s = std::to_string(n);
    while ((int)s.size() < digits)
    {
        s = "0" + s;
    }
    return s;
}

// Bouton cliquable (le clavier reste la commande principale, comme sur une borne)
struct Button {
    sf::FloatRect box;
    std::string label;
    std::function<void()> action;
    sf::Color color = Neon::Cyan;

    bool click(const sf::Event& e, sf::Vector2f mouse) const
    {
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left && box.contains(mouse))
        {
            action();
            return true;
        }
        return false;
    }

    void draw(sf::RenderTarget& t, sf::Vector2f mouse) const
    {
        bool hover = box.contains(mouse);
        neonBox(t, box, hover ? Neon::White : color, hover ? withAlpha(color, 0.35f) : Neon::Panel);
        drawText(t, label, box.left + box.width / 2.f, box.top + (box.height - 14.f) / 2.f, 2.f,
                 hover ? Neon::White : color, Align::Center);
    }
};

// Place une rangée de boutons, centrée horizontalement
void layoutRow(std::vector<Button>& buttons, float y, float h, float centerX = W / 2.f)
{
    const float GAP = 12.f;
    float total = 0;
    std::vector<float> widths;
    for (const Button& b : buttons)
    {
        widths.push_back(textWidth(b.label, 2.f) + 28.f);
        total += widths.back();
    }
    total += GAP * (buttons.size() - 1);
    float x = centerX - total / 2.f;
    for (size_t i = 0; i < buttons.size(); i++)
    {
        buttons[i].box = {x, y, widths[i], h};
        x += widths[i] + GAP;
    }
}


// Grille : position à l'écran et dessin des cellules


struct GridView {
    float x0 = 0, y0 = 0, cell = 1;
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

    sf::FloatRect bounds() const
    {
        return {x0, y0, cell * cols, cell * rows};
    }

    bool cellAt(sf::Vector2f p, int& i, int& j) const
    {
        if (p.x < x0 || p.y < y0)
        {
            return false;
        }
        j = (int)((p.x - x0) / cell);
        i = (int)((p.y - y0) / cell);
        return i < rows && j < cols;
    }
};

// Aspect d'une cellule à l'écran
enum class Look { Empty, Alive, Born, Dying, Stone };

// Dessine toute la grille. lookOf(k) donne l'aspect de la cellule k (k = i * cols + j, comme dans Organism).
// alpha < 1 : grille estompée (fond animé du menu). decorated : fond, quadrillage et cadre néon.
void drawLife(sf::RenderTarget& t, const GridView& g, const std::function<Look(int)>& lookOf,
              sf::Color frame, float alpha = 1.f, bool decorated = true)
{
    if (decorated)
    {
        fillRect(t, g.bounds(), sf::Color(3, 3, 12));
        if (g.cell >= 6.f)
        {
            sf::VertexArray lines(sf::Lines);
            for (int i = 0; i <= g.rows; i++)
            {
                lines.append(sf::Vertex({g.x0, g.y0 + i * g.cell}, Neon::GridLine));
                lines.append(sf::Vertex({g.x0 + g.cols * g.cell, g.y0 + i * g.cell}, Neon::GridLine));
            }
            for (int j = 0; j <= g.cols; j++)
            {
                lines.append(sf::Vertex({g.x0 + j * g.cell, g.y0}, Neon::GridLine));
                lines.append(sf::Vertex({g.x0 + j * g.cell, g.y0 + g.rows * g.cell}, Neon::GridLine));
            }
            t.draw(lines);
        }
    }

    sf::VertexArray core(sf::Quads);
    sf::VertexArray halo(sf::Quads);
    bool glow = g.cell >= 4.f;
    float gap = g.cell >= 6.f ? 1.f : 0.f;
    for (int i = 0; i < g.rows; i++)
    {
        for (int j = 0; j < g.cols; j++)
        {
            Look look = lookOf(i * g.cols + j);
            if (look == Look::Empty)
            {
                continue;
            }
            sf::Color c;
            switch (look)
            {
                case Look::Alive: c = Neon::Green; break;
                case Look::Born:  c = sf::Color(200, 255, 235); break;
                case Look::Dying: c = sf::Color(110, 20, 90); break;
                case Look::Stone: c = Neon::Orange; break;
                default: break;
            }
            float x = g.x0 + j * g.cell;
            float y = g.y0 + i * g.cell;
            addQuad(core, x + gap, y + gap, g.cell - gap, g.cell - gap, withAlpha(c, alpha));
            if (glow && (look == Look::Alive || look == Look::Born))
            {
                addQuad(halo, x - g.cell * 0.4f, y - g.cell * 0.4f, g.cell * 1.8f, g.cell * 1.8f, withAlpha(c, 0.10f * alpha));
            }
        }
    }
    t.draw(halo, sf::BlendAdd);
    t.draw(core);

    if (decorated)
    {
        neonBox(t, g.bounds(), frame);
    }
}


// Sons 8 bits : des ondes carrées générées au démarrage (aucun fichier son nécessaire)


class Sfx {
    public :
        enum Id { Move, Select, Back, Start, Error, GameOver, Record, Place, COUNT };

        Sfx()
        {
            sounds.resize(COUNT);
            sounds[Move] = wav({{660, .03f}}, .20f);
            sounds[Select] = wav({{660, .05f}, {990, .07f}}, .25f);
            sounds[Back] = wav({{500, .05f}, {330, .07f}}, .25f);
            sounds[Start] = wav({{523, .07f}, {659, .07f}, {784, .07f}, {1047, .16f}}, .25f);
            sounds[Error] = wav({{140, .12f}, {0, .03f}, {140, .14f}}, .30f);
            sounds[GameOver] = wav({{784, .12f}, {622, .12f}, {523, .12f}, {392, .30f}}, .25f);
            sounds[Record] = wav({{784, .08f}, {988, .08f}, {1175, .08f}, {1568, .08f}, {0, .04f}, {1568, .25f}}, .25f);
            sounds[Place] = wav({{1200, .02f}}, .15f);
        }

        void play(Id id) const
        {
#ifdef _WIN32
            const unsigned long ASYNC = 0x1, NODEFAULT = 0x2, MEMORY = 0x4;
            if (!muted)
            {
                PlaySoundA(sounds[id].data(), nullptr, ASYNC | NODEFAULT | MEMORY);
            }
#else
            (void)id;
#endif
        }

        bool muted = false;

    private :
        // Fichier .wav en mémoire (8 bits, mono). notes = (fréquence en Hz, durée en s), fréquence 0 = silence.
        static std::vector<char> wav(const std::vector<std::pair<float, float>>& notes, float volume)
        {
            const int RATE = 22050;
            std::vector<unsigned char> pcm;
            for (const std::pair<float, float>& note : notes)
            {
                int count = (int)(note.second * RATE);
                for (int i = 0; i < count; i++)
                {
                    int v = 128;
                    if (note.first > 0)
                    {
                        float envelope = 1.f - 0.7f * i / count; // le son s'éteint un peu
                        bool high = std::fmod(i * note.first / RATE, 1.f) < 0.5f;
                        v = 128 + (int)((high ? 1 : -1) * 127 * volume * envelope);
                    }
                    pcm.push_back((unsigned char)v);
                }
            }
            std::vector<char> out;
            auto put32 = [&](std::uint32_t v) { for (int i = 0; i < 4; i++) out.push_back((char)((v >> (8 * i)) & 0xFF)); };
            auto put16 = [&](std::uint16_t v) { for (int i = 0; i < 2; i++) out.push_back((char)((v >> (8 * i)) & 0xFF)); };
            auto tag = [&](const char* s) { out.insert(out.end(), s, s + 4); };
            tag("RIFF"); put32(36 + (std::uint32_t)pcm.size()); tag("WAVE");
            tag("fmt "); put32(16); put16(1); put16(1); put32(RATE); put32(RATE); put16(1); put16(8);
            tag("data"); put32((std::uint32_t)pcm.size());
            out.insert(out.end(), pcm.begin(), pcm.end());
            return out;
        }

        std::vector<std::vector<char>> sounds;
};


// Réglages choisis dans l'écran OPTIONS


struct Settings {
    enum Source { Random, File, Draw };

    Source source = Random;
    int rows = 60;
    int cols = 100;
    std::string inputPath = "exemple.txt";
    bool tauric = true;
    bool stones = false;
    bool limitSteps = false;
    int maxSteps = 500;
    int speed = 6;     // 1 (lent) à 10 (le plus rapide)
    bool save = false; // true = chaque étape est écrite dans un dossier

    int delayMs() const
    {
        static const int DELAYS[10] = {600, 400, 250, 160, 100, 60, 35, 18, 8, 0};
        return DELAYS[std::max(1, std::min(10, speed)) - 1];
    }

    // Dossier des étapes : "<fichier>_out" à côté du fichier d'entrée, sinon "resultat_out". "" = pas de sauvegarde.
    std::string savePath() const
    {
        if (!save)
        {
            return "";
        }
        if (source == File)
        {
            std::filesystem::path p(inputPath);
            return (p.parent_path() / (p.stem().string() + "_out")).string();
        }
        return "resultat_out";
    }
};


// Fond animé des menus : un jeu de la vie qui tourne tout seul (le "mode démo" des bornes)


class LifeBackground {
    public :
        LifeBackground()
        {
            reset();
        }

        void update(float dt)
        {
            timer += dt;
            if (timer < 0.09f)
            {
                return;
            }
            timer = 0;
            org->nextstep();
            if (org->alreadySeen() || org->getStep() > 400)
            {
                reset();
            }
        }

        void draw(sf::RenderTarget& t) const
        {
            const std::vector<bool>& cur = org->getGrid(org->getStep());
            GridView g = GridView::fit({0, 0, W, H}, ROWS, COLS);
            drawLife(t, g, [&](int k) { return cur[k] ? Look::Alive : Look::Empty; }, Neon::Cyan, 0.22f, false);
        }

    private :
        void reset()
        {
            org = std::make_unique<Organism>(ROWS, COLS, rules);
            org->setTauric(true);
            org->init_organism();
        }

        static constexpr int ROWS = 72;
        static constexpr int COLS = 128;
        ConwayRules rules; // déclarée avant org, qui l'utilise
        std::unique_ptr<Organism> org;
        float timer = 0;
};


// Écrans


enum class ScreenId { Title, Help, Options, Draw, Game };

class App;

// Un écran du jeu (titre, options, dessin, partie...). Chaque sous-classe a sa logique et son dessin.
class Screen {
    public :
        explicit Screen(App& a) : app(a) {}
        virtual ~Screen() = default;
        virtual void handleEvent(const sf::Event& e) = 0;
        virtual void update(float) {}
        virtual void draw(sf::RenderTarget& t) = 0;
        virtual bool showsBackground() const { return false; } // fond animé derrière l'écran ?
        virtual bool capturesText() const { return false; }    // true pendant une saisie : M ne coupe pas le son

    protected :
        App& app;
};

class App {
    public :
        App();
        void run();

        // Le changement d'écran est fait au début de l'image suivante (l'écran actuel est peut-être en train de s'exécuter)
        void goTo(ScreenId id)
        {
            nextScreen = id;
            switchRequested = true;
        }

        // Lance une partie avec cet organisme (l'ancien n'est détruit qu'au changement d'écran, quand plus rien ne l'utilise)
        void startGame(std::unique_ptr<Organism> o)
        {
            pendingOrganism = std::move(o);
            goTo(ScreenId::Game);
        }

        void quit()
        {
            window.close();
        }

        bool blink(float period) const
        {
            return std::fmod(time, period) < period / 2.f;
        }

        void saveRecord() const
        {
            std::ofstream out("record.txt");
            out << record;
        }

        Sfx sfx;
        Settings settings;
        ConwayRules rules;
        std::unique_ptr<Organism> organism;
        LifeBackground background;
        int record = 0;           // plus longue vie (en générations) avant stabilité
        float time = 0;           // secondes depuis le lancement (clignotements, animations)
        sf::Vector2f mouse;       // position de la souris en coordonnées logiques (1280 x 720)

    private :
        void createWindow();
        void updateViews();
        void switchScreen();
        void drawCrt();

        sf::RenderWindow window;
        sf::View gameView;  // 1280 x 720 agrandi, avec bandes noires
        sf::View pixelView; // pixels de la fenêtre (effet CRT)
        sf::Image icon;
        sf::Texture scanTexture;
        bool fullscreen = false;
        bool fullscreenRequested = false;
        bool crt = true;
        std::unique_ptr<Screen> current;
        std::unique_ptr<Organism> pendingOrganism;
        ScreenId nextScreen = ScreenId::Title;
        bool switchRequested = false;
};


// Écran titre


class TitleScreen : public Screen {
    public :
        explicit TitleScreen(App& a) : Screen(a) {}

        bool showsBackground() const override { return true; }

        void handleEvent(const sf::Event& e) override
        {
            if (e.type == sf::Event::KeyPressed)
            {
                switch (e.key.code)
                {
                    case sf::Keyboard::Up:     move(-1); break;
                    case sf::Keyboard::Down:   move(1); break;
                    case sf::Keyboard::Enter:
                    case sf::Keyboard::Space:  activate(); break;
                    case sf::Keyboard::Escape: app.quit(); break;
                    default: break;
                }
            }
            else if (e.type == sf::Event::MouseMoved)
            {
                for (int i = 0; i < COUNT; i++)
                {
                    if (itemBox(i).contains(app.mouse) && selected != i)
                    {
                        selected = i;
                        app.sfx.play(Sfx::Move);
                    }
                }
            }
            else if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left)
            {
                for (int i = 0; i < COUNT; i++)
                {
                    if (itemBox(i).contains(app.mouse))
                    {
                        selected = i;
                        activate();
                    }
                }
            }
        }

        void draw(sf::RenderTarget& t) override
        {
            // Titre : lettres qui ondulent, couleurs néon, ombre décalée
            const std::string title = "JEU DE LA VIE";
            const sf::Color colors[4] = {Neon::Cyan, Neon::Magenta, Neon::Yellow, Neon::Green};
            float px = 12.f;
            float x = W / 2.f - textWidth(title, px) / 2.f;
            for (size_t n = 0; n < title.size(); n++)
            {
                std::string letter(1, title[n]);
                float y = 120.f + std::sin(app.time * 3.f + n * 0.55f) * 8.f;
                float lx = x + n * 6 * px;
                drawText(t, letter, lx + 7, y + 7, px, sf::Color(70, 0, 60));
                drawText(t, letter, lx, y, px, colors[(n + (int)(app.time * 2)) % 4], Align::Left, true);
            }
            drawText(t, "- EDITION ARCADE -", W / 2.f, 230, 4.f, Neon::Yellow, Align::Center, true);

            drawText(t, "RECORD  " + pad(app.record, 5) + " GENERATIONS", W / 2.f, 24, 2.5f, Neon::Orange, Align::Center);

            const char* items[COUNT] = {"JOUER", "COMMANDES", "QUITTER"};
            for (int i = 0; i < COUNT; i++)
            {
                sf::FloatRect box = itemBox(i);
                bool sel = i == selected;
                if (sel)
                {
                    neonBox(t, box, Neon::Magenta, sf::Color(40, 5, 40, 200));
                    if (app.blink(0.6f))
                    {
                        drawText(t, ARROW_R, box.left + 24, box.top + 14, 3.f, Neon::Yellow);
                        drawText(t, ARROW_L, box.left + box.width - 39, box.top + 14, 3.f, Neon::Yellow);
                    }
                }
                drawText(t, items[i], W / 2.f, box.top + 12, 4.f, sel ? Neon::White : Neon::Dim, Align::Center, sel);
            }

            if (app.blink(1.2f))
            {
                drawText(t, COIN + " APPUYEZ SUR ENTREE " + COIN, W / 2.f, 610, 3.f, Neon::Cyan, Align::Center, true);
            }
            drawText(t, "(C) 2026  CESI CPI A2  GROUPE 2", W / 2.f, 680, 2.f, Neon::Dim, Align::Center);
        }

    private :
        static constexpr int COUNT = 3;

        sf::FloatRect itemBox(int i) const
        {
            return {W / 2.f - 200.f, 340.f + i * 70.f, 400.f, 56.f};
        }

        void move(int d)
        {
            selected = (selected + d + COUNT) % COUNT;
            app.sfx.play(Sfx::Move);
        }

        void activate()
        {
            if (selected == 0)
            {
                app.sfx.play(Sfx::Select);
                app.goTo(ScreenId::Options);
            }
            else if (selected == 1)
            {
                app.sfx.play(Sfx::Select);
                app.goTo(ScreenId::Help);
            }
            else
            {
                app.quit();
            }
        }

        int selected = 0;
};


// Écran des commandes


class HelpScreen : public Screen {
    public :
        explicit HelpScreen(App& a) : Screen(a) {}

        bool showsBackground() const override { return true; }

        void handleEvent(const sf::Event& e) override
        {
            bool key = e.type == sf::Event::KeyPressed
                       && (e.key.code == sf::Keyboard::Escape || e.key.code == sf::Keyboard::Enter
                           || e.key.code == sf::Keyboard::Space);
            bool click = e.type == sf::Event::MouseButtonPressed;
            if (key || click)
            {
                app.sfx.play(Sfx::Back);
                app.goTo(ScreenId::Title);
            }
        }

        void draw(sf::RenderTarget& t) override
        {
            drawText(t, "COMMANDES", W / 2.f, 40, 7.f, Neon::Yellow, Align::Center, true);
            neonBox(t, {110, 120, 1060, 500}, Neon::Magenta, sf::Color(6, 6, 20, 225));

            struct Line { const char* section; std::string key; const char* what; };
            const std::vector<Line> lines = {
                {"MENUS",   ARROW_U + ARROW_D + " / SOURIS", "CHOISIR"},
                {"",        ARROW_L + ARROW_R,                "CHANGER UNE OPTION"},
                {"",        "ENTREE / ECHAP",                 "VALIDER / RETOUR"},
                {"PARTIE",  "ESPACE",                         "PAUSE / LECTURE"},
                {"",        ARROW_L + " " + ARROW_R,          "GENERATION PRECEDENTE / SUIVANTE"},
                {"",        ARROW_U + ARROW_D + "  + -",      "VITESSE"},
                {"",        "R",                              "REJOUER LA MEME GRILLE"},
                {"DESSIN",  "FLECHES / SOURIS",               "DEPLACER LE CURSEUR"},
                {"",        "ESPACE / CLIC GAUCHE",           "POSER LE MOTIF"},
                {"",        "SUPPR / CLIC DROIT",             "GOMMER"},
                {"",        "TAB / MOLETTE",                  "CHANGER DE MOTIF"},
                {"",        "C / R",                          "TOUT EFFACER / ALEATOIRE"},
                {"GENERAL", "F11  F2  M",                     "PLEIN ECRAN  EFFET CRT  SON"},
            };
            float y = 142;
            for (const Line& l : lines)
            {
                drawText(t, l.section, 140, y, 2.5f, Neon::Magenta);
                drawText(t, l.key, 330, y, 2.5f, Neon::Yellow);
                drawText(t, l.what, 700, y, 2.5f, Neon::White);
                y += 35;
            }
            drawText(t, "REGLE : UNE CELLULE VIVANTE SURVIT AVEC 2 OU 3 VOISINES, UNE MORTE NAIT AVEC 3.",
                     W / 2.f, 640, 2.f, Neon::Green, Align::Center);
            if (app.blink(1.2f))
            {
                drawText(t, "ECHAP : RETOUR", W / 2.f, 680, 2.5f, Neon::Cyan, Align::Center);
            }
        }
};


// Écran des options (liste de réglages façon borne : flèches gauche / droite pour changer une valeur)


class OptionsScreen : public Screen {
    public :
        explicit OptionsScreen(App& a) : Screen(a), files(findGridFiles())
        {
            Settings& s = app.settings;
            rows.reserve(16); // addRow renvoie une référence : pas de réallocation
            auto always = [] { return true; };
            auto yesNo = [](bool b) { return std::string(b ? "OUI" : "NON"); };

            addRow("GRILLE DE DEPART", [&s] {
                const char* names[3] = {"ALEATOIRE", "FICHIER", "DESSIN"};
                return std::string(names[s.source]);
            }, [&s](int d) { s.source = (Settings::Source)(((int)s.source + d + 3) % 3); }, always);

            Row& file = addRow("FICHIER", [this] { return shortPath(app.settings.inputPath); },
                               [this](int d) { cycleFile(d); }, [&s] { return s.source == Settings::File; });
            file.isText = true;

            addNumberRow("LIGNES", &s.rows, 3, 400, 1, [&s] { return s.source != Settings::File; });
            addNumberRow("COLONNES", &s.cols, 3, 400, 1, [&s] { return s.source != Settings::File; });

            addRow("BORDS", [&s] { return std::string(s.tauric ? "TORIQUE" : "FERMES"); },
                   [&s](int) { s.tauric = !s.tauric; }, always);
            addRow("PIERRES", [&s, yesNo] { return yesNo(s.stones); }, [&s](int) { s.stones = !s.stones; }, always);
            addRow("FIN DE PARTIE", [&s] { return std::string(s.limitSteps ? "NB D'ETAPES" : "STABILITE"); },
                   [&s](int) { s.limitSteps = !s.limitSteps; }, always);
            addNumberRow("ETAPES MAX", &s.maxSteps, 1, 999999, 10, [&s] { return s.limitSteps; });
            addRow("VITESSE", [&s] {
                std::string bar;
                for (int i = 1; i <= 10; i++) bar += i <= s.speed ? BLOCK : BOX;
                return bar;
            }, [&s](int d) { s.speed = std::max(1, std::min(10, s.speed + d)); }, always);
            addRow("SAUVER LES ETAPES", [&s, yesNo] { return yesNo(s.save); }, [&s](int) { s.save = !s.save; }, always);

            Row& start = addRow("LANCER LA PARTIE", nullptr, nullptr, always);
            start.action = [this] { launch(); };
            Row& back = addRow("RETOUR", nullptr, nullptr, always);
            back.action = [this] { app.sfx.play(Sfx::Back); app.goTo(ScreenId::Title); };

            // Fichier choisi par défaut : le premier trouvé, si le chemin actuel n'existe pas
            if (!files.empty() && !std::filesystem::exists(s.inputPath))
            {
                s.inputPath = files[0];
            }
        }

        bool showsBackground() const override { return true; }
        bool capturesText() const override { return editing; }

        void handleEvent(const sf::Event& e) override
        {
            if (editing)
            {
                handleEditing(e);
                return;
            }
            if (e.type == sf::Event::KeyPressed)
            {
                Row& row = rows[selected];
                int step = sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) ? 10 : 1;
                switch (e.key.code)
                {
                    case sf::Keyboard::Up:    moveSelection(-1); break;
                    case sf::Keyboard::Down:  moveSelection(1); break;
                    case sf::Keyboard::Left:  change(row, -step); break;
                    case sf::Keyboard::Right: change(row, step); break;
                    case sf::Keyboard::Enter:
                        if (row.action) row.action();
                        else if (row.isText) startEditing(row);
                        else change(row, 1);
                        break;
                    case sf::Keyboard::Escape:
                        app.sfx.play(Sfx::Back);
                        app.goTo(ScreenId::Title);
                        break;
                    default: break;
                }
            }
            else if (e.type == sf::Event::TextEntered && rows[selected].number
                     && e.text.unicode >= '0' && e.text.unicode <= '9')
            {
                // Taper un chiffre sur une ligne numérique commence la saisie directe
                startEditing(rows[selected]);
                buffer = std::string(1, (char)e.text.unicode);
            }
            else if (e.type == sf::Event::MouseMoved)
            {
                int i = rowAt(app.mouse);
                if (i >= 0 && i != selected && rows[i].enabled())
                {
                    selected = i;
                    app.sfx.play(Sfx::Move);
                }
            }
            else if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left)
            {
                int i = rowAt(app.mouse);
                if (i < 0 || !rows[i].enabled())
                {
                    return;
                }
                selected = i;
                Row& row = rows[i];
                if (row.action) row.action();
                else if (row.isText && app.mouse.x > VALUE_L + 30 && app.mouse.x < VALUE_R - 30) startEditing(row);
                else change(row, app.mouse.x < VALUE_X ? -1 : 1);
            }
            else if (e.type == sf::Event::MouseWheelScrolled)
            {
                int i = rowAt(app.mouse);
                if (i >= 0 && rows[i].enabled() && rows[i].change)
                {
                    selected = i;
                    change(rows[i], e.mouseWheelScroll.delta > 0 ? 1 : -1);
                }
            }
        }

        void draw(sf::RenderTarget& t) override
        {
            drawText(t, "OPTIONS DE JEU", W / 2.f, 30, 6.f, Neon::Yellow, Align::Center, true);
            neonBox(t, {200, 92, 880, 432}, Neon::Magenta, sf::Color(6, 6, 20, 225));

            for (int i = 0; i < (int)rows.size(); i++)
            {
                const Row& row = rows[i];
                sf::FloatRect box = rowBox(i);
                bool sel = i == selected;
                bool on = row.enabled();

                if (row.action) // boutons LANCER / RETOUR
                {
                    sf::Color c = i == START_ROW ? Neon::Green : Neon::Cyan;
                    neonBox(t, box, sel ? Neon::White : c, sel ? withAlpha(c, 0.30f) : Neon::Panel);
                    float px = i == START_ROW ? 4.f : 3.f;
                    drawText(t, row.label, box.left + box.width / 2.f, box.top + (box.height - 7 * px) / 2.f, px,
                             sel ? Neon::White : c, Align::Center, sel);
                    if (sel && app.blink(0.6f))
                    {
                        drawText(t, ARROW_R, box.left - 30, box.top + (box.height - 21) / 2.f, 3.f, Neon::Yellow);
                    }
                    continue;
                }

                if (sel)
                {
                    neonBox(t, box, Neon::Cyan, sf::Color(0, 60, 80, 120));
                }
                float y = box.top + 9;
                drawText(t, row.label, LABEL_X, y, 3.f, !on ? sf::Color(55, 55, 90) : sel ? Neon::White : Neon::Cyan);

                if (!on)
                {
                    drawText(t, "--", VALUE_X, y, 3.f, sf::Color(55, 55, 90), Align::Center);
                    continue;
                }
                std::string value;
                if (sel && editing)
                {
                    value = buffer.size() > 15 ? buffer.substr(buffer.size() - 15) : buffer;
                    value += app.blink(0.5f) ? "_" : " ";
                }
                else
                {
                    value = row.value();
                }
                drawText(t, value, VALUE_X, y, 3.f, sel ? Neon::Yellow : Neon::White, Align::Center, sel);
                if (sel && row.change && !editing)
                {
                    drawText(t, ARROW_L, VALUE_L, y, 3.f, Neon::Magenta);
                    drawText(t, ARROW_R, VALUE_R - 15, y, 3.f, Neon::Magenta);
                }
            }

            if (!error.empty())
            {
                drawText(t, error, W / 2.f, 650, 2.f, Neon::Red, Align::Center, true);
            }

            std::string hint;
            if (editing)
            {
                hint = "TAPEZ LA VALEUR   ENTREE VALIDER   ECHAP ANNULER";
            }
            else if (rows[selected].isText)
            {
                hint = ARROW_L + ARROW_R + " FICHIERS TROUVES   ENTREE TAPER UN CHEMIN";
            }
            else if (rows[selected].number)
            {
                hint = ARROW_L + ARROW_R + " MODIFIER (MAJ = X10)   OU TAPEZ UN NOMBRE";
            }
            else
            {
                hint = ARROW_U + ARROW_D + " CHOISIR   " + ARROW_L + ARROW_R + " MODIFIER   ENTREE VALIDER   ECHAP RETOUR";
            }
            drawText(t, hint, W / 2.f, 686, 2.f, Neon::Dim, Align::Center);
        }

    private :
        struct Row {
            std::string label;
            std::function<std::string()> value;
            std::function<void(int)> change; // -1 / +1 (ou ±10 avec Maj)
            std::function<bool()> enabled;
            std::function<void()> action;    // pour les boutons
            int* number = nullptr;           // ligne numérique : on peut taper le nombre
            int minValue = 0;
            int maxValue = 0;
            bool isText = false;             // chemin du fichier
        };

        static constexpr float LABEL_X = 250.f;
        static constexpr float VALUE_X = 860.f;
        static constexpr float VALUE_L = 690.f;
        static constexpr float VALUE_R = 1045.f;
        static constexpr int START_ROW = 10;

        Row& addRow(const std::string& label, std::function<std::string()> value, std::function<void(int)> change,
                    std::function<bool()> enabled)
        {
            Row r;
            r.label = label;
            r.value = value;
            r.change = change;
            r.enabled = enabled;
            rows.push_back(r);
            return rows.back();
        }

        void addNumberRow(const std::string& label, int* target, int minV, int maxV, int stepSize,
                          std::function<bool()> enabled)
        {
            Row& r = addRow(label, [target] { return std::to_string(*target); },
                            [target, minV, maxV, stepSize](int d) {
                                *target = std::max(minV, std::min(maxV, *target + d * stepSize));
                            }, enabled);
            r.number = target;
            r.minValue = minV;
            r.maxValue = maxV;
        }

        sf::FloatRect rowBox(int i) const
        {
            if (i == START_ROW)
            {
                return {W / 2.f - 220.f, 540.f, 440.f, 54.f};
            }
            if (i == START_ROW + 1)
            {
                return {W / 2.f - 150.f, 604.f, 300.f, 38.f};
            }
            return {220.f, 104.f + i * 41.f, 840.f, 39.f};
        }

        int rowAt(sf::Vector2f p) const
        {
            for (int i = 0; i < (int)rows.size(); i++)
            {
                if (rowBox(i).contains(p))
                {
                    return i;
                }
            }
            return -1;
        }

        void moveSelection(int d)
        {
            int n = (int)rows.size();
            int i = selected;
            do
            {
                i = (i + d + n) % n;
            } while (!rows[i].enabled());
            selected = i;
            app.sfx.play(Sfx::Move);
        }

        void change(Row& row, int d)
        {
            if (!row.change)
            {
                return;
            }
            row.change(d);
            error.clear();
            app.sfx.play(Sfx::Move);
        }

        void startEditing(const Row& row)
        {
            editing = true;
            buffer = row.isText ? app.settings.inputPath : "";
            app.sfx.play(Sfx::Select);
        }

        void handleEditing(const sf::Event& e)
        {
            Row& row = rows[selected];
            if (e.type == sf::Event::TextEntered)
            {
                sf::Uint32 c = e.text.unicode;
                if (c == 8 && !buffer.empty()) // retour arrière
                {
                    buffer.pop_back();
                }
                else if (row.number && c >= '0' && c <= '9' && buffer.size() < 6)
                {
                    buffer += (char)c;
                }
                else if (row.isText && c >= 32 && c < 127 && buffer.size() < 120)
                {
                    buffer += (char)c;
                }
            }
            else if (e.type == sf::Event::KeyPressed)
            {
                if (e.key.code == sf::Keyboard::Enter)
                {
                    if (row.number && !buffer.empty())
                    {
                        *row.number = std::max(row.minValue, std::min(row.maxValue, std::stoi(buffer)));
                    }
                    else if (row.isText)
                    {
                        app.settings.inputPath = buffer;
                    }
                    editing = false;
                    error.clear();
                    app.sfx.play(Sfx::Select);
                }
                else if (e.key.code == sf::Keyboard::Escape)
                {
                    editing = false;
                    app.sfx.play(Sfx::Back);
                }
            }
        }

        // Fichiers .txt du dossier du jeu et du dossier "grilles"
        static std::vector<std::string> findGridFiles()
        {
            std::vector<std::string> found;
            for (const std::string dir : {".", "grilles"})
            {
                std::error_code ec;
                if (!std::filesystem::is_directory(dir, ec))
                {
                    continue;
                }
                for (const auto& entry : std::filesystem::directory_iterator(dir, ec))
                {
                    std::filesystem::path p = entry.path();
                    if (entry.is_regular_file(ec) && p.extension() == ".txt" && p.stem() != "record")
                    {
                        found.push_back(dir == "." ? p.filename().string() : dir + "/" + p.filename().string());
                    }
                }
            }
            std::sort(found.begin(), found.end());
            return found;
        }

        void cycleFile(int d)
        {
            if (files.empty())
            {
                error = "AUCUN FICHIER .TXT TROUVE : APPUYEZ SUR ENTREE POUR TAPER UN CHEMIN";
                return;
            }
            int n = (int)files.size();
            auto it = std::find(files.begin(), files.end(), app.settings.inputPath);
            int i = it == files.end() ? 0 : (int)(it - files.begin()) + (d > 0 ? 1 : -1);
            app.settings.inputPath = files[(i % n + n) % n];
        }

        static std::string shortPath(const std::string& path)
        {
            std::string name = std::filesystem::path(path).filename().string();
            if (name.empty())
            {
                name = path;
            }
            return name.size() > 16 ? "..." + name.substr(name.size() - 13) : name;
        }

        // Vérifie les réglages, crée l'organisme et lance la partie (ou l'atelier de dessin)
        void launch()
        {
            const Settings& s = app.settings;
            if (s.source == Settings::Draw)
            {
                app.sfx.play(Sfx::Select);
                app.goTo(ScreenId::Draw);
                return;
            }
            auto o = std::make_unique<Organism>(s.rows, s.cols, app.rules, s.stones);
            o->setTauric(s.tauric);
            o->setOutputDir(s.savePath());
            if (s.source == Settings::File)
            {
                std::string message;
                if (!o->init_from_file(s.inputPath, message))
                {
                    error = message;
                    app.sfx.play(Sfx::Error);
                    return;
                }
            }
            else
            {
                o->init_organism();
            }
            app.sfx.play(Sfx::Start);
            app.startGame(std::move(o));
        }

        std::vector<Row> rows;
        std::vector<std::string> files;
        int selected = 0;
        bool editing = false;
        std::string buffer;
        std::string error;
};


// Atelier de dessin : l'utilisateur crée sa grille de départ avec des motifs


class DrawScreen : public Screen {
    public :
        explicit DrawScreen(App& a)
            : Screen(a),
              rowsN(a.settings.rows),
              colsN(a.settings.cols),
              cells(rowsN * colsN, 0),
              ci(rowsN / 2),
              cj(colsN / 2)
        {
            motifs m;
            tools.push_back({"CELLULE", 1, 1, {1}, 1});
            tools.push_back({"GOMME", 1, 1, {1}, 0});
            if (a.settings.stones)
            {
                tools.push_back({"PIERRE", 1, 1, {1}, 2});
            }
            addShape("PLANEUR", 3, 3, m.glider_3x3);
            addShape("LWSS", 5, 4, m.lwss_5x4);
            addShape("MWSS", 6, 5, m.mwss_6x5);
            addShape("HWSS", 7, 5, m.hwss_7x5);
            addShape("CANON DE GOSPER", 36, 9, m.gosper_gun_36x9);
            addShape("CLIGNOTANT", 3, 1, m.blinker_3x1);
            addShape("CRAPAUD", 4, 2, m.toad_4x2);
            addShape("PHARE", 4, 4, m.beacon_4x4);
            addShape("PENTADECATHLON", 10, 3, m.pentadecathlon_10x3);
            addShape("R-PENTOMINO", 3, 3, m.r_pentomino_3x3);
            addShape("DIEHARD", 8, 3, m.diehard_8x3);
            addShape("GLAND", 7, 3, m.acorn_7x3);
            addShape("BLOC", 2, 2, m.block_2x2);
            addShape("MARE", 4, 4, m.pond_4x4);
            addShape("BARGE", 4, 4, m.barge_4x4);
            addShape("HORLOGE", 4, 4, m.clock_4x4);
            addShape("GALAXIE DE KOK", 9, 9, m.kok_galaxy_9x9);
            addShape("OISEAU-TONNERRE", 3, 5, m.thunderbird_3x5);
            addShape("VAISSEAU C/4", 13, 12, m.ship_c4_13x12);
            addShape("VAISSEAU 2C/5", 11, 19, m.ship_2c5_11x19);
            addShape("VAISSEAU HD", 3, 3, m.ship_tr);
            addShape("VAISSEAU HG", 3, 3, m.ship_tl);
            addShape("VAISSEAU BD", 3, 3, m.ship_br);
            addShape("VAISSEAU BG", 3, 3, m.ship_bl);
            addShape("MOULINET 27X27", 27, 27, m.pinwheel_27x27);
            addShape("COURONNE 47X47", 47, 47, m.ring_47x47);
            addShape("COLONNE 32X156", 32, 156, m.tall_32x156);
            addShape("INFINI 13X13", 13, 13, m.infinite_1);
            addShape("INFINI 5X5", 5, 5, m.infinite_5x5);
            addShape("ROND 7X7", 7, 7, m.round_7x7);
            addShape("CARRE 9X9", 9, 9, m.square_9x9);
            addShape("RECT. 5X9", 5, 9, m.rectangle_v5x9);
            addShape("RECT. 9X5", 9, 5, m.rectangle_h9x5);
            addShape("ETOILE 9X9", 9, 9, m.star_9x9);
            addShape("ETOILE 7X5", 7, 5, m.star_7x5);
            addShape("U 3X3", 3, 3, m.u_3x3);

            view = GridView::fit({20, 70, 900, 584}, rowsN, colsN);
            buttons.push_back({{}, "[C] EFFACER", [this] { clearAll(); }, Neon::Magenta});
            buttons.push_back({{}, "[R] ALEATOIRE", [this] { randomFill(); }, Neon::Magenta});
            buttons.push_back({{}, "[ECHAP] RETOUR", [this] { goBack(); }, Neon::Cyan});
            buttons.push_back({{}, "[ENTREE] JOUER !", [this] { startGame(); }, Neon::Green});
            layoutRow(buttons, 668, 40);
        }

        void handleEvent(const sf::Event& e) override
        {
            for (const Button& b : buttons)
            {
                if (b.click(e, app.mouse))
                {
                    return;
                }
            }
            int i, j;
            if (e.type == sf::Event::KeyPressed)
            {
                int step = sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) ? 5 : 1;
                switch (e.key.code)
                {
                    case sf::Keyboard::Up:        moveCursor(-step, 0); break;
                    case sf::Keyboard::Down:      moveCursor(step, 0); break;
                    case sf::Keyboard::Left:      moveCursor(0, -step); break;
                    case sf::Keyboard::Right:     moveCursor(0, step); break;
                    case sf::Keyboard::Space:     stamp(tools[selected], ci, cj); app.sfx.play(Sfx::Place); break;
                    case sf::Keyboard::Delete:
                    case sf::Keyboard::Backspace:
                    case sf::Keyboard::X:         cells[ci * colsN + cj] = 0; break;
                    case sf::Keyboard::Tab:       selectTool(e.key.shift ? -1 : 1); break;
                    case sf::Keyboard::PageDown:  selectTool(1); break;
                    case sf::Keyboard::PageUp:    selectTool(-1); break;
                    case sf::Keyboard::C:         clearAll(); break;
                    case sf::Keyboard::R:         randomFill(); break;
                    case sf::Keyboard::Enter:     startGame(); break;
                    case sf::Keyboard::Escape:    goBack(); break;
                    default: break;
                }
            }
            else if (e.type == sf::Event::MouseButtonPressed)
            {
                if (view.cellAt(app.mouse, i, j))
                {
                    ci = i;
                    cj = j;
                    if (e.mouseButton.button == sf::Mouse::Left)
                    {
                        stamp(tools[selected], i, j);
                        app.sfx.play(Sfx::Place);
                        painting = tools[selected].w == 1 && tools[selected].h == 1; // case seule : on peint en glissant
                    }
                    else if (e.mouseButton.button == sf::Mouse::Right)
                    {
                        cells[i * colsN + j] = 0;
                        erasing = true;
                    }
                }
                else if (e.mouseButton.button == sf::Mouse::Left)
                {
                    int t = toolAt(app.mouse);
                    if (t >= 0)
                    {
                        selected = t;
                        app.sfx.play(Sfx::Move);
                    }
                }
            }
            else if (e.type == sf::Event::MouseButtonReleased)
            {
                painting = false;
                erasing = false;
            }
            else if (e.type == sf::Event::MouseMoved && view.cellAt(app.mouse, i, j))
            {
                ci = i;
                cj = j;
                if (painting) stamp(tools[selected], i, j);
                else if (erasing) cells[i * colsN + j] = 0;
            }
            else if (e.type == sf::Event::MouseWheelScrolled)
            {
                selectTool(e.mouseWheelScroll.delta > 0 ? -1 : 1);
            }
        }

        void draw(sf::RenderTarget& t) override
        {
            int alive = (int)std::count(cells.begin(), cells.end(), 1);
            drawText(t, "ATELIER DE DESSIN", 20, 24, 3.5f, Neon::Yellow, Align::Left, true);
            drawText(t, std::to_string(rowsN) + " X " + std::to_string(colsN) + "   VIVANTES " + pad(alive, 5)
                     + (app.settings.tauric ? "   TORE" : ""), 920, 30, 2.5f, Neon::Cyan, Align::Right);

            drawLife(t, view, [&](int k) {
                if (cells[k] == 2) return Look::Stone;
                return cells[k] == 1 ? Look::Alive : Look::Empty;
            }, app.settings.tauric ? Neon::Cyan : Neon::Magenta);
            drawPreview(t);
            drawPanel(t);

            for (const Button& b : buttons)
            {
                b.draw(t, app.mouse);
            }
        }

    private :
        struct Tool {
            std::string label;
            int w, h;
            std::vector<int> pattern;
            int value; // valeur écrite : 0 = morte, 1 = vivante, 2 = pierre
        };

        static constexpr int VISIBLE = 15;
        static constexpr float LIST_X = 945.f;
        static constexpr float LIST_Y = 108.f;
        static constexpr float ITEM_H = 25.f;

        void addShape(const std::string& label, int w, int h, const std::vector<int>& pattern)
        {
            if ((int)pattern.size() == w * h) // un motif de la mauvaise taille est ignoré
            {
                tools.push_back({label, w, h, pattern, 1});
            }
        }

        // Case (i, j) couverte par la case (r, c) d'un motif centré sur (ci, cj). false si elle sort de la grille.
        bool target(const Tool& t, int cy, int cx, int r, int c, int& i, int& j) const
        {
            i = cy - t.h / 2 + r;
            j = cx - t.w / 2 + c;
            if (app.settings.tauric)
            {
                i = ((i % rowsN) + rowsN) % rowsN;
                j = ((j % colsN) + colsN) % colsN;
                return true;
            }
            return i >= 0 && i < rowsN && j >= 0 && j < colsN;
        }

        void stamp(const Tool& t, int cy, int cx)
        {
            for (int r = 0; r < t.h; r++)
            {
                for (int c = 0; c < t.w; c++)
                {
                    int i, j;
                    if (t.pattern[r * t.w + c] == 1 && target(t, cy, cx, r, c, i, j))
                    {
                        cells[i * colsN + j] = t.value;
                    }
                }
            }
        }

        void moveCursor(int di, int dj)
        {
            ci += di;
            cj += dj;
            if (app.settings.tauric)
            {
                ci = ((ci % rowsN) + rowsN) % rowsN;
                cj = ((cj % colsN) + colsN) % colsN;
            }
            else
            {
                ci = std::max(0, std::min(rowsN - 1, ci));
                cj = std::max(0, std::min(colsN - 1, cj));
            }
        }

        void selectTool(int d)
        {
            int n = (int)tools.size();
            selected = (selected + d + n) % n;
            app.sfx.play(Sfx::Move);
        }

        int toolAt(sf::Vector2f p) const
        {
            for (int v = 0; v < VISIBLE && listTop + v < (int)tools.size(); v++)
            {
                if (sf::FloatRect(LIST_X, LIST_Y + v * ITEM_H, 310, ITEM_H).contains(p))
                {
                    return listTop + v;
                }
            }
            return -1;
        }

        void clearAll()
        {
            std::fill(cells.begin(), cells.end(), 0);
            app.sfx.play(Sfx::Back);
        }

        void randomFill()
        {
            for (int& c : cells)
            {
                c = (app.settings.stones && rand() % 12 == 0) ? 2 : (rand() % 4 == 0 ? 1 : 0);
            }
            app.sfx.play(Sfx::Select);
        }

        void goBack()
        {
            app.sfx.play(Sfx::Back);
            app.goTo(ScreenId::Options);
        }

        void startGame()
        {
            const Settings& s = app.settings;
            auto o = std::make_unique<Organism>(rowsN, colsN, app.rules, s.stones);
            o->setTauric(s.tauric);
            o->setOutputDir(s.savePath());
            o->init_from_cells(cells);
            app.sfx.play(Sfx::Start);
            app.startGame(std::move(o));
        }

        // Motif sous le curseur, en transparence (clignote doucement)
        void drawPreview(sf::RenderTarget& t) const
        {
            const Tool& tool = tools[selected];
            float a = 0.45f + 0.25f * std::sin(app.time * 8.f);
            sf::VertexArray quads(sf::Quads);
            for (int r = 0; r < tool.h; r++)
            {
                for (int c = 0; c < tool.w; c++)
                {
                    int i, j;
                    if (tool.pattern[r * tool.w + c] == 1 && target(tool, ci, cj, r, c, i, j))
                    {
                        addQuad(quads, view.x0 + j * view.cell, view.y0 + i * view.cell, view.cell, view.cell,
                                withAlpha(tool.value == 0 ? Neon::Red : Neon::Cyan, a));
                    }
                }
            }
            t.draw(quads);

            sf::RectangleShape cursor({view.cell, view.cell});
            cursor.setPosition(view.x0 + cj * view.cell, view.y0 + ci * view.cell);
            cursor.setFillColor(sf::Color::Transparent);
            cursor.setOutlineThickness(2.f);
            cursor.setOutlineColor(Neon::Yellow);
            t.draw(cursor);
        }

        // Panneau de droite : liste des motifs et aperçu du motif choisi
        void drawPanel(sf::RenderTarget& t)
        {
            if (selected < listTop) listTop = selected;
            if (selected >= listTop + VISIBLE) listTop = selected - VISIBLE + 1;

            neonBox(t, {935, 70, 325, 584}, Neon::Magenta, sf::Color(6, 6, 20, 230));
            drawText(t, "MOTIFS  " + std::to_string(selected + 1) + "/" + std::to_string(tools.size()),
                     1097, 82, 2.5f, Neon::Magenta, Align::Center);
            for (int v = 0; v < VISIBLE && listTop + v < (int)tools.size(); v++)
            {
                int k = listTop + v;
                float y = LIST_Y + v * ITEM_H;
                bool sel = k == selected;
                bool hover = sf::FloatRect(LIST_X, y, 310, ITEM_H).contains(app.mouse);
                if (sel)
                {
                    fillRect(t, {LIST_X, y, 310, ITEM_H - 2}, sf::Color(0, 90, 110, 160));
                }
                drawText(t, (sel ? ARROW_R + " " : "  ") + tools[k].label, LIST_X + 8, y + 6, 2.f,
                         sel ? Neon::Yellow : hover ? Neon::White : Neon::Cyan);
            }
            if (listTop > 0) drawText(t, ARROW_U, 1240, LIST_Y, 2.f, Neon::Dim);
            if (listTop + VISIBLE < (int)tools.size()) drawText(t, ARROW_D, 1240, LIST_Y + (VISIBLE - 1) * ITEM_H, 2.f, Neon::Dim);

            // Aperçu
            const Tool& tool = tools[selected];
            sf::FloatRect box(950, 490, 295, 150);
            neonBox(t, box, Neon::Cyan, sf::Color(3, 3, 12));
            GridView g = GridView::fit({box.left + 10, box.top + 10, box.width - 20, box.height - 20}, tool.h, tool.w);
            g.cell = std::min(g.cell, 18.f);
            g.x0 = box.left + (box.width - g.cell * tool.w) / 2.f;
            g.y0 = box.top + (box.height - g.cell * tool.h) / 2.f;
            sf::Color c = tool.value == 2 ? Neon::Orange : tool.value == 0 ? Neon::Red : Neon::Green;
            drawLife(t, g, [&](int k) {
                if (tool.pattern[k] != 1) return Look::Empty;
                return c == Neon::Orange ? Look::Stone : Look::Alive;
            }, c, 1.f, false);
            if (tool.value == 0) // gomme : un simple X rouge
            {
                drawText(t, "X", box.left + box.width / 2.f, box.top + 50, 7.f, Neon::Red, Align::Center, true);
            }
        }

        int rowsN, colsN;
        std::vector<int> cells; // 0 = morte, 1 = vivante, 2 = pierre (même numérotation que Organism)
        std::vector<Tool> tools;
        std::vector<Button> buttons;
        int selected = 0;
        int listTop = 0;
        int ci, cj; // curseur (ligne, colonne)
        bool painting = false;
        bool erasing = false;
        GridView view;
};


// Partie en cours


class GameScreen : public Screen {
    public :
        explicit GameScreen(App& a)
            : Screen(a),
              org(*a.organism),
              stones(org.getStones())
        {
            population.push_back(countAlive(0));
            maxPopulation = population[0];
            view = GridView::fit({20, 68, 1240, 590}, org.getLength(), org.getWidth());
            buttons.push_back({{}, "", [this] { togglePlay(); }, Neon::Green});
            buttons.push_back({{}, ARROW_L + " PREC", [this] { stepBack(); }, Neon::Cyan});
            buttons.push_back({{}, "SUIV " + ARROW_R, [this] { stepManually(); }, Neon::Cyan});
            buttons.push_back({{}, "VITESSE -", [this] { changeSpeed(-1); }, Neon::Yellow});
            buttons.push_back({{}, "VITESSE +", [this] { changeSpeed(1); }, Neon::Yellow});
            buttons.push_back({{}, "[R] REJOUER", [this] { replay(); }, Neon::Magenta});
            buttons.push_back({{}, "[ECHAP] MENU", [this] { leave(); }, Neon::Magenta});
        }

        void handleEvent(const sf::Event& e) override
        {
            for (const Button& b : buttons)
            {
                if (b.click(e, app.mouse))
                {
                    return;
                }
            }
            if (e.type != sf::Event::KeyPressed)
            {
                return;
            }
            switch (e.key.code)
            {
                case sf::Keyboard::Space:    togglePlay(); break;
                case sf::Keyboard::Right:    stepManually(); break;
                case sf::Keyboard::Left:     stepBack(); break;
                case sf::Keyboard::Up:
                case sf::Keyboard::Add:
                case sf::Keyboard::Equal:    changeSpeed(1); break;
                case sf::Keyboard::Down:
                case sf::Keyboard::Subtract:
                case sf::Keyboard::Hyphen:   changeSpeed(-1); break;
                case sf::Keyboard::R:        replay(); break;
                case sf::Keyboard::Escape:   leave(); break;
                case sf::Keyboard::Enter:
                    if (!endReason.empty())
                    {
                        leave();
                    }
                    break;
                default: break;
            }
        }

        void update(float dt) override
        {
            buttons[0].label = playing ? "[ESPACE] PAUSE" : "[ESPACE] LECTURE";
            layoutRow(buttons, 668, 40);

            if (intro > 0)
            {
                intro -= dt;
                if (intro <= 0)
                {
                    playing = true;
                    timer = 0;
                }
                return;
            }
            if (!playing)
            {
                return;
            }
            timer += dt * 1000.f;
            int delay = app.settings.delayMs();
            int steps = 0;
            while (playing && timer >= delay && steps < 4) // au plus 4 générations par image
            {
                timer -= delay;
                stepForward();
                steps++;
            }
            if (delay == 0)
            {
                timer = 0;
            }
        }

        void draw(sf::RenderTarget& t) override
        {
            drawHud(t);

            const std::vector<bool>& cur = org.getGrid(shownStep);
            const std::vector<bool>* prev = shownStep > 0 ? &org.getGrid(shownStep - 1) : nullptr;
            drawLife(t, view, [&](int k) {
                if (stones[k]) return Look::Stone;
                if (cur[k]) return (prev && !(*prev)[k]) ? Look::Born : Look::Alive;
                if (prev && (*prev)[k]) return Look::Dying;
                return Look::Empty;
            }, app.settings.tauric ? Neon::Cyan : Neon::Magenta);

            if (intro > 0)
            {
                bool go = intro < 0.5f;
                drawText(t, go ? "GO !" : "PRET ?", W / 2.f, 320, 12.f, go ? Neon::Green : Neon::Yellow, Align::Center,
                         true);
            }
            else if (!endReason.empty() && shownStep == org.getStep())
            {
                drawGameOver(t);
            }

            for (const Button& b : buttons)
            {
                b.draw(t, app.mouse);
            }
        }

    private :
        int countAlive(int s) const
        {
            const std::vector<bool>& g = org.getGrid(s);
            return (int)std::count(g.begin(), g.end(), true);
        }

        // Génération suivante : on rejoue l'historique si on regarde une ancienne étape, sinon on en calcule une nouvelle
        void stepForward()
        {
            if (shownStep < org.getStep())
            {
                shownStep++;
                return;
            }
            if (!endReason.empty())
            {
                playing = false;
                return;
            }
            org.nextstep();
            shownStep = org.getStep();
            population.push_back(countAlive(shownStep));
            maxPopulation = std::max(maxPopulation, population.back());
            if (org.alreadySeen())
            {
                finish(population.back() == 0 ? "EXTINCTION TOTALE" : "ORGANISME STABLE", true);
            }
            else if (app.settings.limitSteps && org.getStep() >= app.settings.maxSteps)
            {
                finish("LIMITE D'ETAPES ATTEINTE", false);
            }
        }

        void finish(const std::string& reason, bool stable)
        {
            endReason = reason;
            stableEnd = stable;
            playing = false;
            if (stable && org.getStep() > app.record)
            {
                app.record = org.getStep();
                app.saveRecord();
                newRecord = true;
                app.sfx.play(Sfx::Record);
            }
            else
            {
                app.sfx.play(Sfx::GameOver);
            }
        }

        void togglePlay()
        {
            if (intro > 0)
            {
                intro = 0;
                playing = true;
                return;
            }
            if (!endReason.empty() && shownStep == org.getStep())
            {
                return; // partie terminée : rien à relancer
            }
            playing = !playing;
            timer = 0;
            app.sfx.play(Sfx::Move);
        }

        void stepManually()
        {
            intro = 0;
            playing = false;
            stepForward();
        }

        void stepBack()
        {
            intro = 0;
            playing = false;
            if (shownStep > 0)
            {
                shownStep--;
            }
        }

        void changeSpeed(int d)
        {
            int& s = app.settings.speed;
            s = std::max(1, std::min(10, s + d));
            app.sfx.play(Sfx::Move);
        }

        // Recommence avec la grille de départ (génération 0)
        void replay()
        {
            const std::vector<bool>& start = org.getGrid(0);
            std::vector<int> cells(start.size());
            for (size_t k = 0; k < start.size(); k++)
            {
                cells[k] = stones[k] ? 2 : (start[k] ? 1 : 0);
            }
            const Settings& s = app.settings;
            auto o = std::make_unique<Organism>(org.getLength(), org.getWidth(), app.rules, s.stones);
            o->setTauric(s.tauric);
            o->setOutputDir(s.savePath());
            o->init_from_cells(cells);
            app.sfx.play(Sfx::Start);
            app.startGame(std::move(o));
        }

        void leave()
        {
            app.sfx.play(Sfx::Back);
            app.goTo(ScreenId::Options);
        }

        void drawHud(sf::RenderTarget& t) const
        {
            neonBox(t, {20, 8, 1240, 52}, Neon::Magenta, Neon::Panel);
            auto stat = [&](float x, const std::string& label, const std::string& value, sf::Color c) {
                drawText(t, label, x, 14, 2.f, Neon::Dim);
                drawText(t, value, x, 32, 3.f, c, Align::Left, true);
            };
            stat(40, "GENERATION", pad(shownStep, 5), Neon::Cyan);
            stat(230, "POPULATION", pad(population[shownStep], 6), Neon::Green);
            stat(420, "POP. MAX", pad(maxPopulation, 6), Neon::Yellow);
            stat(610, "VITESSE", pad(app.settings.speed, 2), Neon::Magenta);

            std::string status;
            sf::Color statusColor = Neon::Green;
            if (!endReason.empty()) { status = stableEnd ? "STABLE" : "FIN"; statusColor = Neon::Red; }
            else if (playing) { status = "EN VIE"; }
            else if (intro <= 0) { status = app.blink(0.8f) ? "PAUSE" : ""; statusColor = Neon::Yellow; }
            stat(740, app.settings.tauric ? "MONDE TORIQUE" : "BORDS FERMES", status, statusColor);

            // Courbe de la population (les 180 dernières générations)
            sf::FloatRect box(930, 14, 150, 40);
            fillRect(t, box, sf::Color(3, 3, 12));
            int first = std::max(0, shownStep - 179);
            int top = 1;
            for (int s = first; s <= shownStep; s++) top = std::max(top, population[s]);
            sf::VertexArray curve(sf::LineStrip);
            for (int s = first; s <= shownStep; s++)
            {
                float x = box.left + (s - first) * box.width / 180.f;
                float y = box.top + box.height - population[s] * (box.height - 4) / top - 2;
                curve.append(sf::Vertex({x, y}, Neon::Green));
            }
            t.draw(curve);

            drawText(t, "RECORD", 1245, 14, 2.f, Neon::Dim, Align::Right);
            drawText(t, pad(std::max(app.record, 0), 5), 1245, 32, 3.f, Neon::Orange, Align::Right, true);
        }

        void drawGameOver(sf::RenderTarget& t) const
        {
            sf::FloatRect band(240, 220, 800, 280);
            neonBox(t, band, Neon::Red, sf::Color(10, 0, 10, 225));
            bool show = app.blink(1.0f) || newRecord;
            if (stableEnd)
            {
                if (show) drawText(t, "GAME OVER", W / 2.f, 248, 10.f, Neon::Red, Align::Center, true);
            }
            else
            {
                drawText(t, "TEMPS ECOULE", W / 2.f, 248, 9.f, Neon::Cyan, Align::Center, true);
            }
            drawText(t, endReason, W / 2.f, 340, 3.5f, Neon::Yellow, Align::Center);
            drawText(t, "DUREE DE VIE : " + std::to_string(org.getStep()) + " GENERATIONS", W / 2.f, 382, 3.f,
                     Neon::White, Align::Center);
            if (newRecord && app.blink(0.4f))
            {
                drawText(t, "*** NOUVEAU RECORD ! ***", W / 2.f, 420, 3.5f, Neon::Magenta, Align::Center, true);
            }
            drawText(t, "ENTREE MENU    R REJOUER    " + ARROW_L + " REVOIR", W / 2.f, 465, 2.f, Neon::Dim, Align::Center);
        }

        Organism& org;
        std::vector<bool> stones;     // les pierres ne changent jamais : lues une seule fois
        std::vector<int> population;  // population[s] = cellules vivantes à la génération s
        int maxPopulation = 0;
        int shownStep = 0;            // génération affichée (peut être une ancienne)
        bool playing = false;
        float intro = 1.6f;           // "PRET ? ... GO !" avant le départ
        float timer = 0;              // millisecondes accumulées depuis la dernière génération
        std::string endReason;        // vide tant que la partie continue
        bool stableEnd = false;
        bool newRecord = false;
        GridView view;
        std::vector<Button> buttons;
};


// Méthodes de App


App::App()
{
    std::ifstream in("record.txt");
    in >> record;

    // Effet CRT : une ligne sombre toutes les 3 lignes de pixels
    sf::Image lines;
    lines.create(1, 3, sf::Color::Transparent);
    lines.setPixel(0, 2, sf::Color(0, 0, 0, 85));
    scanTexture.loadFromImage(lines);
    scanTexture.setRepeated(true);

    // Icône : un planeur vert
    icon.create(32, 32, sf::Color(6, 6, 20));
    const int glider[3][3] = {{0, 1, 0}, {0, 0, 1}, {1, 1, 1}};
    for (int r = 0; r < 3; r++)
    {
        for (int c = 0; c < 3; c++)
        {
            if (!glider[r][c]) continue;
            for (int y = 0; y < 8; y++)
                for (int x = 0; x < 8; x++)
                    icon.setPixel(4 + c * 8 + x, 4 + r * 8 + y, Neon::Green);
        }
    }

    createWindow();
    goTo(ScreenId::Title);
}

void App::createWindow()
{
    sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    const char* title = "Jeu de la vie - Arcade";
    if (fullscreen)
    {
        window.create(desktop, title, sf::Style::Fullscreen);
    }
    else
    {
        unsigned w = (unsigned)std::min(desktop.width * 0.85f, desktop.height * 0.85f * 16.f / 9.f);
        unsigned h = w * 9 / 16;
        window.create(sf::VideoMode(w, h), title, sf::Style::Default);
        window.setPosition({(int)(desktop.width - w) / 2, (int)(desktop.height - h) / 2});
    }
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(true);
    window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());
    updateViews();
}

// Vue 1280 x 720 agrandie au maximum dans la fenêtre, en gardant les proportions (bandes noires autour)
void App::updateViews()
{
    sf::Vector2u size = window.getSize();
    gameView = sf::View(sf::FloatRect(0, 0, W, H));
    float windowRatio = size.x / (float)size.y;
    float gameRatio = W / H;
    if (windowRatio > gameRatio)
    {
        float w = gameRatio / windowRatio;
        gameView.setViewport({(1 - w) / 2, 0, w, 1});
    }
    else
    {
        float h = windowRatio / gameRatio;
        gameView.setViewport({0, (1 - h) / 2, 1, h});
    }
    pixelView = sf::View(sf::FloatRect(0, 0, (float)size.x, (float)size.y));
}

void App::switchScreen()
{
    switchRequested = false;
    current.reset(); // l'ancien écran disparaît avant l'ancien organisme
    if (pendingOrganism)
    {
        organism = std::move(pendingOrganism);
    }
    switch (nextScreen)
    {
        case ScreenId::Title:   current = std::make_unique<TitleScreen>(*this); break;
        case ScreenId::Help:    current = std::make_unique<HelpScreen>(*this); break;
        case ScreenId::Options: current = std::make_unique<OptionsScreen>(*this); break;
        case ScreenId::Draw:    current = std::make_unique<DrawScreen>(*this); break;
        case ScreenId::Game:    current = std::make_unique<GameScreen>(*this); break;
    }
}

// Lignes de balayage et coins assombris, comme un vieil écran cathodique
void App::drawCrt()
{
    sf::IntRect vp = window.getViewport(gameView);
    window.setView(pixelView);

    sf::Sprite lines(scanTexture, sf::IntRect(0, 0, vp.width, vp.height));
    lines.setPosition((float)vp.left, (float)vp.top);
    window.draw(lines);

    float x0 = (float)vp.left, y0 = (float)vp.top, x1 = x0 + vp.width, y1 = y0 + vp.height;
    float b = vp.height * 0.12f;
    sf::Color dark(0, 0, 0, 140), clear(0, 0, 0, 0);
    sf::VertexArray v(sf::Quads);
    auto quad = [&](sf::Vector2f a, sf::Vector2f bb, sf::Vector2f c, sf::Vector2f d, sf::Color ca, sf::Color cb) {
        v.append(sf::Vertex(a, ca)); v.append(sf::Vertex(bb, ca)); v.append(sf::Vertex(c, cb)); v.append(sf::Vertex(d, cb));
    };
    quad({x0, y0}, {x1, y0}, {x1, y0 + b}, {x0, y0 + b}, dark, clear); // haut
    quad({x0, y1}, {x1, y1}, {x1, y1 - b}, {x0, y1 - b}, dark, clear); // bas
    quad({x0, y0}, {x0, y1}, {x0 + b, y1}, {x0 + b, y0}, dark, clear); // gauche
    quad({x1, y0}, {x1, y1}, {x1 - b, y1}, {x1 - b, y0}, dark, clear); // droite
    window.draw(v);
}

// Boucle principale : changements demandés, événements, mise à jour, dessin
void App::run()
{
    sf::Clock clock;
    while (window.isOpen())
    {
        float dt = std::min(clock.restart().asSeconds(), 0.1f);
        time += dt;

        if (fullscreenRequested)
        {
            fullscreenRequested = false;
            fullscreen = !fullscreen;
            createWindow();
        }
        if (switchRequested)
        {
            switchScreen();
        }

        sf::Event e;
        while (window.pollEvent(e))
        {
            if (e.type == sf::Event::Closed)
            {
                window.close();
                break;
            }
            if (e.type == sf::Event::Resized)
            {
                updateViews();
                continue;
            }
            if (e.type == sf::Event::MouseMoved)
            {
                mouse = window.mapPixelToCoords({e.mouseMove.x, e.mouseMove.y}, gameView);
            }
            else if (e.type == sf::Event::MouseButtonPressed || e.type == sf::Event::MouseButtonReleased)
            {
                mouse = window.mapPixelToCoords({e.mouseButton.x, e.mouseButton.y}, gameView);
            }
            else if (e.type == sf::Event::MouseWheelScrolled)
            {
                mouse = window.mapPixelToCoords({e.mouseWheelScroll.x, e.mouseWheelScroll.y}, gameView);
            }
            else if (e.type == sf::Event::KeyPressed)
            {
                if (e.key.code == sf::Keyboard::F11)
                {
                    fullscreenRequested = true;
                    continue;
                }
                if (e.key.code == sf::Keyboard::F2)
                {
                    crt = !crt;
                    continue;
                }
                if (e.key.code == sf::Keyboard::M && !current->capturesText())
                {
                    sfx.muted = !sfx.muted;
                    continue;
                }
            }
            current->handleEvent(e);
        }
        if (!window.isOpen())
        {
            break;
        }

        if (current->showsBackground())
        {
            background.update(dt);
        }
        current->update(dt);

        window.clear(sf::Color::Black);
        window.setView(gameView);
        fillRect(window, {0, 0, W, H}, Neon::Bg);
        if (current->showsBackground())
        {
            background.draw(window);
        }
        current->draw(window);
        if (sfx.muted)
        {
            drawText(window, "SON COUPE (M)", W - 6, H - 10, 1.2f, Neon::Dim, Align::Right);
        }
        if (crt)
        {
            drawCrt();
        }
        window.display();
    }
}


int main()
{
    std::srand((unsigned)std::time(nullptr));
    App app;
    app.run();
    return 0;
}
