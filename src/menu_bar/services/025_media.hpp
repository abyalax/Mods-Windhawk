#pragma once
// The volume slider (islandPetSoundVolume, percent).
constexpr int kPetSoundVolumeMin = 0;
constexpr int kPetSoundVolumeMax = 100;
constexpr int kPetSoundVolumeDefault = 60;
constexpr int kPetSoundVolumeStep = 5;

// The volume as a gain.
float PetSoundGain(int volume) {
    return std::clamp(volume, 0, 100) / 100.0f;
}

// Samples: 16 bit, mono, kPetSoundRate.
constexpr int kPetSoundRate = 44100;
using PetPcm = std::vector<int16_t>;
using PetPcmPtr = std::shared_ptr<const PetPcm>;
// A file's sound is cut to this (it is an effect, not a song).
constexpr int kPetSoundSecondsMost = 8;
constexpr size_t kPetSoundFileMost = 32 * 1024 * 1024;

////////////////////////////////////////////////////////////////////////////////
// The synthesis: each sound is a few tones and bursts of noise (kPetTones,
// kPetNoises, from the sound design), all sent a little into a room, then
// trimmed and set to a level. Made once per sound when first needed.

// The room: the seconds it goes on after the last tone, how long it takes to
// fade, how much of it is heard, its level and its brightness.
constexpr double kPetSoundTail = 1.1;
constexpr double kPetRoomSeconds = 1.4;
constexpr float kPetRoomWet = 0.2f;
constexpr float kPetRoomGain = 0.6f;
constexpr float kPetRoomDamp = 0.42f;
// What goes to the room: from the tones and from the noise.
constexpr float kPetSendTone = 0.9f;
constexpr float kPetSendNoise = 0.6f;
// The stored level (the design's sounds, louder), the loudest a sound may
// be, and where the end of a sound is cut (a hair above silence).
constexpr float kPetSoundBoost = 2.4f;
constexpr float kPetSoundPeak = 0.9f;
constexpr float kPetSoundTrim = 2e-4f;

