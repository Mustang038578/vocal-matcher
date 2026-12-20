// Preset from a reference vocal alone (no recording of your own voice).
//
// Match needs a vocal to render through the chain. Without yours, a modelled untreated vocal is used
// in its place: a source-filter voice (harmonics falling 6 dB/octave, five vowel formants from the
// Peterson & Barney averages, breath and "s" noise, natural pitch drift / scoops / vibrato, varying
// note levels, dry, -20 LUFS), sung in the reference's pitch range. Match then sets every unlocked
// module so that modelled vocal moves toward the reference, exactly as it does for your own vocal.
//
// The result is an estimate of the reference's processing relative to that model, not a recovery of
// the real chain, and not tuned to your voice. Matching again with your own vocal refines it.
#pragma once
#include "Match.h"
#include <cstdint>
#include <string>
#include <vector>

namespace vm
{
/** Modelled untreated, dry vocal (mono). lowHz / highHz: sung range (5th / 95th percentile of f0). */
AudioData makeNeutralVocal (double fs, double lowHz, double highHz, double seconds = 24.0, uint32_t seed = 1);
/** Same, with notes drawn from a measured pitch distribution (f0 at 0, 10, ..., 100 %, as Features::f0Quantiles).
    The low end of a vocal's long-term spectrum follows the pitches it sings most, so the model uses the reference's. */
AudioData makeNeutralVocal (double fs, const std::array<double, 11>& f0Quantiles, double seconds = 24.0, uint32_t seed = 1);

/** Hard pitch correction is assumed when at least this share of voiced frames sits within
    +-12 cents of a semitone. Measured on synthetic voices only (VocalMatcherTests --refpreset): natural
    singing 28-59 %, our Auto-Tune at 25 ms 27-67 %, at 0 ms 73-86 % on the model voices but 39 % and 63 %
    on the two bundled test vocals. So it can miss hard tuning; it did not fire on natural singing. */
constexpr double kHardTuneRatio = 0.72;

struct RefPresetResult
{
    MatchResult match;                  // params / proposed / quality (against the modelled vocal)
    bool hardTuneDetected = false;
    double tunedRatio = -1;
    std::vector<std::string> notes;     // what was set and why, one line each
};

RefPresetResult runReferencePreset (const AudioData& ref, const ParamSet& current, const LockSet& locks, double intensity,
                                    ProgressFn progress = {}, const std::atomic<bool>* abort = nullptr);
} // namespace vm
