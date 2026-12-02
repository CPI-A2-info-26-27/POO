#ifndef GAME_KEYS_CPP
#define GAME_KEYS_CPP

#include <string>
#include "../gui/buttons.cpp"

// V3 : quelle touche du clavier (ou quel clic) envoyer au jeu pour chaque bouton de la Switch.
// Les jeux ne connaissent pas notre console : ils ne comprennent que le clavier et la souris.
// On reprend la DISPOSITION des boutons des jeux Nintendo équivalents sur Switch
// (seulement quel bouton fait quoi : aucune image, aucun son, aucun nom n'est copié).

// Tous les boutons d'une Switch : ceux de la V1 (Button) + les 4 gâchettes du dessus.
enum class Pad { Up, Down, Left, Right, A, B, X, Y, Plus, Minus, L, ZL, R, ZR };
const int PAD_COUNT = 14;

// Un bouton de la V1 -> le même bouton dans Pad (START = +, SELECT = -).
inline Pad toPad(Button b) {
    switch (b) {
        case Button::Up:     return Pad::Up;
        case Button::Down:   return Pad::Down;
        case Button::Left:   return Pad::Left;
        case Button::Right:  return Pad::Right;
        case Button::A:      return Pad::A;
        case Button::B:      return Pad::B;
        case Button::X:      return Pad::X;
        case Button::Y:      return Pad::Y;
        case Button::Start:  return Pad::Plus;
        case Button::Select: return Pad::Minus;
    }
    return Pad::A;
}

// Ce qu'un bouton envoie au jeu.
//   VirtualKey : une touche désignée par son nom pour Windows (flèches, Espace, F13...)
//   Scancode   : une touche désignée par sa PLACE sur le clavier (pour Luanti, qui lit les
//                places : la touche "W" du QWERTY est le "Z" de ton clavier AZERTY)
//   MouseLeft / MouseRight : un clic de souris
enum class KeyKind { None, VirtualKey, Scancode, MouseLeft, MouseRight };

struct Key {
    KeyKind kind = KeyKind::None;
    unsigned short code = 0;
};

inline Key vk(unsigned short code) { return {KeyKind::VirtualKey, code}; }
inline Key place(unsigned short code) { return {KeyKind::Scancode, code}; }
inline Key mouseLeft() { return {KeyKind::MouseLeft, 0}; }
inline Key mouseRight() { return {KeyKind::MouseRight, 0}; }

// Codes Windows utilisés (en nombres, pour que ce fichier ne dépende pas de windows.h)
const unsigned short KEY_LEFT = 0x25, KEY_UP = 0x26, KEY_RIGHT = 0x27, KEY_DOWN = 0x28;
const unsigned short KEY_SPACE = 0x20, KEY_ENTER = 0x0D, KEY_ESCAPE = 0x1B, KEY_CTRL = 0xA2;

// La table d'un jeu : une touche par bouton.
struct GameKeys {
    Key keys[PAD_COUNT];
    bool joystickToGame = false;   // la vraie manette passe-t-elle par joyKeys ? (voir app.cpp)
    // V3 : touches envoyées quand on appuie sur un bouton de la VRAIE manette (Joy-Con)
    // pendant le jeu, pour les boutons que le jeu ne comprend pas tout seul.
    // Vide pour la plupart des jeux : ils lisent la manette eux-mêmes.
    Key joyKeys[PAD_COUNT];

    Key& operator[](Pad p) { return keys[(int)p]; }
    Key keyOf(Pad p) const { return keys[(int)p]; }
    Key joyKeyOf(Pad p) const { return joyKeys[(int)p]; }
};

