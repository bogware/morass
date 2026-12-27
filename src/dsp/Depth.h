#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>

namespace morass::dsp
{
/**
    The room close round a singer, without a reverb's tail: a handful of early
    reflections, different on each side, all over within a tenth of a second.
    It gives a dry voice body, width and distance, and leaves the words alone,
    since nothing is still ringing when the next one starts.

    The reflections have no low end, so they don't thicken into mud, and are
    dull, as a room's are. A no-op at 0.
*/
class Depth
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        length = (int) (0.12 * sampleRate) + 4;
        line.assign ((size_t) length, 0.0f);
        for (int side = 0; side < 2; ++side)
        {
            for (int t = 0; t < numTaps; ++t)
                taps[side][t] = juce::roundToInt (times[side][t] * 0.001 * sampleRate);
            for (int a = 0; a < 2; ++a)
                diffusers[side][a].assign ((size_t) juce::jmax (1, juce::roundToInt (diffuserMs[side][a] * 0.001 * sampleRate)), 0.0f);
        }
        const auto coeff = [this] (float hz) { return std::exp (-juce::MathConstants<float>::twoPi * hz / (float) sampleRate); };
        lowCoeff  = coeff (260.0f);
        highCoeff = coeff (5200.0f);
        amountSmoothed.reset (sampleRate, 0.05);
        reset();
    }

    void reset()
    {
        std::fill (line.begin(), line.end(), 0.0f);
        for (auto& side : diffusers)
            for (auto& d : side)
                std::fill (d.begin(), d.end(), 0.0f);
        for (auto& side : diffuserPos)
            side[0] = side[1] = 0;
        low[0] = low[1] = high = 0.0f;
        pos = 0;
        amountSmoothed.setCurrentAndTargetValue (amountSmoothed.getTargetValue());
    }

    /** @param amount 0..1; at 1 the room sits about 5 dB under the voice. */
    void setAmount (float amount) { amountSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, amount)); }

    void process (juce::dsp::AudioBlock<float> block)
    {
        if (amountSmoothed.getTargetValue() <= 0.0f && ! amountSmoothed.isSmoothing())
            return;

        float* out[2] { block.getChannelPointer (0),
                        block.getNumChannels() > 1 ? block.getChannelPointer (1) : nullptr };

        for (size_t n = 0; n < block.getNumSamples(); ++n)
        {
            const float amount = amountSmoothed.getNextValue();
            float x = out[1] != nullptr ? 0.5f * (out[0][n] + out[1][n]) : out[0][n];

            for (auto& state : low)   // two gentle low cuts, then a top cut
            {
                state = lowCoeff * state + (1.0f - lowCoeff) * x;
                if (std::abs (state) < 1.0e-20f) state = 0.0f;
                x -= state;
            }
            high = highCoeff * high + (1.0f - highCoeff) * x;
            if (std::abs (high) < 1.0e-20f) high = 0.0f;
            line[(size_t) pos] = high;

            float wet[2];
            for (int side = 0; side < 2; ++side)
            {
                float sum = 0.0f;
                for (int t = 0; t < numTaps; ++t)
                {
                    int from = pos - taps[side][t];
                    if (from < 0) from += length;
                    sum += gains[t] * line[(size_t) from];
                }
                for (int a = 0; a < 2; ++a)
                    sum = diffuse (diffusers[side][a], diffuserPos[side][a], sum);
                wet[side] = sum;
            }
            pos = (pos + 1) % length;

            if (out[1] != nullptr)
            {
                out[0][n] += amount * wet[0];
                out[1][n] += amount * wet[1];
            }
            else
                out[0][n] += 0.5f * amount * (wet[0] + wet[1]);
        }
    }

private:
    static float diffuse (std::vector<float>& buffer, int& at, float x)
    {
        const float held = buffer[(size_t) at];
        const float in = x + 0.5f * held;
        buffer[(size_t) at] = std::abs (in) < 1.0e-20f ? 0.0f : in;
        at = (at + 1) % (int) buffer.size();
        return held - 0.5f * in;
    }

    static constexpr int numTaps = 6;
    static constexpr float times[2][numTaps] { { 11.3f, 19.7f, 27.1f, 37.9f, 49.3f, 63.7f },
                                               { 14.1f, 22.9f, 32.3f, 42.1f, 55.7f, 70.9f } };
    static constexpr float gains[numTaps] { 0.46f, -0.40f, 0.34f, 0.27f, -0.21f, 0.15f };
    static constexpr float diffuserMs[2][2] { { 3.1f, 7.3f }, { 3.7f, 6.7f } };

    double sampleRate = 44100.0;
    std::vector<float> line, diffusers[2][2];
    int diffuserPos[2][2] {}, taps[2][numTaps] {};
    int length = 4, pos = 0;
    float low[2] {}, high = 0.0f, lowCoeff = 0.0f, highCoeff = 0.0f;
    juce::SmoothedValue<float> amountSmoothed { 0.0f };
};
} // namespace morass::dsp
