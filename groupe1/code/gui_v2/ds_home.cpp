#ifndef DS_HOME_CPP
#define DS_HOME_CPP

#include <cmath>
#include <ctime>
#include <string>
#include "home.cpp"

// L'accueil de la DS, dans l'ordre où il apparaît :
//   1. Open    : le couvercle s'ouvre (l'écran du haut se déplie depuis la charnière).
//   2. Warning : écran d'avertissement sur les deux écrans,
//                "Touchez l'écran tactile pour continuer".
//   3. Menu    : en haut une horloge à aiguilles et le calendrier du mois,
//                en bas le grand panneau du jeu choisi et les icônes de tous les jeux.
//   4. Launch  : le panneau clignote, les deux écrans passent au blanc, le jeu démarre.
// Les deux écrans sont dessinés en 512 x 384 (2 fois la vraie résolution de la DS).
class DSHome : public HomeMenu {
private:
    enum class Phase { Open, Warning, Menu, Launch };
    Phase phase = Phase::Open;
    float time = 0;              // temps passé dans la phase actuelle
    float clock = 0;             // temps total (clignotements)
    int selected = 0;            // jeu choisi
    int running = -1;            // jeu en pause (-1 = aucun)
    float fade = 0;              // fondu blanc qui s'efface (entrée dans le menu)
    sf::RenderTexture shell;     // image de la console, pour animer le couvercle
    std::string message;         // message temporaire dans la barre du bas
    bool messageError = false;
    float messageTime = 0;

    const float OPEN = 0.9f;     // durée de l'ouverture du couvercle
    const float LAUNCH = 0.9f;

    const sf::Color blue{40, 120, 220};
    const sf::Color ink{60, 60, 70};
    const sf::Color gray{150, 150, 160};

    void setPhase(Phase p) {
        phase = p;
        time = 0;
    }

    // Petite icône du jeu k sur l'écran du bas (une rangée centrée).
    sf::FloatRect iconRect(int k) const {
        float size = 72, gap = 22;
        float total = GAME_COUNT * size + (GAME_COUNT - 1) * gap;
        return {(512 - total) / 2 + k * (size + gap), 232, size, size};
    }

    // Le grand panneau du jeu choisi (comme l'emplacement de la carte de jeu).
    const sf::FloatRect panel{36, 46, 440, 150};

    // Fond des écrans du menu : blanc avec de fines lignes grises.
    void drawLinedBackground(sf::RenderTarget& t) const {
        ui::fill(t, {0, 0, 512, 384}, sf::Color(250, 250, 252));
        for (int y = 0; y < 384; y += 8)
            ui::fill(t, {0, (float)y, 512, 1}, sf::Color(232, 234, 240));
    }

    // ----- Écran du haut -----

    void drawClock(sf::RenderTarget& t, sf::Vector2f c, float r) const {
        sf::CircleShape face = ui::circle(c, r, sf::Color::White);
        face.setOutlineColor(sf::Color(190, 195, 205));
        face.setOutlineThickness(4);
        t.draw(face);
        const float PI = 3.14159265f;
        for (int k = 0; k < 12; k++) {                         // les 12 graduations
            float a = k * PI / 6;
            sf::Vector2f dir(std::sin(a), -std::cos(a));
            t.draw(ui::circle(c + dir * (r - 14), k % 3 == 0 ? 5.f : 3.f, gray));
        }
        std::time_t now = std::time(nullptr);
        std::tm* tm = std::localtime(&now);
        float sec = (float)tm->tm_sec, min = tm->tm_min + sec / 60, hour = tm->tm_hour % 12 + min / 60;
        auto hand = [&](float turns, float length, float width, sf::Color color) {
            sf::RectangleShape h({width, length});
            h.setOrigin(width / 2, length);
            h.setPosition(c);
            h.setRotation(turns * 360);
            h.setFillColor(color);
            t.draw(h);
        };
        hand(hour / 12, r * 0.5f, 7, ink);                     // aiguille des heures
        hand(min / 60, r * 0.75f, 5, ink);                     // des minutes
        hand(sec / 60, r * 0.8f, 2, sf::Color(220, 60, 60));   // des secondes (rouge)
        t.draw(ui::circle(c, 6, ink));
    }