enum class PetOsc : unsigned char { Sine, Triangle, Saw };
// A tone: at `at` s, `dur` s long, a wave at `freq` Hz (sliding to `glide`,
// with a vibrato of `vib` Hz), an envelope of `attack` s then dying away,
// a bell partial of `bell` times its level, through a low-pass at `lp` Hz.
struct PetTone {
    unsigned char sound;
    PetOsc wave;
    float freq;
    float at;
    float dur;
    float vol;
    float attack;
    float glide;
    float bell;
    float lp;
    float vib;
};
// A burst of noise through a band-pass (or high-pass) filter at `freq` Hz
// (sweeping to `sweep`).
struct PetNoise {
    unsigned char sound;
    bool high;
    float at;
    float dur;
    float vol;
    float freq;
    float q;
    float sweep;
};
constexpr PetTone kPetTones[] = {
    {0, PetOsc::Sine, 880, 0, 0.7f, 0.22f, 0.005f, 0, 0.25f, 0, 0},
    {0, PetOsc::Sine, 1318.5f, 0.12f, 0.9f, 0.18f, 0.005f, 0, 0.2f, 0, 0},
    {1, PetOsc::Triangle, 330, 0.26f, 0.25f, 0.16f, 0.005f, 392, 0, 0, 0},
    {2, PetOsc::Sine, 620, 0, 0.16f, 0.22f, 0.005f, 260, 0, 0, 0},
    {2, PetOsc::Sine, 700, 0.17f, 0.16f, 0.18f, 0.005f, 300, 0, 0, 0},
    {2, PetOsc::Sine, 1180, 0.35f, 0.07f, 0.06f, 0.005f, 0, 0, 0, 0},
    {2, PetOsc::Sine, 1390, 0.41f, 0.07f, 0.06f, 0.005f, 0, 0, 0, 0},
    {2, PetOsc::Sine, 1040, 0.47f, 0.07f, 0.06f, 0.005f, 0, 0, 0, 0},
    {2, PetOsc::Sine, 1320, 0.53f, 0.07f, 0.06f, 0.005f, 0, 0, 0, 0},
    {3, PetOsc::Triangle, 523.25f, 0, 0.9f, 0.12f, 0.005f, 0, 0, 3200, 0},
    {3, PetOsc::Triangle, 659.25f, 0.09f, 0.9f, 0.12f, 0.005f, 0, 0, 3200, 0},
    {3, PetOsc::Triangle, 783.99f, 0.18f, 0.9f, 0.12f, 0.005f, 0, 0, 3200, 0},
    {3, PetOsc::Triangle, 1046.5f, 0.27f, 0.9f, 0.12f, 0.005f, 0, 0, 3200, 0},
    {4, PetOsc::Sine, 900, 0, 0.08f, 0.22f, 0.005f, 320, 0, 0, 0},
    {5, PetOsc::Saw, 110, 0, 0.45f, 0.14f, 0.005f, 0, 0, 420, 18},
    {5, PetOsc::Saw, 98, 0.05f, 0.45f, 0.1f, 0.005f, 0, 0, 380, 23},
    {6, PetOsc::Triangle, 440, 0, 0.18f, 0.14f, 0.005f, 0, 0, 0, 0},
    {6, PetOsc::Triangle, 370, 0.16f, 0.18f, 0.13f, 0.005f, 0, 0, 0, 0},
    {6, PetOsc::Triangle, 294, 0.32f, 0.4f, 0.13f, 0.005f, 262, 0, 0, 0},
    {7, PetOsc::Sine, 784, 0, 0.6f, 0.1f, 0.005f, 0, 0.2f, 0, 0},
    {7, PetOsc::Sine, 880, 0.055f, 0.6f, 0.1f, 0.005f, 0, 0.2f, 0, 0},
    {7, PetOsc::Sine, 1046.5f, 0.11f, 0.6f, 0.1f, 0.005f, 0, 0.2f, 0, 0},
    {7, PetOsc::Sine, 1318.5f, 0.165f, 0.6f, 0.1f, 0.005f, 0, 0.2f, 0, 0},
    {7, PetOsc::Sine, 1568, 0.22f, 0.6f, 0.1f, 0.005f, 0, 0.2f, 0, 0},
    {7, PetOsc::Sine, 2093, 0.275f, 0.6f, 0.1f, 0.005f, 0, 0.2f, 0, 0},
    {8, PetOsc::Sine, 300, 0, 0.16f, 0.2f, 0.005f, 950, 0, 0, 9},
    {9, PetOsc::Triangle, 520, 0, 0.8f, 0.1f, 0.005f, 240, 0, 1500, 0},
    {10, PetOsc::Sine, 400, 0, 0.3f, 0.08f, 0.005f, 700, 0, 0, 0},
    {12, PetOsc::Sine, 660, 0.3f, 0.2f, 0.08f, 0.005f, 0, 0, 0, 0},
    {13, PetOsc::Sine, 1046.5f, 0, 0.2f, 0.14f, 0.005f, 0, 0, 0, 0},
    {13, PetOsc::Sine, 784, 0.08f, 0.2f, 0.14f, 0.005f, 0, 0, 0, 0},
    {13, PetOsc::Sine, 523.25f, 0.16f, 0.2f, 0.14f, 0.005f, 0, 0, 0, 0},
    {13, PetOsc::Sine, 520, 0.3f, 0.18f, 0.2f, 0.005f, 220, 0, 0, 0},
    {15, PetOsc::Saw, 200, 0, 0.25f, 0.1f, 0.005f, 1300, 0, 2600, 0},
    {15, PetOsc::Sine, 1568, 0.22f, 0.4f, 0.08f, 0.005f, 0, 0.2f, 0, 0},
    {15, PetOsc::Sine, 2093, 0.28f, 0.4f, 0.08f, 0.005f, 0, 0.2f, 0, 0},
    {16, PetOsc::Sine, 420, 0, 0.09f, 0.2f, 0.005f, 0, 0, 0, 0},
    {16, PetOsc::Sine, 630, 0.1f, 0.12f, 0.2f, 0.005f, 0, 0, 0, 0},
    {17, PetOsc::Sine, 659.25f, 0, 0.3f, 0.15f, 0.005f, 0, 0, 0, 0},
    {17, PetOsc::Sine, 523.25f, 0.22f, 0.5f, 0.15f, 0.005f, 0, 0, 0, 0},
    {18, PetOsc::Sine, 523.25f, 0, 0.25f, 0.15f, 0.005f, 0, 0, 0, 0},
    {18, PetOsc::Sine, 783.99f, 0.16f, 0.45f, 0.15f, 0.005f, 0, 0, 0, 0},
    {19, PetOsc::Triangle, 783.99f, 0, 0.45f, 0.14f, 0.005f, 0, 0.15f, 0, 0},
    {20, PetOsc::Sine, 392, 0, 1.6f, 0.16f, 0.005f, 0, 0.35f, 0, 0},
    {20, PetOsc::Sine, 587.33f, 0.02f, 1.4f, 0.07f, 0.005f, 0, 0, 0, 0},
    {21, PetOsc::Sine, 1046.5f, 0, 0.35f, 0.16f, 0.005f, 0, 0.2f, 0, 0},
    {21, PetOsc::Sine, 1046.5f, 0.3f, 0.5f, 0.16f, 0.005f, 0, 0.2f, 0, 0},
    {22, PetOsc::Triangle, 660, 0, 0.18f, 0.14f, 0.005f, 0, 0, 0, 0},
    {23, PetOsc::Sine, 90, 0, 0.3f, 0.3f, 0.005f, 60, 0, 0, 0},
    {24, PetOsc::Triangle, 523.25f, 0, 0.5f, 0.14f, 0.005f, 0, 0, 0, 0},
    {24, PetOsc::Triangle, 659.25f, 0.1f, 0.5f, 0.14f, 0.005f, 0, 0, 0, 0},
    {24, PetOsc::Triangle, 783.99f, 0.2f, 0.5f, 0.14f, 0.005f, 0, 0, 0, 0},
    {24, PetOsc::Triangle, 1046.5f, 0.3f, 0.5f, 0.14f, 0.005f, 0, 0, 0, 0},
    {24, PetOsc::Sine, 1046.5f, 0.45f, 1, 0.12f, 0.005f, 0, 0.3f, 0, 0},
};
constexpr PetNoise kPetNoises[] = {
    {1, false, 0, 0.05f, 0.25f, 2400, 3, 0},
    {1, false, 0.09f, 0.05f, 0.22f, 2000, 3, 0},
    {1, false, 0.18f, 0.06f, 0.2f, 1700, 3, 0},
    {9, false, 0.1f, 0.6f, 0.05f, 800, 0.7f, 0},
    {10, false, 0.32f, 0.22f, 0.28f, 3200, 0.8f, 1200},
    {11, false, 0, 0.16f, 0.18f, 900, 1.2f, 3200},
    {11, false, 0.17f, 0.16f, 0.14f, 900, 1.2f, 3200},
    {12, false, 0, 0.32f, 0.18f, 700, 1, 2600},
    {14, true, 0, 0.02f, 0.35f, 5000, 1, 0},
    {14, true, 0.06f, 0.03f, 0.28f, 4000, 1, 0},
    {23, false, 0, 0.1f, 0.15f, 300, 0.7f, 0},
};

