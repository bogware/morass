#include "presets/PresetManager.h"
#include "presets/FactoryPresets.h"
#include <algorithm>

namespace morass
{
std::unique_ptr<juce::XmlElement> PresetManager::parsePresetXmlSafely (const juce::String& xmlText)
{
    // Preset documents are a few KB; anything large is malformed or hostile.
    constexpr int maxChars = 1 << 20; // ~1 MB of text
    if (xmlText.isEmpty() || xmlText.length() > maxChars)
        return {};

    // Reject DTDs / entity declarations outright. A legitimate .morass never needs
    // them, and they enable XML external-entity (XXE) local-file reads and
    // entity-expansion ("billion laughs") denial-of-service. Parsing the String
    // (rather than the File) also denies the parser a FileInputSource, so even a
    // slipped-through external SYSTEM entity cannot read a local file.
    if (xmlText.containsIgnoreCase ("<!DOCTYPE") || xmlText.containsIgnoreCase ("<!ENTITY"))
        return {};

    // Bound the element count (hence nesting depth) so a deeply-nested document
    // cannot overflow the parser's native recursion. Real presets have < 100 tags.
    const auto raw = xmlText.toStdString();
    if (std::count (raw.begin(), raw.end(), '<') > 5000)
        return {};

    return juce::XmlDocument::parse (xmlText);
}

namespace
{
    // Size-guarded load + defensive parse for a preset file on disk.
    std::unique_ptr<juce::XmlElement> parsePresetFile (const juce::File& file)
    {
        const auto size = file.getSize();
        if (size <= 0 || size > (1 << 20))
            return {};
        return PresetManager::parsePresetXmlSafely (file.loadFileAsString());
    }
}

PresetManager::PresetManager (juce::AudioProcessor& processor,
                              juce::AudioProcessorValueTreeState& state)
    : audioProcessor (processor), apvts (state)
{
    factoryPresets = getFactoryPresets();
    if (! factoryPresets.empty())
        currentInfo = factoryPresets.front();

    auto dir = getUserPresetDirectory();
    if (! dir.exists())
        dir.createDirectory();

    refreshUserPresets();
}

juce::File PresetManager::getUserPresetDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Morass Audio")
               .getChildFile ("Morass")
               .getChildFile ("Presets");
}

juce::Array<juce::File> PresetManager::scanUserPresetFiles() const
{
    juce::Array<juce::File> files;
    getUserPresetDirectory().findChildFiles (files, juce::File::findFiles, false,
                                             juce::String ("*") + presetExtension);
    std::sort (files.begin(), files.end(),
               [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension().compareIgnoreCase (b.getFileNameWithoutExtension()) < 0; });
    return files;
}

void PresetManager::refreshUserPresets()
{
    cachedUserFiles = scanUserPresetFiles();
}

int PresetManager::getNumPresets() const
{
    return (int) factoryPresets.size() + getUserPresetFiles().size();
}

juce::StringArray PresetManager::getAllPresetNames() const
{
    juce::StringArray names;
    for (const auto& p : factoryPresets)
        names.add (p.name);
    for (const auto& f : getUserPresetFiles())
        names.add (f.getFileNameWithoutExtension());
    return names;
}

juce::StringArray PresetManager::getCategories() const
{
    juce::StringArray cats;
    for (const auto& p : factoryPresets)
        cats.addIfNotAlreadyThere (p.category);
    if (getUserPresetFiles().size() > 0)
        cats.addIfNotAlreadyThere ("User");
    return cats;
}

juce::Array<int> PresetManager::getPresetIndicesForCategory (const juce::String& category) const
{
    juce::Array<int> indices;
    const int numFactory = (int) factoryPresets.size();

    if (category == "User")
    {
        const int numUser = getUserPresetFiles().size();
        for (int i = 0; i < numUser; ++i)
            indices.add (numFactory + i);
    }
    else
    {
        for (int i = 0; i < numFactory; ++i)
            if (factoryPresets[(size_t) i].category == category)
                indices.add (i);
    }
    return indices;
}

Preset PresetManager::getPresetInfo (int index) const
{
    const int numFactory = (int) factoryPresets.size();
    if (index >= 0 && index < numFactory)
        return factoryPresets[(size_t) index];

    const auto files = getUserPresetFiles();
    const int userIdx = index - numFactory;
    Preset p;
    if (userIdx >= 0 && userIdx < files.size())
    {
        const auto& f = files[userIdx];
        p.name = f.getFileNameWithoutExtension();
        p.category = "User";
        p.author = "User";
        if (auto xml = parsePresetFile (f))
        {
            if (xml->hasTagName (rootTag))
            {
                p.name   = xml->getStringAttribute ("name", p.name);
                p.author = xml->getStringAttribute ("author", "User");
                p.notes  = xml->getStringAttribute ("notes");
                p.tags   = juce::StringArray::fromTokens (xml->getStringAttribute ("tags"), ";", "");
            }
        }
    }
    return p;
}

