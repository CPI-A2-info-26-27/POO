#ifndef GAMEBOY_HOME_CPP
#define GAMEBOY_HOME_CPP

#include <cmath>
#include <memory>
#include <string>
#include "home.cpp"

// L'"accueil" de la Game Boy. Une vraie Game Boy n'a pas de menu :
// on choisit une cartouche, on l'enfonce dans la fente du haut, puis on allume.
//   1. Shelf  : la Game Boy éteinte et les cartouches posées à côté.
//   2. Insert : la cartouche choisie se soulève, vole au-dessus de la console en se
//               retournant, glisse dans la fente ("clac" + secousse), l'interrupteur
//               passe sur ON, le voyant rouge s'allume et la caméra se rapproche.
//   3. Boot   : (autres jeux) le nom du jeu descend sur l'écran vert.
//   4. Eject  : (bouton HOME) on éteint, la cartouche ressort et retourne à sa place.
// Coordonnées : celles de la Game Boy de la V1 (520 x 790). Les cartouches sont posées
// à droite (x > 560) et la cartouche passe au-dessus (y < 0) : la caméra (getCanvas)
// s'élargit pour montrer tout ça.
class GameBoyHome : public HomeMenu {
private:
    enum class Phase { Shelf, Insert, Boot, Playing, Eject };
    Phase phase = Phase::Shelf;
    float time = 0;
    float clock = 0;
    int selected = 0;            // cartouche choisie sur l'étagère
    int inserted = -1;           // cartouche dans la console (-1 = aucune)

    // Images des cartouches (face avant = étiquette, face arrière = plastique strié)
    std::unique_ptr<sf::RenderTexture> fronts[GAME_COUNT];
    std::unique_ptr<sf::RenderTexture> back;
    sf::RenderTexture shell;     // image de la console (pour la secousse)
    std::string message;         // affiché sur l'écran quand un autre jeu est lancé

    // Taille d'une cartouche en vrai (à l'échelle de la console dessinée)
    const float CART_W = 300, CART_H = 345;
    // Centre de la cartouche une fois enfoncée : elle dépasse de 115 pixels au-dessus de la console
    const sf::Vector2f SLOT{260, -95 + 345 / 2.f};
    // Juste au-dessus de la fente, avant de glisser dedans
    const sf::Vector2f ABOVE{260, 10 - 345 / 2.f};
    const float SHELF_SCALE = 0.72f;

    // Les deux cadrages de la caméra : l'étagère (large) et la console avec sa cartouche
    const sf::FloatRect WIDE{-40, -330, 1250, 1150};
    const sf::FloatRect CLOSE{-30, -130, 580, 940};

    // Les étapes de l'insertion (secondes depuis le début)
    const float LIFT_END = 0.35f, FLY_END = 1.15f, SLIDE_END = 1.45f;
    const float SWITCH_START = 1.6f, POWER_ON = 1.8f, CAMERA_START = 1.3f, CAMERA_END = 2.1f;
    const float INSERT_END = 2.2f;
    const float BOOT_END = 2.6f;          // défilement du nom pour les autres jeux
    const float EJECT_END = 1.5f;

    // Couleurs
    const sf::Color plastic{190, 190, 186};
    const sf::Color plasticDark{160, 160, 156};
    const sf::Color screenOff{118, 128, 88};      // écran éteint : vert-gris terne
    const sf::Color screenOn{155, 188, 15};       // les 4 verts de la V1
    const sf::Color green3{48, 98, 48}, green4{15, 56, 15};

    void setPhase(Phase p) {
        phase = p;
        time = 0;
    }

    // Place de la cartouche k sur l'étagère (2 x 2)
    sf::Vector2f shelfPos(int k) const {
        return {755.f + (k % 2) * 265, 150.f + (k / 2) * 300};
    }

    // ----- Fabrication des images des cartouches (une seule fois) -----

    // Contour d'une cartouche : un rectangle avec le coin haut droit coupé en biais.
    sf::ConvexShape cartShape(sf::Color color) const {
        sf::ConvexShape s(5);
        s.setPoint(0, {6, 0});
        s.setPoint(1, {CART_W - 34, 0});
        s.setPoint(2, {CART_W, 34});
        s.setPoint(3, {CART_W, CART_H});
        s.setPoint(4, {0, CART_H});
        s.setFillColor(color);
        return s;
    }

