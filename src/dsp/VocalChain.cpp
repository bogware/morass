#include "dsp/VocalChain.h"

namespace vf
{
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
        return;

    updateFilterCoefficients();

    juce::dsp::ProcessContextReplacing<float> context (block);

    inputGain.process (context);

    highpass.process (context);
    lowShelf.process (context);
    lowMid.process (context);
    presence.process (context);
    air.process (context);

    compressor.process (context);
    makeupGain.process (context);

    deEsser.process (block);
    saturator.process (block);

    reverb.process (context);

    outputGain.process (context);
}
} // namespace vf
