#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <array>
#include <cmath>

namespace morass::dsp
{
/**
    A small 4-line feedback delay network (FDN) reverb with a Hadamard feedback
    matrix and per-line damping. Produces a denser, more "hall"-like tail than the
    Schroeder/Freeverb design. Outputs wet signal only; dry/wet mixing and
    pre-delay are handled by ReverbEngine.
*/
class FdnReverb
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        const double scale = sampleRate / 44100.0;
        const std::array<int, 4> baseLen { 1187, 1356, 1601, 1789 };

        for (int i = 0; i < 4; ++i)
        {
            len[i] = juce::jmax (1, (int) std::round (baseLen[(size_t) i] * scale));
            ring[i].assign ((size_t) len[i], 0.0f);
            pos[i] = 0;
            dampState[i] = 0.0f;
        }
        reset();
    }

    void reset()
    {
        for (int i = 0; i < 4; ++i)
        {
            std::fill (ring[i].begin(), ring[i].end(), 0.0f);
            dampState[i] = 0.0f;
            pos[i] = 0;
        }
    }

    void setSize (float s)    { fbGain = 0.70f + juce::jlimit (0.0f, 1.0f, s) * 0.29f; }
    void setDamping (float d) { dampCoeff = juce::jlimit (0.0f, 0.95f, d); }

    /** Replaces the block contents with the wet (reverberated) signal. */
    void process (juce::dsp::AudioBlock<float> block)
    {
        const auto numCh = (int) block.getNumChannels();
        const auto numSamples = (int) block.getNumSamples();

        float* L = block.getChannelPointer (0);
        float* R = (numCh > 1) ? block.getChannelPointer (1) : nullptr;

        for (int n = 0; n < numSamples; ++n)
        {
            const float monoIn = (R != nullptr) ? 0.5f * (L[n] + R[n]) : L[n];

            const float a = ring[0][(size_t) pos[0]];
            const float b = ring[1][(size_t) pos[1]];
            const float c = ring[2][(size_t) pos[2]];
            const float d = ring[3][(size_t) pos[3]];

            // Normalised 4x4 Hadamard mix (orthonormal -> energy preserving).
            const float o0 = 0.5f * ( a + b + c + d);
            const float o1 = 0.5f * ( a - b + c - d);
            const float o2 = 0.5f * ( a + b - c - d);
            const float o3 = 0.5f * ( a - b - c + d);
            const float o[4] = { o0, o1, o2, o3 };

            for (int i = 0; i < 4; ++i)
            {
                float fb = o[i] * fbGain;
                dampState[i] = (1.0f - dampCoeff) * fb + dampCoeff * dampState[i];
                // Belt-and-suspenders denormal flush for the recursive accumulator,
                // so a silent tail decays cleanly to zero even without FTZ.
                if (std::abs (dampState[i]) < 1.0e-25f)
                    dampState[i] = 0.0f;
                ring[i][(size_t) pos[i]] = monoIn + dampState[i];
                pos[i] = (pos[i] + 1) % len[i];
            }

            const float wetL = 0.5f * (a + c);
            const float wetR = 0.5f * (b + d);

            if (R != nullptr) { L[n] = wetL; R[n] = wetR; }
            else              { L[n] = 0.5f * (wetL + wetR); }
        }
    }

private:
    double sampleRate = 44100.0;
    std::array<std::vector<float>, 4> ring;
    std::array<int, 4> len { 1, 1, 1, 1 };
    std::array<int, 4> pos { 0, 0, 0, 0 };
    std::array<float, 4> dampState { 0, 0, 0, 0 };
    float fbGain = 0.85f;
    float dampCoeff = 0.5f;
};

