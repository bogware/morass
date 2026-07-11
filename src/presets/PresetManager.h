#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include <vector>

namespace morass
{
/** A named, categorised, sparse snapshot of parameter values (plain units). */
struct Preset
{
    juce::String name;
    juce::String category;
    juce::StringArray tags;
    juce::String author = "Factory";
    juce::String notes;
    std::map<juce::String, float> values;   // sparse: only what differs from default
};

/**
    Manages the factory and user preset library.

    Factory presets are compiled in (see FactoryPresets.h) and carry category /
    tag / notes metadata. User presets are saved as a small wrapped XML document
    (`.morass`) that embeds both the metadata and the full APVTS state, so they
    can be shared and re-imported with their metadata intact.

    Presets are also exposed to the host as programs.
*/
class PresetManager
{
public:
    PresetManager (juce::AudioProcessor& processor,
                   juce::AudioProcessorValueTreeState& state);

    //==============================================================================
    // Listing
    int getNumPresets() const;
    juce::StringArray getAllPresetNames() const;
    int getNumFactoryPresets() const noexcept { return (int) factoryPresets.size(); }

    /** Distinct categories in library order, with "User" appended if user presets exist. */
    juce::StringArray getCategories() const;
    /** Indices (into the full list) of presets in a given category. */
    juce::Array<int> getPresetIndicesForCategory (const juce::String& category) const;

    /** Metadata for a preset by index (factory or user). */
    Preset getPresetInfo (int index) const;

    int getCurrentPresetIndex() const noexcept { return currentIndex; }
    juce::String getCurrentPresetName() const;

    /** Set the displayed preset metadata without applying it (used on state
        restore, where the parameters are already loaded). */
    void setCurrentInfo (const juce::String& name,
                         const juce::String& category,
                         const juce::String& notes);
    juce::String getCurrentPresetNotes() const;
    juce::String getCurrentPresetCategory() const;

    //==============================================================================
    // Loading
    void loadPreset (int index);
    void loadPreset (const juce::String& name);
    void resetToDefault();

    //==============================================================================
    // User presets + sharing
    bool saveUserPreset (const juce::String& name,
                         const juce::String& category = "User",
                         const juce::String& notes = {});
    bool deleteUserPreset (const juce::String& name);

    /** Write the current state + metadata to an arbitrary file (sharing). */
    bool exportPreset (const juce::File& file,
                       const juce::String& name,
                       const juce::String& category = "User",
                       const juce::String& notes = {}) const;

    /** Load a .morass (or legacy raw-state) file. If copyToLibrary, also copies
        it into the user preset folder. Returns the resulting preset index or -1. */
    int importPreset (const juce::File& file, bool copyToLibrary);

    static juce::File getUserPresetDirectory();

    /** Defensively parse preset XML text. Rejects DTDs / entity declarations —
        which enable XML external-entity (XXE) local-file reads and entity-expansion
        ("billion laughs") denial-of-service — and implausibly large or deeply-nested
        documents. Returns nullptr on rejection or parse failure. Public + static so
        it can be unit-tested directly. */
    static std::unique_ptr<juce::XmlElement> parsePresetXmlSafely (const juce::String& xmlText);

    /** Re-scan the user preset directory from disk. Call after external changes;
        save/delete/import refresh automatically. */
    void refreshUserPresets();

private:
    void applyPreset (const Preset& preset);
    bool applyStateFromFile (const juce::File& file, Preset& metadataOut);
    std::unique_ptr<juce::XmlElement> buildPresetXml (const juce::String& name,
                                                      const juce::String& category,
                                                      const juce::String& notes) const;
    const juce::Array<juce::File>& getUserPresetFiles() const { return cachedUserFiles; }
    juce::Array<juce::File> scanUserPresetFiles() const;

    juce::AudioProcessor& audioProcessor;
    juce::AudioProcessorValueTreeState& apvts;
    std::vector<Preset> factoryPresets;
    juce::Array<juce::File> cachedUserFiles;   // cached directory scan
    int currentIndex = 0;
    Preset currentInfo;     // metadata of the currently loaded preset

    static constexpr const char* presetExtension = ".morass";
    static constexpr const char* rootTag = "MorassPreset";

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};
} // namespace morass
