#include "dsp/VocalChain.h"
#include "dsp/CoefficientUtils.h"

namespace morass
{
namespace
{
    float blockPeak (juce::dsp::AudioBlock<float>& block)
    {
        float peak = 0.0f;
        for (size_t ch = 0; ch < block.getNumChannels(); ++ch)
        {
            const auto* data = block.getChannelPointer (ch);
            for (size_t n = 0; n < block.getNumSamples(); ++n)
                peak = juce::jmax (peak, std::abs (data[n]));
        }
        return peak;
    }
}

void VocalChain::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate  = spec.sampleRate;
    maxBlock    = spec.maximumBlockSize;
    numChannels = spec.numChannels;

    for (auto* gain : { &inputGain, &makeupGain, &outputGain })
        gain->setRampDurationSeconds (0.02);

    inputGain.prepare (spec);
    makeupGain.prepare (spec);
    outputGain.prepare (spec);

    highpass.prepare (spec);
    tiltLow.prepare (spec);
    tiltHigh.prepare (spec);
    lowShelf.prepare (spec);
    lowMid.prepare (spec);
    presence.prepare (spec);
    air.prepare (spec);

    noiseGate.prepare (spec);
    hissKiller.prepare (spec);
    micProfile.prepare (spec);
    compressor.prepare (spec);
    deEsser.prepare (spec);
    exciter.prepare (spec);
    saturator.prepare (spec);
    doubler.prepare (spec);
    rider.prepare (spec);
    steady.prepare (spec);
    smoother.prepare (spec);
    peakCatcher.prepare (spec);
    depth.prepare (spec);
    echo.prepare (spec);
    reverb.prepare (spec);

    using OS = juce::dsp::Oversampling<float>;
    oversampler2x = std::make_unique<OS> (numChannels, 1, OS::filterHalfBandPolyphaseIIR);
    oversampler4x = std::make_unique<OS> (numChannels, 2, OS::filterHalfBandPolyphaseIIR);
    oversampler2x->initProcessing (maxBlock);
    oversampler4x->initProcessing (maxBlock);

    for (auto* det : { &lowMidDetector, &presenceDetector })
    {
        det->prepare (spec);
        det->setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        det->setResonance (0.7f);
    }
    lowMidDynEnv = presenceDynEnv = 0.0f;
    lowMidDynAppliedGain = presenceDynAppliedGain = 1.0e9f;
    detectScratch.setSize ((int) numChannels, (int) maxBlock);

    filtersDirty = true;
    updateFilterCoefficients();

    ballIn = ballOut = -100.0f;
    ballGR = 0.0f;
    inLevelDb.store (-100.0f);
    outLevelDb.store (-100.0f);
    grDb.store (0.0f);
}

void VocalChain::reset()
{
    inputGain.reset();
    makeupGain.reset();
    outputGain.reset();
    highpass.reset();
    tiltLow.reset();
    tiltHigh.reset();
    lowShelf.reset();
    lowMid.reset();
    presence.reset();
    air.reset();
    noiseGate.reset();
    hissKiller.reset();
    micProfile.reset();
    compressor.reset();
    deEsser.reset();
    exciter.reset();
    saturator.reset();
    doubler.reset();
    rider.reset();
    steady.reset();
    smoother.reset();
    peakCatcher.reset();
    depth.reset();
    echo.reset();
    reverb.reset();

    if (oversampler2x) oversampler2x->reset();
    if (oversampler4x) oversampler4x->reset();
    lowMidDetector.reset();
    presenceDetector.reset();
    lowMidDynEnv = presenceDynEnv = 0.0f;
    lowMidDynAppliedGain = presenceDynAppliedGain = 1.0e9f;

    // Clear meter ballistics so a reset can't briefly surface stale levels.
    ballIn = ballOut = -100.0f;
    ballGR = 0.0f;
    inLevelDb.store (-100.0f);
    outLevelDb.store (-100.0f);
    grDb.store (0.0f);
}

int VocalChain::getLatencySamples() const
{
    int latency = compressor.getLatencySamples();
    if (settings.osQuality == 1 && oversampler2x != nullptr)
        latency += (int) std::round (oversampler2x->getLatencyInSamples());
    else if (settings.osQuality == 2 && oversampler4x != nullptr)
        latency += (int) std::round (oversampler4x->getLatencyInSamples());
    return latency;
}