//==============================================================================
/**
    Selectable reverb with pre-delay and a unified dry/wet mix.

    Algorithms:
      0 = Room  (Freeverb voicing, smaller/tighter)
      1 = Plate (Freeverb voicing, brighter/denser)
      2 = Hall  (the FDN above)

    All algorithms run wet-only internally; ReverbEngine pre-delays the wet feed
    and performs the final mix, so pre-delay and mix behave identically regardless
    of algorithm.
*/
class ReverbEngine
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        numChannels = (int) spec.numChannels;

        juceReverb.prepare (spec);
        fdn.prepare (spec);

        maxPredelay = (int) (0.1 * sampleRate) + 1;
        predelay.assign ((size_t) numChannels, std::vector<float> ((size_t) maxPredelay, 0.0f));
        ppos = 0;

        dryBuffer.setSize (numChannels, (int) spec.maximumBlockSize);
        lowCutState.assign ((size_t) numChannels, { 0.0f, 0.0f });
        duckAttack  = std::exp (-1.0f / (0.010f * (float) sampleRate));
        duckRelease = std::exp (-1.0f / (0.250f * (float) sampleRate));
        reset();
    }

    void reset()
    {
        juceReverb.reset();
        fdn.reset();
        for (auto& line : predelay)
            std::fill (line.begin(), line.end(), 0.0f);
        ppos = 0;
        for (auto& state : lowCutState)
            state = { 0.0f, 0.0f };
        duckEnv = 0.0f;
    }

    /** @param lowCutHz keeps the voice's low end out of the wet signal (20 is off).
        @param duck 0..1 turns the wet signal down while the voice speaks, by up to about 10 dB. */
    void setShape (float lowCutHz, float duck)
    {
        lowCutOn = lowCutHz > 20.5f;
        lowCutCoeff = std::exp (-juce::MathConstants<float>::twoPi * lowCutHz / (float) sampleRate);
        duckAmt = juce::jlimit (0.0f, 1.0f, duck);
    }

    void setParameters (float mix, float size, float damping, float width,
                        float predelayMs, int algorithm)
    {
        wetMix = juce::jlimit (0.0f, 1.0f, mix);
        widthAmt = juce::jlimit (0.0f, 1.0f, width);
        algo = juce::jlimit (0, 2, algorithm);
        predelaySamples = juce::jlimit (0, maxPredelay - 1,
                                        (int) std::round (predelayMs * 0.001 * sampleRate));

        if (algo == 2)
        {
            fdn.setSize (size);
            fdn.setDamping (damping);
        }
        else
        {
            juce::Reverb::Parameters p;
            p.wetLevel = 1.0f;   // wet-only; ReverbEngine does the mix
            p.dryLevel = 0.0f;
            p.width    = widthAmt;
            p.freezeMode = 0.0f;
            if (algo == 0) { p.roomSize = size * 0.7f;        p.damping = damping; }
            else           { p.roomSize = 0.2f + size * 0.5f; p.damping = damping * 0.4f; }
            juceReverb.setParameters (p);
        }
    }

    void process (juce::dsp::AudioBlock<float> block)
    {
        if (wetMix <= 0.0f)
            return;   // fully dry — leave the block untouched, skip the engine.

        const auto numCh = (int) block.getNumChannels();
        const auto numSamples = (int) block.getNumSamples();

        // The processor chunks oversized buffers, so the prepared dry buffer fits.
        jassert (numSamples <= dryBuffer.getNumSamples()
                 && numCh <= dryBuffer.getNumChannels());

        // Keep the dry signal for the final mix.
        for (int ch = 0; ch < numCh; ++ch)
            dryBuffer.copyFrom (ch, 0, block.getChannelPointer ((size_t) ch), numSamples);

        applyPredelay (block);
        if (lowCutOn)
            applyLowCut (block);

        if (algo == 2)
        {
            fdn.process (block);
            if (numCh > 1)
                applyWidth (block);
        }
        else
        {
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            juceReverb.process (ctx);
        }

        if (duckAmt > 0.0f)
            applyDuck (block);

        // Final dry/wet mix.
        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* wet = block.getChannelPointer ((size_t) ch);
            const auto* dry = dryBuffer.getReadPointer (ch);
            for (int n = 0; n < numSamples; ++n)
                wet[n] = dry[n] * (1.0f - wetMix) + wet[n] * wetMix;
        }
    }

private:
    void applyPredelay (juce::dsp::AudioBlock<float>& block)
    {
        const auto numCh = (int) block.getNumChannels();
        const auto numSamples = (int) block.getNumSamples();

        for (int n = 0; n < numSamples; ++n)
        {
            const int readPos = (ppos + maxPredelay - predelaySamples) % maxPredelay;
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto* data = block.getChannelPointer ((size_t) ch);
                const float in = data[n];
                const float delayed = (predelaySamples == 0) ? in
                                                            : predelay[(size_t) ch][(size_t) readPos];
                predelay[(size_t) ch][(size_t) ppos] = in;
                data[n] = delayed;
            }
            ppos = (ppos + 1) % maxPredelay;
        }
    }

    void applyLowCut (juce::dsp::AudioBlock<float>& block)
    {
        for (size_t ch = 0; ch < block.getNumChannels(); ++ch)
        {
            auto* data = block.getChannelPointer (ch);
            for (size_t n = 0; n < block.getNumSamples(); ++n)
                for (auto& state : lowCutState[ch])
                {
                    state = lowCutCoeff * state + (1.0f - lowCutCoeff) * data[n];
                    if (std::abs (state) < 1.0e-20f) state = 0.0f;
                    data[n] -= state;
                }
        }
    }

    /** Follows the dry voice, both sides together, so the tail doesn't wander. */
    void applyDuck (juce::dsp::AudioBlock<float>& block)
    {
        const auto numCh = (int) block.getNumChannels();
        for (int n = 0; n < (int) block.getNumSamples(); ++n)
        {
            float mag = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                mag = juce::jmax (mag, std::abs (dryBuffer.getReadPointer (ch)[n]));
            const float c = mag > duckEnv ? duckAttack : duckRelease;
            duckEnv = c * duckEnv + (1.0f - c) * mag;
            const float gain = 1.0f / (1.0f + duckAmt * 22.0f * juce::jmax (0.0f, duckEnv - 0.01f));
            for (int ch = 0; ch < numCh; ++ch)
                block.getChannelPointer ((size_t) ch)[n] *= gain;
        }
    }

    void applyWidth (juce::dsp::AudioBlock<float>& block)
    {
        auto* L = block.getChannelPointer (0);
        auto* R = block.getChannelPointer (1);
        const auto numSamples = (int) block.getNumSamples();
        for (int n = 0; n < numSamples; ++n)
        {
            const float mid  = 0.5f * (L[n] + R[n]);
            const float side = 0.5f * (L[n] - R[n]) * widthAmt;
            L[n] = mid + side;
            R[n] = mid - side;
        }
    }

    double sampleRate = 44100.0;
    int numChannels = 2;

    juce::dsp::Reverb juceReverb;
    FdnReverb fdn;

    juce::AudioBuffer<float> dryBuffer;
    std::vector<std::vector<float>> predelay;
    int maxPredelay = 1;
    int predelaySamples = 0;
    int ppos = 0;

    std::vector<std::array<float, 2>> lowCutState;
    float lowCutCoeff = 0.0f, duckAmt = 0.0f, duckEnv = 0.0f, duckAttack = 0.0f, duckRelease = 0.0f;
    bool lowCutOn = false;

    float wetMix = 0.18f;
    float widthAmt = 1.0f;
    int algo = 0;
};
} // namespace morass::dsp