    // Calendrier du mois en cours, avec le jour d'aujourd'hui en bleu.
    void drawCalendar(sf::RenderTarget& t, sf::FloatRect r) const {
        static const char* months[12] = {"janvier", "février", "mars", "avril", "mai", "juin", "juillet",
                                         "août", "septembre", "octobre", "novembre", "décembre"};
        std::time_t now = std::time(nullptr);
        std::tm today = *std::localtime(&now);
        ui::text(t, std::string(months[today.tm_mon]) + " " + std::to_string(1900 + today.tm_year),
                 {r.left + r.width / 2, r.top}, 20, ink, ui::Align::Center);
        // Jour de la semaine du 1er du mois (0 = lundi)
        std::tm first = today;
        first.tm_mday = 1;
        std::mktime(&first);
        int start = (first.tm_wday + 6) % 7;
        // Nombre de jours du mois : le plus grand jour (31, 30, 29...) qui reste dans le mois
        int days = 31;
        while (days > 28) {
            std::tm test = first;
            test.tm_mday = days;
            std::mktime(&test);                   // "31 novembre" devient "1er décembre"
            if (test.tm_mon == first.tm_mon)
                break;
            days--;
        }
        const char* names = "LMMJVSD";
        float cw = r.width / 7, ch = 26;
        for (int d = 0; d < 7; d++)
            ui::text(t, std::string(1, names[d]), {r.left + cw * d + cw / 2, r.top + 34}, 15,
                     d == 6 ? sf::Color(210, 60, 60) : gray, ui::Align::Center);
        for (int day = 1; day <= days; day++) {
            int cell = start + day - 1;
            float x = r.left + (cell % 7) * cw, y = r.top + 58 + (cell / 7) * ch;
            sf::Color color = cell % 7 == 6 ? sf::Color(210, 60, 60) : ink;
            if (day == today.tm_mday) {
                ui::fill(t, {x + 2, y, cw - 4, ch - 2}, blue);
                color = sf::Color::White;
            }
            ui::text(t, std::to_string(day), {x + cw / 2, y + 2}, 15, color, ui::Align::Center);
        }
    }

    void drawTopMenu(sf::RenderTarget& t) const {
        drawLinedBackground(t);
        ui::fill(t, {0, 0, 512, 30}, sf::Color(225, 228, 236));
        ui::text(t, ui::clockText(), {12, 4}, 18, ink);
        ui::text(t, ui::dateText(), {500, 4}, 18, ink, ui::Align::Right);
        drawClock(t, {130, 205}, 108);
        drawCalendar(t, {262, 50, 236, 320});
    }

    // ----- Écran du bas -----

    void drawBottomMenu(sf::RenderTarget& t) const {
        drawLinedBackground(t);
        // Barre du haut : nom du joueur et batterie
        ui::fill(t, {0, 0, 512, 30}, sf::Color(225, 228, 236));
        ui::text(t, "Groupe 1", {12, 4}, 18, ink);
        ui::battery(t, {462, 7}, ink);

        // Le grand panneau du jeu choisi (il clignote pendant le lancement)
        bool flash = phase == Phase::Launch && std::fmod(time, 0.2f) < 0.1f;
        t.draw(ui::roundRect({panel.left + 3, panel.top + 4, panel.width, panel.height}, 12, sf::Color(0, 0, 0, 30)));
        t.draw(ui::roundRect(panel, 12, flash ? sf::Color(200, 230, 255) : sf::Color::White));
        sf::ConvexShape border = ui::roundRect(panel, 12, sf::Color::Transparent);
        border.setOutlineColor(blue);
        border.setOutlineThickness(3);
        t.draw(border);
        drawGameArt(t, {panel.left + 15, panel.top + 15, 120, 120}, selected);
        const GameInfo& g = gameList()[selected];
        ui::text(t, g.title, {panel.left + 155, panel.top + 30}, 26, ink);
        ui::text(t, g.author, {panel.left + 155, panel.top + 70}, 16, gray);
        if (selected == running)
            ui::text(t, "En pause", {panel.left + 155, panel.top + 100}, 16, blue);

        // Les icônes de tous les jeux ; la choisie a un cadre bleu qui clignote
        for (int k = 0; k < GAME_COUNT; k++) {
            sf::FloatRect r = iconRect(k);
            ui::fill(t, {r.left + 2, r.top + 3, r.width, r.height}, sf::Color(0, 0, 0, 30));
            drawGameArt(t, r, k);
            if (k == selected && std::fmod(clock, 1.f) < 0.75f) {
                sf::RectangleShape frame({r.width + 8, r.height + 8});
                frame.setPosition(r.left - 4, r.top - 4);
                frame.setFillColor(sf::Color::Transparent);
                frame.setOutlineColor(blue);
                frame.setOutlineThickness(3);
                t.draw(frame);
            }
        }
        // Barre du bas : aide
        ui::fill(t, {0, 344, 512, 40}, sf::Color(225, 228, 236));
        if (messageTime > 0)
            ui::text(t, message, {256, 353}, 16, messageError ? sf::Color(210, 50, 50) : blue, ui::Align::Center);
        else
            ui::text(t, "Touchez le panneau ou appuyez sur A", {256, 353}, 16, ink, ui::Align::Center);
    }

