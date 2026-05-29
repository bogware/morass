#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Convenience: read a raw parameter value.
    inline float raw (const juce::AudioProcessorValueTreeState& s, const char* id)
    {
        return s.getRawParameterValue (id)->load();
    }
}

VocalForgeAudioProcessor::VocalForgeAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", vf::createParameterLayout()),
      presetManager (*this, apvts)
{
    // Seed both A/B slots from the initial (default) state.
    stateA = apvts.copyState();
    stateB = apvts.copyState();
}

void VocalForgeAudioProcessor::setUsingB (bool shouldUseB)
{
    if (shouldUseB == usingB)
        return;

    // Stash the live parameters into the slot we're leaving, then recall the other.
    (usingB ? stateB : stateA) = apvts.copyState();
    usingB = shouldUseB;
    apvts.replaceState ((usingB ? stateB : stateA).createCopy());
}

void VocalForgeAudioProcessor::copyActiveToInactive()
{
    const auto current = apvts.copyState();
    (usingB ? stateA : stateB) = current.createCopy();
}

bool VocalForgeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    const auto& mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono()
        && mainOut != juce::AudioChannelSet::stereo())
        return false;

    return mainIn == mainOut;
}

void VocalForgeAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels      = (juce::uint32) juce::jmax (1, getTotalNumOutputChannels());

    chain.prepare (spec);
    chain.reset();
}

vf::ChainSettings VocalForgeAudioProcessor::getChainSettings() const
{
    using namespace vf;
    ChainSettings s;

    s.inputGainDb  = raw (apvts, id::inputGain);
    s.outputGainDb = raw (apvts, id::outputGain);
    s.bypass       = raw (apvts, id::bypass) > 0.5f;

    s.hpFreq = raw (apvts, id::hpFreq);

    s.lowShelfFreq   = raw (apvts, id::lowShelfFreq);
    s.lowShelfGainDb = raw (apvts, id::lowShelfGain);
    s.lowMidFreq     = raw (apvts, id::lowMidFreq);
    s.lowMidGainDb   = raw (apvts, id::lowMidGain);
    s.lowMidQ        = raw (apvts, id::lowMidQ);
    s.presenceFreq   = raw (apvts, id::presenceFreq);
    s.presenceGainDb = raw (apvts, id::presenceGain);
    s.presenceQ      = raw (apvts, id::presenceQ);
    s.airFreq        = raw (apvts, id::airFreq);
    s.airGainDb      = raw (apvts, id::airGain);

    s.compThreshDb    = raw (apvts, id::compThresh);
    s.compRatio       = raw (apvts, id::compRatio);
    s.compAttackMs    = raw (apvts, id::compAttack);
    s.compReleaseMs   = raw (apvts, id::compRelease);
    s.compMakeupDb    = raw (apvts, id::compMakeup);
    s.compLookaheadMs = raw (apvts, id::compLookahead);

    s.deEssFreq     = raw (apvts, id::deEssFreq);
    s.deEssThreshDb = raw (apvts, id::deEssThresh);
    s.deEssAmount   = raw (apvts, id::deEssAmount) * 0.01f;

    s.satDrive = raw (apvts, id::satDrive) * 0.01f;
    s.satMix   = raw (apvts, id::satMix)   * 0.01f;

    s.reverbMix        = raw (apvts, id::reverbMix)     * 0.01f;
    s.reverbSize       = raw (apvts, id::reverbSize)    * 0.01f;
    s.reverbDamping    = raw (apvts, id::reverbDamping) * 0.01f;
    s.reverbWidth      = raw (apvts, id::reverbWidth)   * 0.01f;
    s.reverbPredelayMs = raw (apvts, id::reverbPredelay);
    s.reverbAlgo       = (int) raw (apvts, id::reverbAlgo);

    s.osQuality = (int) raw (apvts, id::osQuality);
    s.midSide   = raw (apvts, id::procMode) > 0.5f;

    s.lowMidDyn          = raw (apvts, id::lowMidDynOn) > 0.5f;
    s.lowMidDynThreshDb  = raw (apvts, id::lowMidDynThresh);
    s.lowMidDynRangeDb   = raw (apvts, id::lowMidDynRange);
    s.presenceDyn         = raw (apvts, id::presenceDynOn) > 0.5f;
    s.presenceDynThreshDb = raw (apvts, id::presenceDynThresh);
    s.presenceDynRangeDb  = raw (apvts, id::presenceDynRange);

    return s;
}

void VocalForgeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                             juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalIn  = getTotalNumInputChannels();
    const auto totalOut = getTotalNumOutputChannels();

    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    chain.setSettings (getChainSettings());

    // Report latency changes (oversampling / compressor lookahead) to the host.
    const int latency = chain.getLatencySamples();
    if (latency != reportedLatency)
    {
        reportedLatency = latency;
        setLatencySamples (latency);
    }

    juce::dsp::AudioBlock<float> block (buffer);
    chain.process (block);
}

juce::AudioProcessorEditor* VocalForgeAudioProcessor::createEditor()
{
    return new VocalForgeAudioProcessorEditor (*this);
}

juce::AudioProcessorParameter* VocalForgeAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (vf::id::bypass);
}

//==============================================================================
// Programs map onto the preset library.
int VocalForgeAudioProcessor::getNumPrograms()
{
    return juce::jmax (1, presetManager.getAllPresetNames().size());
}

int VocalForgeAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentPresetIndex();
}

void VocalForgeAudioProcessor::setCurrentProgram (int index)
{
    presetManager.loadPreset (index);
}

const juce::String VocalForgeAudioProcessor::getProgramName (int index)
{
    const auto names = presetManager.getAllPresetNames();
    return juce::isPositiveAndBelow (index, names.size()) ? names[index] : juce::String();
}

//==============================================================================
void VocalForgeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VocalForgeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalForgeAudioProcessor();
}
