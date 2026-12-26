#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>

namespace morass::dsp
{
/**
    Vocal echo that stays out of the way: a dark, wide repeat, ducked while the
    voice is speaking and rising into the gaps. Depth without the wash that a
    reverb loud enough to do the same job leaves over the words.

    The right side repeats a little later than the left. A no-op when mix is 0.
*/
class Echo
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        maxLen = (int) (0.95 * sampleRate) + 4;
        for (auto& line : lines)
            line.assign ((size_t) maxLen, 0.0f);
        mixSmoothed.reset (sampleRate, 0.05);
        feedbackSmoothed.reset (sampleRate, 0.05);
        delaySmoothed.reset (sampleRate, 0.15);
        lowCoeff  = std::exp (-juce::MathConstants<float>::twoPi * 3200.0f / (float) sampleRate);
        highCoeff = std::exp (-juce::MathConstants<float>::twoPi * 280.0f / (float) sampleRate);
        attack  = std::exp (-1.0f / (0.010f * (float) sampleRate));
        release = std::exp (-1.0f / (0.220f * (float) sampleRate));
        reset();
    }

    void reset()
    {
        for (auto& line : lines)
            std::fill (line.begin(), line.end(), 0.0f);
        for (int i = 0; i < 2; ++i)
            low[i] = lowCut[i] = 0.0f;
        env = 0.0f;
        pos = 0;
        mixSmoothed.setCurrentAndTargetValue (mixSmoothed.getTargetValue());
        feedbackSmoothed.setCurrentAndTargetValue (feedbackSmoothed.getTargetValue());
        delaySmoothed.setCurrentAndTargetValue (delaySmoothed.getTargetValue());
    }

    /** @param mix 0..1, @param ms 40..800, @param feedback 0..0.7 */
    void setParameters (float mix, float ms, float feedback)
    {
        mixSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, mix));
        feedbackSmoothed.setTargetValue (juce::jlimit (0.0f, 0.7f, feedback));
        delaySmoothed.setTargetValue (juce::jlimit (0.04f, 0.8f, ms * 0.001f) * (float) sampleRate);
    }

    void process (juce::dsp::AudioBlock<float> block)
    {
        if (mixSmoothed.getTargetValue() <= 0.0f && ! mixSmoothed.isSmoothing())
            return;

        const auto numSamples = block.getNumSamples();
        float* L = block.getChannelPointer (0);
        float* R = block.getNumChannels() > 1 ? block.getChannelPointer (1) : nullptr;

        for (size_t n = 0; n < numSamples; ++n)
        {
            const float mix = mixSmoothed.getNextValue();
            const float fb = feedbackSmoothed.getNextValue();
            const float delay = delaySmoothed.getNextValue();
            const float dry = R != nullptr ? 0.5f * (L[n] + R[n]) : L[n];

            const float mag = std::abs (dry);
            const float c = mag > env ? attack : release;
            env = c * env + (1.0f - c) * mag;
            // From nothing at -40 dBFS to about 10 dB of ducking when the voice is up.
            const float duck = 1.0f / (1.0f + 22.0f * juce::jmax (0.0f, env - 0.01f));

            float out[2];
            for (int i = 0; i < 2; ++i)
            {
                const float tap = read (lines[i], i == 0 ? delay : delay * 1.035f);
                low[i] = lowCoeff * low[i] + (1.0f - lowCoeff) * tap;            // dark
                lowCut[i] = highCoeff * lowCut[i] + (1.0f - highCoeff) * low[i]; // and thin underneath
                out[i] = low[i] - lowCut[i];
                if (std::abs (low[i]) < 1.0e-20f) low[i] = 0.0f;
                if (std::abs (lowCut[i]) < 1.0e-20f) lowCut[i] = 0.0f;
            }
            // Repeats cross over, so they widen as they fade.
            lines[0][(size_t) pos] = dry + fb * out[1];
            lines[1][(size_t) pos] = dry + fb * out[0];
            pos = (pos + 1) % maxLen;

            if (R != nullptr)
            {
                L[n] += out[0] * mix * duck;
                R[n] += out[1] * mix * duck;
            }
            else
                L[n] += 0.5f * (out[0] + out[1]) * mix * duck;
        }
    }

private:
    float read (const std::vector<float>& line, float delaySamples) const
    {
        float rp = (float) pos - juce::jmin (delaySamples, (float) (maxLen - 3));
        while (rp < 0.0f) rp += (float) maxLen;
        const int i0 = ((int) rp) % maxLen, i1 = (i0 + 1) % maxLen;
        const float frac = rp - std::floor (rp);
        return line[(size_t) i0] + (line[(size_t) i1] - line[(size_t) i0]) * frac;
    }

    double sampleRate = 44100.0;
    std::vector<float> lines[2];
    int maxLen = 4, pos = 0;
    float low[2] {}, lowCut[2] {};
    float lowCoeff = 0.0f, highCoeff = 0.0f, attack = 0.0f, release = 0.0f, env = 0.0f;
    juce::SmoothedValue<float> mixSmoothed { 0.0f }, feedbackSmoothed { 0.2f }, delaySmoothed { 15000.0f };
};
} // namespace morass::dsp
