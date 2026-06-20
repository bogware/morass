#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "dsp/VocalChain.h"
#include "presets/PresetManager.h"
#include <atomic>

/**
    The Morass AudioProcessor.

    Owns the parameter tree, the DSP chain, and the preset manager. Its job is
    thin: translate parameters into a ChainSettings snapshot each block and drive
    the chain. All actual processing lives in morass::VocalChain.
*/
class MorassAudioProcessor : public juce::AudioProcessor,
                             private juce::AsyncUpdater
{
public:
    MorassAudioProcessor();
    ~MorassAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    // Public access for the editor.
    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept { return apvts; }
    morass::PresetManager& getPresetManager() noexcept { return presetManager; }

    // Metering (lock-free, message-thread safe).
    float getInputLevelDb()    const noexcept { return chain.getInputLevelDb(); }
    float getOutputLevelDb()   const noexcept { return chain.getOutputLevelDb(); }
    float getGainReductionDb() const noexcept { return chain.getGainReductionDb(); }

    // A/B compare: two independent parameter snapshots the user can flip between.
    bool isUsingB() const noexcept { return usingB; }
    void setUsingB (bool shouldUseB);
    /** Copy the active slot's settings onto the inactive slot (A→B or B→A). */
    void copyActiveToInactive();

private:
    morass::ChainSettings getChainSettings() const;

    // Latency changes (oversampling / lookahead) are computed on the audio thread
    // but pushed to the host on the message thread: setLatencySamples() locks and
    // notifies host listeners, which must never happen on the audio thread.
    void handleAsyncUpdate() override;

    juce::AudioProcessorValueTreeState apvts;
    morass::VocalChain chain;
    morass::PresetManager presetManager;

    juce::ValueTree stateA, stateB;
    bool usingB = false;
    std::atomic<int> desiredLatency { 0 };
    int preparedBlockSize = 512;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MorassAudioProcessor)
};
