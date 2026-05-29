#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include <vector>

namespace vf
{
/** A named, sparse snapshot of parameter values (plain units). */
struct Preset
{
    juce::String name;
    std::map<juce::String, float> values;
};

/**
    Manages factory and user presets for the plugin.

    Factory presets are compiled in (see FactoryPresets.h). User presets are
    saved as XML state files under the OS user-data directory, so they survive
    across sessions and DAWs.
*/
class PresetManager
{
public:
    PresetManager (juce::AudioProcessor& processor,
                   juce::AudioProcessorValueTreeState& state);

    /** Factory preset names followed by user preset names. */
    juce::StringArray getAllPresetNames() const;
    int  getNumFactoryPresets() const noexcept { return (int) factoryPresets.size(); }
    int  getCurrentPresetIndex() const noexcept { return currentIndex; }

    void loadPreset (int index);
    void loadPreset (const juce::String& name);

    /** Reset every parameter to its registered default. */
    void resetToDefault();

    /** Save the current parameter state as a user preset. Returns false on failure. */
    bool saveUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name);

    static juce::File getUserPresetDirectory();

private:
    void applyPreset (const Preset& preset);
    juce::Array<juce::File> getUserPresetFiles() const;

    juce::AudioProcessor& audioProcessor;
    juce::AudioProcessorValueTreeState& apvts;
    std::vector<Preset> factoryPresets;
    int currentIndex = 0;

    static constexpr const char* presetExtension = ".vfpreset";

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};
} // namespace vf
