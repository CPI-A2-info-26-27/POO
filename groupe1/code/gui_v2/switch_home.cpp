#ifndef SWITCH_HOME_CPP
#define SWITCH_HOME_CPP

#include <cmath>
#include <string>
#include "controllers.cpp"
#include "home.cpp"

// L'accueil de la Switch, dans l'ordre où il apparaît :
//   1. Attach  : les deux Joy-Con glissent le long des rails et s'accrochent ("clic").
//   2. Lock    : l'écran s'allume sur l'écran de veille, il faut appuyer 3 fois
//                sur le même bouton pour le déverrouiller.
//   3. Home    : le menu HOME, une rangée de grandes tuiles (une par jeu)
//                et, en dessous, une rangée d'icônes rondes.
//   4. Launch  : la tuile choisie grandit jusqu'à remplir l'écran, puis le jeu démarre.
// Tout est dessiné par notre code, dans le style de la console (aucune image copiée).
class SwitchHome : public HomeMenu {
private:
    enum class Phase { Attach, Lock, Unlock, Home, Launch, Sleep, Controllers };
    ControllerScreen controllers;    // V3 : l'écran « Manettes » (1 ou 2 joueurs)
    Phase phase = Phase::Attach;
    float time = 0;              // temps passé dans la phase actuelle (secondes)
    float clock = 0;             // temps total (pour les clignotements)

    // Déverrouillage : quel bouton, et combien de fois de suite
    Button lockButton = Button::A;
    int lockCount = 0;

    // Sélection sur le menu HOME : row 0 = tuiles des jeux, row 1 = icônes rondes
    int row = 0;
    int selectedTile = 0;
    int selectedIcon = 0;
    int running = -1;            // jeu en pause en arrière-plan (-1 = aucun)
    float fadeIn = 0;            // fondu au noir qui s'efface (retour depuis un jeu)
    std::string toast;           // petit message en bas de l'écran
    float toastTime = 0;

    sf::RenderTexture shell;     // image de la coque, découpée pour animer les Joy-Con
    sf::RenderTexture lockImage; // image de l'écran de veille, pour le faire glisser
    float shake = 0;             // petite secousse de la console au "clic"

    // Couleurs du thème clair du menu
    const sf::Color background{235, 235, 235};
    const sf::Color textDark{45, 45, 45};
    const sf::Color textGray{120, 120, 120};
    const sf::Color cyan{0, 195, 227};           // cadre de sélection
    const sf::Color titleBlue{0, 150, 210};

    // Les icônes rondes du bas de l'écran
    static const int ICON_COUNT = 6;
    const char* iconNames[ICON_COUNT] = {"Actualités", "Boutique", "Album", "Manettes", "Paramètres",
                                         "Mise en veille"};

    // Durées des animations (secondes)
    const float SLIDE = 0.7f;            // descente d'une Joy-Con
    const float RIGHT_START = 0.8f;      // la Joy-Con droite part un peu après la gauche
    const float SCREEN_ON = 1.8f;        // l'écran s'allume
    const float UNLOCK = 0.45f;
    const float LAUNCH = 1.0f;

    // ----- V3 : les 4 gâchettes sur le dessus des Joy-Con -----
    // Dans l'ordre de Pad : L, ZL, R, ZR. ZL et ZR sont derrière (plus haut), L et R devant.
    // Les Joy-Con commencent à y = 30 : les gâchettes dépassent au-dessus (y négatif),
    // c'est pour ça que getCanvas agrandit un peu la partie visible vers le haut.
    bool triggerDown[4] = {false, false, false, false};
    static const int TOP_MARGIN = 40;            // place ajoutée au-dessus de la console

    static int triggerIndex(Pad p) {
        return p == Pad::L ? 0 : p == Pad::ZL ? 1 : p == Pad::R ? 2 : 3;
    }

    static sf::FloatRect triggerRect(int k) {
        switch (k) {
            case 0:  return {28, 2, 122, 26};       // L : devant, sur le Joy-Con gauche
            case 1:  return {16, -28, 84, 36};      // ZL : derrière, côté extérieur
            case 2:  return {1170, 2, 122, 26};     // R : devant, sur le Joy-Con droit
            default: return {1220, -28, 84, 36};    // ZR
        }
    }

