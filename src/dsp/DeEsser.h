#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>

namespace morass::dsp
{
/**
    Split-band de-esser.

    Uses a Linkwitz-Riley crossover to separate the sibilant high band from the
    rest of the signal, follows the high-band envelope, and applies downward gain
    reduction to that band only when it exceeds the threshold. The low band passes
    through untouched, so de-essing never dulls the overall tone — it only tames
    harsh "s"/"t"/"sh" transients.
*/
class DeEsser
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        crossover.prepare (spec);
        crossover.setCutoffFrequency (frequency);

        envelope.assign (spec.numChannels, 0.0f);
        channelPtrs.resize (spec.numChannels);
        thresholdSmoothed.reset (sampleRate, 0.02);
        amountSmoothed.reset (sampleRate, 0.02);
        amountSmoothed.setCurrentAndTargetValue (amount);
        updateDetectorCoefficients();
    }

    void reset()
    {
        crossover.reset();
        std::fill (envelope.begin(), envelope.end(), 0.0f);
    }

    void setFrequency (float hz)
    {
        frequency = hz;
        crossover.setCutoffFrequency (hz);
    }

    void setThresholdDb (float dB) { thresholdSmoothed.setTargetValue (dB); }

    /** @param a 0..1 — how aggressively sibilance above threshold is reduced. */
    void setAmount (float a)
    {
        amount = juce::jlimit (0.0f, 1.0f, a);
        amountSmoothed.setTargetValue (amount);
    }

    void process (juce::dsp::AudioBlock<float> block)
    {
        const auto numChannels = block.getNumChannels();
        const auto numSamples  = block.getNumSamples();

        for (size_t ch = 0; ch < numChannels; ++ch)
            channelPtrs[ch] = block.getChannelPointer (ch);

        for (size_t n = 0; n < numSamples; ++n)
        {
            const float thresholdDb = thresholdSmoothed.getNextValue();
            const float amt         = amountSmoothed.getNextValue();

            for (size_t ch = 0; ch < numChannels; ++ch)
            {
                float low = 0.0f, high = 0.0f;
                crossover.processSample ((int) ch, channelPtrs[ch][n], low, high);

                const float rectified = std::abs (high);
                float& env = envelope[ch];
                const float coeff = (rectified > env) ? attackCoeff : releaseCoeff;
                env = coeff * env + (1.0f - coeff) * rectified;

                const float levelDb = juce::Decibels::gainToDecibels (env + 1.0e-9f);
                float gain = 1.0f;

                if (levelDb > thresholdDb)
                {
                    const float overDb     = levelDb - thresholdDb;
                    const float reductionDb = -overDb * amt;
                    gain = juce::Decibels::decibelsToGain (reductionDb);
                }

                channelPtrs[ch][n] = low + high * gain;
            }
        }
    }

private:
    void updateDetectorCoefficients()
    {
        const float attackMs  = 1.0f;
        const float releaseMs = 60.0f;
        attackCoeff  = std::exp (-1.0f / (0.001f * attackMs  * (float) sampleRate));
        releaseCoeff = std::exp (-1.0f / (0.001f * releaseMs * (float) sampleRate));
    }

    double sampleRate = 44100.0;
    float frequency   = 6500.0f;
    float amount      = 0.5f;
    float attackCoeff = 0.0f;
    float releaseCoeff = 0.0f;

    juce::dsp::LinkwitzRileyFilter<float> crossover;
    juce::SmoothedValue<float> thresholdSmoothed { -24.0f };
    juce::SmoothedValue<float> amountSmoothed { 0.5f };
    std::vector<float>  envelope;
    std::vector<float*> channelPtrs;
};
} // namespace morass::dsp
