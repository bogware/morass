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
*/
class Saturator
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        channelPtrs.resize (spec.numChannels);
        driveSmoothed.reset (sampleRate, 0.02);
        mixSmoothed.reset (sampleRate, 0.02);
    }

    void reset()
    {
        driveSmoothed.setCurrentAndTargetValue (driveSmoothed.getTargetValue());
        mixSmoothed.setCurrentAndTargetValue (mixSmoothed.getTargetValue());
    }

    /** @param normalised 0..1 saturation amount. */
    void setDrive (float normalised) { driveSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, normalised)); }

    /** @param normalised 0..1 wet/dry blend. */
    void setMix (float normalised) { mixSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, normalised)); }

    void process (juce::dsp::AudioBlock<float> block)
    {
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
    double sampleRate = 44100.0;
    juce::SmoothedValue<float> driveSmoothed { 0.2f };
    juce::SmoothedValue<float> mixSmoothed   { 0.3f };
    std::vector<float*> channelPtrs;
};
} // namespace morass::dsp
