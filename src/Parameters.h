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
    inline constexpr auto reverbMix     = "reverbMix";
    inline constexpr auto reverbSize    = "reverbSize";
    inline constexpr auto reverbDamping = "reverbDamping";
    inline constexpr auto reverbWidth   = "reverbWidth";
}

namespace vf
{
    /** Builds the full parameter layout for the AudioProcessorValueTreeState. */
    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        using namespace juce;
        AudioProcessorValueTreeState::ParameterLayout layout;

        auto pid = [] (const char* s) { return ParameterID { s, 1 }; };

        const auto dB    = String (" dB");
        const auto hz    = String (" Hz");
        const auto ms    = String (" ms");
        const auto pct   = String (" %");

        // ---- Routing / trim --------------------------------------------------
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::inputGain), "Input Gain",
            NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, dB));

        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::outputGain), "Output Gain",
            NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, dB));

        layout.add (std::make_unique<AudioParameterBool> (
            pid (id::bypass), "Bypass", false));

        // ---- High-pass -------------------------------------------------------
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::hpFreq), "HP Freq",
            NormalisableRange<float> (20.0f, 400.0f, 1.0f, 0.4f), 80.0f, hz));

        // ---- EQ --------------------------------------------------------------
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::lowShelfFreq), "Low Freq",
            NormalisableRange<float> (40.0f, 400.0f, 1.0f, 0.5f), 120.0f, hz));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::lowShelfGain), "Low Gain",
            NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dB));

        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::lowMidFreq), "Mud Freq",
            NormalisableRange<float> (100.0f, 1000.0f, 1.0f, 0.5f), 300.0f, hz));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::lowMidGain), "Mud Gain",
            NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dB));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::lowMidQ), "Mud Q",
            NormalisableRange<float> (0.3f, 4.0f, 0.01f, 0.6f), 0.9f));

        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::presenceFreq), "Presence Freq",
            NormalisableRange<float> (1000.0f, 8000.0f, 1.0f, 0.5f), 4000.0f, hz));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::presenceGain), "Presence Gain",
            NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dB));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::presenceQ), "Presence Q",
            NormalisableRange<float> (0.3f, 4.0f, 0.01f, 0.6f), 0.7f));

        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::airFreq), "Air Freq",
            NormalisableRange<float> (6000.0f, 16000.0f, 1.0f, 0.6f), 10000.0f, hz));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::airGain), "Air Gain",
            NormalisableRange<float> (-6.0f, 12.0f, 0.1f), 0.0f, dB));

        // ---- Compressor ------------------------------------------------------
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::compThresh), "Comp Threshold",
            NormalisableRange<float> (-48.0f, 0.0f, 0.1f), -18.0f, dB));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::compRatio), "Comp Ratio",
            NormalisableRange<float> (1.0f, 20.0f, 0.1f, 0.5f), 3.0f, String (":1")));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::compAttack), "Comp Attack",
            NormalisableRange<float> (0.1f, 100.0f, 0.1f, 0.4f), 10.0f, ms));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::compRelease), "Comp Release",
            NormalisableRange<float> (10.0f, 1000.0f, 1.0f, 0.4f), 120.0f, ms));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::compMakeup), "Comp Makeup",
            NormalisableRange<float> (0.0f, 24.0f, 0.1f), 0.0f, dB));

        // ---- De-esser --------------------------------------------------------
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::deEssFreq), "De-Ess Freq",
            NormalisableRange<float> (3000.0f, 12000.0f, 1.0f, 0.5f), 6500.0f, hz));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::deEssThresh), "De-Ess Threshold",
            NormalisableRange<float> (-48.0f, 0.0f, 0.1f), -24.0f, dB));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::deEssAmount), "De-Ess Amount",
            NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct));

        // ---- Saturation ------------------------------------------------------
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::satDrive), "Saturation Drive",
            NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::satMix), "Saturation Mix",
            NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f, pct));

        // ---- Reverb ----------------------------------------------------------
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::reverbMix), "Reverb Mix",
            NormalisableRange<float> (0.0f, 100.0f, 0.1f), 18.0f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::reverbSize), "Reverb Size",
            NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::reverbDamping), "Reverb Damping",
            NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (
            pid (id::reverbWidth), "Reverb Width",
            NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct));

        return layout;
    }
}
