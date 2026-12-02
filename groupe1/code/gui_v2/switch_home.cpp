#ifndef SWITCH_HOME_CPP
#define SWITCH_HOME_CPP

#include <cmath>
#include <string>
#include "home.cpp"

// accueil Switch : les Joy-Con se fixent, ecran verrouille puis menu des jeux
class SwitchHome : public HomeMenu {
private:
    enum class Phase { Attach, Lock, Unlock, Home, Launch, Sleep };
    Phase phase = Phase::Attach;
    float time = 0;
    float clock = 0;

    Button lockButton = Button::A;
    int lockCount = 0;

    int row = 0;
    int selectedTile = 0;
    int selectedIcon = 0;
    int running = -1;
    float fadeIn = 0;
    std::string toast;
    float toastTime = 0;

    sf::RenderTexture shell;
    sf::RenderTexture lockImage;
    float shake = 0;

    const sf::Color background{235, 235, 235};
    const sf::Color textDark{45, 45, 45};
    const sf::Color textGray{120, 120, 120};
    const sf::Color cyan{0, 195, 227};
    const sf::Color titleBlue{0, 150, 210};

    static const int ICON_COUNT = 6;
    const char* iconNames[ICON_COUNT] = {"Actualités", "Boutique", "Album", "Manettes", "Paramètres",
                                         "Mise en veille"};

    const float SLIDE = 0.7f;
    const float RIGHT_START = 0.8f;
    const float SCREEN_ON = 1.8f;
    const float UNLOCK = 0.45f;
    const float LAUNCH = 1.0f;

    bool triggerDown[4] = {false, false, false, false};
    static const int TOP_MARGIN = 40;

    // gachette -> numero (0 a 3)
    static int triggerIndex(Pad p) {
        return p == Pad::L ? 0 : p == Pad::ZL ? 1 : p == Pad::R ? 2 : 3;
    }

    // position de chaque gachette
    static sf::FloatRect triggerRect(int k) {
        switch (k) {
            case 0:  return {28, 2, 122, 26};
            case 1:  return {16, -28, 84, 36};
            case 2:  return {1170, 2, 122, 26};
            default: return {1220, -28, 84, 36};
        }
    }

    // dessine les gachettes au dessus des Joy-Con
    void drawTriggers(sf::RenderTarget& t, float leftY, float rightY) const {
        const char* names[4] = {"L", "ZL", "R", "ZR"};
        const int order[4] = {1, 0, 3, 2};
        for (int i : order) {
            sf::FloatRect r = triggerRect(i);
            r.top += (i < 2 ? leftY : rightY) + (triggerDown[i] ? 4 : 0);
            bool back = i == 1 || i == 3;
            sf::Color color = back ? sf::Color(52, 52, 58)
                                   : (i == 0 ? sf::Color(0, 170, 215) : sf::Color(235, 75, 75));
            if (triggerDown[i])
                color = sf::Color(color.r * 3 / 4, color.g * 3 / 4, color.b * 3 / 4);
            t.draw(ui::roundRect({r.left + 2, r.top + 3, r.width, r.height}, 10, sf::Color(0, 0, 0, 70)));
            t.draw(ui::roundRect(r, 10, color));
            ui::text(t, names[i], {r.left + r.width / 2, r.top + 3}, 16,
                     back ? sf::Color(190, 190, 200) : sf::Color::White, ui::Align::Center);
        }
    }

    // position de la vignette du jeu k
    sf::FloatRect tileRect(int k) const {
        return {110.f + k * 268, 170, 256, 256};
    }

    // position de la petite icone k en bas
    sf::Vector2f iconCenter(int k) const {
        return {640.f + (k - (ICON_COUNT - 1) / 2.f) * 100, 535};
    }

    // change d'etape de l'animation et remet le chrono a 0
    void setPhase(Phase p) {
        phase = p;
        time = 0;
    }

    // affiche un message en bas pendant 2 s
    void showToast(const std::string& message, bool error = true) {
        playSound(error ? Sfx::Error : Sfx::Select);
        toast = message;
        toastTime = 2.2f;
    }

    // lance le jeu selectionne
    HomeAction confirm() {
        if (row == 0) {
            playSound(Sfx::Launch);
            setPhase(Phase::Launch);
            return HomeAction::None;
        }
        if (selectedIcon == ICON_COUNT - 1) {
            playSound(Sfx::Click);
            setPhase(Phase::Sleep);
            return HomeAction::None;
        }
        showToast("Pas disponible dans cette démo");
        return HomeAction::None;
    }

