#include "presets/PresetManager.h"
#include "presets/FactoryPresets.h"

namespace vf
{
PresetManager::PresetManager (juce::AudioProcessor& processor,
                              juce::AudioProcessorValueTreeState& state)
    : audioProcessor (processor), apvts (state)
{
    factoryPresets = getFactoryPresets();

    auto dir = getUserPresetDirectory();
    if (! dir.exists())
        dir.createDirectory();
}

juce::File PresetManager::getUserPresetDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Morass Audio")
               .getChildFile ("VocalForge")
               .getChildFile ("Presets");
}

juce::Array<juce::File> PresetManager::getUserPresetFiles() const
{
    juce::Array<juce::File> files;
    getUserPresetDirectory().findChildFiles (files, juce::File::findFiles, false,
                                             juce::String ("*") + presetExtension);
    // Stable alphabetical order.
    std::sort (files.begin(), files.end(),
               [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension() < b.getFileNameWithoutExtension(); });
    return files;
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
}

void PresetManager::loadPreset (int index)
{
    const int numFactory = getNumFactoryPresets();
    const auto userFiles = getUserPresetFiles();

    if (index < 0 || index >= numFactory + userFiles.size())
        return;

    if (index < numFactory)
    {
        applyPreset (factoryPresets[(size_t) index]);
    }
    else
    {
        const auto file = userFiles[index - numFactory];
        if (auto xml = juce::XmlDocument::parse (file))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }

    currentIndex = index;
}

void PresetManager::loadPreset (const juce::String& name)
{
    const auto names = getAllPresetNames();
    const int index = names.indexOf (name);
    if (index >= 0)
        loadPreset (index);
}

bool PresetManager::saveUserPreset (const juce::String& name)
{
    if (name.isEmpty())
        return false;

    auto dir = getUserPresetDirectory();
    if (! dir.exists() && ! dir.createDirectory())
        return false;

    auto file = dir.getChildFile (juce::File::createLegalFileName (name) + presetExtension);
    const auto state = apvts.copyState();

    if (auto xml = state.createXml())
        return xml->writeTo (file);

    return false;
}

bool PresetManager::deleteUserPreset (const juce::String& name)
{
    auto file = getUserPresetDirectory()
                    .getChildFile (juce::File::createLegalFileName (name) + presetExtension);
    return file.existsAsFile() && file.deleteFile();
}
} // namespace vf
