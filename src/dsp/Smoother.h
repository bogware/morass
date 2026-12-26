#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>

namespace morass::dsp
{
/**
    Tames honk and glare: the build-ups that make a voice nasal (about 700 Hz to
    1.5 kHz) or harsh (2 to 6 kHz), only while they are there.

    Each band is weighed against the body of the same voice (180 Hz to 1 kHz), never
    against a fixed threshold, so it acts alike on a quiet take and a loud one. The
    line a band may reach is the balance measured on a finished, well-liked lead
    vocal: where its bands sit for all but the brightest quarter of the time. A voice
    under that line isn't touched. One over it has the excess taken off, at most
    9 dB, from a band-pass in parallel, so a band at rest changes nothing at all.
*/
class Smoother
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        channels = juce::jmin ((size_t) 2, (size_t) spec.numChannels);
        for (size_t b = 0; b < numBands; ++b)
            bandFilter[b].set (centres[b], bandQ, sampleRate);
        bodyHigh.set (180.0f, 0.707f, sampleRate);
        bodyLow.set (1000.0f, 0.707f, sampleRate);
        levelAttack  = coeff (8.0f);
        levelRelease = coeff (90.0f);
        bodyAttack   = coeff (10.0f);
        bodyRelease  = coeff (250.0f);
        cutSmooth    = coeff (15.0f);
        amountSmoothed.reset (sampleRate, 0.05);
        amountSmoothed.setCurrentAndTargetValue (amount);
        reset();
    }

    void reset()
    {
        for (auto& ch : bandState) ch.fill ({});
        bodyState.fill ({});
        level.fill (0.0f);
        cut.fill (0.0f);
        wanted.fill (0.0f);
        body = 0.0f;
        tick = 0;
    }

    /** @param a 0..1 - how much of a build-up is taken away. */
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
        std::array<std::array<float, numBands>, 2> band {};

        for (size_t n = 0; n < numSamples; ++n)
        {
            const float amt = amountSmoothed.getNextValue();

            float bodyPower = 0.0f;
            for (size_t ch = 0; ch < numCh; ++ch)
            {
                const float x = block.getChannelPointer (ch)[n];
                const float v = bodyLow.lowpass (bodyState[2 * ch + 1], bodyHigh.highpass (bodyState[2 * ch], x));
                bodyPower = juce::jmax (bodyPower, v * v);
            }
            follow (body, bodyPower, bodyAttack, bodyRelease);

            for (size_t b = 0; b < numBands; ++b)
            {
                float power = 0.0f;
                for (size_t ch = 0; ch < numCh; ++ch)
                {
                    band[ch][b] = bandFilter[b].bandpass (bandState[ch][b], block.getChannelPointer (ch)[n]);
                    power = juce::jmax (power, band[ch][b] * band[ch][b]);
                }
                follow (level[b], power, levelAttack, levelRelease);
            }

            // The comparison is slow next to audio, so it runs every 16th sample.
            if (++tick >= 16)
            {
                tick = 0;
                const float bodyDb = decibels (body);
                for (size_t b = 0; b < numBands; ++b)
                    wanted[b] = bodyDb < -65.0f ? 0.0f
                                                : juce::jlimit (0.0f, maxCutDb, decibels (level[b]) - bodyDb - line[b]);
            }

            for (size_t b = 0; b < numBands; ++b)
            {
                cut[b] = cutSmooth * cut[b] + (1.0f - cutSmooth) * wanted[b];
                if (cut[b] < 0.01f)
                    continue;
                // Neighbouring bands overlap, so each takes a little under its own share.
                const float take = 0.75f * (1.0f - std::exp (-0.11512925f * cut[b] * amt));
                for (size_t ch = 0; ch < numCh; ++ch)
                    block.getChannelPointer (ch)[n] -= take * band[ch][b];
            }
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
        float bandpass (State& s, float x) const { float v1, v2; step (s, x, v1, v2); return k * v1; }
        float lowpass  (State& s, float x) const { float v1, v2; step (s, x, v1, v2); return v2; }
        float highpass (State& s, float x) const { float v1, v2; step (s, x, v1, v2); return x - k * v1 - v2; }
        float k = 1.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    };

    static void follow (float& e, float v, float attack, float release)
    {
        const float c = v > e ? attack : release;
        e = c * e + (1.0f - c) * v;
    }
    static float decibels (float power) { return 4.342945f * std::log (power + 1.0e-12f); }
    float coeff (float ms) const { return std::exp (-1.0f / (0.001f * ms * (float) sampleRate)); }

    static constexpr size_t numBands = 7;
    static constexpr float bandQ = 2.2f, maxCutDb = 9.0f;
    static constexpr std::array<float, numBands> centres { 720.0f, 1030.0f, 1480.0f, 2120.0f, 3030.0f, 4340.0f, 6200.0f };
    static constexpr std::array<float, numBands> line    { -8.5f,  -9.0f,   -10.2f,  -10.6f,  -12.3f,  -13.9f,  -14.0f };

    double sampleRate = 44100.0;
    size_t channels = 2;
    float amount = 0.0f;
    juce::SmoothedValue<float> amountSmoothed { 0.0f };
    std::array<Svf, numBands> bandFilter;
    Svf bodyHigh, bodyLow;
    std::array<std::array<State, numBands>, 2> bandState {};
    std::array<State, 4> bodyState {};
    std::array<float, numBands> level {}, cut {}, wanted {};
    float body = 0.0f;
    float levelAttack = 0.0f, levelRelease = 0.0f, bodyAttack = 0.0f, bodyRelease = 0.0f, cutSmooth = 0.0f;
    int tick = 0;
};
} // namespace morass::dsp