    // heure, wifi et batterie en haut a droite
    void drawTopBar(sf::RenderTarget& t, sf::Color color) const {
        ui::text(t, ui::clockText(), {1112, 38}, 28, color, ui::Align::Right);
        ui::wifi(t, {1140, 66}, color);
        ui::battery(t, {1170, 47}, color);
    }

    // ecran verrouille
    void drawLock(sf::RenderTarget& t) const {
        sf::VertexArray bg(sf::Quads, 4);
        bg[0] = {{0, 0}, sf::Color(26, 30, 42)};
        bg[1] = {{1280, 0}, sf::Color(26, 30, 42)};
        bg[2] = {{1280, 720}, sf::Color(52, 58, 78)};
        bg[3] = {{0, 720}, sf::Color(52, 58, 78)};
        t.draw(bg);
        drawTopBar(t, sf::Color::White);
        ui::text(t, ui::clockText(), {90, 90}, 110, sf::Color::White);
        ui::text(t, ui::dateText(), {96, 230}, 32, sf::Color(200, 205, 220));
        ui::text(t, "Appuyez trois fois sur le même bouton", {640, 590}, 30, sf::Color::White, ui::Align::Center);
        for (int k = 0; k < 3; k++) {
            sf::Vector2f c(640.f + (k - 1) * 40, 660);
            sf::CircleShape ring = ui::circle(c, 11, k < lockCount ? sf::Color::White : sf::Color::Transparent);
            ring.setOutlineColor(sf::Color::White);
            ring.setOutlineThickness(2);
            t.draw(ring);
        }
    }

    // dessine le symbole de l'icone k
    void drawIconGlyph(sf::RenderTarget& t, int k, sf::Vector2f c) const {
        sf::Color gray(90, 90, 90);
        if (k == 0) {
            ui::fill(t, {c.x - 14, c.y - 16, 28, 32}, sf::Color(230, 60, 50));
            for (int i = 0; i < 4; i++)
                ui::fill(t, {c.x - 9, c.y - 10 + i * 7, 18, 3}, sf::Color::White);
        }
        else if (k == 1) {
            t.draw(ui::roundRect({c.x - 16, c.y - 8, 32, 26}, 4, sf::Color(245, 140, 30)));
            sf::CircleShape handle = ui::circle({c.x, c.y - 8}, 8, sf::Color::Transparent);
            handle.setOutlineColor(sf::Color(245, 140, 30));
            handle.setOutlineThickness(3);
            t.draw(handle);
        }
        else if (k == 2) {
            ui::fill(t, {c.x - 17, c.y - 13, 34, 26}, sf::Color(40, 130, 220));
            sf::ConvexShape m(3);
            m.setPoint(0, {c.x - 13, c.y + 10});
            m.setPoint(1, {c.x - 2, c.y - 4});
            m.setPoint(2, {c.x + 9, c.y + 10});
            m.setFillColor(sf::Color::White);
            t.draw(m);
            t.draw(ui::circle({c.x + 9, c.y - 5}, 4, sf::Color::White));
        }
        else if (k == 3) {
            t.draw(ui::roundRect({c.x - 15, c.y - 15, 13, 30}, 5, sf::Color(0, 160, 200)));
            t.draw(ui::roundRect({c.x + 2, c.y - 15, 13, 30}, 5, sf::Color(230, 60, 70)));
        }
        else if (k == 4) {
            for (int i = 0; i < 8; i++) {
                sf::RectangleShape tooth({7, 38});
                tooth.setOrigin(3.5f, 19);
                tooth.setPosition(c);
                tooth.setRotation(i * 22.5f);
                tooth.setFillColor(gray);
                t.draw(tooth);
            }
            t.draw(ui::circle(c, 14, gray));
            t.draw(ui::circle(c, 6, sf::Color::White));
        }
        else {
            sf::CircleShape ring = ui::circle(c, 13, sf::Color::Transparent);
            ring.setOutlineColor(gray);
            ring.setOutlineThickness(3);
            t.draw(ring);
            ui::fill(t, {c.x - 5, c.y - 20, 10, 12}, sf::Color::White);
            ui::fill(t, {c.x - 1.5f, c.y - 18, 3, 16}, gray);
        }
    }

