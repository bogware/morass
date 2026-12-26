#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace morass::dsp
{
/**
    Fast second stage after the compressor, for the dense, even level of a radio vocal.

    A close-miked voice is full of peaks that a vocal compressor can't deal with, of
    two kinds, and both stop it being turned up. Loud syllables get through because
    the compressor's attack is slow enough to keep consonants alive: process() turns
    those down within a fraction of a millisecond and lets go in about 70 ms. Spikes
    a few samples wide stand 10 dB and more over the very cycle they are in, so
    turning the level down only takes the body with them: round() rounds their tips,
    and leaves every sample under its knee exactly as it was.

    How high a peak may stand is set against the voice's own running level, not a
    fixed threshold, so both work the same at any gain. A no-op at 0.
*/
class PeakCatcher
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        amountSmoothed.reset (sampleRate, 0.05);
        amountSmoothed.setCurrentAndTargetValue (amount);
        attack    = coeff (0.25f);
        release   = coeff (70.0f);
        meanCoeff = coeff (400.0f);
        fastCoeff = coeff (30.0f);
        holdSamples = (int) (0.008 * sampleRate);   // bridges one cycle of a low voice, so its waveform isn't followed
        reset();
    }

    void reset()
    {
        mean = fast = outMean = 0.0f;
        gainDb = 0.0f;
        held = 0.0f;
        hold = 0;
    }

    /** @param a 0..1 - from peaks left alone to peaks held about 10 dB over the average. */
    void setAmount (float a)
    {
        amount = juce::jlimit (0.0f, 1.0f, a);
        amountSmoothed.setTargetValue (amount);
    }

    void process (juce::dsp::AudioBlock<float> block)
    {
        if (amount <= 0.0f && ! amountSmoothed.isSmoothing())
            return;

        const auto numCh = block.getNumChannels();
        const auto numSamples = block.getNumSamples();

        for (size_t n = 0; n < numSamples; ++n)
        {
            const float amt = amountSmoothed.getNextValue();

            float power = 0.0f;
            for (size_t ch = 0; ch < numCh; ++ch)
            {
                const float x = block.getChannelPointer (ch)[n];
                power = juce::jmax (power, x * x);
            }

            // The running level only moves while there is a voice, so it is still right when the next phrase starts.
            fast = fastCoeff * fast + (1.0f - fastCoeff) * power;
            if (mean <= 0.0f)
                mean = fast > 1.0e-5f ? fast : 0.0f;
            else if (fast > mean * 0.05f)
                mean = meanCoeff * mean + (1.0f - meanCoeff) * fast;

            float target = 0.0f;
            if (mean > 0.0f && power > mean)
            {
                const float ceilingDb = 20.0f - 9.0f * amt;
                const float over = 4.342945f * std::log (power / mean) - ceilingDb;
                target = juce::jlimit (-18.0f, 0.0f, -over * 0.85f * juce::jmin (1.0f, amt * 4.0f));
            }

            if (target <= held || hold <= 0) { held = target; hold = holdSamples; }
            else                             --hold;

            const float c = held < gainDb ? attack : release;
            gainDb = c * gainDb + (1.0f - c) * held;
            const float gain = std::exp (0.11512925f * gainDb);
            if (fast > mean * 0.05f)
                outMean = meanCoeff * outMean + (1.0f - meanCoeff) * fast * gain * gain;
            for (size_t ch = 0; ch < numCh; ++ch)
                block.getChannelPointer (ch)[n] *= gain;
        }
    }

    /** Rounds what is left of the spikes. Meant to run oversampled, after everything that changes the level. */
    void round (juce::dsp::AudioBlock<float> block) const
    {
        const float amt = amountSmoothed.getCurrentValue();
        if (amt <= 0.0f || outMean <= 1.0e-7f)
            return;

        // Nothing is touched under the knee; above it the wave leans over towards a ceiling it never reaches.
        const float ceiling = std::sqrt (outMean) * std::exp (0.11512925f * (21.0f - 11.0f * amt));
        const float knee = ceiling * 0.6f, room = ceiling - knee;
        for (size_t ch = 0; ch < block.getNumChannels(); ++ch)
        {
            auto* data = block.getChannelPointer (ch);
            for (size_t n = 0; n < block.getNumSamples(); ++n)
            {
                const float mag = std::abs (data[n]);
                if (mag > knee)
                    data[n] = std::copysign (knee + room * std::tanh ((mag - knee) / room), data[n]);
            }
        }
    }

private:
    float coeff (float ms) const { return std::exp (-1.0f / (0.001f * ms * (float) sampleRate)); }

    double sampleRate = 44100.0;
    float amount = 0.0f;
    juce::SmoothedValue<float> amountSmoothed { 0.0f };
    float attack = 0.0f, release = 0.0f, meanCoeff = 0.0f, fastCoeff = 0.0f;
    float mean = 0.0f, fast = 0.0f, outMean = 0.0f, gainDb = 0.0f, held = 0.0f;
    int hold = 0, holdSamples = 0;
};
} // namespace morass::dsp
