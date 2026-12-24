#include "UserAudio.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <cmath>

namespace BellRoom
{

namespace
{
    juce::MemoryBlock pack(const juce::AudioBuffer<float>& audio, double sampleRate)
    {
        juce::MemoryBlock block;
        juce::FlacAudioFormat flac;
        auto stream = std::make_unique<juce::MemoryOutputStream>(block, false);
        std::unique_ptr<juce::AudioFormatWriter> writer(flac.createWriterFor(stream.get(), sampleRate, static_cast<unsigned int>(audio.getNumChannels()), 24, {}, 5));
        if (writer == nullptr)
            return {};
        stream.release(); // now the writer's
        writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());
        writer.reset();
        return block;
    }
}

std::optional<UserSound> UserSound::fromFile(const juce::File& file, double maxSeconds, int maxChannels, juce::String& error)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples < 64 || reader->sampleRate < 8000.0)
    {
        error = "Couldn't read " + file.getFileName();
        return {};
    }

    UserSound sound;
    sound.name = file.getFileNameWithoutExtension();
    // FLAC only stores whole sample rates
    sound.sampleRate = std::round(reader->sampleRate);
    const auto wanted = static_cast<juce::int64>(maxSeconds * reader->sampleRate);
    const int length = static_cast<int>(std::min(reader->lengthInSamples, wanted));
    juce::AudioBuffer<float> all(static_cast<int>(reader->numChannels), length);
    reader->read(&all, 0, length, 0, true, true);

    const int channels = std::min(maxChannels, all.getNumChannels());
    sound.audio.setSize(channels, length);
    sound.audio.clear();
    if (channels == 1)
        for (int c = 0; c < all.getNumChannels(); ++c)
            sound.audio.addFrom(0, 0, all, c, 0, length, 1.0f / static_cast<float>(all.getNumChannels()));
    else
        for (int c = 0; c < channels; ++c)
            sound.audio.copyFrom(c, 0, all, c, 0, length);

    if (reader->lengthInSamples > length)
        sound.audio.applyGainRamp(length * 9 / 10, length - length * 9 / 10, 1.0f, 0.0f);

    const float peak = sound.audio.getMagnitude(0, length);
    if (!(peak > 1.0e-5f) || peak > 1.0e6f)
    {
        error = file.getFileName() + " is silent";
        return {};
    }
    sound.audio.applyGain(0.89f / peak);
    sound.packed = pack(sound.audio, sound.sampleRate);
    return sound;
}

std::optional<UserSound> UserSound::fromPacked(const juce::String& name, const juce::MemoryBlock& data)
{
    juce::FlacAudioFormat flac;
    std::unique_ptr<juce::AudioFormatReader> reader(flac.createReaderFor(new juce::MemoryInputStream(data, false), true));
    if (reader == nullptr || reader->lengthInSamples < 64 || reader->lengthInSamples > 20 * 200000 || reader->numChannels > 2)
        return {};
    UserSound sound;
    sound.name = name;
    sound.sampleRate = reader->sampleRate;
    sound.audio.setSize(static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
    reader->read(&sound.audio, 0, sound.audio.getNumSamples(), 0, true, true);
    sound.packed = data;
    return sound;
}

int findNoteInName(const juce::String& name)
{
    auto words = juce::StringArray::fromTokens(name.replaceCharacters("_-.()[]", "       "), " ", {});
    words.removeEmptyStrings();
    for (int i = words.size(); --i >= 0;)
    {
        const auto word = words[i].toUpperCase();
        static const juce::String letters("C D EF G A B");
        const int step = letters.indexOfChar(word[0]);
        if (step >= 0 && word[0] != ' ')
        {
            auto rest = word.substring(1);
            int shift = 0;
            if (rest.startsWithChar('#')) { shift = 1; rest = rest.substring(1); }
            else if (rest.startsWithChar('B')) { shift = -1; rest = rest.substring(1); }
            if (rest.isNotEmpty() && rest.length() <= 2 && rest.containsOnly("-0123456789"))
            {
                const int note = (rest.getIntValue() + 1) * 12 + step + shift;
                if (note >= 0 && note <= 127) return note;
            }
        }
    }
    for (int i = words.size(); --i >= 0;)
        if (words[i].containsOnly("0123456789") && words[i].length() >= 2)
            if (const int note = words[i].getIntValue(); note >= 21 && note <= 120)
                return note;
    return -1;
}

double findStruckNote(const juce::AudioBuffer<float>& audio, double sampleRate)
{
    constexpr int order = 15, size = 1 << order;
    std::vector<float> data(static_cast<size_t>(size * 2), 0.0f);
    const float* in = audio.getReadPointer(0);

    // Start a little after the loudest moment, once the clapper's click has gone
    int loudest = 0;
    float peak = 0.0f;
    for (int i = 0; i < audio.getNumSamples(); ++i)
        if (std::abs(in[i]) > peak) { peak = std::abs(in[i]); loudest = i; }
    const int start = std::min(loudest + static_cast<int>(0.03 * sampleRate), std::max(0, audio.getNumSamples() - 4096));
    const int length = std::min(size, audio.getNumSamples() - start);
    for (int i = 0; i < length; ++i)
        data[static_cast<size_t>(i)] = in[start + i] * (0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(length)));

    juce::dsp::FFT fft(order);
    fft.performFrequencyOnlyForwardTransform(data.data());
    const double hzPerBin = sampleRate / size;
    const int first = std::max(2, static_cast<int>(60.0 / hzPerBin)), last = std::min(size / 2 - 2, static_cast<int>(6000.0 / hzPerBin));
    int best = first;
    for (int i = first; i <= last; ++i)
        if (data[static_cast<size_t>(i)] > data[static_cast<size_t>(best)])
            best = i;
    const auto level = [&data](int i) { return std::log(std::max(1.0e-12f, data[static_cast<size_t>(i)])); };
    const double a = level(best - 1), b = level(best), c = level(best + 1);
    const double bend = a - 2.0 * b + c;
    const double offset = std::abs(bend) > 1.0e-9 ? std::clamp(0.5 * (a - c) / bend, -0.5, 0.5) : 0.0;
    return 69.0 + 12.0 * std::log2((best + offset) * hzPerBin / 440.0);
}

