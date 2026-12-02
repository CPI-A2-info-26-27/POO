#ifndef GAMEBOY_HOME_CPP
#define GAMEBOY_HOME_CPP

#include <cmath>
#include <memory>
#include <string>
#include "home.cpp"

// accueil Game Boy : on choisit une cartouche et on l'insere
class GameBoyHome : public HomeMenu {
private:
    enum class Phase { Shelf, Insert, Boot, Playing, Eject };
    Phase phase = Phase::Shelf;
    float time = 0;
    float clock = 0;
    int selected = 0;
    int inserted = -1;

    std::unique_ptr<sf::RenderTexture> fronts[GAME_COUNT];
    std::unique_ptr<sf::RenderTexture> back;
    sf::RenderTexture shell;
    std::string message;

    const float CART_W = 300, CART_H = 345;
    const sf::Vector2f SLOT{260, -95 + 345 / 2.f};
    const sf::Vector2f ABOVE{260, 10 - 345 / 2.f};
    const float SHELF_SCALE = 0.72f;

    const sf::FloatRect WIDE{-40, -330, 1250, 1150};
    const sf::FloatRect CLOSE{-30, -130, 580, 940};

    const float LIFT_END = 0.35f, FLY_END = 1.15f, SLIDE_END = 1.45f;
    const float SWITCH_START = 1.6f, POWER_ON = 1.8f, CAMERA_START = 1.3f, CAMERA_END = 2.1f;
    const float INSERT_END = 2.2f;
    const float BOOT_END = 2.6f;
    const float EJECT_END = 1.5f;

    const sf::Color plastic{190, 190, 186};
    const sf::Color plasticDark{160, 160, 156};
    const sf::Color screenOff{118, 128, 88};
    const sf::Color screenOn{155, 188, 15};
    const sf::Color green3{48, 98, 48}, green4{15, 56, 15};

    // change d'etape de l'animation et remet le chrono a 0
    void setPhase(Phase p) {
        phase = p;
        time = 0;
    }

    // position de la cartouche k sur l'etagere
    sf::Vector2f shelfPos(int k) const {
        return {755.f + (k % 2) * 265, 150.f + (k / 2) * 300};
    }

    // forme d'une cartouche (coin coupe en haut a droite)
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

