#pragma once

#include "StrokeLog.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>
#include <vector>

namespace BellRoom
{

/** Written notes that already hold every stroke of a shake start with this controller, so that the plugin adds none of its own */
inline constexpr int kAsWrittenController = 3;

/** Turns the strokes that sound into notes: for the plugin's MIDI output, and for a take that can be dragged to a track */
class StrokeRecorder
{
public:
    struct Moment
    {
        double bpm = 120.0;
        bool hasBeat = false;    // the host is playing and says where
        double beat = 0.0;       // quarter notes at the start of the block
        double barStart = 0.0;
    };

    void prepare(double newSampleRate) { sampleRate = newSampleRate; closesAt.fill(kClosed); now = 0; }

    // ---- Audio thread
    /** Adds the notes to "output" if there is one, and to the take if one is being recorded */
    void process(StrokeLog& log, int numSamples, const Moment& moment, juce::MidiBuffer* output) noexcept
    {
        log.sort();
        const bool writes = recording.load(std::memory_order_acquire);
        int done = 0;
        auto closeUntil = [&](int at)
        {
            // Bells that nobody holds get a note of one second, or until their next stroke
            for (;;)
            {
                int note = -1;
                juce::int64 first = now + at;
                for (int n = 0; n < 128; ++n)
                    if (closesAt[static_cast<size_t>(n)] >= 0 && closesAt[static_cast<size_t>(n)] <= first) { first = closesAt[static_cast<size_t>(n)]; note = n; }
                if (note < 0)
                    break;
                emit(std::clamp(static_cast<int>(first - now), done, std::max(0, numSamples - 1)), note, 0.0f, writes, moment, output);
                closesAt[static_cast<size_t>(note)] = kClosed;
            }
            done = at;
        };
        for (const auto& e : log)
        {
            const int at = std::clamp(e.at, 0, std::max(0, numSamples - 1));
            closeUntil(at);
            auto& closes = closesAt[static_cast<size_t>(std::clamp(e.note, 0, 127))];
            if (closes != kClosed)
            {
                emit(at, e.note, 0.0f, writes, moment, output);
                closes = kClosed;
            }
            if (e.velocity > 0.0f)
            {
                if (output != nullptr && now + at > lastStroke + static_cast<juce::int64>(2.0 * sampleRate))
                    output->addEvent(juce::MidiMessage::controllerEvent(1, kAsWrittenController, 127), at);
                lastStroke = now + at;
                emit(at, e.note, e.velocity, writes, moment, output);
                closes = e.rung ? now + at + static_cast<juce::int64>(sampleRate) : kHeld;
            }
        }
        closeUntil(numSamples - 1);
        now += numSamples;
    }

    // ---- Message thread
    struct Note { double seconds = 0.0, beat = -1.0e9, bpm = 120.0, barStart = 0.0; int note = 0; float velocity = 0.0f; };

    bool isRecording() const noexcept { return recording.load(); }
    juce::Time getTakeTime() const noexcept { return takeTime; }
    void start() { collect(); take.clear(); takeTime = juce::Time::getCurrentTime(); recording.store(true, std::memory_order_release); }
    void stop() { recording.store(false, std::memory_order_release); collect(); }
    void clear() { stop(); take.clear(); }

    /** Fetches what has been played since the last time */
    void collect()
    {
        int s1, n1, s2, n2;
        fifo.prepareToRead(fifo.getNumReady(), s1, n1, s2, n2);
        for (int i = 0; i < n1 + n2; ++i)
            if (take.size() < 200000)
                take.push_back(buffer[static_cast<size_t>(i < n1 ? s1 + i : s2 + i - n1)]);
        fifo.finishedRead(n1 + n2);
    }
    int getNumStrokes() const { return static_cast<int>(std::count_if(take.begin(), take.end(), [](const Note& n) { return n.velocity > 0.0f; })); }
    double getLength() const { return take.empty() ? 0.0 : take.back().seconds - take.front().seconds; }
    const std::vector<Note>& getTake() const noexcept { return take; }

