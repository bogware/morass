#pragma once

#include "Parameters.h"
#include "dsp/VocalChain.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace morass
{
/**
    Turns the parameter tree into the DSP chain's settings. The plug-in and the
    morass-render tool both use this, so a sound rendered offline is the sound the
    plug-in makes with the same parameters.
*/
inline ChainSettings chainSettingsFrom (const juce::AudioProcessorValueTreeState& apvts)
{
    auto raw = [&apvts] (const char* paramId) { return apvts.getRawParameterValue (paramId)->load(); };
    ChainSettings s;

    s.inputGainDb  = raw (id::inputGain);
    s.outputGainDb = raw (id::outputGain);
    s.bypass       = raw (id::bypass) > 0.5f;

    s.hpFreq = raw (id::hpFreq);

    s.lowShelfFreq   = raw (id::lowShelfFreq);
    s.lowShelfGainDb = raw (id::lowShelfGain);
    s.lowMidFreq     = raw (id::lowMidFreq);
    s.lowMidGainDb   = raw (id::lowMidGain);
    s.lowMidQ        = raw (id::lowMidQ);
    s.presenceFreq   = raw (id::presenceFreq);
    s.presenceGainDb = raw (id::presenceGain);
    s.presenceQ      = raw (id::presenceQ);
    s.airFreq        = raw (id::airFreq);
    s.airGainDb      = raw (id::airGain);
    s.tiltDb         = raw (id::tilt);

    s.compThreshDb    = raw (id::compThresh);
    s.compRatio       = raw (id::compRatio);
    s.compAttackMs    = raw (id::compAttack);
    s.compReleaseMs   = raw (id::compRelease);
    s.compMakeupDb    = raw (id::compMakeup);
    s.compLookaheadMs = raw (id::compLookahead);

    s.deEssFreq     = raw (id::deEssFreq);
    s.deEssThreshDb = raw (id::deEssThresh);
    s.deEssAmount   = raw (id::deEssAmount) * 0.01f;

    s.satDrive = raw (id::satDrive) * 0.01f;
    s.satMix   = raw (id::satMix)   * 0.01f;

    s.reverbMix        = raw (id::reverbMix)     * 0.01f;
    s.reverbSize       = raw (id::reverbSize)    * 0.01f;
    s.reverbDamping    = raw (id::reverbDamping) * 0.01f;
    s.reverbWidth      = raw (id::reverbWidth)   * 0.01f;
    s.reverbPredelayMs = raw (id::reverbPredelay);
    s.reverbAlgo       = (int) raw (id::reverbAlgo);

    s.osQuality = (int) raw (id::osQuality);
    s.midSide   = raw (id::procMode) > 0.5f;

    s.lowMidDyn          = raw (id::lowMidDynOn) > 0.5f;
    s.lowMidDynThreshDb  = raw (id::lowMidDynThresh);
    s.lowMidDynRangeDb   = raw (id::lowMidDynRange);
    s.presenceDyn         = raw (id::presenceDynOn) > 0.5f;
    s.presenceDynThreshDb = raw (id::presenceDynThresh);
    s.presenceDynRangeDb  = raw (id::presenceDynRange);

    s.gateOn       = raw (id::gateOn) > 0.5f;
    s.gateThreshDb = raw (id::gateThresh);
    s.gateRangeDb  = raw (id::gateRange);

    s.hissOn       = raw (id::hissOn) > 0.5f;
    s.hissFreq     = raw (id::hissFreq);
    s.hissThreshDb = raw (id::hissThresh);
    s.hissAmount   = raw (id::hissAmount) * 0.01f;

    s.micSource = (int) raw (id::micSource);
    s.micTarget = (int) raw (id::micTarget);
    s.micAmount = raw (id::micAmount) * 0.01f;

    s.excFreq   = raw (id::excFreq);
    s.excAmount = raw (id::excAmount) * 0.01f;

    s.doublerAmount = raw (id::doublerAmount) * 0.01f;

    s.rideAmount    = raw (id::rideAmount) * 0.01f;
    s.rideLevelDb   = raw (id::rideLevel);
    s.compOpto      = raw (id::compType) > 0.5f;
    s.steadyAmount  = raw (id::steadyAmount) * 0.01f;
    s.smoothAmount  = raw (id::smoothAmount) * 0.01f;
    s.peakAmount    = raw (id::peakAmount) * 0.01f;
    s.satType       = (int) raw (id::satType);
    s.echoMix       = raw (id::echoMix) * 0.01f;
    s.echoTimeMs    = raw (id::echoTime);
    s.echoFeedback  = raw (id::echoFeedback) * 0.01f;
    s.depthAmount   = raw (id::depthAmount) * 0.01f;
    s.reverbLowCut  = raw (id::reverbLowCut);
    s.reverbDuck    = raw (id::reverbDuck) * 0.01f;

    return s;
}
}
