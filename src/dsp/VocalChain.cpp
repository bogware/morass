#include "dsp/VocalChain.h"

namespace vf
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
    sampleRate = spec.sampleRate;

    for (auto* gain : { &inputGain, &makeupGain, &outputGain })
        gain->setRampDurationSeconds (0.02);

    inputGain.prepare (spec);
    makeupGain.prepare (spec);
    outputGain.prepare (spec);

    highpass.prepare (spec);
    lowShelf.prepare (spec);
    lowMid.prepare (spec);
    presence.prepare (spec);
    air.prepare (spec);

    compressor.prepare (spec);
    deEsser.prepare (spec);
    saturator.prepare (spec);
    reverb.prepare (spec);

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
    lowShelf.reset();
    lowMid.reset();
    presence.reset();
    air.reset();
    compressor.reset();
    deEsser.reset();
    saturator.reset();
    reverb.reset();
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
        || newSettings.presenceFreq != settings.presenceFreq
        || newSettings.presenceGainDb != settings.presenceGainDb
        || newSettings.presenceQ    != settings.presenceQ
        || newSettings.airFreq      != settings.airFreq
        || newSettings.airGainDb    != settings.airGainDb;

    settings = newSettings;

    // Cheap per-block setters.
    inputGain.setGainDecibels (settings.inputGainDb);
    outputGain.setGainDecibels (settings.outputGainDb);
    makeupGain.setGainDecibels (settings.compMakeupDb);

    compressor.setThreshold (settings.compThreshDb);
    compressor.setRatio     (settings.compRatio);
    compressor.setAttack    (settings.compAttackMs);
    compressor.setRelease   (settings.compReleaseMs);

    deEsser.setFrequency   (settings.deEssFreq);
    deEsser.setThresholdDb (settings.deEssThreshDb);
    deEsser.setAmount      (settings.deEssAmount);

    saturator.setDrive (settings.satDrive);
    saturator.setMix   (settings.satMix);

    juce::Reverb::Parameters rp;
    rp.wetLevel   = settings.reverbMix;
    rp.dryLevel   = 1.0f - settings.reverbMix;
    rp.roomSize   = settings.reverbSize;
    rp.damping    = settings.reverbDamping;
    rp.width      = settings.reverbWidth;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
}

void VocalChain::updateFilterCoefficients()
{
    if (! filtersDirty)
        return;

    const auto toGain = [] (float dB) { return juce::Decibels::decibelsToGain (dB); };

    *highpass.state = *Coefficients::makeHighPass (sampleRate, settings.hpFreq);
    *lowShelf.state = *Coefficients::makeLowShelf (sampleRate, settings.lowShelfFreq,
                                                   0.707f, toGain (settings.lowShelfGainDb));
    *lowMid.state   = *Coefficients::makePeakFilter (sampleRate, settings.lowMidFreq,
                                                     settings.lowMidQ, toGain (settings.lowMidGainDb));
    *presence.state = *Coefficients::makePeakFilter (sampleRate, settings.presenceFreq,
                                                     settings.presenceQ, toGain (settings.presenceGainDb));
    *air.state      = *Coefficients::makeHighShelf (sampleRate, settings.airFreq,
                                                    0.707f, toGain (settings.airGainDb));

    filtersDirty = false;
}

void VocalChain::process (juce::dsp::AudioBlock<float> block)
{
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

    highpass.process (context);
    lowShelf.process (context);
    lowMid.process (context);
    presence.process (context);
    air.process (context);

    const float preCompPeak = blockPeak (block);
    compressor.process (context);
    const float postCompPeak = blockPeak (block);

    makeupGain.process (context);

    deEsser.process (block);
    saturator.process (block);

    reverb.process (context);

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
} // namespace vf