    /** One track. If the host was playing it starts at the bar in which the first stroke fell, so it can be dropped there */
    juce::MidiFile createMidiFile() const
    {
        constexpr double ticks = 960.0;
        juce::MidiMessageSequence track;
        track.addEvent(juce::MidiMessage::textMetaEvent(3, "The Bell Room"), 0.0);
        const auto first = std::find_if(take.begin(), take.end(), [](const Note& n) { return n.velocity > 0.0f; });
        if (first != take.end())
        {
            bool onTheBeat = true;
            double last = first->beat;
            for (auto it = first; it != take.end(); ++it)
            {
                // Not if the host stopped or looped on the way
                onTheBeat = onTheBeat && it->beat > -1.0e8 && it->beat >= last - 1.0e-6;
                last = it->beat;
            }
            const double start = onTheBeat ? std::min(first->barStart, first->beat) : 0.0;
            auto place = [&](const Note& n) { return std::max(0.0, std::round((onTheBeat ? n.beat - start : (n.seconds - first->seconds) * first->bpm / 60.0) * ticks)); };

            track.addEvent(juce::MidiMessage::tempoMetaEvent(juce::roundToInt(60.0e6 / std::clamp(first->bpm, 20.0, 999.0))), 0.0);
            track.addEvent(juce::MidiMessage::controllerEvent(1, kAsWrittenController, 127), 0.0);
            std::array<bool, 128> open {};
            double end = 0.0;
            for (auto it = first; it != take.end(); ++it)
            {
                const double at = place(*it);
                end = std::max(end, at);
                auto& isOpen = open[static_cast<size_t>(it->note)];
                if (it->velocity <= 0.0f && !isOpen)
                    continue;
                isOpen = it->velocity > 0.0f;
                track.addEvent(isOpen ? juce::MidiMessage::noteOn(1, it->note, it->velocity) : juce::MidiMessage::noteOff(1, it->note), at);
            }
            end += ticks * 0.5;
            for (int n = 0; n < 128; ++n)
                if (open[static_cast<size_t>(n)])
                    track.addEvent(juce::MidiMessage::noteOff(1, n), end);
            // Again at every bar, for playback that starts in the middle
            for (double bar = 4.0 * ticks; bar < end; bar += 4.0 * ticks)
                track.addEvent(juce::MidiMessage::controllerEvent(1, kAsWrittenController, 127), bar);
            track.addEvent(juce::MidiMessage::controllerEvent(1, kAsWrittenController, 0), end + 1.0);
        }
        juce::MidiFile file;
        file.setTicksPerQuarterNote(static_cast<int>(ticks));
        file.addTrack(track);
        return file;
    }

private:
    void emit(int at, int note, float velocity, bool writes, const Moment& moment, juce::MidiBuffer* output) noexcept
    {
        if (output != nullptr)
            output->addEvent(velocity > 0.0f ? juce::MidiMessage::noteOn(1, note, std::max(1.0f / 127.0f, velocity)) : juce::MidiMessage::noteOff(1, note), at);
        if (!writes)
            return;
        int s1, n1, s2, n2;
        fifo.prepareToWrite(1, s1, n1, s2, n2);
        if (n1 < 1)
            return;
        auto& n = buffer[static_cast<size_t>(s1)];
        n.seconds = static_cast<double>(now + at) / sampleRate;
        n.beat = moment.hasBeat ? moment.beat + at / sampleRate * moment.bpm / 60.0 : -1.0e9;
        n.bpm = moment.bpm;
        n.barStart = moment.barStart;
        n.note = note;
        n.velocity = velocity;
        fifo.finishedWrite(1);
    }

    static constexpr juce::int64 kClosed = -1, kHeld = -2;
    double sampleRate = 48000.0;
    juce::int64 now = 0, lastStroke = -1000000000;
    std::array<juce::int64, 128> closesAt {};
    std::atomic<bool> recording { false };
    juce::AbstractFifo fifo { 8192 };
    std::array<Note, 8192> buffer {};
    std::vector<Note> take;
    juce::Time takeTime;
};

} // namespace BellRoom
