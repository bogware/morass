#include "PluginProcessor.h"
#include "ChainMapping.h"
#include "PluginEditor.h"

MorassAudioProcessor::MorassAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", morass::createParameterLayout()),
      presetManager (*this, apvts)
{
    // Seed both A/B slots from the initial (default) state.
    stateA = apvts.copyState();
    stateB = apvts.copyState();
}

void MorassAudioProcessor::setUsingB (bool shouldUseB)
{
    if (shouldUseB == usingB)
        return;

    // Stash the live parameters into the slot we're leaving, then recall the other.
    (usingB ? stateB : stateA) = apvts.copyState();
    usingB = shouldUseB;
    apvts.replaceState ((usingB ? stateB : stateA).createCopy());
}

void MorassAudioProcessor::copyActiveToInactive()
{
    const auto current = apvts.copyState();
    (usingB ? stateA : stateB) = current.createCopy();
}

bool MorassAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    const auto& mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono()
        && mainOut != juce::AudioChannelSet::stereo())
        return false;

    return mainIn == mainOut;
}

void MorassAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels      = (juce::uint32) juce::jmax (1, getTotalNumOutputChannels());

    chain.prepare (spec);
    chain.reset();
    preparedBlockSize = juce::jmax (1, samplesPerBlock);

    // Report latency up front so the host compensates from the first block.
    // prepareToPlay is not the realtime callback, so setLatencySamples is safe here.
    chain.setSettings (getChainSettings());
    const int latency = chain.getLatencySamples();
    desiredLatency.store (latency);
    setLatencySamples (latency);
}

morass::ChainSettings MorassAudioProcessor::getChainSettings() const
{
    return morass::chainSettingsFrom (apvts);
}

void MorassAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                             juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalIn  = getTotalNumInputChannels();
    const auto totalOut = getTotalNumOutputChannels();

    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    chain.setSettings (getChainSettings());

    // Latency (oversampling / compressor lookahead) is recomputed here but pushed
    // to the host asynchronously — setLatencySamples() takes a lock and notifies
    // listeners, which is forbidden on the audio thread.
    const int latency = chain.getLatencySamples();
    if (latency != desiredLatency.load (std::memory_order_relaxed))
    {
        desiredLatency.store (latency, std::memory_order_relaxed);
        triggerAsyncUpdate();
    }

    // Defend every DSP stage against hosts that exceed the prepared block size by
    // processing in sub-blocks no larger than what prepareToPlay allocated for.
    juce::dsp::AudioBlock<float> block (buffer);
    const int total = (int) block.getNumSamples();
    for (int offset = 0; offset < total; )
    {
        const int n = juce::jmin (preparedBlockSize, total - offset);
        chain.process (block.getSubBlock ((size_t) offset, (size_t) n));
        offset += n;
    }
}

void MorassAudioProcessor::handleAsyncUpdate()
{
    // Message thread: now safe to inform the host of the new latency.
    setLatencySamples (desiredLatency.load (std::memory_order_relaxed));
}

juce::AudioProcessorEditor* MorassAudioProcessor::createEditor()
{
    return new MorassAudioProcessorEditor (*this);
}

juce::AudioProcessorParameter* MorassAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (morass::id::bypass);
}

//==============================================================================
// Programs map onto the preset library.
int MorassAudioProcessor::getNumPrograms()
{
    return juce::jmax (1, presetManager.getAllPresetNames().size());
}

int MorassAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentPresetIndex();
}

void MorassAudioProcessor::setCurrentProgram (int index)
{
    presetManager.loadPreset (index);
}

const juce::String MorassAudioProcessor::getProgramName (int index)
{
    const auto names = presetManager.getAllPresetNames();
    return juce::isPositiveAndBelow (index, names.size()) ? names[index] : juce::String();
}

//==============================================================================
void MorassAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Keep the active A/B slot in sync with the live parameters before saving.
    (usingB ? stateB : stateA) = apvts.copyState();

    juce::XmlElement root ("MorassState");
    root.setAttribute ("version", 1);
    root.setAttribute ("usingB", usingB ? 1 : 0);
    root.setAttribute ("presetName", presetManager.getCurrentPresetName());
    root.setAttribute ("presetCategory", presetManager.getCurrentPresetCategory());
    root.setAttribute ("presetNotes", presetManager.getCurrentPresetNotes());

    if (auto live = apvts.copyState().createXml())
        root.addChildElement (live.release());

    auto* slotA = new juce::XmlElement ("SlotA");
    if (auto x = stateA.createXml()) slotA->addChildElement (x.release());
    root.addChildElement (slotA);

    auto* slotB = new juce::XmlElement ("SlotB");
    if (auto x = stateB.createXml()) slotB->addChildElement (x.release());
    root.addChildElement (slotB);

    copyXmlToBinary (root, destData);
}

void MorassAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;

    const auto stateType = apvts.state.getType();

    if (xml->hasTagName ("MorassState"))
    {
        usingB = xml->getIntAttribute ("usingB", 0) != 0;

        if (auto* params = xml->getChildByName (stateType))
            apvts.replaceState (juce::ValueTree::fromXml (*params));

        if (auto* a = xml->getChildByName ("SlotA"))
            if (auto* p = a->getChildByName (stateType))
                stateA = juce::ValueTree::fromXml (*p);

        if (auto* b = xml->getChildByName ("SlotB"))
            if (auto* p = b->getChildByName (stateType))
                stateB = juce::ValueTree::fromXml (*p);

        presetManager.setCurrentInfo (xml->getStringAttribute ("presetName"),
                                      xml->getStringAttribute ("presetCategory"),
                                      xml->getStringAttribute ("presetNotes"));
    }
    else if (xml->hasTagName (stateType))   // legacy: bare parameter state
    {
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }
}

//==============================================================================
// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MorassAudioProcessor();
}
