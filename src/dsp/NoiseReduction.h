#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>

namespace morass::dsp
{
/**
    Broadband noise gate.

    Channel-linked detection (so the stereo image never wanders), with fast
    attack, a hold time to avoid chatter on sustained notes, and a slow release.
    `range` is how far the signal is attenuated while the gate is closed.
*/
class NoiseGate
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        channelPtrs.resize (spec.numChannels);
        updateCoefficients();
        reset();
    }

    void reset()
    {
        detectorEnv = 0.0f;
        gainDb = 0.0f;
        holdCounter = 0;
    }

    void setEnabled (bool e)        { enabled = e; }
    void setThresholdDb (float dB)  { thresholdDb = dB; }
    void setRangeDb (float dB)      { rangeDb = juce::jmax (0.0f, dB); }

    void process (juce::dsp::AudioBlock<float> block)
    {
        if (! enabled)
            return;

        const auto numCh = (int) block.getNumChannels();
        const auto numSamples = (int) block.getNumSamples();
        for (int ch = 0; ch < numCh; ++ch)
            channelPtrs[(size_t) ch] = block.getChannelPointer ((size_t) ch);

        for (int n = 0; n < numSamples; ++n)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                peak = juce::jmax (peak, std::abs (channelPtrs[(size_t) ch][n]));

            const float dc = (peak > detectorEnv) ? detAtk : detRel;
            detectorEnv = dc * detectorEnv + (1.0f - dc) * peak;

            const float levelDb = juce::Decibels::gainToDecibels (detectorEnv, -120.0f);
            const bool open = levelDb > thresholdDb;
            if (open)
                holdCounter = holdSamples;

            float target;
            if (open || holdCounter > 0)
            {
                target = 0.0f;
                if (holdCounter > 0 && ! open)
                    --holdCounter;
            }
            else
            {
                target = -rangeDb;
            }

            const float gc = (target > gainDb) ? gateAtk : gateRel;  // open fast, close slow
            gainDb = gc * gainDb + (1.0f - gc) * target;

            const float g = juce::Decibels::decibelsToGain (gainDb);
            for (int ch = 0; ch < numCh; ++ch)
                channelPtrs[(size_t) ch][n] *= g;
        }
    }

private:
    void updateCoefficients()
    {
        const auto coeff = [this] (float ms)
        { return std::exp (-1.0f / (0.001f * ms * (float) sampleRate)); };
        detAtk  = coeff (0.5f);
        detRel  = coeff (20.0f);
        gateAtk = coeff (1.0f);
        gateRel = coeff (120.0f);
        holdSamples = (int) (0.030 * sampleRate);
    }

    double sampleRate = 44100.0;
    bool enabled = false;
    float thresholdDb = -45.0f;
    float rangeDb = 40.0f;
    float detectorEnv = 0.0f, gainDb = 0.0f;
    float detAtk = 0.0f, detRel = 0.0f, gateAtk = 0.0f, gateRel = 0.0f;
    int holdSamples = 0, holdCounter = 0;
    std::vector<float*> channelPtrs;
};

//==============================================================================
/**
    Hiss-killer — a high-frequency downward expander.

    Splits the signal at a crossover frequency and, when the high band falls
    below the threshold (i.e. only tape/electrical hiss remains during quiet
    passages), attenuates that band. The low/mid stays untouched, so it removes
    hiss without dulling the vocal when it's actually singing.
*/
class HissKiller
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        crossover.prepare (spec);
        crossover.setCutoffFrequency (frequency);
        env.assign (spec.numChannels, 0.0f);
        channelPtrs.resize (spec.numChannels);
        updateCoefficients();
        reset();
    }

    void reset()
    {
        crossover.reset();
        std::fill (env.begin(), env.end(), 0.0f);
    }

    void setEnabled (bool e)       { enabled = e; }
    void setFrequency (float hz)   { frequency = hz; crossover.setCutoffFrequency (hz); }
    void setThresholdDb (float dB) { thresholdDb = dB; }
    void setAmount (float a)       { amount = juce::jlimit (0.0f, 1.0f, a); }

    void process (juce::dsp::AudioBlock<float> block)
    {
        if (! enabled)
            return;

        const auto numCh = (int) block.getNumChannels();
        const auto numSamples = (int) block.getNumSamples();
        for (int ch = 0; ch < numCh; ++ch)
            channelPtrs[(size_t) ch] = block.getChannelPointer ((size_t) ch);

        for (int n = 0; n < numSamples; ++n)
        {
            for (int ch = 0; ch < numCh; ++ch)
            {
                float low = 0.0f, high = 0.0f;
                crossover.processSample (ch, channelPtrs[(size_t) ch][n], low, high);

                const float rect = std::abs (high);
                float& e = env[(size_t) ch];
                const float c = (rect > e) ? atk : rel;
                e = c * e + (1.0f - c) * rect;

                const float levelDb = juce::Decibels::gainToDecibels (e, -120.0f);
                float reductionDb = 0.0f;
                if (levelDb < thresholdDb)
                {
                    const float below = thresholdDb - levelDb;
                    reductionDb = -juce::jmin (maxReductionDb, below * ratio) * amount;
                }

                channelPtrs[(size_t) ch][n] = low + high * juce::Decibels::decibelsToGain (reductionDb);
            }
        }
    }

private:
    void updateCoefficients()
    {
        const auto coeff = [this] (float ms)
        { return std::exp (-1.0f / (0.001f * ms * (float) sampleRate)); };
        atk = coeff (1.0f);
        rel = coeff (40.0f);
    }

    double sampleRate = 44100.0;
    bool enabled = false;
    float frequency = 4500.0f;
    float thresholdDb = -50.0f;
    float amount = 0.5f;
    float atk = 0.0f, rel = 0.0f;
    const float ratio = 2.0f;
    const float maxReductionDb = 24.0f;

    juce::dsp::LinkwitzRileyFilter<float> crossover;
    std::vector<float> env;
    std::vector<float*> channelPtrs;
};
} // namespace morass::dsp
