#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

/**
    Single source of truth for every plugin parameter.

    Parameter IDs are referenced by the processor (to build the chain settings),
    the editor (to attach controls), and the preset library (to store/recall
    snapshots). Keep this file authoritative — add a parameter here and it flows
    everywhere automatically.
*/
namespace vf::id
{
    // Routing / trim
    inline constexpr auto inputGain   = "inputGain";
    inline constexpr auto outputGain  = "outputGain";
    inline constexpr auto bypass      = "bypass";

    // High-pass
    inline constexpr auto hpFreq      = "hpFreq";

    // EQ
    inline constexpr auto lowShelfFreq = "lowShelfFreq";
    inline constexpr auto lowShelfGain = "lowShelfGain";
    inline constexpr auto lowMidFreq   = "lowMidFreq";
    inline constexpr auto lowMidGain   = "lowMidGain";
    inline constexpr auto lowMidQ      = "lowMidQ";
    inline constexpr auto presenceFreq = "presenceFreq";
    inline constexpr auto presenceGain = "presenceGain";
    inline constexpr auto presenceQ    = "presenceQ";
    inline constexpr auto airFreq      = "airFreq";
    inline constexpr auto airGain      = "airGain";

    // Compressor
    inline constexpr auto compThresh  = "compThresh";
    inline constexpr auto compRatio   = "compRatio";
    inline constexpr auto compAttack  = "compAttack";
    inline constexpr auto compRelease = "compRelease";
    inline constexpr auto compMakeup  = "compMakeup";

    // De-esser
    inline constexpr auto deEssFreq    = "deEssFreq";
    inline constexpr auto deEssThresh  = "deEssThresh";
    inline constexpr auto deEssAmount  = "deEssAmount";

    // Saturation
    inline constexpr auto satDrive = "satDrive";
    inline constexpr auto satMix   = "satMix";

    // Reverb
    inline constexpr auto reverbMix      = "reverbMix";
    inline constexpr auto reverbSize     = "reverbSize";
    inline constexpr auto reverbDamping  = "reverbDamping";
    inline constexpr auto reverbWidth    = "reverbWidth";
    inline constexpr auto reverbAlgo     = "reverbAlgo";
    inline constexpr auto reverbPredelay = "reverbPredelay";

    // v0.3 — quality / routing
    inline constexpr auto osQuality = "osQuality";   // saturation oversampling
    inline constexpr auto procMode  = "procMode";    // Stereo vs Mid/Side
    inline constexpr auto compLookahead = "compLookahead";

    // v0.3 — dynamic EQ
    inline constexpr auto lowMidDynOn     = "lowMidDynOn";
    inline constexpr auto lowMidDynThresh = "lowMidDynThresh";
    inline constexpr auto lowMidDynRange  = "lowMidDynRange";
    inline constexpr auto presenceDynOn     = "presenceDynOn";
    inline constexpr auto presenceDynThresh = "presenceDynThresh";
    inline constexpr auto presenceDynRange  = "presenceDynRange";
}

namespace vf
{
    /** Builds the full parameter layout for the AudioProcessorValueTreeState. */
    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        using namespace juce;
        AudioProcessorValueTreeState::ParameterLayout layout;

        const auto dB    = String (" dB");
        const auto hz    = String (" Hz");
        const auto ms    = String (" ms");
        const auto pct   = String (" %");

        // Helper: adds a float parameter using the non-deprecated Attributes API.
        auto addFloat = [&layout] (const char* paramId, const String& name,
                                   NormalisableRange<float> range, float def,
                                   const String& label = {})
        {
            layout.add (std::make_unique<AudioParameterFloat> (
                ParameterID { paramId, 1 }, name, range, def,
                AudioParameterFloatAttributes().withLabel (label)));
        };

