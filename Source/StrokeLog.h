#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace BellRoom
{

/** Every stroke that sounds in one block: from keys, from shaking, from the stage and from change ringing */
class StrokeLog
{
public:
    struct Entry
    {
        int at = 0;
        int note = 0;
        float velocity = 0.0f; // 0 when the hand lets go
        bool rung = false;     // by a ringing method: nobody holds it
    };

    void clear() noexcept { count = 0; }
    void strike(int at, int note, float velocity, bool rung = false) noexcept { add({ at, note, std::max(0.01f, velocity), rung }); }
    void release(int at, int note) noexcept { add({ at, note, 0.0f, false }); }

    /** The voices report one after another: this puts their strokes in order */
    void sort() noexcept
    {
        for (int i = 1; i < count; ++i)
        {
            const Entry moved = entries[static_cast<size_t>(i)];
            int j = i;
            for (; j > 0 && entries[static_cast<size_t>(j - 1)].at > moved.at; --j)
                entries[static_cast<size_t>(j)] = entries[static_cast<size_t>(j - 1)];
            entries[static_cast<size_t>(j)] = moved;
        }
    }
    const Entry* begin() const noexcept { return entries.data(); }
    const Entry* end() const noexcept { return entries.data() + count; }

private:
    void add(const Entry& e) noexcept
    {
        if (count < static_cast<int>(entries.size()))
            entries[static_cast<size_t>(count++)] = e;
    }
    std::array<Entry, 1024> entries {};
    int count = 0;
};

} // namespace BellRoom
