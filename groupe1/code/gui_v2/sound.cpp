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
    // V3 : les sons du jeu de la vie (déclarés AVANT les sf::Sound qui les jouent,
    // car un son ne doit pas survivre à sa mémoire tampon)
    sf::SoundBuffer jingleBuffer;                      // jingle de l'écran CONWAY
    sf::SoundBuffer musicBuffer;                       // musique du menu (en boucle)
    sf::SoundBuffer blipBuffer;                        // bip d'une génération
    std::vector<sf::Sound> voices;                     // plusieurs sons peuvent se superposer
    size_t next = 0;
    sf::Sound jingle;                                  // V3 : chacun sa "voix", pour pouvoir
    sf::Sound music;                                   //      l'arrêter ou changer sa hauteur
    sf::Sound blip;
    bool muted = false;                                // V3 : touche M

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

    // ----- V3 : les sons du jeu de la vie -----

    // Onde "pulse" : une onde carrée dont la partie haute ne dure qu'une fraction
    // (duty) de la période. Avec duty = 0.25, on obtient le son typique des
    // consoles 8 bits, plus fin que l'onde carrée normale (duty = 0.5).
    static float pulse(float freq, float t, float duty) {
        return std::fmod(t * freq, 1.f) < duty ? 1.f : -1.f;
    }

    // Onde triangle : monte puis descend en ligne droite. Son doux, utilisé pour la basse.
    static float triangle(float freq, float t) {
        float x = std::fmod(t * freq, 1.f);            // position dans la période (0..1)
        return x < 0.5f ? 4 * x - 1 : 3 - 4 * x;
    }

    // Fréquence d'une note, donnée par son numéro MIDI (69 = la 440 Hz).
    // Chaque demi-ton multiplie la fréquence par 2^(1/12) ; 0 = silence.
    static float noteFrequency(int note) {
        if (note == 0)
            return 0;
        return 440.f * std::pow(2.f, (note - 69) / 12.f);
    }

    // Jingle de l'écran CONWAY (2,8 s, la durée de l'écran) :
    //   - pendant que le logo descend (1,5 s), une note douce qui glisse vers le grave ;
    //   - quand il s'arrête, un petit arpège (do, mi, sol, do) puis un accord qui s'éteint.
    static sf::SoundBuffer makeJingle() {
        return make(2.8f, [](float t) {
            const float landing = 1.5f;                 // moment où le logo s'arrête
            if (t < landing) {
                // La fréquence passe de 1200 Hz à 300 Hz. Pour une glissade propre,
                // on calcule la phase : 1200 t - 300 t² (sa dérivée = 1200 - 600 t).
                float phase = 1200 * t - 300 * t * t;
                float volume = 0.12f * std::min(1.f, t * 4);     // apparaît doucement
                return volume * std::sin(2 * 3.14159265f * phase);
            }
            float local = t - landing;
            const int notes[4] = {72, 76, 79, 84};      // do, mi, sol, do aigu
            int k = std::min(3, (int)(local / 0.09f));  // une note toutes les 0,09 s
            if (k < 3)                                   // les 3 premières : courtes
                return 0.35f * pulse(noteFrequency(notes[k]), t, 0.25f) * fadeOut(local - k * 0.09f, 15);
            // La dernière : do aigu + sol en dessous (un accord), qui s'éteint lentement
            float held = local - 3 * 0.09f;
            return (0.25f * pulse(noteFrequency(84), t, 0.25f) + 0.2f * pulse(noteFrequency(79), t, 0.5f)) *
                   fadeOut(held, 3.5f);
        });
    }

    // Musique du menu : 8 mesures de 8 croches, jouées en boucle (9,6 s).
    // Une mélodie (onde pulse), une basse (triangle) et un petit "tchk" de batterie
    // (bruit très court) sur chaque temps. Composée pour ce projet.
    static sf::SoundBuffer makeMusic() {
        // Mélodie : un numéro de note MIDI par croche, 0 = silence.
        static const int melody[64] = {
            69, 72, 76, 72, 74, 72, 69, 0,    // la mineur
            65, 69, 72, 69, 71, 72, 74, 0,    // fa
            76, 0, 76, 74, 72, 74, 76, 79,    // do
            79, 0, 74, 0, 71, 74, 79, 0,      // sol
            81, 79, 76, 79, 81, 0, 76, 0,     // la mineur
            77, 76, 72, 76, 77, 0, 72, 0,     // fa
            74, 76, 79, 76, 74, 71, 67, 71,   // sol
            68, 71, 76, 0, 71, 68, 64, 0,     // mi (qui ramène au la mineur du début)
        };
        // Basse : une note grave par mesure (la, fa, do, sol, la, fa, sol, mi).
        static const int bass[8] = {45, 41, 48, 43, 45, 41, 43, 40};
        const float eighth = 0.15f;                    // durée d'une croche (en secondes)

        return make(64 * eighth, [eighth](float t) {
            int k = std::min(63, (int)(t / eighth));   // numéro de la croche
            float local = t - k * eighth;              // temps depuis le début de la croche
            float value = 0;
            // Mélodie : chaque note est un peu détachée (elle s'éteint vite)
            if (melody[k] != 0)
                value += 0.22f * pulse(noteFrequency(melody[k]), t, 0.25f) * fadeOut(local, 9);
            // Basse : la note de la mesure, une octave plus haut une croche sur deux
            int b = bass[k / 8] + (k % 2 == 1 ? 12 : 0);
            value += 0.3f * triangle(noteFrequency(b), t) * (local < eighth * 0.8f ? 1.f : 0.f);
            // Batterie : un "tchk" de bruit sur chaque temps (toutes les 2 croches)
            if (k % 2 == 0)
                value += 0.12f * noise() * fadeOut(local, 150);
            return value;
        });
    }

    // Bip d'une génération : très court et doux. Sa hauteur est changée à chaque
    // génération (setPitch) selon le nombre de cellules vivantes.
    static sf::SoundBuffer makeBlip() {
        return make(0.04f, [](float t) {
            return 0.4f * pulse(880, t, 0.5f) * fadeOut(t, 90);
        });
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

        // V3 : les sons du jeu de la vie
        jingleBuffer = makeJingle();
        musicBuffer = makeMusic();
        blipBuffer = makeBlip();
        jingle.setBuffer(jingleBuffer);
        music.setBuffer(musicBuffer);
        music.setLoop(true);                           // la musique recommence à la fin
        music.setVolume(45);                           // en fond : plus bas que les bruitages
        blip.setBuffer(blipBuffer);
        blip.setVolume(30);                            // bips discrets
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

    // ----- V3 : jeu de la vie -----

    void playJingle() {
        jingle.play();                                 // repart du début
    }

    void stopJingle() {
        jingle.stop();
    }

    // Lance la musique du menu, sauf si elle tourne déjà
    // (elle continue quand on passe du menu aux réglages, sans recommencer).
    void startMusic() {
        if (music.getStatus() != sf::Sound::Playing)
            music.play();
    }

    void stopMusic() {
        music.stop();
    }

    // Un bip ; pitch = 1 pour la hauteur normale, 2 pour une octave au-dessus.
    void playBlip(float pitch) {
        blip.setPitch(pitch);
        blip.play();
    }

    // Touche M : coupe ou remet TOUS les sons. Le "Listener" de SFML est
    // l'oreille qui écoute tous les sons : on règle son volume général.
    // Renvoie true si le son est maintenant coupé.
    bool toggleMute() {
        muted = !muted;
        sf::Listener::setGlobalVolume(muted ? 0.f : 100.f);
        return muted;
    }
};

// Raccourci : playSound(Sfx::Tick);
inline void playSound(Sfx s) {
    SoundBank::get().play(s);
}

#endif
