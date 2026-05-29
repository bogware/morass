#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>

namespace morass::dsp
{
/**
    Writes biquad coefficients (in JUCE's {b0,b1,b2,a0,a1,a2} order, e.g. from
    `juce::dsp::IIR::ArrayCoefficients<float>::makeXxx`) into an existing
    `IIR::Coefficients` state **in place**, normalising by a0.

    This avoids the heap allocation of `IIR::Coefficients::makeXxx(...)` (which
    returns a freshly allocated ref-counted object) on the audio thread. It keeps
    the same `Coefficients` object, so the per-channel filters of a
    `ProcessorDuplicator` that reference it stay in sync. Only the very first call
    (when the array is unsized) allocates — subsequent calls are allocation-free.
*/
inline void assignBiquad (juce::dsp::IIR::Coefficients<float>::Ptr& state,
                          const std::array<float, 6>& a)
{
    const float inv = (a[3] != 0.0f) ? 1.0f / a[3] : 1.0f;
    const float norm[5] = { a[0] * inv, a[1] * inv, a[2] * inv, a[4] * inv, a[5] * inv };

    auto& arr = state->coefficients;
    if (arr.size() != 5)
    {
        arr.clearQuick();
        for (float v : norm)
            arr.add (v);
    }
    else
    {
        auto* c = arr.getRawDataPointer();
        for (int i = 0; i < 5; ++i)
            c[i] = norm[i];
    }
}
} // namespace morass::dsp