    void makeTextures() {
        if (back)
            return;
        for (int k = 0; k < GAME_COUNT; k++) {
            fronts[k] = std::make_unique<sf::RenderTexture>();
            sf::RenderTexture& t = *fronts[k];
            t.create((unsigned)CART_W, (unsigned)CART_H);
            t.setSmooth(true);
            t.clear(sf::Color::Transparent);
            t.draw(cartShape(plastic));
            for (int i = 0; i < 5; i++)                                  // stries de prise en main
                ui::fill(t, {30, 12.f + i * 7, CART_W - 90, 3}, plasticDark);
            ui::fill(t, {22, 54, CART_W - 44, 244}, plasticDark);        // creux de l'étiquette
            ui::fill(t, {28, 60, CART_W - 56, 232}, sf::Color(245, 245, 240));
            drawGameArt(t, {50, 66, 200, 170}, k);
            ui::fill(t, {28, 240, CART_W - 56, 52}, sf::Color(40, 44, 70));
            ui::text(t, gameList()[k].title, {CART_W / 2, 250}, 24, sf::Color::White, ui::Align::Center);
            sf::ConvexShape arrow(3);                                    // flèche "insérer"
            arrow.setPoint(0, {CART_W / 2 - 14, 312});
            arrow.setPoint(1, {CART_W / 2 + 14, 312});
            arrow.setPoint(2, {CART_W / 2, 330});
            arrow.setFillColor(plasticDark);
            t.draw(arrow);
            t.display();
        }
        back = std::make_unique<sf::RenderTexture>();
        back->create((unsigned)CART_W, (unsigned)CART_H);
        back->setSmooth(true);
        back->clear(sf::Color::Transparent);
        back->draw(cartShape(sf::Color(178, 178, 174)));
        for (int i = 0; i < 9; i++)
            ui::fill(*back, {20, 14.f + i * 9, CART_W - 40, 4}, plasticDark);
        ui::pixelText(*back, "CONWAY BOY", {CART_W / 2, 150}, 3, plasticDark);
        for (int i = 0; i < 8; i++)                                      // contacts dorés en bas
            ui::fill(*back, {40.f + i * 28, CART_H - 22, 16, 22}, sf::Color(200, 170, 80));
        back->display();
    }

    // Dessine une cartouche : centre, taille, retournement (1 = étiquette, -1 = dos), rotation.
    void drawCartridge(sf::RenderTarget& t, int game, sf::Vector2f center, float scale, float flip,
                       float angle, bool shadow) const {
        const sf::Texture& tex = flip >= 0 ? fronts[game]->getTexture() : back->getTexture();
        sf::Sprite s(tex);
        s.setOrigin(CART_W / 2, CART_H / 2);
        s.setPosition(center);
        s.setScale(scale * std::max(0.02f, std::abs(flip)), scale);
        s.setRotation(angle);
        if (shadow) {                                       // ombre portée sur l'étagère
            sf::Sprite sh = s;
            sh.setColor(sf::Color(0, 0, 0, 90));
            sh.move(10 * scale, 16 * scale);
            t.draw(sh);
        }
        float light = 0.75f + 0.25f * std::abs(flip);       // un peu plus sombre de profil
        s.setColor(sf::Color((sf::Uint8)(255 * light), (sf::Uint8)(255 * light), (sf::Uint8)(255 * light)));
        t.draw(s);
    }

    // Position de la cartouche pendant l'insertion (ou l'éjection, en sens inverse).
    // k = temps de l'animation d'insertion.
    void cartridgeAt(float k, int game, sf::Vector2f& pos, float& scale, float& flip, float& angle) const {
        sf::Vector2f home = shelfPos(game);
        const float PI = 3.14159265f;
        if (k < LIFT_END) {                                 // elle se soulève
            float a = ui::easeOut(k / LIFT_END);
            pos = home + sf::Vector2f(0, -25 * a);
            scale = SHELF_SCALE + 0.07f * a;
            flip = 1;
            angle = -4 * a;
        }
        else if (k < FLY_END) {                             // elle vole en se retournant
            float a = ui::easeOut((k - LIFT_END) / (FLY_END - LIFT_END));
            sf::Vector2f from = home + sf::Vector2f(0, -25);
            pos = from + (ABOVE - from) * a + sf::Vector2f(0, -120 * std::sin(PI * a));   // en arc
            scale = SHELF_SCALE + 0.07f + (1 - SHELF_SCALE - 0.07f) * a;
            flip = std::cos(PI * a);
            angle = -4 * (1 - a) + 10 * std::sin(PI * a);
        }
        else {                                              // elle glisse dans la fente
            float a = std::min(1.f, (k - FLY_END) / (SLIDE_END - FLY_END));
            a = a * a;                                      // de plus en plus vite
            pos = ABOVE + (SLOT - ABOVE) * a;
            scale = 1;
            flip = -1;
            angle = 0;
        }
    }

