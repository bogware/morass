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
        { "Clean Up",   { { vf::id::micAmount }, { vf::id::gateThresh }, { vf::id::gateRange },
                          { vf::id::hissFreq }, { vf::id::hissThresh }, { vf::id::hissAmount } } },
        { "EQ",         { { vf::id::lowShelfFreq }, { vf::id::lowShelfGain },
                          { vf::id::lowMidFreq }, { vf::id::lowMidGain }, { vf::id::lowMidQ },
                          { vf::id::lowMidDynThresh }, { vf::id::lowMidDynRange },
                          { vf::id::presenceFreq }, { vf::id::presenceGain }, { vf::id::presenceQ },
                          { vf::id::presenceDynThresh }, { vf::id::presenceDynRange },
                          { vf::id::airFreq }, { vf::id::airGain } } },
        { "Compressor", { { vf::id::compThresh }, { vf::id::compRatio }, { vf::id::compAttack },
                          { vf::id::compRelease }, { vf::id::compMakeup }, { vf::id::compLookahead } } },
        { "De-Esser",   { { vf::id::deEssFreq }, { vf::id::deEssThresh }, { vf::id::deEssAmount } } },
        { "Saturation", { { vf::id::satDrive }, { vf::id::satMix } } },
        { "Air & Width", { { vf::id::excFreq }, { vf::id::excAmount }, { vf::id::doublerAmount } } },
        { "Reverb",     { { vf::id::reverbMix }, { vf::id::reverbSize },
                          { vf::id::reverbDamping }, { vf::id::reverbWidth }, { vf::id::reverbPredelay } } },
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
            { vf::id::compLookahead,"Look-ahead time — catches transients before they hit (adds latency)." },
            { vf::id::lowMidDynThresh, "Dynamic mud: level above which the mud bell engages." },
            { vf::id::lowMidDynRange,  "Dynamic mud: how many dB the bell can move when triggered." },
            { vf::id::presenceDynThresh,"Dynamic presence: level above which the presence bell engages." },
            { vf::id::presenceDynRange, "Dynamic presence: how many dB the bell can move (tames harshness)." },
            { vf::id::reverbPredelay,  "Delay before the reverb tail — adds depth without washing out the vocal." },
            { vf::id::micAmount,    "How strongly the mic source->target shaping is applied." },
            { vf::id::gateThresh,   "Noise gate: level below which the signal is attenuated." },
            { vf::id::gateRange,    "Noise gate: how much the signal is attenuated when closed." },
            { vf::id::hissFreq,     "Hiss-killer: crossover above which hiss is targeted." },
            { vf::id::hissThresh,   "Hiss-killer: high-band level below which hiss is reduced." },
            { vf::id::hissAmount,   "Hiss-killer: how aggressively the hiss band is attenuated." },
            { vf::id::excFreq,      "Air exciter: frequency above which sparkle/harmonics are added." },
            { vf::id::excAmount,    "Air exciter: amount of high-frequency sheen added." },
            { vf::id::doublerAmount,"Vocal doubler: blend of the modulated stereo double-track." },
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

    constexpr int pad = 12, knobW = 70, knobH = 74, headerH = 18, gap = 4;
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
    content.addAndMakeVisible (presetButton);
    presetButton.setTooltip ("Click to browse presets by category.");
    presetButton.onClick = [this] { showPresetMenu(); };

    content.addAndMakeVisible (prevButton);
    content.addAndMakeVisible (nextButton);
    prevButton.setTooltip ("Previous preset.");
    nextButton.setTooltip ("Next preset.");
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };

    content.addAndMakeVisible (saveButton);
    saveButton.setTooltip ("Save the current settings as a user preset.");
    saveButton.onClick = [this] { showSavePresetDialog(); };

    content.addAndMakeVisible (importButton);
    content.addAndMakeVisible (exportButton);
    importButton.setTooltip ("Import a .vfpreset file into your library.");
    exportButton.setTooltip ("Export the current settings to a shareable .vfpreset file.");
    importButton.onClick = [this] { showImportDialog(); };
    exportButton.onClick = [this] { showExportDialog(); };

    content.addAndMakeVisible (bypassButton);
    bypassButton.setTooltip ("Bypass all processing.");
    bypassAttachment = std::make_unique<ButtonAttachment> (
        processorRef.getValueTreeState(), vf::id::bypass, bypassButton);

    // --- Global strip: routing/quality choices + dynamic-EQ toggles ---
    auto& apvts = processorRef.getValueTreeState();

    auto setupChoice = [this] (juce::Label& label, juce::ComboBox& box,
                               const juce::String& labelText, const juce::StringArray& items,
                               const juce::String& tip)
    {
        label.setText (labelText, juce::dontSendNotification);
        label.setFont (juce::Font (juce::FontOptions (11.0f)));
        label.setJustificationType (juce::Justification::centredRight);
        content.addAndMakeVisible (label);

        for (int i = 0; i < items.size(); ++i)
            box.addItem (items[i], i + 1);
        box.setTooltip (tip);
        content.addAndMakeVisible (box);
    };

    setupChoice (modeLabel, modeBox, "Mode", { "Stereo", "Mid/Side" },
                 "Stereo (L/R) or Mid/Side processing for EQ, compression and de-essing.");
    setupChoice (osLabel, osBox, "Sat OS", { "Off", "2x", "4x" },
                 "Oversampling for the saturation stage — reduces aliasing (adds latency).");
    setupChoice (algoLabel, algoBox, "Reverb", { "Room", "Plate", "Hall" },
                 "Reverb algorithm: Room/Plate (Schroeder) or Hall (feedback delay network).");

    modeAtt = std::make_unique<ComboBoxAttachment> (apvts, vf::id::procMode, modeBox);
    osAtt   = std::make_unique<ComboBoxAttachment> (apvts, vf::id::osQuality, osBox);
    algoAtt = std::make_unique<ComboBoxAttachment> (apvts, vf::id::reverbAlgo, algoBox);

    mudDynButton.setTooltip ("Make the low-mid (mud) bell dynamic — engages only when triggered.");
    presDynButton.setTooltip ("Make the presence bell dynamic — tames harshness only when it spikes.");
    content.addAndMakeVisible (mudDynButton);
    content.addAndMakeVisible (presDynButton);
    mudDynAtt  = std::make_unique<ButtonAttachment> (apvts, vf::id::lowMidDynOn, mudDynButton);
    presDynAtt = std::make_unique<ButtonAttachment> (apvts, vf::id::presenceDynOn, presDynButton);

    // --- Global strip 2: mic modeling + clean-up toggles ---
    setupChoice (micSourceLabel, micSourceBox, "Mic In", vf::id::micNames(),
                 "The microphone you recorded with.");
    setupChoice (micTargetLabel, micTargetBox, "-> Target", vf::id::micNames(),
                 "Model the sound of this target mic (leave Neutral to just flatten the source).");
    micSourceAtt = std::make_unique<ComboBoxAttachment> (apvts, vf::id::micSource, micSourceBox);
    micTargetAtt = std::make_unique<ComboBoxAttachment> (apvts, vf::id::micTarget, micTargetBox);

    gateButton.setTooltip ("Enable the broadband noise gate.");
    hissButton.setTooltip ("Enable the high-frequency hiss-killer.");
    content.addAndMakeVisible (gateButton);
    content.addAndMakeVisible (hissButton);
    gateAtt = std::make_unique<ButtonAttachment> (apvts, vf::id::gateOn, gateButton);
    hissAtt = std::make_unique<ButtonAttachment> (apvts, vf::id::hissOn, hissButton);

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
    updatePresetDisplay();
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
    updatePresetDisplay();   // reflect host program / state-restore changes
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