void VocalChain::setSettings (const ChainSettings& newSettings)
{
    // Flag the (relatively expensive) coefficient recompute only when an EQ/HP
    // value has actually moved.
    filtersDirty = filtersDirty
        || newSettings.hpFreq       != settings.hpFreq
        || newSettings.lowShelfFreq != settings.lowShelfFreq
        || newSettings.lowShelfGainDb != settings.lowShelfGainDb
        || newSettings.lowMidFreq   != settings.lowMidFreq
        || newSettings.lowMidGainDb != settings.lowMidGainDb
        || newSettings.lowMidQ      != settings.lowMidQ
        || newSettings.lowMidDyn    != settings.lowMidDyn
        || newSettings.presenceFreq != settings.presenceFreq
        || newSettings.presenceGainDb != settings.presenceGainDb
        || newSettings.presenceQ    != settings.presenceQ
        || newSettings.presenceDyn  != settings.presenceDyn
        || newSettings.airFreq      != settings.airFreq
        || newSettings.airGainDb    != settings.airGainDb
        || newSettings.tiltDb       != settings.tiltDb;

    settings = newSettings;

    // Cheap per-block setters.
    inputGain.setGainDecibels (settings.inputGainDb);
    outputGain.setGainDecibels (settings.outputGainDb);
    makeupGain.setGainDecibels (settings.compMakeupDb);

    compressor.setThresholdDb (settings.compThreshDb);
    compressor.setRatio       (settings.compRatio);
    compressor.setAttackMs    (settings.compAttackMs);
    compressor.setReleaseMs   (settings.compReleaseMs);
    compressor.setLookaheadMs (settings.compLookaheadMs);

    deEsser.setFrequency   (settings.deEssFreq);
    deEsser.setThresholdDb (settings.deEssThreshDb);
    deEsser.setAmount      (settings.deEssAmount);

    saturator.setDrive (settings.satDrive);
    saturator.setMix   (settings.satMix);

    noiseGate.setEnabled (settings.gateOn);
    noiseGate.setThresholdDb (settings.gateThreshDb);
    noiseGate.setRangeDb (settings.gateRangeDb);

    hissKiller.setEnabled (settings.hissOn);
    hissKiller.setFrequency (settings.hissFreq);
    hissKiller.setThresholdDb (settings.hissThreshDb);
    hissKiller.setAmount (settings.hissAmount);

    micProfile.setProfiles (settings.micSource, settings.micTarget, settings.micAmount);

    exciter.setFrequency (settings.excFreq);
    exciter.setAmount (settings.excAmount);

    doubler.setAmount (settings.doublerAmount);

    rider.setAmount (settings.rideAmount);
    rider.setLevelDb (settings.rideLevelDb);
    compressor.setOpto (settings.compOpto);
    steady.setAmount (settings.steadyAmount);
    smoother.setAmount (settings.smoothAmount);
    peakCatcher.setAmount (settings.peakAmount);
    saturator.setWarm (settings.satType == 1);
    depth.setAmount (settings.depthAmount);
    echo.setParameters (settings.echoMix, settings.echoTimeMs, settings.echoFeedback);

    reverb.setParameters (settings.reverbMix, settings.reverbSize, settings.reverbDamping,
                          settings.reverbWidth, settings.reverbPredelayMs, settings.reverbAlgo);
    reverb.setShape (settings.reverbLowCut, settings.reverbDuck);
}

void VocalChain::updateFilterCoefficients()
{
    if (! filtersDirty)
        return;

    using AC = juce::dsp::IIR::ArrayCoefficients<float>;
    const auto toGain = [] (float dB) { return juce::Decibels::decibelsToGain (dB); };

    dsp::assignBiquad (highpass.state, AC::makeHighPass (sampleRate, settings.hpFreq));
    dsp::assignBiquad (lowShelf.state, AC::makeLowShelf (sampleRate, settings.lowShelfFreq,
                                                         0.707f, toGain (settings.lowShelfGainDb)));
    dsp::assignBiquad (lowMid.state, AC::makePeakFilter (sampleRate, settings.lowMidFreq,
                                                         settings.lowMidQ, toGain (settings.lowMidGainDb)));
    dsp::assignBiquad (presence.state, AC::makePeakFilter (sampleRate, settings.presenceFreq,
                                                           settings.presenceQ, toGain (settings.presenceGainDb)));
    dsp::assignBiquad (air.state, AC::makeHighShelf (sampleRate, settings.airFreq,
                                                     0.707f, toGain (settings.airGainDb)));
    // A gentle (Q 0.5) shelf pair about 1 kHz, each side taking half the tilt, so the pivot itself stays put.
    dsp::assignBiquad (tiltLow.state,  AC::makeLowShelf  (sampleRate, 1000.0, 0.5f, toGain (-0.5f * settings.tiltDb)));
    dsp::assignBiquad (tiltHigh.state, AC::makeHighShelf (sampleRate, 1000.0, 0.5f, toGain ( 0.5f * settings.tiltDb)));

    filtersDirty = false;

    // Force the dynamic bells to recompute against the new static gains.
    lowMidDynAppliedGain = presenceDynAppliedGain = 1.0e9f;
}