    // Temps "d'insertion" équivalent pendant l'éjection (le film passé à l'envers).
    float ejectToInsertTime() const {
        float k = time / EJECT_END;
        return SLIDE_END * (1 - k);
    }

    // État de la console à afficher : interrupteur (0 = OFF, 1 = ON) et écran allumé ou non.
    float switchPosition() const {
        if (phase == Phase::Insert)
            return ui::easeOut((time - SWITCH_START) / 0.2f);
        if (phase == Phase::Eject)
            return 1 - ui::easeOut(time / 0.15f);
        return (phase == Phase::Boot || phase == Phase::Playing) ? 1.f : 0.f;
    }

    bool powered() const {
        return (phase == Phase::Insert && time >= POWER_ON) || phase == Phase::Boot || phase == Phase::Playing;
    }

    // Secousse au moment du "clac".
    sf::Vector2f shakeOffset() const {
        if (phase != Phase::Insert || time < SLIDE_END || time > SLIDE_END + 0.18f)
            return {0, 0};
        float k = (time - SLIDE_END) / 0.18f;
        return {0, 5 * (1 - k) * std::sin(k * 30)};
    }

    // Dessine la console (avec ses écrans) décalée, plus l'interrupteur et le voyant.
    void drawShell(sf::RenderTarget& t, const Console& c, const sf::Texture& screen, bool hdScreen,
                   const sf::Texture& blank) {
        sf::Vector2f size = c.getSize();
        if (shell.getSize().x != (unsigned)size.x)
            shell.create((unsigned)size.x, (unsigned)size.y);
        shell.clear(sf::Color::Transparent);
        if (hdScreen) {
            c.draw(shell, blank, blank);
            pasteScreen(shell, screen, c.getScreenArea());
        }
        else
            c.draw(shell, screen, screen);
        // Voyant éteint : on le recouvre d'un rouge très sombre
        if (!powered())
            shell.draw(ui::circle({74, 200}, 6, sf::Color(70, 25, 30)));
        // Le bouton de l'interrupteur, sur la tranche du haut (de OFF à ON)
        float x = 48 + 92 * switchPosition();
        shell.draw(ui::roundRect({x, 24, 30, 14}, 4, sf::Color(120, 120, 116)));
        ui::fill(shell, {x + 8, 27, 2, 8}, sf::Color(90, 90, 88));
        ui::fill(shell, {x + 14, 27, 2, 8}, sf::Color(90, 90, 88));
        ui::fill(shell, {x + 20, 27, 2, 8}, sf::Color(90, 90, 88));
        shell.display();
        sf::Sprite s(shell.getTexture());
        s.setPosition(shakeOffset());
        t.draw(s);
    }

    // Petits éclats blancs au moment où la cartouche touche le fond.
    void drawSparks(sf::RenderTarget& t) const {
        float k = (time - SLIDE_END) / 0.3f;
        if (phase != Phase::Insert || k < 0 || k > 1)
            return;
        for (int i = 0; i < 8; i++) {
            float side = i < 4 ? -1.f : 1.f;
            float a = (i % 4) * 0.35f + 0.2f;
            sf::Vector2f dir(side * std::cos(a), -std::sin(a));
            sf::Vector2f p = sf::Vector2f(260 + side * 150, 20) + dir * (20 + 50 * k);
            t.draw(ui::circle(p, 4 * (1 - k), ui::withAlpha(sf::Color::White, 1 - k)));
        }
    }

