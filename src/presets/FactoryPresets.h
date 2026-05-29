#pragma once

#include "presets/PresetManager.h"
#include "Parameters.h"
#include <vector>

namespace vf
{
/**
    The built-in factory preset library.

    Each preset is a sparse map of (parameter id → plain value). Any parameter a
    preset does not mention is reset to its default before the preset is applied,
    so presets only need to declare what they change. Values use the same units
    as the parameter ranges in Parameters.h (dB, Hz, and 0–100 for percentages).

    This is intentionally easy to extend — append entries here (or ship them as
    user presets) to grow toward the "huge professional library" goal.
*/
inline std::vector<Preset> getFactoryPresets()
{
    using namespace vf::id;

    return {
        { "Init / Clean", {} },

        { "Pop Lead", {
            { hpFreq, 90.0f },
            { lowShelfFreq, 130.0f }, { lowShelfGain, 1.0f },
            { lowMidFreq, 300.0f },   { lowMidGain, -2.0f },  { lowMidQ, 1.0f },
            { presenceFreq, 4500.0f },{ presenceGain, 3.0f }, { presenceQ, 0.7f },
            { airFreq, 11000.0f },    { airGain, 3.0f },
            { compThresh, -22.0f }, { compRatio, 4.0f }, { compAttack, 8.0f },
            { compRelease, 100.0f }, { compMakeup, 4.0f },
            { deEssFreq, 6500.0f }, { deEssThresh, -26.0f }, { deEssAmount, 55.0f },
            { satDrive, 25.0f }, { satMix, 30.0f },
            { reverbMix, 15.0f }, { reverbSize, 45.0f } } },

        { "Warm Radio", {
            { hpFreq, 70.0f },
            { lowShelfFreq, 150.0f }, { lowShelfGain, 2.0f },
            { lowMidFreq, 350.0f },   { lowMidGain, -1.5f },
            { presenceFreq, 3500.0f },{ presenceGain, 2.0f },
            { airFreq, 10000.0f },    { airGain, 1.0f },
            { compThresh, -20.0f }, { compRatio, 3.5f }, { compAttack, 12.0f },
            { compRelease, 150.0f }, { compMakeup, 5.0f },
            { satDrive, 35.0f }, { satMix, 40.0f },
            { reverbMix, 8.0f } } },

        { "Bright Pop", {
            { hpFreq, 100.0f },
            { presenceFreq, 5000.0f }, { presenceGain, 4.0f },
            { airFreq, 12000.0f },     { airGain, 5.0f },
            { compThresh, -24.0f }, { compRatio, 4.0f }, { compMakeup, 5.0f },
            { deEssThresh, -28.0f }, { deEssAmount, 65.0f },
            { satDrive, 15.0f }, { satMix, 25.0f },
            { reverbMix, 20.0f }, { reverbSize, 50.0f } } },

        { "Podcast Voice", {
            { hpFreq, 85.0f },
            { lowMidFreq, 250.0f }, { lowMidGain, -3.0f }, { lowMidQ, 1.2f },
            { presenceFreq, 3000.0f }, { presenceGain, 3.0f },
            { airGain, 1.0f },
            { compThresh, -26.0f }, { compRatio, 5.0f }, { compAttack, 5.0f },
            { compRelease, 90.0f }, { compMakeup, 6.0f },
            { deEssThresh, -28.0f }, { deEssAmount, 60.0f },
            { satDrive, 10.0f }, { satMix, 20.0f },
            { reverbMix, 5.0f } } },

        { "Rap Vocal", {
            { hpFreq, 95.0f },
            { lowShelfFreq, 110.0f }, { lowShelfGain, 1.0f },
            { lowMidFreq, 320.0f },   { lowMidGain, -2.0f },
            { presenceFreq, 4000.0f },{ presenceGain, 4.0f },
            { airGain, 2.0f },
            { compThresh, -28.0f }, { compRatio, 6.0f }, { compAttack, 3.0f },
            { compRelease, 80.0f }, { compMakeup, 7.0f },
            { deEssAmount, 55.0f },
            { satDrive, 30.0f }, { satMix, 35.0f },
            { reverbMix, 10.0f } } },

        { "Airy Female", {
            { hpFreq, 110.0f },
            { lowMidFreq, 400.0f }, { lowMidGain, -2.0f },
            { presenceFreq, 5500.0f }, { presenceGain, 2.0f },
            { airFreq, 13000.0f }, { airGain, 6.0f },
            { compThresh, -20.0f }, { compRatio, 3.0f },
            { deEssFreq, 7000.0f }, { deEssThresh, -26.0f }, { deEssAmount, 70.0f },
            { satDrive, 12.0f }, { satMix, 25.0f },
            { reverbMix, 22.0f }, { reverbSize, 55.0f } } },

        { "Deep Male", {
            { hpFreq, 60.0f },
            { lowShelfFreq, 100.0f }, { lowShelfGain, 3.0f },
            { lowMidFreq, 300.0f },   { lowMidGain, -1.0f },
            { presenceFreq, 3500.0f },{ presenceGain, 3.0f },
            { airGain, 1.0f },
            { compThresh, -22.0f }, { compRatio, 3.5f }, { compAttack, 15.0f },
            { compRelease, 160.0f }, { compMakeup, 4.0f },
            { deEssAmount, 45.0f },
            { satDrive, 30.0f }, { satMix, 40.0f },
            { reverbMix, 14.0f } } },

        { "Vintage Crooner", {
            { hpFreq, 80.0f },
            { lowShelfFreq, 130.0f }, { lowShelfGain, 2.0f },
            { presenceFreq, 3000.0f },{ presenceGain, 1.0f },
            { airFreq, 9000.0f },     { airGain, -1.0f },
            { compThresh, -18.0f }, { compRatio, 3.0f }, { compAttack, 20.0f },
            { compRelease, 200.0f }, { compMakeup, 3.0f },
            { deEssAmount, 40.0f },
            { satDrive, 55.0f }, { satMix, 55.0f },
            { reverbMix, 25.0f }, { reverbSize, 60.0f }, { reverbDamping, 60.0f } } },

        { "Telephone FX", {
            { hpFreq, 350.0f },
            { lowShelfFreq, 200.0f }, { lowShelfGain, -6.0f },
            { lowMidFreq, 1000.0f },  { lowMidGain, 3.0f }, { lowMidQ, 1.5f },
            { presenceFreq, 3000.0f },{ presenceGain, 6.0f },
            { airGain, -6.0f },
            { compThresh, -24.0f }, { compRatio, 8.0f },
            { satDrive, 60.0f }, { satMix, 70.0f },
            { reverbMix, 0.0f } } },

        { "Intimate Ballad", {
            { hpFreq, 75.0f },
            { lowShelfGain, 1.0f },
            { lowMidFreq, 300.0f }, { lowMidGain, -1.0f },
            { presenceFreq, 4000.0f }, { presenceGain, 2.0f },
            { airGain, 3.0f },
            { compThresh, -16.0f }, { compRatio, 2.5f }, { compAttack, 25.0f },
            { compRelease, 250.0f }, { compMakeup, 2.0f },
            { deEssAmount, 50.0f },
            { satDrive, 15.0f }, { satMix, 25.0f },
            { reverbMix, 28.0f }, { reverbSize, 65.0f }, { reverbWidth, 100.0f } } },

        { "Aggressive Rock", {
            { hpFreq, 100.0f },
            { lowMidFreq, 400.0f }, { lowMidGain, -3.0f },
            { presenceFreq, 4500.0f }, { presenceGain, 5.0f },
            { airGain, 3.0f },
            { compThresh, -30.0f }, { compRatio, 8.0f }, { compAttack, 2.0f },
            { compRelease, 70.0f }, { compMakeup, 8.0f },
            { deEssAmount, 60.0f },
            { satDrive, 45.0f }, { satMix, 50.0f },
            { reverbMix, 8.0f } } },
    };
}
} // namespace vf
