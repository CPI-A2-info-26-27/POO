#ifndef SOUND_CPP
#define SOUND_CPP

#include <SFML/Audio.hpp>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <vector>

// Les bruitages des accueils. Aucun fichier audio : chaque son est CALCULÉ
// échantillon par échantillon (une onde carrée ou sinusoïdale, du bruit...),
// comme le faisaient les puces sonores des vieilles consoles.
enum class Sfx { Tick, Select, Click, Clack, Chime, Launch, Error, COUNT };

class SoundBank {
private:
    static const unsigned RATE = 44100;               // échantillons par seconde
    std::vector<sf::SoundBuffer> buffers;
    std::vector<sf::Sound> voices;                     // plusieurs sons peuvent se superposer
    size_t next = 0;

    // Fabrique un son de "duration" secondes : wave(t) donne la valeur (-1..1) à l'instant t.
    static sf::SoundBuffer make(float duration, const std::function<float(float)>& wave) {
        std::vector<sf::Int16> samples((size_t)(duration * RATE));
        for (size_t i = 0; i < samples.size(); i++) {
            float v = wave((float)i / RATE);
            v = std::max(-1.f, std::min(1.f, v));
            samples[i] = (sf::Int16)(v * 12000);       // volume raisonnable
        }
        sf::SoundBuffer b;
        b.loadFromSamples(samples.data(), samples.size(), 1, RATE);
        return b;
    }

    // Les formes d'onde de base
    static float square(float freq, float t) {
        return std::fmod(t * freq, 1.f) < 0.5f ? 1.f : -1.f;
    }

    static float sine(float freq, float t) {
        return std::sin(2 * 3.14159265f * freq * t);
    }

    static float noise() {
        return std::rand() / (float)RAND_MAX * 2 - 1;
    }

    // Enveloppe : le son s'éteint de façon exponentielle (vitesse "decay").
    static float fadeOut(float t, float decay) {
        return std::exp(-t * decay);
    }

    SoundBank() {
        buffers.resize((size_t)Sfx::COUNT);
        // Tick : petit "tic" de déplacement dans un menu
        buffers[(size_t)Sfx::Tick] = make(0.05f, [](float t) {
            return 0.6f * sine(1500, t) * fadeOut(t, 90);
        });
        // Select : deux notes montantes (valider)
        buffers[(size_t)Sfx::Select] = make(0.18f, [](float t) {
            float f = t < 0.07f ? 880 : 1320;
            return 0.5f * sine(f, t) * fadeOut(std::fmod(t, 0.07f), 25);
        });
        // Click : déclic plastique (Joy-Con qui s'accroche, interrupteur)
        buffers[(size_t)Sfx::Click] = make(0.06f, [](float t) {
            return (0.8f * noise() + 0.5f * square(2200, t)) * fadeOut(t, 120);
        });
        // Clack : la cartouche touche le fond de la fente (son plus grave et plus long)
        buffers[(size_t)Sfx::Clack] = make(0.15f, [](float t) {
            return (0.9f * noise() * fadeOut(t, 60) + 0.7f * sine(140, t) * fadeOut(t, 25));
        });
        // Chime : petit arpège à onde carrée à l'allumage (do, mi, sol, do aigu)
        buffers[(size_t)Sfx::Chime] = make(0.75f, [](float t) {
            const float notes[4] = {1047, 1319, 1568, 2093};
            int k = std::min(3, (int)(t / 0.08f));
            float local = t - k * 0.08f;
            return 0.35f * square(notes[k], t) * fadeOut(k == 3 ? local : 0, 5);
        });
        // Launch : glissando montant (lancement d'un jeu)
        buffers[(size_t)Sfx::Launch] = make(0.45f, [](float t) {
            float f = 400 + 1800 * t;                  // la note monte
            return 0.45f * sine(f, t) * (1 - t / 0.45f);
        });
        // Error : petit "bzz" grave (action impossible)
        buffers[(size_t)Sfx::Error] = make(0.2f, [](float t) {
            return 0.35f * square(110, t) * fadeOut(t, 10);
        });
        voices.resize(8);
    }

public:
    // Une seule banque de sons pour tout le programme (créée au premier son joué).
    static SoundBank& get() {
        static SoundBank bank;
        return bank;
    }

    void play(Sfx s) {
        sf::Sound& v = voices[next];
        next = (next + 1) % voices.size();
        v.setBuffer(buffers[(size_t)s]);
        v.play();
    }
};

// Raccourci : playSound(Sfx::Tick);
inline void playSound(Sfx s) {
    SoundBank::get().play(s);
}

#endif