    // Titre et aide au-dessus de l'étagère (pixels, comme la coque de la console).
    void drawShelf(sf::RenderTarget& t) const {
        t.draw(ui::roundRect({600, -10, 570, 630}, 24, sf::Color(40, 40, 48)));
        ui::pixelText(t, "CHOISIS UNE CARTOUCHE", {885, -150}, 5, sf::Color(230, 230, 240));
        ui::pixelText(t, "FLECHES : CHOISIR    A : INSERER", {885, -85}, 2.5f, sf::Color(150, 150, 165));
        for (int k = 0; k < GAME_COUNT; k++) {
            bool moving = (phase != Phase::Shelf) && k == (phase == Phase::Insert ? selected : inserted);
            if (moving || k == inserted)
                continue;                                  // celle-ci est en l'air ou dans la console
            sf::Vector2f p = shelfPos(k);
            bool chosen = phase == Phase::Shelf && k == selected;
            float bob = chosen ? -8 - 4 * std::sin(clock * 4) : 0;   // la choisie "flotte"
            if (chosen) {
                float w = CART_W * SHELF_SCALE / 2 + 12, h = CART_H * SHELF_SCALE / 2 + 12;
                sf::FloatRect r(p.x - w, p.y - h + bob, 2 * w, 2 * h);
                t.draw(ui::roundRect(r, 10, ui::withAlpha(sf::Color(250, 210, 60), 0.25f)));
            }
            drawCartridge(t, k, p + sf::Vector2f(0, bob), SHELF_SCALE, 1, 0, true);
        }
    }

public:
    sf::Vector2u getDisplaySize() const override {
        return {320, 288};                    // 160 x 144 agrandi 2 fois
    }

    sf::FloatRect getCanvas(const Console&) const override {
        float k = 0;                          // 0 = large, 1 = serré sur la console
        if (phase == Phase::Insert)
            k = ui::easeOut((time - CAMERA_START) / (CAMERA_END - CAMERA_START));
        else if (phase == Phase::Boot || phase == Phase::Playing)
            k = 1;
        else if (phase == Phase::Eject)
            k = 1 - ui::easeOut(time / (EJECT_END * 0.6f));
        // Mélange des deux cadrages
        return {WIDE.left + (CLOSE.left - WIDE.left) * k, WIDE.top + (CLOSE.top - WIDE.top) * k,
                WIDE.width + (CLOSE.width - WIDE.width) * k, WIDE.height + (CLOSE.height - WIDE.height) * k};
    }

    // true pendant la seule image où le temps passe le repère "mark" (pour jouer un son une fois).
    bool crossed(float mark, float dt) const {
        return time - dt < mark && time >= mark;
    }

    HomeAction update(float dt) override {
        time += dt;
        clock += dt;
        if (phase == Phase::Insert) {
            if (crossed(SLIDE_END, dt))
                playSound(Sfx::Clack);           // la cartouche touche le fond
            if (crossed(SWITCH_START, dt))
                playSound(Sfx::Click);           // l'interrupteur
            if (crossed(POWER_ON, dt))
                playSound(Sfx::Chime);           // petit air d'allumage
        }
        if (phase == Phase::Eject && crossed(0.3f, dt))
            playSound(Sfx::Click);               // la cartouche se décroche
        if (phase == Phase::Insert && time > INSERT_END) {
            inserted = selected;
            if (selected == LIFE) {
                setPhase(Phase::Playing);
                return HomeAction::RestartLife;   // cartouche neuve : le jeu repart de zéro,
                                                  // avec son propre logo qui descend
            }
            setPhase(Phase::Boot);
        }
        else if (phase == Phase::Boot && time > BOOT_END) {
            setPhase(Phase::Playing);
            return HomeAction::StartOther;
        }
        else if (phase == Phase::Eject && time > EJECT_END) {
            inserted = -1;
            setPhase(Phase::Shelf);
        }
        return HomeAction::None;
    }

    HomeAction onButton(Button b) override {
        if (phase == Phase::Playing && inserted != LIFE && (b == Button::B || b == Button::Select)) {
            setPhase(Phase::Eject);              // autre jeu lancé à part : B retire la cartouche
            return HomeAction::None;
        }
        if (phase != Phase::Shelf)
            return HomeAction::None;
        if (b == Button::Left || b == Button::Right || b == Button::Up || b == Button::Down)
            playSound(Sfx::Tick);
        if (b == Button::Left || b == Button::Right)
            selected = (selected % 2 == 0) ? selected + 1 : selected - 1;
        else if (b == Button::Up || b == Button::Down)
            selected = (selected + 2) % GAME_COUNT;
        else if (b == Button::A || b == Button::Start)
            setPhase(Phase::Insert);
        return HomeAction::None;
    }

