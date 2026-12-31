#include "PluginEditor.h"
#include "Parameters.h"
#include <unordered_map>
#include <string>

namespace
{
    struct KnobSpec { const char* paramID; };
    struct SectionSpec { const char* name; std::vector<KnobSpec> knobs; };
    struct PageSpec { const char* name; std::vector<SectionSpec> sections; };

    // The knob controls, grouped into tabs (pages). Each page holds one or more
    // sections; sections still mirror the signal-chain order. Tabbing keeps the
    // window short instead of one very tall column that gets clipped by the host.
    const std::vector<PageSpec> pages = {
        { "Input / Clean", {
            { "Input",    { { morass::id::inputGain }, { morass::id::hpFreq }, { morass::id::rideAmount }, { morass::id::rideLevel } } },
            { "Clean Up", { { morass::id::micAmount }, { morass::id::gateThresh }, { morass::id::gateRange },
                            { morass::id::hissFreq }, { morass::id::hissThresh }, { morass::id::hissAmount } } },
        } },
        { "EQ", {
            { "EQ", { { morass::id::tilt }, { morass::id::lowShelfFreq }, { morass::id::lowShelfGain },
                      { morass::id::lowMidFreq }, { morass::id::lowMidGain }, { morass::id::lowMidQ },
                      { morass::id::lowMidDynThresh }, { morass::id::lowMidDynRange },
                      { morass::id::presenceFreq }, { morass::id::presenceGain }, { morass::id::presenceQ },
                      { morass::id::presenceDynThresh }, { morass::id::presenceDynRange },
                      { morass::id::airFreq }, { morass::id::airGain } } },
        } },
        // Three rows of knobs fit under the tabs, so a page holds at most three one-row sections.
        { "Dynamics", {
            { "Compressor", { { morass::id::compType }, { morass::id::compThresh }, { morass::id::compRatio }, { morass::id::compAttack },
                              { morass::id::compRelease }, { morass::id::compMakeup }, { morass::id::compLookahead },
                              { morass::id::peakAmount } } },
            { "De-Esser, Steady & Smooth", { { morass::id::deEssFreq }, { morass::id::deEssThresh }, { morass::id::deEssAmount },
                              { morass::id::steadyAmount }, { morass::id::smoothAmount } } },
            { "Output",     { { morass::id::outputGain } } },
        } },
        { "Color & Space", {
            { "Saturation, Air & Width", { { morass::id::satType }, { morass::id::satDrive }, { morass::id::satMix },
                               { morass::id::excFreq }, { morass::id::excAmount }, { morass::id::doublerAmount } } },
            { "Depth & Echo", { { morass::id::depthAmount }, { morass::id::echoMix }, { morass::id::echoTime }, { morass::id::echoFeedback } } },
            { "Reverb",      { { morass::id::reverbMix }, { morass::id::reverbSize }, { morass::id::reverbDamping },
                               { morass::id::reverbWidth }, { morass::id::reverbPredelay }, { morass::id::reverbLowCut }, { morass::id::reverbDuck } } },
        } },
    };

