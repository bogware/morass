#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>

namespace morass::dsp
{
/**
    High-frequency harmonic exciter ("air").

    Isolates the highs with a high-pass, runs them through a soft non-linearity to
    synthesise upper harmonics, and mixes that back in. Distinct from the chain's
    `tanh` saturation: this adds sparkle/sheen at the very top rather than overall
    warmth. A no-op when amount is 0.
*/
class Exciter
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        hp.prepare (spec);
        hp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        hp.setCutoffFrequency (frequency);
        hp.setResonance (0.7f);
        amountSmoothed.reset (spec.sampleRate, 0.02);
        amountSmoothed.setCurrentAndTargetValue (amount);
    }

    void reset() { hp.reset(); }

    void setFrequency (float hz) { frequency = hz; hp.setCutoffFrequency (hz); }
    void setAmount (float a)
    {
        amount = juce::jlimit (0.0f, 1.0f, a);
        amountSmoothed.setTargetValue (amount);
    }

    void process (juce::dsp::AudioBlock<float> block)
    {
        if (amount <= 0.0f && ! amountSmoothed.isSmoothing())
            return;

        const auto numCh = (int) block.getNumChannels();
        const auto numSamples = (int) block.getNumSamples();

        for (int n = 0; n < numSamples; ++n)
        {
            const float amt = amountSmoothed.getNextValue();
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto* data = block.getChannelPointer ((size_t) ch);
                const float x = data[n];
                const float high = hp.processSample (ch, x);
                const float harmonics = std::tanh (high * 4.0f);
                data[n] = x + harmonics * amt * 0.5f;
            }
        }
    }

private:
    juce::dsp::StateVariableTPTFilter<float> hp;
    juce::SmoothedValue<float> amountSmoothed { 0.0f };
    float frequency = 5000.0f;
    float amount = 0.0f;
};
} // namespace morass::dsp
