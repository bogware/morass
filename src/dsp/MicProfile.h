#pragma once

#include <juce_dsp/juce_dsp.h>
#include "dsp/CoefficientUtils.h"
#include <array>
#include <vector>

namespace morass::dsp
{
/** One characteristic EQ feature of a microphone's response (vs neutral). */
struct MicBand
{
    enum Type { Peak, LowShelf, HighShelf };
    Type  type;
    float freq;
    float gainDb;
    float q;
};

/** A microphone's tonal signature as a small set of bands. */
struct MicModel
{
    const char* name;
    std::vector<MicBand> bands;
};

/** The catalogue of modelled mics. Index 0 is always "Neutral" (no shaping). */
inline const std::vector<MicModel>& getMicModels()
{
    static const std::vector<MicModel> models = {
        { "Neutral", {} },
        // Fitted to the curve on Shure's data sheet with both switches flat: within 0.5 dB on average, 1.4 at worst.
        { "Shure SM7B", { { MicBand::LowShelf, 56, -8.0f, 0.6f }, { MicBand::Peak, 370, -1.4f, 0.9f },
                          { MicBand::Peak, 5860, 3.0f, 1.8f }, { MicBand::Peak, 7500, -3.9f, 1.4f },
                          { MicBand::HighShelf, 14300, -7.8f, 1.2f } } },
        { "Shure SM58", { { MicBand::LowShelf, 120, -2.0f, 0.7f }, { MicBand::Peak, 4000, 4.0f, 0.9f },
                          { MicBand::HighShelf, 10000, -3.0f, 0.7f } } },
        { "Shure Beta 58A", { { MicBand::LowShelf, 120, -1.0f, 0.7f }, { MicBand::Peak, 5000, 5.0f, 0.9f },
                              { MicBand::HighShelf, 11000, 1.0f, 0.7f } } },
        { "Neumann U87", { { MicBand::Peak, 200, -1.0f, 0.8f }, { MicBand::Peak, 8000, 2.0f, 0.8f },
                           { MicBand::HighShelf, 12000, 3.0f, 0.7f } } },
        { "Neumann TLM 103", { { MicBand::Peak, 6000, 3.0f, 0.8f }, { MicBand::HighShelf, 12000, 4.0f, 0.7f } } },
        { "Rode NT1", { { MicBand::Peak, 6000, 3.0f, 0.8f }, { MicBand::HighShelf, 10000, 4.0f, 0.7f } } },
        { "AKG C414", { { MicBand::Peak, 5000, 3.0f, 0.8f }, { MicBand::HighShelf, 12000, 2.0f, 0.7f } } },
        { "Sennheiser MD421", { { MicBand::LowShelf, 150, 1.0f, 0.7f }, { MicBand::Peak, 4500, 3.0f, 0.9f },
                                { MicBand::HighShelf, 10000, -2.0f, 0.7f } } },
        { "Audio-Technica AT2020", { { MicBand::Peak, 8000, 2.5f, 0.8f }, { MicBand::HighShelf, 11000, 2.0f, 0.7f } } },
    };
    return models;
}

/**
    Microphone profile / modeling stage.

    Applies the *difference* between a target mic's signature and the source mic's
    signature (each scaled by `amount`), i.e. it makes the mic you recorded with
    sound like the target mic. With source == target (or amount 0) it's a no-op.
    Choosing only a source (target = Neutral) flattens that mic toward neutral.
*/
class MicProfile
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        for (auto& f : filters)
            f.prepare (spec);
        dirty = true;
        updateCoefficients();
    }

    void reset()
    {
        for (auto& f : filters)
            f.reset();
    }

    void setProfiles (int source, int target, float amount)
    {
        if (source != src || target != tgt || amount != amt)
        {
            src = source;
            tgt = target;
            amt = juce::jlimit (0.0f, 1.0f, amount);
            dirty = true;
        }
    }

    void process (juce::dsp::AudioBlock<float> block)
    {
        updateCoefficients();
        if (! active)
            return;   // Neutral->Neutral or amount 0: nothing to do.

        juce::dsp::ProcessContextReplacing<float> ctx (block);
        for (auto& f : filters)
            f.process (ctx);
    }

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coefs  = juce::dsp::IIR::Coefficients<float>;
    using StereoFilter = juce::dsp::ProcessorDuplicator<Filter, Coefs>;
    using AC = juce::dsp::IIR::ArrayCoefficients<float>;

    std::array<float, 6> arrayFor (const MicBand& b) const
    {
        const float g = juce::Decibels::decibelsToGain (b.gainDb);
        switch (b.type)
        {
            case MicBand::LowShelf:  return AC::makeLowShelf  (sampleRate, b.freq, b.q, g);
            case MicBand::HighShelf: return AC::makeHighShelf (sampleRate, b.freq, b.q, g);
            case MicBand::Peak:
            default:                 return AC::makePeakFilter (sampleRate, b.freq, b.q, g);
        }
    }

    void updateCoefficients()
    {
        if (! dirty)
            return;

        const auto& models = getMicModels();
        std::array<MicBand, maxBands> net;     // fixed storage — no allocation
        int count = 0;

        const auto addBands = [&] (int idx, float sign)
        {
            if (idx > 0 && idx < (int) models.size())
                for (auto b : models[(size_t) idx].bands)
                    if (count < (int) net.size())
                    {
                        b.gainDb *= sign * amt;
                        net[(size_t) count++] = b;
                    }
        };
        addBands (tgt, +1.0f);
        addBands (src, -1.0f);

        for (int i = 0; i < (int) filters.size(); ++i)
        {
            if (i < count)
                dsp::assignBiquad (filters[(size_t) i].state, arrayFor (net[(size_t) i]));
            else
                dsp::assignBiquad (filters[(size_t) i].state,
                                   AC::makePeakFilter (sampleRate, 1000.0f, 1.0f, 1.0f)); // identity
        }

        active = count > 0;
        dirty = false;
    }

    double sampleRate = 44100.0;
    int src = 0, tgt = 0;
    float amt = 1.0f;
    bool dirty = true;
    bool active = false;
    static constexpr size_t maxBands = 12;   // two of the longest models, one undone and one put on
    std::array<StereoFilter, maxBands> filters;
};
} // namespace morass::dsp
