#pragma once

#include "UserAudio.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>

namespace BellRoom
{

struct SampleRef
{
    const float* softData = nullptr;
    const float* hardData = nullptr;
    int numSamples = 0;
    double sampleRate = 48000.0;
    double baseMidi = 60.0;
};

class SampleBank
{
public:
    SampleBank();

    SampleRef getSamplePair(int bankIndex, int targetMidiNote) const noexcept;
    int getLoadedSampleCount() const noexcept { return loadedCount; }

    /** The user's own bells take the place of the built-in ones. Audio thread */
    void setUserBells(const UserBellSet* bells) noexcept { userBells = bells != nullptr && !bells->bells.empty() ? bells : nullptr; }

    static inline float readCubic(const float* data, int numSamples, double pos) noexcept
    {
        if (data == nullptr || pos < 0.0 || pos >= static_cast<double>(numSamples - 1))
            return 0.0f;

        const int i1 = static_cast<int>(pos);
        const float frac = static_cast<float>(pos - static_cast<double>(i1));

        const float y0 = (i1 > 0) ? data[i1 - 1] : 0.0f;
        const float y1 = data[i1];
        const float y2 = data[i1 + 1];
        const float y3 = (i1 + 2 < numSamples) ? data[i1 + 2] : 0.0f;

        // Catmull-Rom cubic Hermite interpolation
        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

private:
    static constexpr std::array<int, 3> rootMidis { 48, 60, 72 };

    struct RootPair
    {
        std::vector<float> soft;
        std::vector<float> hard;
        double sampleRate = 48000.0;
    };

    // 3 banks (handbell, glass, bronze) x 3 root pitches (48, 60, 72)
    std::array<std::array<RootPair, 3>, 3> banks;
    int loadedCount = 0;
    const UserBellSet* userBells = nullptr;
};

} // namespace BellRoom