inline GameKeys keysFor(const std::string& title) {
    GameKeys k;
    if (title == "SuperTuxKart") {
        // Disposition de Mario Kart 8 Deluxe.
        // SuperTuxKart ne peut avoir qu'une touche par action dans sa configuration clavier
        // (et Haut = accélérer = monter dans les menus). On lui a donc ajouté une 2e
        // configuration clavier "Console" (voir input.xml de SuperTuxKart), sur des lettres
        // que ta configuration normale n'utilise pas : comme ça, A accélère en course ET
        // valide dans les menus. (Les touches F13 à F24 essayées avant n'arrivaient pas toutes.)
        k[Pad::A]     = vk('I');            // A : accélérer / valider
        k[Pad::B]     = vk('K');            // B : freiner, reculer / retour
        k[Pad::Left]  = vk('J');            // croix gauche : tourner à gauche
        k[Pad::Right] = vk('L');            // croix droite : tourner à droite
        k[Pad::Up]    = vk('U');            // croix haut : monter dans les menus
        k[Pad::Down]  = vk('O');            // croix bas : descendre dans les menus
        k[Pad::X]     = vk('G');            // X : regarder derrière
        k[Pad::Y]     = vk('T');            // Y : nitro (pas de nitro dans Mario Kart : bouton libre)
        k[Pad::L]     = vk('F');            // L : utiliser l'objet
        k[Pad::ZL]    = vk('F');            // ZL : utiliser l'objet
        k[Pad::R]     = vk('R');            // R : sauter / déraper
        k[Pad::ZR]    = vk('R');            // ZR : sauter / déraper
        k[Pad::Plus]  = vk('P');            // + : pause
        k[Pad::Minus] = vk('E');            // - : se faire secourir (remis sur la piste)
    }
    else if (title == "SuperTux") {
        // Disposition des jeux Mario en 2D sur Switch.
        k[Pad::Left]  = vk(KEY_LEFT);       // croix : se déplacer
        k[Pad::Right] = vk(KEY_RIGHT);
        k[Pad::Up]    = vk(KEY_UP);         // croix haut : regarder en haut / entrer dans une porte
        k[Pad::Down]  = vk(KEY_DOWN);       // croix bas : s'accroupir
        k[Pad::A]     = vk(KEY_SPACE);      // A : sauter (et valider dans les menus)
                                            // (pas Entrée : en jeu, Entrée met SuperTux en pause)
        k[Pad::B]     = vk(KEY_SPACE);      // B : sauter
        k[Pad::X]     = vk(KEY_CTRL);       // X : courir / lancer une boule de feu
        k[Pad::Y]     = vk(KEY_CTRL);       // Y : courir / lancer une boule de feu
        k[Pad::L]     = vk(KEY_CTRL);       // L et R : courir aussi
        k[Pad::R]     = vk(KEY_CTRL);
        k[Pad::Plus]  = vk(KEY_ESCAPE);     // + : pause (et retour dans les menus)
        k[Pad::Minus] = vk(KEY_ESCAPE);     // - : pause aussi
    }
    else if (title == "Luanti") {
        // Disposition de Minecraft sur Switch. Luanti lit la PLACE des touches (scancodes) :
        // 0x11 = W, 0x1E = A, 0x1F = S, 0x20 = D sur un clavier QWERTY (Z Q S D en AZERTY).
        k[Pad::Up]    = place(0x11);        // croix haut : avancer
        k[Pad::Down]  = place(0x1F);        // croix bas : reculer
        k[Pad::Left]  = place(0x1E);        // croix gauche : aller à gauche
        k[Pad::Right] = place(0x20);        // croix droite : aller à droite
        k[Pad::A]     = place(0x39);        // A : sauter (Espace)
        k[Pad::B]     = place(0x10);        // B : lâcher l'objet (touche Q du QWERTY, A en AZERTY)
        k[Pad::X]     = place(0x17);        // X : inventaire (touche I)
        k[Pad::Y]     = place(0x17);        // Y : inventaire aussi (on y fabrique les objets)
        k[Pad::ZR]    = mouseLeft();        // ZR : attaquer / casser
        k[Pad::ZL]    = mouseRight();       // ZL : utiliser / poser
        k[Pad::L]     = place(0x30);        // L : objet précédent de la barre (touche B)
        k[Pad::R]     = place(0x31);        // R : objet suivant de la barre (touche N)
        k[Pad::Minus] = place(0x2A);        // - : s'accroupir (Maj gauche)
        k[Pad::Plus]  = vk(KEY_ESCAPE);     // + : pause / menu
    }
    else {
        // Jeu inconnu : les touches les plus courantes
        k[Pad::Up] = vk(KEY_UP);
        k[Pad::Down] = vk(KEY_DOWN);
        k[Pad::Left] = vk(KEY_LEFT);
        k[Pad::Right] = vk(KEY_RIGHT);
        k[Pad::A] = vk(KEY_ENTER);
        k[Pad::B] = vk(KEY_ESCAPE);
        k[Pad::Plus] = vk(KEY_ESCAPE);
    }
    // Les 3 jeux savent lire eux-mêmes une manette : la vraie Joy-Con n'a en général pas
    // besoin de passer par nous (sinon chaque bouton compterait deux fois).
    k.joystickToGame = false;
    if (title == "SuperTux") {
        // SuperTux lit la manette lui-même, mais avec des boutons fixés dans son code :
        // B = sauter, Y = courir / lancer, et A et X ne font rien en jeu. Pour avoir les
        // touches d'un vrai Mario, notre console complète avec le clavier SuperTux :
        k.joystickToGame = true;
        k.joyKeys[(int)Pad::A] = vk(KEY_SPACE);   // A (Joy-Con) : sauter, comme B
        k.joyKeys[(int)Pad::X] = vk(KEY_CTRL);    // X (Joy-Con) : courir / lancer, comme Y (tenu = courir)
    }
    return k;
}

#endif