    // dessine une fois pour toutes l'avant et l'arriere des cartouches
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
            for (int i = 0; i < 5; i++)
                ui::fill(t, {30, 12.f + i * 7, CART_W - 90, 3}, plasticDark);
            ui::fill(t, {22, 54, CART_W - 44, 244}, plasticDark);
            ui::fill(t, {28, 60, CART_W - 56, 232}, sf::Color(245, 245, 240));
            drawGameArt(t, {50, 66, 200, 170}, k);
            ui::fill(t, {28, 240, CART_W - 56, 52}, sf::Color(40, 44, 70));
            ui::text(t, gameList()[k].title, {CART_W / 2, 250}, 24, sf::Color::White, ui::Align::Center);
            sf::ConvexShape arrow(3);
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
        for (int i = 0; i < 8; i++)
            ui::fill(*back, {40.f + i * 28, CART_H - 22, 16, 22}, sf::Color(200, 170, 80));
        back->display();
    }

    // dessine une cartouche (flip < 0 = on voit l'arriere)
    void drawCartridge(sf::RenderTarget& t, int game, sf::Vector2f center, float scale, float flip,
                       float angle, bool shadow) const {
        const sf::Texture& tex = flip >= 0 ? fronts[game]->getTexture() : back->getTexture();
        sf::Sprite s(tex);
        s.setOrigin(CART_W / 2, CART_H / 2);
        s.setPosition(center);
        s.setScale(scale * std::max(0.02f, std::abs(flip)), scale);
        s.setRotation(angle);
        if (shadow) {
            sf::Sprite sh = s;
            sh.setColor(sf::Color(0, 0, 0, 90));
            sh.move(10 * scale, 16 * scale);
            t.draw(sh);
        }
        float light = 0.75f + 0.25f * std::abs(flip);
        s.setColor(sf::Color((sf::Uint8)(255 * light), (sf::Uint8)(255 * light), (sf::Uint8)(255 * light)));
        t.draw(s);
    }

    // position de la cartouche pendant l'animation (k va de 0 a 1)
    void cartridgeAt(float k, int game, sf::Vector2f& pos, float& scale, float& flip, float& angle) const {
        sf::Vector2f home = shelfPos(game);
        const float PI = 3.14159265f;
        if (k < LIFT_END) {
            float a = ui::easeOut(k / LIFT_END);
            pos = home + sf::Vector2f(0, -25 * a);
            scale = SHELF_SCALE + 0.07f * a;
            flip = 1;
            angle = -4 * a;
        }
        else if (k < FLY_END) {
            float a = ui::easeOut((k - LIFT_END) / (FLY_END - LIFT_END));
            sf::Vector2f from = home + sf::Vector2f(0, -25);
            pos = from + (ABOVE - from) * a + sf::Vector2f(0, -120 * std::sin(PI * a));
            scale = SHELF_SCALE + 0.07f + (1 - SHELF_SCALE - 0.07f) * a;
            flip = std::cos(PI * a);
            angle = -4 * (1 - a) + 10 * std::sin(PI * a);
        }
        else {
            float a = std::min(1.f, (k - FLY_END) / (SLIDE_END - FLY_END));
            a = a * a;
            pos = ABOVE + (SLOT - ABOVE) * a;
            scale = 1;
            flip = -1;
            angle = 0;
        }
    }

    // temps de l'animation d'insertion qui correspond au moment de l'ejection (on la joue a l'envers)
    float ejectToInsertTime() const {
        float k = time / EJECT_END;
        return SLIDE_END * (1 - k);
    }

    // position de l'interrupteur on/off (0 = eteint, 1 = allume)
    float switchPosition() const {
        if (phase == Phase::Insert)
            return ui::easeOut((time - SWITCH_START) / 0.2f);
        if (phase == Phase::Eject)
            return 1 - ui::easeOut(time / 0.15f);
        return (phase == Phase::Boot || phase == Phase::Playing) ? 1.f : 0.f;
    }

    // true si la console est allumee
    bool powered() const {
        return (phase == Phase::Insert && time >= POWER_ON) || phase == Phase::Boot || phase == Phase::Playing;
    }

    // petite secousse quand la cartouche arrive au fond
    sf::Vector2f shakeOffset() const {
        if (phase != Phase::Insert || time < SLIDE_END || time > SLIDE_END + 0.18f)
            return {0, 0};
        float k = (time - SLIDE_END) / 0.18f;
        return {0, 5 * (1 - k) * std::sin(k * 30)};
    }

    // dessine la coque de la Game Boy avec l'ecran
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
        if (!powered())
            shell.draw(ui::circle({74, 200}, 6, sf::Color(70, 25, 30)));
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

    // etincelles quand la cartouche est inseree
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

    // dessine l'etagere avec les cartouches
    void drawShelf(sf::RenderTarget& t) const {
        t.draw(ui::roundRect({600, -10, 570, 630}, 24, sf::Color(40, 40, 48)));
        ui::pixelText(t, "CHOISIS UNE CARTOUCHE", {885, -150}, 5, sf::Color(230, 230, 240));
        ui::pixelText(t, "FLECHES : CHOISIR    A : INSERER", {885, -85}, 2.5f, sf::Color(150, 150, 165));
        for (int k = 0; k < GAME_COUNT; k++) {
            bool moving = (phase != Phase::Shelf) && k == (phase == Phase::Insert ? selected : inserted);
            if (moving || k == inserted)
                continue;
            sf::Vector2f p = shelfPos(k);
            bool chosen = phase == Phase::Shelf && k == selected;
            float bob = chosen ? -8 - 4 * std::sin(clock * 4) : 0;
            if (chosen) {
                float w = CART_W * SHELF_SCALE / 2 + 12, h = CART_H * SHELF_SCALE / 2 + 12;
                sf::FloatRect r(p.x - w, p.y - h + bob, 2 * w, 2 * h);
                t.draw(ui::roundRect(r, 10, ui::withAlpha(sf::Color(250, 210, 60), 0.25f)));
            }
            drawCartridge(t, k, p + sf::Vector2f(0, bob), SHELF_SCALE, 1, 0, true);
        }
    }

