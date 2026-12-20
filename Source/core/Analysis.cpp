#include "Analysis.h"
#include "../dsp/DspCore.h"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace vm
{
namespace
{
constexpr int kFftSize = 4096, kHop = 2048, kDisplayBars = 56;

void fft (std::vector<double>& re, std::vector<double>& im)
{
    const size_t n = re.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); }
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2 * kPi / (double) len, wr = std::cos (ang), wi = std::sin (ang);
        for (size_t i = 0; i < n; i += len)
        {
            double cr = 1, ci = 0;
            for (size_t k = 0; k < len / 2; ++k)
            {
                const size_t a = i + k, b = a + len / 2;
                const double tr = re[b] * cr - im[b] * ci, ti = re[b] * ci + im[b] * cr;
                re[b] = re[a] - tr; im[b] = im[a] - ti; re[a] += tr; im[a] += ti;
                const double ncr = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = ncr;
            }
        }
    }
}

double percentile (std::vector<double> v, double q)
{
    if (v.empty()) return std::nan ("");
    std::sort (v.begin(), v.end());
    const long i = std::min ((long) v.size() - 1, std::max (0L, std::lround (q * (double) (v.size() - 1))));
    return v[(size_t) i];
}

struct Yin { double hz = 0; double clarity = 0; };
Yin yinPitch (const std::vector<double>& frame, double fs, double fmin, double fmax)
{
    const int W = (int) frame.size() >> 1;
    const int tMin = (int) std::floor (fs / fmax), tMax = std::min (W - 1, (int) std::ceil (fs / fmin));
    if (tMax < 2) return {};
    std::vector<double> d ((size_t) tMax + 1, 0.0), cmnd ((size_t) tMax + 1, 0.0);
    for (int t = 1; t <= tMax; ++t)
    {
        double s = 0;
        for (int i = 0; i < W; ++i) { const double df = frame[(size_t) i] - frame[(size_t) (i + t)]; s += df * df; }
        d[(size_t) t] = s;
    }
    double run = 0;
    int best = -1;
    cmnd[0] = 1;
    for (int t = 1; t <= tMax; ++t) { run += d[(size_t) t]; cmnd[(size_t) t] = run > 0 ? d[(size_t) t] * t / run : 1; }
    for (int t = tMin; t <= tMax; ++t)
        if (cmnd[(size_t) t] < 0.15)
        {
            while (t + 1 <= tMax && cmnd[(size_t) t + 1] < cmnd[(size_t) t]) ++t;
            best = t;
            break;
        }
    if (best < 0) return {};
    // JS: `cmnd[best - 1] || cmnd[best]` treats 0 as missing
    const double a = (best - 1 >= 0 && cmnd[(size_t) best - 1] != 0) ? cmnd[(size_t) best - 1] : cmnd[(size_t) best];
    const double b = cmnd[(size_t) best];
    const double c = (best + 1 <= tMax && cmnd[(size_t) best + 1] != 0) ? cmnd[(size_t) best + 1] : cmnd[(size_t) best];
    const double den = a + c - 2 * b;
    const double shift = den != 0 ? 0.5 * (a - c) / den : 0;
    return { fs / (best + shift), 1 - b };
}

double corrCoef (const std::array<double, 12>& a, const std::array<double, 12>& b)
{
    double ma = 0, mb = 0;
    for (int i = 0; i < 12; ++i) { ma += a[(size_t) i]; mb += b[(size_t) i]; }
    ma /= 12; mb /= 12;
    double num = 0, da = 0, db = 0;
    for (int i = 0; i < 12; ++i)
    {
        num += (a[(size_t) i] - ma) * (b[(size_t) i] - mb);
        da += (a[(size_t) i] - ma) * (a[(size_t) i] - ma);
        db += (b[(size_t) i] - mb) * (b[(size_t) i] - mb);
    }
    return da > 0 && db > 0 ? num / std::sqrt (da * db) : 0;
}
} // namespace

std::array<double, 24> analysisBandFreqs()
{
    std::array<double, 24> f {};
    for (int i = 0; i < 24; ++i) f[(size_t) i] = 60 * std::pow (16000.0 / 60.0, i / 23.0);
    return f;
}