    // cadre qui clignote autour de l'element choisi
    void drawSelectionFrame(sf::RenderTarget& t, sf::FloatRect r) const {
        float pulse = 0.65f + 0.35f * std::sin(clock * 4.f);
        sf::RectangleShape frame({r.width + 12, r.height + 12});
        frame.setPosition(r.left - 6, r.top - 6);
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineColor(ui::withAlpha(cyan, pulse));
        frame.setOutlineThickness(5);
        t.draw(frame);
    }

    // dessine l'accueil : les vignettes des jeux et les icones
    void drawHome(sf::RenderTarget& t) const {
        ui::fill(t, {0, 0, 1280, 720}, background);

        t.draw(ui::circle({90, 70}, 34, sf::Color(250, 190, 40)));
        t.draw(ui::circle({90, 60}, 12, sf::Color::White));
        t.draw(ui::roundRect({70, 76, 40, 18}, 9, sf::Color::White));
        drawTopBar(t, textDark);

        const auto& games = gameList();
        if (row == 0) {
            sf::FloatRect r = tileRect(selectedTile);
            ui::text(t, games[selectedTile].title, {r.left, 122}, 28, titleBlue);
        }

        for (int k = 0; k < GAME_COUNT; k++) {
            sf::FloatRect r = tileRect(k);
            ui::fill(t, {r.left + 3, r.top + 5, r.width, r.height}, sf::Color(0, 0, 0, 30));
            drawGameArt(t, r, k);
            if (k == running) {
                t.draw(ui::roundRect({r.left + 8, r.top + 8, 96, 30}, 15, sf::Color(0, 0, 0, 170)));
                ui::text(t, "En pause", {r.left + 56, r.top + 11}, 18, sf::Color::White, ui::Align::Center);
            }
        }
        if (row == 0)
            drawSelectionFrame(t, tileRect(selectedTile));

        for (int k = 0; k < ICON_COUNT; k++) {
            sf::Vector2f c = iconCenter(k);
            t.draw(ui::circle(c + sf::Vector2f(0, 3), 38, sf::Color(0, 0, 0, 25)));
            t.draw(ui::circle(c, 38, sf::Color::White));
            drawIconGlyph(t, k, c);
            if (row == 1 && k == selectedIcon) {
                float pulse = 0.65f + 0.35f * std::sin(clock * 4.f);
                sf::CircleShape ring = ui::circle(c, 44, sf::Color::Transparent);
                ring.setOutlineColor(ui::withAlpha(cyan, pulse));
                ring.setOutlineThickness(5);
                t.draw(ring);
                ui::text(t, iconNames[k], {c.x, c.y + 54}, 20, titleBlue, ui::Align::Center);
            }
        }

        ui::fill(t, {40, 640, 1200, 2}, sf::Color(205, 205, 205));
        t.draw(ui::roundRect({60, 664, 12, 28}, 5, sf::Color(0, 160, 200)));
        t.draw(ui::roundRect({74, 664, 12, 28}, 5, sf::Color(230, 60, 70)));
        t.draw(ui::circle({1100, 678}, 15, textDark));
        ui::text(t, "A", {1100, 665}, 20, sf::Color::White, ui::Align::Center);
        ui::text(t, row == 0 ? "Démarrer" : "OK", {1124, 663}, 24, textDark);

        if (toastTime > 0) {
            float a = std::min(1.f, toastTime * 3);
            t.draw(ui::roundRect({390, 590, 500, 44}, 22, ui::withAlpha(sf::Color(40, 40, 40), 0.9f * a)));
            ui::text(t, toast, {640, 598}, 22, ui::withAlpha(sf::Color::White, a), ui::Align::Center);
        }
    }