    // Dessine les gâchettes. leftY / rightY : décalage des Joy-Con (pendant leur animation).
    void drawTriggers(sf::RenderTarget& t, float leftY, float rightY) const {
        const char* names[4] = {"L", "ZL", "R", "ZR"};
        const int order[4] = {1, 0, 3, 2};          // celles de derrière d'abord
        for (int i : order) {
            sf::FloatRect r = triggerRect(i);
            r.top += (i < 2 ? leftY : rightY) + (triggerDown[i] ? 4 : 0);   // enfoncée : descend un peu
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

    // Position de la tuile k (carrés de 256 pixels, espacés de 12)
    sf::FloatRect tileRect(int k) const {
        return {110.f + k * 268, 170, 256, 256};
    }

    sf::Vector2f iconCenter(int k) const {
        return {640.f + (k - (ICON_COUNT - 1) / 2.f) * 100, 535};
    }

    void setPhase(Phase p) {
        phase = p;
        time = 0;
    }

    void showToast(const std::string& message, bool error = true) {
        playSound(error ? Sfx::Error : Sfx::Select);
        toast = message;
        toastTime = 2.2f;
    }

    // Le joueur a validé (bouton A, ou clic sur l'élément déjà choisi).
    HomeAction confirm() {
        if (row == 0) {
            playSound(Sfx::Launch);
            setPhase(Phase::Launch);
            return HomeAction::None;     // le jeu démarre à la fin de l'animation
        }
        if (selectedIcon == ICON_COUNT - 1) {
            playSound(Sfx::Click);
            setPhase(Phase::Sleep);      // mise en veille : écran noir
            return HomeAction::None;
        }
        if (selectedIcon == 3) {         // V3 : « Manettes » : 1 ou 2 joueurs
            playSound(Sfx::Select);
            controllers.open();
            setPhase(Phase::Controllers);
            return HomeAction::None;
        }
        showToast("Pas disponible dans cette démo");
        return HomeAction::None;
    }

    // ----- Dessin -----

    void drawTopBar(sf::RenderTarget& t, sf::Color color) const {
        ui::text(t, ui::clockText(), {1112, 38}, 28, color, ui::Align::Right);
        ui::wifi(t, {1140, 66}, color);
        ui::battery(t, {1170, 47}, color);
    }

    void drawLock(sf::RenderTarget& t) const {
        // Fond sombre en dégradé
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
        // Les 3 ronds qui se remplissent à chaque appui
        for (int k = 0; k < 3; k++) {
            sf::Vector2f c(640.f + (k - 1) * 40, 660);
            sf::CircleShape ring = ui::circle(c, 11, k < lockCount ? sf::Color::White : sf::Color::Transparent);
            ring.setOutlineColor(sf::Color::White);
            ring.setOutlineThickness(2);
            t.draw(ring);
        }
    }

    // Petit dessin au centre de chaque icône ronde.
    void drawIconGlyph(sf::RenderTarget& t, int k, sf::Vector2f c) const {
        sf::Color gray(90, 90, 90);
        if (k == 0) {                    // actualités : une feuille avec des lignes
            ui::fill(t, {c.x - 14, c.y - 16, 28, 32}, sf::Color(230, 60, 50));
            for (int i = 0; i < 4; i++)
                ui::fill(t, {c.x - 9, c.y - 10 + i * 7, 18, 3}, sf::Color::White);
        }
        else if (k == 1) {               // boutique : un sac
            t.draw(ui::roundRect({c.x - 16, c.y - 8, 32, 26}, 4, sf::Color(245, 140, 30)));
            sf::CircleShape handle = ui::circle({c.x, c.y - 8}, 8, sf::Color::Transparent);
            handle.setOutlineColor(sf::Color(245, 140, 30));
            handle.setOutlineThickness(3);
            t.draw(handle);
        }
        else if (k == 2) {               // album : une photo avec une montagne
            ui::fill(t, {c.x - 17, c.y - 13, 34, 26}, sf::Color(40, 130, 220));
            sf::ConvexShape m(3);
            m.setPoint(0, {c.x - 13, c.y + 10});
            m.setPoint(1, {c.x - 2, c.y - 4});
            m.setPoint(2, {c.x + 9, c.y + 10});
            m.setFillColor(sf::Color::White);
            t.draw(m);
            t.draw(ui::circle({c.x + 9, c.y - 5}, 4, sf::Color::White));
        }
        else if (k == 3) {               // manettes : deux Joy-Con
            t.draw(ui::roundRect({c.x - 15, c.y - 15, 13, 30}, 5, sf::Color(0, 160, 200)));
            t.draw(ui::roundRect({c.x + 2, c.y - 15, 13, 30}, 5, sf::Color(230, 60, 70)));
        }
        else if (k == 4) {               // paramètres : une roue crantée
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
        else {                           // mise en veille : le symbole marche/arrêt
            sf::CircleShape ring = ui::circle(c, 13, sf::Color::Transparent);
            ring.setOutlineColor(gray);
            ring.setOutlineThickness(3);
            t.draw(ring);
            ui::fill(t, {c.x - 5, c.y - 20, 10, 12}, sf::Color::White);
            ui::fill(t, {c.x - 1.5f, c.y - 18, 3, 16}, gray);
        }
    }

    // Cadre de sélection cyan qui "respire" (sa luminosité monte et descend).
    void drawSelectionFrame(sf::RenderTarget& t, sf::FloatRect r) const {
        float pulse = 0.65f + 0.35f * std::sin(clock * 4.f);
        sf::RectangleShape frame({r.width + 12, r.height + 12});
        frame.setPosition(r.left - 6, r.top - 6);
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineColor(ui::withAlpha(cyan, pulse));
        frame.setOutlineThickness(5);
        t.draw(frame);
    }

    void drawHome(sf::RenderTarget& t) const {
        ui::fill(t, {0, 0, 1280, 720}, background);

        // En haut à gauche : l'icône du joueur
        t.draw(ui::circle({90, 70}, 34, sf::Color(250, 190, 40)));
        t.draw(ui::circle({90, 60}, 12, sf::Color::White));
        t.draw(ui::roundRect({70, 76, 40, 18}, 9, sf::Color::White));
        drawTopBar(t, textDark);

        // Nom du jeu choisi, au-dessus de sa tuile
        const auto& games = gameList();
        if (row == 0) {
            sf::FloatRect r = tileRect(selectedTile);
            ui::text(t, games[selectedTile].title, {r.left, 122}, 28, titleBlue);
        }

        // Les tuiles des jeux
        for (int k = 0; k < GAME_COUNT; k++) {
            sf::FloatRect r = tileRect(k);
            ui::fill(t, {r.left + 3, r.top + 5, r.width, r.height}, sf::Color(0, 0, 0, 30));   // ombre
            drawGameArt(t, r, k);
            if (k == running) {          // jeu en pause : petite étiquette
                t.draw(ui::roundRect({r.left + 8, r.top + 8, 96, 30}, 15, sf::Color(0, 0, 0, 170)));
                ui::text(t, "En pause", {r.left + 56, r.top + 11}, 18, sf::Color::White, ui::Align::Center);
            }
        }
        if (row == 0)
            drawSelectionFrame(t, tileRect(selectedTile));

        // Les icônes rondes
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

        // Barre du bas : manettes connectées à gauche, aide des boutons à droite
        ui::fill(t, {40, 640, 1200, 2}, sf::Color(205, 205, 205));
        t.draw(ui::roundRect({60, 664, 12, 28}, 5, sf::Color(0, 160, 200)));
        t.draw(ui::roundRect({74, 664, 12, 28}, 5, sf::Color(230, 60, 70)));
        t.draw(ui::circle({1100, 678}, 15, textDark));
        ui::text(t, "A", {1100, 665}, 20, sf::Color::White, ui::Align::Center);
        ui::text(t, row == 0 ? "Démarrer" : "OK", {1124, 663}, 24, textDark);

        // Message temporaire
        if (toastTime > 0) {
            float a = std::min(1.f, toastTime * 3);
            t.draw(ui::roundRect({390, 590, 500, 44}, 22, ui::withAlpha(sf::Color(40, 40, 40), 0.9f * a)));
            ui::text(t, toast, {640, 598}, 22, ui::withAlpha(sf::Color::White, a), ui::Align::Center);
        }
    }

    // Lancement : la tuile grandit jusqu'à remplir l'écran, puis fondu au noir.
    void drawLaunch(sf::RenderTarget& t) const {
        drawHome(t);
        float k = ui::easeOut(time / (LAUNCH * 0.6f));
        sf::FloatRect from = tileRect(selectedTile);
        sf::FloatRect r(from.left * (1 - k), from.top * (1 - k),
                        from.width + (1280 - from.width) * k, from.height + (720 - from.height) * k);
        ui::fill(t, r, sf::Color(18, 24, 38));
        float side = std::min(r.width, r.height);          // l'image reste carrée, au centre
        drawGameArt(t, {r.left + (r.width - side) / 2, r.top + (r.height - side) / 2, side, side}, selectedTile);
        float black = (time - LAUNCH * 0.6f) / (LAUNCH * 0.4f);
        if (black > 0)
            ui::fill(t, {0, 0, 1280, 720}, ui::withAlpha(sf::Color::Black, black));
    }

public:
    HomeAction update(float dt) override {
        time += dt;
        clock += dt;
        toastTime -= dt;
        fadeIn -= dt;
        shake -= dt;
        // Petite secousse quand chaque Joy-Con s'accroche
        if (phase == Phase::Attach) {
            bool leftClick = time - dt < SLIDE && time >= SLIDE;
            bool rightClick = time - dt < RIGHT_START + SLIDE && time >= RIGHT_START + SLIDE;
            if (leftClick || rightClick) {
                shake = 0.12f;
                playSound(Sfx::Click);           // le "clic" de la Joy-Con
            }
            if (time > SCREEN_ON)
                setPhase(Phase::Lock);
        }
        else if (phase == Phase::Unlock && time > UNLOCK)
            setPhase(Phase::Home);
        else if (phase == Phase::Controllers) {   // V3 : écran « Manettes »
            controllers.update(dt);
            if (controllers.isClosed()) {
                playSound(Sfx::Select);
                fadeIn = 0.3f;
                setPhase(Phase::Home);
            }
        }
        else if (phase == Phase::Launch && time > LAUNCH) {
            setPhase(Phase::Home);
            if (selectedTile == LIFE) {
                running = LIFE;
                return HomeAction::StartLife;
            }
            return HomeAction::StartOther;        // l'App lance le jeu puis appelle showMessage
        }
        return HomeAction::None;
    }

    HomeAction onButton(Button b) override {
        switch (phase) {
            case Phase::Controllers:     // V3 : l'écran « Manettes » reçoit les boutons
                if (b == Button::Left || b == Button::Right)
                    playSound(Sfx::Tick);
                controllers.onButton(b);
                break;
            case Phase::Attach:          // un bouton passe l'animation
                setPhase(Phase::Lock);
                break;
            case Phase::Sleep:           // on réveille la console : retour à l'écran de veille
                playSound(Sfx::Click);
                lockCount = 0;
                setPhase(Phase::Lock);
                break;
            case Phase::Lock:
                // Il faut 3 appuis de suite sur le MÊME bouton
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

    HomeAction onScreenClick(sf::Vector2f p) override {
        if (phase != Phase::Home)
            return onButton(Button::A);          // un toucher compte comme un appui
        for (int k = 0; k < GAME_COUNT; k++)
            if (tileRect(k).contains(p)) {
                bool already = row == 0 && selectedTile == k;
                if (!already)
                    playSound(Sfx::Tick);
                row = 0;
                selectedTile = k;
                return already ? confirm() : HomeAction::None;   // 2e toucher = lancer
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

    void drawScreen(sf::RenderTarget& t) override {
        if (phase == Phase::Attach || phase == Phase::Sleep) {
            ui::fill(t, {0, 0, 1280, 720}, sf::Color::Black);      // écran éteint
            return;
        }
        if (phase == Phase::Lock) {
            drawLock(t);
            float on = time / 0.5f;                                 // l'écran s'allume doucement
            if (on < 1)
                ui::fill(t, {0, 0, 1280, 720}, ui::withAlpha(sf::Color::Black, 1 - on));
            return;
        }
        if (phase == Phase::Unlock) {
            // Le menu apparaît derrière, l'écran de veille monte et s'efface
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
        if (phase == Phase::Controllers) {        // V3
            controllers.draw(t);
            return;
        }
        drawHome(t);
        if (fadeIn > 0)
            ui::fill(t, {0, 0, 1280, 720}, ui::withAlpha(sf::Color::Black, fadeIn / 0.3f));
    }

    // Pendant l'accrochage, on découpe la coque en 3 morceaux (Joy-Con gauche,
    // tablette, Joy-Con droite) et on fait descendre les Joy-Con le long des rails.
    void drawConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& blank,
                     const sf::Texture& top, const sf::Texture* bottom) override {
        sf::Transform shakeMove;
        if (shake > 0)
            shakeMove.translate(0, 3 * std::sin(shake * 120));
        if (phase != Phase::Attach) {
            drawTriggers(t, 0, 0);               // V3 : sous la coque, elles dépassent au-dessus
            HomeMenu::drawConsole(t, c, blank, top, bottom);
            return;
        }
        sf::Vector2f size = c.getSize();
        if (shell.getSize().x != (unsigned)size.x)
            shell.create((unsigned)size.x, (unsigned)size.y);
        shell.clear(sf::Color::Transparent);
        c.draw(shell, blank, blank);              // pendant l'accrochage, l'écran reste éteint
        shell.display();
        // Les morceaux suivent la forme de la Switch (voir switch.cpp) :
        // Joy-Con gauche jusqu'à x = 158, tablette jusqu'à 1162, Joy-Con droite après.
        float leftY = -720 * (1 - ui::easeOut(time / SLIDE));
        float rightY = -720 * (1 - ui::easeOut((time - RIGHT_START) / SLIDE));
        sf::RenderStates states(shakeMove);
        drawTriggers(t, leftY, rightY);          // V3 : les gâchettes descendent avec les Joy-Con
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

    // V3 : pendant le jeu de la vie aussi, on garde les gâchettes.
    void drawGameConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& screen,
                         const sf::Texture& second) override {
        drawTriggers(t, 0, 0);
        c.draw(t, screen, second);
    }

    // V3 : la partie visible monte de TOP_MARGIN pour montrer les gâchettes.
    sf::FloatRect getCanvas(const Console& c) const override {
        return {0, -(float)TOP_MARGIN, c.getSize().x, c.getSize().y + TOP_MARGIN};
    }

    bool triggerAt(sf::Vector2f p, Pad& trigger) const override {
        const Pad pads[4] = {Pad::L, Pad::ZL, Pad::R, Pad::ZR};
        for (int k : {0, 2, 1, 3}) {             // celles de devant d'abord (elles cachent l'arrière)
            sf::FloatRect r = triggerRect(k);
            if (r.contains(p) && p.y < 30) {     // sous y = 30, c'est le Joy-Con
                trigger = pads[k];
                return true;
            }
        }
        return false;
    }

    void setTriggerPressed(Pad trigger, bool down) override {
        triggerDown[triggerIndex(trigger)] = down;
    }

    // Le bouton HOME de la Joy-Con droite (position prise dans switch.cpp).
    bool homeButtonAt(sf::Vector2f p) const override {
        sf::Vector2f d = p - sf::Vector2f(1208, 490);
        return d.x * d.x + d.y * d.y < 20 * 20;
    }

    void returnHome(int game) override {
        playSound(Sfx::Select);
        running = game;
        row = 0;
        selectedTile = game;
        fadeIn = 0.3f;
        setPhase(Phase::Home);
    }

    void showMessage(const std::string& text, bool error) override {
        showToast(text, error);
    }

    int getSelectedGame() const override {
        return selectedTile;
    }
};

#endif
