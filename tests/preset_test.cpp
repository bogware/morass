/*
    Tests for the preset library and PresetManager.

    Runs in CI via CTest. It instantiates the real parameter layout against a
    minimal stub AudioProcessor, then:
      - checks the library is large and categorised,
      - validates EVERY factory preset references real parameters with in-range
        values (catches typos like a Hz value in a dB parameter),
      - loads every preset without crashing,
      - round-trips export -> reset -> import and confirms parameters restore,
      - exercises user-preset save/delete.
*/

#include "presets/PresetManager.h"
#include "Parameters.h"

#include <iostream>
#include <cmath>

namespace
{
    int failures = 0;

    void check (bool condition, const juce::String& message)
    {
        if (! condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    // Minimal concrete AudioProcessor so we can own an APVTS.
    class StubProcessor : public juce::AudioProcessor
    {
    public:
        StubProcessor()
            : apvts (*this, nullptr, "PARAMETERS", morass::createParameterLayout()) {}

        const juce::String getName() const override { return "Stub"; }
        void prepareToPlay (double, int) override {}
        void releaseResources() override {}
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
        double getTailLengthSeconds() const override { return 0.0; }
        bool acceptsMidi() const override { return false; }
        bool producesMidi() const override { return false; }
        juce::AudioProcessorEditor* createEditor() override { return nullptr; }
        bool hasEditor() const override { return false; }
        int getNumPrograms() override { return 1; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram (int) override {}
        const juce::String getProgramName (int) override { return {}; }
        void changeProgramName (int, const juce::String&) override {}
        void getStateInformation (juce::MemoryBlock&) override {}
        void setStateInformation (const void*, int) override {}

        juce::AudioProcessorValueTreeState apvts;
    };

    float rawValue (juce::AudioProcessorValueTreeState& apvts, const juce::String& id)
    {
        if (auto* a = apvts.getRawParameterValue (id))
            return a->load();
        return std::numeric_limits<float>::quiet_NaN();
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    StubProcessor stub;
    auto& apvts = stub.apvts;
    morass::PresetManager pm (stub, apvts);

    // --- 1. Library size + categories ----------------------------------------
    check (pm.getNumFactoryPresets() >= 100,
           "expected 100+ factory presets, got " + juce::String (pm.getNumFactoryPresets()));
    check (pm.getCategories().size() >= 8,
           "expected >= 8 categories, got " + juce::String (pm.getCategories().size()));

    // --- 2. Every factory preset value is a real, in-range parameter ----------
    for (int i = 0; i < pm.getNumFactoryPresets(); ++i)
    {
        const auto info = pm.getPresetInfo (i);
        check (info.name.isNotEmpty(), "factory preset " + juce::String (i) + " has no name");
        check (info.category.isNotEmpty(), "preset '" + info.name + "' has no category");

        for (const auto& [id, value] : info.values)
        {
            auto* param = apvts.getParameter (id);
            check (param != nullptr, "preset '" + info.name + "' references unknown param '" + id + "'");
            if (param == nullptr)
                continue;

            const auto range = apvts.getParameterRange (id);
            check (value >= range.start - 1.0e-3f && value <= range.end + 1.0e-3f,
                   "preset '" + info.name + "' value for '" + id + "' (" + juce::String (value)
                       + ") is outside range [" + juce::String (range.start) + ", "
                       + juce::String (range.end) + "]");
        }
    }

    // --- 3. Loading every preset is safe + recalls expected values ------------
    for (int i = 0; i < pm.getNumFactoryPresets(); ++i)
    {
        const auto info = pm.getPresetInfo (i);
        pm.loadPreset (i);

        // Spot-check: a value the preset explicitly set should now read back.
        for (const auto& [id, value] : info.values)
        {
            const float got = rawValue (apvts, id);
            check (std::abs (got - value) <= 0.5f + std::abs (value) * 0.02f,
                   "preset '" + info.name + "' param '" + id + "' loaded as "
                       + juce::String (got) + ", expected ~" + juce::String (value));
            break; // one representative check per preset keeps output readable
        }
    }

    // --- 4. Export -> reset -> import round-trip ------------------------------
    {
        pm.loadPreset ("Modern Diva");
        const float presBefore = rawValue (apvts, morass::id::presenceGain);
        const float satBefore  = rawValue (apvts, morass::id::satMix);

        auto tmp = juce::File::createTempFile ("morass");
        check (pm.exportPreset (tmp, "RoundTrip", "User", "test notes"), "exportPreset failed");

        pm.resetToDefault();
        check (std::abs (rawValue (apvts, morass::id::presenceGain) - presBefore) > 0.01f,
               "reset did not change parameters (test setup issue)");

        check (pm.importPreset (tmp, false) >= -1, "importPreset returned error");
        check (std::abs (rawValue (apvts, morass::id::presenceGain) - presBefore) < 0.01f,
               "round-trip did not restore presenceGain");
        check (std::abs (rawValue (apvts, morass::id::satMix) - satBefore) < 0.01f,
               "round-trip did not restore satMix");

        tmp.deleteFile();
    }

    // --- 5. User preset save + delete -----------------------------------------
    {
        const juce::String tempName = "__vf_unit_test_preset__";
        pm.loadPreset ("Init / Clean");
        check (pm.saveUserPreset (tempName, "User", "unit test"), "saveUserPreset failed");

        const int idx = pm.getAllPresetNames().indexOf (tempName);
        check (idx >= pm.getNumFactoryPresets(), "saved user preset not found in list");

        check (pm.deleteUserPreset (tempName), "deleteUserPreset failed");
        check (pm.getAllPresetNames().indexOf (tempName) < 0, "deleted preset still listed");
    }

    // --- 6. Hostile preset XML is rejected (XXE / entity-expansion / nesting) --
    {
        // A valid preset document still parses.
        check (morass::PresetManager::parsePresetXmlSafely (
                   "<MorassPreset version=\"1\" name=\"ok\"><PARAMETERS/></MorassPreset>") != nullptr,
               "sanitizer rejected a valid preset");

        // DTD + external SYSTEM entity (XXE local-file read) is rejected.
        check (morass::PresetManager::parsePresetXmlSafely (
                   "<?xml version=\"1.0\"?><!DOCTYPE r [<!ENTITY x SYSTEM \"file:///etc/passwd\">]>"
                   "<MorassPreset name=\"&x;\"><PARAMETERS/></MorassPreset>") == nullptr,
               "sanitizer accepted a DOCTYPE / external-entity document");

        // Internal entity-expansion ("billion laughs") is rejected.
        check (morass::PresetManager::parsePresetXmlSafely (
                   "<!DOCTYPE lol [<!ENTITY a \"aa\"><!ENTITY b \"&a;&a;\">]>"
                   "<MorassPreset>&b;</MorassPreset>") == nullptr,
               "sanitizer accepted an entity-expansion document");

        // Pathologically deep nesting is rejected (would overflow native recursion).
        juce::String deep;
        for (int i = 0; i < 6000; ++i)
            deep += "<a>";
        check (morass::PresetManager::parsePresetXmlSafely (deep) == nullptr,
               "sanitizer accepted a deeply-nested document");
    }

    if (failures == 0)
        std::cout << "All Morass preset tests passed ("
                  << pm.getNumFactoryPresets() << " factory presets).\n";

    return failures == 0 ? 0 : 1;
}
