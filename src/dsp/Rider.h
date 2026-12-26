#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>

namespace morass::dsp
{
/**
    A hand on the fader: moves the whole voice slowly towards one level, before the
    compressor, so the compressor only has syllables to deal with.

    An uneven take is usually squeezed to make it even, and what is lost is the life
    inside each word. This turns phrases up and down instead, over about half a
    second, so every consonant and swell in them keeps its shape. It listens to the
    middle of the voice (200 Hz to 4 kHz), moves only while somebody is speaking, and
    holds still in the gaps, so breaths and room noise are never drawn up. It turns
    down readily and turns up at most 9 dB.

    A no-op at 0.
*/
class Rider
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        amountSmoothed.reset (sampleRate, 0.05);
        amountSmoothed.setCurrentAndTargetValue (amount);
        highpass = coeff (1000.0f / (juce::MathConstants<float>::twoPi * 200.0f));
        lowpass  = coeff (1000.0f / (juce::MathConstants<float>::twoPi * 4000.0f));
        quick    = coeff (25.0f);
        slow     = coeff (350.0f);
        reference = coeff (4000.0f);
        glide    = coeff (120.0f);
        reset();
    }

    void reset()
    {
        low = high = 0.0f;
        quickPower = slowPower = 0.0f;
        spoken = 0.0f;
        heard = 0.0f;
        gainDb = 0.0f;
    }

    /** @param a 0..1 - how far towards the level each phrase is taken. */
    void setAmount (float a)
    {
        amount = juce::jlimit (0.0f, 1.0f, a);
        amountSmoothed.setTargetValue (amount);
    }
    /** @param dB the average level spoken words are taken to. */
    void setLevelDb (float dB) { levelDb = dB; }

    void process (juce::dsp::AudioBlock<float> block)
    {
        if (amount <= 0.0f && ! amountSmoothed.isSmoothing())
            return;

        const auto numCh = block.getNumChannels();
        const auto numSamples = block.getNumSamples();

        for (size_t n = 0; n < numSamples; ++n)
        {
            float x = 0.0f;
            for (size_t ch = 0; ch < numCh; ++ch)
                x += block.getChannelPointer (ch)[n];
            x /= (float) numCh;

            low  = highpass * low + (1.0f - highpass) * x;
            high = lowpass * high + (1.0f - lowpass) * (x - low);
            const float power = high * high;
            quickPower = quick * quickPower + (1.0f - quick) * power;

            // Somebody is speaking when the level right now is within reach of how loud this voice speaks.
            spoken = juce::jmax (reference * spoken, quickPower);
            const bool speaking = quickPower > 1.0e-6f && quickPower > 0.02f * spoken;
            if (speaking)
            {
                // The first half second is averaged evenly, so a first phrase isn't measured against silence.
                heard = juce::jmin (heard + 1.0f, 1.0e6f);
                const float c = juce::jmin (slow, 1.0f - 1.0f / heard);
                slowPower = c * slowPower + (1.0f - c) * power;
                const float settled = juce::jmin (1.0f, heard / (0.15f * (float) sampleRate));
                const float wanted = settled * juce::jlimit (-maxDownDb, maxUpDb, levelDb - 4.342945f * std::log (slowPower + 1.0e-12f));
                gainDb = glide * gainDb + (1.0f - glide) * wanted;
            }

            const float gain = std::exp (0.11512925f * gainDb * amountSmoothed.getNextValue());
            for (size_t ch = 0; ch < numCh; ++ch)
                block.getChannelPointer (ch)[n] *= gain;
        }

        for (auto* s : { &low, &high, &quickPower, &slowPower, &spoken })
            if (std::abs (*s) < 1.0e-20f)
                *s = 0.0f;
    }

private:
    float coeff (float ms) const { return std::exp (-1.0f / (0.001f * ms * (float) sampleRate)); }

    static constexpr float maxUpDb = 9.0f, maxDownDb = 15.0f;

    double sampleRate = 44100.0;
    float amount = 0.0f, levelDb = -22.0f;
    juce::SmoothedValue<float> amountSmoothed { 0.0f };
    float highpass = 0.0f, lowpass = 0.0f, quick = 0.0f, slow = 0.0f, reference = 0.0f, glide = 0.0f;
    float low = 0.0f, high = 0.0f, quickPower = 0.0f, slowPower = 0.0f, spoken = 0.0f, heard = 0.0f, gainDb = 0.0f;
};
} // namespace morass::dsp