public:
    // taille de l'image de l'ecran
    sf::Vector2u getDisplaySize() const override {
        return {320, 288};
    }

    // zone visible : on zoome sur la console quand la cartouche est inseree
    sf::FloatRect getCanvas(const Console&) const override {
        float k = 0;
        if (phase == Phase::Insert)
            k = ui::easeOut((time - CAMERA_START) / (CAMERA_END - CAMERA_START));
        else if (phase == Phase::Boot || phase == Phase::Playing)
            k = 1;
        else if (phase == Phase::Eject)
            k = 1 - ui::easeOut(time / (EJECT_END * 0.6f));
        return {WIDE.left + (CLOSE.left - WIDE.left) * k, WIDE.top + (CLOSE.top - WIDE.top) * k,
                WIDE.width + (CLOSE.width - WIDE.width) * k, WIDE.height + (CLOSE.height - WIDE.height) * k};
    }

    // true si le chrono vient de depasser mark pendant cette image
    bool crossed(float mark, float dt) const {
        return time - dt < mark && time >= mark;
    }

    // fait avancer les animations et dit quand lancer le jeu
    HomeAction update(float dt) override {
        time += dt;
        clock += dt;
        if (phase == Phase::Insert) {
            if (crossed(SLIDE_END, dt))
                playSound(Sfx::Clack);
            if (crossed(SWITCH_START, dt))
                playSound(Sfx::Click);
            if (crossed(POWER_ON, dt))
                playSound(Sfx::Chime);
        }
        if (phase == Phase::Eject && crossed(0.3f, dt))
            playSound(Sfx::Click);
        if (phase == Phase::Insert && time > INSERT_END) {
            inserted = selected;
            if (selected == LIFE) {
                setPhase(Phase::Playing);
                return HomeAction::RestartLife;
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

    // fleches pour choisir une cartouche, A pour l'inserer, B pour l'ejecter
    HomeAction onButton(Button b) override {
        if (phase == Phase::Playing && inserted != LIFE && (b == Button::B || b == Button::Select)) {
            setPhase(Phase::Eject);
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

    // clic sur une cartouche de l'etagere
    HomeAction onCanvasClick(sf::Vector2f p) override {
        if (phase != Phase::Shelf)
            return HomeAction::None;
        for (int k = 0; k < GAME_COUNT; k++) {
            sf::Vector2f d = p - shelfPos(k);
            if (std::abs(d.x) < CART_W * SHELF_SCALE / 2 && std::abs(d.y) < CART_H * SHELF_SCALE / 2) {
                if (k == selected)
                    setPhase(Phase::Insert);
                else
                    playSound(Sfx::Tick);
                selected = k;
            }
        }
        return HomeAction::None;
    }

    // dessine l'ecran (eteint, logo ou message)
    void drawScreen(sf::RenderTarget& t) override {
        if (!powered()) {
            ui::fill(t, {0, 0, 320, 288}, screenOff);
            return;
        }
        ui::fill(t, {0, 0, 320, 288}, screenOn);
        if (phase == Phase::Boot && inserted >= 0) {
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

    // dessine l'etagere, la cartouche qui bouge et la console
    void drawConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& blank,
                     const sf::Texture& top, const sf::Texture*) override {
        makeTextures();
        drawShelf(t);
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

    // dessine la console pendant qu'un jeu tourne
    void drawGameConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& screen,
                         const sf::Texture&) override {
        makeTextures();
        if (inserted >= 0)
            drawCartridge(t, inserted, SLOT, 1, -1, 0, false);
        drawShell(t, c, screen, false, screen);
    }

    // retour a l'accueil : on ejecte la cartouche
    void returnHome(int) override {
        if (inserted >= 0) {
            playSound(Sfx::Click);
            setPhase(Phase::Eject);
        }
    }

    // le jeu externe s'est ferme : on revient a l'accueil
    void otherGameClosed() override {
        returnHome(0);
    }

    // message affiche sur l'ecran
    void showMessage(const std::string&, bool error) override {
        playSound(error ? Sfx::Error : Sfx::Select);
        message = error ? "NON INSTALLE" : "JEU LANCE !";
    }

    // jeu selectionne
    int getSelectedGame() const override {
        return selected;
    }
};

#endif
