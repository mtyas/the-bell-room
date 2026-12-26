#pragma once

#include "BellSets.h"
#include <juce_core/juce_core.h>
#include <vector>
#include <map>
#include <string>

namespace BellRoom
{

struct PresetEntry
{
    juce::String name;
    juce::String category;
    juce::String visualMaterial; // "brass", "crystal", "bronze", "tibetan_gold", "dark_iron", "sleigh_silver", "celestial"
    std::map<std::string, float> values; // plain values keyed by ParamID
    juce::String note; // one or two sentences for the browser
};

/** What a set of bells changes besides its partials */
inline std::map<std::string, float> getBellSetValues(int index)
{
    const auto& set = getBellSet(index);
    std::map<std::string, float> values {
        { ParamIDs::bellSet, static_cast<float>(index) }, { ParamIDs::sizeTracking, 100.0f },
        { ParamIDs::sampleBank, static_cast<float>(set.sampleBank) }, { ParamIDs::sampleMix, set.sampleMix },
        { ParamIDs::clapperType, static_cast<float>(set.clapper) }, { ParamIDs::clapperLevel, set.clapperLevel },
        { ParamIDs::modalDecay, set.modalDecay }, { ParamIDs::sampleDecay, set.sampleDecay }, { ParamIDs::hfDamp, set.hfDamp },
        { ParamIDs::brightness, set.brightness }, { ParamIDs::warbleDepth, set.warbleDepth }, { ParamIDs::warbleRate, set.warbleRate },
        { ParamIDs::handDamp, set.handDamp }, { ParamIDs::humLevel, 66.7f }, { ParamIDs::inharmonicity, 1.0f }, { ParamIDs::tierceTune, 0.0f }
    };
    for (const auto* id : ParamIDs::partialIDs)
        values[id] = 100.0f;
    return values;
}

} // namespace BellRoom

#include "NewPresets.h"