// A filter (a biquad, in the form that keeps its state small).
struct PetBiquad {
    enum Kind { LowPass, HighPass, BandPass };
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void Set(Kind kind, double freq, double q) {
        freq = std::clamp(freq, 20.0, kPetSoundRate * 0.45);
        const double w = 2 * kPi * freq / kPetSoundRate;
        const double c = std::cos(w);
        const double alpha = std::sin(w) / (2 * q);
        const double a0 = 1 + alpha;
        if (kind == LowPass) {
            b0 = (1 - c) / 2;
            b1 = 1 - c;
            b2 = (1 - c) / 2;
        } else if (kind == HighPass) {
            b0 = (1 + c) / 2;
            b1 = -(1 + c);
            b2 = (1 + c) / 2;
        } else {
            b0 = alpha;
            b1 = 0;
            b2 = -alpha;
        }
        b0 /= a0;
        b1 /= a0;
        b2 /= a0;
        a1 = -2 * c / a0;
        a2 = (1 - alpha) / a0;
    }
    double Process(double x) {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

// A tone added to the sound and to what goes to the room. A wave with its
// phase kept, its pitch gliding as the preview's did, an envelope that rises
// in `attack` s then falls to a thousandth in `dur` s.
void PetAddTone(const PetTone& tone,
                std::vector<float>* dry,
                std::vector<float>* send) {
    const size_t start = (size_t)std::lround(tone.at * kPetSoundRate);
    const size_t count = (size_t)(tone.dur * kPetSoundRate);
    const double hold = 0.8 * tone.dur;
    const double glide =
        tone.glide > 0 ? std::log((double)tone.glide / tone.freq) : 0;
    const double fall = std::log(0.0001 / tone.vol);
    PetBiquad filter;
    if (tone.lp > 0) {
        filter.Set(PetBiquad::LowPass, tone.lp, 1.1);
    }
    double phase = 0;
    for (size_t i = 0; i < count && start + i < dry->size(); i++) {
        const double time = (double)i / kPetSoundRate;
        double freq = tone.freq;
        if (tone.glide > 0) {
            freq = time < hold ? tone.freq * std::exp(glide * time / hold)
                               : tone.glide;
        }
        if (tone.vib > 0) {
            freq += tone.freq * 0.03 * std::sin(2 * kPi * tone.vib * time);
        }
        phase += 2 * kPi * freq / kPetSoundRate;
        double wave;
        if (tone.wave == PetOsc::Sine) {
            wave = std::sin(phase);
        } else {
            const double turns = phase / (2 * kPi);
            const double p = turns - std::floor(turns);
            if (tone.wave == PetOsc::Triangle) {
                wave = p < 0.25 ? 4 * p : p < 0.75 ? 2 - 4 * p : 4 * p - 4;
            } else {
                // A rising saw, its jump smoothed (PolyBLEP) so it doesn't
                // alias.
                const double step = freq / kPetSoundRate;
                wave = 2 * p - 1;
                if (p < step) {
                    const double x = p / step;
                    wave -= x + x - x * x - 1;
                } else if (p > 1 - step) {
                    const double x = (p - 1) / step;
                    wave -= x * x + x + x + 1;
                }
            }
        }
        const double level =
            time < tone.attack
                ? tone.vol * time / tone.attack
                : tone.vol *
                      std::exp(fall * (time - tone.attack) /
                               (tone.dur - tone.attack));
        double out = wave * level;
        if (tone.lp > 0) {
            out = filter.Process(out);
        }
        (*dry)[start + i] += (float)out;
        (*send)[start + i] += (float)(out * kPetSendTone);
    }
}

// White noise, the same every time for a sound (a small generator, seeded
// by the sound).
float PetNoiseNext(uint32_t* state) {
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return (float)*state / 2147483648.0f - 1.0f;
}

void PetAddNoise(const PetNoise& noise,
                 uint32_t* seed,
                 std::vector<float>* dry,
                 std::vector<float>* send) {
    const size_t start = (size_t)std::lround(noise.at * kPetSoundRate);
    const size_t count = (size_t)(noise.dur * kPetSoundRate);
    const double attack = std::min(0.02, (double)noise.dur / 4);
    const double fall = std::log(0.0001 / noise.vol);
    const double sweep =
        noise.sweep > 0 ? std::log((double)noise.sweep / noise.freq) : 0;
    PetBiquad filter;
    for (size_t i = 0; i < count && start + i < dry->size(); i++) {
        const double time = (double)i / kPetSoundRate;
        if (i % 16 == 0) {
            filter.Set(noise.high ? PetBiquad::HighPass : PetBiquad::BandPass,
                       noise.freq * std::exp(sweep * (double)i / (double)count),
                       noise.high ? 1.1 : noise.q);
        }
        const double level = time < attack
                                 ? noise.vol * time / attack
                                 : noise.vol * std::exp(fall * (time - attack) /
                                                        (noise.dur - attack));
        const float out =
            (float)(filter.Process(PetNoiseNext(seed)) * level);
        (*dry)[start + i] += out;
        (*send)[start + i] += out * kPetSendNoise;
    }
}

