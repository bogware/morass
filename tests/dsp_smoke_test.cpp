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

    // --- Smooth, Peak Catch, Warm and Echo ----------------------------------------
    {
        const auto twoPi = juce::MathConstants<double>::twoPi;
        // Everything else out of the way, so only the stage under test can change the sound.
        auto flat = []
        {
            morass::ChainSettings s;
            s.hpFreq = 20.0f; s.compThreshDb = 0.0f; s.compRatio = 1.0f; s.satMix = 0.0f; s.reverbMix = 0.0f;
            s.deEssAmount = 0.0f; s.osQuality = 0;
            return s;
        };
        // Runs a mono source through the chain for a while and returns the left output of the last half.
        auto run = [&] (const morass::ChainSettings& s, auto&& source, int blocks)
        {
            morass::VocalChain chain;
            chain.prepare (spec);
            chain.setSettings (s);
            juce::AudioBuffer<float> buffer (numChannels, blockSize);
            std::vector<float> out;
            for (int block = 0, t = 0; block < blocks; ++block)
            {
                for (int n = 0; n < blockSize; ++n, ++t)
                    for (int ch = 0; ch < numChannels; ++ch)
                        buffer.setSample (ch, n, source (t));
                juce::dsp::AudioBlock<float> b (buffer);
                chain.process (b);
                if (block >= blocks / 2)
                    out.insert (out.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + blockSize);
            }
            return out;
        };
        auto levelAt = [&] (const std::vector<float>& x, double freq)
        {
            double re = 0.0, im = 0.0;
            for (size_t n = 0; n < x.size(); ++n)
            {
                const double w = 0.5 - 0.5 * std::cos (twoPi * (double) n / (double) x.size());
                re += w * x[n] * std::cos (twoPi * freq * (double) n / sampleRate);
                im += w * x[n] * std::sin (twoPi * freq * (double) n / sampleRate);
            }
            return 20.0 * std::log10 (4.0 * std::sqrt (re * re + im * im) / (double) x.size() + 1e-12);
        };
        auto tone = [&] (double f, double gain, int t) { return gain * std::sin (twoPi * f * t / sampleRate); };

        // Smooth: a glaring 3 kHz comes down, at any level; an even voice and the body underneath stay put.
        for (double gain : { 0.02, 0.4 })
        {
            auto harsh = [&] (int t) { return (float) (tone (400, 0.5 * gain, t) + tone (3030, 0.5 * gain, t)); };
            auto even  = [&] (int t) { return (float) (tone (400, 0.5 * gain, t) + tone (3030, 0.06 * gain, t)); };
            auto s = flat(); auto on = s; on.smoothAmount = 1.0f;
            const auto a = run (s, harsh, 160), b = run (on, harsh, 160), c = run (s, even, 160), d = run (on, even, 160);
            check (levelAt (a, 3030) - levelAt (b, 3030) > 3.0, "smooth should turn a glaring 3 kHz down, level " + juce::String (gain));
            check (std::abs (levelAt (a, 400) - levelAt (b, 400)) < 0.5, "smooth should leave the body of the voice alone");
            check (std::abs (levelAt (c, 3030) - levelAt (d, 3030)) < 0.2, "smooth should leave an even voice alone");
        }

        // Ride: a quiet phrase and a loud one end near the same level, and room noise in a gap isn't drawn up.
        {
            auto s = flat(); auto on = s; on.rideAmount = 1.0f; on.rideLevelDb = -22.0f;
            const double quietIn = 0.03, loudIn = 0.4;
            auto quiet = [&] (int t) { return (float) tone (400, quietIn, t); };
            auto loud  = [&] (int t) { return (float) tone (400, loudIn, t); };
            const double before = 20.0 * std::log10 (loudIn / quietIn);
            const double after = levelAt (run (on, loud, 600), 400) - levelAt (run (on, quiet, 600), 400);
            check (after < before - 12.0, "ride should bring a loud and a quiet phrase together, got " + juce::String (after, 1));
            check (std::abs (levelAt (run (s, quiet, 120), 400) - 20.0 * std::log10 (quietIn)) < 0.2, "ride at 0 should change nothing");

            const int half = 300 * blockSize;
            auto thenRoom = [&] (int t) { return (float) tone (400, t < half ? quietIn : 0.0003, t); };
            const double gap = levelAt (run (on, thenRoom, 600), 400) - 20.0 * std::log10 (0.0003);
            check (gap < 9.5, "ride should hold still in a gap, not chase the room, got " + juce::String (gap, 1));
        }

        // Opto: holds a loud voice, leaves a quiet one alone, and lets go in two stages.
        {
            auto s = flat(); s.compThreshDb = -14.0f; s.compRatio = 4.0f; s.compAttackMs = 10.0f; s.compReleaseMs = 90.0f; s.compOpto = true;
            auto loud  = [&] (int t) { return (float) tone (400, 0.5, t); };
            auto quiet = [&] (int t) { return (float) tone (400, 0.02, t); };
            const double held = 20.0 * std::log10 (0.5) - levelAt (run (s, loud, 200), 400);
            check (held > 6.0 && held < 13.0, "opto should hold a steady loud voice, got " + juce::String (held, 1));
            check (std::abs (levelAt (run (s, quiet, 200), 400) - 20.0 * std::log10 (0.02)) < 0.3, "opto should leave a quiet voice alone");

            // run() keeps the second half: the loud part stops where that starts.
            const int blocks = 400, stop = (blocks / 2) * blockSize;
            auto falls = [&] (int t) { return (float) tone (400, t < stop ? 0.5 : 0.02, t); };
            const auto out = run (s, falls, blocks);
            auto downAt = [&] (double ms)
            {
                const auto from = (size_t) (ms * 0.001 * sampleRate);
                const std::vector<float> piece (out.begin() + (long) from, out.begin() + (long) (from + (size_t) (0.05 * sampleRate)));
                return 20.0 * std::log10 (0.02) - levelAt (piece, 400);
            };
            const double soon = downAt (250.0), later = downAt (1500.0);
            check (soon < 0.6 * held && soon > 1.0 && later < 0.5,
                   "opto should let go of half quickly and the rest slowly, got " + juce::String (soon, 1) + " then " + juce::String (later, 1));
        }

        // Steady: a low end that swells and thins from phrase to phrase is held still, at any level; the body is left alone.
        for (double gain : { 0.02, 0.4 })
        {
            const int phrase = (int) (1.5 * sampleRate);
            auto moving = [&] (int t) { return (float) (tone (400, 0.5 * gain, t) + tone (130, ((t / phrase) % 2 ? 0.7 : 0.17) * gain, t)); };
            auto still  = [&] (int t) { return (float) (tone (400, 0.5 * gain, t) + tone (130, 0.35 * gain, t)); };
            auto s = flat(); auto on = s; on.steadyAmount = 1.0f;
            const int blocks = 2 * (int) (12.0 * sampleRate / blockSize);
            const auto a = run (s, moving, blocks), b = run (on, moving, blocks);
            // The level of a tone in the last second of a phrase, for one thin and one boomy phrase next to each other.
            auto at = [&] (const std::vector<float>& x, int k, double f)
            {
                const size_t first = (size_t) (((blocks / 2) * blockSize / phrase + 1 + k) * phrase - (blocks / 2) * blockSize) + (size_t) (0.5 * sampleRate);
                return levelAt ({ x.begin() + (long) first, x.begin() + (long) (first + (size_t) sampleRate) }, f);
            };
            const double before = std::abs (at (a, 0, 130) - at (a, 1, 130)), after = std::abs (at (b, 0, 130) - at (b, 1, 130));
            check (before > 11.0 && after < before * 0.5,
                   "steady should halve the swing of the low end, but left " + juce::String (after, 1) + " of " + juce::String (before, 1) + " dB");
            check (std::abs (at (a, 0, 400) - at (b, 0, 400)) < 1.0 && std::abs (at (a, 1, 400) - at (b, 1, 400)) < 1.0, "steady should leave the body of the voice alone");
            check (std::abs (levelAt (run (s, still, blocks), 130) - levelAt (run (on, still, blocks), 130)) < 0.2, "steady should leave a steady voice alone");
        }

        // The SM7B's model follows the curve Shure publishes, and a microphone turned into itself changes nothing.
        {
            auto s = flat(), as = s, same = s; as.micTarget = 1; same.micSource = same.micTarget = 1;
            for (auto [f, want] : { std::pair { 60.0, -3.7 }, { 130.0, -1.0 }, { 2000.0, 0.2 }, { 5200.0, 1.6 }, { 7300.0, -2.5 }, { 12000.0, 0.7 }, { 15000.0, -6.0 } })
            {
                auto sine = [&, f = f] (int t) { return (float) tone (f, 0.1, t); };
                const double dry = levelAt (run (s, sine, 80), f);
                check (std::abs (levelAt (run (as, sine, 80), f) - dry - want) < 1.6, "the SM7B model should be near Shure's curve at " + juce::String (f, 0) + " Hz");
                check (std::abs (levelAt (run (same, sine, 80), f) - dry) < 0.05, "an SM7B made into an SM7B should change nothing");
            }
        }

        // Peak Catch: narrow spikes are rounded and the voice under them keeps its level, whatever the gain.
        for (double gain : { 0.03, 0.3 })
        {
            const int period = (int) (sampleRate / 100.0);
            auto spiky = [&] (int t) { return (float) (tone (300, gain, t) + (t % period < 6 ? 6.0 * gain : 0.0)); };
            auto s = flat(); auto on = s; on.peakAmount = 1.0f;
            const auto a = run (s, spiky, 200), b = run (on, spiky, 200);
            auto peak = [] (const std::vector<float>& x) { float p = 0; for (float v : x) p = std::max (p, std::abs (v)); return (double) p; };
            const double peakDown = 20.0 * std::log10 (peak (a) / peak (b)), bodyDown = levelAt (a, 300) - levelAt (b, 300);
            check (peakDown > 4.0 && bodyDown < peakDown - 3.0,
                   "peak catch should bring spikes down more than the voice, got " + juce::String (peakDown, 1) + " and " + juce::String (bodyDown, 1));
        }

        // Peak Catch: the first word after silence comes in as it was spoken, even with a breath ahead of it. Before the
        // voice's level was learnt, it was pushed down by up to 18 dB and came back over a third of a second.
        for (double breath : { 0.0, 0.006 })
        {
            const int blocks = 160, word = (blocks / 2) * blockSize, breathAt = word - (int) (0.2 * sampleRate);
            auto entry = [&] (int t) { return (float) (t >= word ? tone (300, 0.4, t) : t >= breathAt ? tone (300, breath, t) : 0.0); };
            auto s = flat(); auto on = s; on.peakAmount = 0.5f;
            const auto a = run (s, entry, blocks), b = run (on, entry, blocks);
            double worst = 0.0;
            const size_t step = (size_t) (0.01 * sampleRate);
            for (size_t n = 0; n + step < std::min (a.size(), (size_t) (0.4 * sampleRate)); n += step)
            {
                double ea = 1.0e-12, eb = 1.0e-12;
                for (size_t i = n; i < n + step; ++i) { ea += (double) a[i] * a[i]; eb += (double) b[i] * b[i]; }
                worst = std::max (worst, 10.0 * std::log10 (ea / eb));
            }
            check (worst < 2.0, "peak catch should let a first word in at its own level, but took " + juce::String (worst, 1) + " dB off it");
        }

        // Warm: quiet sound keeps its level (Classic lifts it), even harmonics appear, S sounds stay clean.
        {
            auto s = flat(); s.satMix = 1.0f; s.satDrive = 0.5f; auto warm = s; warm.satType = 1;
            auto quiet = [&] (int t) { return (float) tone (400, 0.01, t); };
            auto loud  = [&] (int t) { return (float) tone (400, 0.5, t); };
            const double in = 20.0 * std::log10 (0.01);
            check (std::abs (levelAt (run (warm, quiet, 120), 400) - in) < 0.5, "warm saturation should leave quiet sound at its level");
            check (levelAt (run (s, quiet, 120), 400) - in > 12.0, "classic saturation should sound as it always has");
            const auto w = run (warm, loud, 120);
            check (levelAt (w, 800) > levelAt (w, 400) - 45.0, "warm saturation should add the octave above");
            double dc = 0.0; for (float v : w) dc += v;
            check (std::abs (dc / (double) w.size()) < 2.0e-3, "warm saturation should leave no offset");
        }

        // Depth: reflections within a tenth of a second, then nothing; no low end; silent at 0.
        {
            auto s = flat(); auto on = s; on.depthAmount = 1.0f;
            const int start = 40 * blockSize;   // run() keeps the second half, so the burst starts it
            auto burst = [&] (int t) { return t >= start && t < start + (int) (0.004 * sampleRate) ? (float) tone (1000, 0.5, t) : 0.0f; };
            const auto dry = run (s, burst, 80), wet = run (on, burst, 80);
            auto energy = [&] (double fromMs, double toMs)
            {
                double e = 0.0;
                for (size_t n = (size_t) (fromMs * 0.001 * sampleRate); n < std::min (wet.size(), (size_t) (toMs * 0.001 * sampleRate)); ++n)
                    e += (double) (wet[n] - dry[n]) * (wet[n] - dry[n]);
                return e;
            };
            check (energy (0, 10) < 1e-6, "depth should wait for the first reflection");
            check (energy (10, 80) > 0.05, "depth should be heard, got " + juce::String (energy (10, 80), 3));
            check (energy (150, 400) < 0.001 * energy (10, 80), "depth should leave no tail");
            auto bass = [&] (int t) { return (float) tone (80, 0.3, t); };
            check (std::abs (levelAt (run (on, bass, 160), 80) - levelAt (run (s, bass, 160), 80)) < 1.2, "depth should keep out of the low end");
        }

        // Reverb Low Cut and Duck: less low end in the wet signal, less of it under a voice than after one.
        {
            auto s = flat(); s.reverbMix = 1.0f; s.reverbSize = 0.5f; s.reverbDamping = 0.5f;
            auto cut = s; cut.reverbLowCut = 400.0f;
            auto both = [&] (int t) { return (float) (tone (110, 0.2, t) + tone (1500, 0.2, t)); };
            const auto a = run (s, both, 300), b = run (cut, both, 300);
            check (levelAt (a, 110) - levelAt (b, 110) > 12.0, "reverb low cut should thin the low end");
            check (std::abs (levelAt (a, 1500) - levelAt (b, 1500)) < 1.5, "reverb low cut should leave the middle");
            auto duck = s; duck.reverbDuck = 1.0f;
            auto voice = [&] (int t) { return (float) tone (700, 0.4, t); };
            check (levelAt (run (s, voice, 300), 700) - levelAt (run (duck, voice, 300), 700) > 6.0, "reverb duck should hold the reverb down under a voice");
            auto faint = [&] (int t) { return (float) tone (700, 0.005, t); };
            check (std::abs (levelAt (run (s, faint, 300), 700) - levelAt (run (duck, faint, 300), 700)) < 0.3, "reverb duck should leave a near silent passage alone");
        }

        // Echo: nothing until its time has passed, then a repeat, and it dies away.
        {
            morass::VocalChain chain;
            chain.prepare (spec);
            auto s = flat(); s.echoMix = 1.0f; s.echoTimeMs = 100.0f; s.echoFeedback = 0.3f;
            chain.setSettings (s);
            chain.reset();
            std::vector<double> energy;
            juce::AudioBuffer<float> buffer (numChannels, blockSize);
            for (int block = 0, t = 0; block < (int) (3.0 * sampleRate / blockSize); ++block)
            {
                double e = 0.0;
                for (int n = 0; n < blockSize; ++n, ++t)
                    for (int ch = 0; ch < numChannels; ++ch)
                        buffer.setSample (ch, n, t < (int) (0.02 * sampleRate) ? (float) tone (1000, 0.5, t) : 0.0f);
                juce::dsp::AudioBlock<float> b (buffer);
                chain.process (b);
                for (int n = 0; n < blockSize; ++n) e += buffer.getSample (0, n) * buffer.getSample (0, n);
                energy.push_back (e);
            }
            auto between = [&] (double a, double b)
            {
                double e = 0.0;
                for (size_t i = (size_t) (a * sampleRate / blockSize); i < (size_t) (b * sampleRate / blockSize); ++i) e += energy[i];
                return e;
            };
            check (between (0.04, 0.085) < 1.0e-3 * between (0.095, 0.14), "echo should wait for its time, then repeat");
            check (between (2.5, 2.9) < 1.0e-6, "echo should die away");
        }
    }

    if (failures == 0)
        std::cout << "All Morass DSP smoke tests passed.\n";

    return failures == 0 ? 0 : 1;
}
