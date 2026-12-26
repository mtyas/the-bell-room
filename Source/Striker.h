#pragma once

#include "Parameters.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace BellRoom
{

/** What a clapper brings to a strike besides setting the bell ringing: how long it touches the metal, which partials it wakes,
    the knock of its own body, and how it colours the first moment of the recordings */
struct StrikerSpec
{
    static constexpr int kKnocks = 4;

    float contactMs;
    float rolloff;    // how much a soft striker spares the upper partials
    float lift;       // how much a hard one favours them (as a power of the partial's ratio)
    float spark;      // the fast shine of the upper partials
    float flatness;   // the part of that shine that every partial gets, however weak it is in the bell
    float humShare;   // a light bead hardly moves the whole bell
    std::array<float, kKnocks> hertz, seconds, levels; // the striker's own body
    float bounceMs, bounce;                            // a light striker hops on the rim
    float recordingShelf;                              // dB above 2 kHz in the recordings, all through
    float recordingOnset;                              // dB above 2 kHz in the first moment, at full Impact
};

inline const StrikerSpec& getStrikerSpec(int clapperType) noexcept
{
    static constexpr std::array<StrikerSpec, 6> specs {{
        // Brass ball: round and warm, with a short "tonk"
        { 0.85f, 0.02f, 0.0f, 0.60f, 0.02f, 1.0f, { 1850.0f, 3100.0f, 4700.0f, 6900.0f }, { 0.016f, 0.011f, 0.008f, 0.005f }, { 1.0f, 0.75f, 0.45f, 0.20f }, 0.0f, 0.0f, 0.0f, 9.0f },
        // Hard steel: a bright, dense tick
        { 0.36f, 0.0f, 0.34f, 1.10f, 0.11f, 0.9f, { 4300.0f, 6900.0f, 9800.0f, 13200.0f }, { 0.012f, 0.010f, 0.007f, 0.005f }, { 0.85f, 1.0f, 0.80f, 0.55f }, 0.0f, 0.0f, 3.0f, 15.0f },
        // Soft felt: a thud, no edge at all
        { 4.80f, 0.55f, 0.0f, 0.0f, 0.0f, 1.15f, { 128.0f, 214.0f, 330.0f, 0.0f }, { 0.026f, 0.018f, 0.011f, 0.0f }, { 1.0f, 0.65f, 0.35f, 0.0f }, 0.0f, 0.0f, -11.0f, -4.0f },
        // Wood mallet: a hollow "tock"
        { 1.80f, 0.13f, 0.0f, 0.12f, 0.0f, 1.0f, { 610.0f, 1130.0f, 1780.0f, 2650.0f }, { 0.020f, 0.013f, 0.008f, 0.005f }, { 1.0f, 0.85f, 0.45f, 0.20f }, 0.0f, 0.0f, -5.0f, 3.0f },
        // Glass bead: thin and high, and it hops twice
        { 0.45f, 0.0f, 0.50f, 0.85f, 0.07f, 0.35f, { 6100.0f, 8700.0f, 11900.0f, 0.0f }, { 0.007f, 0.006f, 0.004f, 0.0f }, { 0.55f, 1.0f, 0.70f, 0.0f }, 17.0f, 0.55f, 1.5f, 11.0f },
        // Bowed swell: no knock
        { 35.0f, 0.14f, 0.0f, 0.0f, 0.0f, 1.0f, {}, {}, {}, 0.0f, 0.0f, 0.0f, 0.0f }
    }};
    return specs[static_cast<size_t>(std::clamp(clapperType, 0, 5))];
}

/** Impact from 0 to 1: the usual 35 % is where it always was, and from there to the top it really bites */
inline float getImpactGain(float level) noexcept
{
    return level <= 0.35f ? level : 0.35f + (level - 0.35f) * (1.0f + 2.6f * (level - 0.35f));
}

/** A few damped tones that a soft push sets off: no noise in it, so nothing of a snare drum */
template <int Size>
class KnockBank
{
public:
    void reset() noexcept { for (auto& t : tones) t = Tone(); active = false; }

    void setTone(int index, double hertz, double seconds, double sampleRate) noexcept
    {
        auto& t = tones[static_cast<size_t>(index)];
        const double w = 6.283185307179586 * hertz / sampleRate;
        t.on = hertz > 10.0 && hertz < sampleRate * 0.45 && seconds > 0.0;
        t.cos = static_cast<float>(std::cos(w));
        t.sin = static_cast<float>(std::sin(w));
        t.decay = static_cast<float>(std::exp(-1.0 / (std::max(0.0005, seconds * 0.4) * sampleRate)));
    }
    /** Spreads the push over some samples, as a real contact does */
    void push(int index, float level, float overSamples) noexcept
    {
        auto& t = tones[static_cast<size_t>(index)];
        if (!t.on || level == 0.0f)
            return;
        t.left = t.length = std::max(2, static_cast<int>(overSamples));
        t.level = level;
        active = true;
    }
    bool isActive() const noexcept { return active; }

    float process() noexcept
    {
        float sum = 0.0f, energy = 0.0f;
        bool pushing = false;
        for (auto& t : tones)
        {
            if (!t.on)
                continue;
            const float re = (t.re * t.cos - t.im * t.sin) * t.decay;
            const float im = (t.re * t.sin + t.im * t.cos) * t.decay;
            t.re = re;
            t.im = im;
            if (t.left > 0)
            {
                // A half sine turned with the tone, so that the full level arrives whatever the length of the push
                const float at = 1.0f - static_cast<float>(t.left--) / static_cast<float>(t.length);
                const float add = t.level * 1.5707963f * std::sin(3.1415927f * at) / static_cast<float>(t.length);
                const float size = std::hypot(t.re, t.im);
                if (size > 1.0e-6f) { t.re += add * t.re / size; t.im += add * t.im / size; }
                else t.re += add * 0.02f, t.im += add;
                pushing = true;
            }
            sum += t.re;
            energy += std::abs(t.re) + std::abs(t.im);
        }
        active = pushing || energy > 1.0e-6f;
        return sum;
    }

private:
    struct Tone { float re = 0.0f, im = 0.0f, cos = 1.0f, sin = 0.0f, decay = 0.99f, level = 0.0f; int left = 0, length = 1; bool on = false; };
    std::array<Tone, static_cast<size_t>(Size)> tones;
    bool active = false;
};

} // namespace BellRoom
