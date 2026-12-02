#ifndef CONSOLE_PICKER_CPP
#define CONSOLE_PICKER_CPP

#include <memory>
#include <vector>
#include "console.cpp"
#include "ds.cpp"
#include "gameboy.cpp"
#include "switch.cpp"

// "Fabrique" des consoles : la liste de toutes les consoles disponibles.
// Pour ajouter une console, on ajoute une ligne ici (et on augmente CONSOLE_COUNT).
const int CONSOLE_COUNT = 3;

std::unique_ptr<Console> makeConsole(int index) {
    switch (index) {
        case 1:  return std::make_unique<DS>();
        case 2:  return std::make_unique<Switch>();
        default: return std::make_unique<GameBoy>();
    }
}

// L'écran de choix affiché au lancement : toutes les consoles sont dessinées
// en petit, côte à côte. Flèches ou clic pour choisir, Entrée (ou A) pour valider.
class ConsolePicker {
private:
    std::vector<std::unique_ptr<Console>> consoles;
    // Une "photo" de chaque console, dessinée une seule fois au démarrage.
    std::vector<std::unique_ptr<sf::RenderTexture>> pictures;
    int selected = 0;

    // Case réservée à la console k (les consoles se partagent la largeur).
    sf::FloatRect slot(int k) const {
        float w = getSize().x / CONSOLE_COUNT;
        return {k * w + 20, 110, w - 40, getSize().y - 200};
    }

public:
    ConsolePicker() {
        for (int k = 0; k < CONSOLE_COUNT; k++) {
            consoles.push_back(makeConsole(k));
            const Console& c = *consoles[k];
            // Son écran affiche simplement son nom
            Screen s;
            s.configure(c.getResolution(), c.getPalette());
            s.clear(LIGHTEST);
            std::string name = "CONWAY " + c.getName();
            int size = PixelFont::textWidth(name) * 2 < s.width() - 8 ? 2 : 1;   // gros si ça tient
            s.drawTextCentered(s.height() / 2 - 6, name, DARKEST, size);
            // On dessine la vraie console (même code qu'en jeu) dans une image
            auto picture = std::make_unique<sf::RenderTexture>();
            picture->create((unsigned)c.getSize().x, (unsigned)c.getSize().y);
            picture->clear(sf::Color::Transparent);
            c.draw(*picture, s.getTexture(), s.getTexture());
            picture->display();
            picture->setSmooth(true);          // réduction plus jolie
            pictures.push_back(std::move(picture));
        }
    }

    sf::Vector2f getSize() const {
        return {1200, 800};
    }

    int getSelected() const {
        return selected;
    }

    // Gauche / droite : console précédente / suivante.
    void move(int delta) {
        selected = (selected + delta + CONSOLE_COUNT) % CONSOLE_COUNT;
    }

    // Renvoie true si le clic est sur une console (elle devient la console choisie).
    bool click(sf::Vector2f p) {
        for (int k = 0; k < CONSOLE_COUNT; k++)
            if (slot(k).contains(p)) {
                selected = k;
                return true;
            }
        return false;
    }

    void draw(sf::RenderTarget& t) const {
        const Console& any = *consoles[0];      // sert juste à écrire du texte
        any.drawLabel(t, "CHOISIS TA CONSOLE", {getSize().x / 2, 30}, 5.f, sf::Color(230, 230, 240));

        for (int k = 0; k < CONSOLE_COUNT; k++) {
            sf::FloatRect r = slot(k);
            // Cadre lumineux autour de la console choisie
            if (k == selected) {
                sf::RectangleShape frame({r.width, r.height});
                frame.setPosition(r.left, r.top);
                frame.setFillColor(sf::Color(255, 255, 255, 25));
                frame.setOutlineColor(sf::Color(250, 210, 60));
                frame.setOutlineThickness(4);
                t.draw(frame);
            }
            // La photo de la console, réduite pour tenir dans sa case
            const Console& c = *consoles[k];
            sf::Vector2f size = c.getSize();
            float scale = std::min((r.width - 20) / size.x, (r.height - 20) / size.y);
            sf::Sprite sprite(pictures[k]->getTexture());
            sprite.setScale(scale, scale);
            sprite.setPosition(r.left + (r.width - size.x * scale) / 2, r.top + (r.height - size.y * scale) / 2);
            t.draw(sprite);

            sf::Color nameColor = k == selected ? sf::Color(250, 210, 60) : sf::Color(160, 160, 175);
            any.drawLabel(t, c.getName(), {r.left + r.width / 2, r.top + r.height + 20}, 3.f, nameColor);
        }
        any.drawLabel(t, "FLECHES OU CLIC : CHOISIR    ENTREE : ALLUMER    P / F11 : PLEIN ECRAN    ECHAP : QUITTER",
                      {getSize().x / 2, getSize().y - 30}, 2.f, sf::Color(130, 130, 145));
    }
};

#endif
