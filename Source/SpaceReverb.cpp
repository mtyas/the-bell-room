#include "SpaceReverb.h"
#include <cmath>

namespace BellRoom
{

namespace
{
    struct Place
    {
        double lowSeconds, midSeconds, highSeconds; // time to fall by 60 dB
        double firstMs;    // until the first reflection
        double gatherMs;   // until the reflections have grown together
        int reflections;   // separate early ones
        double reflectionMs;
        float reflectionLevel;
        double topHz;
    };

    constexpr std::array<Place, 4> places {{
        { 7.5, 6.0, 2.2, 28.0, 90.0, 14, 120.0, 0.7f, 9000.0 },  // Cathedral
        { 2.8, 2.3, 1.1, 12.0, 30.0, 12, 55.0, 1.2f, 11000.0 },  // Village Church
        { 0.9, 0.8, 0.45, 3.0, 8.0, 16, 24.0, 2.2f, 12000.0 },   // Ringing Chamber
        { 9.0, 7.0, 1.6, 9.0, 60.0, 10, 80.0, 1.0f, 5000.0 },    // Stone Cistern
    }};
}

juce::AudioBuffer<float> SpaceReverb::makeImpulse(int space, double sampleRate)
{
    const auto& p = places[static_cast<size_t>(std::clamp(space, 1, 4) - 1)];
    const int length = static_cast<int>(sampleRate * std::min(6.5, p.lowSeconds * 0.85));
    juce::AudioBuffer<float> out(2, length);
    out.clear();
    juce::Random random(7300 + space);

    const double lowSplit = 1.0 - std::exp(-juce::MathConstants<double>::twoPi * 350.0 / sampleRate);
    const double highSplit = 1.0 - std::exp(-juce::MathConstants<double>::twoPi * 2800.0 / sampleRate);
    const double top = 1.0 - std::exp(-juce::MathConstants<double>::twoPi * p.topHz / sampleRate);
    auto fall = [sampleRate](double seconds) { return std::exp(-6.908 / (seconds * sampleRate)); };
    const int first = static_cast<int>(p.firstMs * 0.001 * sampleRate);

    for (int c = 0; c < 2; ++c)
    {
        float* d = out.getWritePointer(c);
        double low = 0.0, mid = 0.0, smooth = 0.0;
        double lowGain = 1.0, midGain = 1.0, highGain = 1.0;
        const double lowFall = fall(p.lowSeconds), midFall = fall(p.midSeconds), highFall = fall(p.highSeconds);
        for (int i = first; i < length; ++i)
        {
            // Noise in three bands, each dying away at its own speed
            const double white = random.nextDouble() * 2.0 - 1.0;
            low += lowSplit * (white - low);
            mid += highSplit * (white - mid);
            const double sum = low * lowGain * 1.4 + (mid - low) * midGain + (white - mid) * highGain * 0.8;
            lowGain *= lowFall; midGain *= midFall; highGain *= highFall;
            smooth += top * (sum - smooth);
            const double gathered = 1.0 - std::exp(-(i - first) / (p.gatherMs * 0.001 * sampleRate));
            const double end = std::min(1.0, (length - i) / (0.15 * length));
            d[i] = static_cast<float>(smooth * gathered * end);
        }
        for (int r = 0; r < p.reflections; ++r)
        {
            const double place = std::pow((r + random.nextDouble()) / p.reflections, 1.3);
            const int at = first + static_cast<int>(place * p.reflectionMs * 0.001 * sampleRate);
            const float level = p.reflectionLevel * static_cast<float>(1.0 - 0.7 * place) * (random.nextBool() ? 1.0f : -1.0f);
            for (int k = 0; k < 3 && at + k < length; ++k)
                d[at + k] += level * (k == 1 ? 1.0f : 0.5f);
        }
    }
    return out;
}

void SpaceReverb::load(int space)
{
    if (space >= 1 && space < kUserSpace)
    {
        constexpr double rate = 48000.0;
        convolution.loadImpulseResponse(makeImpulse(space, rate), rate, juce::dsp::Convolution::Stereo::yes,
                                        juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::yes);
    }
    else if (space == kUserSpace && hasUserImpulse())
    {
        juce::AudioBuffer<float> copy(userImpulse);
        convolution.loadImpulseResponse(std::move(copy), userRate,
                                        userImpulse.getNumChannels() > 1 ? juce::dsp::Convolution::Stereo::yes : juce::dsp::Convolution::Stereo::no,
                                        juce::dsp::Convolution::Trim::yes, juce::dsp::Convolution::Normalise::yes);
    }
    else
    {
        loaded = 0;
        return;
    }
    loaded = space;
}

void SpaceReverb::prepare(double sampleRate, int maxBlockSize, int space)
{
    wet.setSize(2, std::max(16, maxBlockSize));
    // An impulse response that is loaded before prepare() is ready when it returns
    if (loaded.load() != space)
        load(space);
    convolution.prepare({ sampleRate, static_cast<juce::uint32>(wet.getNumSamples()), 2 });
    last = 0;
}

void SpaceReverb::select(int space)
{
    if (space != loaded.load() && !(space == kUserSpace && !hasUserImpulse() && loaded.load() == 0))
        load(space);
}

void SpaceReverb::setUserImpulse(const juce::AudioBuffer<float>& audio, double sampleRate)
{
    userImpulse.makeCopyOf(audio);
    userRate = sampleRate;
    if (loaded.load() == kUserSpace)
        load(kUserSpace);
}

void SpaceReverb::clearUserImpulse()
{
    userImpulse.setSize(0, 0);
    if (loaded.load() == kUserSpace)
        loaded = 0;
}

bool SpaceReverb::process(const float* left, const float* right, int numSamples, int space) noexcept
{
    if (space == 0 || loaded.load(std::memory_order_relaxed) == 0)
    {
        last = 0;
        return false;
    }
    if (last == 0)
        convolution.reset(); // whatever was left from before
    last = space;

    juce::FloatVectorOperations::copy(wet.getWritePointer(0), left, numSamples);
    juce::FloatVectorOperations::copy(wet.getWritePointer(1), right, numSamples);
    auto block = juce::dsp::AudioBlock<float>(wet).getSubBlock(0, static_cast<size_t>(numSamples));
    convolution.process(juce::dsp::ProcessContextReplacing<float>(block));
    return true;
}

} // namespace BellRoom
