#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "gui/MorassLookAndFeel.h"
#include "gui/EqCurveDisplay.h"
#include "gui/LevelMeter.h"

/**
    Data-driven, resizable editor.

    All controls live inside a fixed-size `content` component; the editor scales
    that component with an AffineTransform so the whole UI resizes crisply while
    keeping a locked aspect ratio. Knobs are generated from a section table (see
    PluginEditor.cpp) and auto-attached to their parameters.
*/
class MorassAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit MorassAudioProcessorEditor (MorassAudioProcessor&);
    ~MorassAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    void timerCallback() override;
    void buildControls();
    void layoutContent();
    void showPage (int pageIndex);   // switch the visible knob tab
    void showPresetMenu();
    void updatePresetDisplay();
    void stepPreset (int direction);
    void showSavePresetDialog();
    void showImportDialog();
    void showExportDialog();
    void updateABButtons();

    MorassAudioProcessor& processorRef;
    morass::gui::MorassLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltipWindow { this, 600 };

    // Everything is parented to this fixed-size, transform-scaled holder.
    juce::Component content;

    // Top bars
    juce::Label titleLabel;
    juce::TextButton aButton { "A" }, bButton { "B" }, copyButton { "Copy" };
    juce::TextButton presetButton;   // shows current preset; opens categorised menu
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "Save" };
    juce::TextButton importButton { "Import" }, exportButton { "Export" };
    juce::ToggleButton bypassButton { "Bypass" };
    std::unique_ptr<ButtonAttachment> bypassAttachment;
    std::shared_ptr<juce::FileChooser> fileChooser;

    // Global strip 1: routing/quality choices + dynamic-EQ toggles.
    juce::Label  modeLabel, osLabel, algoLabel;
    juce::ComboBox modeBox, osBox, algoBox;
    juce::ToggleButton mudDynButton { "Mud Dyn" }, presDynButton { "Pres Dyn" };
    std::unique_ptr<ComboBoxAttachment> modeAtt, osAtt, algoAtt;
    std::unique_ptr<ButtonAttachment> mudDynAtt, presDynAtt;

    // Global strip 2: mic modeling + clean-up toggles.
    juce::Label  micSourceLabel, micTargetLabel;
    juce::ComboBox micSourceBox, micTargetBox;
    juce::ToggleButton gateButton { "Gate" }, hissButton { "Hiss Kill" };
    std::unique_ptr<ComboBoxAttachment> micSourceAtt, micTargetAtt;
    std::unique_ptr<ButtonAttachment> gateAtt, hissAtt;

    // Visualisers
    morass::gui::EqCurveDisplay eqDisplay { processorRef.getValueTreeState() };
    morass::gui::LevelMeter inMeter  { morass::gui::LevelMeter::Mode::Level };
    morass::gui::LevelMeter grMeter  { morass::gui::LevelMeter::Mode::GainReduction };
    morass::gui::LevelMeter outMeter { morass::gui::LevelMeter::Mode::Level };
    juce::Label inMeterLabel, grMeterLabel, outMeterLabel;

    // Generated knob controls (parallel arrays).
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::Label> sliderLabels;
    juce::OwnedArray<SliderAttachment> sliderAttachments;

    juce::OwnedArray<juce::Label> sectionHeaders;
    std::vector<int> sectionKnobCounts;
    std::vector<int> sectionPage;     // which tab each section belongs to

    // Tabbed knob area — keeps the window short instead of one tall scroll.
    juce::OwnedArray<juce::TextButton> tabButtons;
    int currentPage = 0;

    static constexpr int designW = 900;
    static constexpr int designH = 700;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MorassAudioProcessorEditor)
};
