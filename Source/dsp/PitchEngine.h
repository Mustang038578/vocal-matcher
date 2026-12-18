// Real-time pitch correction (Auto-Tune) and pitch / formant shifting.
//
// Detection : YIN (same algorithm and thresholds as prototype/js/analysis.js), run every ~5 ms
//             on a 4 kHz low-passed, ~16 kHz decimated copy of the input.
// Correction: the per-frame logic of prototype/js/scales.js correctPitchTrack (retune speed,
//             humanize, note-transition glide, synthetic vibrato, amount), run once per hop.
// Synthesis : TD-PSOLA. Analysis marks are placed one pitch period apart on waveform peaks;
//             grains of two periods are overlap-added at the corrected period. Formants stay
//             put because grains are not resampled; a formant shift resamples the grains.
// Latency   : fixed, 20 ms (reported to the host by the processor).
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

private:
    bool wetActive (const PitchSettings& s) const;
    void detect (const PitchSettings& s);
    void placeMarks();
    void placeGrains (int64_t outIndex);
    double yin (double& clarity);

    double fs = 44100.0;
    int latency = 882;
    int decStep = 3;
    double fsd = 14700.0;
    int yinW = 368, yinTauMin = 14, yinTauMax = 210, hopDec = 74;

    Ring in, lpIn, bpIn, dec;
    Biquad aa1, aa2, bpF0;
    double bpHz = 0;
    int decPhase = 0, hopCount = 0;
    std::vector<double> yinD, yinC;

    // correction state (scales.js correctPitchTrack)
    bool voiced = false;
    double periodDet = 0;            // detected period at full rate (samples)
    double smoothTarget = 0, corr = 0, heldFor = 0, vibPhase = 0;
    int lastNote = -1000;
    bool hasTarget = false;
    double atShiftSt = 0;            // Auto-Tune shift (semitones) from the last hop
    double atRatio = 1;              // formant-follow ratio when formant preserve is off

    // shifter
    double glidedPitch = 0, wobblePhase = 0;
    bool glideInit = false;

    // PSOLA
    struct Mark { int64_t pos; double period; bool voiced; };
    static constexpr int kMaxMarks = 128;
    std::array<Mark, kMaxMarks> marks {};
    int markHead = 0, markCount = 0;
    int64_t lastMarkPos = -1;
    double synPos = -1;
    Ring acc, wsum;
    double maxHalf = 0;
    double curRatio = 1, curFormant = 1;

    double wetMix = 0, wetStep = 0;
    bool engineRunning = false;
    PitchSettings last;
};
} // namespace vm