void PresetManager::setCurrentInfo (const juce::String& name,
                                    const juce::String& category,
                                    const juce::String& notes)
{
    currentInfo.name = name;
    currentInfo.category = category;
    currentInfo.notes = notes;

    const int idx = getAllPresetNames().indexOf (name);
    if (idx >= 0)
        currentIndex = idx;
}

juce::String PresetManager::getCurrentPresetName() const     { return currentInfo.name; }
juce::String PresetManager::getCurrentPresetNotes() const    { return currentInfo.notes; }
juce::String PresetManager::getCurrentPresetCategory() const { return currentInfo.category; }

void PresetManager::resetToDefault()
{
    for (auto* param : audioProcessor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            ranged->setValueNotifyingHost (ranged->getDefaultValue());
}

void PresetManager::applyPreset (const Preset& preset)
{
    resetToDefault();

    for (const auto& [id, value] : preset.values)
    {
        if (auto* param = apvts.getParameter (id))
        {
            const auto range = apvts.getParameterRange (id);
            param->setValueNotifyingHost (range.convertTo0to1 (value));
        }
    }
    currentInfo = preset;
}

void PresetManager::loadPreset (int index)
{
    const int numFactory = (int) factoryPresets.size();
    const auto userFiles = getUserPresetFiles();

    if (index < 0 || index >= numFactory + userFiles.size())
        return;

    if (index < numFactory)
    {
        applyPreset (factoryPresets[(size_t) index]);
    }
    else
    {
        Preset meta;
        if (applyStateFromFile (userFiles[index - numFactory], meta))
            currentInfo = meta;
    }

    currentIndex = index;
}

void PresetManager::loadPreset (const juce::String& name)
{
    const int index = getAllPresetNames().indexOf (name);
    if (index >= 0)
        loadPreset (index);
}

std::unique_ptr<juce::XmlElement> PresetManager::buildPresetXml (const juce::String& name,
                                                                 const juce::String& category,
                                                                 const juce::String& notes) const
{
    auto root = std::make_unique<juce::XmlElement> (rootTag);
    root->setAttribute ("version", 1);
    root->setAttribute ("name", name);
    root->setAttribute ("author", "User");
    root->setAttribute ("category", category);
    root->setAttribute ("notes", notes);

    if (auto stateXml = apvts.copyState().createXml())
        root->addChildElement (stateXml.release());

    return root;
}

bool PresetManager::exportPreset (const juce::File& file, const juce::String& name,
                                  const juce::String& category, const juce::String& notes) const
{
    if (auto xml = buildPresetXml (name, category, notes))
        return xml->writeTo (file);
    return false;
}

bool PresetManager::saveUserPreset (const juce::String& name, const juce::String& category,
                                    const juce::String& notes)
{
    if (name.isEmpty())
        return false;

    auto dir = getUserPresetDirectory();
    if (! dir.exists() && ! dir.createDirectory())
        return false;

    auto file = dir.getChildFile (juce::File::createLegalFileName (name) + presetExtension);
    if (exportPreset (file, name, category, notes))
    {
        currentInfo = { name, category, {}, "User", notes, {} };
        refreshUserPresets();
        return true;
    }
    return false;
}

bool PresetManager::deleteUserPreset (const juce::String& name)
{
    auto file = getUserPresetDirectory()
                    .getChildFile (juce::File::createLegalFileName (name) + presetExtension);
    if (file.existsAsFile() && file.deleteFile())
    {
        refreshUserPresets();
        return true;
    }
    return false;
}

bool PresetManager::applyStateFromFile (const juce::File& file, Preset& metadataOut)
{
    auto xml = parsePresetFile (file);
    if (xml == nullptr)
        return false;

    const auto stateType = apvts.state.getType().toString();

    if (xml->hasTagName (rootTag))
    {
        metadataOut.name     = xml->getStringAttribute ("name", file.getFileNameWithoutExtension());
        metadataOut.author   = xml->getStringAttribute ("author", "User");
        metadataOut.category = xml->getStringAttribute ("category", "User");
        metadataOut.notes    = xml->getStringAttribute ("notes");
        metadataOut.tags     = juce::StringArray::fromTokens (xml->getStringAttribute ("tags"), ";", "");

        if (auto* child = xml->getChildByName (stateType))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*child));
            return true;
        }
        return false;
    }

    if (xml->hasTagName (stateType))   // legacy raw-state preset
    {
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
        metadataOut.name = file.getFileNameWithoutExtension();
        metadataOut.category = "User";
        metadataOut.author = "User";
        return true;
    }

    return false;
}

int PresetManager::importPreset (const juce::File& file, bool copyToLibrary)
{
    Preset meta;
    if (! applyStateFromFile (file, meta))
        return -1;

    if (copyToLibrary)
    {
        auto dest = getUserPresetDirectory()
                        .getChildFile (juce::File::createLegalFileName (meta.name) + presetExtension);
        if (file != dest)
            file.copyFileTo (dest);

        refreshUserPresets();
        const int idx = getAllPresetNames().indexOf (dest.getFileNameWithoutExtension());
        currentInfo = meta;
        if (idx >= 0)
            currentIndex = idx;
        return idx;
    }

    currentInfo = meta;
    return currentIndex;
}
} // namespace morass