        // ---- Routing / trim --------------------------------------------------
        addFloat (id::inputGain,  "Input Gain",  NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, dB);
        addFloat (id::outputGain, "Output Gain", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, dB);
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id::bypass, 1 }, "Bypass", false));

        // ---- High-pass -------------------------------------------------------
        addFloat (id::hpFreq, "HP Freq", NormalisableRange<float> (20.0f, 400.0f, 1.0f, 0.4f), 80.0f, hz);

        // ---- EQ --------------------------------------------------------------
        addFloat (id::lowShelfFreq, "Low Freq", NormalisableRange<float> (40.0f, 400.0f, 1.0f, 0.5f), 120.0f, hz);
        addFloat (id::lowShelfGain, "Low Gain", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dB);

        addFloat (id::lowMidFreq, "Mud Freq", NormalisableRange<float> (100.0f, 1000.0f, 1.0f, 0.5f), 300.0f, hz);
        addFloat (id::lowMidGain, "Mud Gain", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dB);
        addFloat (id::lowMidQ,    "Mud Q",    NormalisableRange<float> (0.3f, 4.0f, 0.01f, 0.6f), 0.9f);

        addFloat (id::presenceFreq, "Presence Freq", NormalisableRange<float> (1000.0f, 8000.0f, 1.0f, 0.5f), 4000.0f, hz);
        addFloat (id::presenceGain, "Presence Gain", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dB);
        addFloat (id::presenceQ,    "Presence Q",    NormalisableRange<float> (0.3f, 4.0f, 0.01f, 0.6f), 0.7f);

        addFloat (id::airFreq, "Air Freq", NormalisableRange<float> (6000.0f, 16000.0f, 1.0f, 0.6f), 10000.0f, hz);
        addFloat (id::airGain, "Air Gain", NormalisableRange<float> (-6.0f, 12.0f, 0.1f), 0.0f, dB);

        // ---- Dynamic EQ (per-bell) ------------------------------------------
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id::lowMidDynOn, 1 }, "Mud Dyn", false));
        addFloat (id::lowMidDynThresh, "Mud Dyn Thr", NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -30.0f, dB);
        addFloat (id::lowMidDynRange,  "Mud Dyn Rng", NormalisableRange<float> (0.0f, 18.0f, 0.1f), 6.0f, dB);

        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id::presenceDynOn, 1 }, "Pres Dyn", false));
        addFloat (id::presenceDynThresh, "Pres Dyn Thr", NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -24.0f, dB);
        addFloat (id::presenceDynRange,  "Pres Dyn Rng", NormalisableRange<float> (0.0f, 18.0f, 0.1f), 6.0f, dB);

        // ---- Compressor ------------------------------------------------------
        addFloat (id::compThresh,    "Comp Threshold", NormalisableRange<float> (-48.0f, 0.0f, 0.1f), -18.0f, dB);
        addFloat (id::compRatio,     "Comp Ratio",     NormalisableRange<float> (1.0f, 20.0f, 0.1f, 0.5f), 3.0f, String (":1"));
        addFloat (id::compAttack,    "Comp Attack",    NormalisableRange<float> (0.1f, 100.0f, 0.1f, 0.4f), 10.0f, ms);
        addFloat (id::compRelease,   "Comp Release",   NormalisableRange<float> (10.0f, 1000.0f, 1.0f, 0.4f), 120.0f, ms);
        addFloat (id::compMakeup,    "Comp Makeup",    NormalisableRange<float> (0.0f, 24.0f, 0.1f), 0.0f, dB);
        addFloat (id::compLookahead, "Comp Lookahead", NormalisableRange<float> (0.0f, 10.0f, 0.1f), 0.0f, ms);

        // ---- De-esser --------------------------------------------------------
        addFloat (id::deEssFreq,   "De-Ess Freq",      NormalisableRange<float> (3000.0f, 12000.0f, 1.0f, 0.5f), 6500.0f, hz);
        addFloat (id::deEssThresh, "De-Ess Threshold", NormalisableRange<float> (-48.0f, 0.0f, 0.1f), -24.0f, dB);
        addFloat (id::deEssAmount, "De-Ess Amount",    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct);

        // ---- Saturation ------------------------------------------------------
        addFloat (id::satDrive, "Saturation Drive", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f, pct);
        addFloat (id::satMix,   "Saturation Mix",   NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f, pct);

        // ---- Reverb ----------------------------------------------------------
        addFloat (id::reverbMix,      "Reverb Mix",      NormalisableRange<float> (0.0f, 100.0f, 0.1f), 18.0f, pct);
        addFloat (id::reverbSize,     "Reverb Size",     NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct);
        addFloat (id::reverbDamping,  "Reverb Damping",  NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct);
        addFloat (id::reverbWidth,    "Reverb Width",    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct);
        addFloat (id::reverbPredelay, "Reverb Predelay", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, ms);
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { id::reverbAlgo, 1 }, "Reverb Algo", StringArray { "Room", "Plate", "Hall" }, 0));

        // ---- Global / quality ------------------------------------------------
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { id::osQuality, 1 }, "Saturation OS", StringArray { "Off", "2x", "4x" }, 1));
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { id::procMode, 1 }, "Mode", StringArray { "Stereo", "Mid/Side" }, 0));

        return layout;
    }
}
