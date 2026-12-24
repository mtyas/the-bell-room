#pragma once

#include "Parameters.h"
#include <array>
#include <cmath>

namespace BellRoom
{

// A family of bells: which partials they have, how their size changes the sound, and how alike they are
struct BellSet
{
    const char* name;
    std::array<float, 12> ratios;
    std::array<float, 12> amps;
    float individualityCents; // how far each bell's partials stray from the family's
    bool hasTierce;           // the third partial is a minor/major third, so "Tierce" can move it

    // Used when the set is picked in the window: the rest of the sound
    int sampleBank;
    float sampleMix;
    int clapper;
    float modalDecay, sampleDecay, hfDamp, brightness, warbleDepth, warbleRate, clapperLevel, handDamp;
};

inline constexpr int kNumBellSets = 8;

/** index 1 to 8; 0 means the material picked in the Bell Forge */
inline const BellSet& getBellSet(int index) noexcept
{
    static constexpr std::array<BellSet, kNumBellSets> sets {{
        // Tuned so that the twelfth (3:1) sings over the fundamental
        { "English Handbells",
          { 0.50f, 1.00f, 3.00f, 4.62f, 6.21f, 8.10f, 9.95f, 11.9f, 13.9f, 16.0f, 18.2f, 20.5f },
          { 0.02f, 1.00f, 0.52f, 0.12f, 0.15f, 0.08f, 0.05f, 0.03f, 0.02f, 0.01f, 0.006f, 0.004f },
          4.0f, false, 0, 45.0f, 2, 4.4f, 4.5f, 46.0f, 52.0f, 18.0f, 1.8f, 30.0f, 55.0f },
        // Hum, prime, tierce, quint and nominal of a true-harmonic church bell
        { "Tower Bells",
          { 0.50f, 1.00f, 1.20f, 1.50f, 2.00f, 2.51f, 2.66f, 3.01f, 4.17f, 5.43f, 6.79f, 8.21f },
          { 0.62f, 0.60f, 0.75f, 0.20f, 1.00f, 0.25f, 0.20f, 0.60f, 0.40f, 0.25f, 0.14f, 0.08f },
          12.0f, true, 2, 25.0f, 1, 8.5f, 6.0f, 42.0f, 58.0f, 34.0f, 1.1f, 55.0f, 0.0f },
        { "Carillon",
          { 0.50f, 1.00f, 1.20f, 1.50f, 2.00f, 2.50f, 2.667f, 3.00f, 4.00f, 5.10f, 6.30f, 7.60f },
          { 0.50f, 0.80f, 0.78f, 0.15f, 0.90f, 0.20f, 0.15f, 0.45f, 0.30f, 0.15f, 0.08f, 0.04f },
          3.0f, true, 2, 15.0f, 0, 7.0f, 6.0f, 50.0f, 50.0f, 16.0f, 1.2f, 40.0f, 0.0f },
        // The modes of a tube; the ear hears the octave below the fourth one
        { "Orchestral Chimes",
          { 0.617f, 1.00f, 1.21f, 2.00f, 2.99f, 4.17f, 5.56f, 7.14f, 8.91f, 10.9f, 13.0f, 15.4f },
          { 0.25f, 0.35f, 0.45f, 1.00f, 0.90f, 0.60f, 0.35f, 0.20f, 0.10f, 0.05f, 0.03f, 0.02f },
          3.0f, false, 2, 0.0f, 3, 6.5f, 5.0f, 40.0f, 62.0f, 20.0f, 0.9f, 45.0f, 20.0f },
        { "Crystal Glasses",
          { 0.50f, 1.00f, 2.32f, 4.25f, 6.63f, 9.38f, 12.6f, 16.2f, 20.2f, 24.6f, 29.4f, 34.6f },
          { 0.0f, 1.00f, 0.34f, 0.19f, 0.10f, 0.05f, 0.02f, 0.01f, 0.006f, 0.003f, 0.002f, 0.001f },
          6.0f, false, 1, 35.0f, 4, 3.8f, 4.0f, 55.0f, 55.0f, 26.0f, 3.2f, 25.0f, 10.0f },
        { "Sleigh Bells",
          { 0.50f, 1.00f, 1.24f, 2.18f, 3.31f, 4.62f, 6.12f, 7.74f, 9.45f, 11.2f, 13.0f, 14.8f },
          { 0.0f, 0.80f, 0.48f, 0.65f, 0.70f, 0.58f, 0.45f, 0.36f, 0.25f, 0.18f, 0.12f, 0.08f },
          35.0f, false, 0, 0.0f, 1, 0.8f, 0.8f, 30.0f, 80.0f, 30.0f, 7.0f, 60.0f, 40.0f },
        // Folded sheet metal: two strong modes about a fifth apart that die away quickly
        { "Cowbells",
          { 0.50f, 1.00f, 1.504f, 2.10f, 2.72f, 3.53f, 4.34f, 5.31f, 6.52f, 7.90f, 9.33f, 10.9f },
          { 0.0f, 1.00f, 0.90f, 0.30f, 0.35f, 0.25f, 0.20f, 0.14f, 0.10f, 0.07f, 0.05f, 0.03f },
          25.0f, false, 2, 0.0f, 3, 0.55f, 0.6f, 38.0f, 60.0f, 12.0f, 5.0f, 65.0f, 30.0f },
        { "Temple Bowls",
          { 0.50f, 1.00f, 2.71f, 5.06f, 7.96f, 11.4f, 15.3f, 19.7f, 24.5f, 29.8f, 35.5f, 41.7f },
          { 0.04f, 1.00f, 0.58f, 0.34f, 0.14f, 0.06f, 0.03f, 0.015f, 0.008f, 0.004f, 0.002f, 0.001f },
          8.0f, false, 2, 10.0f, 2, 11.0f, 8.0f, 38.0f, 44.0f, 62.0f, 1.0f, 25.0f, 0.0f }
    }};
    return sets[static_cast<size_t>(std::clamp(index, 1, kNumBellSets) - 1)];
}

/** Every bell in a set is cast on its own: a fixed small offset for one partial of one bell */
inline float getBellOffsetCents(int set, int note, int partial, float range) noexcept
{
    uint32_t h = static_cast<uint32_t>(set * 73856093) ^ static_cast<uint32_t>(note * 19349663) ^ static_cast<uint32_t>(partial * 83492791);
    h = (h ^ (h >> 13)) * 0x5bd1e995u;
    h ^= h >> 15;
    return (static_cast<float>(h & 0xffff) / 32767.5f - 1.0f) * range;
}

/** The parameters as one note hears them, after its technique and the size of its bell */
inline ParamSnapshot shapeForNote(const ParamSnapshot& p, int midiNote, Technique technique, bool rungByMethod) noexcept
{
    ParamSnapshot s = p;

    if (p.sizeTracking > 0.0f)
    {
        // Octaves above C5: bigger bells ring longer, hum more and are struck by a heavier, slower clapper
        const float octaves = (static_cast<float>(midiNote + p.baseOctave * 12) - 72.0f) / 12.0f * p.sizeTracking;
        const float ring = std::exp2(-0.85f * octaves);
        s.modalDecay = std::clamp(p.modalDecay * ring, 0.08f, 30.0f);
        s.sampleDecay = std::clamp(p.sampleDecay * ring, 0.08f, 20.0f);
        s.humLevel = std::clamp(p.humLevel * std::exp2(-0.45f * octaves), 0.0f, 1.5f);
        s.hfDamp = std::clamp(p.hfDamp + 0.10f * octaves, 0.0f, 1.0f);
        s.contactScale = std::clamp(std::exp2(-0.5f * octaves), 0.35f, 3.0f);
    }

    auto single = [&s] { s.shakeSource = static_cast<int>(ShakeSource::SingleStrike); };
    auto soften = [&s](ClapperType c) { s.clapperType = static_cast<int>(c); s.strikeHardness *= 0.45f; };
    switch (technique)
    {
        case Technique::LetVibrate:     s.handDamp = 0.0f; break;
        case Technique::ThumbDamp:      s.ringLimit = 0.55f; single(); break;
        case Technique::Pluck:          s.ringLimit = 0.22f; s.contactScale *= 0.7f; s.noteLevel = 0.75f; single(); break;
        case Technique::Martellato:     s.ringLimit = 0.16f; s.tableThump = 1.0f; single(); break;
        case Technique::MartellatoLift: s.tableThump = 0.8f; s.noteLevel = 0.8f; single(); break;
        case Technique::Mallet:         soften(ClapperType::SoftFelt); single(); break;
        case Technique::MutedMallet:    soften(ClapperType::SoftFelt); s.ringLimit = 0.28f; s.tableThump = 0.3f; single(); break;
        case Technique::Echo:           s.echoes = true; single(); break;
        case Technique::TowerSwing:     s.dopplerAmount = std::max(s.dopplerAmount, 0.90f); s.dopplerRate = 0.55f; s.dopplerMix = 0.35f; single(); break;
        case Technique::Gyro:           s.dopplerAmount = std::max(s.dopplerAmount, 0.75f); s.dopplerRate = 1.7f; s.dopplerMix = -0.2f; single(); break;
        default: break;
    }

    if (rungByMethod)
    {
        // A bell rung in a tower sounds until its next blow
        single();
        s.handDamp = 0.0f;
    }

    if (s.ringLimit > 0.0f)
    {
        s.modalDecay = std::min(s.modalDecay, s.ringLimit);
        s.sampleDecay = std::min(s.sampleDecay, s.ringLimit);
    }
    return s;
}

} // namespace BellRoom
