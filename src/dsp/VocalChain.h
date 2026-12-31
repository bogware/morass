#pragma once

#include <juce_dsp/juce_dsp.h>
#include "dsp/DeEsser.h"
#include "dsp/Saturator.h"
#include "dsp/VocalCompressor.h"
#include "dsp/ReverbEngine.h"
#include "dsp/NoiseReduction.h"
#include "dsp/MicProfile.h"
#include "dsp/Exciter.h"
#include "dsp/Doubler.h"
#include "dsp/Rider.h"
#include "dsp/Smoother.h"
#include "dsp/Steady.h"
#include "dsp/PeakCatcher.h"
#include "dsp/Depth.h"
#include "dsp/Echo.h"
#include <atomic>
#include <memory>

namespace morass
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
    float tiltDb       = 0.0f;   // highs against lows about 1 kHz, half each side

    float compThreshDb  = -18.0f;
    float compRatio     = 3.0f;
    float compAttackMs  = 10.0f;
    float compReleaseMs = 120.0f;
    float compMakeupDb  = 0.0f;
    float compLookaheadMs = 0.0f;

    float deEssFreq    = 6500.0f;
    float deEssThreshDb = -24.0f;
    float deEssAmount  = 0.5f;   // 0..1

    float satDrive = 0.2f;       // 0..1
    float satMix   = 0.3f;       // 0..1

    float reverbMix      = 0.18f; // 0..1
    float reverbSize     = 0.5f;  // 0..1
    float reverbDamping  = 0.5f;  // 0..1
    float reverbWidth    = 1.0f;  // 0..1
    float reverbPredelayMs = 0.0f;
    int   reverbAlgo     = 0;     // 0 Room, 1 Plate, 2 Hall

    // v0.3
    int  osQuality = 1;           // 0 Off, 1 2x, 2 4x
    bool midSide   = false;

    bool  lowMidDyn = false;
    float lowMidDynThreshDb = -30.0f, lowMidDynRangeDb = 6.0f;
    bool  presenceDyn = false;
    float presenceDynThreshDb = -24.0f, presenceDynRangeDb = 6.0f;

    // v1.0 — studio modules
    bool  gateOn = false;
    float gateThreshDb = -45.0f, gateRangeDb = 40.0f;
    bool  hissOn = false;
    float hissFreq = 4500.0f, hissThreshDb = -50.0f, hissAmount = 0.5f; // amount 0..1

    int   micSource = 0, micTarget = 0;  // indices into the mic catalogue
    float micAmount = 1.0f;              // 0..1

    float excFreq = 5000.0f, excAmount = 0.0f;  // amount 0..1
    float doublerAmount = 0.0f;                 // 0..1

    // Studio voice: no honk or glare, a dense level, warmth that doesn't flatten, depth that keeps clear of the words.
    float rideAmount    = 0.0f;                 // 0..1
    float rideLevelDb   = -22.0f;
    bool  compOpto      = false;
    float steadyAmount  = 0.0f;                 // 0..1
    float smoothAmount  = 0.0f;                 // 0..1
    float peakAmount    = 0.0f;                 // 0..1
    int   satType       = 0;                    // 0 Classic, 1 Warm
    float echoMix = 0.0f, echoTimeMs = 300.0f, echoFeedback = 0.2f;  // mix and feedback 0..1
    float depthAmount = 0.0f, reverbLowCut = 20.0f, reverbDuck = 0.0f;  // amounts 0..1, low cut in Hz (20 is off)
};

/**
    The full vocal-processing chain:

        Input Gain → High-Pass → Ride → Steady → EQ (4 bands) → Smooth → Compressor (Fast or Opto)
                   → Peak Catch → De-Esser → Saturation → Doubler → Depth → Echo → Reverb → Output Gain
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

    /** Total processing latency (compressor lookahead + saturation oversampling). */
    int getLatencySamples() const;

private:
    void updateFilterCoefficients();
    float computeDynamicReduction (juce::dsp::StateVariableTPTFilter<float>& detector,
                                   float& env, float freq, float threshDb, float rangeDb,
                                   juce::dsp::AudioBlock<float> block);
    void processSaturation (juce::dsp::AudioBlock<float> block);
    static void encodeMidSide (juce::dsp::AudioBlock<float> block);
    static void decodeMidSide (juce::dsp::AudioBlock<float> block);

    using Filter        = juce::dsp::IIR::Filter<float>;
    using Coefficients  = juce::dsp::IIR::Coefficients<float>;
    using StereoFilter  = juce::dsp::ProcessorDuplicator<Filter, Coefficients>;

    double sampleRate = 44100.0;
    juce::uint32 maxBlock = 512;
    juce::uint32 numChannels = 2;
    bool   filtersDirty = true;
    bool   tiltActive = false;

    ChainSettings settings;

    juce::dsp::Gain<float> inputGain, makeupGain, outputGain;
    dsp::NoiseGate noiseGate;
    dsp::HissKiller hissKiller;
    dsp::MicProfile micProfile;
    StereoFilter highpass, tiltLow, tiltHigh, lowShelf, lowMid, presence, air;
    dsp::VocalCompressor compressor;
    dsp::DeEsser deEsser;
    dsp::Exciter exciter;
    dsp::Saturator saturator;
    dsp::Doubler doubler;
    dsp::Rider rider;
    dsp::Steady steady;
    dsp::Smoother smoother;
    dsp::PeakCatcher peakCatcher;
    dsp::Depth depth;
    dsp::Echo echo;
    dsp::ReverbEngine reverb;

    // Oversampling for the saturation stage.
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler2x, oversampler4x;

    // Dynamic-EQ band detectors (side-chain band-pass) + smoothed reduction.
    juce::dsp::StateVariableTPTFilter<float> lowMidDetector, presenceDetector;
    float lowMidDynEnv = 0.0f, presenceDynEnv = 0.0f;
    float lowMidDynAppliedGain = 1.0e9f, presenceDynAppliedGain = 1.0e9f; // sentinel
    juce::AudioBuffer<float> detectScratch;

    // Metering — ballistics state lives on the audio thread; the atomics are the
    // message-thread-readable snapshot.
    std::atomic<float> inLevelDb  { -100.0f };
    std::atomic<float> outLevelDb { -100.0f };
    std::atomic<float> grDb       { 0.0f };
    float ballIn  = -100.0f;
    float ballOut = -100.0f;
    float ballGR  = 0.0f;
};
} // namespace morass
