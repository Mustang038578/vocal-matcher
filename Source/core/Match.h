// One-click match — port of prototype/js/match.js. Closed loop: propose parameters, render the
// user's vocal through the real chain (the same Engine the plugin runs), re-measure, refine.
#pragma once
#include "Analysis.h"
#include "Params.h"
#include <atomic>
#include <functional>
#include <string>

namespace vm
{
struct Quality
{
    int score = 0;
    std::array<int, 6> parts {};          // tonal, centroid, sibilance, crest, dynamics, loudness
    std::array<double, 6> distances {};
};
extern const char* const kQualityMetricNames[6];

Quality quality (const Features& ref, const Features& out);

/** Render through the full chain offline. Output is stereo and time-aligned with the input. */
/** prototypeCompat: run the engine without the C++-only saturator oversampling (parity test only). */
AudioData renderOffline (const AudioData& input, const ParamSet& params, double* peakDbOut = nullptr, double* maxGrDbOut = nullptr,
                         bool prototypeCompat = false);

/** Measurements taken while rendering (block size 256, about 5 ms at 48 kHz). Averages only count
    blocks whose input RMS is above activeThresholdDb (set it before the call). */
struct RenderStats
{
    double activeThresholdDb = -50;
    double peakDb = -200, maxCompGrDb = 0;
    double avgCompGrDb = 0, avgDeessGrDb = 0, avgGateGrDb = 0, idleGateGrDb = 0; // idle = blocks below the threshold
    int activeBlocks = 0, idleBlocks = 0;
};
AudioData renderOffline (const AudioData& input, const ParamSet& params, RenderStats& stats);

/** Static EQ curve (dB) of the EQ module at the given frequencies (dsp.js eqCurveDb). */
std::vector<double> eqCurveDb (const ParamSet& p, double fs, const std::vector<double>& freqs);

struct MatchResult
{
    bool ok = false;
    std::string error;
    ParamSet params {}, proposed {};
    Quality before, after;
    bool keyApplied = false;
    KeyEstimate keyEstimate;
    Features refFeatures, tgtFeatures, outFeatures;
    double peakDb = 0, maxGainReductionDb = 0;
};

using ProgressFn = std::function<void (double fraction, const std::string& label)>;

/** Options for special uses of Match (defaults = normal Match). */
struct MatchOptions
{
    double shapeSmoothOctaves = 0;   // compare spectra smoothed over this width (0 = the 24-band shape as measured)
    double eqLimitDb = 9;            // limit for the three EQ gains (normal Match: 9 dB)
    double bellQ = 0;                // > 0: only this bell Q is tried (normal Match tries 0.7 and 1.2)
};

MatchResult runMatch (const AudioData& ref, const AudioData& tgt, const ParamSet& current, const LockSet& locks,
                      double intensity, ProgressFn progress = {}, const std::atomic<bool>* abort = nullptr,
                      int iterations = 4, const MatchOptions& options = {});
} // namespace vm
