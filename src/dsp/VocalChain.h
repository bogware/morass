#pragma once

#include <juce_dsp/juce_dsp.h>
#include "dsp/DeEsser.h"
#include "dsp/Saturator.h"
#include <atomic>

namespace vf
{
/**
    Plain-data snapshot of every chain parameter.

    The processor reads the AudioProcessorValueTreeState and fills one of these;
    the chain itself never touches JUCE parameters, which keeps the DSP fully
    decoupled and unit-testable. Defaults here mirror Parameters.h.
*/
struct ChainSettings
{
    float inputGainDb  = 0.0f;
    float outputGainDb = 0.0f;
    bool  bypass       = false;

    float hpFreq = 80.0f;

    float lowShelfFreq = 120.0f,  lowShelfGainDb = 0.0f;
    float lowMidFreq   = 300.0f,  lowMidGainDb   = 0.0f, lowMidQ   = 0.9f;
    float presenceFreq = 4000.0f, presenceGainDb = 0.0f, presenceQ = 0.7f;
    float airFreq      = 10000.0f, airGainDb     = 0.0f;

    float compThreshDb  = -18.0f;
    float compRatio     = 3.0f;
    float compAttackMs  = 10.0f;
    float compReleaseMs = 120.0f;
    float compMakeupDb  = 0.0f;

    float deEssFreq    = 6500.0f;
    float deEssThreshDb = -24.0f;
    float deEssAmount  = 0.5f;   // 0..1

    float satDrive = 0.2f;       // 0..1
    float satMix   = 0.3f;       // 0..1

    float reverbMix     = 0.18f; // 0..1
    float reverbSize    = 0.5f;  // 0..1
    float reverbDamping = 0.5f;  // 0..1
    float reverbWidth   = 1.0f;  // 0..1
};

/**
    The full vocal-processing chain:

        Input Gain → High-Pass → EQ (4 bands) → Compressor → De-Esser
                   → Saturation → Reverb → Output Gain
*/
class VocalChain
{
public:
    VocalChain() = default;

    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();

    /** Push a new parameter snapshot. Filter coefficients are only recomputed
        when EQ/HP values actually change, so calling this every block is cheap. */
    void setSettings (const ChainSettings& newSettings);

    void process (juce::dsp::AudioBlock<float> block);

    //==============================================================================
    /** Metering, updated every block with peak ballistics. Safe to read from the
        message thread (lock-free atomics). */
    float getInputLevelDb()    const noexcept { return inLevelDb.load(); }
    float getOutputLevelDb()   const noexcept { return outLevelDb.load(); }
    /** Negative dB of compressor gain reduction (0 = no reduction). */
    float getGainReductionDb() const noexcept { return grDb.load(); }

private:
    void updateFilterCoefficients();

    using Filter        = juce::dsp::IIR::Filter<float>;
    using Coefficients  = juce::dsp::IIR::Coefficients<float>;
    using StereoFilter  = juce::dsp::ProcessorDuplicator<Filter, Coefficients>;

    double sampleRate = 44100.0;
    bool   filtersDirty = true;

    ChainSettings settings;

    juce::dsp::Gain<float> inputGain, makeupGain, outputGain;
    StereoFilter highpass, lowShelf, lowMid, presence, air;
    juce::dsp::Compressor<float> compressor;
    dsp::DeEsser deEsser;
    dsp::Saturator saturator;
    juce::dsp::Reverb reverb;

    // Metering — ballistics state lives on the audio thread; the atomics are the
    // message-thread-readable snapshot.
    std::atomic<float> inLevelDb  { -100.0f };
    std::atomic<float> outLevelDb { -100.0f };
    std::atomic<float> grDb       { 0.0f };
    float ballIn  = -100.0f;
    float ballOut = -100.0f;
    float ballGR  = 0.0f;
};
} // namespace vf