namespace BellRoom
{

inline const char* const kFirstPresets = "Version 1"; // the category of the 24 presets that came with the first version

inline const std::vector<PresetEntry>& getFactoryPresets()
{
    static const std::vector<PresetEntry> presets = []
    {
        std::vector<PresetEntry> list = {
        {
            "Classic Bell Room (Vel Shake)", "Handbells", "brass",
            {
                { ParamIDs::masterGain, 78.0f }, { ParamIDs::shakeSource, 1.0f }, { ParamIDs::shakeAlgo, 0.0f },
                { ParamIDs::shakeRate, 7.5f }, { ParamIDs::shakeMaxCount, 8.0f }, { ParamIDs::shakeIntensity, 75.0f },
                { ParamIDs::shakeHumanize, 22.0f }, { ParamIDs::shakeTaper, -35.0f }, { ParamIDs::handDamp, 15.0f },
                { ParamIDs::sampleBank, 0.0f }, { ParamIDs::sampleMix, 62.0f }, { ParamIDs::strikeHardness, 50.0f },
                { ParamIDs::sampleDecay, 4.5f }, { ParamIDs::materialPreset, 0.0f }, { ParamIDs::inharmonicity, 1.00f },
                { ParamIDs::tierceTune, 0.0f }, { ParamIDs::humLevel, 35.0f }, { ParamIDs::brightness, 55.0f },
                { ParamIDs::warbleDepth, 25.0f }, { ParamIDs::warbleRate, 2.4f }, { ParamIDs::modalDecay, 4.2f },
                { ParamIDs::hfDamp, 45.0f }, { ParamIDs::pitchDrop, -8.0f },
                { ParamIDs::partial1, 35.0f }, { ParamIDs::partial2, 100.0f }, { ParamIDs::partial3, 42.0f }, { ParamIDs::partial4, 39.0f },
                { ParamIDs::partial5, 18.0f }, { ParamIDs::partial6, 13.0f }, { ParamIDs::partial7, 9.0f }, { ParamIDs::partial8, 6.0f },
                { ParamIDs::clapperType, 0.0f }, { ParamIDs::clapperLevel, 35.0f }, { ParamIDs::attackMs, 2.0f },
                { ParamIDs::jingleAmount, 12.0f }, { ParamIDs::sympathy, 20.0f },
                { ParamIDs::filterMode, 0.0f }, { ParamIDs::filterCutoff, 16000.0f }, { ParamIDs::filterRes, 10.0f },
                { ParamIDs::filterVel, 35.0f }, { ParamIDs::saturation, 10.0f }, { ParamIDs::stereoWidth, 100.0f },
                { ParamIDs::reverbMix, 35.0f }, { ParamIDs::reverbSize, 55.0f }, { ParamIDs::reverbDecay, 2.4f },
                { ParamIDs::reverbDamp, 40.0f }, { ParamIDs::reverbPredelay, 12.0f }, { ParamIDs::reverbShimmer, 0.0f },
                { ParamIDs::dopplerAmount, 28.0f }, { ParamIDs::dopplerRate, 2.2f }, { ParamIDs::dopplerMix, 0.0f },
                { ParamIDs::micDistance, 1.35f }, { ParamIDs::micConfig, 1.0f }, { ParamIDs::roomSurface, 0.0f }
            }
        },
        {
            "Crystal Goblet (Poly AT)", "Crystal", "crystal",
            {
                { ParamIDs::masterGain, 76.0f }, { ParamIDs::shakeSource, 3.0f }, { ParamIDs::shakeAlgo, 2.0f },
                { ParamIDs::shakeRate, 9.5f }, { ParamIDs::shakeMaxCount, 12.0f }, { ParamIDs::shakeIntensity, 82.0f },
                { ParamIDs::shakeHumanize, 14.0f }, { ParamIDs::shakeTaper, -15.0f }, { ParamIDs::handDamp, 8.0f },
                { ParamIDs::sampleBank, 1.0f }, { ParamIDs::sampleMix, 55.0f }, { ParamIDs::strikeHardness, 45.0f },
                { ParamIDs::sampleDecay, 5.2f }, { ParamIDs::materialPreset, 1.0f }, { ParamIDs::inharmonicity, 0.96f },
                { ParamIDs::tierceTune, 0.45f }, { ParamIDs::humLevel, 15.0f }, { ParamIDs::brightness, 78.0f },
                { ParamIDs::warbleDepth, 42.0f }, { ParamIDs::warbleRate, 3.8f }, { ParamIDs::modalDecay, 5.4f },
                { ParamIDs::hfDamp, 28.0f }, { ParamIDs::pitchDrop, 4.0f },
                { ParamIDs::partial1, 15.0f }, { ParamIDs::partial2, 100.0f }, { ParamIDs::partial3, 30.0f }, { ParamIDs::partial4, 24.0f },
                { ParamIDs::partial5, 16.0f }, { ParamIDs::partial6, 12.0f }, { ParamIDs::partial7, 10.0f }, { ParamIDs::partial8, 8.0f },
                { ParamIDs::clapperType, 4.0f }, { ParamIDs::clapperLevel, 28.0f }, { ParamIDs::attackMs, 1.2f },
                { ParamIDs::jingleAmount, 6.0f }, { ParamIDs::sympathy, 32.0f },
                { ParamIDs::filterMode, 0.0f }, { ParamIDs::filterCutoff, 18500.0f }, { ParamIDs::filterRes, 14.0f },
                { ParamIDs::filterVel, 25.0f }, { ParamIDs::saturation, 4.0f }, { ParamIDs::stereoWidth, 115.0f },
                { ParamIDs::reverbMix, 44.0f }, { ParamIDs::reverbSize, 68.0f }, { ParamIDs::reverbDecay, 3.6f },
                { ParamIDs::reverbDamp, 25.0f }, { ParamIDs::reverbPredelay, 18.0f }, { ParamIDs::reverbShimmer, 18.0f }
            }
        },
        {
            "Cast Church Bronze (Mod Wheel)", "Bronze", "bronze",
            {
                { ParamIDs::masterGain, 80.0f }, { ParamIDs::shakeSource, 2.0f }, { ParamIDs::shakeAlgo, 1.0f },
                { ParamIDs::shakeRate, 5.8f }, { ParamIDs::shakeMaxCount, 10.0f }, { ParamIDs::shakeIntensity, 88.0f },
                { ParamIDs::shakeHumanize, 28.0f }, { ParamIDs::shakeTaper, -25.0f }, { ParamIDs::handDamp, 5.0f },
                { ParamIDs::sampleBank, 2.0f }, { ParamIDs::sampleMix, 58.0f }, { ParamIDs::strikeHardness, 62.0f },
                { ParamIDs::sampleDecay, 6.5f }, { ParamIDs::materialPreset, 2.0f }, { ParamIDs::inharmonicity, 1.04f },
                { ParamIDs::tierceTune, -0.55f }, { ParamIDs::humLevel, 68.0f }, { ParamIDs::brightness, 48.0f },
                { ParamIDs::warbleDepth, 32.0f }, { ParamIDs::warbleRate, 1.7f }, { ParamIDs::modalDecay, 6.8f },
                { ParamIDs::hfDamp, 52.0f }, { ParamIDs::pitchDrop, -14.0f },
                { ParamIDs::partial1, 68.0f }, { ParamIDs::partial2, 100.0f }, { ParamIDs::partial3, 55.0f }, { ParamIDs::partial4, 48.0f },
                { ParamIDs::partial5, 34.0f }, { ParamIDs::partial6, 22.0f }, { ParamIDs::partial7, 14.0f }, { ParamIDs::partial8, 8.0f },
                { ParamIDs::clapperType, 0.0f }, { ParamIDs::clapperLevel, 45.0f }, { ParamIDs::attackMs, 2.5f },
                { ParamIDs::jingleAmount, 5.0f }, { ParamIDs::sympathy, 28.0f },
                { ParamIDs::filterMode, 0.0f }, { ParamIDs::filterCutoff, 14000.0f }, { ParamIDs::filterRes, 12.0f },
                { ParamIDs::filterVel, 40.0f }, { ParamIDs::saturation, 22.0f }, { ParamIDs::stereoWidth, 110.0f },
                { ParamIDs::reverbMix, 48.0f }, { ParamIDs::reverbSize, 78.0f }, { ParamIDs::reverbDecay, 4.4f },
                { ParamIDs::reverbDamp, 45.0f }, { ParamIDs::reverbPredelay, 22.0f }, { ParamIDs::reverbShimmer, 0.0f }
            }
        },
        {
            "Original Pure Handbell", "Original App", "brass",
            {
                { ParamIDs::masterGain, 80.0f }, { ParamIDs::shakeSource, 0.0f }, { ParamIDs::shakeAlgo, 0.0f },
                { ParamIDs::sampleBank, 0.0f }, { ParamIDs::sampleMix, 100.0f }, { ParamIDs::strikeHardness, 50.0f },
                { ParamIDs::sampleDecay, 7.5f }, { ParamIDs::clapperLevel, 0.0f }, { ParamIDs::jingleAmount, 0.0f },
                { ParamIDs::handDamp, 0.0f }, { ParamIDs::reverbMix, 35.0f }, { ParamIDs::reverbSize, 55.0f },
                { ParamIDs::reverbDecay, 2.2f }, { ParamIDs::reverbShimmer, 0.0f }, { ParamIDs::saturation, 0.0f },
                { ParamIDs::dopplerAmount, 16.0f }, { ParamIDs::micDistance, 0.90f }, { ParamIDs::micConfig, 1.0f }, { ParamIDs::roomSurface, 0.0f }
            }
        },
        {
            "Original Pure Crystal", "Original App", "crystal",
            {
                { ParamIDs::masterGain, 78.0f }, { ParamIDs::shakeSource, 0.0f }, { ParamIDs::shakeAlgo, 0.0f },
                { ParamIDs::sampleBank, 1.0f }, { ParamIDs::sampleMix, 100.0f }, { ParamIDs::strikeHardness, 50.0f },
                { ParamIDs::sampleDecay, 7.5f }, { ParamIDs::clapperLevel, 0.0f }, { ParamIDs::jingleAmount, 0.0f },
                { ParamIDs::handDamp, 0.0f }, { ParamIDs::reverbMix, 38.0f }, { ParamIDs::reverbSize, 58.0f },
                { ParamIDs::reverbDecay, 2.4f }, { ParamIDs::reverbShimmer, 0.0f }, { ParamIDs::saturation, 0.0f },
                { ParamIDs::dopplerAmount, 16.0f }, { ParamIDs::micDistance, 0.90f }, { ParamIDs::micConfig, 1.0f }, { ParamIDs::roomSurface, 0.0f }
            }
        },
        {
            "Original Pure Bronze", "Original App", "bronze",
            {
                { ParamIDs::masterGain, 80.0f }, { ParamIDs::shakeSource, 0.0f }, { ParamIDs::shakeAlgo, 0.0f },
                { ParamIDs::sampleBank, 2.0f }, { ParamIDs::sampleMix, 100.0f }, { ParamIDs::strikeHardness, 55.0f },
                { ParamIDs::sampleDecay, 8.0f }, { ParamIDs::clapperLevel, 0.0f }, { ParamIDs::jingleAmount, 0.0f },
                { ParamIDs::handDamp, 0.0f }, { ParamIDs::reverbMix, 40.0f }, { ParamIDs::reverbSize, 62.0f },
                { ParamIDs::reverbDecay, 2.6f }, { ParamIDs::reverbShimmer, 0.0f }, { ParamIDs::saturation, 0.0f },
                { ParamIDs::dopplerAmount, 16.0f }, { ParamIDs::micDistance, 0.95f }, { ParamIDs::micConfig, 1.0f }, { ParamIDs::roomSurface, 0.0f }
            }
        },
        {
            "Cathedral Carillon", "Cathedral", "bronze",
            {
                { ParamIDs::masterGain, 78.0f }, { ParamIDs::shakeSource, 4.0f }, { ParamIDs::shakeAlgo, 0.0f },
                { ParamIDs::shakeRate, 5.2f }, { ParamIDs::shakeMaxCount, 6.0f }, { ParamIDs::shakeIntensity, 65.0f },
                { ParamIDs::handDamp, 5.0f }, { ParamIDs::sampleBank, 2.0f }, { ParamIDs::sampleMix, 28.0f },
                { ParamIDs::materialPreset, 2.0f }, { ParamIDs::inharmonicity, 1.03f }, { ParamIDs::tierceTune, -0.85f },
                { ParamIDs::humLevel, 82.0f }, { ParamIDs::brightness, 62.0f }, { ParamIDs::warbleDepth, 45.0f },
                { ParamIDs::warbleRate, 1.4f }, { ParamIDs::modalDecay, 9.5f }, { ParamIDs::hfDamp, 55.0f },
                { ParamIDs::pitchDrop, -22.0f }, { ParamIDs::clapperType, 1.0f }, { ParamIDs::clapperLevel, 55.0f },
                { ParamIDs::sympathy, 45.0f }, { ParamIDs::saturation, 24.0f },
                { ParamIDs::reverbMix, 58.0f }, { ParamIDs::reverbSize, 94.0f }, { ParamIDs::reverbDecay, 7.5f },
                { ParamIDs::reverbDamp, 48.0f }, { ParamIDs::reverbPredelay, 36.0f }, { ParamIDs::reverbShimmer, 10.0f },
                { ParamIDs::dopplerAmount, 22.0f }, { ParamIDs::dopplerRate, 1.5f },
                { ParamIDs::micDistance, 3.80f }, { ParamIDs::micHeight, 2.60f }, { ParamIDs::micConfig, 2.0f }, { ParamIDs::roomSurface, 1.0f }
            }
        },
        {
            "Sleigh Bell Flurry", "Percussive", "sleigh_silver",
            {
                { ParamIDs::masterGain, 76.0f }, { ParamIDs::shakeSource, 1.0f }, { ParamIDs::shakeAlgo, 1.0f },
                { ParamIDs::shakeRate, 14.5f }, { ParamIDs::shakeMaxCount, 14.0f }, { ParamIDs::shakeIntensity, 92.0f },
                { ParamIDs::shakeHumanize, 35.0f }, { ParamIDs::shakeTaper, -20.0f }, { ParamIDs::handDamp, 35.0f },
                { ParamIDs::sampleBank, 1.0f }, { ParamIDs::sampleMix, 15.0f }, { ParamIDs::materialPreset, 7.0f },
                { ParamIDs::inharmonicity, 1.18f }, { ParamIDs::tierceTune, 0.3f }, { ParamIDs::humLevel, 10.0f },
                { ParamIDs::brightness, 92.0f }, { ParamIDs::warbleDepth, 55.0f }, { ParamIDs::warbleRate, 7.2f },
                { ParamIDs::modalDecay, 1.4f }, { ParamIDs::hfDamp, 20.0f }, { ParamIDs::pitchDrop, 8.0f },
                { ParamIDs::partial1, 10.0f }, { ParamIDs::partial2, 85.0f }, { ParamIDs::partial3, 68.0f }, { ParamIDs::partial4, 80.0f },
                { ParamIDs::partial5, 92.0f }, { ParamIDs::partial6, 84.0f }, { ParamIDs::partial7, 72.0f }, { ParamIDs::partial8, 65.0f },
                { ParamIDs::clapperType, 1.0f }, { ParamIDs::clapperLevel, 52.0f }, { ParamIDs::attackMs, 0.4f },
                { ParamIDs::jingleAmount, 90.0f }, { ParamIDs::filterCutoff, 19500.0f },
                { ParamIDs::reverbMix, 28.0f }, { ParamIDs::reverbSize, 45.0f }, { ParamIDs::reverbDecay, 1.6f }
            }
        },
        {
            "Tibetan Singing Bowl", "Meditative", "tibetan_gold",
            {
                { ParamIDs::masterGain, 76.0f }, { ParamIDs::shakeSource, 3.0f }, { ParamIDs::shakeAlgo, 2.0f },
                { ParamIDs::shakeRate, 4.5f }, { ParamIDs::shakeMaxCount, 6.0f }, { ParamIDs::shakeIntensity, 55.0f },
                { ParamIDs::handDamp, 2.0f }, { ParamIDs::sampleBank, 2.0f }, { ParamIDs::sampleMix, 12.0f },
                { ParamIDs::materialPreset, 4.0f }, { ParamIDs::inharmonicity, 1.06f }, { ParamIDs::tierceTune, -0.25f },
                { ParamIDs::humLevel, 95.0f }, { ParamIDs::brightness, 42.0f }, { ParamIDs::warbleDepth, 88.0f },
                { ParamIDs::warbleRate, 1.85f }, { ParamIDs::modalDecay, 11.2f }, { ParamIDs::hfDamp, 62.0f },
                { ParamIDs::pitchDrop, -4.0f },
                { ParamIDs::partial1, 95.0f }, { ParamIDs::partial2, 100.0f }, { ParamIDs::partial3, 52.0f }, { ParamIDs::partial4, 28.0f },
                { ParamIDs::partial5, 16.0f }, { ParamIDs::partial6, 8.0f }, { ParamIDs::partial7, 4.0f }, { ParamIDs::partial8, 2.0f },
                { ParamIDs::clapperType, 5.0f }, { ParamIDs::clapperLevel, 18.0f }, { ParamIDs::attackMs, 185.0f },
                { ParamIDs::jingleAmount, 0.0f }, { ParamIDs::sympathy, 55.0f },
                { ParamIDs::filterCutoff, 11000.0f }, { ParamIDs::saturation, 14.0f }, { ParamIDs::stereoWidth, 130.0f },
                { ParamIDs::reverbMix, 52.0f }, { ParamIDs::reverbSize, 82.0f }, { ParamIDs::reverbDecay, 6.2f },
                { ParamIDs::reverbShimmer, 22.0f },
                { ParamIDs::dopplerAmount, 45.0f }, { ParamIDs::dopplerRate, 1.4f }, { ParamIDs::dopplerMix, 15.0f },
                { ParamIDs::micDistance, 1.25f }, { ParamIDs::micConfig, 4.0f }, { ParamIDs::roomSurface, 0.0f }
            }
        },
        {
            "Celesta Music Box", "Keys & Mallet", "sleigh_silver",
            {
                { ParamIDs::masterGain, 80.0f }, { ParamIDs::shakeSource, 1.0f }, { ParamIDs::shakeAlgo, 4.0f },
                { ParamIDs::shakeRate, 10.0f }, { ParamIDs::shakeMaxCount, 4.0f }, { ParamIDs::shakeIntensity, 60.0f },
                { ParamIDs::handDamp, 40.0f }, { ParamIDs::sampleBank, 0.0f }, { ParamIDs::sampleMix, 18.0f },
                { ParamIDs::materialPreset, 5.0f }, { ParamIDs::inharmonicity, 0.72f }, { ParamIDs::tierceTune, 0.65f },
                { ParamIDs::humLevel, 12.0f }, { ParamIDs::brightness, 70.0f }, { ParamIDs::warbleDepth, 12.0f },
                { ParamIDs::warbleRate, 3.2f }, { ParamIDs::modalDecay, 2.2f }, { ParamIDs::hfDamp, 50.0f },
                { ParamIDs::pitchDrop, 0.0f },
                { ParamIDs::partial1, 12.0f }, { ParamIDs::partial2, 100.0f }, { ParamIDs::partial3, 38.0f }, { ParamIDs::partial4, 20.0f },
                { ParamIDs::partial5, 14.0f }, { ParamIDs::partial6, 8.0f }, { ParamIDs::partial7, 5.0f }, { ParamIDs::partial8, 3.0f },
                { ParamIDs::clapperType, 2.0f }, { ParamIDs::clapperLevel, 30.0f }, { ParamIDs::attackMs, 1.0f },
                { ParamIDs::jingleAmount, 0.0f }, { ParamIDs::reverbMix, 32.0f }, { ParamIDs::reverbSize, 48.0f },
                { ParamIDs::reverbDecay, 2.0f },
                { ParamIDs::dopplerAmount, 12.0f }, { ParamIDs::micDistance, 0.70f }, { ParamIDs::micConfig, 0.0f }, { ParamIDs::roomSurface, 3.0f }
            }
        },
        {
            "Ethereal Shimmer Halo", "Ambient", "celestial",
            {
                { ParamIDs::masterGain, 74.0f }, { ParamIDs::shakeSource, 4.0f }, { ParamIDs::shakeAlgo, 2.0f },
                { ParamIDs::shakeRate, 6.0f }, { ParamIDs::shakeMaxCount, 10.0f }, { ParamIDs::shakeIntensity, 70.0f },
                { ParamIDs::handDamp, 0.0f }, { ParamIDs::sampleBank, 1.0f }, { ParamIDs::sampleMix, 35.0f },
                { ParamIDs::materialPreset, 1.0f }, { ParamIDs::inharmonicity, 0.92f }, { ParamIDs::tierceTune, 0.50f },
                { ParamIDs::humLevel, 45.0f }, { ParamIDs::brightness, 85.0f }, { ParamIDs::warbleDepth, 60.0f },
                { ParamIDs::warbleRate, 2.8f }, { ParamIDs::modalDecay, 8.2f }, { ParamIDs::hfDamp, 22.0f },
                { ParamIDs::clapperType, 5.0f }, { ParamIDs::clapperLevel, 15.0f }, { ParamIDs::attackMs, 95.0f },
                { ParamIDs::sympathy, 65.0f }, { ParamIDs::stereoWidth, 140.0f },
                { ParamIDs::reverbMix, 68.0f }, { ParamIDs::reverbSize, 95.0f }, { ParamIDs::reverbDecay, 8.4f },
                { ParamIDs::reverbDamp, 22.0f }, { ParamIDs::reverbPredelay, 28.0f }, { ParamIDs::reverbShimmer, 68.0f }
            }
        },
        {
            "Gamelan Metallophone", "World", "tibetan_gold",
            {
                { ParamIDs::masterGain, 78.0f }, { ParamIDs::shakeSource, 1.0f }, { ParamIDs::shakeAlgo, 4.0f },
                { ParamIDs::shakeRate, 9.0f }, { ParamIDs::shakeMaxCount, 6.0f }, { ParamIDs::shakeIntensity, 78.0f },
                { ParamIDs::handDamp, 20.0f }, { ParamIDs::sampleBank, 2.0f }, { ParamIDs::sampleMix, 10.0f },
                { ParamIDs::materialPreset, 6.0f }, { ParamIDs::inharmonicity, 1.24f }, { ParamIDs::tierceTune, -0.35f },
                { ParamIDs::humLevel, 28.0f }, { ParamIDs::brightness, 74.0f }, { ParamIDs::warbleDepth, 92.0f },
                { ParamIDs::warbleRate, 4.6f }, { ParamIDs::modalDecay, 4.8f }, { ParamIDs::hfDamp, 38.0f },
                { ParamIDs::pitchDrop, -12.0f },
                { ParamIDs::partial1, 28.0f }, { ParamIDs::partial2, 100.0f }, { ParamIDs::partial3, 62.0f }, { ParamIDs::partial4, 48.0f },
                { ParamIDs::partial5, 36.0f }, { ParamIDs::partial6, 22.0f }, { ParamIDs::partial7, 15.0f }, { ParamIDs::partial8, 10.0f },
                { ParamIDs::clapperType, 3.0f }, { ParamIDs::clapperLevel, 46.0f }, { ParamIDs::attackMs, 0.8f },
                { ParamIDs::stereoWidth, 135.0f }, { ParamIDs::saturation, 16.0f },
                { ParamIDs::reverbMix, 34.0f }, { ParamIDs::reverbSize, 56.0f }, { ParamIDs::reverbDecay, 2.5f }
            }
        },
        {
            "Haunting Minor Bell", "Cinematic", "dark_iron",
            {
                { ParamIDs::masterGain, 78.0f }, { ParamIDs::shakeSource, 2.0f }, { ParamIDs::shakeAlgo, 0.0f },
                { ParamIDs::shakeRate, 6.4f }, { ParamIDs::shakeMaxCount, 9.0f }, { ParamIDs::shakeIntensity, 80.0f },
                { ParamIDs::handDamp, 6.0f }, { ParamIDs::sampleBank, 2.0f }, { ParamIDs::sampleMix, 32.0f },
                { ParamIDs::materialPreset, 2.0f }, { ParamIDs::inharmonicity, 1.05f }, { ParamIDs::tierceTune, -0.95f },
                { ParamIDs::humLevel, 90.0f }, { ParamIDs::brightness, 40.0f }, { ParamIDs::warbleDepth, 48.0f },
                { ParamIDs::warbleRate, 1.5f }, { ParamIDs::modalDecay, 8.8f }, { ParamIDs::hfDamp, 60.0f },
                { ParamIDs::pitchDrop, -26.0f }, { ParamIDs::clapperType, 2.0f }, { ParamIDs::clapperLevel, 38.0f },
                { ParamIDs::filterMode, 3.0f }, { ParamIDs::filterCutoff, 5986.0f }, { ParamIDs::filterTilt, 7.38f }, { ParamIDs::filterVel, 0.0f }, { ParamIDs::saturation, 26.0f },
                { ParamIDs::reverbMix, 56.0f }, { ParamIDs::reverbSize, 88.0f }, { ParamIDs::reverbDecay, 6.5f },
                { ParamIDs::reverbDamp, 58.0f }, { ParamIDs::reverbShimmer, 14.0f },
                { ParamIDs::micDistance, 3.20f }, { ParamIDs::micConfig, 2.0f }, { ParamIDs::roomSurface, 1.0f }
            }
        },
        {
            "Tubular Chimes", "Orchestral", "brass",
            {
                { ParamIDs::masterGain, 79.0f }, { ParamIDs::shakeSource, 1.0f }, { ParamIDs::shakeAlgo, 0.0f },
                { ParamIDs::shakeRate, 6.0f }, { ParamIDs::shakeMaxCount, 5.0f }, { ParamIDs::shakeIntensity, 68.0f },
                { ParamIDs::handDamp, 12.0f }, { ParamIDs::sampleBank, 0.0f }, { ParamIDs::sampleMix, 22.0f },
                { ParamIDs::materialPreset, 3.0f }, { ParamIDs::inharmonicity, 1.08f }, { ParamIDs::tierceTune, 0.15f },
                { ParamIDs::humLevel, 42.0f }, { ParamIDs::brightness, 65.0f }, { ParamIDs::warbleDepth, 22.0f },
                { ParamIDs::warbleRate, 1.9f }, { ParamIDs::modalDecay, 6.4f }, { ParamIDs::hfDamp, 44.0f },
                { ParamIDs::pitchDrop, -10.0f },
                { ParamIDs::partial1, 42.0f }, { ParamIDs::partial2, 100.0f }, { ParamIDs::partial3, 60.0f }, { ParamIDs::partial4, 44.0f },
                { ParamIDs::partial5, 28.0f }, { ParamIDs::partial6, 18.0f }, { ParamIDs::partial7, 10.0f }, { ParamIDs::partial8, 6.0f },
                { ParamIDs::clapperType, 1.0f }, { ParamIDs::clapperLevel, 48.0f }, { ParamIDs::attackMs, 0.8f },
                { ParamIDs::reverbMix, 44.0f }, { ParamIDs::reverbSize, 75.0f }, { ParamIDs::reverbDecay, 3.8f }
            }
        },
        {
            "Dark Temple Gong", "Cinematic", "dark_iron",
            {
                { ParamIDs::masterGain, 74.0f }, { ParamIDs::shakeSource, 2.0f }, { ParamIDs::shakeAlgo, 1.0f },
                { ParamIDs::shakeRate, 4.2f }, { ParamIDs::shakeMaxCount, 8.0f }, { ParamIDs::shakeIntensity, 85.0f },
                { ParamIDs::handDamp, 0.0f }, { ParamIDs::sampleBank, 2.0f }, { ParamIDs::sampleMix, 14.0f },
                { ParamIDs::materialPreset, 8.0f }, { ParamIDs::inharmonicity, 1.38f }, { ParamIDs::tierceTune, -0.75f },
                { ParamIDs::humLevel, 130.0f }, { ParamIDs::brightness, 52.0f }, { ParamIDs::warbleDepth, 76.0f },
                { ParamIDs::warbleRate, 1.25f }, { ParamIDs::modalDecay, 10.5f }, { ParamIDs::hfDamp, 50.0f },
                { ParamIDs::pitchDrop, -34.0f },
                { ParamIDs::partial1, 130.0f }, { ParamIDs::partial2, 95.0f }, { ParamIDs::partial3, 82.0f }, { ParamIDs::partial4, 70.0f },
                { ParamIDs::partial5, 58.0f }, { ParamIDs::partial6, 46.0f }, { ParamIDs::partial7, 32.0f }, { ParamIDs::partial8, 22.0f },
                { ParamIDs::clapperType, 2.0f }, { ParamIDs::clapperLevel, 42.0f }, { ParamIDs::attackMs, 14.0f },
                { ParamIDs::sympathy, 38.0f }, { ParamIDs::saturation, 22.0f }, { ParamIDs::stereoWidth, 135.0f },
                { ParamIDs::reverbMix, 54.0f }, { ParamIDs::reverbSize, 92.0f }, { ParamIDs::reverbDecay, 6.8f }
            }
        },
        {
            "Tinkerbell Sparkle", "Fantasy", "celestial",
            {
                { ParamIDs::masterGain, 76.0f }, { ParamIDs::shakeSource, 1.0f }, { ParamIDs::shakeAlgo, 3.0f },
                { ParamIDs::shakeRate, 11.5f }, { ParamIDs::shakeMaxCount, 12.0f }, { ParamIDs::shakeIntensity, 86.0f },
                { ParamIDs::shakeTaper, 25.0f }, { ParamIDs::handDamp, 10.0f }, { ParamIDs::sampleBank, 1.0f },
                { ParamIDs::sampleMix, 25.0f }, { ParamIDs::materialPreset, 1.0f }, { ParamIDs::inharmonicity, 0.88f },
                { ParamIDs::tierceTune, 0.80f }, { ParamIDs::humLevel, 8.0f }, { ParamIDs::brightness, 95.0f },
                { ParamIDs::warbleDepth, 35.0f }, { ParamIDs::warbleRate, 5.2f }, { ParamIDs::modalDecay, 3.6f },
                { ParamIDs::hfDamp, 18.0f }, { ParamIDs::pitchDrop, 10.0f },
                { ParamIDs::partial1, 8.0f }, { ParamIDs::partial2, 95.0f }, { ParamIDs::partial3, 48.0f }, { ParamIDs::partial4, 42.0f },
                { ParamIDs::partial5, 55.0f }, { ParamIDs::partial6, 48.0f }, { ParamIDs::partial7, 45.0f }, { ParamIDs::partial8, 40.0f },
                { ParamIDs::clapperType, 4.0f }, { ParamIDs::clapperLevel, 32.0f }, { ParamIDs::jingleAmount, 42.0f },
                { ParamIDs::reverbMix, 48.0f }, { ParamIDs::reverbSize, 72.0f }, { ParamIDs::reverbDecay, 4.2f },
                { ParamIDs::reverbShimmer, 52.0f }
            }
        },
        {
            "Double-Tap Agogo", "Percussive", "brass",
            {
                { ParamIDs::masterGain, 80.0f }, { ParamIDs::shakeSource, 1.0f }, { ParamIDs::shakeAlgo, 4.0f },
                { ParamIDs::shakeRate, 8.0f }, { ParamIDs::shakeMaxCount, 6.0f }, { ParamIDs::shakeIntensity, 82.0f },
                { ParamIDs::handDamp, 65.0f }, { ParamIDs::sampleBank, 0.0f }, { ParamIDs::sampleMix, 30.0f },
                { ParamIDs::materialPreset, 6.0f }, { ParamIDs::inharmonicity, 1.15f }, { ParamIDs::tierceTune, 0.25f },
                { ParamIDs::humLevel, 20.0f }, { ParamIDs::brightness, 68.0f }, { ParamIDs::warbleDepth, 18.0f },
                { ParamIDs::modalDecay, 1.25f }, { ParamIDs::hfDamp, 58.0f }, { ParamIDs::pitchDrop, -18.0f },
                { ParamIDs::clapperType, 3.0f }, { ParamIDs::clapperLevel, 62.0f }, { ParamIDs::attackMs, 0.5f },
                { ParamIDs::saturation, 18.0f }, { ParamIDs::reverbMix, 22.0f }, { ParamIDs::reverbSize, 38.0f },
                { ParamIDs::reverbDecay, 1.3f }
            }
        },
        {
            "Expressive Hybrid Choir Bell", "Hybrid", "celestial",
            {
                { ParamIDs::masterGain, 76.0f }, { ParamIDs::shakeSource, 4.0f }, { ParamIDs::shakeAlgo, 0.0f },
                { ParamIDs::shakeRate, 8.2f }, { ParamIDs::shakeMaxCount, 10.0f }, { ParamIDs::shakeIntensity, 78.0f },
                { ParamIDs::shakeHumanize, 25.0f }, { ParamIDs::handDamp, 12.0f }, { ParamIDs::sampleBank, 0.0f },
                { ParamIDs::sampleMix, 48.0f }, { ParamIDs::strikeHardness, 46.0f }, { ParamIDs::sampleDecay, 5.5f },
                { ParamIDs::materialPreset, 0.0f }, { ParamIDs::inharmonicity, 0.98f }, { ParamIDs::tierceTune, 0.35f },
                { ParamIDs::humLevel, 48.0f }, { ParamIDs::brightness, 66.0f }, { ParamIDs::warbleDepth, 40.0f },
                { ParamIDs::warbleRate, 2.9f }, { ParamIDs::modalDecay, 6.2f }, { ParamIDs::hfDamp, 36.0f },
                { ParamIDs::clapperType, 0.0f }, { ParamIDs::clapperLevel, 24.0f }, { ParamIDs::attackMs, 28.0f },
                { ParamIDs::sympathy, 48.0f }, { ParamIDs::stereoWidth, 125.0f },
                { ParamIDs::reverbMix, 48.0f }, { ParamIDs::reverbSize, 76.0f }, { ParamIDs::reverbDecay, 4.8f },
                { ParamIDs::reverbShimmer, 34.0f }
            }
        }
    };

        // Bell sets, after the first eighteen so that saved program numbers stay right
        auto addSet = [&list](const char* name, const char* category, const char* material, int set, std::map<std::string, float> more)
        {
            more.merge(getBellSetValues(set)); // what is in "more" wins
            list.push_back({ name, category, material, std::move(more) });
        };
        addSet("English Handbell Choir", "Handbells", "brass", 1, { { ParamIDs::shakeSource, 0.0f }, { ParamIDs::sympBells, 35.0f }, { ParamIDs::reverbMix, 30.0f } });
        addSet("Handbells: Martellato", "Handbells", "brass", 1, { { ParamIDs::shakeSource, 0.0f }, { ParamIDs::technique, 4.0f }, { ParamIDs::reverbMix, 24.0f } });
        addSet("Village Tower", "Bronze", "bronze", 2, { { ParamIDs::shakeSource, 0.0f }, { ParamIDs::space, 3.0f }, { ParamIDs::reverbMix, 38.0f }, { ParamIDs::micDistance, 2.6f } });
        addSet("Town Carillon", "Bronze", "bronze", 3, { { ParamIDs::shakeSource, 0.0f }, { ParamIDs::space, 2.0f }, { ParamIDs::reverbMix, 28.0f } });
        addSet("Wine Glasses in a Cistern", "Crystal", "crystal", 5, { { ParamIDs::shakeSource, 0.0f }, { ParamIDs::space, 4.0f }, { ParamIDs::reverbMix, 45.0f } });
        addSet("Alpine Cowbells", "Percussive", "dark_iron", 7, { { ParamIDs::shakeSource, 1.0f }, { ParamIDs::shakeAlgo, 1.0f }, { ParamIDs::shakeRate, 5.5f }, { ParamIDs::reverbMix, 20.0f } });
        static constexpr const char* notes[] {
            "The usual start: brass handbells that shake when you play hard.",
            "A crystal goblet that trembles when you press into a held key.",
            "Church bronze. Raise the mod wheel to shake it.",
            "Only the recordings of the handbell.",
            "Only the recordings of the crystal bell.",
            "Only the recordings of the bronze bell.",
            "A large carillon in a stone church.",
            "A strap of sleigh bells, shaken quickly.",
            "A singing bowl with a slow beat.",
            "A small celesta, quick and clear.",
            "A soft swell with an octave floating in the tail.",
            "Bright metal keys that beat against each other.",
            "A minor bell with a droop in its pitch.",
            "Tubular bells struck with a mallet.",
            "A large, dark gong.",
            "Tiny bells that sparkle and speed up.",
            "A pair of agogo bells: every stroke bounces.",
            "Bells and swell together, played with wheel and pressure.",
            "Handbells on a table, with the others answering.",
            "Handbells struck on the padded table.",
            "Tower bells in a village church.",
            "A carillon in the town.",
            "Glasses ringing in a stone cistern.",
            "Cowbells that swing on a hard key.",
        };
        jassert(list.size() == std::size(notes));
        for (size_t i = 0; i < list.size(); ++i)
        {
            list[i].category = kFirstPresets;
            list[i].note = notes[i];
        }
        addNewPresets(list);
        return list;
    }();
    return presets;
}

} // namespace BellRoom
