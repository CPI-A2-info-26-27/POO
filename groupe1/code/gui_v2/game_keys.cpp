#ifndef GAME_KEYS_CPP
#define GAME_KEYS_CPP

#include <string>
#include "../gui/buttons.cpp"

enum class Pad { Up, Down, Left, Right, A, B, X, Y, Plus, Minus, L, ZL, R, ZR };
const int PAD_COUNT = 14;

// bouton de la console -> bouton de la manette virtuelle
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

enum class KeyKind { None, VirtualKey, Scancode, MouseLeft, MouseRight };

struct Key {
    KeyKind kind = KeyKind::None;
    unsigned short code = 0;
};

// touche windows (code virtuel)
inline Key vk(unsigned short code) { return {KeyKind::VirtualKey, code}; }
// touche par sa position sur le clavier (scancode)
inline Key place(unsigned short code) { return {KeyKind::Scancode, code}; }
// clic gauche
inline Key mouseLeft() { return {KeyKind::MouseLeft, 0}; }
// clic droit
inline Key mouseRight() { return {KeyKind::MouseRight, 0}; }

const unsigned short KEY_LEFT = 0x25, KEY_UP = 0x26, KEY_RIGHT = 0x27, KEY_DOWN = 0x28;
const unsigned short KEY_SPACE = 0x20, KEY_ENTER = 0x0D, KEY_ESCAPE = 0x1B, KEY_CTRL = 0xA2;

// touches a envoyer a chaque jeu externe
struct GameKeys {
    Key keys[PAD_COUNT];
    bool joystickToGame = false;

    Key& operator[](Pad p) { return keys[(int)p]; }
    // touche du jeu qui correspond a un bouton
    Key keyOf(Pad p) const { return keys[(int)p]; }
};

// chaque jeu a ses propres touches
inline GameKeys keysFor(const std::string& title) {
    GameKeys k;
    if (title == "SuperTuxKart") {
        k[Pad::A]     = vk('I');
        k[Pad::B]     = vk('K');
        k[Pad::Left]  = vk('J');
        k[Pad::Right] = vk('L');
        k[Pad::Up]    = vk('U');
        k[Pad::Down]  = vk('O');
        k[Pad::X]     = vk('G');
        k[Pad::Y]     = vk('T');
        k[Pad::L]     = vk('F');
        k[Pad::ZL]    = vk('F');
        k[Pad::R]     = vk('R');
        k[Pad::ZR]    = vk('R');
        k[Pad::Plus]  = vk('P');
        k[Pad::Minus] = vk('E');
    }
    else if (title == "SuperTux") {
        k[Pad::Left]  = vk(KEY_LEFT);
        k[Pad::Right] = vk(KEY_RIGHT);
        k[Pad::Up]    = vk(KEY_UP);
        k[Pad::Down]  = vk(KEY_DOWN);
        k[Pad::A]     = vk(KEY_SPACE);
        k[Pad::B]     = vk(KEY_SPACE);
        k[Pad::X]     = vk(KEY_CTRL);
        k[Pad::Y]     = vk(KEY_CTRL);
        k[Pad::L]     = vk(KEY_CTRL);
        k[Pad::R]     = vk(KEY_CTRL);
        k[Pad::Plus]  = vk(KEY_ESCAPE);
        k[Pad::Minus] = vk(KEY_ESCAPE);
    }
    else if (title == "Luanti") {
        k[Pad::Up]    = place(0x11);
        k[Pad::Down]  = place(0x1F);
        k[Pad::Left]  = place(0x1E);
        k[Pad::Right] = place(0x20);
        k[Pad::A]     = place(0x39);
        k[Pad::B]     = place(0x10);
        k[Pad::X]     = place(0x17);
        k[Pad::Y]     = place(0x17);
        k[Pad::ZR]    = mouseLeft();
        k[Pad::ZL]    = mouseRight();
        k[Pad::L]     = place(0x30);
        k[Pad::R]     = place(0x31);
        k[Pad::Minus] = place(0x2A);
        k[Pad::Plus]  = vk(KEY_ESCAPE);
    }
    else {
        k[Pad::Up] = vk(KEY_UP);
        k[Pad::Down] = vk(KEY_DOWN);
        k[Pad::Left] = vk(KEY_LEFT);
        k[Pad::Right] = vk(KEY_RIGHT);
        k[Pad::A] = vk(KEY_ENTER);
        k[Pad::B] = vk(KEY_ESCAPE);
        k[Pad::Plus] = vk(KEY_ESCAPE);
    }
    k.joystickToGame = false;
    return k;
}

#endif
