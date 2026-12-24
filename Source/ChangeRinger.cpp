#include "ChangeRinger.h"
#include <algorithm>
#include <cstring>

namespace BellRoom
{

namespace
{
    int placeOf(char c) noexcept
    {
        if (c >= '1' && c <= '9') return c - '1';
        if (c == '0') return 9;
        if (c == 'E') return 10;
        if (c == 'T') return 11;
        return -1;
    }

    // Each change as a set of places that stay put; no places means that every pair swaps
    std::vector<uint32_t> parseChanges(const char* text)
    {
        const bool mirrored = *text == '&';
        std::vector<uint32_t> changes, ending;
        auto* target = &changes;
        uint32_t places = 0;
        auto finish = [&] { if (places != 0) { target->push_back(places); places = 0; } };
        for (; *text != 0; ++text)
        {
            if (*text == 'x') { finish(); target->push_back(0); }
            else if (*text == '.') finish();
            else if (*text == ',') { finish(); target = &ending; }
            else if (const int place = placeOf(*text); place >= 0) places |= 1u << place;
        }
        finish();
        if (mirrored)
            for (int i = static_cast<int>(changes.size()) - 2; i >= 0; --i)
                changes.push_back(changes[static_cast<size_t>(i)]);
        changes.insert(changes.end(), ending.begin(), ending.end());
        return changes;
    }

    float jitterOf(int64_t k) noexcept
    {
        uint32_t h = static_cast<uint32_t>(k) * 2654435761u;
        h = (h ^ (h >> 15)) * 0x85ebca6bu;
        h ^= h >> 13;
        return static_cast<float>(h & 0xffff) / 65535.0f;
    }
}

RingingCourse RingingCourse::build(const RingingMethod& method)
{
    RingingCourse course;
    course.bells = method.stage + (method.stage % 2);
    Row row {};
    for (int i = 0; i < kMaxBells; ++i)
        row[static_cast<size_t>(i)] = static_cast<uint8_t>(i);
    const Row home = row;

    if (method.notation == nullptr)
    {
        course.rows = { home, home };
        return course;
    }

    const auto changes = parseChanges(method.notation);
    do
    {
        for (const auto places : changes)
        {
            for (int i = 0; i + 1 < method.stage;)
            {
                if ((places >> i) & 1u) { ++i; continue; }
                std::swap(row[static_cast<size_t>(i)], row[static_cast<size_t>(i + 1)]);
                i += 2;
            }
            course.rows.push_back(row);
        }
    } while (row != home && course.rows.size() < 1000);
    return course;
}

ChangeRinger::ChangeRinger()
{
    for (const auto& m : kRingingMethods)
        courses.push_back(RingingCourse::build(m));
    for (int i = 0; i < RingingCourse::kMaxBells; ++i)
        rounds[static_cast<size_t>(i)] = static_cast<uint8_t>(i);
}

double ChangeRinger::blowTime(int64_t k) const noexcept
{
    return static_cast<double>(k) + 0.4 * striking * static_cast<double>(jitterOf(k));
}

void ChangeRinger::findNext() noexcept
{
    next = static_cast<int64_t>(std::floor(position)) - 1;
    while (blowTime(next) < position - 1e-6)
        ++next;
}

void ChangeRinger::updateRunning(bool shouldRun) noexcept
{
    if (shouldRun && !running)
    {
        position = 0.0;
        next = 0;
        lastRow = -1;
    }
    running = shouldRun;
}

void ChangeRinger::setKeyHeld(bool held) noexcept
{
    keyHeld = held;
    if (start == 1)
        updateRunning(method > 0 && keyHeld);
}

void ChangeRinger::beginBlock(const ParamSnapshot& params, double bpm, bool isPlaying, bool hasPosition, double hostPosition) noexcept
{
    method = std::clamp(params.ringMethod, 0, static_cast<int>(courses.size()));
    start = params.ringStart;
    striking = static_cast<double>(std::clamp(params.ringStriking, 0.0f, 1.0f));
    hostPlaying = isPlaying;

    const double beats = static_cast<double>(divisionBeats(params.ringDiv));
    const double seconds = params.ringSync ? beats * 60.0 / std::clamp(bpm, 20.0, 400.0)
                                           : static_cast<double>(std::clamp(params.ringGap, 40.0f, 2000.0f)) * 0.001;
    blowsPerSample = 1.0 / std::max(1.0, seconds * sampleRate);

    updateRunning(method > 0 && (start == 2 || (start == 0 && hostPlaying) || (start == 1 && keyHeld)));

    if (running && start == 0 && params.ringSync && hasPosition)
    {
        const double target = hostPosition / beats;
        const bool jumped = std::abs(target - position) > 0.02;
        position = target;
        if (jumped)
            findNext();
    }
}

const RingingCourse::Row& ChangeRinger::rowAt(const RingingCourse& course, int64_t row) const noexcept
{
    if (row < 2 || course.rows.empty()) // a whole pull of rounds first
        return rounds;
    return course.rows[static_cast<size_t>((row - 2) % static_cast<int64_t>(course.rows.size()))];
}

int ChangeRinger::advance(int maxSamples, Blow& blow) noexcept
{
    blow = {};
    if (!running)
        return maxSamples;

    const double distance = std::max(0.0, (blowTime(next) - position) / blowsPerSample);
    if (distance >= static_cast<double>(maxSamples))
    {
        position += static_cast<double>(maxSamples) * blowsPerSample;
        return maxSamples;
    }

    const int samples = std::min(maxSamples, static_cast<int>(std::ceil(distance)));
    position += static_cast<double>(samples) * blowsPerSample;

    // Two rows make a whole pull, followed by the gap that ringers leave before the next handstroke
    const auto& course = getCourse(method);
    const int64_t pull = 2 * course.bells + 1;
    if (next >= 0)
    {
        const auto slot = static_cast<int>(next % pull);
        if (slot < 2 * course.bells)
        {
            lastRow = 2 * (next / pull) + (slot >= course.bells ? 1 : 0);
            blow.sounds = true;
            blow.bells = course.bells;
            blow.handstroke = slot < course.bells;
            blow.bell = rowAt(course, lastRow)[static_cast<size_t>(slot % course.bells)];
        }
    }
    ++next;
    return samples;
}

uint64_t ChangeRinger::getRow() const noexcept
{
    if (!running || lastRow < 0)
        return 0;
    const auto& course = getCourse(method);
    const auto& row = rowAt(course, lastRow);
    uint64_t packed = 0;
    for (int i = 0; i < course.bells; ++i)
        packed |= static_cast<uint64_t>(row[static_cast<size_t>(i)] + 1) << (4 * i);
    return packed;
}

int ChangeRinger::getRowNumber() const noexcept
{
    if (!running || lastRow < 2)
        return 0;
    const auto length = static_cast<int64_t>(getCourse(method).rows.size());
    return static_cast<int>((lastRow - 2) % length) + 1;
}

} // namespace BellRoom
