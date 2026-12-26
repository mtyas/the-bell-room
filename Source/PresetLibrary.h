#pragma once

#include "Presets.h"
#include <juce_core/juce_core.h>
#include <algorithm>
#include <map>
#include <optional>
#include <vector>

namespace BellRoom
{

/** The factory presets and the player's own, with stars and the last used ones. Message thread.

    Own presets are small XML files in Documents/mtyas/The Bell Room/Presets; a folder in there is a category.
    A preset is named by its id: the number of a factory preset, or the path of a file inside that folder. */
class PresetLibrary
{
public:
    struct Entry
    {
        juce::String id, name, category, note;
        bool own = false;
        juce::String key() const { return category + "/" + name; }
    };
    struct Sound
    {
        std::map<juce::String, float> values; // plain values keyed by ParamID
        juce::String note;
    };

    static juce::String getOwnCategory() { return "My presets"; }

    static juce::File getUserFolder() { return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("mtyas").getChildFile("The Bell Room"); }

    std::vector<Entry> getEntries() const
    {
        std::vector<Entry> all;
        const auto& factory = getFactoryPresets();
        for (size_t i = 0; i < factory.size(); ++i)
            all.push_back({ juce::String(static_cast<int>(i)), factory[i].name, factory[i].category, factory[i].note, false });

        auto files = folder.findChildFiles(juce::File::findFiles, true, juce::String("*") + kExtension);
        std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b)
        {
            const auto folders = a.getParentDirectory().getFullPathName().compareNatural(b.getParentDirectory().getFullPathName());
            return folders != 0 ? folders < 0 : a.getFileName().compareNatural(b.getFileName()) < 0;
        });
        for (const auto& file : files)
        {
            const auto parent = file.getParentDirectory();
            const auto xml = juce::parseXML(file);
            if (xml == nullptr || !xml->hasTagName(kTag))
                continue;
            all.push_back({ toId(file), file.getFileNameWithoutExtension(), parent == folder ? getOwnCategory() : parent.getFileName(), xml->getStringAttribute("note"), true });
        }
        return all;
    }

    static bool isOwn(const juce::String& id) { return id.endsWith(kExtension); }

    std::optional<Sound> read(const juce::String& id) const
    {
        const auto xml = juce::parseXML(toFile(id));
        if (xml == nullptr || !xml->hasTagName(kTag))
            return {};
        Sound sound;
        sound.note = xml->getStringAttribute("note");
        for (const auto* e : xml->getChildWithTagNameIterator("PARAM"))
            if (const double value = e->getDoubleAttribute("value"); std::isfinite(value))
                sound.values[e->getStringAttribute("id")] = static_cast<float>(value);
        return sound;
    }

    /** The id it would get. Empty if there is no usable name */
    juce::String getIdFor(const juce::String& name, const juce::String& category) const
    {
        const auto legal = clean(name), legalCategory = clean(category);
        if (legal.isEmpty())
            return {};
        const auto parent = legalCategory.isEmpty() || legalCategory == getOwnCategory() ? folder : folder.getChildFile(legalCategory);
        return toId(parent.getChildFile(legal + kExtension));
    }
    bool exists(const juce::String& id) const { return isOwn(id) && toFile(id).existsAsFile(); }

    /** False if it could not be written */
    bool save(const juce::String& id, const Sound& sound) const
    {
        juce::XmlElement xml(kTag);
        xml.setAttribute("version", 1);
        if (sound.note.isNotEmpty())
            xml.setAttribute("note", sound.note);
        for (const auto& [param, value] : sound.values)
        {
            auto* e = xml.createNewChildElement("PARAM");
            e->setAttribute("id", param);
            e->setAttribute("value", static_cast<double>(value));
        }
        const auto file = toFile(id);
        return file.getParentDirectory().createDirectory().wasOk() && xml.writeTo(file);
    }

    /** The new id, or empty if that name is taken or can't be used. Its star comes along */
    juce::String rename(const juce::String& id, const juce::String& newName) const
    {
        const auto from = toFile(id);
        const auto name = clean(newName);
        const auto to = from.getSiblingFile(name + kExtension);
        const bool onlyCase = to.getFullPathName().equalsIgnoreCase(from.getFullPathName());
        if (name.isEmpty() || !isOwn(id) || !from.existsAsFile() || (to.existsAsFile() && !onlyCase) || !from.moveFileTo(to))
            return {};
        const auto category = from.getParentDirectory() == folder ? getOwnCategory() : from.getParentDirectory().getFileName();
        for (const auto& list : { favouritesFile, recentFile() })
        {
            auto keys = readLines(list);
            if (const int at = keys.indexOf(category + "/" + from.getFileNameWithoutExtension()); at >= 0)
            {
                keys.set(at, category + "/" + name);
                writeLines(list, keys);
            }
        }
        return toId(to);
    }

    /** To the bin, so that it can be fetched back */
    bool remove(const juce::String& id) const { return exists(id) && toFile(id).moveToTrash(); }

    juce::StringArray getFavourites(const std::vector<Entry>& all) const { return toIds(readLines(favouritesFile), all); }
    juce::StringArray getRecent(const std::vector<Entry>& all) const { return toIds(readLines(recentFile()), all); }

    void setFavourite(const juce::String& key, bool shouldBe) const
    {
        auto keys = readLines(favouritesFile); // read again: another window may have changed them
        keys.removeString(key);
        if (shouldBe)
            keys.add(key);
        writeLines(favouritesFile, keys);
    }
    void addRecent(const juce::String& key) const
    {
        auto keys = readLines(recentFile());
        keys.removeString(key);
        keys.insert(0, key);
        keys.removeRange(20, keys.size());
        writeLines(recentFile(), keys);
    }

    juce::File folder = getUserFolder().getChildFile("Presets");
    /** Beside those of the other mtyas plugins */
    juce::File favouritesFile = getSettingsFolder().getChildFile("The Bell Room favourites.txt");

