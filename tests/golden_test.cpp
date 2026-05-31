/*
    Golden-file audio regression tests.

    Renders a deterministic input (seeded noise + an impulse — juce::Random is a
    fixed algorithm, identical on every platform) through the DSP chain at fixed
    settings, and compares the output against committed reference files in
    tests/golden/. Any unintended change to the DSP (a re-tuned curve, a reordered
    stage, a coefficient bug) shifts the output well beyond the tolerance and
    fails the build.

    Recursive/non-deterministic stages (reverb) are disabled in the fixtures so
    the comparison is stable across compilers/platforms; the tolerance still
    leaves headroom for libm differences while catching real regressions.

    Regenerate the references after an *intended* DSP change:
        MorassGoldenTests --generate
    then commit the updated reference files under tests/golden/.
*/

#include "dsp/VocalChain.h"
#include <juce_dsp/juce_dsp.h>
#include <juce_core/juce_core.h>

#include <vector>
#include <cmath>
#include <cstring>
#include <iostream>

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

    constexpr double kSampleRate = 48000.0;
    constexpr int    kBlockSize  = 512;
    constexpr int    kNumBlocks  = 16;
    constexpr int    kNumCh      = 2;

    // Tolerances: large enough to absorb cross-platform libm drift, small enough
    // to catch any real DSP change (which moves things by far more).
    constexpr double kMaxAbsTol = 5.0e-3;
    constexpr double kRmsTol    = 1.0e-3;

    std::vector<float> render (const morass::ChainSettings& settings)
    {
        juce::dsp::ProcessSpec spec { kSampleRate, (juce::uint32) kBlockSize, (juce::uint32) kNumCh };
        morass::VocalChain chain;
        chain.prepare (spec);
        chain.setSettings (settings);

        juce::Random rng (0x6d6f7261);   // fixed seed -> identical input everywhere
        juce::AudioBuffer<float> buffer (kNumCh, kBlockSize);
        std::vector<float> out;
        out.reserve ((size_t) (kBlockSize * kNumBlocks * kNumCh));

        for (int b = 0; b < kNumBlocks; ++b)
        {
            for (int c = 0; c < kNumCh; ++c)
            {
                auto* d = buffer.getWritePointer (c);
                for (int n = 0; n < kBlockSize; ++n)
                    d[n] = (rng.nextFloat() * 2.0f - 1.0f) * 0.5f;
            }
            if (b == 0)   // an impulse for transient coverage
                for (int c = 0; c < kNumCh; ++c)
                    buffer.setSample (c, 0, 1.0f);

            juce::dsp::AudioBlock<float> block (buffer);
            chain.process (block);

            for (int c = 0; c < kNumCh; ++c)
            {
                const auto* d = buffer.getReadPointer (c);
                for (int n = 0; n < kBlockSize; ++n)
                    out.push_back (d[n]);
            }
        }
        return out;
    }

    std::vector<float> readFloats (const juce::File& f)
    {
        juce::MemoryBlock mb;
        f.loadFileAsData (mb);
        std::vector<float> v (mb.getSize() / sizeof (float));
        if (! v.empty())
            std::memcpy (v.data(), mb.getData(), v.size() * sizeof (float));
        return v;
    }

    void writeFloats (const juce::File& f, const std::vector<float>& v)
    {
        f.replaceWithData (v.data(), v.size() * sizeof (float));
    }

    struct Fixture { juce::String name; morass::ChainSettings settings; };

    std::vector<Fixture> makeFixtures()
    {
        std::vector<Fixture> fixtures;

        // "clean": defaults, reverb off for determinism.
        {
            Fixture f; f.name = "clean";
            f.settings.reverbMix = 0.0f;
            fixtures.push_back (f);
        }

        // "shaped": EQ + compression + saturation + exciter + mic modeling.
        {
            Fixture f; f.name = "shaped";
            auto& s = f.settings;
            s.reverbMix = 0.0f;
            s.lowShelfGainDb = 3.0f;
            s.presenceGainDb = 4.0f;
            s.airGainDb = 3.0f;
            s.compThreshDb = -24.0f; s.compRatio = 4.0f; s.compMakeupDb = 4.0f;
            s.satDrive = 0.4f; s.satMix = 0.5f;
            s.excAmount = 0.5f;
            s.micSource = 1; s.micTarget = 4; s.micAmount = 1.0f;  // SM7B -> U87
            fixtures.push_back (f);
        }

        return fixtures;
    }
}

int main (int argc, char** argv)
{
    const bool generate = (argc > 1 && juce::String (argv[1]) == "--generate");
    const juce::File goldenDir (MORASS_GOLDEN_DIR);

    if (generate)
        goldenDir.createDirectory();

    for (const auto& fixture : makeFixtures())
    {
        const auto out = render (fixture.settings);
        const auto file = goldenDir.getChildFile (fixture.name + ".f32");

        // Sanity: output must always be finite.
        for (float v : out)
            if (! std::isfinite (v)) { check (false, "non-finite output in " + fixture.name); break; }

        if (generate)
        {
            writeFloats (file, out);
            std::cout << "wrote " << file.getFullPathName() << " (" << out.size() << " samples)\n";
            continue;
        }

        const auto ref = readFloats (file);
        check (! ref.empty(), "missing/empty golden file for " + fixture.name
                                  + " (run MorassGoldenTests --generate)");
        check (ref.size() == out.size(),
               "golden size mismatch for " + fixture.name
                   + " ref=" + juce::String (ref.size()) + " got=" + juce::String (out.size()));

        if (ref.size() == out.size())
        {
            double maxDiff = 0.0, sumSq = 0.0;
            for (size_t i = 0; i < out.size(); ++i)
            {
                const double d = std::abs ((double) out[i] - (double) ref[i]);
                maxDiff = std::max (maxDiff, d);
                sumSq += d * d;
            }
            const double rms = std::sqrt (sumSq / (double) out.size());
            check (maxDiff < kMaxAbsTol,
                   fixture.name + " regression: maxAbsDiff " + juce::String (maxDiff) + " >= " + juce::String (kMaxAbsTol));
            check (rms < kRmsTol,
                   fixture.name + " regression: rmsDiff " + juce::String (rms) + " >= " + juce::String (kRmsTol));
        }
    }

    if (! generate && failures == 0)
        std::cout << "All Morass golden-file regression tests passed.\n";

    return failures == 0 ? 0 : 1;
}
