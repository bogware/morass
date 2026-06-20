#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>

namespace morass::dsp
{
/**
    Vocal doubler / widener.

    Generates two LFO-modulated short delay taps (left ~18 ms, right ~23 ms, with
    different modulation rates) from a mono sum of the input and mixes them in,
    turning a single take into a wider, thicker stereo double-track. A no-op when
    amount is 0. Adds no reported latency (the dry path is untouched).
*/
class Doubler
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        maxLen = (int) (0.05 * sampleRate) + 4;
        bufL.assign ((size_t) maxLen, 0.0f);
        bufR.assign ((size_t) maxLen, 0.0f);
        updateRates();
        amountSmoothed.reset (spec.sampleRate, 0.02);
        amountSmoothed.setCurrentAndTargetValue (amount);
        reset();
    }

    void reset()
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        pos = 0;
        phaseL = 0.0f;
        phaseR = 1.0f;
    }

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
        float* L = block.getChannelPointer (0);
        float* R = (numCh > 1) ? block.getChannelPointer (1) : nullptr;

        const float baseL = 0.018f * (float) sampleRate;
        const float baseR = 0.023f * (float) sampleRate;
        const float depth = 0.003f * (float) sampleRate;
        const float twoPi = juce::MathConstants<float>::twoPi;

        for (int n = 0; n < numSamples; ++n)
        {
            const float amt = amountSmoothed.getNextValue();
            const float inL = L[n];
            const float inR = (R != nullptr) ? R[n] : L[n];
            const float mono = 0.5f * (inL + inR);

            const float dL = readFrac (bufL, baseL + std::sin (phaseL) * depth);
            const float dR = readFrac (bufR, baseR + std::sin (phaseR) * depth);

            bufL[(size_t) pos] = mono;
            bufR[(size_t) pos] = mono;

            L[n] = inL + dL * amt;
            if (R != nullptr)
                R[n] = inR + dR * amt;

            pos = (pos + 1) % maxLen;
            phaseL += incL; if (phaseL > twoPi) phaseL -= twoPi;
            phaseR += incR; if (phaseR > twoPi) phaseR -= twoPi;
        }
    }

private:
    float readFrac (const std::vector<float>& buf, float delaySamples) const
    {
        float rp = (float) pos - delaySamples;
        while (rp < 0.0f) rp += (float) maxLen;
        const int i0 = ((int) rp) % maxLen;
        const int i1 = (i0 + 1) % maxLen;
        const float frac = rp - std::floor (rp);
        return buf[(size_t) i0] + (buf[(size_t) i1] - buf[(size_t) i0]) * frac;
    }

    void updateRates()
    {
        const float twoPi = juce::MathConstants<float>::twoPi;
        incL = twoPi * 0.5f / (float) sampleRate;
        incR = twoPi * 0.7f / (float) sampleRate;
    }

    double sampleRate = 44100.0;
    int maxLen = 1, pos = 0;
    float amount = 0.0f;
    juce::SmoothedValue<float> amountSmoothed { 0.0f };
    float phaseL = 0.0f, phaseR = 1.0f, incL = 0.0f, incR = 0.0f;
    std::vector<float> bufL, bufR;
};
} // namespace morass::dsp
