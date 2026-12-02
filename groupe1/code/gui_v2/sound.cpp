#ifndef SOUND_CPP
#define SOUND_CPP

#include <SFML/Audio.hpp>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <vector>

enum class Sfx { Tick, Select, Click, Clack, Chime, Launch, Error, COUNT };

// tous les sons sont generes par le code, aucun fichier audio
class SoundBank {
private:
    static const unsigned RATE = 44100;
    std::vector<sf::SoundBuffer> buffers;
    sf::SoundBuffer jingleBuffer;
    sf::SoundBuffer musicBuffer;
    sf::SoundBuffer blipBuffer;
    std::vector<sf::Sound> voices;
    size_t next = 0;
    sf::Sound jingle;
    sf::Sound music;
    sf::Sound blip;
    bool muted = false;

    // cree un son de duration secondes a partir d'une fonction d'onde
    static sf::SoundBuffer make(float duration, const std::function<float(float)>& wave) {
        std::vector<sf::Int16> samples((size_t)(duration * RATE));
        for (size_t i = 0; i < samples.size(); i++) {
            float v = wave((float)i / RATE);
            v = std::max(-1.f, std::min(1.f, v));
            samples[i] = (sf::Int16)(v * 12000);
        }
        sf::SoundBuffer b;
        b.loadFromSamples(samples.data(), samples.size(), 1, RATE);
        return b;
    }

    // onde carree (son de vieille console)
    static float square(float freq, float t) {
        return std::fmod(t * freq, 1.f) < 0.5f ? 1.f : -1.f;
    }

    // onde sinusoidale (son doux)
    static float sine(float freq, float t) {
        return std::sin(2 * 3.14159265f * freq * t);
    }

    // bruit (valeur au hasard)
    static float noise() {
        return std::rand() / (float)RAND_MAX * 2 - 1;
    }

    // fait baisser le volume avec le temps
    static float fadeOut(float t, float decay) {
        return std::exp(-t * decay);
    }

    // onde carree dont on choisit la largeur
    static float pulse(float freq, float t, float duty) {
        return std::fmod(t * freq, 1.f) < duty ? 1.f : -1.f;
    }

    // onde triangle
    static float triangle(float freq, float t) {
        float x = std::fmod(t * freq, 1.f);
        return x < 0.5f ? 4 * x - 1 : 3 - 4 * x;
    }

    // numero de note midi -> frequence en Hz
    static float noteFrequency(int note) {
        if (note == 0)
            return 0;
        return 440.f * std::pow(2.f, (note - 69) / 12.f);
    }

    // son de demarrage
    static sf::SoundBuffer makeJingle() {
        return make(2.8f, [](float t) {
            const float landing = 1.5f;
            if (t < landing) {
                float phase = 1200 * t - 300 * t * t;
                float volume = 0.12f * std::min(1.f, t * 4);
                return volume * std::sin(2 * 3.14159265f * phase);
            }
            float local = t - landing;
            const int notes[4] = {72, 76, 79, 84};
            int k = std::min(3, (int)(local / 0.09f));
            if (k < 3)
                return 0.35f * pulse(noteFrequency(notes[k]), t, 0.25f) * fadeOut(local - k * 0.09f, 15);
            float held = local - 3 * 0.09f;
            return (0.25f * pulse(noteFrequency(84), t, 0.25f) + 0.2f * pulse(noteFrequency(79), t, 0.5f)) *
                   fadeOut(held, 3.5f);
        });
    }

    // musique des menus, une note par case du tableau (0 = silence)
    static sf::SoundBuffer makeMusic() {
        static const int melody[64] = {
            69, 72, 76, 72, 74, 72, 69, 0,
            65, 69, 72, 69, 71, 72, 74, 0,
            76, 0, 76, 74, 72, 74, 76, 79,
            79, 0, 74, 0, 71, 74, 79, 0,
            81, 79, 76, 79, 81, 0, 76, 0,
            77, 76, 72, 76, 77, 0, 72, 0,
            74, 76, 79, 76, 74, 71, 67, 71,
            68, 71, 76, 0, 71, 68, 64, 0,
        };
        static const int bass[8] = {45, 41, 48, 43, 45, 41, 43, 40};
        const float eighth = 0.15f;

        return make(64 * eighth, [eighth](float t) {
            int k = std::min(63, (int)(t / eighth));
            float local = t - k * eighth;
            float value = 0;
            if (melody[k] != 0)
                value += 0.22f * pulse(noteFrequency(melody[k]), t, 0.25f) * fadeOut(local, 9);
            int b = bass[k / 8] + (k % 2 == 1 ? 12 : 0);
            value += 0.3f * triangle(noteFrequency(b), t) * (local < eighth * 0.8f ? 1.f : 0.f);
            if (k % 2 == 0)
                value += 0.12f * noise() * fadeOut(local, 150);
            return value;
        });
    }

