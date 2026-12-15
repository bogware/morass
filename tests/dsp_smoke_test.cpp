/*
    Lightweight, dependency-free smoke tests for the Morass DSP chain.

    These run in CI via CTest. They don't assert exact audio output (that's for
    the ears / future golden-file tests) — they guard against the cheap-but-fatal
    regressions: NaNs, denormal blow-ups, crashes on parameter sweeps, and a
    broken bypass.
*/

#include "dsp/VocalChain.h"
#include "dsp/CoefficientUtils.h"
#include <juce_dsp/juce_dsp.h>

#include <iostream>
#include <cmath>

namespace
{
    int failures = 0;

    void check (bool condition, const juce::String& message)
    {
        if (! condition)
        {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    bool bufferIsFinite (const juce::AudioBuffer<float>& buffer)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int n = 0; n < buffer.getNumSamples(); ++n)
                if (! std::isfinite (buffer.getSample (ch, n)))
                    return false;
        return true;
    }

    void fillNoise (juce::AudioBuffer<float>& buffer, juce::Random& rng)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int n = 0; n < buffer.getNumSamples(); ++n)
                data[n] = rng.nextFloat() * 2.0f - 1.0f;
        }
    }
}

int main()
{
    constexpr double sampleRate = 48000.0;
    constexpr int    blockSize  = 512;
    constexpr int    numChannels = 2;

    juce::dsp::ProcessSpec spec { sampleRate,
                                  (juce::uint32) blockSize,
                                  (juce::uint32) numChannels };

    juce::Random rng (20260528);

    // --- 1. Default settings: noise in -> finite, bounded out -----------------
    {
        morass::VocalChain chain;
        chain.prepare (spec);
        chain.setSettings (morass::ChainSettings {});

        juce::AudioBuffer<float> buffer (numChannels, blockSize);
        for (int block = 0; block < 64; ++block)
        {
            fillNoise (buffer, rng);
            juce::dsp::AudioBlock<float> b (buffer);
            chain.process (b);

            check (bufferIsFinite (buffer), "default chain produced non-finite output");
            check (buffer.getMagnitude (0, blockSize) < 10.0f,
                   "default chain output exceeded sane bounds");
        }
    }

    // --- 2. Parameter sweep: extreme settings must not blow up ----------------
    {
        morass::VocalChain chain;
        chain.prepare (spec);

        morass::ChainSettings s;
        s.inputGainDb = 18.0f;  s.outputGainDb = 6.0f;
        s.hpFreq = 350.0f;
        s.lowShelfGainDb = 12.0f; s.lowMidGainDb = -12.0f;
        s.presenceGainDb = 12.0f; s.airGainDb = 12.0f;
        s.compThreshDb = -40.0f;  s.compRatio = 20.0f; s.compMakeupDb = 18.0f;
        s.deEssThreshDb = -40.0f; s.deEssAmount = 1.0f;
        s.satDrive = 1.0f; s.satMix = 1.0f;
        s.reverbMix = 0.8f; s.reverbSize = 1.0f;
        chain.setSettings (s);

        juce::AudioBuffer<float> buffer (numChannels, blockSize);
        for (int block = 0; block < 64; ++block)
        {
            fillNoise (buffer, rng);
            juce::dsp::AudioBlock<float> b (buffer);
            chain.process (b);
            check (bufferIsFinite (buffer), "extreme settings produced non-finite output");
        }
    }

    // --- 2b. v0.3 feature matrix: every combination stays finite --------------
    {
        for (int os = 0; os <= 2; ++os)
        for (int algo = 0; algo <= 2; ++algo)
        for (int midSide = 0; midSide <= 1; ++midSide)
        {
            morass::VocalChain chain;
            chain.prepare (spec);

            morass::ChainSettings s;
            s.osQuality   = os;
            s.reverbAlgo  = algo;
            s.midSide     = (midSide != 0);
            s.reverbMix   = 0.5f;
            s.reverbPredelayMs = 25.0f;
            s.compLookaheadMs  = 5.0f;
            s.lowMidDyn   = true;   s.lowMidDynThreshDb = -50.0f; s.lowMidDynRangeDb = 12.0f;
            s.presenceDyn = true;   s.presenceDynThreshDb = -50.0f; s.presenceDynRangeDb = 12.0f;
            chain.setSettings (s);

            check (chain.getLatencySamples() >= 0, "negative reported latency");

            juce::AudioBuffer<float> buffer (numChannels, blockSize);
            for (int block = 0; block < 32; ++block)
            {
                fillNoise (buffer, rng);
                juce::dsp::AudioBlock<float> b (buffer);
                chain.process (b);
                check (bufferIsFinite (buffer), "v0.3 settings produced non-finite output");
            }
        }
    }

    // --- 2c. v1.0 studio modules stay finite ----------------------------------
    {
        morass::VocalChain chain;
        chain.prepare (spec);

        morass::ChainSettings s;
        s.gateOn = true;  s.gateThreshDb = -30.0f; s.gateRangeDb = 50.0f;
        s.hissOn = true;  s.hissThreshDb = -40.0f; s.hissAmount = 1.0f;
        s.micSource = 1;  s.micTarget = 4; s.micAmount = 1.0f;   // SM7B -> U87
        s.excAmount = 1.0f;
        s.doublerAmount = 1.0f;
        chain.setSettings (s);

        juce::AudioBuffer<float> buffer (numChannels, blockSize);
        for (int block = 0; block < 48; ++block)
        {
            fillNoise (buffer, rng);
            juce::dsp::AudioBlock<float> b (buffer);
            chain.process (b);
            check (bufferIsFinite (buffer), "v1.0 studio modules produced non-finite output");
        }

        // Silence in -> finite out (gate + hiss should not misbehave on silence).
        buffer.clear();
        for (int block = 0; block < 8; ++block)
        {
            juce::dsp::AudioBlock<float> b (buffer);
            chain.process (b);
            check (bufferIsFinite (buffer), "studio modules produced non-finite output on silence");
        }
    }

    // --- 2e. Parameter automation stays finite --------------------------------
    //         The lookahead crossfade and smoothed parallel-mix amounts must not
    //         click into NaNs or blow up when swept hard every block.
    {
        morass::VocalChain chain;
        chain.prepare (spec);

        juce::AudioBuffer<float> buffer (numChannels, blockSize);
        for (int block = 0; block < 256; ++block)
        {
            morass::ChainSettings s;
            s.compLookaheadMs = (float) (block % 11);     // 0..10 ms, jumping
            s.deEssAmount     = (block % 2) ? 1.0f : 0.0f; // hard amount toggles
            s.excAmount       = (block % 3) ? 1.0f : 0.0f;
            s.doublerAmount   = (block % 4) ? 1.0f : 0.0f;
            chain.setSettings (s);

            check (chain.getLatencySamples() >= 0, "negative latency during automation");

            fillNoise (buffer, rng);
            juce::dsp::AudioBlock<float> b (buffer);
            chain.process (b);
            check (bufferIsFinite (buffer), "parameter automation produced non-finite output");
        }
    }

    // --- 2d. Allocation-free coefficient writer matches JUCE's reference ------
    {
        using C  = juce::dsp::IIR::Coefficients<float>;
        using AC = juce::dsp::IIR::ArrayCoefficients<float>;

        struct Case { const char* name; std::array<float, 6> arr; C::Ptr ref; };
        std::array<Case, 4> cases {{
            { "peak",      AC::makePeakFilter (48000.0, 1000.0f, 0.7f, 2.0f),
                           C::makePeakFilter (48000.0, 1000.0f, 0.7f, 2.0f) },
            { "lowShelf",  AC::makeLowShelf  (48000.0, 120.0f, 0.707f, 1.5f),
                           C::makeLowShelf  (48000.0, 120.0f, 0.707f, 1.5f) },
            { "highShelf", AC::makeHighShelf (48000.0, 10000.0f, 0.707f, 0.5f),
                           C::makeHighShelf (48000.0, 10000.0f, 0.707f, 0.5f) },
            { "highPass",  AC::makeHighPass  (48000.0, 80.0f),
                           C::makeHighPass  (48000.0, 80.0f) },
        }};

        for (auto& c : cases)
        {
            // First call (unsized) then a second (in-place) call must both match.
            C::Ptr state = new C();
            morass::dsp::assignBiquad (state, c.arr);
            morass::dsp::assignBiquad (state, c.arr);   // exercises the in-place path

            check (state->coefficients.size() == c.ref->coefficients.size(),
                   juce::String ("assignBiquad size mismatch for ") + c.name);
            for (int i = 0; i < c.ref->coefficients.size(); ++i)
                check (std::abs (state->coefficients[i] - c.ref->coefficients[i]) < 1.0e-5f,
                       juce::String ("assignBiquad coefficient mismatch for ") + c.name);
        }
    }

    // --- 3. Bypass is a true passthrough --------------------------------------
    {
        morass::VocalChain chain;
        chain.prepare (spec);

        morass::ChainSettings s;
        s.bypass = true;
        chain.setSettings (s);

        juce::AudioBuffer<float> buffer (numChannels, blockSize);
        fillNoise (buffer, rng);
        juce::AudioBuffer<float> original;
        original.makeCopyOf (buffer);

        juce::dsp::AudioBlock<float> b (buffer);
        chain.process (b);

        bool identical = true;
        for (int ch = 0; ch < numChannels && identical; ++ch)
            for (int n = 0; n < blockSize; ++n)
                if (buffer.getSample (ch, n) != original.getSample (ch, n))
                    identical = false;

        check (identical, "bypass altered the signal");
    }

    // --- Tilt: + lifts the highs against the lows about 1 kHz, - lowers them -------
    {
        // The level of a sine at freq after the chain with only the tilt changed (compressor, saturation and reverb
        // out of the way), in dB.
        auto levelThrough = [&] (float freq, float tiltDb)
        {
            morass::VocalChain chain;
            chain.prepare (spec);
            morass::ChainSettings s;
            s.hpFreq = 20.0f; s.compThreshDb = 0.0f; s.compRatio = 1.0f; s.satMix = 0.0f; s.reverbMix = 0.0f;
            s.deEssAmount = 0.0f; s.tiltDb = tiltDb;
            chain.setSettings (s);
            juce::AudioBuffer<float> buffer (numChannels, blockSize);
            double phase = 0.0, sum = 0.0; int count = 0;
            for (int block = 0; block < 80; ++block)
            {
                for (int n = 0; n < blockSize; ++n, phase += freq / sampleRate)
                    for (int ch = 0; ch < numChannels; ++ch)
                        buffer.setSample (ch, n, 0.1f * (float) std::sin (juce::MathConstants<double>::twoPi * phase));
                juce::dsp::AudioBlock<float> b (buffer);
                chain.process (b);
                if (block >= 40)
                    for (int n = 0; n < blockSize; ++n) { sum += buffer.getSample (0, n) * buffer.getSample (0, n); ++count; }
            }
            return 10.0 * std::log10 (sum / count + 1e-20);
        };
        const double flatLow = levelThrough (150.0f, 0.0f), flatHigh = levelThrough (8000.0f, 0.0f);
        const double upLow = levelThrough (150.0f, 12.0f), upHigh = levelThrough (8000.0f, 12.0f);
        const double downHigh = levelThrough (8000.0f, -12.0f);
        const double lift = (upHigh - upLow) - (flatHigh - flatLow);
        check (lift > 9.0 && lift < 13.0, "tilt +12 should lift 8 kHz against 150 Hz by about 12 dB, got " + juce::String (lift, 1));
        check (downHigh < flatHigh - 4.0, "tilt -12 should lower 8 kHz");
        check (std::abs (levelThrough (1000.0f, 12.0f) - levelThrough (1000.0f, 0.0f)) < 1.5, "tilt should leave 1 kHz about where it was");
    }

    if (failures == 0)
        std::cout << "All Morass DSP smoke tests passed.\n";

    return failures == 0 ? 0 : 1;
}
