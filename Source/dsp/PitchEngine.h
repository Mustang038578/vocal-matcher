// Real-time pitch correction (Auto-Tune) and pitch / formant shifting.
//
// Detection : YIN on a 4 kHz low-passed, ~16 kHz decimated copy of the input, every ~5 ms, with
//             voicing hysteresis and an octave-jump guard. The detector only decides voiced /
//             unvoiced and the expected period; it does not set the correction.
// Marks     : one analysis mark per glottal period, on the peak of the input band-passed around
//             the detected fundamental (sub-sample position by parabolic interpolation).
//             Unvoiced audio gets marks every 5 ms.
// Correction: computed per synthesis grain from the measured period of the exact pulse being
//             output (the distance to the next mark), so correction is time-aligned with the audio
//             and vibrato / drift are flattened even at 0 ms retune. Retune speed, humanize,
//             note-transition glide, synthetic vibrato and amount follow scales.js
//             correctPitchTrack; note changes have a small hysteresis so a voice sitting between
//             two notes does not flip between them.
// Synthesis : TD-PSOLA. Each grain is centred on an analysis mark and placed one corrected period
//             after the previous grain. Window halves are the smaller of the synthesis spacing and
//             the analysis period, so at no shift the output equals the input exactly, raising the
//             pitch keeps the level, and lowering it leaves natural gaps between pulses. Formants
//             stay put because grains are not resampled; a formant shift resamples the grains
//             (4-point cubic interpolation).
// Latency   : fixed, 25 ms (reported to the host by the processor). Enough to place marks for
//             voices down to ~68 Hz.
#pragma once
#include "DspCore.h"
#include <atomic>
#include <array>

namespace vm
{
struct PitchSettings
{
    bool atOn = false;
    double amount = 100, retune = 25, humanize = 20, vibrato = 0, vibratoRate = 5.5, transition = 30;
    bool formantPreserve = true;
    int scaleMask = 0xAB5;          // absolute pitch-class mask (bit n = pitch class n, C = 0)

    bool shOn = false;
    double pitchSt = 0, formantSt = 0, glideMs = 0;
    bool wobble = false;
    double wobbleRate = 4, wobbleDepthCents = 20;
};

/** Nearest allowed MIDI note (port of scales.js nearestAllowed; ties go downward). */
int nearestAllowedNote (double midi, int absMask);

/** Note choice with hysteresis: keeps `current` unless `midi` is clearly nearer another allowed note. */
int chooseNote (double midi, int absMask, int current, double hysteresisSemis);

class PitchEngine
{
public:
    void prepare (double sampleRate);
    void reset();
    int getLatencySamples() const { return latency; }

    /** Process one block in place (mono). Output is the input delayed by getLatencySamples(), pitch-processed. */
    void process (double* x, int n, const PitchSettings& s);

    // Read-outs for the UI (written on the audio thread).
    std::atomic<float> detectedMidi { -1.0f };   // -1 = unvoiced
    std::atomic<float> targetMidi { -1.0f };
    std::atomic<float> correctionCents { 0.0f };

    /** Counters of events that can produce discontinuities (for tests; audio thread only). */
    struct Stats { int64_t grains = 0, leftCut = 0, rightCut = 0, resyncs = 0, starts = 0, noNextMark = 0, rewinds = 0; } stats;

private:
    struct Mark { double pos; bool voiced; };

    bool wetActive (const PitchSettings& s) const;
    void detect();
    bool computeCmnd();
    void placeMarks();
    void rewindMarks();
    void startSynthesis (int64_t o);
    void synthStep (int64_t o, const PitchSettings& s);
    void addHalf (double centre, const Mark& m, double half, double cf, bool rightHalf, int64_t o, double gain);
    double readCubic (double pos) const;

    const Mark& mark (int64_t absIdx) const { return marks[(size_t) (absIdx & (kMaxMarks - 1))]; }
    bool markExists (int64_t absIdx) const { return absIdx >= 0 && absIdx < markTotal && absIdx >= markTotal - kMaxMarks; }
    double periodBefore (int64_t absIdx) const;
    double periodAfter (int64_t absIdx) const;
    int64_t nearestMark (double t) const;

    double fs = 44100.0;
    int latency = 1102;
    int decStep = 3;
    double fsd = 14700.0;
    int yinW = 368, yinTauMin = 14, yinTauMax = 210, hopDec = 74;
    double unvoicedT = 220, maxHalf = 1323;

    Ring in, bpIn, dec;
    Biquad aa1, aa2, bpF0;
    double bpHz = 0;
    int decPhase = 0, hopCount = 0;
    std::vector<double> yinD, yinC;

    // detector state
    bool voiced = false;
    int unvoicedHops = 0;
    double periodDet = 0;            // detected period at full rate (samples)
    double lastTauDec = 0;           // last voiced YIN lag (decimated samples)
    int octaveHold = 0;              // hops an octave jump has been held back

    // correction state (per grain)
    double smoothTarget = 0, corr = 0, heldFor = 0, vibPhase = 0;
    int lastNote = -1000;
    bool hasTarget = false;

    // shifter
    double glidedPitch = 0, wobblePhase = 0;
    bool glideInit = false;

    // analysis marks (absolute indices, ring of kMaxMarks)
    static constexpr int kMaxMarks = 256;
    std::array<Mark, kMaxMarks> marks {};
    int64_t markTotal = 0;
    double lastMarkPos = -1;

    // synthesis
    bool synthStarted = false;
    double ts = 0;                   // centre of the current grain (output index)
    int64_t curMark = -1;            // analysis mark of the current grain
    double curCf = 1;                // formant factor the current grain was started with
    Ring acc;

    double wetMix = 0, wetStep = 0;
    bool engineRunning = false;
    double shiftSemisNow = 0, formantBaseNow = 1; // per-sample shifter values read by synthStep
};
} // namespace vm
