#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>

namespace morass::dsp
{
/**
    Holds a voice's low end still while the speaker moves on and off the microphone.

    Close to a directional microphone the lows swell, and a hand's breadth further back
    they are gone, so one phrase booms and the next is thin. No fixed equaliser can put
    both right. This weighs the chest of the voice (under about 230 Hz) against its body
    (250 Hz to 1 kHz) over a few words, learns what is usual for this voice, and moves the
    chest back towards that: at most 7 dB down and 4 dB up.

    It follows the balance and never the loudness, so it acts alike on a quiet take and a
    loud one, and it leaves the voice as it found it until it has heard half a second of it.
*/
class Steady
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        channels = juce::jmin ((size_t) 2, (size_t) spec.numChannels);
        chest.set (230.0f, 0.707f, sampleRate);
        rumble.set (60.0f, 0.707f, sampleRate);
        bodyHigh.set (250.0f, 0.707f, sampleRate);
        bodyLow.set (1000.0f, 0.707f, sampleRate);
        attack  = coeff (40.0f);
        release = coeff (260.0f);
        moveSmooth = coeff (90.0f);
        amountSmoothed.reset (sampleRate, 0.05);
        amountSmoothed.setCurrentAndTargetValue (amount);
        reset();
    }

    void reset()
    {
        state.fill ({});
        chestPower = bodyPower = loudest = 0.0f;
        usual = move = wanted = 0.0f;
        heard = 0;
        tick = 0;
    }

    /** @param a 0..1 - how much of the wandering is taken out. */
    void setAmount (float a)
    {
        amount = juce::jlimit (0.0f, 1.0f, a);
        amountSmoothed.setTargetValue (amount);
    }

    void process (juce::dsp::AudioBlock<float> block)
    {
        if (amount <= 0.0f && ! amountSmoothed.isSmoothing())
            return;

        const auto numCh = juce::jmin (channels, block.getNumChannels());
        const auto numSamples = block.getNumSamples();

        for (size_t n = 0; n < numSamples; ++n)
        {
            const float amt = amountSmoothed.getNextValue();
            std::array<float, 2> low {}, edge {};
            float lowPower = 0.0f, midPower = 0.0f;
            for (size_t ch = 0; ch < numCh; ++ch)
            {
                const float x = block.getChannelPointer (ch)[n];
                chest.step (state[4 * ch], x, edge[ch], low[ch]);
                const float l = rumble.highpass (state[4 * ch + 1], low[ch]);
                const float m = bodyLow.lowpass (state[4 * ch + 3], bodyHigh.highpass (state[4 * ch + 2], x));
                lowPower = juce::jmax (lowPower, l * l);
                midPower = juce::jmax (midPower, m * m);
            }
            follow (chestPower, lowPower);
            follow (bodyPower, midPower);

            // The comparison is slow next to audio, so it runs every 32nd sample.
            if (++tick >= 32)
            {
                tick = 0;
                loudest = juce::jmax (bodyPower, loudest * 0.99995f);
                // Only where there is a voice to judge: not in the gaps, and not on a breath or an S.
                if (bodyPower > 1.0e-7f && bodyPower > loudest * 0.02f)
                {
                    const float balance = decibels (chestPower) - decibels (bodyPower);
                    const int half = (int) (0.5 * sampleRate / 32.0), settled = 16 * half;
                    heard = juce::jmin (heard + 1, settled);
                    usual += (balance - usual) / (float) heard;   // a plain average at first, then the last eight seconds
                    wanted = heard < half ? 0.0f : juce::jlimit (-7.0f, 4.0f, usual - balance);
                }
            }

            move = moveSmooth * move + (1.0f - moveSmooth) * wanted;
            // A shelf, made of the filter's low and middle outputs together: the low one alone lags behind the voice and
            // would hardly turn it down.
            const float a = std::exp (0.05756463f * move * amt);
            for (size_t ch = 0; ch < numCh; ++ch)
                block.getChannelPointer (ch)[n] += chest.k * (a - 1.0f) * edge[ch] + (a * a - 1.0f) * low[ch];
        }
    }

private:
    struct State { float ic1 = 0.0f, ic2 = 0.0f; };

    /** Trapezoidal state-variable filter with fixed coefficients. */
    struct Svf
    {
        void set (float f, float q, double rate)
        {
            const float g = std::tan (juce::MathConstants<float>::pi * juce::jmin (f, 0.45f * (float) rate) / (float) rate);
            k = 1.0f / q;
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }
        void step (State& s, float x, float& v1, float& v2) const
        {
            const float v3 = x - s.ic2;
            v1 = a1 * s.ic1 + a2 * v3;
            v2 = s.ic2 + a2 * s.ic1 + a3 * v3;
            s.ic1 = 2.0f * v1 - s.ic1;
            s.ic2 = 2.0f * v2 - s.ic2;
        }
        float lowpass  (State& s, float x) const { float v1, v2; step (s, x, v1, v2); return v2; }
        float highpass (State& s, float x) const { float v1, v2; step (s, x, v1, v2); return x - k * v1 - v2; }
        float k = 1.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    };

    void follow (float& e, float v) const
    {
        const float c = v > e ? attack : release;
        e = c * e + (1.0f - c) * v;
    }
    static float decibels (float power) { return 4.342945f * std::log (power + 1.0e-12f); }
    float coeff (float ms) const { return std::exp (-1.0f / (0.001f * ms * (float) sampleRate)); }

    double sampleRate = 44100.0;
    size_t channels = 2;
    float amount = 0.0f;
    juce::SmoothedValue<float> amountSmoothed { 0.0f };
    Svf chest, rumble, bodyHigh, bodyLow;
    std::array<State, 8> state {};
    float chestPower = 0.0f, bodyPower = 0.0f, loudest = 0.0f;
    float usual = 0.0f, wanted = 0.0f, move = 0.0f;
    float attack = 0.0f, release = 0.0f, moveSmooth = 0.0f;
    int heard = 0, tick = 0;
};
} // namespace morass::dsp
