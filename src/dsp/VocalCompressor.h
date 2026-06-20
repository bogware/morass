#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>

namespace morass::dsp
{
/**
    Feed-forward compressor tuned for vocals, with two features the stock
    juce::dsp::Compressor lacks:

      - **Lookahead**: the detector reads the (undelayed) signal while the output
        is delayed, so gain reduction is already engaged when a transient arrives.
        This adds latency equal to the lookahead, reported to the host.

      - **Program-dependent release**: the release time lengthens automatically the
        deeper the gain reduction is, so quick syllables recover fast while
        sustained loud passages release smoothly (less pumping).

    Detection is per-channel (independent), which is what makes Mid/Side mode
    behave differently from L/R. Make-up gain is applied by the host chain, not here.
*/
class VocalCompressor
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        const auto numCh = (int) spec.numChannels;

        env.assign ((size_t) numCh, 0.0f);
        channelPtrs.resize ((size_t) numCh);

        maxLookaheadSamples = (int) std::ceil (0.011 * sampleRate); // 11 ms ceiling
        delayLen = maxLookaheadSamples + 1;
        delay.assign ((size_t) numCh, std::vector<float> ((size_t) delayLen, 0.0f));
        writePos = 0;

        fadeLen = juce::jmax (1, (int) (0.005 * sampleRate)); // 5 ms tap crossfade
        setLookaheadMs (lookaheadMs);
        lookaheadSamples = targetLookaheadSamples;            // snap, no startup fade
        reset();
    }

    void reset()
    {
        std::fill (env.begin(), env.end(), 0.0f);
        for (auto& line : delay)
            std::fill (line.begin(), line.end(), 0.0f);
        writePos = 0;
        fadePos = 0;
    }

    void setThresholdDb (float dB)  { thresholdDb = dB; }
    void setRatio       (float r)   { ratio = juce::jmax (1.0f, r); }
    void setAttackMs    (float ms)  { attackMs = juce::jmax (0.01f, ms); }
    void setReleaseMs   (float ms)  { releaseMs = juce::jmax (1.0f, ms); }

    void setLookaheadMs (float ms)
    {
        lookaheadMs = ms;
        targetLookaheadSamples = juce::jlimit (0, maxLookaheadSamples,
                                               (int) std::round (ms * 0.001 * sampleRate));
    }

    // Reports the steady-state target; process() crossfades the delay tap up to it.
    int getLatencySamples() const noexcept { return targetLookaheadSamples; }

    void process (juce::dsp::AudioBlock<float> block)
    {
        const auto numChannels = (int) block.getNumChannels();
        const auto numSamples  = (int) block.getNumSamples();

        for (int ch = 0; ch < numChannels; ++ch)
            channelPtrs[(size_t) ch] = block.getChannelPointer ((size_t) ch);

        const float attackCoeff = std::exp (-1.0f / (attackMs * 0.001f * (float) sampleRate));
        const float slope = 1.0f / ratio - 1.0f; // <= 0
        constexpr float kneeDb = 6.0f;

        // Lookahead changed? Start a short crossfade from the old delay tap to the
        // new one, so the read position never jumps abruptly (which would click).
        if (targetLookaheadSamples != lookaheadSamples && fadePos == 0)
        {
            fadeFrom = lookaheadSamples;
            lookaheadSamples = targetLookaheadSamples;
            fadePos = fadeLen;
        }

        for (int n = 0; n < numSamples; ++n)
        {
            const int readPos    = (writePos + delayLen - lookaheadSamples) % delayLen;
            const int readPosOld = (writePos + delayLen - fadeFrom)         % delayLen;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* data = channelPtrs[(size_t) ch];
                const float in = data[n];

                // --- Gain computer on the look-ahead (current) sample. -------
                const float levelDb = juce::Decibels::gainToDecibels (std::abs (in), -100.0f);
                const float over = levelDb - thresholdDb;

                float desiredGrDb; // <= 0
                if (over <= -kneeDb * 0.5f)        desiredGrDb = 0.0f;
                else if (over >= kneeDb * 0.5f)    desiredGrDb = slope * over;
                else                                // quadratic soft knee
                {
                    const float x = over + kneeDb * 0.5f;
                    desiredGrDb = slope * (x * x) / (2.0f * kneeDb);
                }

                // --- Ballistics with program-dependent release. --------------
                float& e = env[(size_t) ch];
                float coeff;
                if (desiredGrDb < e)
                {
                    coeff = attackCoeff;
                }
                else
                {
                    const float depth   = juce::jlimit (0.0f, 1.0f, -e / 12.0f);
                    const float relMs   = releaseMs * (1.0f + depth * 3.0f); // up to 4x
                    coeff = std::exp (-1.0f / (relMs * 0.001f * (float) sampleRate));
                }
                e = coeff * e + (1.0f - coeff) * desiredGrDb;

                const float gain = juce::Decibels::decibelsToGain (e);

                // --- Apply gain to the (possibly crossfading) delayed signal. -
                float delayed = (lookaheadSamples == 0) ? in
                                                        : delay[(size_t) ch][(size_t) readPos];
                if (fadePos > 0)
                {
                    const float delayedOld = (fadeFrom == 0) ? in
                                                             : delay[(size_t) ch][(size_t) readPosOld];
                    const float t = 1.0f - (float) fadePos / (float) fadeLen; // 0 -> 1
                    delayed = delayedOld + (delayed - delayedOld) * t;
                }
                delay[(size_t) ch][(size_t) writePos] = in;
                data[n] = delayed * gain;
            }

            if (fadePos > 0)
                --fadePos;
            writePos = (writePos + 1) % delayLen;
        }
    }

private:
    double sampleRate = 44100.0;

    float thresholdDb = -18.0f;
    float ratio       = 3.0f;
    float attackMs    = 10.0f;
    float releaseMs   = 120.0f;
    float lookaheadMs = 0.0f;

    int maxLookaheadSamples = 0;
    int lookaheadSamples    = 0;    // currently-applied delay tap
    int targetLookaheadSamples = 0; // requested tap (also the reported latency)
    int fadeFrom = 0, fadePos = 0, fadeLen = 1; // delay-tap crossfade state
    int delayLen = 1;
    int writePos = 0;

    std::vector<float> env;
    std::vector<std::vector<float>> delay;
    std::vector<float*> channelPtrs;
};
} // namespace morass::dsp
