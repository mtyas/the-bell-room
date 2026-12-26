#pragma once

#include "ImpulseHandover.h"
#include "Parameters.h"
#include <juce_dsp/juce_dsp.h>
#include <atomic>

namespace BellRoom
{

/** Places that ring by convolution. Their impulse responses are worked out here; the last one is the user's own. */
class SpaceReverb
{
public:
    static constexpr int kUserSpace = 5;

    // ---- Message thread
    void prepare(double sampleRate, int maxBlockSize, int space);
    /** Loads the space if it isn't the one in use. Its impulse response is swapped in without a gap */
    void select(int space);
    void setUserImpulse(const juce::AudioBuffer<float>& audio, double sampleRate);
    void clearUserImpulse();
    bool hasUserImpulse() const noexcept { return userImpulse.getNumSamples() > 0; }
    static juce::AudioBuffer<float> makeImpulse(int space, double sampleRate);

    // ---- Audio thread
    /** Returns false if there is no space to ring in; otherwise getLeft/getRight hold the reverb */
    bool process(const float* left, const float* right, int numSamples, int space) noexcept;
    const float* getLeft() const noexcept { return wet.getReadPointer(0); }
    const float* getRight() const noexcept { return wet.getReadPointer(1); }
    int getMaxBlock() const noexcept { return wet.getNumSamples(); }

private:
    void load(int space);

    juce::dsp::Convolution convolution { juce::dsp::Convolution::NonUniform { 512 } };
    ImpulseHandover handover;
    juce::AudioBuffer<float> wet, userImpulse;
    double userRate = 48000.0;
    std::atomic<int> loaded { 0 };
    int last = 0;
};

} // namespace BellRoom
