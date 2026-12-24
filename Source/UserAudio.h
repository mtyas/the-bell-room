#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>
#include <optional>
#include <vector>

namespace BellRoom
{

/** A sound the user has loaded. It is kept inside the project, so nothing goes missing when the file moves. */
struct UserSound
{
    juce::String name;
    juce::AudioBuffer<float> audio;
    double sampleRate = 48000.0;
    juce::MemoryBlock packed; // the same as a FLAC file, for the saved state

    static std::optional<UserSound> fromFile(const juce::File& file, double maxSeconds, int maxChannels, juce::String& error);
    static std::optional<UserSound> fromPacked(const juce::String& name, const juce::MemoryBlock& data);
};

/** One of the user's bells: a pitch, and how it sounds when struck softly and hard */
struct UserBell
{
    juce::String name;
    double rootNote = 72.0;
    UserSound soft, hard; // hard is empty when there is only one recording
};

struct UserBellSet
{
    std::vector<UserBell> bells;
    static constexpr int kMaxBells = 12;
    static constexpr double kMaxSeconds = 12.0;

    /** Pairs up "... soft" and "... hard" files and finds each bell's pitch from its name or its sound */
    static UserBellSet fromFiles(const juce::Array<juce::File>& files, juce::String& error);
    juce::ValueTree toTree() const;
    static UserBellSet fromTree(const juce::ValueTree& tree);
};

/** "Bell C#5" gives 73, "bell 60" gives 60; -1 without a note in the name */
int findNoteInName(const juce::String& name);
/** The note of the loudest partial just after the strike */
double findStruckNote(const juce::AudioBuffer<float>& audio, double sampleRate);

} // namespace BellRoom