    // Human-friendly tooltips per parameter.
    juce::String tooltipFor (const char* id, const juce::String& fallback)
    {
        static const std::unordered_map<std::string, juce::String> tips = {
            { morass::id::inputGain,    "Trim the level going into the chain." },
            { morass::id::hpFreq,       "High-pass filter — removes rumble and low-end mud below this frequency." },
            { morass::id::lowShelfFreq, "Frequency of the low shelf (body / warmth)." },
            { morass::id::lowShelfGain, "Boost or cut the low shelf — adds or removes weight." },
            { morass::id::lowMidFreq,   "Centre frequency of the mud bell (200–500 Hz tames boxiness)." },
            { morass::id::lowMidGain,   "Cut here to clear low-mid mud; boost for warmth." },
            { morass::id::lowMidQ,      "Bandwidth of the mud bell — higher Q is narrower." },
            { morass::id::presenceFreq, "Centre frequency of the presence bell (clarity / intelligibility)." },
            { morass::id::presenceGain, "Boost to bring the vocal forward and add definition." },
            { morass::id::presenceQ,    "Bandwidth of the presence bell." },
            { morass::id::airFreq,      "Frequency of the air shelf (high-end sheen)." },
            { morass::id::airGain,      "Add 'air' and sparkle up top, or tame harshness with a cut." },
            { morass::id::tilt,         "Tilt the whole voice about 1 kHz: up to brighten a dark take, down to warm a thin one." },
            { morass::id::compThresh,   "Level above which the compressor starts working." },
            { morass::id::compRatio,    "How hard the compressor clamps signal above threshold." },
            { morass::id::compAttack,   "How quickly the compressor reacts to transients." },
            { morass::id::compRelease,  "How quickly the compressor lets go after the level drops." },
            { morass::id::compMakeup,   "Make-up gain to restore loudness lost to compression." },
            { morass::id::compLookahead,"Look-ahead time — catches transients before they hit (adds latency)." },
            { morass::id::lowMidDynThresh, "Dynamic mud: level above which the mud bell engages." },
            { morass::id::lowMidDynRange,  "Dynamic mud: how many dB the bell can move when triggered." },
            { morass::id::presenceDynThresh,"Dynamic presence: level above which the presence bell engages." },
            { morass::id::presenceDynRange, "Dynamic presence: how many dB the bell can move (tames harshness)." },
            { morass::id::reverbPredelay,  "Delay before the reverb tail — adds depth without washing out the vocal." },
            { morass::id::micAmount,    "How strongly the mic source->target shaping is applied." },
            { morass::id::gateThresh,   "Noise gate: level below which the signal is attenuated." },
            { morass::id::gateRange,    "Noise gate: how much the signal is attenuated when closed." },
            { morass::id::hissFreq,     "Hiss-killer: crossover above which hiss is targeted." },
            { morass::id::hissThresh,   "Hiss-killer: high-band level below which hiss is reduced." },
            { morass::id::hissAmount,   "Hiss-killer: how aggressively the hiss band is attenuated." },
            { morass::id::excFreq,      "Air exciter: frequency above which sparkle/harmonics are added." },
            { morass::id::excAmount,    "Air exciter: amount of high-frequency sheen added." },
            { morass::id::doublerAmount,"Vocal doubler: blend of the modulated stereo double-track." },
            { morass::id::deEssFreq,    "Frequency where sibilance ('s'/'sh') lives." },
            { morass::id::deEssThresh,  "Level above which sibilance is reduced." },
            { morass::id::deEssAmount,  "How aggressively sibilance above threshold is tamed." },
            { morass::id::satDrive,     "Amount of harmonic saturation / warmth." },
            { morass::id::satMix,       "Blend of saturated vs dry signal (parallel)." },
            { morass::id::rideAmount,   "A hand on the fader: slowly evens out loud and quiet phrases before the compressor, and holds still in the gaps." },
            { morass::id::rideLevel,    "The average level the ride takes the voice to." },
            { morass::id::compType,     "Fast chases peaks; Opto follows the voice's level, with a softer knee and a slow second release." },
            { morass::id::steadyAmount, "Holds the low end still while the voice moves on and off the microphone." },
            { morass::id::smoothAmount, "Turns down nasal and harsh build-ups, only while they stick out of the voice." },
            { morass::id::peakAmount,   "Catches the peaks the compressor lets through, for a dense, even radio vocal." },
            { morass::id::satType,      "Classic adds grit; Warm rounds the peaks and thickens without edge." },
            { morass::id::depthAmount,  "The close room round the voice: early reflections only, over in a tenth of a second. Depth without wash." },
            { morass::id::reverbLowCut, "Keeps the voice's low end out of the reverb, where it turns to mud. 20 Hz is off." },
            { morass::id::reverbDuck,   "Turns the reverb down while the voice speaks, so it blooms at the ends of lines." },
            { morass::id::echoMix,      "Level of the echo, which ducks under the voice and rises in the gaps." },
            { morass::id::echoTime,     "Time between repeats. A quarter note is 60000 / tempo; three quarters of that is a dotted eighth." },
            { morass::id::echoFeedback, "How many repeats follow the first." },
            { morass::id::reverbMix,    "Wet/dry balance of the reverb." },
            { morass::id::reverbSize,   "Size of the reverberant space." },
            { morass::id::reverbDamping,"How quickly high frequencies decay in the reverb." },
            { morass::id::reverbWidth,  "Stereo width of the reverb tail." },
            { morass::id::outputGain,   "Final output trim." },
        };

        const auto it = tips.find (id);
        return it != tips.end() ? it->second : fallback;
    }

    constexpr int pad = 12, knobW = 70, knobH = 74, headerH = 18, gap = 4;
}

