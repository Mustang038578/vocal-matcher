#include "Beat.h"
#include "../dsp/DspCore.h"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace vm
{
void fftRadix2 (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2 * kPi / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
                w *= wl;
            }
        }
    }
}

namespace
{
constexpr double kMaxBeatSeconds = 180.0;

std::vector<float> monoMix (const AudioData& a, size_t n)
{
    std::vector<float> x (n, 0.0f);
    if (a.channels.empty()) return x;
    const double g = 1.0 / (double) a.channels.size();
    for (const auto& c : a.channels)
        for (size_t i = 0; i < n; ++i) x[i] += (float) (c[i] * g);
    return x;
}

std::vector<double> hann (int N)
{
    std::vector<double> w ((size_t) N);
    for (int i = 0; i < N; ++i) w[(size_t) i] = 0.5 - 0.5 * std::cos (2 * kPi * i / N);
    return w;
}

// linear interpolation into a sequence (0 outside)
double interp (const std::vector<double>& v, double pos)
{
    if (pos < 0) return 0;
    const size_t i = (size_t) pos;
    if (i + 1 >= v.size()) return 0;
    const double fr = pos - (double) i;
    return v[i] * (1 - fr) + v[i + 1] * fr;
}

// ------------------------------------------------------------------------------------------
// Tempo
struct Tempo { double bpm = 0, alt = 0, conf = 0; };

Tempo estimateTempo (const std::vector<float>& x, double fs)
{
    Tempo t;
    const int N = 2048;
    const int hop = std::max (64, (int) std::lround (fs / 172.265625)); // ~5.8 ms (256 at 44.1 kHz)
    const size_t n = x.size();
    if (n < (size_t) (N + hop * 200)) return t;
    const size_t frames = (n - (size_t) N) / (size_t) hop + 1;
    const double fps = fs / hop;
    const auto win = hann (N);
    // ~40 log-spaced bands 30 Hz - 8 kHz (like a mel spectrum), so a kick's few low bins count as
    // much as a chord change spread over many high bins
    const double binHz = fs / N;
    std::vector<int> edges;
    for (double f = 30; f <= 8000 * 1.0001; f *= std::pow (8000.0 / 30.0, 1.0 / 40))
    {
        const int k = std::max (1, (int) std::lround (f / binHz));
        if (edges.empty() || k > edges.back()) edges.push_back (k);
    }
    const int nBands = (int) edges.size() - 1;
    std::vector<std::complex<double>> buf ((size_t) N);
    std::vector<double> prev ((size_t) nBands, 0.0), cur ((size_t) nBands);
    std::vector<double> flux (frames, 0.0);

    // band level in dB, floored at (loudest band level - 80 dB) so silence does not produce flux from noise
    std::vector<std::vector<float>> bandDb (frames, std::vector<float> ((size_t) nBands));
    double top = -300;
    for (size_t f = 0; f < frames; ++f)
    {
        const size_t off = f * (size_t) hop;
        for (int i = 0; i < N; ++i) buf[(size_t) i] = x[off + (size_t) i] * win[(size_t) i];
        fftRadix2 (buf);
        for (int b = 0; b < nBands; ++b)
        {
            double e = 0;
            for (int k = edges[(size_t) b]; k < edges[(size_t) b + 1]; ++k) e += std::norm (buf[(size_t) k]);
            const double d = 10 * std::log10 (e / (edges[(size_t) b + 1] - edges[(size_t) b]) + 1e-30);
            bandDb[f][(size_t) b] = (float) d;
            top = std::max (top, d);
        }
    }
    for (size_t f = 0; f < frames; ++f)
    {
        double s = 0;
        for (int b = 0; b < nBands; ++b)
        {
            cur[(size_t) b] = std::max ((double) bandDb[f][(size_t) b], top - 80);
            if (f > 0) s += std::max (0.0, cur[(size_t) b] - prev[(size_t) b]);
        }
        flux[f] = s / nBands;
        std::swap (prev, cur);
    }
    // remove the slowly varying part (0.5 s moving average) and half-wave rectify
    const int half = (int) std::lround (0.25 * fps);
    std::vector<double> csum (frames + 1, 0.0);
    for (size_t i = 0; i < frames; ++i) csum[i + 1] = csum[i] + flux[i];
    std::vector<double> onset (frames, 0.0);
    for (size_t i = 0; i < frames; ++i)
    {
        const size_t a = (size_t) std::max (0LL, (long long) i - half), b = std::min (frames, i + (size_t) half + 1);
        onset[i] = std::max (0.0, flux[i] - (csum[b] - csum[a]) / (double) (b - a));
    }
    const double mean = std::accumulate (onset.begin(), onset.end(), 0.0) / (double) frames;
    for (auto& v : onset) v -= mean;

    // autocorrelation up to 8 periods at 60 BPM
    const size_t maxLag = std::min (frames / 2, (size_t) std::ceil (8 * fps) + 2);
    if (maxLag < (size_t) (60.0 / 200 * fps * 2)) return t;
    std::vector<double> acf (maxLag + 1, 0.0);
    for (size_t L = 0; L <= maxLag; ++L)
    {
        double s = 0;
        for (size_t i = 0; i + L < frames; ++i) s += onset[i] * onset[i + L];
        acf[L] = s / (double) (frames - L);
    }
    if (! (acf[0] > 0)) return t;
    for (auto& v : acf) v /= acf[0];

    auto score = [&] (double bpm, int kMax)
    {
        const double L = 60.0 / bpm * fps;
        double s = 0; int c = 0;
        for (int k = 1; k <= kMax; ++k)
        {
            if (k * L > (double) maxLag - 1) break;
            s += interp (acf, k * L); ++c;
        }
        return c ? s / c : 0.0;
    };
    auto prior = [] (double bpm) { const double o = std::log2 (bpm / 120.0); return std::exp (-0.5 * o * o); };

    double best = 0, bestS = -1e9;
    for (double bpm = 60; bpm <= 200.0001; bpm += 0.5)
    {
        const double s = score (bpm, 4) * prior (bpm);
        if (s > bestS) { bestS = s; best = bpm; }
    }
    if (bestS <= 0) return t;
    // fine search with more periods (a longer comb pins the period down more precisely)
    double fine = best, fineS = -1e9;
    for (double bpm = best - 1.0; bpm <= best + 1.0001; bpm += 0.01)
    {
        const double s = score (bpm, 8);
        if (s > fineS) { fineS = s; fine = bpm; }
    }
    // keep the result in 70-180 BPM where an octave choice exists
    if (fine < 70) fine *= 2;
    else if (fine > 180) fine /= 2;
    t.bpm = fine;
    t.alt = fine >= 120 ? fine / 2 : fine * 2;
    // confidence: how far the comb at the chosen period stands above the typical autocorrelation
    // (a z-score over the lags of 0.3-4 s). Measured on the test material: steady beats z = 4.7-6.1,
    // sustained pads and noise z = 1.2-1.8. Mapped so z <= 2 is 0 and z >= 5 is 1.
    {
        const size_t l0 = (size_t) std::floor (0.3 * fps), l1 = std::min (maxLag, (size_t) std::ceil (4.0 * fps));
        double sm = 0, sq = 0; int c = 0;
        for (size_t L = l0; L <= l1; ++L) { sm += acf[L]; sq += acf[L] * acf[L]; ++c; }
        const double mu = sm / std::max (1, c), sd = std::sqrt (std::max (1e-12, sq / std::max (1, c) - mu * mu));
        const double z = (score (fine, 4) - mu) / sd;
        t.conf = std::clamp ((z - 2.0) / 3.0, 0.0, 1.0);
    }
    return t;
}

// ------------------------------------------------------------------------------------------
// Key: chroma from spectral peaks, folded to pitch classes (A = 440 Hz tuning assumed)
KeyEstimate estimateBeatKey (const std::vector<float>& x, double fs)
{
    const int N = fs > 64000 ? 32768 : 16384, hop = N / 2;
    const size_t n = x.size();
    KeyEstimate none;
    if (n < (size_t) N) return none;
    const size_t frames = (n - (size_t) N) / (size_t) hop + 1;
    const auto win = hann (N);
    const double binHz = fs / N;
    const int k0 = (int) std::ceil (65.0 / binHz), k1 = std::min (N / 2 - 2, (int) std::floor (4200.0 / binHz));
    std::array<double, 12> pc {};
    std::vector<std::complex<double>> buf ((size_t) N);
    std::vector<double> mag ((size_t) N / 2 + 1);
    for (size_t f = 0; f < frames; ++f)
    {
        const size_t off = f * (size_t) hop;
        for (int i = 0; i < N; ++i) buf[(size_t) i] = x[off + (size_t) i] * win[(size_t) i];
        fftRadix2 (buf);
        double mx = 0;
        for (int k = 0; k <= N / 2; ++k) { mag[(size_t) k] = std::abs (buf[(size_t) k]); if (k >= k0 && k <= k1) mx = std::max (mx, mag[(size_t) k]); }
        if (! (mx > 0)) continue;
        const double thr = mx * 1e-3; // peaks within 60 dB of the frame's strongest
        for (int k = k0; k <= k1; ++k)
        {
            const double m = mag[(size_t) k];
            if (m < thr || m <= mag[(size_t) k - 1] || m < mag[(size_t) k + 1]) continue;
            const double a = std::log (mag[(size_t) k - 1] + 1e-30), b = std::log (m), c = std::log (mag[(size_t) k + 1] + 1e-30);
            const double den = a - 2 * b + c;
            const double d = std::abs (den) > 1e-12 ? std::clamp (0.5 * (a - c) / den, -0.5, 0.5) : 0.0;
            const double hz = (k + d) * binHz;
            const double midi = 69 + 12 * std::log2 (hz / 440.0);
            const int cls = (((int) std::lround (midi)) % 12 + 12) % 12;
            pc[(size_t) cls] += m / mx; // per-frame normalised, so loud sections do not dominate
        }
    }
    return estimateKey (pc);
}
} // namespace

