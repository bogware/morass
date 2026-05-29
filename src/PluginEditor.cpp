#include "PluginEditor.h"
#include "Parameters.h"

namespace
{
    struct KnobSpec { const char* paramID; };
    struct SectionSpec { const char* name; std::vector<KnobSpec> knobs; };

    // The UI layout, top to bottom. Mirrors the signal chain order.
    const std::vector<SectionSpec> sections = {
        { "Input",      { { vf::id::inputGain }, { vf::id::hpFreq } } },
        { "EQ",         { { vf::id::lowShelfFreq }, { vf::id::lowShelfGain },
                          { vf::id::lowMidFreq }, { vf::id::lowMidGain }, { vf::id::lowMidQ },
                          { vf::id::presenceFreq }, { vf::id::presenceGain }, { vf::id::presenceQ },
                          { vf::id::airFreq }, { vf::id::airGain } } },
        { "Compressor", { { vf::id::compThresh }, { vf::id::compRatio }, { vf::id::compAttack },
                          { vf::id::compRelease }, { vf::id::compMakeup } } },
        { "De-Esser",   { { vf::id::deEssFreq }, { vf::id::deEssThresh }, { vf::id::deEssAmount } } },
        { "Saturation", { { vf::id::satDrive }, { vf::id::satMix } } },
        { "Reverb",     { { vf::id::reverbMix }, { vf::id::reverbSize },
                          { vf::id::reverbDamping }, { vf::id::reverbWidth } } },
        { "Output",     { { vf::id::outputGain } } },
    };

    constexpr int knobW = 70, knobH = 84, headerH = 22, topBarH = 36, pad = 12;
}

VocalForgeAudioProcessorEditor::VocalForgeAudioProcessorEditor (VocalForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&lookAndFeel);

    titleLabel.setText ("VocalForge", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    addAndMakeVisible (titleLabel);

    addAndMakeVisible (presetBox);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            processorRef.getPresetManager().loadPreset (idx);
    };

    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);
    prevButton.onClick = [this]
    {
        auto& pm = processorRef.getPresetManager();
        const int n = pm.getAllPresetNames().size();
        const int idx = (pm.getCurrentPresetIndex() - 1 + n) % n;
        pm.loadPreset (idx);
        presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
    };
    nextButton.onClick = [this]
    {
        auto& pm = processorRef.getPresetManager();
        const int n = pm.getAllPresetNames().size();
        const int idx = (pm.getCurrentPresetIndex() + 1) % n;
        pm.loadPreset (idx);
        presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
    };

    addAndMakeVisible (saveButton);
    saveButton.onClick = [this] { showSavePresetDialog(); };

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<ButtonAttachment> (
        processorRef.getValueTreeState(), vf::id::bypass, bypassButton);

    buildControls();
    refreshPresetList();
    presetBox.setSelectedId (processorRef.getPresetManager().getCurrentPresetIndex() + 1,
                             juce::dontSendNotification);

    setSize (820, 880);
}

VocalForgeAudioProcessorEditor::~VocalForgeAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void VocalForgeAudioProcessorEditor::buildControls()
{
    auto& apvts = processorRef.getValueTreeState();

    for (const auto& section : sections)
    {
        auto* header = sectionHeaders.add (new juce::Label ({}, section.name));
        header->setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        header->setColour (juce::Label::textColourId, lookAndFeel.accent);
        addAndMakeVisible (header);

        for (const auto& knob : section.knobs)
        {
            auto* slider = sliders.add (new juce::Slider (
                juce::Slider::RotaryHorizontalVerticalDrag,
                juce::Slider::TextBoxBelow));
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
            addAndMakeVisible (slider);

            auto* label = sliderLabels.add (new juce::Label ({},
                apvts.getParameter (knob.paramID)->getName (24)));
            label->setJustificationType (juce::Justification::centred);
            label->setFont (juce::Font (juce::FontOptions (11.0f)));
            addAndMakeVisible (label);

            sliderAttachments.add (new SliderAttachment (apvts, knob.paramID, *slider));
        }

        sectionKnobCounts.push_back ((int) section.knobs.size());
    }
}

void VocalForgeAudioProcessorEditor::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);
    const auto names = processorRef.getPresetManager().getAllPresetNames();
    for (int i = 0; i < names.size(); ++i)
        presetBox.addItem (names[i], i + 1);
}

void VocalForgeAudioProcessorEditor::showSavePresetDialog()
{
    auto* aw = new juce::AlertWindow ("Save Preset",
                                      "Name this preset:",
                                      juce::MessageBoxIconType::NoIcon);
    aw->addTextEditor ("name", "My Vocal");
    aw->addButton ("Save",   1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    aw->enterModalState (true,
        juce::ModalCallbackFunction::create ([this, aw] (int result)
        {
            if (result == 1)
            {
                const auto name = aw->getTextEditorContents ("name").trim();
                if (name.isNotEmpty()
                    && processorRef.getPresetManager().saveUserPreset (name))
                {
                    refreshPresetList();
                    const auto legalName = juce::File::createLegalFileName (name);
                    const int idx = processorRef.getPresetManager()
                                        .getAllPresetNames().indexOf (legalName);
                    if (idx >= 0)
                        presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
                }
            }
        }),
        true);
}

void VocalForgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (lookAndFeel.bg);

    // Panel behind the control area.
    auto area = getLocalBounds().reduced (pad);
    area.removeFromTop (topBarH + pad);
    g.setColour (lookAndFeel.panel.withAlpha (0.35f));
    g.fillRoundedRectangle (area.toFloat(), 8.0f);
}

void VocalForgeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (pad);

    // ---- Top bar ----
    auto top = area.removeFromTop (topBarH);
    titleLabel.setBounds (top.removeFromLeft (130));
    bypassButton.setBounds (top.removeFromRight (90));
    saveButton.setBounds   (top.removeFromRight (70).reduced (2, 4));
    nextButton.setBounds   (top.removeFromRight (32).reduced (2, 4));
    prevButton.setBounds   (top.removeFromRight (32).reduced (2, 4));
    presetBox.setBounds    (top.reduced (4, 4));

    area.removeFromTop (pad);

    // ---- Sections ----
    int knobIndex = 0;
    for (size_t s = 0; s < sectionKnobCounts.size(); ++s)
    {
        sectionHeaders[(int) s]->setBounds (area.removeFromTop (headerH));

        const int count = sectionKnobCounts[s];
        const int perRow = juce::jmax (1, area.getWidth() / knobW);

        for (int i = 0; i < count; )
        {
            auto row = area.removeFromTop (knobH);
            for (int col = 0; col < perRow && i < count; ++col, ++i, ++knobIndex)
            {
                auto cell = row.removeFromLeft (knobW);
                sliderLabels[knobIndex]->setBounds (cell.removeFromTop (18));
                sliders[knobIndex]->setBounds (cell);
            }
        }

        area.removeFromTop (6);
    }
}
