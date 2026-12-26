#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>

namespace morass::dsp
{
/**
    Soft-clipping harmonic saturator.

    Adds tube/tape-style warmth via a `tanh` transfer curve. `drive` increases
    the pre-gain into the non-linearity (and is peak-compensated so loudness
    stays roughly constant), while `mix` blends the saturated signal back with
    the dry signal for parallel-style colour.

    Classic is the original curve. It holds the peaks still and lifts everything
    under them, by up to 24 dB, so more than a little of it flattens a voice and
    turns it edgy: good for grit. Warm leaves quiet sound at its own level and
    only rounds what is loud, adds even harmonics as well as odd (as a tube or
    tape does), and passes the range above about 4.5 kHz untouched, so S sounds
    don't turn to fizz.
*/
class Saturator
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        channelPtrs.resize (spec.numChannels);
        lowState.assign (spec.numChannels, 0.0f);
        dcState.assign (spec.numChannels, 0.0f);
        driveSmoothed.reset (sampleRate, 0.02);
        mixSmoothed.reset (sampleRate, 0.02);
    }

    void reset()
    {
        driveSmoothed.setCurrentAndTargetValue (driveSmoothed.getTargetValue());
        mixSmoothed.setCurrentAndTargetValue (mixSmoothed.getTargetValue());
        std::fill (lowState.begin(), lowState.end(), 0.0f);
        std::fill (dcState.begin(), dcState.end(), 0.0f);
    }

    void setWarm (bool shouldBeWarm) { warm = shouldBeWarm; }

    /** @param normalised 0..1 saturation amount. */
    void setDrive (float normalised) { driveSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, normalised)); }

    /** @param normalised 0..1 wet/dry blend. */
    void setMix (float normalised) { mixSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, normalised)); }

    /** @param oversampling how many times the prepared sample rate the block runs at. */
    void process (juce::dsp::AudioBlock<float> block, int oversampling = 1)
    {
        if (warm)
        {
            processWarm (block, oversampling);
            return;
        }

        const auto numChannels = block.getNumChannels();
        const auto numSamples  = block.getNumSamples();

        for (size_t ch = 0; ch < numChannels; ++ch)
            channelPtrs[ch] = block.getChannelPointer (ch);

        for (size_t n = 0; n < numSamples; ++n)
        {
            const float drive = driveSmoothed.getNextValue();
            const float mix   = mixSmoothed.getNextValue();

            // Map 0..1 drive to a pre-gain of 1..16, with peak compensation so
            // the perceived level stays constant as drive increases.
            const float preGain  = 1.0f + drive * 15.0f;
            const float makeUp   = 1.0f / std::tanh (preGain);

            for (size_t ch = 0; ch < numChannels; ++ch)
            {
                const float x   = channelPtrs[ch][n];
                const float wet = std::tanh (x * preGain) * makeUp;
                channelPtrs[ch][n] = x + mix * (wet - x);
            }
        }
    }

private:
    void processWarm (juce::dsp::AudioBlock<float> block, int oversampling)
    {
        const auto numChannels = block.getNumChannels();
        const auto numSamples  = block.getNumSamples();
        const float rate = (float) sampleRate * (float) oversampling;
        const float split = std::exp (-juce::MathConstants<float>::twoPi * 4500.0f / rate);
        const float dc    = std::exp (-juce::MathConstants<float>::twoPi * 12.0f / rate);

        // The curve is off-centre by a fixed bias, which is what makes even harmonics; its slope at rest is divided out.
        constexpr float bias = 0.28f;
        const float rest = std::tanh (bias), slope = 1.0f - rest * rest;

        for (size_t ch = 0; ch < numChannels; ++ch)
            channelPtrs[ch] = block.getChannelPointer (ch);

        for (size_t n = 0; n < numSamples; ++n)
        {
            const float preGain = 0.5f + driveSmoothed.getNextValue() * 4.5f;
            const float mix     = mixSmoothed.getNextValue();

            for (size_t ch = 0; ch < numChannels; ++ch)
            {
                const float x = channelPtrs[ch][n];
                float& low = lowState[ch];
                low = split * low + (1.0f - split) * x;
                float wet = (std::tanh (low * preGain + bias) - rest) / (slope * preGain);
                float& offset = dcState[ch];
                offset = dc * offset + (1.0f - dc) * wet;
                wet -= offset;
                if (std::abs (low) < 1.0e-20f) low = 0.0f;
                if (std::abs (offset) < 1.0e-20f) offset = 0.0f;
                channelPtrs[ch][n] = x + mix * (wet - low);
            }
        }
    }

    bool warm = false;
    std::vector<float> lowState, dcState;
    double sampleRate = 44100.0;
    juce::SmoothedValue<float> driveSmoothed { 0.2f };
    juce::SmoothedValue<float> mixSmoothed   { 0.3f };
    std::vector<float*> channelPtrs;
};
} // namespace morass::dsp