    // la vignette du jeu s'agrandit jusqu'a remplir l'ecran
    void drawLaunch(sf::RenderTarget& t) const {
        drawHome(t);
        float k = ui::easeOut(time / (LAUNCH * 0.6f));
        sf::FloatRect from = tileRect(selectedTile);
        sf::FloatRect r(from.left * (1 - k), from.top * (1 - k),
                        from.width + (1280 - from.width) * k, from.height + (720 - from.height) * k);
        ui::fill(t, r, sf::Color(18, 24, 38));
        float side = std::min(r.width, r.height);
        drawGameArt(t, {r.left + (r.width - side) / 2, r.top + (r.height - side) / 2, side, side}, selectedTile);
        float black = (time - LAUNCH * 0.6f) / (LAUNCH * 0.4f);
        if (black > 0)
            ui::fill(t, {0, 0, 1280, 720}, ui::withAlpha(sf::Color::Black, black));
    }

public:
    // fait avancer les animations et dit quand lancer le jeu
    HomeAction update(float dt) override {
        time += dt;
        clock += dt;
        toastTime -= dt;
        fadeIn -= dt;
        shake -= dt;
        if (phase == Phase::Attach) {
            bool leftClick = time - dt < SLIDE && time >= SLIDE;
            bool rightClick = time - dt < RIGHT_START + SLIDE && time >= RIGHT_START + SLIDE;
            if (leftClick || rightClick) {
                shake = 0.12f;
                playSound(Sfx::Click);
            }
            if (time > SCREEN_ON)
                setPhase(Phase::Lock);
        }
        else if (phase == Phase::Unlock && time > UNLOCK)
            setPhase(Phase::Home);
        else if (phase == Phase::Launch && time > LAUNCH) {
            setPhase(Phase::Home);
            if (selectedTile == LIFE) {
                running = LIFE;
                return HomeAction::StartLife;
            }
            return HomeAction::StartOther;
        }
        return HomeAction::None;
    }

    // gere les boutons selon l'etape (verrouillage, accueil...)
    HomeAction onButton(Button b) override {
        switch (phase) {
            case Phase::Attach:
                setPhase(Phase::Lock);
                break;
            case Phase::Sleep:
                playSound(Sfx::Click);
                lockCount = 0;
                setPhase(Phase::Lock);
                break;
            case Phase::Lock:
                if (lockCount > 0 && b == lockButton)
                    lockCount++;
                else {
                    lockButton = b;
                    lockCount = 1;
                }
                if (lockCount >= 3) {
                    playSound(Sfx::Select);
                    setPhase(Phase::Unlock);
                }
                else
                    playSound(Sfx::Tick);
                break;
            case Phase::Home:
                if (b == Button::Left || b == Button::Right || b == Button::Up || b == Button::Down)
                    playSound(Sfx::Tick);
                if (b == Button::Left) {
                    if (row == 0) selectedTile = std::max(0, selectedTile - 1);
                    else selectedIcon = std::max(0, selectedIcon - 1);
                }
                else if (b == Button::Right) {
                    if (row == 0) selectedTile = std::min(GAME_COUNT - 1, selectedTile + 1);
                    else selectedIcon = std::min(ICON_COUNT - 1, selectedIcon + 1);
                }
                else if (b == Button::Down)
                    row = 1;
                else if (b == Button::Up)
                    row = 0;
                else if (b == Button::A || b == Button::Start)
                    return confirm();
                break;
            default:
                break;
        }
        return HomeAction::None;
    }

    // clic sur une vignette : la selectionne, ou lance le jeu si elle l'etait deja
    HomeAction onScreenClick(sf::Vector2f p) override {
        if (phase != Phase::Home)
            return onButton(Button::A);
        for (int k = 0; k < GAME_COUNT; k++)
            if (tileRect(k).contains(p)) {
                bool already = row == 0 && selectedTile == k;
                if (!already)
                    playSound(Sfx::Tick);
                row = 0;
                selectedTile = k;
                return already ? confirm() : HomeAction::None;
            }
        for (int k = 0; k < ICON_COUNT; k++) {
            sf::Vector2f d = p - iconCenter(k);
            if (d.x * d.x + d.y * d.y < 40 * 40) {
                bool already = row == 1 && selectedIcon == k;
                if (!already)
                    playSound(Sfx::Tick);
                row = 1;
                selectedIcon = k;
                return already ? confirm() : HomeAction::None;
            }
        }
        return HomeAction::None;
    }