void thirdOctaveSpectrum (const AudioData& audio, std::vector<double>& hz, std::vector<double>& db)
{
    hz.clear(); db.clear();
    const double fs = audio.sampleRate;
    const size_t n = std::min (audio.length(), (size_t) (kMaxBeatSeconds * fs));
    const int N = fs > 64000 ? 8192 : 4096, hop = N / 2;
    if (audio.channels.empty() || n < (size_t) N) return;
    const auto x = monoMix (audio, n);
    const size_t frames = (n - (size_t) N) / (size_t) hop + 1;
    const auto win = hann (N);
    const double winPow = std::accumulate (win.begin(), win.end(), 0.0, [] (double s, double w) { return s + w * w; });
    const int nb = N / 2 + 1;
    std::vector<std::vector<float>> spec (frames, std::vector<float> ((size_t) nb));
    std::vector<double> frameDb (frames);
    std::vector<std::complex<double>> buf ((size_t) N);
    for (size_t f = 0; f < frames; ++f)
    {
        const size_t off = f * (size_t) hop;
        double ms = 0;
        for (int i = 0; i < N; ++i) { const double v = x[off + (size_t) i]; ms += v * v; buf[(size_t) i] = v * win[(size_t) i]; }
        frameDb[f] = 10 * std::log10 (ms / N + 1e-20);
        fftRadix2 (buf);
        for (int k = 0; k < nb; ++k) spec[f][(size_t) k] = (float) (std::norm (buf[(size_t) k]) / winPow);
    }
    const double loud = *std::max_element (frameDb.begin(), frameDb.end());
    std::vector<double> lt ((size_t) nb, 0.0);
    size_t used = 0;
    for (size_t f = 0; f < frames; ++f)
    {
        if (frameDb[f] < loud - 30 || frameDb[f] < -110) continue;
        for (int k = 0; k < nb; ++k) lt[(size_t) k] += spec[f][(size_t) k];
        ++used;
    }
    if (used == 0) return;
    const double binHz = fs / N;
    const double fTop = std::min (16000.0, 0.45 * fs);
    for (int i = 0;; ++i)
    {
        const double fc = 50.0 * std::pow (2.0, i / 3.0);
        if (fc > fTop * 1.0001) break;
        const double lo = fc * std::pow (2.0, -1.0 / 6), hi = fc * std::pow (2.0, 1.0 / 6);
        int a = (int) std::ceil (lo / binHz), b = (int) std::floor (hi / binHz);
        if (b < a) a = b = (int) std::lround (fc / binHz);
        double s = 0;
        for (int k = std::max (1, a); k <= std::min (nb - 1, b); ++k) s += lt[(size_t) k];
        // bins hold mean-square density; 2/N turns the one-sided sum into the band's mean square
        hz.push_back (fc);
        db.push_back (10 * std::log10 (2 * s / (double) used / N + 1e-24));
    }
}

