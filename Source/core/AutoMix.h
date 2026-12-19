// Auto Mix — one-click mix of a vocal on its own (no reference needed).
//
// How it works (nothing here is random):
//   1. measureVocal() takes real measurements of the vocal: noise floor, level, loudness, lowest
//      note, a 1/12-octave long-term spectrum of the sung parts, mud / boom / harshness / presence /
//      air relative to the vocal's own spectral trend, narrow resonances, sibilance level and
//      frequency, crest factor and dynamics.
//   2. A style rule table (documented conventions, see AutoMix.cpp) plus the Character and Effects
//      controls turn those measurements into ordinary parameter values for the existing modules.
//   3. Closed loop: the vocal is rendered through the real engine (the same code the plug-in runs),
//      re-measured, and compression, de-essing, gate threshold, EQ cuts and output level are corrected
//      until the measured targets are met (up to 4 passes).
//   4. A final render with effects sets the output level for the loudness target and reports the
//      true peak.
// The result is a normal ParamSet: editable, undoable, lockable and blendable with Intensity.
#pragma once
#include "Analysis.h"
#include "Beat.h"
#include "Match.h"
#include "Params.h"
#include <atomic>
#include <string>
#include <vector>

namespace vm
{
enum MixStyle { kStyleNatural, kStylePop, kStyleRnb, kStyleHipHop, kStyleTrap, kStyleLofi, kNumMixStyles };
extern const char* const kMixStyleNames[kNumMixStyles];

struct AutoMixSettings
{
    int style = kStylePop;
    double character = 0.5;   // 0 = natural / gentle, 1 = aggressive
    double effects = 0.5;     // 0 = dry (no time effects), 0.5 = style default, 1 = twice the style default
    double intensity = 100;   // 0..100 % blend from the current settings to the proposal
    // Optional instrumental. With a beat: the loudness target follows the beat, the presence bell
    // moves to where the beat masks the vocal most, the low cut / air respond to the beat's sub and
    // air, and tempo / key are taken from the beat (estimates; tempo and key are not blended).
    const BeatAnalysis* beat = nullptr;
    double balanceDb = 0;     // -6..+6: vocal loudness re the beat's integrated loudness
};

/** Measurements of one vocal (raw input or a render). Levels in dBFS unless noted. */
struct VocalMeasure
{
    bool valid = false;
    double lufs = -200, truePeakDb = -200, samplePeakDb = -200;
    bool lufsFinite = false;
    double activeLevelDb = -200;     // median RMS of the sung frames (85 ms frames)
    double noiseFloorDb = -200;      // median RMS of the pause frames
    bool noiseMeasured = false;      // enough non-silent pause frames to measure a floor
    double lowestF0 = 0, medianF0 = 0;
    double rumbleDb = -60;           // 30-70 Hz band level re the 150-400 Hz band
    double boomDb = 0;               // 90-180 Hz: deviation from the vocal's spectral trend
    double mudDb = 0, mudHz = 300;   // largest deviation from max(180 Hz, 1.3 x median f0) to 600 Hz
    double harshDb = 0, harshHz = 3500; // largest narrow peak 1.8-6.5 kHz above both flanks (see peakAt)
    double harshBroadDb = 0;         // 2.5-5 kHz mean deviation from the trend
    double presenceDb = 0;           // 3-6 kHz mean deviation from the trend
    double airDb = -20;              // 10-14 kHz level re 1-4 kHz
    double sibilanceDb = -20, sibilanceHz = 7000; // p95 of the 5-10 kHz band per frame re activeLevelDb
    double crestDb = 0, dynamicsDb = 0;
    std::vector<double> bandHz, bandDb, trendDb; // 1/12-octave spectrum of the sung frames, dB re 300-3000 Hz
    std::vector<double> thirdDb;                 // the same, smoothed to 1/3 octave
    bool digitalSilence = false;                 // the pauses are (near) digital silence
    /** 1/3-octave level minus the trend at frequency f. */
    double deviationAt (double f) const;
    /** How far the 1/12-octave band at f stands above both neighbouring 1/3-octave regions. */
    double peakAt (double f) const;
};

VocalMeasure measureVocal (const AudioData& audio, bool withPitch = true);
/** Inter-sample peak estimate: 4x windowed-sinc interpolation (similar to BS.1770 true peak). */
double truePeakDb (const AudioData& audio);

struct AutoMixResult
{
    bool ok = false;
    std::string error;
    ParamSet params {}, proposed {};          // params = proposal blended at the intensity
    VocalMeasure before, after;               // raw vocal / final render of the proposal
    RenderStats stats;                        // last dry render of the proposal (comp / de-ess / gate GR)
    std::vector<std::string> notes;           // one line per decision, with the measurement behind it
    int passes = 0;
    double lufsTarget = -18;
    bool usedBeat = false;
    double maskHz = 0, maskDb = 0;            // worst 1.6-5 kHz band where the beat is above the vocal (dB), before the boost
    double maskAfterDb = 0;                   // the same band after the proposal
    std::vector<std::string> beatAdvice;      // suggestions for the beat (never applied: the beat is not processed)
};

AutoMixResult runAutoMix (const AudioData& vocal, const ParamSet& current, const LockSet& locks, const AutoMixSettings& settings,
                          ProgressFn progress = {}, const std::atomic<bool>* abort = nullptr);
} // namespace vm