MorassAudioProcessorEditor::MorassAudioProcessorEditor (MorassAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (content);

    titleLabel.setText ("Morass", juce::dontSendNotification);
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
    importButton.setTooltip ("Import a .morass file into your library.");
    exportButton.setTooltip ("Export the current settings to a shareable .morass file.");
    importButton.onClick = [this] { showImportDialog(); };
    exportButton.onClick = [this] { showExportDialog(); };

    content.addAndMakeVisible (bypassButton);
    bypassButton.setTooltip ("Bypass all processing.");
    bypassAttachment = std::make_unique<ButtonAttachment> (
        processorRef.getValueTreeState(), morass::id::bypass, bypassButton);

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

    modeAtt = std::make_unique<ComboBoxAttachment> (apvts, morass::id::procMode, modeBox);
    osAtt   = std::make_unique<ComboBoxAttachment> (apvts, morass::id::osQuality, osBox);
    algoAtt = std::make_unique<ComboBoxAttachment> (apvts, morass::id::reverbAlgo, algoBox);

    mudDynButton.setTooltip ("Make the low-mid (mud) bell dynamic — engages only when triggered.");
    presDynButton.setTooltip ("Make the presence bell dynamic — tames harshness only when it spikes.");
    content.addAndMakeVisible (mudDynButton);
    content.addAndMakeVisible (presDynButton);
    mudDynAtt  = std::make_unique<ButtonAttachment> (apvts, morass::id::lowMidDynOn, mudDynButton);
    presDynAtt = std::make_unique<ButtonAttachment> (apvts, morass::id::presenceDynOn, presDynButton);

    // --- Global strip 2: mic modeling + clean-up toggles ---
    setupChoice (micSourceLabel, micSourceBox, "Mic In", morass::id::micNames(),
                 "The microphone you recorded with.");
    setupChoice (micTargetLabel, micTargetBox, "-> Target", morass::id::micNames(),
                 "Model the sound of this target mic (leave Neutral to just flatten the source).");
    micSourceAtt = std::make_unique<ComboBoxAttachment> (apvts, morass::id::micSource, micSourceBox);
    micTargetAtt = std::make_unique<ComboBoxAttachment> (apvts, morass::id::micTarget, micTargetBox);

    gateButton.setTooltip ("Enable the broadband noise gate.");
    hissButton.setTooltip ("Enable the high-frequency hiss-killer.");
    content.addAndMakeVisible (gateButton);
    content.addAndMakeVisible (hissButton);
    gateAtt = std::make_unique<ButtonAttachment> (apvts, morass::id::gateOn, gateButton);
    hissAtt = std::make_unique<ButtonAttachment> (apvts, morass::id::hissOn, hissButton);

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

    if (! tabButtons.isEmpty())
        tabButtons[0]->setToggleState (true, juce::dontSendNotification);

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

MorassAudioProcessorEditor::~MorassAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MorassAudioProcessorEditor::timerCallback()
{
    inMeter.setLevelDb  (processorRef.getInputLevelDb());
    outMeter.setLevelDb (processorRef.getOutputLevelDb());
    grMeter.setLevelDb  (processorRef.getGainReductionDb());
    eqDisplay.refresh();
    updateABButtons();
    updatePresetDisplay();   // reflect host program / state-restore changes
}

void MorassAudioProcessorEditor::updateABButtons()
{
    const bool usingB = processorRef.isUsingB();
    aButton.setToggleState (! usingB, juce::dontSendNotification);
    bButton.setToggleState (usingB,   juce::dontSendNotification);
}

void MorassAudioProcessorEditor::buildControls()
{
    auto& apvts = processorRef.getValueTreeState();

    for (size_t pageIdx = 0; pageIdx < pages.size(); ++pageIdx)
    {
        for (const auto& section : pages[pageIdx].sections)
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
            sectionPage.push_back ((int) pageIdx);
        }
    }

    // Tab buttons — one per page, mutually exclusive.
    for (size_t pageIdx = 0; pageIdx < pages.size(); ++pageIdx)
    {
        auto* tab = tabButtons.add (new juce::TextButton (pages[pageIdx].name));
        tab->setClickingTogglesState (true);
        tab->setRadioGroupId (2002);
        tab->setConnectedEdges (juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
        tab->setColour (juce::TextButton::buttonOnColourId, lookAndFeel.accent);
        content.addAndMakeVisible (tab);
        const int thisPage = (int) pageIdx;
        tab->onClick = [this, thisPage] { showPage (thisPage); };
    }
}

void MorassAudioProcessorEditor::showPage (int pageIndex)
{
    currentPage = juce::jlimit (0, (int) pages.size() - 1, pageIndex);

    for (int i = 0; i < tabButtons.size(); ++i)
        tabButtons[i]->setToggleState (i == currentPage, juce::dontSendNotification);

    layoutContent();   // re-shows/hides and re-positions the active page's knobs
}

void MorassAudioProcessorEditor::updatePresetDisplay()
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

void MorassAudioProcessorEditor::stepPreset (int direction)
{
    auto& pm = processorRef.getPresetManager();
    const int n = pm.getNumPresets();
    if (n == 0)
        return;
    const int idx = (pm.getCurrentPresetIndex() + direction + n) % n;
    pm.loadPreset (idx);
    updatePresetDisplay();
}

void MorassAudioProcessorEditor::showPresetMenu()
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

void MorassAudioProcessorEditor::showSavePresetDialog()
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

void MorassAudioProcessorEditor::showImportDialog()
{
    fileChooser = std::make_shared<juce::FileChooser> (
        "Import a Morass preset", juce::File(), juce::String ("*.morass"));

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

void MorassAudioProcessorEditor::showExportDialog()
{
    auto& pm = processorRef.getPresetManager();
    const auto suggested = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                               .getChildFile (juce::File::createLegalFileName (
                                   pm.getCurrentPresetName()) + ".morass");

    fileChooser = std::make_shared<juce::FileChooser> (
        "Export the current settings", suggested, juce::String ("*.morass"));

    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file != juce::File())
            {
                if (file.getFileExtension().isEmpty())
                    file = file.withFileExtension (".morass");
                auto& mgr = processorRef.getPresetManager();
                mgr.exportPreset (file, mgr.getCurrentPresetName(), "User",
                                  mgr.getCurrentPresetNotes());
            }
        });
}