KeyEstimate estimateKey (const std::array<double, 12>& pc)
{
    static const double MAJ[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
    static const double MIN[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
    KeyEstimate out;
    double total = 0;
    for (double v : pc) total += v;
    if (! (total > 0)) return out;
    struct C { int key, scale; double r; };
    std::vector<C> cands;
    for (int k = 0; k < 12; ++k)
    {
        std::array<double, 12> rm {}, rn {};
        for (int i = 0; i < 12; ++i) { rm[(size_t) i] = MAJ[(i - k + 12) % 12]; rn[(size_t) i] = MIN[(i - k + 12) % 12]; }
        cands.push_back ({ k, 0, corrCoef (pc, rm) });
        cands.push_back ({ k, 1, corrCoef (pc, rn) });
    }
    std::stable_sort (cands.begin(), cands.end(), [] (const C& a, const C& b) { return a.r > b.r; });
    const C best = cands[0], second = cands[1];
    const double margin = std::max (0.0, best.r - second.r);
    const double br = std::max (0.0, std::min (1.0, best.r));
    out.key = best.key; out.scale = best.scale;
    out.confidence = br * std::min (1.0, margin / 0.15) * 0.6 + br * 0.4;
    out.reliable = out.confidence >= 0.6 && best.r >= 0.7;
    return out;
}

double integratedLufs (const std::vector<const float*>& channels, size_t n, double fs)
{
    const size_t blk = (size_t) std::lround (0.4 * fs), step = (size_t) std::lround (0.1 * fs);
    if (n < blk) return -INFINITY;
    std::vector<std::vector<double>> cum;
    for (const float* c : channels)
    {
        // K-weighting (re-derived per sample rate, as in the JS)
        Biquad shelf, hp;
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (kPi * f0 / fs), Vh = std::pow (10.0, G / 20), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1 + K / Q + K * K;
            shelf.b0 = (Vh + Vb * K / Q + K * K) / a0; shelf.b1 = 2 * (K * K - Vh) / a0; shelf.b2 = (Vh - Vb * K / Q + K * K) / a0;
            shelf.a1 = 2 * (K * K - 1) / a0; shelf.a2 = (1 - K / Q + K * K) / a0;
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773, K = std::tan (kPi * f0 / fs);
            const double a0 = 1 + K / Q + K * K;
            hp.b0 = 1; hp.b1 = -2; hp.b2 = 1; hp.a1 = 2 * (K * K - 1) / a0; hp.a2 = (1 - K / Q + K * K) / a0;
        }
        std::vector<double> cs (n + 1, 0.0);
        for (size_t i = 0; i < n; ++i) { const double y = hp.tick (shelf.tick (c[i])); cs[i + 1] = cs[i] + y * y; }
        cum.push_back (std::move (cs));
    }
    std::vector<double> blocks;
    for (size_t st = 0; st + blk <= n; st += step)
    {
        double z = 0;
        for (auto& c : cum) z += (c[st + blk] - c[st]) / (double) blk;
        blocks.push_back (z);
    }
    auto L = [] (double z) { return -0.691 + 10 * std::log10 (z + 1e-20); };
    std::vector<double> absb;
    for (double z : blocks) if (L (z) > -70) absb.push_back (z);
    if (absb.empty()) return -INFINITY;
    const double meanAbs = std::accumulate (absb.begin(), absb.end(), 0.0) / (double) absb.size();
    const double relGate = L (meanAbs) - 10;
    double s = 0; int c = 0;
    for (double z : absb) if (L (z) > relGate) { s += z; ++c; }
    return L (s / c);
}

Features analyze (const AudioData& input, bool withPitch)
{
    Features F;
    const double fs = input.sampleRate;
    F.sampleRate = fs;
    if (input.channels.empty() || input.length() == 0) return F;
    const size_t n = std::min (input.length(), (size_t) std::lround (kMaxAnalysisSeconds * fs));
    std::vector<float> x (n, 0.0f);
    const float nc = (float) input.channels.size();
    for (auto& c : input.channels)
        for (size_t i = 0; i < n; ++i) x[i] += c[i] / nc;
    F.duration = (double) input.length() / fs;
    F.analysedSeconds = std::min (F.duration, kMaxAnalysisSeconds);

    double peak = 0;
    for (size_t i = 0; i < n; ++i) peak = std::max (peak, (double) std::abs (x[i]));
    const size_t fr = (size_t) std::lround (0.05 * fs);
    std::vector<double> frameDb;
    for (size_t st = 0; st + fr <= n; st += fr)
    {
        double s = 0;
        for (size_t i = st; i < st + fr; ++i) s += (double) x[i] * x[i];
        frameDb.push_back (10 * std::log10 (s / (double) fr + 1e-20));
    }
    const double maxFrame = frameDb.empty() ? -200 : *std::max_element (frameDb.begin(), frameDb.end());
    const double gate = std::max (maxFrame - 40, -70.0);
    std::vector<double> active;
    for (double v : frameDb) if (v > gate) active.push_back (v);
    double rmsDb = -INFINITY;
    if (! active.empty())
    {
        double s = 0;
        for (double v : active) s += std::pow (10.0, v / 10);
        rmsDb = 10 * std::log10 (s / (double) active.size());
    }
    F.peakDb = linToDb (peak);
    F.rmsDb = rmsDb;
    F.crestDb = F.peakDb - rmsDb;
    F.dynamicsDb = active.empty() ? 0 : percentile (active, 0.95) - percentile (active, 0.10);

    std::vector<double> win (kFftSize);
    for (int i = 0; i < kFftSize; ++i) win[(size_t) i] = 0.5 - 0.5 * std::cos (2 * kPi * i / (kFftSize - 1));
    const int nb = kFftSize / 2;
    std::vector<double> psd ((size_t) nb, 0.0), re ((size_t) kFftSize), im ((size_t) kFftSize);
    int frames = 0;
    double centroidSum = 0, centroidW = 0;
    std::vector<double> sibFrames;
    const double binHz = fs / kFftSize;
    for (size_t st = 0; st + kFftSize <= n; st += kHop)
    {
        double e = 0;
        for (int i = 0; i < kFftSize; ++i) { const double v = x[st + (size_t) i]; re[(size_t) i] = v * win[(size_t) i]; im[(size_t) i] = 0; e += v * v; }
        const double lvl = 10 * std::log10 (e / kFftSize + 1e-20);
        if (lvl <= gate) continue;
        fft (re, im);
        double num = 0, den = 0, sib = 0, body = 0;
        for (int k = 1; k < nb; ++k)
        {
            const double pw = re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k];
            psd[(size_t) k] += pw;
            const double f = k * binHz;
            if (f >= 80 && f <= 16000) { num += f * pw; den += pw; }
            if (f >= 5000 && f <= 10000) sib += pw; else if (f >= 200 && f < 5000) body += pw;
        }
        if (den > 0) { centroidSum += num; centroidW += den; }
        sibFrames.push_back (10 * std::log10 ((sib + 1e-20) / (body + 1e-20)));
        ++frames;
    }
    for (auto& v : psd) v /= std::max (1, frames);

    F.bandFreqs = analysisBandFreqs();
    const double ratio = std::pow (16000.0 / 60.0, 1.0 / 23.0);
    for (int b = 0; b < 24; ++b)
    {
        const double fc = F.bandFreqs[(size_t) b], lo = fc / std::sqrt (ratio), hi = fc * std::sqrt (ratio);
        double s = 0; int c = 0;
        for (int k = std::max (1, (int) std::floor (lo / binHz)); k <= std::min (nb - 1, (int) std::ceil (hi / binHz)); ++k) { s += psd[(size_t) k]; ++c; }
        F.bandsDb[(size_t) b] = 10 * std::log10 (s / std::max (1, c) + 1e-20);
    }
    double meanPow = 0;
    for (double v : F.bandsDb) meanPow += std::pow (10.0, v / 10);
    meanPow /= 24;
    for (int b = 0; b < 24; ++b) F.shapeDb[(size_t) b] = F.bandsDb[(size_t) b] - 10 * std::log10 (meanPow + 1e-20);
    for (int b = 0; b < kDisplayBars; ++b)
    {
        const double lo = 20 * std::pow (1000.0, (double) b / kDisplayBars), hi = 20 * std::pow (1000.0, (double) (b + 1) / kDisplayBars);
        double s = 0; int c = 0;
        for (int k = std::max (1, (int) std::floor (lo / binHz)); k <= std::min (nb - 1, (int) std::ceil (hi / binHz)); ++k) { s += psd[(size_t) k]; ++c; }
        F.displayDb[(size_t) b] = 10 * std::log10 (s / std::max (1, c) + 1e-20);
    }
    F.centroidHz = centroidW > 0 ? centroidSum / centroidW : 0;
    F.sibilanceDb = sibFrames.empty() ? -60 : percentile (sibFrames, 0.5);
    F.sibilancePeakDb = sibFrames.empty() ? -60 : percentile (sibFrames, 0.95);
    auto bandSum = [&] (double a, double b) { double s = 0; for (int k = 1; k < nb; ++k) { const double f = k * binHz; if (f >= a && f < b) s += psd[(size_t) k]; } return s; };
    const double tot = bandSum (40, 16000) + 1e-20;
    F.balanceLowDb = 10 * std::log10 (bandSum (40, 250) / tot + 1e-20);
    F.balanceMidDb = 10 * std::log10 (bandSum (250, 4000) / tot + 1e-20);
    F.balanceHighDb = 10 * std::log10 (bandSum (4000, 16000) / tot + 1e-20);

    F.lufs = integratedLufs ({ x.data() }, n, fs);
    F.lufsFinite = std::isfinite (F.lufs);

    std::vector<double> decays;
    for (int i = 2; i < (int) frameDb.size() - 6; ++i)
    {
        const auto fi = frameDb[(size_t) i];
        if (fi > gate + 15 && fi >= frameDb[(size_t) i - 1] && fi >= frameDb[(size_t) i + 1])
        {
            const double a = frameDb[(size_t) i + 2], b = frameDb[(size_t) i + 6];
            if (a > b && a - b > 3) decays.push_back ((a - b) / (4 * 0.05));
        }
    }
    {
        // phrase tails on 10 ms frames
        const size_t h = (size_t) std::max (1L, std::lround (0.01 * fs));
        // measured in a 200 Hz - 2 kHz band: reverb decays faster at high frequencies, so the full-band slope
        // would depend on how bright the voice is, not only on the reverb
        std::vector<double> band (n);
        {
            const double aL = std::exp (-2 * kPi * 2000 / fs), aH = std::exp (-2 * kPi * 200 / fs);
            double l1 = 0, l2 = 0, hp = 0;
            for (size_t i = 0; i < n; ++i)
            {
                l1 = (1 - aL) * x[i] + aL * l1;
                l2 = (1 - aL) * l1 + aL * l2;
                hp = (1 - aH) * l2 + aH * hp;
                band[i] = l2 - hp;
            }
        }
        std::vector<double> L;
        for (size_t st = 0; st + h <= n; st += h)
        {
            double e = 0;
            for (size_t i = st; i < st + h; ++i) e += band[i] * band[i];
            L.push_back (10 * std::log10 (e / (double) h + 1e-20));
        }
        auto pmean = [&] (size_t a, size_t b) { double e = 0; for (size_t k = a; k < b; ++k) e += std::pow (10.0, L[k] / 10); return 10 * std::log10 (e / (double) (b - a) + 1e-20); };
        const double maxL = L.empty() ? -200 : *std::max_element (L.begin(), L.end());
        // background noise is subtracted (power) so a dry voice's tail is not just its noise floor
        const double floorP = L.empty() ? 0 : std::pow (10.0, percentile (L, 0.05) / 10);
        auto excess = [&] (size_t a, size_t b, double ref) {
            double e = 0;
            for (size_t k = a; k < b; ++k) e += std::pow (10.0, L[k] / 10);
            e = e / (double) (b - a) - floorP;
            return 10 * std::log10 (std::max (e, std::pow (10.0, (ref - 80) / 10)));
        };
        std::vector<double> tails, slopes;
        for (size_t j = 10; j + 41 < L.size(); ++j)
        {
            const double lv = pmean (j - 10, j + 1);
            if (lv < maxL - 25 || L[j] < lv - 6) continue;
            bool end = true;
            for (size_t k = j + 3; k <= j + 40 && end; ++k) if (L[k] > lv - 6) end = false;
            if (! end) continue;
            // a reverb tail keeps falling; a quieter next note holds or starts with an onset: not a phrase end
            for (size_t k = j + 5; k <= j + 40 && end; ++k) if (L[k] > pmean (k - 4, k) + 4) end = false;
            const double tail = excess (j + 10, j + 30, lv) - lv;
            if (end && tail > -40)
            {
                // a tail falls steadily: each 100 ms segment below the one before, never rising (a burst after silence does)
                const double e0 = excess (j + 3, j + 10, lv), e1 = excess (j + 10, j + 20, lv), e2 = excess (j + 20, j + 30, lv), e3 = excess (j + 30, j + 40, lv);
                if (e1 > e0 + 1 || e2 > e1 + 1 || e3 > e2 + 1 || e1 - e3 < 2) end = false;
                // and it fades: a drop of more than 10 dB in one 10 ms frame while still loud is a sound stopping (a held note), not reverb
                for (size_t k = j + 5; k <= j + 40 && end; ++k) if (L[k - 1] > lv - 50 && L[k] < L[k - 1] - 10) end = false;
            }
            if (! end) continue;
            tails.push_back (tail);
            // decay rate: least-squares line through the floor-corrected level, 100-400 ms after the end
            {
                double sx = 0, sy = 0, sxx = 0, sxy = 0;
                int cnt = 0;
                for (size_t k = j + 10; k < j + 40; k += 2)
                {
                    const double y = excess (k, k + 2, lv);
                    if (y < lv - 70) break;   // reached the floor
                    const double xx = 0.01 * (double) (k - j);
                    sx += xx; sy += y; sxx += xx * xx; sxy += xx * y; ++cnt;
                }
                const double den = cnt * sxx - sx * sx;
                slopes.push_back (cnt >= 5 && den > 0 ? -(cnt * sxy - sx * sy) / den : 0.0);
            }
            j += 40;
        }
        F.phraseEnds = (int) tails.size();
        if (tails.size() >= 3) { F.phraseTailDb = percentile (tails, 0.5); F.phraseTailSlopeDbPerS = percentile (slopes, 0.5); }
    }
    const double decayRate = decays.empty() ? 0 : percentile (decays, 0.5);
    F.rt60Estimate = decayRate > 0 ? std::min (8.0, 60 / decayRate) : -1;
    F.ambienceSamples = (int) decays.size();

    if (withPitch)
    {
        const size_t pf = (size_t) std::lround (0.04 * fs), ph = (size_t) std::lround (0.01 * fs);
        const size_t stepD = (size_t) std::max (1L, std::lround (fs / 16000));
        std::vector<double> f0s;
        int trackLen = 0;
        std::vector<double> frame;
        for (size_t st = 0; st + pf * 2 <= n && trackLen < 6000; st += ph)
        {
            double e = 0;
            for (size_t i = st; i < st + pf; ++i) e += (double) x[i] * x[i];
            const double lvl = 10 * std::log10 (e / (double) pf + 1e-20);
            ++trackLen;
            if (lvl <= gate + 6) continue;
            frame.assign ((size_t) std::floor ((double) (pf * 2) / (double) stepD), 0.0);
            for (size_t i = 0; i < frame.size(); ++i) frame[i] = x[st + i * stepD];
            const Yin r = yinPitch (frame, fs / (double) stepD, 70, 1000);
            if (r.hz > 0 && r.clarity > 0.8)
            {
                const double m = 69 + 12 * std::log2 (r.hz / 440);
                f0s.push_back (r.hz);
                F.pcHist[(size_t) (((std::lround (m) % 12) + 12) % 12)] += std::pow (10.0, lvl / 20);
            }
        }
        F.hasPitch = true;
        F.key = estimateKey (F.pcHist);
        F.voicedFrames = (int) f0s.size();
        F.voicedRatio = (double) f0s.size() / std::max (1, trackLen);
        if (! f0s.empty())
        {
            F.medianHz = percentile (f0s, 0.5); F.lowHz = percentile (f0s, 0.05); F.highHz = percentile (f0s, 0.95);
            for (int q = 0; q <= 10; ++q) F.f0Quantiles[(size_t) q] = percentile (f0s, q / 10.0);
        }
        if (f0s.size() >= 100)
        {
            // deviation from the nearest semitone, cents; overall offset = circular mean
            double sx = 0, sy = 0;
            std::vector<double> dev (f0s.size());
            for (size_t i = 0; i < f0s.size(); ++i)
            {
                const double c = 1200 * std::log2 (f0s[i] / 440.0);
                dev[i] = c - 100 * std::round (c / 100);
                sx += std::cos (2 * kPi * dev[i] / 100);
                sy += std::sin (2 * kPi * dev[i] / 100);
            }
            const double off = 100 * std::atan2 (sy, sx) / (2 * kPi);
            int in = 0;
            for (double d : dev)
            {
                double e = d - off;
                e -= 100 * std::round (e / 100);
                if (std::abs (e) <= 12) ++in;
            }
            F.tuneOffsetCents = off;
            F.tunedRatio = (double) in / (double) dev.size();
        }
        if (f0s.size() < 100) { F.key.confidence = std::min (F.key.confidence, 0.3); F.key.reliable = false; }
    }
    F.valid = frames > 0 && std::isfinite (rmsDb);
    return F;
}
} // namespace vm
