#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>

namespace vf::dsp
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
        { "Shure SM7B", { { MicBand::LowShelf, 120, 1.5f, 0.7f }, { MicBand::Peak, 400, -1.5f, 1.0f },
                          { MicBand::Peak, 5000, 2.0f, 0.8f }, { MicBand::HighShelf, 10000, -3.0f, 0.7f } } },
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
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        for (auto& f : filters)
            f.process (ctx);
    }

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coefs  = juce::dsp::IIR::Coefficients<float>;
    using StereoFilter = juce::dsp::ProcessorDuplicator<Filter, Coefs>;

    Coefs::Ptr makeCoefficients (const MicBand& b) const
    {
        const float g = juce::Decibels::decibelsToGain (b.gainDb);
        switch (b.type)
        {
            case MicBand::LowShelf:  return Coefs::makeLowShelf  (sampleRate, b.freq, b.q, g);
            case MicBand::HighShelf: return Coefs::makeHighShelf (sampleRate, b.freq, b.q, g);
            case MicBand::Peak:
            default:                 return Coefs::makePeakFilter (sampleRate, b.freq, b.q, g);
        }
    }

    void updateCoefficients()
    {
        if (! dirty)
            return;

        const auto& models = getMicModels();
        std::vector<MicBand> net;

        const auto addBands = [&] (int idx, float sign)
        {
            if (idx > 0 && idx < (int) models.size())
                for (auto b : models[(size_t) idx].bands)
                {
                    b.gainDb *= sign * amt;
                    net.push_back (b);
                }
        };
        addBands (tgt, +1.0f);
        addBands (src, -1.0f);

        for (size_t i = 0; i < filters.size(); ++i)
        {
            if (i < net.size())
                *filters[i].state = *makeCoefficients (net[i]);
            else
                *filters[i].state = *Coefs::makePeakFilter (sampleRate, 1000.0f, 1.0f, 1.0f); // identity
        }
        dirty = false;
    }

    double sampleRate = 44100.0;
    int src = 0, tgt = 0;
    float amt = 1.0f;
    bool dirty = true;
    std::array<StereoFilter, 8> filters;
};
} // namespace vf::dsp
