#include "PluginEditor.h"
#include "Parameters.h"
#include <unordered_map>
#include <string>

namespace
{
    struct KnobSpec { const char* paramID; };
    struct SectionSpec { const char* name; std::vector<KnobSpec> knobs; };

    // The UI layout, top to bottom. Mirrors the signal-chain order.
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

    // Human-friendly tooltips per parameter.
    juce::String tooltipFor (const char* id, const juce::String& fallback)
    {
        static const std::unordered_map<std::string, juce::String> tips = {
            { vf::id::inputGain,    "Trim the level going into the chain." },
            { vf::id::hpFreq,       "High-pass filter — removes rumble and low-end mud below this frequency." },
            { vf::id::lowShelfFreq, "Frequency of the low shelf (body / warmth)." },
            { vf::id::lowShelfGain, "Boost or cut the low shelf — adds or removes weight." },
            { vf::id::lowMidFreq,   "Centre frequency of the mud bell (200–500 Hz tames boxiness)." },
            { vf::id::lowMidGain,   "Cut here to clear low-mid mud; boost for warmth." },
            { vf::id::lowMidQ,      "Bandwidth of the mud bell — higher Q is narrower." },
            { vf::id::presenceFreq, "Centre frequency of the presence bell (clarity / intelligibility)." },
            { vf::id::presenceGain, "Boost to bring the vocal forward and add definition." },
            { vf::id::presenceQ,    "Bandwidth of the presence bell." },
            { vf::id::airFreq,      "Frequency of the air shelf (high-end sheen)." },
            { vf::id::airGain,      "Add 'air' and sparkle up top, or tame harshness with a cut." },
            { vf::id::compThresh,   "Level above which the compressor starts working." },
            { vf::id::compRatio,    "How hard the compressor clamps signal above threshold." },
            { vf::id::compAttack,   "How quickly the compressor reacts to transients." },
            { vf::id::compRelease,  "How quickly the compressor lets go after the level drops." },
            { vf::id::compMakeup,   "Make-up gain to restore loudness lost to compression." },
            { vf::id::deEssFreq,    "Frequency where sibilance ('s'/'sh') lives." },
            { vf::id::deEssThresh,  "Level above which sibilance is reduced." },
            { vf::id::deEssAmount,  "How aggressively sibilance above threshold is tamed." },
            { vf::id::satDrive,     "Amount of harmonic saturation / warmth." },
            { vf::id::satMix,       "Blend of saturated vs dry signal (parallel)." },
            { vf::id::reverbMix,    "Wet/dry balance of the reverb." },
            { vf::id::reverbSize,   "Size of the reverberant space." },
            { vf::id::reverbDamping,"How quickly high frequencies decay in the reverb." },
            { vf::id::reverbWidth,  "Stereo width of the reverb tail." },
            { vf::id::outputGain,   "Final output trim." },
        };

        const auto it = tips.find (id);
        return it != tips.end() ? it->second : fallback;
    }

    constexpr int pad = 12, knobW = 70, knobH = 76, headerH = 18, gap = 5;
}

VocalForgeAudioProcessorEditor::VocalForgeAudioProcessorEditor (VocalForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (content);

    titleLabel.setText ("VocalForge", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    content.addAndMakeVisible (titleLabel);

    // --- A/B compare ---
    for (auto* b : { &aButton, &bButton })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (1001);
        content.addAndMakeVisible (b);
    }
    aButton.setTooltip ("Compare slot A — flip between two full settings.");
    bButton.setTooltip ("Compare slot B — flip between two full settings.");
    aButton.onClick = [this] { processorRef.setUsingB (false); };
    bButton.onClick = [this] { processorRef.setUsingB (true); };

    copyButton.setTooltip ("Copy the active slot's settings onto the other slot.");
    copyButton.onClick = [this] { processorRef.copyActiveToInactive(); };
    content.addAndMakeVisible (copyButton);

    // --- Presets ---
    content.addAndMakeVisible (presetBox);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.setTooltip ("Browse factory and user presets.");
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            processorRef.getPresetManager().loadPreset (idx);
    };

    content.addAndMakeVisible (prevButton);
    content.addAndMakeVisible (nextButton);
    prevButton.setTooltip ("Previous preset.");
    nextButton.setTooltip ("Next preset.");
    auto step = [this] (int dir)
    {
        auto& pm = processorRef.getPresetManager();
        const int n = pm.getAllPresetNames().size();
        if (n == 0) return;
        const int idx = (pm.getCurrentPresetIndex() + dir + n) % n;
        pm.loadPreset (idx);
        presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
    };
    prevButton.onClick = [step] { step (-1); };
    nextButton.onClick = [step] { step (+1); };

    content.addAndMakeVisible (saveButton);
    saveButton.setTooltip ("Save the current settings as a user preset.");
    saveButton.onClick = [this] { showSavePresetDialog(); };

    content.addAndMakeVisible (bypassButton);
    bypassButton.setTooltip ("Bypass all processing.");
    bypassAttachment = std::make_unique<ButtonAttachment> (
        processorRef.getValueTreeState(), vf::id::bypass, bypassButton);

    // --- Visualisers ---
    content.addAndMakeVisible (eqDisplay);

    for (auto* m : { &inMeter, &grMeter, &outMeter })
        content.addAndMakeVisible (m);

    auto setupMeterLabel = [this] (juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (juce::Font (juce::FontOptions (10.0f)));
        content.addAndMakeVisible (l);
    };
    setupMeterLabel (inMeterLabel,  "IN");
    setupMeterLabel (grMeterLabel,  "GR");
    setupMeterLabel (outMeterLabel, "OUT");

    buildControls();
    refreshPresetList();
    presetBox.setSelectedId (processorRef.getPresetManager().getCurrentPresetIndex() + 1,
                             juce::dontSendNotification);
    updateABButtons();

    content.setSize (designW, designH);
    layoutContent();

    setResizable (true, true);
    setResizeLimits ((int) (designW * 0.6), (int) (designH * 0.6),
                     (int) (designW * 1.4), (int) (designH * 1.4));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) designW / (double) designH);

    setSize ((int) (designW * 0.85), (int) (designH * 0.85));
    startTimerHz (30);
}