void VocalChain::process (juce::dsp::AudioBlock<float> block)
{
    // Flush denormals for the whole chain so feedback paths (reverb tail, envelope
    // followers) never fall into the ~100x-slower denormal range — and so the DSP
    // behaves identically whether or not the host/test harness set FTZ itself.
    juce::ScopedNoDenormals noDenormals;

    if (settings.bypass)
    {
        inLevelDb.store (-100.0f);
        outLevelDb.store (-100.0f);
        grDb.store (0.0f);
        return;
    }

    updateFilterCoefficients();

    juce::dsp::ProcessContextReplacing<float> context (block);

    const float inPeak = blockPeak (block);

    inputGain.process (context);

    // Clean-up first: gate silence, then kill hiss in the highs.
    noiseGate.process (block);
    hissKiller.process (block);

    highpass.process (context);

    // The fader is ridden before anything reacts to level, so every stage after it meets the voice where it was set up.
    rider.process (block);

    // Mic modeling (corrective EQ) before the creative EQ shaping.
    micProfile.process (block);

    // The low end is held still before the EQ sets how much of it there should be.
    steady.process (block);

    // Mid/Side encode: HP/EQ/comp/de-ess then run in the M/S domain.
    const bool ms = settings.midSide && block.getNumChannels() == 2;
    if (ms)
        encodeMidSide (block);

    // Dynamic EQ: override the bell gains from each band's side-chain level.
    // Coefficients are written in place (no allocation) and only recomputed when
    // the effective gain actually moves, so the audio thread stays alloc-free.
    using AC = juce::dsp::IIR::ArrayCoefficients<float>;
    const auto toGain = [] (float dB) { return juce::Decibels::decibelsToGain (dB); };
    if (settings.lowMidDyn)
    {
        const float r = computeDynamicReduction (lowMidDetector, lowMidDynEnv, settings.lowMidFreq,
                                                  settings.lowMidDynThreshDb, settings.lowMidDynRangeDb, block);
        const float g = settings.lowMidGainDb - r;
        if (std::abs (g - lowMidDynAppliedGain) > 0.05f)
        {
            dsp::assignBiquad (lowMid.state, AC::makePeakFilter (sampleRate, settings.lowMidFreq,
                                                                 settings.lowMidQ, toGain (g)));
            lowMidDynAppliedGain = g;
        }
    }
    if (settings.presenceDyn)
    {
        const float r = computeDynamicReduction (presenceDetector, presenceDynEnv, settings.presenceFreq,
                                                  settings.presenceDynThreshDb, settings.presenceDynRangeDb, block);
        const float g = settings.presenceGainDb - r;
        if (std::abs (g - presenceDynAppliedGain) > 0.05f)
        {
            dsp::assignBiquad (presence.state, AC::makePeakFilter (sampleRate, settings.presenceFreq,
                                                                   settings.presenceQ, toGain (g)));
            presenceDynAppliedGain = g;
        }
    }

    if (settings.tiltDb != 0.0f)
    {
        // Start the shelves clean when the tilt comes back from 0, so audio they last saw long ago can't ring out.
        if (! tiltActive)
        {
            tiltLow.reset();
            tiltHigh.reset();
            tiltActive = true;
        }
        tiltLow.process (context);
        tiltHigh.process (context);
    }
    else
        tiltActive = false;
    lowShelf.process (context);
    lowMid.process (context);
    presence.process (context);
    air.process (context);

    smoother.process (block);

    const float preCompPeak = blockPeak (block);
    compressor.process (block);
    peakCatcher.process (block);
    const float postCompPeak = blockPeak (block);

    makeupGain.process (context);

    deEsser.process (block);

    if (ms)
        decodeMidSide (block);

    exciter.process (block);
    processSaturation (block);
    doubler.process (block);
    depth.process (block);
    echo.process (block);

    reverb.process (block);

    outputGain.process (context);

    const float outPeak = blockPeak (block);

    // --- Meter ballistics: instant attack, ~11.8 dB/s release. -----------
    const float decayDb = 11.8f * (float) block.getNumSamples() / (float) sampleRate;

    const auto peakDb = [] (float lin) { return juce::Decibels::gainToDecibels (lin, -100.0f); };
    const auto risePeak = [decayDb] (float& ball, float newDb)
    {
        ball = (newDb > ball) ? newDb : juce::jmax (newDb, ball - decayDb);
    };

    risePeak (ballIn,  peakDb (inPeak));
    risePeak (ballOut, peakDb (outPeak));

    const float reductionDb = juce::jlimit (-40.0f, 0.0f,
                                            peakDb (postCompPeak) - peakDb (preCompPeak));
    // For GR, "more negative" is instant, recovery rises back toward 0.
    ballGR = (reductionDb < ballGR) ? reductionDb : juce::jmin (0.0f, ballGR + decayDb);

    inLevelDb.store (ballIn);
    outLevelDb.store (ballOut);
    grDb.store (ballGR);
}