    // dessine l'ecran selon l'etape
    void drawScreen(sf::RenderTarget& t) override {
        if (phase == Phase::Attach || phase == Phase::Sleep) {
            ui::fill(t, {0, 0, 1280, 720}, sf::Color::Black);
            return;
        }
        if (phase == Phase::Lock) {
            drawLock(t);
            float on = time / 0.5f;
            if (on < 1)
                ui::fill(t, {0, 0, 1280, 720}, ui::withAlpha(sf::Color::Black, 1 - on));
            return;
        }
        if (phase == Phase::Unlock) {
            drawHome(t);
            float k = ui::easeOut(time / UNLOCK);
            if (lockImage.getSize().x == 0)
                lockImage.create(1280, 720);
            lockImage.clear();
            drawLock(lockImage);
            lockImage.display();
            sf::Sprite veil(lockImage.getTexture());
            veil.setColor(ui::withAlpha(sf::Color::White, 1 - k));
            veil.setPosition(0, -250 * k);
            t.draw(veil);
            return;
        }
        if (phase == Phase::Launch) {
            drawLaunch(t);
            return;
        }
        drawHome(t);
        if (fadeIn > 0)
            ui::fill(t, {0, 0, 1280, 720}, ui::withAlpha(sf::Color::Black, fadeIn / 0.3f));
    }

    // dessine la console (les Joy-Con glissent en place au debut)
    void drawConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& blank,
                     const sf::Texture& top, const sf::Texture* bottom) override {
        sf::Transform shakeMove;
        if (shake > 0)
            shakeMove.translate(0, 3 * std::sin(shake * 120));
        if (phase != Phase::Attach) {
            drawTriggers(t, 0, 0);
            HomeMenu::drawConsole(t, c, blank, top, bottom);
            return;
        }
        sf::Vector2f size = c.getSize();
        if (shell.getSize().x != (unsigned)size.x)
            shell.create((unsigned)size.x, (unsigned)size.y);
        shell.clear(sf::Color::Transparent);
        c.draw(shell, blank, blank);
        shell.display();
        float leftY = -720 * (1 - ui::easeOut(time / SLIDE));
        float rightY = -720 * (1 - ui::easeOut((time - RIGHT_START) / SLIDE));
        sf::RenderStates states(shakeMove);
        drawTriggers(t, leftY, rightY);
        sf::Sprite part;
        part.setTexture(shell.getTexture());
        const sf::IntRect parts[4] = {{0, 0, 158, 650}, {158, 0, 1004, 650}, {1162, 0, 158, 650}, {0, 650, 1320, 50}};
        const float dy[4] = {leftY, 0, rightY, 0};
        for (int k = 0; k < 4; k++) {
            part.setTextureRect(parts[k]);
            part.setPosition((float)parts[k].left, parts[k].top + dy[k]);
            t.draw(part, states);
        }
    }

    // dessine la console pendant qu'un jeu tourne
    void drawGameConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& screen,
                         const sf::Texture& second) override {
        drawTriggers(t, 0, 0);
        c.draw(t, screen, second);
    }

    // zone a afficher, avec de la place en haut pour les gachettes
    sf::FloatRect getCanvas(const Console& c) const override {
        return {0, -(float)TOP_MARGIN, c.getSize().x, c.getSize().y + TOP_MARGIN};
    }

    // true si p est sur une gachette
    bool triggerAt(sf::Vector2f p, Pad& trigger) const override {
        const Pad pads[4] = {Pad::L, Pad::ZL, Pad::R, Pad::ZR};
        for (int k : {0, 2, 1, 3}) {
            sf::FloatRect r = triggerRect(k);
            if (r.contains(p) && p.y < 30) {
                trigger = pads[k];
                return true;
            }
        }
        return false;
    }

    // note qu'une gachette est appuyee ou relachee
    void setTriggerPressed(Pad trigger, bool down) override {
        triggerDown[triggerIndex(trigger)] = down;
    }

    // true si p est sur le bouton HOME
    bool homeButtonAt(sf::Vector2f p) const override {
        sf::Vector2f d = p - sf::Vector2f(1208, 490);
        return d.x * d.x + d.y * d.y < 20 * 20;
    }

    // retour a l'accueil apres un jeu
    void returnHome(int game) override {
        playSound(Sfx::Select);
        running = game;
        row = 0;
        selectedTile = game;
        fadeIn = 0.3f;
        setPhase(Phase::Home);
    }

    // affiche un message
    void showMessage(const std::string& text, bool error) override {
        showToast(text, error);
    }

    // jeu selectionne
    int getSelectedGame() const override {
        return selectedTile;
    }
};

#endif