BeatAnalysis analyzeBeat (const AudioData& audio)
{
    BeatAnalysis r;
    const double fs = audio.sampleRate;
    if (audio.channels.empty() || ! (fs > 8000)) return r;
    const size_t n = std::min (audio.length(), (size_t) (kMaxBeatSeconds * fs));
    if (n < (size_t) (4 * fs)) return r; // too short for tempo / key
    r.durationSec = (double) audio.length() / fs;

    double pk = 0;
    std::vector<const float*> ptrs;
    for (const auto& c : audio.channels)
    {
        ptrs.push_back (c.data());
        for (size_t i = 0; i < n; ++i) pk = std::max (pk, (double) std::abs (c[i]));
    }
    r.peakDb = linToDb (pk);
    if (pk < 1e-6) return r; // silence
    const double l = integratedLufs (ptrs, n, fs);
    r.lufsFinite = std::isfinite (l);
    r.lufs = r.lufsFinite ? l : -200;

    const auto x = monoMix (audio, n);
    const Tempo t = estimateTempo (x, fs);
    r.bpm = t.bpm; r.bpmAlternative = t.alt; r.tempoConfidence = t.conf;
    r.key = estimateBeatKey (x, fs);

    AudioData clip;
    clip.sampleRate = fs;
    for (const auto& c : audio.channels) clip.channels.emplace_back (c.begin(), c.begin() + (long) n);
    thirdOctaveSpectrum (clip, r.bandHz, r.bandDb);
    auto sumPow = [&] (double lo, double hi)
    {
        double s = 0;
        for (size_t i = 0; i < r.bandHz.size(); ++i) if (r.bandHz[i] >= lo && r.bandHz[i] <= hi) s += std::pow (10.0, r.bandDb[i] / 10);
        return s;
    };
    // mean density (dB per Hz) over bands, comparable with the vocal's per-bin air measure
    auto density = [&] (double lo, double hi)
    {
        double s = 0; int c = 0;
        for (size_t i = 0; i < r.bandHz.size(); ++i)
            if (r.bandHz[i] >= lo && r.bandHz[i] <= hi)
            {
                const double bw = r.bandHz[i] * (std::pow (2.0, 1.0 / 6) - std::pow (2.0, -1.0 / 6));
                s += r.bandDb[i] - 10 * std::log10 (bw); ++c;
            }
        return c ? s / c : -200.0;
    };
    r.subDb = 10 * std::log10 ((sumPow (40, 100) + 1e-24) / (sumPow (200, 1000) + 1e-24));
    r.airDb = (r.bandHz.empty() || r.bandHz.back() < 12000) ? -40 : density (10000, 14000) - density (1000, 4000);
    r.valid = r.lufsFinite && ! r.bandHz.empty();
    return r;
}
} // namespace vm
