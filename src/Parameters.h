#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

/**
    Single source of truth for every plugin parameter.

    Parameter IDs are referenced by the processor (to build the chain settings),
    the editor (to attach controls), and the preset library (to store/recall
    snapshots). Keep this file authoritative — add a parameter here and it flows
    everywhere automatically.
*/
namespace morass::id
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
    inline constexpr auto tilt         = "tilt";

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

    // v1.0 — studio modules
    inline constexpr auto gateOn     = "gateOn";
    inline constexpr auto gateThresh = "gateThresh";
    inline constexpr auto gateRange  = "gateRange";
    inline constexpr auto hissOn     = "hissOn";
    inline constexpr auto hissFreq   = "hissFreq";
    inline constexpr auto hissThresh = "hissThresh";
    inline constexpr auto hissAmount = "hissAmount";
    inline constexpr auto micSource  = "micSource";
    inline constexpr auto micTarget  = "micTarget";
    inline constexpr auto micAmount  = "micAmount";
    inline constexpr auto excFreq    = "excFreq";
    inline constexpr auto excAmount  = "excAmount";
    inline constexpr auto doublerAmount = "doublerAmount";

    // Studio voice
    inline constexpr auto rideAmount    = "rideAmount";
    inline constexpr auto rideLevel     = "rideLevel";
    inline constexpr auto compType      = "compType";
    inline constexpr auto steadyAmount  = "steadyAmount";
    inline constexpr auto smoothAmount  = "smoothAmount";
    inline constexpr auto peakAmount    = "peakAmount";
    inline constexpr auto satType       = "satType";
    inline constexpr auto echoMix       = "echoMix";
    inline constexpr auto echoTime      = "echoTime";
    inline constexpr auto echoFeedback  = "echoFeedback";
    inline constexpr auto depthAmount   = "depthAmount";
    inline constexpr auto reverbLowCut  = "reverbLowCut";
    inline constexpr auto reverbDuck    = "reverbDuck";

    // Mic catalogue names — MUST stay in sync with morass::dsp::getMicModels()
    // (kept here as a plain list so Parameters.h has no DSP dependency).
    inline const juce::StringArray& micNames()
    {
        static const juce::StringArray names {
            "Neutral", "Shure SM7B", "Shure SM58", "Shure Beta 58A", "Neumann U87",
            "Neumann TLM 103", "Rode NT1", "AKG C414", "Sennheiser MD421",
            "Audio-Technica AT2020"
        };
        return names;
    }
}

namespace morass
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
        // Tilts the whole voice about 1 kHz: + brightens a dark take, - darkens a thin one. 0 leaves it alone.
        addFloat (id::tilt, "Tilt", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dB);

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

        // ---- Clean-up: gate + hiss-killer -----------------------------------
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id::gateOn, 1 }, "Gate", false));
        addFloat (id::gateThresh, "Gate Thr",  NormalisableRange<float> (-80.0f, 0.0f, 0.1f), -45.0f, dB);
        addFloat (id::gateRange,  "Gate Range", NormalisableRange<float> (0.0f, 60.0f, 0.1f), 40.0f, dB);

        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id::hissOn, 1 }, "Hiss Kill", false));
        addFloat (id::hissFreq,   "Hiss Freq",   NormalisableRange<float> (2000.0f, 10000.0f, 1.0f, 0.5f), 4500.0f, hz);
        addFloat (id::hissThresh, "Hiss Thr",    NormalisableRange<float> (-80.0f, -20.0f, 0.1f), -50.0f, dB);
        addFloat (id::hissAmount, "Hiss Amount", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct);

        // ---- Mic profile -----------------------------------------------------
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { id::micSource, 1 }, "Mic Source", id::micNames(), 0));
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { id::micTarget, 1 }, "Mic Target", id::micNames(), 0));
        addFloat (id::micAmount, "Mic Amount", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct);

        // ---- Exciter + doubler ----------------------------------------------
        addFloat (id::excFreq,   "Air Exciter Freq",  NormalisableRange<float> (2000.0f, 12000.0f, 1.0f, 0.5f), 5000.0f, hz);
        addFloat (id::excAmount, "Air Exciter",       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct);
        addFloat (id::doublerAmount, "Doubler",       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct);

        // ---- Studio voice: every one starts at rest, so older sessions and presets sound as they did ----
        addFloat (id::rideAmount,    "Ride",       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct);
        addFloat (id::rideLevel,     "Ride Level", NormalisableRange<float> (-36.0f, -10.0f, 0.1f), -22.0f, dB);
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { id::compType, 1 }, "Comp Type", StringArray { "Fast", "Opto" }, 0));
        addFloat (id::steadyAmount,  "Steady",  NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct);
        addFloat (id::smoothAmount,  "Smooth",  NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct);
        addFloat (id::peakAmount,    "Peak Catch", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct);
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { id::satType, 1 }, "Sat Type", StringArray { "Classic", "Warm" }, 0));
        addFloat (id::echoMix,      "Echo Mix",      NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct);
        addFloat (id::echoTime,     "Echo Time",     NormalisableRange<float> (40.0f, 800.0f, 1.0f, 0.6f), 300.0f, ms);
        addFloat (id::echoFeedback, "Echo Feedback", NormalisableRange<float> (0.0f, 70.0f, 0.1f), 20.0f, pct);
        addFloat (id::depthAmount,  "Depth",         NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct);
        addFloat (id::reverbLowCut, "Reverb Low Cut", NormalisableRange<float> (20.0f, 800.0f, 1.0f, 0.4f), 20.0f, hz);
        addFloat (id::reverbDuck,   "Reverb Duck",   NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct);

        // ---- Global / quality ------------------------------------------------
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { id::osQuality, 1 }, "Saturation OS", StringArray { "Off", "2x", "4x" }, 1));
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { id::procMode, 1 }, "Mode", StringArray { "Stereo", "Mid/Side" }, 0));

        return layout;
    }
}