    // ----- Écran d'avertissement -----

    void drawWarningTop(sf::RenderTarget& t) const {
        ui::fill(t, {0, 0, 512, 384}, sf::Color::White);
        sf::ConvexShape tri(3);                                  // triangle "attention"
        tri.setPoint(0, {256, 40});
        tri.setPoint(1, {296, 108});
        tri.setPoint(2, {216, 108});
        tri.setFillColor(sf::Color(250, 200, 40));
        t.draw(tri);
        ui::text(t, "!", {256, 60}, 40, ink, ui::Align::Center);
        ui::text(t, "AVANT DE JOUER", {256, 130}, 28, sf::Color(210, 60, 60), ui::Align::Center);
        ui::text(t, "Faites une pause de 10 à 15 minutes", {256, 190}, 19, ink, ui::Align::Center);
        ui::text(t, "toutes les heures, et jouez dans", {256, 218}, 19, ink, ui::Align::Center);
        ui::text(t, "une pièce bien éclairée.", {256, 246}, 19, ink, ui::Align::Center);
        ui::text(t, "Projet POO - Groupe 1", {256, 330}, 16, gray, ui::Align::Center);
    }

    void drawWarningBottom(sf::RenderTarget& t) const {
        ui::fill(t, {0, 0, 512, 384}, sf::Color::White);
        float blink = 0.5f + 0.5f * std::cos(clock * 3.f);      // le texte "respire"
        ui::text(t, "Touchez l'écran tactile", {256, 160}, 24, ui::withAlpha(ink, 0.35f + 0.65f * blink),
                 ui::Align::Center);
        ui::text(t, "pour continuer.", {256, 194}, 24, ui::withAlpha(ink, 0.35f + 0.65f * blink),
                 ui::Align::Center);
    }

    // Fondu : l'écran s'allume depuis le noir, ou passe au blanc.
    void overlay(sf::RenderTarget& t, sf::Color color, float alpha) const {
        if (alpha > 0)
            ui::fill(t, {0, 0, 512, 384}, ui::withAlpha(color, alpha));
    }

    void drawFades(sf::RenderTarget& t) const {
        if (phase == Phase::Warning)
            overlay(t, sf::Color::Black, 1 - time / 0.4f);      // allumage
        if (phase == Phase::Menu)
            overlay(t, sf::Color::White, fade / 0.3f);
        if (phase == Phase::Launch)
            overlay(t, sf::Color::White, (time - LAUNCH * 0.45f) / (LAUNCH * 0.55f));
    }

    HomeAction launch() {
        playSound(Sfx::Launch);
        setPhase(Phase::Launch);
        return HomeAction::None;
    }

public:
    sf::Vector2u getDisplaySize() const override {
        return {512, 384};
    }

    HomeAction update(float dt) override {
        time += dt;
        clock += dt;
        fade -= dt;
        messageTime -= dt;
        if (phase == Phase::Open && time - dt < OPEN && time >= OPEN)
            playSound(Sfx::Click);                   // le couvercle arrive en butée
        if (phase == Phase::Open && time > OPEN + 0.3f) {
            playSound(Sfx::Chime);                   // les écrans s'allument
            setPhase(Phase::Warning);
        }
        else if (phase == Phase::Launch && time > LAUNCH) {
            setPhase(Phase::Menu);
            if (selected == LIFE) {
                running = LIFE;
                return HomeAction::StartLife;
            }
            return HomeAction::StartOther;
        }
        return HomeAction::None;
    }

