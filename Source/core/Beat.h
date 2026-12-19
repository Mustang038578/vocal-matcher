// Beat (instrumental) analysis for vocal-to-beat matching.
//   - tempo: onset-strength envelope (log spectral flux in ~40 log-spaced bands), autocorrelation
//     scored over 4-8 multiples
//     of the beat period, mild preference for 70-180 BPM around 120; the half / double tempo is
//     reported as the alternative because the two are often equally plausible; the confidence is
//     how far that periodicity stands above the rest of the autocorrelation (z-score)
//   - key: chroma (spectral peaks 65 Hz - 4.2 kHz folded to 12 pitch classes) + the same
//     Krumhansl profiles as the vocal key estimate
//   - loudness (BS.1770 integrated), 1/3-octave long-term spectrum, sub and air balance
// All values are estimates from the audio; the UI labels them as such.
#pragma once
#include "Analysis.h"
#include <complex>
#include <vector>

namespace vm
{
struct BeatAnalysis
{
    bool valid = false;
    double durationSec = 0;
    double bpm = 0, bpmAlternative = 0, tempoConfidence = 0; // confidence 0..1 (normalised autocorrelation)
    KeyEstimate key;
    double lufs = -200;
    bool lufsFinite = false;
    double peakDb = -200;
    double subDb = 0;   // 40-100 Hz level re 200-1000 Hz
    double airDb = -30; // 10-14 kHz level re 1-4 kHz
    std::vector<double> bandHz, bandDb; // 1/3-octave long-term spectrum, absolute dB (mean square per band)
};

BeatAnalysis analyzeBeat (const AudioData& audio);

/** In-place radix-2 FFT (size must be a power of two). */
void fftRadix2 (std::vector<std::complex<double>>& a);

/** 1/3-octave long-term spectrum (absolute dB, mean square per band) of frames above
    (loudest frame - 30 dB). Centres 50 Hz .. min (16 kHz, 0.45 fs). Shared by the beat and the
    vocal masking comparison so both are measured the same way. */
void thirdOctaveSpectrum (const AudioData& audio, std::vector<double>& hz, std::vector<double>& db);
} // namespace vm
