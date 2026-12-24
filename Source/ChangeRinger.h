#pragma once

#include "Parameters.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace BellRoom
{

/** A way of ringing the bells in a different order each time, written in place notation.
    "x" swaps every pair; digits name the places that stay put. "&" means the part before the comma is followed by its mirror image. */
struct RingingMethod
{
    const char* name;
    int stage;            // bells that change places
    const char* notation; // nullptr: rounds
};

inline constexpr std::array<RingingMethod, 22> kRingingMethods {{
    { kRingingMethodNames[0], 6, nullptr },
    { kRingingMethodNames[1], 8, nullptr },
    { kRingingMethodNames[2], 6, "x.16" },
    { kRingingMethodNames[3], 8, "x.18" },
    { kRingingMethodNames[4], 5, "&5.1.5.1.5,125" },
    { kRingingMethodNames[5], 6, "&x16x16x16,12" },
    { kRingingMethodNames[6], 7, "&7.1.7.1.7.1.7,127" },
    { kRingingMethodNames[7], 8, "&x18x18x18x18,12" },
    { kRingingMethodNames[8], 10, "&x10x10x10x10x10,12" },
    { kRingingMethodNames[9], 12, "&x1Tx1Tx1Tx1Tx1Tx1T,12" },
    { kRingingMethodNames[10], 5, "3.1.5.1.5.1.5.1.5.1" },
    { kRingingMethodNames[11], 7, "3.1.7.1.7.1.7.1.7.1.7.1.7.1" },
    { kRingingMethodNames[12], 9, "3.1.9.1.9.1.9.1.9.1.9.1.9.1.9.1.9.1" },
    { kRingingMethodNames[13], 5, "3.1.5.3.1.3.1.3.5.1.3.1" },
    { kRingingMethodNames[14], 7, "3.1.7.3.1.3.1.3.7.1.3.1" },
    { kRingingMethodNames[15], 6, "&34x34.16x12x16x12x16,16" },
    { kRingingMethodNames[16], 8, "&34x34.18x12x18x12x18x12x18,18" },
    { kRingingMethodNames[17], 6, "&x36x14x12x36x14x56,12" },
    { kRingingMethodNames[18], 8, "&x38x14x1258x36x14x58x16x78,12" },
    { kRingingMethodNames[19], 6, "&36x36.14x12x36.14x14.36,12" },
    { kRingingMethodNames[20], 8, "&x38x14x58x16x12x38x14x78,12" },
    { kRingingMethodNames[21], 8, "&x58x14.58x58.36.14x14.58x14x18,18" }
}};

/** Every row of a method's plain course, worked out once. Bell 0 is the treble (the highest). */
struct RingingCourse
{
    static constexpr int kMaxBells = 12;
    using Row = std::array<uint8_t, kMaxBells>;
    int bells = 0;              // with the tenor that covers an odd number of changing bells
    std::vector<Row> rows;      // the last one is rounds again

    static RingingCourse build(const RingingMethod& method);
};

/** Rings a method: says which bell sounds when. Runs on the audio thread. */
class ChangeRinger
{
public:
    struct Blow
    {
        bool sounds = false;
        int bell = 0;           // 0 is the treble
        int bells = 0;
        bool handstroke = true;
    };

    ChangeRinger();
    void prepare(double newSampleRate) noexcept { sampleRate = newSampleRate; stop(); }
    void stop() noexcept { running = false; position = 0.0; next = 0; }

    /** At the start of a block. The host's position in quarter notes, or a negative number if it has none */
    void beginBlock(const ParamSnapshot& params, double bpm, bool hostIsPlaying, bool hostHasPosition, double hostPosition) noexcept;
    void setKeyHeld(bool held) noexcept;

    /** Moves on by up to maxSamples and stops early at the next blow. Returns how far it went */
    int advance(int maxSamples, Blow& blow) noexcept;

    bool isRinging() const noexcept { return running; }
    /** The row being rung as 4 bits a bell, treble's place first, for the window; 0 when silent */
    uint64_t getRow() const noexcept;
    int getRowNumber() const noexcept;

    const RingingCourse& getCourse(int method) const noexcept { return courses[static_cast<size_t>(std::clamp(method, 1, static_cast<int>(courses.size())) - 1)]; }

private:
    const RingingCourse::Row& rowAt(const RingingCourse& course, int64_t row) const noexcept;
    double blowTime(int64_t k) const noexcept;
    void updateRunning(bool shouldRun) noexcept;
    void findNext() noexcept;

    std::vector<RingingCourse> courses;
    RingingCourse::Row rounds {};
    double sampleRate = 48000.0;
    bool running = false, keyHeld = false, hostPlaying = false;
    int method = 0, start = 0;
    double striking = 0.0;     // how unevenly the band rings, 0 to 1
    double position = 0.0;     // in blows since the start
    double blowsPerSample = 0.0;
    int64_t next = 0;
    int64_t lastRow = -1;
};

} // namespace BellRoom