    HomeAction onButton(Button b) override {
        if (phase == Phase::Open)
            setPhase(Phase::Warning);                // un bouton passe l'animation
        else if (phase == Phase::Warning && (b == Button::A || b == Button::Start)) {
            playSound(Sfx::Select);
            setPhase(Phase::Menu);
            fade = 0.3f;
        }
        else if (phase == Phase::Menu) {
            if (b == Button::Left || b == Button::Right)
                playSound(Sfx::Tick);
            if (b == Button::Left)
                selected = (selected + GAME_COUNT - 1) % GAME_COUNT;
            else if (b == Button::Right)
                selected = (selected + 1) % GAME_COUNT;
            else if (b == Button::A || b == Button::Start)
                return launch();
        }
        return HomeAction::None;
    }

    // L'écran du haut n'est pas tactile, sauf pour passer l'avertissement.
    HomeAction onScreenClick(sf::Vector2f) override {
        return HomeAction::None;
    }

    // Le stylet sur l'écran du bas.
    HomeAction onSecondScreenClick(sf::Vector2f p) override {
        if (phase == Phase::Warning) {
            playSound(Sfx::Select);
            setPhase(Phase::Menu);
            fade = 0.3f;
            return HomeAction::None;
        }
        if (phase != Phase::Menu)
            return HomeAction::None;
        if (panel.contains(p))
            return launch();
        for (int k = 0; k < GAME_COUNT; k++)
            if (iconRect(k).contains(p)) {
                if (k == selected)
                    return launch();                 // 2e toucher sur la même icône = lancer
                playSound(Sfx::Tick);
                selected = k;
            }
        return HomeAction::None;
    }

    void drawScreen(sf::RenderTarget& t) override {
        if (phase == Phase::Open)
            ui::fill(t, {0, 0, 512, 384}, sf::Color::Black);
        else if (phase == Phase::Warning)
            drawWarningTop(t);
        else
            drawTopMenu(t);
        drawFades(t);
    }

    void drawSecondScreen(sf::RenderTarget& t) override {
        if (phase == Phase::Open)
            ui::fill(t, {0, 0, 512, 384}, sf::Color::Black);
        else if (phase == Phase::Warning)
            drawWarningBottom(t);
        else
            drawBottomMenu(t);
        drawFades(t);
    }

    // Ouverture : on dessine toute la console dans une image, puis on affiche
    // le couvercle (au-dessus de la charnière, y < 492) écrasé en hauteur :
    // il "se déplie" en tournant autour de la charnière.
    void drawConsole(sf::RenderTarget& t, const Console& c, const sf::Texture& blank,
                     const sf::Texture& top, const sf::Texture* bottom) override {
        if (phase != Phase::Open) {
            HomeMenu::drawConsole(t, c, blank, top, bottom);
            return;
        }
        sf::Vector2f size = c.getSize();
        if (shell.getSize().x != (unsigned)size.x)
            shell.create((unsigned)size.x, (unsigned)size.y);
        shell.clear(sf::Color::Transparent);
        HomeMenu::drawConsole(shell, c, blank, top, bottom);
        shell.display();

        const float HINGE = 492;
        float k = ui::easeOut(time / OPEN);
        sf::Sprite base(shell.getTexture(), sf::IntRect(0, (int)HINGE, (int)size.x, (int)(size.y - HINGE)));
        base.setPosition(0, HINGE);
        t.draw(base);
        // Le couvercle : hauteur multipliée par k, collé à la charnière.
        // Pendant l'ouverture on voit d'abord son dos, plus sombre.
        sf::Sprite lid(shell.getTexture(), sf::IntRect(0, 0, (int)size.x, (int)HINGE));
        lid.setOrigin(0, HINGE);
        lid.setPosition(0, HINGE);
        lid.setScale(1, std::max(0.02f, k));
        int light = (int)(120 + 135 * k);
        lid.setColor(sf::Color(light, light, light));
        t.draw(lid);
    }

    void returnHome(int game) override {
        playSound(Sfx::Select);
        running = game;
        selected = game;
        fade = 0.3f;
        setPhase(Phase::Menu);
    }

    void showMessage(const std::string& text, bool error) override {
        playSound(error ? Sfx::Error : Sfx::Select);
        message = text;
        messageError = error;
        messageTime = 3;
    }

    int getSelectedGame() const override {
        return selected;
    }
};

#endif