    // petit bip
    static sf::SoundBuffer makeBlip() {
        return make(0.04f, [](float t) {
            return 0.4f * pulse(880, t, 0.5f) * fadeOut(t, 90);
        });
    }

    // constructeur : cree tous les sons
    SoundBank() {
        buffers.resize((size_t)Sfx::COUNT);
        buffers[(size_t)Sfx::Tick] = make(0.05f, [](float t) {
            return 0.6f * sine(1500, t) * fadeOut(t, 90);
        });
        buffers[(size_t)Sfx::Select] = make(0.18f, [](float t) {
            float f = t < 0.07f ? 880 : 1320;
            return 0.5f * sine(f, t) * fadeOut(std::fmod(t, 0.07f), 25);
        });
        buffers[(size_t)Sfx::Click] = make(0.06f, [](float t) {
            return (0.8f * noise() + 0.5f * square(2200, t)) * fadeOut(t, 120);
        });
        buffers[(size_t)Sfx::Clack] = make(0.15f, [](float t) {
            return (0.9f * noise() * fadeOut(t, 60) + 0.7f * sine(140, t) * fadeOut(t, 25));
        });
        buffers[(size_t)Sfx::Chime] = make(0.75f, [](float t) {
            const float notes[4] = {1047, 1319, 1568, 2093};
            int k = std::min(3, (int)(t / 0.08f));
            float local = t - k * 0.08f;
            return 0.35f * square(notes[k], t) * fadeOut(k == 3 ? local : 0, 5);
        });
        buffers[(size_t)Sfx::Launch] = make(0.45f, [](float t) {
            float f = 400 + 1800 * t;
            return 0.45f * sine(f, t) * (1 - t / 0.45f);
        });
        buffers[(size_t)Sfx::Error] = make(0.2f, [](float t) {
            return 0.35f * square(110, t) * fadeOut(t, 10);
        });
        voices.resize(8);

        jingleBuffer = makeJingle();
        musicBuffer = makeMusic();
        blipBuffer = makeBlip();
        jingle.setBuffer(jingleBuffer);
        music.setBuffer(musicBuffer);
        music.setLoop(true);
        music.setVolume(45);
        blip.setBuffer(blipBuffer);
        blip.setVolume(30);
    }

public:
    // une seule banque de sons pour tout le programme
    static SoundBank& get() {
        static SoundBank bank;
        return bank;
    }

    // joue un son (plusieurs sons peuvent se superposer)
    void play(Sfx s) {
        sf::Sound& v = voices[next];
        next = (next + 1) % voices.size();
        v.setBuffer(buffers[(size_t)s]);
        v.play();
    }

    // joue le son de demarrage
    void playJingle() {
        jingle.play();
    }

    // arrete le son de demarrage
    void stopJingle() {
        jingle.stop();
    }

    // lance la musique si elle ne tourne pas deja
    void startMusic() {
        if (music.getStatus() != sf::Sound::Playing)
            music.play();
    }

    // arrete la musique
    void stopMusic() {
        music.stop();
    }

    // joue le bip avec une hauteur donnee
    void playBlip(float pitch) {
        blip.setPitch(pitch);
        blip.play();
    }

    // coupe ou remet le son, renvoie true si le son est coupe
    bool toggleMute() {
        muted = !muted;
        sf::Listener::setGlobalVolume(muted ? 0.f : 100.f);
        return muted;
    }
};

// raccourci pour jouer un son
inline void playSound(Sfx s) {
    SoundBank::get().play(s);
}

#endif