    // Clic à la souris en dehors de la console : sur une cartouche de l'étagère.
    // (L'App appelle onScreenClick seulement pour l'écran : on utilise onCanvasClick.)
    HomeAction onCanvasClick(sf::Vector2f p) override {
        if (phase != Phase::Shelf)
            return HomeAction::None;
        for (int k = 0; k < GAME_COUNT; k++) {
            sf::Vector2f d = p - shelfPos(k);
            if (std::abs(d.x) < CART_W * SHELF_SCALE / 2 && std::abs(d.y) < CART_H * SHELF_SCALE / 2) {
                if (k == selected)
                    setPhase(Phase::Insert);     // 2e clic sur la même cartouche = l'insérer
                else
                    playSound(Sfx::Tick);
                selected = k;
            }
        }
        return HomeAction::None;
    }

    // L'écran de la Game Boy pendant l'accueil (160 x 144 agrandi 2 fois).
    void drawScreen(sf::RenderTarget& t) override {
        if (!powered()) {
            ui::fill(t, {0, 0, 320, 288}, screenOff);
            return;
        }
        ui::fill(t, {0, 0, 320, 288}, screenOn);
        if (phase == Phase::Boot && inserted >= 0) {
            // Le nom du jeu descend du haut de l'écran, comme le logo au démarrage
            float k = std::min(1.f, time / 1.6f);
            std::string name = gameList()[inserted].title;
            ui::pixelText(t, name, {160, -20 + k * 130}, name.size() > 10 ? 2.f : 3.f, green4);
            if (time > 1.8f)
                ui::pixelText(t, "CARTOUCHE PRETE", {160, 200}, 2, green3);
        }
        if (phase == Phase::Playing && inserted != LIFE && inserted >= 0) {
            ui::pixelText(t, gameList()[inserted].title, {160, 80}, 2, green4);
            ui::pixelText(t, message, {160, 130}, 2, green4);
            ui::pixelText(t, "B : RETIRER", {160, 220}, 2, green3);
        }
    }

    void drawConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& blank,
                     const sf::Texture& top, const sf::Texture*) override {
        makeTextures();
        drawShelf(t);
        // La cartouche passe DERRIÈRE la console quand elle glisse dans la fente :
        // on la dessine donc avant la console.
        int moving = phase == Phase::Insert ? selected : inserted;
        sf::Vector2f pos;
        float scale = 1, flip = 1, angle = 0;
        bool show = moving >= 0;
        if (phase == Phase::Insert)
            cartridgeAt(time, moving, pos, scale, flip, angle);
        else if (phase == Phase::Eject)
            cartridgeAt(ejectToInsertTime(), moving, pos, scale, flip, angle);
        else if (inserted >= 0) {
            pos = SLOT;
            flip = -1;
        }
        bool behind = phase != Phase::Insert || time > FLY_END;
        if (phase == Phase::Eject)
            behind = ejectToInsertTime() > FLY_END;
        if (show && behind)
            drawCartridge(t, moving, pos + shakeOffset(), scale, flip, angle, false);
        drawShell(t, c, top, true, blank);
        if (show && !behind)
            drawCartridge(t, moving, pos, scale, flip, angle, true);
        drawSparks(t);
    }

    // Pendant le jeu de la vie : la cartouche reste visible au-dessus de la console.
    void drawGameConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& screen,
                         const sf::Texture&) override {
        makeTextures();
        if (inserted >= 0)
            drawCartridge(t, inserted, SLOT, 1, -1, 0, false);
        drawShell(t, c, screen, false, screen);
    }

    // Bouton HOME (touche H) : on éteint et la cartouche ressort.
    void returnHome(int) override {
        if (inserted >= 0) {
            playSound(Sfx::Click);               // l'interrupteur repasse sur OFF
            setPhase(Phase::Eject);
        }
    }

    // V3 : le jeu affiché dans l'écran est fermé : la cartouche ressort.
    void otherGameClosed() override {
        returnHome(0);
    }

    // Le texte est écrit en majuscules sans accents (police pixel).
    void showMessage(const std::string&, bool error) override {
        playSound(error ? Sfx::Error : Sfx::Select);
        message = error ? "NON INSTALLE" : "JEU LANCE !";
    }

    int getSelectedGame() const override {
        return selected;
    }
};

#endif