void MorassAudioProcessorEditor::paint (juce::Graphics& g)
{
    // `content` is transparent, so this dark fill shows through behind every
    // child control (and in any aspect-ratio slivers).
    g.fillAll (lookAndFeel.bg);
}

void MorassAudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) designW;
    content.setTransform (juce::AffineTransform::scale (scale));
    content.setBounds (0, 0, designW, designH);
}

void MorassAudioProcessorEditor::layoutContent()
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
    auto placeMeter = [&] (juce::Label& label, morass::gui::LevelMeter& meter)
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

    // --- Tab bar: one button per knob page ---
    auto tabRow = area.removeFromTop (28);
    if (! tabButtons.isEmpty())
    {
        const int tabW = tabRow.getWidth() / tabButtons.size();
        for (int i = 0; i < tabButtons.size(); ++i)
        {
            // Give the last tab any rounding remainder so the row fills exactly.
            auto cell = (i == tabButtons.size() - 1) ? tabRow : tabRow.removeFromLeft (tabW);
            tabButtons[i]->setBounds (cell);
        }
    }

    area.removeFromTop (10);

    // --- Knob sections: only the active tab's sections are shown/positioned ---
    int knobIndex = 0;
    for (size_t s = 0; s < sectionKnobCounts.size(); ++s)
    {
        const int count = sectionKnobCounts[s];
        const bool onPage = (s < sectionPage.size() && sectionPage[s] == currentPage);

        auto* header = sectionHeaders[(int) s];
        header->setVisible (onPage);

        if (! onPage)
        {
            // Hide off-tab knobs and keep the running index in sync.
            for (int i = 0; i < count; ++i, ++knobIndex)
            {
                sliders[knobIndex]->setVisible (false);
                sliderLabels[knobIndex]->setVisible (false);
            }
            continue;
        }

        header->setBounds (area.removeFromTop (headerH));

        const int perRow = juce::jmax (1, area.getWidth() / knobW);
        for (int i = 0; i < count; )
        {
            auto row = area.removeFromTop (knobH);
            for (int col = 0; col < perRow && i < count; ++col, ++i, ++knobIndex)
            {
                auto cell = row.removeFromLeft (knobW);
                sliderLabels[knobIndex]->setVisible (true);
                sliders[knobIndex]->setVisible (true);
                sliderLabels[knobIndex]->setBounds (cell.removeFromTop (16));
                sliders[knobIndex]->setBounds (cell);
            }
        }

        area.removeFromTop (gap);
    }
}