float VocalChain::computeDynamicReduction (juce::dsp::StateVariableTPTFilter<float>& detector,
                                           float& env, float freq, float threshDb, float rangeDb,
                                           juce::dsp::AudioBlock<float> block)
{
    const auto numCh = (int) block.getNumChannels();
    const auto numSamples = (int) block.getNumSamples();

    // The processor chunks oversized buffers, so the prepared scratch always fits.
    jassert (numSamples <= detectScratch.getNumSamples()
             && numCh <= detectScratch.getNumChannels());

    // Side-chain: band-pass a copy of the signal and measure its level.
    for (int ch = 0; ch < numCh; ++ch)
        detectScratch.copyFrom (ch, 0, block.getChannelPointer ((size_t) ch), numSamples);

    detector.setCutoffFrequency (freq);

    juce::dsp::AudioBlock<float> scratch (detectScratch);
    auto sub = scratch.getSubsetChannelBlock (0, (size_t) numCh).getSubBlock (0, (size_t) numSamples);
    juce::dsp::ProcessContextReplacing<float> ctx (sub);
    detector.process (ctx);

    float peak = 0.0f;
    for (int ch = 0; ch < numCh; ++ch)
    {
        const auto* d = detectScratch.getReadPointer (ch);
        for (int n = 0; n < numSamples; ++n)
            peak = juce::jmax (peak, std::abs (d[n]));
    }

    const float levelDb = juce::Decibels::gainToDecibels (peak, -100.0f);
    const float target = juce::jlimit (0.0f, rangeDb, levelDb - threshDb);

    // Smooth across blocks (~60 ms) so the dynamic gain doesn't step.
    const float coeff = std::exp (-((float) numSamples / (float) sampleRate) / 0.06f);
    env = coeff * env + (1.0f - coeff) * target;
    return env;
}

void VocalChain::processSaturation (juce::dsp::AudioBlock<float> block)
{
    switch (settings.osQuality)
    {
        case 1:
        {
            auto up = oversampler2x->processSamplesUp (block);
            peakCatcher.round (up);
            saturator.process (up, 2);
            oversampler2x->processSamplesDown (block);
            break;
        }
        case 2:
        {
            auto up = oversampler4x->processSamplesUp (block);
            peakCatcher.round (up);
            saturator.process (up, 4);
            oversampler4x->processSamplesDown (block);
            break;
        }
        default:
            peakCatcher.round (block);
            saturator.process (block);
            break;
    }
}

void VocalChain::encodeMidSide (juce::dsp::AudioBlock<float> block)
{
    auto* L = block.getChannelPointer (0);
    auto* R = block.getChannelPointer (1);
    for (size_t n = 0; n < block.getNumSamples(); ++n)
    {
        const float m = 0.5f * (L[n] + R[n]);
        const float s = 0.5f * (L[n] - R[n]);
        L[n] = m;
        R[n] = s;
    }
}

void VocalChain::decodeMidSide (juce::dsp::AudioBlock<float> block)
{
    auto* M = block.getChannelPointer (0);
    auto* S = block.getChannelPointer (1);
    for (size_t n = 0; n < block.getNumSamples(); ++n)
    {
        const float l = M[n] + S[n];
        const float r = M[n] - S[n];
        M[n] = l;
        S[n] = r;
    }
}
} // namespace morass