private:
    static constexpr const char* kExtension = ".bellpreset";
    static constexpr const char* kTag = "BellRoomPreset";

    static juce::File getSettingsFolder()
    {
        auto settings = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
       #if JUCE_MAC
        settings = settings.getChildFile("Application Support");
       #endif
        return settings.getChildFile("mtyas");
    }
    juce::File recentFile() const { return favouritesFile.getSiblingFile("The Bell Room recent.txt"); }

    static juce::String clean(const juce::String& name) { return juce::File::createLegalFileName(name.trim()).trimCharactersAtStart(".").trim().substring(0, 80); }
    juce::String toId(const juce::File& file) const { return file.getRelativePathFrom(folder).replaceCharacter('\\', '/'); }
    juce::File toFile(const juce::String& id) const
    {
        const auto file = folder.getChildFile(id);
        return file.isAChildOf(folder) ? file : juce::File();
    }

    /** Presets that a new version has put in another category keep their star */
    static juce::StringArray toIds(const juce::StringArray& keys, const std::vector<Entry>& all)
    {
        juce::StringArray ids;
        for (const auto& key : keys)
        {
            auto found = std::find_if(all.begin(), all.end(), [&](const Entry& e) { return e.key() == key; });
            if (found == all.end())
                found = std::find_if(all.begin(), all.end(), [&](const Entry& e) { return key.endsWith("/" + e.name); });
            if (found != all.end())
                ids.addIfNotAlreadyThere(found->id);
        }
        return ids;
    }
    static juce::StringArray readLines(const juce::File& file)
    {
        auto lines = juce::StringArray::fromLines(file.loadFileAsString().trim());
        lines.removeEmptyStrings();
        return lines;
    }
    static void writeLines(const juce::File& file, const juce::StringArray& lines)
    {
        file.getParentDirectory().createDirectory();
        file.replaceWithText(lines.joinIntoString("\n"));
    }
};

} // namespace BellRoom
