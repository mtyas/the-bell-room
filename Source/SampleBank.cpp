#include "SampleBank.h"
#include "BellRoomAudioData.h"

namespace BellRoom
{

SampleBank::SampleBank()
{
    juce::WavAudioFormat wavFormat;

    static constexpr std::array<const char*, 3> bankNames { "handbell", "glass", "bronze" };

    for (int b = 0; b < 3; ++b)
    {
        for (int r = 0; r < 3; ++r)
        {
            for (int l = 0; l < 2; ++l)
            {
                const juce::String targetName = juce::String(bankNames[b])
                    + "-" + juce::String(rootMidis[r])
                    + "-" + (l == 0 ? "soft" : "hard") + ".wav";

                const char* foundData = nullptr;
                int foundSize = 0;

                for (int i = 0; i < BellRoomAudioData::namedResourceListSize; ++i)
                {
                    if (targetName == BellRoomAudioData::originalFilenames[i])
                    {
                        foundData = BellRoomAudioData::getNamedResource(BellRoomAudioData::namedResourceList[i], foundSize);
                        break;
                    }
                }

                if (foundData != nullptr && foundSize > 0)
                {
                    auto memStream = std::make_unique<juce::MemoryInputStream>(foundData, static_cast<size_t>(foundSize), false);
                    std::unique_ptr<juce::AudioFormatReader> reader(wavFormat.createReaderFor(memStream.release(), true));
                    if (reader != nullptr && reader->lengthInSamples > 0)
                    {
                        const int numSamples = static_cast<int>(reader->lengthInSamples);
                        juce::AudioBuffer<float> temp(1, numSamples);
                        reader->read(&temp, 0, numSamples, 0, true, false);

                        auto& dest = (l == 0) ? banks[b][r].soft : banks[b][r].hard;
                        dest.assign(temp.getReadPointer(0), temp.getReadPointer(0) + numSamples);
                        banks[b][r].sampleRate = reader->sampleRate;
                        ++loadedCount;
                    }
                }
            }
        }
    }
}

SampleRef SampleBank::getSamplePair(int bankIndex, int targetMidiNote) const noexcept
{
    if (userBells != nullptr)
    {
        const UserBell* nearest = &userBells->bells.front();
        for (const auto& bell : userBells->bells)
            if (std::abs(bell.rootNote - targetMidiNote) < std::abs(nearest->rootNote - targetMidiNote))
                nearest = &bell;
        const bool both = nearest->hard.audio.getNumSamples() > 0 && nearest->hard.sampleRate == nearest->soft.sampleRate;
        const auto& hard = both ? nearest->hard : nearest->soft;
        SampleRef ref;
        ref.softData = nearest->soft.audio.getReadPointer(0);
        ref.hardData = hard.audio.getReadPointer(0);
        ref.numSamples = std::min(nearest->soft.audio.getNumSamples(), hard.audio.getNumSamples());
        ref.sampleRate = nearest->soft.sampleRate;
        ref.baseMidi = nearest->rootNote;
        return ref;
    }

    const int b = std::clamp(bankIndex, 0, 2);

    int bestRootIdx = 1;
    int bestDist = std::abs(targetMidiNote - rootMidis[1]);
    for (int r = 0; r < 3; ++r)
    {
        const int d = std::abs(targetMidiNote - rootMidis[r]);
        if (d < bestDist)
        {
            bestDist = d;
            bestRootIdx = r;
        }
    }

    const auto& pair = banks[b][bestRootIdx];
    SampleRef ref;
    ref.softData = pair.soft.empty() ? nullptr : pair.soft.data();
    ref.hardData = pair.hard.empty() ? nullptr : pair.hard.data();
    ref.numSamples = static_cast<int>(std::min(pair.soft.size(), pair.hard.size()));
    ref.sampleRate = pair.sampleRate;
    ref.baseMidi = rootMidis[bestRootIdx];
    return ref;
}

} // namespace BellRoom
