#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <deque>
#include <map>

namespace BellRoom
{

/** Undo and redo for what the player changes in the window, presets included. What the host automates is left out.
    Everything here runs on the message thread, except clear(). */
class EditHistory
{
public:
    explicit EditHistory(juce::AudioProcessorValueTreeState& s) : state(s) {}

    /** What the preset menu shows goes with the values */
    std::function<int()> getProgram;
    std::function<void(int)> setProgram;

    /** Several of these inside each other are one step */
    void begin()
    {
        const juce::ScopedLock sl(lock);
        if (depth++ == 0)
        {
            open.clear();
            openProgram = getProgram();
        }
    }

    /** Call before a value changes */
    void touch(const juce::String& id)
    {
        const juce::ScopedLock sl(lock);
        if (const auto* p = state.getParameter(id); p != nullptr && depth > 0)
            open.try_emplace(id, p->getValue());
    }

    void end()
    {
        const juce::ScopedLock sl(lock);
        if (depth == 0 || --depth > 0)
            return;
        Step step { {}, openProgram, getProgram(), juce::Time::getMillisecondCounter() };
        for (const auto& [id, before] : open)
            if (const float after = state.getParameter(id)->getValue(); std::abs(after - before) > 1.0e-6f)
                step.values[id] = { before, after };
        open.clear();
        if (step.values.empty() && step.programBefore == step.programAfter)
            return;
        undone.clear();
        // Turns of the mouse wheel are one step
        if (!done.empty() && step.values.size() == 1 && done.back().values.size() == 1 && step.time - done.back().time < 400
            && done.back().values.begin()->first == step.values.begin()->first && step.programBefore == step.programAfter)
        {
            done.back().values.begin()->second.second = step.values.begin()->second.second;
            done.back().time = step.time;
            return;
        }
        done.push_back(std::move(step));
        if (done.size() > 100)
            done.pop_front();
    }

    /** The window closed in the middle of a drag */
    void finish()
    {
        const juce::ScopedLock sl(lock);
        if (depth > 0)
        {
            depth = 1;
            end();
        }
    }

    bool canUndo() const { const juce::ScopedLock sl(lock); return !done.empty(); }
    bool canRedo() const { const juce::ScopedLock sl(lock); return !undone.empty(); }
    void undo() { move(done, undone, false); }
    void redo() { move(undone, done, true); }

    /** Another project was loaded */
    void clear()
    {
        const juce::ScopedLock sl(lock);
        done.clear();
        undone.clear();
        open.clear();
        depth = 0;
    }

    struct Scope
    {
        explicit Scope(EditHistory& h) : history(h) { history.begin(); }
        ~Scope() { history.end(); }
        EditHistory& history;
        JUCE_DECLARE_NON_COPYABLE(Scope)
    };

private:
    struct Step
    {
        std::map<juce::String, std::pair<float, float>> values; // before, after
        int programBefore, programAfter;
        juce::uint32 time;
    };

    void move(std::deque<Step>& from, std::deque<Step>& to, bool forward)
    {
        finish();
        Step step;
        {
            const juce::ScopedLock sl(lock);
            if (from.empty())
                return;
            step = std::move(from.back());
            from.pop_back();
            step.time -= 1000; // the next turn of the wheel is a step of its own
            to.push_back(step);
        }
        setProgram(forward ? step.programAfter : step.programBefore);
        for (const auto& [id, value] : step.values)
        {
            auto* p = state.getParameter(id);
            p->beginChangeGesture();
            p->setValueNotifyingHost(forward ? value.second : value.first);
            p->endChangeGesture();
        }
    }

    juce::AudioProcessorValueTreeState& state;
    mutable juce::CriticalSection lock;
    std::deque<Step> done, undone;
    std::map<juce::String, float> open;
    int depth = 0, openProgram = 0;

    JUCE_DECLARE_NON_COPYABLE(EditHistory)
};

} // namespace BellRoom