void VocalForgeAudioProcessorEditor::updatePresetDisplay()
{
    auto& pm = processorRef.getPresetManager();
    const auto name = pm.getCurrentPresetName();
    presetButton.setButtonText (name.isNotEmpty() ? name : juce::String ("Presets"));

    const auto cat   = pm.getCurrentPresetCategory();
    const auto notes = pm.getCurrentPresetNotes();
    juce::String tip = "Click to browse presets by category.";
    if (cat.isNotEmpty() || notes.isNotEmpty())
        tip = "[" + cat + "] " + notes;
    presetButton.setTooltip (tip);
}

void VocalForgeAudioProcessorEditor::stepPreset (int direction)
{
    auto& pm = processorRef.getPresetManager();
    const int n = pm.getNumPresets();
    if (n == 0)
        return;
    const int idx = (pm.getCurrentPresetIndex() + direction + n) % n;
    pm.loadPreset (idx);
    updatePresetDisplay();
}

void VocalForgeAudioProcessorEditor::showPresetMenu()
{
    auto& pm = processorRef.getPresetManager();
    pm.refreshUserPresets();   // pick up any externally added/removed user presets
    const int current = pm.getCurrentPresetIndex();

    juce::PopupMenu menu;
    for (const auto& category : pm.getCategories())
    {
        juce::PopupMenu sub;
        for (int idx : pm.getPresetIndicesForCategory (category))
            sub.addItem (idx + 1, pm.getPresetInfo (idx).name, true, idx == current);
        menu.addSubMenu (category, sub);
    }

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton),
        [this] (int result)
        {
            if (result > 0)
            {
                processorRef.getPresetManager().loadPreset (result - 1);
                updatePresetDisplay();
            }
        });
}