UserBellSet UserBellSet::fromFiles(const juce::Array<juce::File>& files, juce::String& error)
{
    UserBellSet set;
    struct Take { UserSound sound; juce::String bell; bool hard; };
    std::vector<Take> takes;
    for (const auto& file : files)
    {
        if (static_cast<int>(takes.size()) >= 2 * kMaxBells)
            break;
        juce::String problem;
        if (auto sound = UserSound::fromFile(file, kMaxSeconds, 1, problem))
        {
            auto bell = sound->name;
            const bool hard = bell.containsIgnoreCase("hard");
            for (const auto* word : { "hard", "soft" })
                bell = bell.replace(word, "", true);
            takes.push_back({ std::move(*sound), bell.trimCharactersAtEnd(" -_").trim(), hard });
        }
        else
            error = problem;
    }

    // Soft takes first, so that a hard one finds its partner
    std::stable_sort(takes.begin(), takes.end(), [](const Take& a, const Take& b) { return !a.hard && b.hard; });
    for (auto& take : takes)
    {
        const auto partner = std::find_if(set.bells.begin(), set.bells.end(),
                                          [&take](const UserBell& b) { return take.hard && b.name == take.bell && b.hard.packed.isEmpty(); });
        if (partner != set.bells.end())
        {
            partner->hard = std::move(take.sound);
            continue;
        }
        if (static_cast<int>(set.bells.size()) >= kMaxBells)
        {
            error = "Only the first " + juce::String(kMaxBells) + " bells were loaded";
            break;
        }
        UserBell bell;
        bell.name = take.bell;
        const int named = findNoteInName(take.bell);
        bell.rootNote = named >= 0 ? named : findStruckNote(take.sound.audio, take.sound.sampleRate);
        bell.soft = std::move(take.sound);
        set.bells.push_back(std::move(bell));
    }
    std::sort(set.bells.begin(), set.bells.end(), [](const UserBell& a, const UserBell& b) { return a.rootNote < b.rootNote; });
    return set;
}

juce::ValueTree UserBellSet::toTree() const
{
    juce::ValueTree tree("UserBells");
    for (const auto& bell : bells)
    {
        juce::ValueTree child("Bell");
        child.setProperty("name", bell.name, nullptr);
        child.setProperty("root", bell.rootNote, nullptr);
        child.setProperty("soft", bell.soft.packed.toBase64Encoding(), nullptr);
        if (!bell.hard.packed.isEmpty())
            child.setProperty("hard", bell.hard.packed.toBase64Encoding(), nullptr);
        tree.appendChild(child, nullptr);
    }
    return tree;
}

UserBellSet UserBellSet::fromTree(const juce::ValueTree& tree)
{
    UserBellSet set;
    for (const auto& child : tree)
    {
        if (static_cast<int>(set.bells.size()) >= kMaxBells)
            break;
        auto unpack = [&child](const char* id) -> std::optional<UserSound>
        {
            juce::MemoryBlock data;
            if (!data.fromBase64Encoding(child[id].toString()) || data.isEmpty())
                return {};
            return UserSound::fromPacked(child["name"].toString(), data);
        };
        UserBell bell;
        bell.name = child["name"].toString();
        const double root = child["root"];
        bell.rootNote = std::isfinite(root) ? std::clamp(root, 0.0, 127.0) : 72.0;
        if (auto soft = unpack("soft"))
            bell.soft = std::move(*soft);
        else
            continue;
        if (auto hard = unpack("hard"))
            bell.hard = std::move(*hard);
        set.bells.push_back(std::move(bell));
    }
    return set;
}

} // namespace BellRoom
