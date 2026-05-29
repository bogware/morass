#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "gui/VocalForgeLookAndFeel.h"

/**
    Data-driven editor.

    The UI is generated from a table of sections, each holding a list of
    parameter IDs. Add a parameter to that table (see PluginEditor.cpp) and a
    labelled knob — fully attached to the parameter — appears automatically.
*/
class VocalForgeAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit VocalForgeAudioProcessorEditor (VocalForgeAudioProcessor&);
    ~VocalForgeAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void buildControls();
    void refreshPresetList();
    void showSavePresetDialog();

    VocalForgeAudioProcessor& processorRef;
    vf::gui::VocalForgeLookAndFeel lookAndFeel;

    // Top bar
    juce::Label titleLabel;
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "Save" };
    juce::ToggleButton bypassButton { "Bypass" };
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    // Generated knob controls (parallel arrays, one entry per parameter).
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> sliderLabels;
    juce::OwnedArray<SliderAttachment> sliderAttachments;

    // Section headers + how many knobs belong to each section, in order.
    juce::OwnedArray<juce::Label> sectionHeaders;
    std::vector<int> sectionKnobCounts;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalForgeAudioProcessorEditor)
};