void VocalForgeAudioProcessorEditor::showSavePresetDialog()
{
    auto* aw = new juce::AlertWindow ("Save Preset",
                                      "Name this preset (saved to your User category):",
                                      juce::MessageBoxIconType::NoIcon);
    aw->addTextEditor ("name", "My Vocal");
    aw->addTextEditor ("notes", "", "Notes (optional)");
    aw->addButton ("Save",   1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    aw->enterModalState (true,
        juce::ModalCallbackFunction::create ([this, aw] (int result)
        {
            if (result == 1)
            {
                const auto name  = aw->getTextEditorContents ("name").trim();
                const auto notes = aw->getTextEditorContents ("notes").trim();
                if (name.isNotEmpty()
                    && processorRef.getPresetManager().saveUserPreset (name, "User", notes))
                {
                    processorRef.getPresetManager().loadPreset (name);
                    updatePresetDisplay();
                }
            }
        }),
        true);
}

void VocalForgeAudioProcessorEditor::showImportDialog()
{
    fileChooser = std::make_shared<juce::FileChooser> (
        "Import a VocalForge preset", juce::File(), juce::String ("*.vfpreset"));

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file.existsAsFile())
            {
                processorRef.getPresetManager().importPreset (file, true);
                updatePresetDisplay();
            }
        });
}

void VocalForgeAudioProcessorEditor::showExportDialog()
{
    auto& pm = processorRef.getPresetManager();
    const auto suggested = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                               .getChildFile (juce::File::createLegalFileName (
                                   pm.getCurrentPresetName()) + ".vfpreset");

    fileChooser = std::make_shared<juce::FileChooser> (
        "Export the current settings", suggested, juce::String ("*.vfpreset"));

    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file != juce::File())
            {
                if (file.getFileExtension().isEmpty())
                    file = file.withFileExtension (".vfpreset");
                auto& mgr = processorRef.getPresetManager();
                mgr.exportPreset (file, mgr.getCurrentPresetName(), "User",
                                  mgr.getCurrentPresetNotes());
            }
        });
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
    exportButton.setBounds (presetRow.removeFromRight (60).reduced (2, 2));
    importButton.setBounds (presetRow.removeFromRight (60).reduced (2, 2));
    saveButton.setBounds   (presetRow.removeFromRight (56).reduced (2, 2));
    prevButton.setBounds   (presetRow.removeFromLeft (30).reduced (2, 2));
    nextButton.setBounds   (presetRow.removeFromRight (30).reduced (2, 2));
    presetButton.setBounds (presetRow.reduced (2, 2));

    area.removeFromTop (8);

    // --- Global strip 1 ---
    auto globalRow = area.removeFromTop (26);
    auto placeChoice = [] (juce::Rectangle<int>& row, juce::Label& label,
                           juce::ComboBox& box, int labelW, int boxW)
    {
        label.setBounds (row.removeFromLeft (labelW));
        box.setBounds   (row.removeFromLeft (boxW).reduced (2, 1));
        row.removeFromLeft (10);
    };
    placeChoice (globalRow, modeLabel, modeBox, 42, 96);
    placeChoice (globalRow, osLabel,   osBox,   46, 70);
    placeChoice (globalRow, algoLabel, algoBox, 52, 84);
    presDynButton.setBounds (globalRow.removeFromRight (96));
    mudDynButton.setBounds  (globalRow.removeFromRight (96));

    area.removeFromTop (6);

    // --- Global strip 2: mic modeling + clean-up toggles ---
    auto micRow = area.removeFromTop (26);
    placeChoice (micRow, micSourceLabel, micSourceBox, 44, 150);
    placeChoice (micRow, micTargetLabel, micTargetBox, 56, 150);
    hissButton.setBounds (micRow.removeFromRight (96));
    gateButton.setBounds (micRow.removeFromRight (70));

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
