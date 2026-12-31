#pragma once

#include "presets/PresetManager.h"
#include "Parameters.h"
#include <vector>

namespace morass
{
/**
    The built-in factory preset library (145 presets across 14 categories).

    Each preset is a sparse map of (parameter id -> plain value); any parameter a
    preset doesn't mention is reset to its default before the preset is applied.
    Values use the same units as the parameter ranges in Parameters.h:
      - dB for gains/thresholds, Hz for frequencies, ms for times,
      - 0-100 for percentages (de-ess amount, saturation, reverb knobs),
      - choices as indices: osQuality 0/1/2, procMode 0=Stereo/1=Mid-Side,
        reverbAlgo 0=Room/1=Plate/2=Hall, *DynOn 0/1.

    Presets are grouped by category; the browser uses these categories. To grow
    the library just append more entries here.
*/
inline std::vector<Preset> getFactoryPresets()
{
    using namespace morass::id;
    std::vector<Preset> p;

    auto add = [&p] (juce::String name, juce::String category, juce::StringArray tags,
                     juce::String notes, std::map<juce::String, float> values)
    {
        Preset pr;
        pr.name = std::move (name);
        pr.category = std::move (category);
        pr.tags = std::move (tags);
        pr.author = "Factory";
        pr.notes = std::move (notes);
        pr.values = std::move (values);
        p.push_back (std::move (pr));
    };

    // ======================= Utility / Starting points =======================
    add ("Init / Clean", "Utility", { "clean", "flat" },
         "Neutral starting point — defaults only.", {});
    add ("Gentle Polish", "Utility", { "subtle", "mix" },
         "Light glue and air for an already-good take.",
         { { hpFreq, 70 }, { presenceGain, 1.5f }, { airGain, 2 }, { compThresh, -16 },
           { compRatio, 2 }, { compMakeup, 2 }, { deEssAmount, 35 }, { reverbMix, 8 } });
    add ("Clarity Boost", "Utility", { "clarity", "intelligible" },
         "Cuts mud, adds presence — instant intelligibility.",
         { { hpFreq, 90 }, { lowMidFreq, 280 }, { lowMidGain, -3 }, { presenceFreq, 3200 },
           { presenceGain, 3 }, { compThresh, -18 }, { compRatio, 3 }, { compMakeup, 3 } });
    add ("Heavy Control", "Utility", { "loud", "controlled" },
         "Aggressive leveling for unruly dynamics.",
         { { hpFreq, 90 }, { compThresh, -30 }, { compRatio, 8 }, { compAttack, 3 },
           { compRelease, 90 }, { compMakeup, 9 }, { compLookahead, 3 }, { deEssAmount, 55 } });
    add ("De-Mud", "Utility", { "mud", "corrective" },
         "Surgical low-mid clean-up, dynamic mud control.",
         { { hpFreq, 100 }, { lowMidFreq, 300 }, { lowMidGain, -2 }, { lowMidDynOn, 1 },
           { lowMidDynThresh, -28 }, { lowMidDynRange, 8 } });
    add ("De-Harsh", "Utility", { "harsh", "corrective" },
         "Dynamic presence tame for harsh/edgy mics.",
         { { hpFreq, 80 }, { presenceDynOn, 1 }, { presenceDynThresh, -22 },
           { presenceDynRange, 9 }, { deEssAmount, 55 } });
    add ("Mono Safe", "Utility", { "mono", "broadcast" },
         "Centered, no width — safe for mono fold-down.",
         { { hpFreq, 85 }, { reverbWidth, 0 }, { reverbMix, 10 }, { compRatio, 3 } });
    add ("Reset Tone, Keep FX", "Utility", { "reset" },
         "Flat tone with a touch of space.",
         { { reverbMix, 14 }, { reverbSize, 45 } });

    // ============================== Pop ======================================
    add ("Pop Lead Bright", "Pop", { "female", "bright", "lead" },
         "Crisp modern pop lead with sparkle.",
         { { hpFreq, 95 }, { presenceFreq, 4500 }, { presenceGain, 3.5f }, { airFreq, 11000 },
           { airGain, 4 }, { compThresh, -22 }, { compRatio, 4 }, { compMakeup, 4 },
           { compLookahead, 2 }, { deEssAmount, 60 }, { satDrive, 20 }, { satMix, 28 },
           { reverbMix, 16 }, { reverbAlgo, 1 }, { reverbPredelay, 18 } });
    add ("Pop Lead Warm", "Pop", { "warm", "lead" },
         "Smooth pop lead, warmer top end.",
         { { hpFreq, 80 }, { lowShelfGain, 1.5f }, { presenceGain, 2.5f }, { airGain, 2 },
           { compThresh, -20 }, { compRatio, 3.5f }, { compMakeup, 4 }, { satDrive, 30 },
           { satMix, 35 }, { reverbMix, 14 } });
    add ("Modern Diva", "Pop", { "female", "big", "lead" },
         "Big, polished diva vocal.",
         { { hpFreq, 100 }, { presenceFreq, 5000 }, { presenceGain, 4 }, { airGain, 5 },
           { compThresh, -24 }, { compRatio, 5 }, { compMakeup, 6 }, { compLookahead, 3 },
           { deEssAmount, 65 }, { presenceDynOn, 1 }, { presenceDynThresh, -20 },
           { reverbMix, 20 }, { reverbAlgo, 1 }, { reverbPredelay, 22 } });
    add ("Synth-Pop Vox", "Pop", { "electronic", "bright" },
         "Tight, bright vocal that sits over synths.",
         { { hpFreq, 110 }, { lowMidGain, -2 }, { presenceGain, 4 }, { airGain, 4 },
           { compThresh, -26 }, { compRatio, 6 }, { compMakeup, 7 }, { satDrive, 25 },
           { reverbMix, 18 }, { reverbAlgo, 1 } });
    add ("Pop Backing Stack", "Pop", { "backing", "harmony" },
         "Sits behind the lead — recessed presence.",
         { { hpFreq, 120 }, { presenceGain, 1 }, { airGain, 3 }, { compThresh, -22 },
           { compRatio, 4 }, { reverbMix, 24 }, { reverbWidth, 100 }, { reverbAlgo, 1 } });
    add ("Teen Pop Sheen", "Pop", { "bright", "airy" },
         "Glossy, airy, lots of top.",
         { { hpFreq, 110 }, { presenceGain, 3 }, { airFreq, 13000 }, { airGain, 6 },
           { deEssAmount, 70 }, { compThresh, -22 }, { compRatio, 4 }, { reverbMix, 18 } });
    add ("Dance Pop Lead", "Pop", { "edm", "loud" },
         "Loud and forward for the drop.",
         { { hpFreq, 100 }, { presenceGain, 4 }, { airGain, 3 }, { compThresh, -28 },
           { compRatio, 8 }, { compMakeup, 8 }, { satDrive, 35 }, { satMix, 40 },
           { reverbMix, 12 } });
    add ("Intimate Pop", "Pop", { "soft", "close" },
         "Close, breathy, intimate pop verse.",
         { { hpFreq, 75 }, { lowShelfGain, 1 }, { presenceGain, 2 }, { airGain, 3 },
           { compThresh, -16 }, { compRatio, 2.5f }, { compMakeup, 2 }, { reverbMix, 22 },
           { reverbSize, 60 }, { reverbPredelay, 25 } });
    add ("Pop Punch", "Pop", { "punchy", "lead" },
         "Punchy transients, controlled tail.",
         { { hpFreq, 95 }, { presenceGain, 3 }, { compThresh, -24 }, { compRatio, 5 },
           { compAttack, 12 }, { compRelease, 90 }, { compMakeup, 6 }, { satDrive, 22 } });
    add ("Festival Lead", "Pop", { "big", "wide" },
         "Wide, energetic festival lead.",
         { { hpFreq, 100 }, { presenceGain, 4 }, { airGain, 4 }, { compThresh, -26 },
           { compRatio, 6 }, { compMakeup, 7 }, { reverbMix, 20 }, { reverbWidth, 100 },
           { reverbAlgo, 2 }, { reverbPredelay, 20 } });
    add ("Glass Vocal", "Pop", { "airy", "ethereal" },
         "Ethereal, glassy top with long tail.",
         { { hpFreq, 120 }, { presenceGain, 2 }, { airGain, 6 }, { reverbMix, 30 },
           { reverbSize, 70 }, { reverbAlgo, 2 }, { reverbPredelay, 30 } });
    add ("Pop Doubles Glue", "Pop", { "doubles", "glue" },
         "Glue for stacked double-tracks.",
         { { hpFreq, 110 }, { compThresh, -20 }, { compRatio, 4 }, { satDrive, 25 },
           { satMix, 35 }, { reverbMix, 12 }, { procMode, 1 } });

    // ============================== Rock =====================================
    add ("Rock Lead Gritty", "Rock", { "male", "gritty", "lead" },
         "Driven, in-your-face rock lead.",
         { { hpFreq, 100 }, { lowMidGain, -2 }, { presenceFreq, 3500 }, { presenceGain, 4 },
           { compThresh, -28 }, { compRatio, 6 }, { compMakeup, 8 }, { satDrive, 45 },
           { satMix, 50 }, { osQuality, 2 }, { reverbMix, 10 } });
    add ("Arena Rock", "Rock", { "big", "anthem" },
         "Anthemic, wide, powerful.",
         { { hpFreq, 90 }, { presenceGain, 4 }, { airGain, 3 }, { compThresh, -26 },
           { compRatio, 6 }, { compMakeup, 7 }, { satDrive, 35 }, { reverbMix, 18 },
           { reverbAlgo, 2 }, { reverbSize, 70 } });
    add ("Punk Shout", "Rock", { "aggressive", "raw" },
         "Raw, aggressive, heavily compressed.",
         { { hpFreq, 110 }, { presenceGain, 5 }, { compThresh, -32 }, { compRatio, 10 },
           { compAttack, 2 }, { compMakeup, 9 }, { satDrive, 55 }, { satMix, 60 }, { osQuality, 2 } });
    add ("Indie Rock Vox", "Rock", { "indie", "vintage" },
         "Vintage-flavored indie vocal.",
         { { hpFreq, 85 }, { lowShelfGain, 1 }, { presenceGain, 2 }, { airGain, -1 },
           { compThresh, -20 }, { compRatio, 3.5f }, { satDrive, 40 }, { satMix, 45 },
           { reverbMix, 16 } });
    add ("Metal Scream", "Rock", { "metal", "extreme" },
         "Cutting, dense, maximum control.",
         { { hpFreq, 120 }, { lowMidGain, -3 }, { presenceGain, 6 }, { compThresh, -34 },
           { compRatio, 12 }, { compMakeup, 10 }, { satDrive, 60 }, { satMix, 65 },
           { osQuality, 2 }, { presenceDynOn, 1 }, { presenceDynThresh, -18 } });
    add ("Grunge Vocal", "Rock", { "grunge", "raw" },
         "Loose, mid-forward, slightly dirty.",
         { { hpFreq, 90 }, { lowMidFreq, 500 }, { lowMidGain, 1 }, { presenceGain, 2 },
           { compThresh, -22 }, { compRatio, 4 }, { satDrive, 50 }, { satMix, 50 } });
    add ("Classic Rock Lead", "Rock", { "vintage", "lead" },
         "70s/80s rock lead character.",
         { { hpFreq, 85 }, { presenceGain, 3 }, { airGain, 2 }, { compThresh, -22 },
           { compRatio, 4 }, { compMakeup, 5 }, { satDrive, 40 }, { satMix, 45 },
           { reverbMix, 16 }, { reverbAlgo, 1 } });
    add ("Stadium Backing", "Rock", { "backing", "wide" },
         "Big gang-vocal backing bed.",
         { { hpFreq, 120 }, { presenceGain, 1 }, { compThresh, -24 }, { compRatio, 5 },
           { reverbMix, 26 }, { reverbWidth, 100 }, { reverbAlgo, 2 } });
    add ("Alt Rock Tight", "Rock", { "modern", "tight" },
         "Tight, modern alt-rock vocal.",
         { { hpFreq, 100 }, { presenceGain, 3.5f }, { airGain, 2 }, { compThresh, -26 },
           { compRatio, 6 }, { compMakeup, 7 }, { deEssAmount, 50 }, { satDrive, 30 } });
    add ("Ballad Power", "Rock", { "ballad", "emotional" },
         "Power-ballad lead, controlled but open.",
         { { hpFreq, 80 }, { presenceGain, 3 }, { airGain, 3 }, { compThresh, -20 },
           { compRatio, 3.5f }, { compMakeup, 4 }, { reverbMix, 22 }, { reverbSize, 65 },
           { reverbAlgo, 2 }, { reverbPredelay, 28 } });

    // ============================ Hip-Hop ====================================
    add ("Rap Lead Modern", "Hip-Hop", { "rap", "modern", "lead" },
         "Upfront, punchy modern rap lead.",
         { { hpFreq, 95 }, { lowShelfGain, 1 }, { lowMidGain, -2 }, { presenceGain, 4 },
           { compThresh, -28 }, { compRatio, 6 }, { compAttack, 3 }, { compMakeup, 8 },
           { satDrive, 30 }, { satMix, 35 }, { reverbMix, 8 } });
    add ("Trap Vox", "Hip-Hop", { "trap", "bright" },
         "Bright trap vocal with slap-ready tail.",
         { { hpFreq, 100 }, { presenceGain, 4 }, { airGain, 4 }, { compThresh, -30 },
           { compRatio, 8 }, { compMakeup, 9 }, { deEssAmount, 60 }, { reverbMix, 12 },
           { reverbAlgo, 1 }, { reverbPredelay, 15 } });
    add ("Old School Rap", "Hip-Hop", { "vintage", "rap" },
         "Dry, mid-forward old-school sound.",
         { { hpFreq, 110 }, { lowMidGain, 1 }, { presenceGain, 3 }, { airGain, -1 },
           { compThresh, -24 }, { compRatio, 5 }, { satDrive, 40 }, { satMix, 45 },
           { reverbMix, 4 } });
    add ("Drill Vocal", "Hip-Hop", { "drill", "dark" },
         "Dark, gritty, aggressive drill tone.",
         { { hpFreq, 90 }, { lowShelfGain, 2 }, { presenceGain, 3 }, { airGain, -2 },
           { compThresh, -30 }, { compRatio, 8 }, { satDrive, 50 }, { satMix, 50 } });
    add ("Melodic Rap", "Hip-Hop", { "melodic", "autotune-ready" },
         "Smooth melodic rap, ready for tuning.",
         { { hpFreq, 95 }, { presenceGain, 3 }, { airGain, 3 }, { compThresh, -24 },
           { compRatio, 5 }, { compMakeup, 6 }, { satDrive, 20 }, { reverbMix, 16 },
           { reverbAlgo, 1 } });
    add ("Ad-Lib Throw", "Hip-Hop", { "adlib", "wide" },
         "Wide, washed ad-lib treatment.",
         { { hpFreq, 130 }, { presenceGain, 2 }, { compThresh, -22 }, { compRatio, 4 },
           { reverbMix, 34 }, { reverbSize, 70 }, { reverbWidth, 100 }, { reverbPredelay, 35 },
           { reverbAlgo, 2 } });
    add ("Boom Bap Vox", "Hip-Hop", { "vintage", "warm" },
         "Warm, saturated boom-bap character.",
         { { hpFreq, 100 }, { lowShelfGain, 2 }, { presenceGain, 2 }, { airGain, -2 },
           { compThresh, -22 }, { compRatio, 4 }, { satDrive, 55 }, { satMix, 55 } });
    add ("Hard 808 Cut", "Hip-Hop", { "loud", "cut" },
         "Cuts through dense 808-heavy beats.",
         { { hpFreq, 120 }, { lowMidGain, -3 }, { presenceGain, 5 }, { compThresh, -30 },
           { compRatio, 10 }, { compMakeup, 9 }, { deEssAmount, 55 }, { satDrive, 35 } });
    add ("Lo Rap Intimate", "Hip-Hop", { "intimate", "lofi" },
         "Close, lo-fi, conversational rap.",
         { { hpFreq, 85 }, { airGain, -3 }, { compThresh, -18 }, { compRatio, 3 },
           { satDrive, 45 }, { satMix, 45 }, { reverbMix, 6 } });
    add ("Hype Chant", "Hip-Hop", { "chant", "group" },
         "Group-chant hype energy.",
         { { hpFreq, 110 }, { presenceGain, 3 }, { compThresh, -26 }, { compRatio, 6 },
           { reverbMix, 20 }, { reverbWidth, 100 }, { procMode, 1 } });

    // =========================== R&B / Soul ==================================
    add ("Silky R&B Lead", "R&B / Soul", { "silky", "smooth", "lead" },
         "Smooth, silky R&B lead with air.",
         { { hpFreq, 85 }, { lowShelfGain, 1 }, { presenceGain, 2 }, { airFreq, 12000 },
           { airGain, 5 }, { compThresh, -20 }, { compRatio, 3.5f }, { compMakeup, 4 },
           { deEssAmount, 65 }, { reverbMix, 18 }, { reverbAlgo, 1 } });
    add ("Neo-Soul Warm", "R&B / Soul", { "warm", "vintage" },
         "Warm, round neo-soul tone.",
         { { hpFreq, 75 }, { lowShelfGain, 2 }, { lowMidGain, 1 }, { presenceGain, 1 },
           { airGain, 2 }, { compThresh, -18 }, { compRatio, 3 }, { satDrive, 35 },
           { satMix, 40 }, { reverbMix, 16 } });
    add ("Soul Belter", "R&B / Soul", { "powerful", "belt" },
         "Controlled power for big belts.",
         { { hpFreq, 90 }, { presenceGain, 3 }, { airGain, 3 }, { compThresh, -26 },
           { compRatio, 6 }, { compMakeup, 7 }, { compLookahead, 3 }, { presenceDynOn, 1 },
           { presenceDynThresh, -20 }, { reverbMix, 18 } });
    add ("Quiet Storm", "R&B / Soul", { "smooth", "late-night" },
         "Late-night smooth and intimate.",
         { { hpFreq, 70 }, { lowShelfGain, 2 }, { presenceGain, 1.5f }, { airGain, 3 },
           { compThresh, -16 }, { compRatio, 2.5f }, { reverbMix, 22 }, { reverbSize, 60 },
           { reverbPredelay, 28 } });
    add ("Modern R&B Sheen", "R&B / Soul", { "modern", "bright" },
         "Glossy modern R&B production sheen.",
         { { hpFreq, 95 }, { presenceGain, 3 }, { airFreq, 13000 }, { airGain, 6 },
           { deEssAmount, 70 }, { compThresh, -22 }, { compRatio, 4 }, { reverbMix, 16 },
           { reverbAlgo, 1 } });
    add ("Gospel Lead", "R&B / Soul", { "gospel", "big" },
         "Big, open gospel lead.",
         { { hpFreq, 85 }, { presenceGain, 3 }, { airGain, 4 }, { compThresh, -22 },
           { compRatio, 4 }, { compMakeup, 5 }, { reverbMix, 24 }, { reverbSize, 75 },
           { reverbAlgo, 2 }, { reverbPredelay, 25 } });
    add ("Motown Throwback", "R&B / Soul", { "vintage", "mono" },
         "Vintage mono-flavored soul.",
         { { hpFreq, 110 }, { presenceGain, 2 }, { airGain, -2 }, { compThresh, -20 },
           { compRatio, 4 }, { satDrive, 50 }, { satMix, 55 }, { reverbWidth, 0 },
           { reverbMix, 12 } });
    add ("Falsetto Float", "R&B / Soul", { "falsetto", "airy" },
         "Airy falsetto that floats above the track.",
         { { hpFreq, 130 }, { presenceGain, 1 }, { airGain, 6 }, { compThresh, -20 },
           { compRatio, 3 }, { reverbMix, 26 }, { reverbSize, 70 }, { reverbAlgo, 2 } });
    add ("Smooth Doubles", "R&B / Soul", { "doubles", "wide" },
         "Wide, glued harmony stack.",
         { { hpFreq, 110 }, { presenceGain, 1 }, { compThresh, -20 }, { compRatio, 4 },
           { satDrive, 25 }, { reverbMix, 18 }, { procMode, 1 }, { reverbWidth, 100 } });
    add ("Bedroom Soul", "R&B / Soul", { "lofi", "intimate" },
         "Lo-fi intimate bedroom soul.",
         { { hpFreq, 80 }, { airGain, -2 }, { compThresh, -16 }, { compRatio, 3 },
           { satDrive, 45 }, { satMix, 50 }, { reverbMix, 14 } });

    // ============================ Electronic =================================
    add ("EDM Topline", "Electronic", { "edm", "bright", "lead" },
         "Bright, loud topline for the drop.",
         { { hpFreq, 110 }, { presenceGain, 4 }, { airGain, 5 }, { compThresh, -30 },
           { compRatio, 8 }, { compMakeup, 9 }, { deEssAmount, 65 }, { reverbMix, 16 },
           { reverbAlgo, 1 } });
    add ("Future Bass Vox", "Electronic", { "futurebass", "wide" },
         "Wide, lush, chopped-ready.",
         { { hpFreq, 120 }, { presenceGain, 3 }, { airGain, 4 }, { compThresh, -26 },
           { compRatio, 6 }, { reverbMix, 24 }, { reverbWidth, 100 }, { reverbAlgo, 2 },
           { reverbPredelay, 20 } });
    add ("House Diva Stab", "Electronic", { "house", "stab" },
         "Punchy house vocal stab.",
         { { hpFreq, 120 }, { lowMidGain, -2 }, { presenceGain, 4 }, { compThresh, -28 },
           { compRatio, 8 }, { compMakeup, 8 }, { satDrive, 30 }, { reverbMix, 14 } });
    add ("Synthwave Croon", "Electronic", { "synthwave", "retro" },
         "Retro 80s synthwave vocal.",
         { { hpFreq, 90 }, { presenceGain, 2 }, { airGain, 2 }, { compThresh, -22 },
           { compRatio, 4 }, { satDrive, 35 }, { reverbMix, 26 }, { reverbAlgo, 1 },
           { reverbSize, 65 } });
    add ("Techno Robot", "Electronic", { "robot", "fx" },
         "Cold, narrow, machine-like.",
         { { hpFreq, 150 }, { lowMidGain, 2 }, { presenceGain, 5 }, { airGain, -3 },
           { compThresh, -28 }, { compRatio, 10 }, { satDrive, 60 }, { satMix, 60 },
           { reverbWidth, 0 } });
    add ("Dubstep Shout", "Electronic", { "dubstep", "loud" },
         "Loud, gnarly, saturated shout.",
         { { hpFreq, 110 }, { presenceGain, 5 }, { compThresh, -32 }, { compRatio, 12 },
           { compMakeup, 10 }, { satDrive, 65 }, { satMix, 65 }, { osQuality, 2 } });
    add ("Ambient Whisper", "Electronic", { "ambient", "ethereal" },
         "Ethereal whispered pad-vocal.",
         { { hpFreq, 140 }, { presenceGain, 1 }, { airGain, 6 }, { compThresh, -18 },
           { compRatio, 3 }, { reverbMix, 45 }, { reverbSize, 85 }, { reverbAlgo, 2 },
           { reverbPredelay, 40 } });
    add ("Trance Lead", "Electronic", { "trance", "uplifting" },
         "Uplifting, wide trance lead.",
         { { hpFreq, 110 }, { presenceGain, 3 }, { airGain, 4 }, { compThresh, -26 },
           { compRatio, 6 }, { reverbMix, 28 }, { reverbWidth, 100 }, { reverbAlgo, 2 } });
    add ("Glitch Chop", "Electronic", { "glitch", "fx" },
         "Tight and dry for chopping/gating.",
         { { hpFreq, 120 }, { presenceGain, 3 }, { compThresh, -28 }, { compRatio, 8 },
           { reverbMix, 0 }, { satDrive, 30 } });
    add ("Hyperpop Bright", "Electronic", { "hyperpop", "extreme" },
         "Extreme bright, crushed, modern.",
         { { hpFreq, 130 }, { presenceGain, 6 }, { airGain, 7 }, { compThresh, -32 },
           { compRatio, 12 }, { compMakeup, 10 }, { deEssAmount, 75 }, { satDrive, 50 },
           { presenceDynOn, 1 }, { presenceDynThresh, -16 } });

    // ============================= Country ===================================
    add ("Country Lead Clean", "Country", { "clean", "lead" },
         "Clean, honest country lead.",
         { { hpFreq, 85 }, { presenceGain, 2.5f }, { airGain, 3 }, { compThresh, -20 },
           { compRatio, 3.5f }, { compMakeup, 4 }, { deEssAmount, 50 }, { reverbMix, 14 },
           { reverbAlgo, 1 } });
    add ("Nashville Polish", "Country", { "polished", "modern" },
         "Polished modern Nashville sound.",
         { { hpFreq, 90 }, { presenceGain, 3 }, { airGain, 4 }, { compThresh, -22 },
           { compRatio, 4 }, { compMakeup, 5 }, { deEssAmount, 60 }, { reverbMix, 16 } });
    add ("Outlaw Grit", "Country", { "vintage", "gritty" },
         "Dusty, characterful outlaw tone.",
         { { hpFreq, 80 }, { lowShelfGain, 1 }, { presenceGain, 2 }, { airGain, -1 },
           { compThresh, -20 }, { compRatio, 3.5f }, { satDrive, 45 }, { satMix, 50 } });
    add ("Country Ballad", "Country", { "ballad", "emotional" },
         "Tender country ballad.",
         { { hpFreq, 75 }, { presenceGain, 2 }, { airGain, 3 }, { compThresh, -18 },
           { compRatio, 3 }, { reverbMix, 22 }, { reverbSize, 65 }, { reverbPredelay, 25 } });
    add ("Bro-Country Punch", "Country", { "modern", "punchy" },
         "Punchy, radio-ready bro-country.",
         { { hpFreq, 95 }, { presenceGain, 4 }, { compThresh, -26 }, { compRatio, 6 },
           { compMakeup, 7 }, { satDrive, 30 }, { reverbMix, 12 } });
    add ("Bluegrass Close", "Country", { "acoustic", "close" },
         "Close, natural bluegrass vocal.",
         { { hpFreq, 85 }, { presenceGain, 2 }, { airGain, 2 }, { compThresh, -16 },
           { compRatio, 2.5f }, { reverbMix, 12 }, { reverbAlgo, 0 } });
    add ("Honky-Tonk", "Country", { "vintage", "twang" },
         "Twangy vintage honky-tonk.",
         { { hpFreq, 110 }, { presenceFreq, 3000 }, { presenceGain, 4 }, { airGain, -2 },
           { compThresh, -20 }, { compRatio, 4 }, { satDrive, 50 }, { reverbMix, 14 } });
    add ("Country Duet Wide", "Country", { "duet", "wide" },
         "Wide treatment for duets/harmonies.",
         { { hpFreq, 95 }, { presenceGain, 2 }, { compThresh, -20 }, { compRatio, 4 },
           { reverbMix, 18 }, { reverbWidth, 100 }, { procMode, 1 } });

    // ========================= Acoustic / Folk ===============================
    add ("Singer-Songwriter", "Acoustic / Folk", { "natural", "intimate" },
         "Natural, intimate, minimal processing.",
         { { hpFreq, 80 }, { presenceGain, 1.5f }, { airGain, 2 }, { compThresh, -16 },
           { compRatio, 2.5f }, { reverbMix, 12 }, { reverbAlgo, 0 } });
    add ("Folk Warmth", "Acoustic / Folk", { "warm", "vintage" },
         "Warm, woody folk character.",
         { { hpFreq, 75 }, { lowShelfGain, 1.5f }, { presenceGain, 1 }, { airGain, 1 },
           { compThresh, -16 }, { compRatio, 2.5f }, { satDrive, 30 }, { satMix, 35 },
           { reverbMix, 14 } });
    add ("Coffeehouse", "Acoustic / Folk", { "intimate", "dry" },
         "Dry, close coffeehouse feel.",
         { { hpFreq, 85 }, { presenceGain, 2 }, { airGain, 2 }, { compThresh, -14 },
           { compRatio, 2 }, { reverbMix, 8 } });
    add ("Open Air Folk", "Acoustic / Folk", { "open", "spacious" },
         "Spacious, breathy, open.",
         { { hpFreq, 80 }, { presenceGain, 2 }, { airGain, 4 }, { compThresh, -16 },
           { compRatio, 2.5f }, { reverbMix, 24 }, { reverbSize, 70 }, { reverbPredelay, 25 } });
    add ("Whispered Folk", "Acoustic / Folk", { "soft", "breathy" },
         "Very soft, breathy delivery.",
         { { hpFreq, 90 }, { presenceGain, 1 }, { airGain, 4 }, { compThresh, -14 },
           { compRatio, 2 }, { deEssAmount, 55 }, { reverbMix, 20 } });
    add ("Storyteller", "Acoustic / Folk", { "spoken", "clear" },
         "Clear, present, story-driven.",
         { { hpFreq, 90 }, { lowMidGain, -2 }, { presenceFreq, 3000 }, { presenceGain, 3 },
           { compThresh, -18 }, { compRatio, 3 }, { reverbMix, 10 } });
    add ("Live Acoustic", "Acoustic / Folk", { "live", "natural" },
         "Natural live-room ambience.",
         { { hpFreq, 85 }, { presenceGain, 2 }, { airGain, 2 }, { compThresh, -18 },
           { compRatio, 3 }, { reverbMix, 18 }, { reverbAlgo, 0 }, { reverbSize, 55 } });
    add ("Fingerstyle Vox", "Acoustic / Folk", { "delicate" },
         "Delicate vocal to sit with fingerpicked guitar.",
         { { hpFreq, 90 }, { presenceGain, 2 }, { airGain, 3 }, { compThresh, -15 },
           { compRatio, 2.5f }, { reverbMix, 14 } });

    // ============================== Jazz =====================================
    add ("Jazz Crooner", "Jazz", { "vintage", "warm" },
         "Warm, intimate jazz crooner.",
         { { hpFreq, 80 }, { lowShelfGain, 2 }, { presenceGain, 1 }, { airGain, 1 },
           { compThresh, -16 }, { compRatio, 2.5f }, { satDrive, 35 }, { satMix, 40 },
           { reverbMix, 18 }, { reverbAlgo, 1 } });
    add ("Smoky Club", "Jazz", { "smoky", "intimate" },
         "Smoky late-night club tone.",
         { { hpFreq, 75 }, { lowShelfGain, 1 }, { airGain, -1 }, { compThresh, -16 },
           { compRatio, 3 }, { satDrive, 45 }, { satMix, 50 }, { reverbMix, 16 } });
    add ("Big Band Lead", "Jazz", { "big-band", "bright" },
         "Forward lead to cut a big band.",
         { { hpFreq, 90 }, { presenceGain, 3 }, { airGain, 2 }, { compThresh, -20 },
           { compRatio, 4 }, { compMakeup, 4 }, { reverbMix, 16 }, { reverbAlgo, 1 } });
    add ("Bossa Soft", "Jazz", { "bossa", "soft" },
         "Soft, close bossa-nova vocal.",
         { { hpFreq, 85 }, { presenceGain, 1.5f }, { airGain, 3 }, { compThresh, -14 },
           { compRatio, 2 }, { reverbMix, 14 } });
    add ("Vocal Jazz Trio", "Jazz", { "natural", "acoustic" },
         "Natural vocal for an intimate trio.",
         { { hpFreq, 80 }, { presenceGain, 2 }, { airGain, 2 }, { compThresh, -16 },
           { compRatio, 2.5f }, { reverbMix, 16 }, { reverbAlgo, 0 }, { reverbSize, 55 } });
    add ("Scat Bright", "Jazz", { "bright", "agile" },
         "Bright and agile for scat lines.",
         { { hpFreq, 95 }, { presenceGain, 3 }, { airGain, 3 }, { compThresh, -18 },
           { compRatio, 3 }, { deEssAmount, 50 }, { reverbMix, 14 } });

    // ========================== Podcast / VO =================================
    add ("Podcast Host", "Podcast / VO", { "spoken", "clear", "broadcast" },
         "Clear, consistent podcast voice.",
         { { hpFreq, 90 }, { lowMidFreq, 250 }, { lowMidGain, -3 }, { presenceFreq, 3000 },
           { presenceGain, 3 }, { compThresh, -26 }, { compRatio, 5 }, { compAttack, 5 },
           { compMakeup, 6 }, { deEssAmount, 60 }, { reverbMix, 4 } });
    add ("Radio Voice", "Podcast / VO", { "broadcast", "warm" },
         "Big, warm broadcast radio voice.",
         { { hpFreq, 70 }, { lowShelfGain, 3 }, { presenceGain, 3 }, { compThresh, -28 },
           { compRatio, 6 }, { compMakeup, 8 }, { satDrive, 35 }, { satMix, 40 } });
    add ("Audiobook Neutral", "Podcast / VO", { "neutral", "long-form" },
         "Even, fatigue-free long-form read.",
         { { hpFreq, 85 }, { lowMidGain, -2 }, { presenceGain, 2 }, { compThresh, -24 },
           { compRatio, 4 }, { compMakeup, 5 }, { deEssAmount, 55 } });
    add ("Commercial VO", "Podcast / VO", { "punchy", "ad" },
         "Punchy, upbeat commercial read.",
         { { hpFreq, 90 }, { presenceGain, 4 }, { airGain, 2 }, { compThresh, -28 },
           { compRatio, 6 }, { compMakeup, 8 }, { satDrive, 25 } });
    add ("Movie Trailer", "Podcast / VO", { "deep", "epic" },
         "Deep, epic trailer voice.",
         { { hpFreq, 60 }, { lowShelfFreq, 100 }, { lowShelfGain, 4 }, { presenceGain, 2 },
           { compThresh, -26 }, { compRatio, 6 }, { compMakeup, 7 }, { satDrive, 30 },
           { reverbMix, 12 }, { reverbSize, 60 } });
    add ("Zoom / Calls", "Podcast / VO", { "intelligible", "telecom" },
         "Clean up for calls and conferencing.",
         { { hpFreq, 120 }, { lowMidGain, -3 }, { presenceGain, 4 }, { compThresh, -26 },
           { compRatio, 6 }, { compMakeup, 6 }, { deEssAmount, 60 }, { reverbMix, 0 } });
    add ("Gaming Streamer", "Podcast / VO", { "stream", "bright" },
         "Bright, energetic streamer mic.",
         { { hpFreq, 95 }, { presenceGain, 4 }, { airGain, 3 }, { compThresh, -28 },
           { compRatio, 6 }, { compMakeup, 7 }, { deEssAmount, 55 } });
    add ("Narration Warm", "Podcast / VO", { "warm", "documentary" },
         "Warm documentary narration.",
         { { hpFreq, 75 }, { lowShelfGain, 2 }, { presenceGain, 2 }, { compThresh, -22 },
           { compRatio, 4 }, { compMakeup, 5 }, { satDrive, 25 } });
    add ("Whisper ASMR", "Podcast / VO", { "asmr", "intimate" },
         "Ultra-close, detailed whisper.",
         { { hpFreq, 60 }, { presenceGain, 1 }, { airGain, 5 }, { compThresh, -16 },
           { compRatio, 2.5f }, { deEssAmount, 50 } });
    add ("Phone / Megaphone", "Podcast / VO", { "fx", "telephone" },
         "Lo-fi telephone / megaphone effect.",
         { { hpFreq, 350 }, { lowShelfGain, -6 }, { lowMidFreq, 1000 }, { lowMidGain, 4 },
           { presenceFreq, 3000 }, { presenceGain, 6 }, { airGain, -6 }, { compThresh, -24 },
           { compRatio, 8 }, { satDrive, 60 }, { satMix, 70 }, { reverbMix, 0 } });

    // ========================= Lo-Fi / Vintage ===============================
    add ("Tape Saturated", "Lo-Fi / Vintage", { "tape", "warm" },
         "Warm analog tape coloration.",
         { { hpFreq, 80 }, { lowShelfGain, 1 }, { airGain, -2 }, { compThresh, -18 },
           { compRatio, 3 }, { satDrive, 60 }, { satMix, 60 }, { reverbMix, 12 } });
    add ("Vinyl Crooner", "Lo-Fi / Vintage", { "vinyl", "mono" },
         "Old-record mono crooner.",
         { { hpFreq, 120 }, { presenceGain, 1 }, { airGain, -4 }, { compThresh, -18 },
           { compRatio, 4 }, { satDrive, 55 }, { satMix, 60 }, { reverbWidth, 0 } });
    add ("AM Radio", "Lo-Fi / Vintage", { "radio", "fx" },
         "Band-limited AM-radio character.",
         { { hpFreq, 250 }, { lowShelfGain, -4 }, { lowMidFreq, 1000 }, { lowMidGain, 3 },
           { airGain, -6 }, { satDrive, 50 }, { satMix, 60 } });
    add ("Dusty Sampler", "Lo-Fi / Vintage", { "lofi", "sampler" },
         "Crunchy, dusty sampled-vocal vibe.",
         { { hpFreq, 110 }, { airGain, -5 }, { compThresh, -22 }, { compRatio, 5 },
           { satDrive, 65 }, { satMix, 65 } });
    add ("60s Pop", "Lo-Fi / Vintage", { "retro", "bright" },
         "Bright 60s pop with plate.",
         { { hpFreq, 130 }, { presenceGain, 3 }, { airGain, -1 }, { compThresh, -18 },
           { compRatio, 4 }, { satDrive, 40 }, { reverbMix, 22 }, { reverbAlgo, 1 } });
    add ("Cassette Demo", "Lo-Fi / Vintage", { "cassette", "lofi" },
         "Wobbly cassette demo feel.",
         { { hpFreq, 100 }, { lowShelfGain, 1 }, { airGain, -4 }, { satDrive, 55 },
           { satMix, 55 }, { reverbMix, 10 } });
    add ("Warm Crackle", "Lo-Fi / Vintage", { "warm", "intimate" },
         "Cozy, warm, slightly dark.",
         { { hpFreq, 70 }, { lowShelfGain, 3 }, { airGain, -3 }, { compThresh, -16 },
           { compRatio, 3 }, { satDrive, 45 }, { satMix, 50 } });
    add ("Vintage Plate Lead", "Lo-Fi / Vintage", { "plate", "retro" },
         "Classic plate-drenched lead.",
         { { hpFreq, 90 }, { presenceGain, 2 }, { airGain, 1 }, { compThresh, -20 },
           { compRatio, 4 }, { satDrive, 35 }, { reverbMix, 28 }, { reverbAlgo, 1 },
           { reverbSize, 60 }, { reverbPredelay, 20 } });

    // ============================ Creative FX ================================
    add ("Huge Hall", "Creative FX", { "hall", "wide", "fx" },
         "Massive cathedral-like space.",
         { { hpFreq, 100 }, { presenceGain, 2 }, { airGain, 3 }, { reverbMix, 50 },
           { reverbSize, 95 }, { reverbAlgo, 2 }, { reverbPredelay, 40 }, { reverbWidth, 100 } });
    add ("Dream Wash", "Creative FX", { "ambient", "ethereal" },
         "Washed-out dreamy ambience.",
         { { hpFreq, 120 }, { airGain, 5 }, { compThresh, -18 }, { reverbMix, 55 },
           { reverbSize, 90 }, { reverbAlgo, 2 }, { reverbPredelay, 35 } });
    add ("Slap Verb", "Creative FX", { "slap", "retro" },
         "Short slappy retro space.",
         { { hpFreq, 90 }, { presenceGain, 2 }, { reverbMix, 22 }, { reverbSize, 30 },
           { reverbPredelay, 8 }, { reverbAlgo, 0 } });
    add ("Robot Voice", "Creative FX", { "robot", "fx" },
         "Cold metallic robot timbre.",
         { { hpFreq, 200 }, { lowMidGain, 3 }, { presenceGain, 6 }, { airGain, -4 },
           { compThresh, -30 }, { compRatio, 12 }, { satDrive, 70 }, { satMix, 70 },
           { reverbWidth, 0 } });
    add ("Megaphone Yell", "Creative FX", { "megaphone", "distorted" },
         "Distorted bullhorn shout.",
         { { hpFreq, 400 }, { lowMidFreq, 1000 }, { lowMidGain, 5 }, { presenceGain, 6 },
           { airGain, -6 }, { satDrive, 80 }, { satMix, 85 } });
    add ("Underwater", "Creative FX", { "filtered", "fx" },
         "Muffled, submerged effect.",
         { { hpFreq, 60 }, { presenceGain, -8 }, { airGain, -6 }, { lowMidGain, 3 },
           { reverbMix, 30 }, { reverbDamping, 90 } });
    add ("Ghost Whisper", "Creative FX", { "ethereal", "spooky" },
         "Distant, spooky whisper.",
         { { hpFreq, 150 }, { presenceGain, 1 }, { airGain, 4 }, { reverbMix, 60 },
           { reverbSize, 90 }, { reverbAlgo, 2 }, { reverbPredelay, 50 }, { reverbWidth, 100 } });
    add ("Stadium Echo", "Creative FX", { "big", "echo" },
         "Huge bouncing stadium tail.",
         { { hpFreq, 100 }, { presenceGain, 3 }, { reverbMix, 45 }, { reverbSize, 85 },
           { reverbAlgo, 2 }, { reverbPredelay, 45 } });
    add ("Tight Booth", "Creative FX", { "dry", "small" },
         "Small dead-booth ambience.",
         { { hpFreq, 90 }, { presenceGain, 2 }, { reverbMix, 12 }, { reverbSize, 20 },
           { reverbDamping, 70 }, { reverbAlgo, 0 } });
    add ("Wide M/S Lead", "Creative FX", { "wide", "midside" },
         "Mid/Side mode showcase — wide and controlled.",
         { { hpFreq, 95 }, { procMode, 1 }, { presenceGain, 3 }, { airGain, 3 },
           { compThresh, -24 }, { compRatio, 5 }, { reverbMix, 18 }, { reverbWidth, 100 } });

    // ===================== Studio / Console (gear-style) =====================
    // Signature processing chains inspired by classic studio hardware. Names are
    // descriptive of the technique, not affiliated with any manufacturer.
    add ("FET Slam", "Studio / Console", { "fet", "punch", "1176-style" },
         "Fast FET-style limiting — aggressive, upfront punch.",
         { { hpFreq, 80 }, { presenceFreq, 4000 }, { presenceGain, 3 }, { compThresh, -26 },
           { compRatio, 12 }, { compAttack, 0.5f }, { compRelease, 80 }, { compMakeup, 8 },
           { compLookahead, 1 }, { satDrive, 25 }, { satMix, 30 } });
    add ("Opto Glue", "Studio / Console", { "opto", "smooth", "la-2a-style" },
         "Gentle optical-style leveling — smooth and musical.",
         { { hpFreq, 70 }, { lowShelfGain, 1 }, { presenceGain, 1.5f }, { compThresh, -20 },
           { compRatio, 3 }, { compAttack, 25 }, { compRelease, 300 }, { compMakeup, 4 } });
    add ("Vari-Mu Smooth", "Studio / Console", { "vari-mu", "tube", "vintage" },
         "Tube vari-mu glue — rounded, program-dependent.",
         { { hpFreq, 75 }, { lowShelfGain, 1.5f }, { presenceGain, 1 }, { airGain, 1 },
           { compThresh, -18 }, { compRatio, 2.5f }, { compAttack, 20 }, { compRelease, 400 },
           { compMakeup, 3 }, { satDrive, 30 }, { satMix, 35 } });
    add ("Neve Warmth", "Studio / Console", { "console", "warm", "1073-style" },
         "Console-preamp warmth with a presence lift.",
         { { hpFreq, 80 }, { lowShelfFreq, 110 }, { lowShelfGain, 2.5f }, { presenceFreq, 3500 },
           { presenceGain, 3 }, { airGain, 2 }, { compThresh, -20 }, { compRatio, 3 },
           { compMakeup, 4 }, { satDrive, 35 }, { satMix, 40 }, { micTarget, 4 } });
    add ("Tube EQ Air", "Studio / Console", { "pultec-style", "air", "low-end" },
         "Simultaneous low-end weight and silky high air.",
         { { hpFreq, 60 }, { lowShelfFreq, 100 }, { lowShelfGain, 3 }, { airFreq, 12000 },
           { airGain, 5 }, { compThresh, -18 }, { compRatio, 2.5f }, { compMakeup, 2 } });
    add ("British Bus", "Studio / Console", { "bus", "tight", "ssl-style" },
         "Tight console-bus glue for a polished lead.",
         { { hpFreq, 85 }, { presenceGain, 2.5f }, { airGain, 2 }, { compThresh, -22 },
           { compRatio, 4 }, { compAttack, 10 }, { compRelease, 120 }, { compMakeup, 5 },
           { satDrive, 20 } });
    add ("Parallel Smash", "Studio / Console", { "parallel", "nyc", "punch" },
         "New-York parallel compression — blended power.",
         { { hpFreq, 80 }, { presenceGain, 3 }, { compThresh, -34 }, { compRatio, 10 },
           { compAttack, 5 }, { compRelease, 100 }, { compMakeup, 6 }, { satDrive, 25 },
           { satMix, 30 } });
    add ("Distress Crush", "Studio / Console", { "aggressive", "dense", "distressor-style" },
         "British-mode crush — dense, saturated, loud.",
         { { hpFreq, 90 }, { presenceGain, 4 }, { compThresh, -32 }, { compRatio, 12 },
           { compAttack, 2 }, { compRelease, 90 }, { compMakeup, 9 }, { satDrive, 45 },
           { satMix, 55 }, { osQuality, 2 } });
    add ("EMT Plate Lead", "Studio / Console", { "plate", "vintage", "sheen" },
         "Classic studio-plate sheen on a controlled lead.",
         { { hpFreq, 90 }, { presenceGain, 2.5f }, { airGain, 2 }, { compThresh, -20 },
           { compRatio, 4 }, { compMakeup, 4 }, { reverbMix, 26 }, { reverbAlgo, 1 },
           { reverbSize, 60 }, { reverbPredelay, 18 } });
    add ("Abbey Chamber", "Studio / Console", { "chamber", "space", "vintage" },
         "Lush chamber-style ambience with depth.",
         { { hpFreq, 85 }, { presenceGain, 2 }, { airGain, 3 }, { compThresh, -20 },
           { compRatio, 3.5f }, { reverbMix, 24 }, { reverbAlgo, 2 }, { reverbSize, 70 },
           { reverbPredelay, 25 }, { reverbDamping, 40 } });
    add ("Tube Mic Sheen", "Studio / Console", { "condenser", "sheen", "u87-style" },
         "Large-diaphragm condenser sheen and polish.",
         { { hpFreq, 80 }, { micTarget, 4 }, { presenceGain, 2 }, { airFreq, 12000 },
           { airGain, 4 }, { compThresh, -20 }, { compRatio, 3 }, { compMakeup, 3 },
           { deEssAmount, 55 } });
    add ("Broadcast Iron", "Studio / Console", { "broadcast", "radio", "sm7b-style" },
         "Thick, consistent broadcast chain.",
         { { hpFreq, 70 }, { micTarget, 1 }, { lowShelfGain, 2 }, { presenceFreq, 3000 },
           { presenceGain, 3 }, { compThresh, -28 }, { compRatio, 6 }, { compMakeup, 7 },
           { deEssAmount, 55 }, { satDrive, 30 } });
    add ("De-Ess Surgeon", "Studio / Console", { "de-ess", "corrective", "clinical" },
         "Transparent, surgical sibilance control.",
         { { hpFreq, 85 }, { deEssFreq, 7000 }, { deEssThresh, -28 }, { deEssAmount, 75 },
           { presenceGain, 1 } });
    add ("Mix Glue Subtle", "Studio / Console", { "glue", "subtle", "mix" },
         "Barely-there glue to seat a finished take.",
         { { hpFreq, 70 }, { compThresh, -16 }, { compRatio, 2 }, { compMakeup, 2 },
           { presenceGain, 1 }, { airGain, 1.5f }, { reverbMix, 8 } });

    // ===================== Chart / Trending (modern hits) ====================
    // Production styles heard across the current Top-10 and trending genres.
    add ("Chart Pop Diva", "Chart / Trending", { "pop", "diva", "modern" },
         "Big, bright, radio-ready modern pop lead.",
         { { hpFreq, 100 }, { lowMidFreq, 300 }, { lowMidGain, -2 }, { presenceFreq, 5000 },
           { presenceGain, 4 }, { airFreq, 12000 }, { airGain, 5 }, { compThresh, -26 },
           { compRatio, 5 }, { compAttack, 4 }, { compMakeup, 6 }, { compLookahead, 2 },
           { deEssAmount, 65 }, { presenceDynOn, 1 }, { presenceDynThresh, -20 },
           { satDrive, 20 }, { satMix, 25 }, { reverbMix, 16 }, { reverbAlgo, 1 }, { reverbPredelay, 18 } });
    add ("Breathy Bedroom Pop", "Chart / Trending", { "intimate", "breathy", "lofi-pop" },
         "Ultra-close, breathy modern bedroom-pop vocal.",
         { { hpFreq, 75 }, { lowShelfGain, 1 }, { presenceGain, 1.5f }, { airGain, 4 },
           { compThresh, -16 }, { compRatio, 2.5f }, { compMakeup, 2 }, { deEssAmount, 50 },
           { satDrive, 20 }, { reverbMix, 18 }, { reverbSize, 55 }, { reverbPredelay, 20 } });
    add ("Whisper-Sing", "Chart / Trending", { "whisper", "intimate", "soft" },
         "Soft whisper-sung delivery, detailed and close.",
         { { hpFreq, 80 }, { presenceGain, 1 }, { airGain, 5 }, { compThresh, -14 },
           { compRatio, 2.5f }, { deEssAmount, 55 }, { reverbMix, 16 }, { reverbPredelay, 15 } });
    add ("TikTok Bright", "Chart / Trending", { "viral", "bright", "loud" },
         "Instantly bright and loud for short-form video.",
         { { hpFreq, 110 }, { presenceGain, 4 }, { airGain, 6 }, { compThresh, -28 },
           { compRatio, 6 }, { compMakeup, 8 }, { deEssAmount, 70 }, { satDrive, 25 } });
    add ("Sad-Girl Pop", "Chart / Trending", { "moody", "wash", "reverb" },
         "Moody, reverb-washed, emotional pop.",
         { { hpFreq, 90 }, { presenceGain, 2 }, { airGain, 4 }, { compThresh, -18 },
           { compRatio, 3 }, { reverbMix, 30 }, { reverbSize, 70 }, { reverbAlgo, 2 },
           { reverbPredelay, 28 } });
    add ("Afrobeats Lead", "Chart / Trending", { "afrobeats", "warm", "lead" },
         "Warm, present Afrobeats lead with a touch of space.",
         { { hpFreq, 85 }, { lowShelfGain, 1.5f }, { presenceFreq, 3500 }, { presenceGain, 3 },
           { airGain, 3 }, { compThresh, -22 }, { compRatio, 4 }, { compMakeup, 5 },
           { deEssAmount, 55 }, { satDrive, 25 }, { reverbMix, 14 }, { reverbAlgo, 1 } });
    add ("Amapiano Vox", "Chart / Trending", { "amapiano", "wide", "airy" },
         "Wide, airy vocal to float over log drums.",
         { { hpFreq, 100 }, { presenceGain, 2 }, { airGain, 4 }, { compThresh, -22 },
           { compRatio, 4 }, { reverbMix, 24 }, { reverbWidth, 100 }, { reverbAlgo, 2 },
           { reverbPredelay, 22 }, { doublerAmount, 25 } });
    add ("Reggaeton Lead", "Chart / Trending", { "reggaeton", "latin", "punchy" },
         "Upfront, punchy reggaeton lead that cuts.",
         { { hpFreq, 100 }, { lowMidGain, -2 }, { presenceGain, 4 }, { airGain, 3 },
           { compThresh, -28 }, { compRatio, 7 }, { compMakeup, 8 }, { deEssAmount, 60 },
           { satDrive, 30 }, { reverbMix, 10 } });
    add ("Latin Pop Lead", "Chart / Trending", { "latin", "pop", "polished" },
         "Polished, energetic Latin-pop lead.",
         { { hpFreq, 90 }, { presenceGain, 3.5f }, { airGain, 4 }, { compThresh, -24 },
           { compRatio, 5 }, { compMakeup, 6 }, { deEssAmount, 60 }, { satDrive, 20 },
           { reverbMix, 14 }, { reverbAlgo, 1 } });
    add ("K-Pop Gloss", "Chart / Trending", { "kpop", "glossy", "layered" },
         "Ultra-polished, glossy, layer-ready K-pop sheen.",
         { { hpFreq, 110 }, { lowMidGain, -2 }, { presenceGain, 4 }, { airFreq, 13000 },
           { airGain, 6 }, { compThresh, -26 }, { compRatio, 6 }, { compMakeup, 7 },
           { deEssAmount, 72 }, { presenceDynOn, 1 }, { presenceDynThresh, -18 },
           { satDrive, 18 }, { reverbMix, 14 }, { reverbAlgo, 1 }, { doublerAmount, 20 } });
    add ("UK Drill Dark", "Chart / Trending", { "drill", "dark", "gritty" },
         "Dark, gritty UK-drill vocal with edge.",
         { { hpFreq, 90 }, { lowShelfGain, 1.5f }, { presenceGain, 3 }, { airGain, -2 },
           { compThresh, -30 }, { compRatio, 8 }, { compMakeup, 8 }, { satDrive, 45 },
           { satMix, 50 }, { reverbMix, 6 } });
    add ("Melodic Drill", "Chart / Trending", { "drill", "melodic", "autotune-ready" },
         "Smoother melodic-drill tone, tuning-ready.",
         { { hpFreq, 95 }, { presenceGain, 3 }, { airGain, 2 }, { compThresh, -26 },
           { compRatio, 6 }, { compMakeup, 6 }, { satDrive, 25 }, { reverbMix, 14 },
           { reverbAlgo, 1 } });
    add ("Pluggnb Float", "Chart / Trending", { "plug", "rnb", "dreamy" },
         "Dreamy, washed plug-RnB float (tune-ready).",
         { { hpFreq, 100 }, { presenceGain, 2 }, { airGain, 4 }, { compThresh, -22 },
           { compRatio, 5 }, { reverbMix, 30 }, { reverbSize, 75 }, { reverbAlgo, 2 },
           { reverbPredelay, 25 }, { doublerAmount, 20 } });
    add ("Phonk Vox", "Chart / Trending", { "phonk", "lofi", "distorted" },
         "Dark, distorted, lo-fi phonk vocal.",
         { { hpFreq, 110 }, { airGain, -4 }, { compThresh, -26 }, { compRatio, 6 },
           { satDrive, 65 }, { satMix, 65 }, { reverbMix, 12 }, { reverbWidth, 0 } });
    add ("Emo Rap Melodic", "Chart / Trending", { "emo", "melodic", "wash" },
         "Saturated, washed melodic emo-rap.",
         { { hpFreq, 90 }, { presenceGain, 3 }, { airGain, 2 }, { compThresh, -26 },
           { compRatio, 6 }, { compMakeup, 7 }, { satDrive, 40 }, { satMix, 45 },
           { reverbMix, 22 }, { reverbAlgo, 1 }, { reverbPredelay, 18 } });
    add ("Hyperpop Crush", "Chart / Trending", { "hyperpop", "crushed", "extreme" },
         "Crushed, ultra-bright, in-your-face hyperpop.",
         { { hpFreq, 130 }, { presenceGain, 6 }, { airGain, 7 }, { compThresh, -32 },
           { compRatio, 14 }, { compMakeup, 10 }, { deEssAmount, 78 }, { satDrive, 55 },
           { satMix, 55 }, { presenceDynOn, 1 }, { presenceDynThresh, -16 }, { doublerAmount, 30 } });
    add ("Country-Pop Crossover", "Chart / Trending", { "country", "pop", "crossover" },
         "Polished modern country-pop crossover lead.",
         { { hpFreq, 90 }, { presenceGain, 3.5f }, { airGain, 4 }, { compThresh, -24 },
           { compRatio, 5 }, { compMakeup, 6 }, { deEssAmount, 60 }, { satDrive, 20 },
           { reverbMix, 14 }, { reverbAlgo, 1 } });
    add ("Stadium Anthem", "Chart / Trending", { "anthem", "huge", "wide" },
         "Huge, wide anthem lead for the big chorus.",
         { { hpFreq, 90 }, { presenceGain, 4 }, { airGain, 4 }, { compThresh, -26 },
           { compRatio, 6 }, { compMakeup, 7 }, { reverbMix, 22 }, { reverbSize, 75 },
           { reverbAlgo, 2 }, { reverbWidth, 100 }, { reverbPredelay, 24 }, { doublerAmount, 25 } });
    add ("Drumless Acoustic Pop", "Chart / Trending", { "acoustic", "trend", "intimate" },
         "Intimate acoustic-trend vocal, lightly polished.",
         { { hpFreq, 80 }, { presenceGain, 2 }, { airGain, 3 }, { compThresh, -16 },
           { compRatio, 2.5f }, { compMakeup, 3 }, { reverbMix, 14 }, { reverbAlgo, 0 } });

    add ("Radio Rap Lead", "Chart / Trending", { "rap", "radio", "warm", "dense" },
         "Warm, close and even without being squeezed: a ride and a gentle opto hold it, an echo that ducks gives it depth.",
         { { hpFreq, 70 }, { rideAmount, 80 }, { rideLevel, -22 }, { lowShelfFreq, 150 }, { lowShelfGain, 2 },
           { lowMidFreq, 420 }, { lowMidGain, -2 }, { presenceFreq, 3400 }, { presenceQ, 0.5f }, { presenceGain, 1.5f },
           { airFreq, 10000 }, { airGain, 3 }, { smoothAmount, 60 }, { compType, 1 }, { compThresh, -17 },
           { compRatio, 3.5f }, { compAttack, 12 }, { compRelease, 90 }, { compMakeup, 4 }, { peakAmount, 45 },
           { deEssFreq, 6000 }, { deEssThresh, -34 }, { deEssAmount, 65 }, { satType, 1 }, { satDrive, 25 },
           { satMix, 35 }, { osQuality, 2 }, { reverbAlgo, 1 }, { reverbMix, 6 }, { reverbSize, 35 },
           { reverbDamping, 60 }, { reverbPredelay, 40 }, { echoMix, 9 }, { echoTime, 300 }, { echoFeedback, 15 } });
    add ("Radio Sung Lead", "Chart / Trending", { "pop", "radio", "smooth", "open" },
         "The same easy hold with a slower grip, more air and a longer plate for held notes.",
         { { hpFreq, 80 }, { rideAmount, 65 }, { rideLevel, -22 }, { lowShelfFreq, 180 }, { lowShelfGain, 1 },
           { lowMidFreq, 380 }, { lowMidGain, -2 }, { presenceFreq, 3400 }, { presenceQ, 0.5f }, { presenceGain, 1.5f },
           { airFreq, 11000 }, { airGain, 4 }, { smoothAmount, 65 }, { compType, 1 }, { compThresh, -16 },
           { compRatio, 3 }, { compAttack, 18 }, { compRelease, 160 }, { compMakeup, 3 }, { peakAmount, 35 },
           { deEssFreq, 6500 }, { deEssThresh, -34 }, { deEssAmount, 65 }, { satType, 1 }, { satDrive, 20 },
           { satMix, 30 }, { osQuality, 2 }, { reverbAlgo, 1 }, { reverbMix, 13 }, { reverbSize, 55 },
           { reverbDamping, 50 }, { reverbPredelay, 35 }, { echoMix, 8 }, { echoTime, 380 }, { echoFeedback, 20 } });

    // Depth: the golden-age voice with a studio round it. A close room, a plate kept out of the low end and held
    // down under the words, and an eighth-note echo (316 ms is 95 BPM: 30000 / tempo) for the ends of lines.
    // Together about 10 dB under a lead and 8 dB under a hook.
    add ("Studio Rap Lead", "Chart / Trending", { "rap", "radio", "depth", "wet", "lead" },
         "Clean and close, but with real space behind it: room, plate and a tucked echo that never sit on the words.",
         { { hpFreq, 75 }, { rideAmount, 80 }, { rideLevel, -22 }, { lowShelfFreq, 170 }, { lowShelfGain, 1.5f },
           { lowMidFreq, 400 }, { lowMidGain, -1.5f }, { presenceFreq, 3000 }, { presenceQ, 0.5f }, { presenceGain, 1 },
           { airFreq, 9000 }, { airGain, 2.5f }, { smoothAmount, 60 }, { compType, 1 }, { compThresh, -14 },
           { compRatio, 3.5f }, { compAttack, 15 }, { compRelease, 90 }, { compMakeup, 3 }, { peakAmount, 35 },
           { deEssFreq, 6500 }, { deEssThresh, -33 }, { deEssAmount, 60 }, { satType, 1 }, { satDrive, 18 },
           { satMix, 25 }, { osQuality, 2 }, { depthAmount, 45 }, { echoMix, 32 }, { echoTime, 316 }, { echoFeedback, 18 },
           { reverbAlgo, 1 }, { reverbMix, 20 }, { reverbSize, 45 }, { reverbDamping, 55 }, { reverbPredelay, 39 },
           { reverbLowCut, 300 }, { reverbDuck, 40 } });
    add ("Studio Rap Hook", "Chart / Trending", { "rap", "radio", "depth", "wet", "hook" },
         "The hook to go with it: thinner, wider and further back, so the lead steps forward when it returns.",
         { { hpFreq, 95 }, { rideAmount, 85 }, { rideLevel, -22 }, { lowMidFreq, 400 }, { lowMidGain, -2 },
           { presenceFreq, 3000 }, { presenceQ, 0.5f }, { presenceGain, 1 }, { airFreq, 9000 }, { airGain, 3 },
           { smoothAmount, 60 }, { compType, 1 }, { compThresh, -16 }, { compRatio, 4 }, { compAttack, 12 },
           { compRelease, 100 }, { compMakeup, 4 }, { peakAmount, 40 }, { deEssFreq, 6000 }, { deEssThresh, -34 },
           { deEssAmount, 65 }, { satType, 1 }, { satDrive, 22 }, { satMix, 30 }, { osQuality, 2 }, { depthAmount, 55 },
           { echoMix, 32 }, { echoTime, 316 }, { echoFeedback, 25 }, { reverbAlgo, 1 }, { reverbMix, 27 },
           { reverbSize, 58 }, { reverbDamping, 50 }, { reverbPredelay, 39 }, { reverbLowCut, 320 }, { reverbDuck, 35 } });

    // A Shure SM7B, close to the mouth. It takes less compression than people give it: what it needs is its own dull top
    // and heavy bottom undone (Mic Source), and the boom that comes and goes with every lean of the head held still
    // (Steady), before anything else touches it. Then a slow, light compressor and an open top. 390 ms is 77 BPM.
    add ("SM7B Rap Lead", "Chart / Trending", { "sm7b", "rap", "radio", "depth", "lead" },
         "For a close Shure SM7B: its dull top opened, its boom held still, and only light, slow compression.",
         { { micSource, 1 }, { micAmount, 85 }, { steadyAmount, 90 }, { hpFreq, 78 }, { rideAmount, 90 }, { rideLevel, -22 },
           { lowShelfFreq, 150 }, { lowShelfGain, 0 }, { lowMidFreq, 330 }, { lowMidQ, 0.8f }, { lowMidGain, -2.5f },
           { presenceFreq, 3800 }, { presenceQ, 0.6f }, { presenceGain, 1 }, { airFreq, 10500 }, { airGain, 6 },
           { smoothAmount, 75 }, { compType, 1 }, { compThresh, -15 }, { compRatio, 2.3f }, { compAttack, 18 },
           { compRelease, 140 }, { compMakeup, 2.5f }, { peakAmount, 30 }, { deEssFreq, 6800 }, { deEssThresh, -33 },
           { deEssAmount, 65 }, { satType, 1 }, { satDrive, 14 }, { satMix, 22 }, { excFreq, 9000 }, { excAmount, 14 },
           { osQuality, 2 }, { depthAmount, 38 }, { echoMix, 22 }, { echoTime, 390 }, { echoFeedback, 16 },
           { reverbAlgo, 1 }, { reverbMix, 17 }, { reverbSize, 48 }, { reverbDamping, 50 }, { reverbPredelay, 49 },
           { reverbLowCut, 320 }, { reverbDuck, 45 } });
    add ("SM7B Sung Hook", "Chart / Trending", { "sm7b", "rap", "hook", "sung", "depth" },
         "The half-sung hook on the same microphone: the bite at 2 kHz turned down, a longer plate and echo.",
         { { micSource, 1 }, { micAmount, 85 }, { steadyAmount, 90 }, { hpFreq, 85 }, { rideAmount, 90 }, { rideLevel, -22 },
           { lowMidFreq, 330 }, { lowMidQ, 0.8f }, { lowMidGain, -2.5f }, { presenceFreq, 2350 }, { presenceQ, 0.9f },
           { presenceGain, -4 }, { airFreq, 10500 }, { airGain, 5 }, { smoothAmount, 75 }, { compType, 1 },
           { compThresh, -16 }, { compRatio, 2.5f }, { compAttack, 16 }, { compRelease, 140 }, { compMakeup, 3 },
           { peakAmount, 30 }, { deEssFreq, 6500 }, { deEssThresh, -33 }, { deEssAmount, 65 }, { satType, 1 },
           { satDrive, 14 }, { satMix, 22 }, { excFreq, 9000 }, { excAmount, 12 }, { osQuality, 2 }, { depthAmount, 48 },
           { echoMix, 28 }, { echoTime, 390 }, { echoFeedback, 22 }, { reverbAlgo, 1 }, { reverbMix, 24 },
           { reverbSize, 58 }, { reverbDamping, 50 }, { reverbPredelay, 49 }, { reverbLowCut, 320 }, { reverbDuck, 38 } });
    add ("SM7B Harmony Stack", "Chart / Trending", { "sm7b", "harmony", "stack", "backing" },
         "For doubles and harmonies on the same microphone: thin, steady and airy, so four of them sound like one breath.",
         { { micSource, 1 }, { micAmount, 85 }, { steadyAmount, 100 }, { hpFreq, 150 }, { rideAmount, 95 }, { rideLevel, -22 },
           { lowMidFreq, 420 }, { lowMidQ, 0.7f }, { lowMidGain, -4 }, { presenceFreq, 2500 }, { presenceQ, 0.7f },
           { presenceGain, -4 }, { airFreq, 10500 }, { airGain, 6 }, { smoothAmount, 80 }, { compType, 1 },
           { compThresh, -20 }, { compRatio, 4 }, { compAttack, 8 }, { compRelease, 120 }, { compMakeup, 5 },
           { peakAmount, 45 }, { deEssFreq, 6000 }, { deEssThresh, -35 }, { deEssAmount, 80 }, { satType, 1 },
           { satDrive, 12 }, { satMix, 20 }, { osQuality, 2 }, { depthAmount, 60 }, { echoMix, 20 }, { echoTime, 390 },
           { echoFeedback, 20 }, { reverbAlgo, 1 }, { reverbMix, 32 }, { reverbSize, 65 }, { reverbDamping, 45 },
           { reverbPredelay, 30 }, { reverbLowCut, 350 }, { reverbDuck, 20 } });

    // --- Golden age: rap records of the early and middle nineties. ---------------
    // Set by the figures engineers give in print: a gentle leveller taking 3 to 6 dB, a quick stage only about
    // 2 dB off the peaks, consonants left alone, next to no reverb. The two leads differ only in tone.
    add ("Golden Age Rap", "Golden Age", { "rap", "90s", "boom-bap", "dry", "lead" },
         "The lead: close, dry and natural. The words keep their punch; only the level is held.",
         { { hpFreq, 75 }, { rideAmount, 80 }, { rideLevel, -22 }, { lowShelfFreq, 170 }, { lowShelfGain, 1.5f },
           { lowMidFreq, 400 }, { lowMidGain, -1.5f }, { presenceFreq, 3000 }, { presenceQ, 0.5f }, { presenceGain, 1 },
           { airFreq, 9000 }, { airGain, 2.5f }, { smoothAmount, 55 }, { compType, 1 }, { compThresh, -14 },
           { compRatio, 3.5f }, { compAttack, 15 }, { compRelease, 90 }, { compMakeup, 3 }, { peakAmount, 35 },
           { deEssFreq, 6500 }, { deEssThresh, -33 }, { deEssAmount, 55 }, { satType, 1 }, { satDrive, 18 },
           { satMix, 25 }, { osQuality, 2 }, { reverbAlgo, 0 }, { reverbMix, 3 }, { reverbSize, 20 },
           { reverbDamping, 65 }, { reverbPredelay, 10 } });
    add ("Golden Age Rap (Nasal Voice)", "Golden Age", { "rap", "90s", "boom-bap", "dry", "lead", "nasal" },
         "The same lead for a voice that honks: one trim about 1 kHz, more weight below, and Smooth on guard.",
         { { hpFreq, 70 }, { rideAmount, 80 }, { rideLevel, -22 }, { lowShelfFreq, 230 }, { lowShelfGain, 2.5f },
           { lowMidFreq, 1000 }, { lowMidQ, 0.7f }, { lowMidGain, -3.5f }, { presenceFreq, 3000 }, { presenceQ, 0.5f },
           { presenceGain, 0 }, { airFreq, 9000 }, { airGain, 2.5f }, { smoothAmount, 65 }, { compType, 1 },
           { compThresh, -14 }, { compRatio, 3.5f }, { compAttack, 15 }, { compRelease, 90 }, { compMakeup, 3 },
           { peakAmount, 35 }, { deEssFreq, 6500 }, { deEssThresh, -33 }, { deEssAmount, 55 }, { satType, 1 },
           { satDrive, 18 }, { satMix, 25 }, { osQuality, 2 }, { reverbAlgo, 0 }, { reverbMix, 3 }, { reverbSize, 20 },
           { reverbDamping, 65 }, { reverbPredelay, 10 } });
    add ("Golden Age Gritty", "Golden Age", { "rap", "90s", "boom-bap", "gritty", "tape" },
         "The same lead off a hot tape: less top, more middle, some dirt left in.",
         { { hpFreq, 85 }, { rideAmount, 75 }, { rideLevel, -22 }, { lowShelfFreq, 180 }, { lowShelfGain, 1 },
           { lowMidFreq, 400 }, { lowMidGain, -1 }, { presenceFreq, 2600 }, { presenceQ, 0.5f }, { presenceGain, 1.5f },
           { airFreq, 9000 }, { airGain, -1.5f }, { smoothAmount, 45 }, { compType, 1 }, { compThresh, -16 },
           { compRatio, 4 }, { compAttack, 12 }, { compRelease, 80 }, { compMakeup, 4 }, { peakAmount, 45 },
           { deEssFreq, 6000 }, { deEssThresh, -33 }, { deEssAmount, 50 }, { satType, 1 }, { satDrive, 50 },
           { satMix, 55 }, { osQuality, 2 }, { reverbAlgo, 0 }, { reverbMix, 3 }, { reverbSize, 20 },
           { reverbDamping, 75 }, { reverbPredelay, 10 } });
    add ("Golden Age Hook", "Golden Age", { "rap", "90s", "hook", "chant", "gang" },
         "For chants and choruses: the lead's sound a step back, with a short room round it.",
         { { hpFreq, 95 }, { rideAmount, 85 }, { rideLevel, -22 }, { lowMidFreq, 400 }, { lowMidGain, -2 },
           { presenceFreq, 3000 }, { presenceQ, 0.5f }, { presenceGain, 1 }, { airFreq, 9000 }, { airGain, 2 },
           { smoothAmount, 60 }, { compType, 1 }, { compThresh, -16 }, { compRatio, 4 }, { compAttack, 12 },
           { compRelease, 100 }, { compMakeup, 4 }, { peakAmount, 45 }, { deEssFreq, 6000 }, { deEssThresh, -34 },
           { deEssAmount, 65 }, { satType, 1 }, { satDrive, 22 }, { satMix, 30 }, { osQuality, 2 },
           { reverbAlgo, 0 }, { reverbMix, 9 }, { reverbSize, 32 }, { reverbDamping, 55 }, { reverbPredelay, 15 } });
    add ("Golden Age Double", "Golden Age", { "rap", "90s", "double", "adlib" },
         "For a second take tucked under the lead: thin, dark and barely compressed, so its accents poke through.",
         { { hpFreq, 170 }, { rideAmount, 60 }, { rideLevel, -22 }, { lowMidFreq, 420 }, { lowMidGain, -2.5f },
           { presenceFreq, 2800 }, { presenceQ, 0.6f }, { presenceGain, -1 }, { airFreq, 9000 }, { airGain, -1 },
           { smoothAmount, 65 }, { compRatio, 1 }, { peakAmount, 30 }, { deEssFreq, 5500 }, { deEssThresh, -38 },
           { deEssAmount, 85 }, { satType, 1 }, { satDrive, 15 }, { satMix, 20 }, { osQuality, 2 },
           { reverbAlgo, 0 }, { reverbMix, 5 }, { reverbSize, 25 }, { reverbDamping, 60 }, { reverbPredelay, 10 } });

    return p;
}
} // namespace morass