VocalForgeAudioProcessorEditor::~VocalForgeAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VocalForgeAudioProcessorEditor::timerCallback()
{
    inMeter.setLevelDb  (processorRef.getInputLevelDb());
    outMeter.setLevelDb (processorRef.getOutputLevelDb());
    grMeter.setLevelDb  (processorRef.getGainReductionDb());
    eqDisplay.refresh();
    updateABButtons();
}

void VocalForgeAudioProcessorEditor::updateABButtons()
{
    const bool usingB = processorRef.isUsingB();
    aButton.setToggleState (! usingB, juce::dontSendNotification);
    bButton.setToggleState (usingB,   juce::dontSendNotification);
}

void VocalForgeAudioProcessorEditor::buildControls()
{
    auto& apvts = processorRef.getValueTreeState();

    for (const auto& section : sections)
    {
        auto* header = sectionHeaders.add (new juce::Label ({}, section.name));
        header->setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        header->setColour (juce::Label::textColourId, lookAndFeel.accent);
        content.addAndMakeVisible (header);

        for (const auto& knob : section.knobs)
        {
            auto* param = apvts.getParameter (knob.paramID);

            auto* slider = sliders.add (new juce::Slider (
                juce::Slider::RotaryHorizontalVerticalDrag,
                juce::Slider::TextBoxBelow));
            slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
            slider->setTooltip (tooltipFor (knob.paramID, param->getName (24)));
            content.addAndMakeVisible (slider);

            auto* label = sliderLabels.add (new juce::Label ({}, param->getName (24)));
            label->setJustificationType (juce::Justification::centred);
            label->setFont (juce::Font (juce::FontOptions (11.0f)));
            content.addAndMakeVisible (label);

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
    // `content` is transparent, so this dark fill shows through behind every
    // child control (and in any aspect-ratio slivers).
    g.fillAll (lookAndFeel.bg);
}

void VocalForgeAudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) designW;
    content.setTransform (juce::AffineTransform::scale (scale));
    content.setBounds (0, 0, designW, designH);
}

void VocalForgeAudioProcessorEditor::layoutContent()
{
    auto area = juce::Rectangle<int> (0, 0, designW, designH).reduced (pad);

    // --- Row 1: title + A/B/Copy ---
    auto titleRow = area.removeFromTop (30);
    titleLabel.setBounds (titleRow.removeFromLeft (150));
    copyButton.setBounds (titleRow.removeFromRight (70).reduced (2, 2));
    bButton.setBounds    (titleRow.removeFromRight (38).reduced (2, 2));
    aButton.setBounds    (titleRow.removeFromRight (38).reduced (2, 2));

    area.removeFromTop (8);

    // --- Row 2: preset transport + bypass ---
    auto presetRow = area.removeFromTop (28);
    bypassButton.setBounds (presetRow.removeFromRight (84));
    saveButton.setBounds   (presetRow.removeFromRight (64).reduced (2, 2));
    nextButton.setBounds   (presetRow.removeFromRight (30).reduced (2, 2));
    prevButton.setBounds   (presetRow.removeFromRight (30).reduced (2, 2));
    presetBox.setBounds    (presetRow.reduced (2, 2));

    area.removeFromTop (10);

    // --- EQ display + meter strip ---
    auto vizRow = area.removeFromTop (170);
    auto meterStrip = vizRow.removeFromRight (96);
    eqDisplay.setBounds (vizRow.reduced (0, 0));

    meterStrip.removeFromLeft (8);
    const int meterW = (meterStrip.getWidth() - 2 * 6) / 3;
    auto placeMeter = [&] (juce::Label& label, vf::gui::LevelMeter& meter)
    {
        auto col = meterStrip.removeFromLeft (meterW);
        label.setBounds (col.removeFromBottom (14));
        meter.setBounds (col.reduced (2, 2));
        meterStrip.removeFromLeft (6);
    };
    placeMeter (inMeterLabel,  inMeter);
    placeMeter (grMeterLabel,  grMeter);
    placeMeter (outMeterLabel, outMeter);

    area.removeFromTop (10);

    // --- Knob sections ---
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
                sliderLabels[knobIndex]->setBounds (cell.removeFromTop (16));
                sliders[knobIndex]->setBounds (cell);
            }
        }

        area.removeFromTop (gap);
    }
}
