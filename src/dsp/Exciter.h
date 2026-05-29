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
    }

    void reset() { hp.reset(); }

    void setFrequency (float hz) { frequency = hz; hp.setCutoffFrequency (hz); }
    void setAmount (float a)     { amount = juce::jlimit (0.0f, 1.0f, a); }

    void process (juce::dsp::AudioBlock<float> block)
    {
        if (amount <= 0.0f)
            return;

        const auto numCh = (int) block.getNumChannels();
        const auto numSamples = (int) block.getNumSamples();

        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* data = block.getChannelPointer ((size_t) ch);
            for (int n = 0; n < numSamples; ++n)
            {
                const float x = data[n];
                const float high = hp.processSample (ch, x);
                const float harmonics = std::tanh (high * 4.0f);
                data[n] = x + harmonics * amount * 0.5f;
            }
        }
    }

private:
    juce::dsp::StateVariableTPTFilter<float> hp;
    float frequency = 5000.0f;
    float amount = 0.0f;
};
} // namespace morass::dsp
