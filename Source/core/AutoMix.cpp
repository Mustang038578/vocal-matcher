#include "AutoMix.h"
#include "Beat.h"
#include "../dsp/DspCore.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdarg>
#include <cstdio>
#include <numeric>

namespace vm
{
const char* const kMixStyleNames[kNumMixStyles] = { "Natural", "Pop", "R&B", "Hip-Hop", "Trap / Rage", "Lo-fi" };

namespace
{
// -------------------------------------------------------------------------------------------
// Style rules. These are common vocal-mixing conventions used as starting targets, not measurements
// of any artist or record. Every value is visible in the result as a normal parameter.
struct StyleRule
{
    double airTarget;      // wanted 10-14 kHz level re 1-4 kHz (dB)
    double presenceLift;   // largest presence boost (dB) at Character 50 %
    double mudThresh;      // low-mid bump above the trend before it is cut (dB)
    double compGr;         // average gain reduction on sung parts (dB) at Character 50 %
    double ratio, attack, release, knee;
    double satDrive; int satChar; double satMix;
    double sibTarget;      // wanted sibilance level (p95 of 5-10 kHz) re the sung level (dB)
    double revMix, revDecay, revPre, revTone;
    double dlyMix; int dlyDiv; double dlyFb;
    double dblMix;
    double lpf;
    double gateRange;
};
//                                 air   pres mud  gr  ratio atk  rel  knee  sat ch mix  sib   rev  dec  pre  tone  dly div fb  dbl  lpf    gate
constexpr StyleRule kRules[kNumMixStyles] = {
    /* Natural  */ { -20.0, 1.0, 5.0, 3.0, 2.5, 20, 180, 8,  0, 0, 30, -10, 10, 1.0, 20, 7000,  0, 3, 20,  0, 20000,  8 },
    /* Pop      */ { -14.0, 2.5, 3.5, 6.0, 4.0,  8, 100, 6, 12, 0, 40,  -9, 14, 1.6, 30, 8000, 10, 1, 25,  0, 20000, 12 },
    /* R&B      */ { -16.0, 1.5, 4.0, 5.0, 3.0, 15, 150, 8, 12, 1, 35, -10, 18, 2.2, 40, 7000, 14, 3, 30, 20, 20000, 10 },
    /* Hip-Hop  */ { -16.0, 2.5, 3.5, 6.0, 4.0,  5,  80, 6, 20, 1, 40,  -9,  8, 1.0, 20, 6500,  8, 3, 20,  0, 20000, 14 },
    /* Trap     */ { -15.0, 3.0, 3.0, 8.0, 5.0,  3,  60, 4, 30, 2, 35,  -9, 12, 1.4, 25, 7000, 16, 2, 30, 25, 20000, 16 },
    /* Lo-fi    */ { -26.0, 0.0, 4.0, 4.0, 3.0, 15, 150, 8, 30, 0, 50, -12, 15, 1.2, 20, 5000, 10, 3, 25,  0,  9000, 10 },
};
constexpr double kLufsTarget = -18.0; // vocal stem gain staging target (integrated LUFS)

std::string fmt (const char* f, ...)
{
    char buf[512];
    va_list ap;
    va_start (ap, f);
    std::vsnprintf (buf, sizeof buf, f, ap);
    va_end (ap);
    return buf;
}

double percentileOf (std::vector<double> v, double q)
{
    if (v.empty()) return 0;
    std::sort (v.begin(), v.end());
    const double pos = q * (double) (v.size() - 1);
    const size_t i = (size_t) pos;
    const double fr = pos - (double) i;
    return i + 1 < v.size() ? v[i] * (1 - fr) + v[i + 1] * fr : v[i];
}

double meanOver (const std::vector<double>& hz, const std::vector<double>& v, double lo, double hi)
{
    double s = 0; int c = 0;
    for (size_t i = 0; i < hz.size(); ++i) if (hz[i] >= lo && hz[i] < hi) { s += v[i]; ++c; }
    return c ? s / c : 0;
}

void setFree (ParamSet& p, const LockSet& locks, int id, double v)
{
    if (! locks.test ((size_t) id)) p[(size_t) id] = sanitize (id, v);
}

AudioData trimmed (const AudioData& in, double seconds)
{
    AudioData out = in;
    const size_t maxN = (size_t) std::lround (seconds * in.sampleRate);
    for (auto& c : out.channels) if (c.size() > maxN) c.resize (maxN);
    return out;
}
} // namespace

// -------------------------------------------------------------------------------------------
namespace
{
size_t nearestBand (const std::vector<double>& hz, double f)
{
    size_t best = 0;
    for (size_t i = 1; i < hz.size(); ++i) if (std::abs (std::log2 (hz[i] / f)) < std::abs (std::log2 (hz[best] / f))) best = i;
    return best;
}
double sidePeak (const std::vector<double>& db, size_t i)
{
    // band level minus the higher of the two flanks (bands 3-6 away on each side)
    auto flank = [&] (int dir)
    {
        double s = 0; int c = 0;
        for (int d = 3; d <= 6; ++d)
        {
            const long long j = (long long) i + dir * d;
            if (j >= 0 && j < (long long) db.size()) { s += db[(size_t) j]; ++c; }
        }
        return c ? s / c : db[i];
    };
    return db[i] - std::max (flank (-1), flank (1));
}
} // namespace

double VocalMeasure::deviationAt (double f) const
{
    if (bandHz.empty()) return 0;
    const size_t i = nearestBand (bandHz, f);
    return thirdDb[i] - trendDb[i];
}

double VocalMeasure::peakAt (double f) const
{
    if (bandHz.empty()) return 0;
    return sidePeak (bandDb, nearestBand (bandHz, f));
}

double truePeakDb (const AudioData& audio)
{
    constexpr int kOver = 4, kHalf = 12; // 24 taps per phase
    double h[kOver][2 * kHalf];
    for (int ph = 1; ph < kOver; ++ph)
        for (int k = 0; k < 2 * kHalf; ++k)
        {
            const double t = (double) (k - kHalf + 1) - (double) ph / kOver; // distance of input tap from the target point
            const double sinc = std::sin (kPi * t) / (kPi * t);
            const double w = 0.5 + 0.5 * std::cos (kPi * t / (kHalf + 0.5));
            h[ph][k] = sinc * w;
        }
    double peak = 0;
    for (const auto& ch : audio.channels)
    {
        const long long n = (long long) ch.size();
        for (long long i = 0; i < n; ++i)
        {
            peak = std::max (peak, (double) std::abs (ch[(size_t) i]));
            for (int ph = 1; ph < kOver; ++ph)
            {
                double acc = 0;
                for (int k = 0; k < 2 * kHalf; ++k)
                {
                    const long long idx = i + k - kHalf + 1;
                    if (idx >= 0 && idx < n) acc += h[ph][k] * ch[(size_t) idx];
                }
                peak = std::max (peak, std::abs (acc));
            }
        }
    }
    return linToDb (peak);
}

VocalMeasure measureVocal (const AudioData& in, bool withPitch)
{
    VocalMeasure m;
    const AudioData a = trimmed (in, kMaxAnalysisSeconds);
    const size_t n = a.length();
    const double fs = a.sampleRate;
    if (n < (size_t) (0.5 * fs) || a.channels.empty()) return m;

    const Features f = analyze (a, withPitch);
    if (! f.valid) return m;
    m.lufs = f.lufs; m.lufsFinite = f.lufsFinite; m.crestDb = f.crestDb; m.dynamicsDb = f.dynamicsDb; m.samplePeakDb = f.peakDb;
    if (f.hasPitch) { m.lowestF0 = f.lowHz; m.medianF0 = f.medianHz; }

    // mono mix
    std::vector<float> x (n);
    for (size_t i = 0; i < n; ++i)
    {
        double s = 0;
        for (const auto& c : a.channels) s += c[i];
        x[i] = (float) (s / (double) a.channels.size());
    }

    // frames
    const int N = fs > 64000 ? 8192 : 4096, hop = N / 2;
    const size_t nFrames = n >= (size_t) N ? (n - (size_t) N) / (size_t) hop + 1 : 0;
    if (nFrames < 4) return m;
    std::vector<double> win ((size_t) N);
    for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5 - 0.5 * std::cos (2 * kPi * i / N);
    const double winPow = std::accumulate (win.begin(), win.end(), 0.0, [] (double s, double w) { return s + w * w; });
    const int nb = N / 2 + 1;
    const double binHz = fs / N;
    std::vector<double> frameDb (nFrames), hfDb (nFrames);
    std::vector<std::vector<float>> spec (nFrames, std::vector<float> ((size_t) nb));
    std::vector<std::complex<double>> buf ((size_t) N);
    const int b5k = (int) std::ceil (5000 / binHz), b10k = std::min (nb - 1, (int) std::floor (10000 / binHz));
    for (size_t fr = 0; fr < nFrames; ++fr)
    {
        const size_t off = fr * (size_t) hop;
        double ms = 0;
        for (int i = 0; i < N; ++i) { const double v = x[off + (size_t) i]; ms += v * v; buf[(size_t) i] = v * win[(size_t) i]; }
        frameDb[fr] = 10 * std::log10 (ms / N + 1e-20);
        fftRadix2 (buf);
        double hf = 0;
        for (int k = 0; k < nb; ++k)
        {
            const double pw = std::norm (buf[(size_t) k]) / winPow; // mean-square density per bin
            spec[fr][(size_t) k] = (float) pw;
            if (k >= b5k && k <= b10k) hf += pw;
        }
        hfDb[fr] = 10 * std::log10 (2 * hf / N + 1e-20); // 5-10 kHz band level (mean square, dB)
    }

    // active (sung) frames vs pauses
    // The threshold sits between the pauses and the singing when there is a measurable floor.
    const double loud = percentileOf (frameDb, 0.95), p10 = percentileOf (frameDb, 0.10);
    const double activeThr = p10 > -110 && loud - p10 > 15 ? std::max (p10 + 0.35 * (loud - p10), loud - 35) : std::max (loud - 35, -70.0);
    std::vector<double> act, pauses;
    std::vector<size_t> actIdx;
    for (size_t i = 0; i < nFrames; ++i)
    {
        if (frameDb[i] > activeThr) { act.push_back (frameDb[i]); actIdx.push_back (i); }
        else if (frameDb[i] > -110) pauses.push_back (frameDb[i]);
    }
    if (act.empty()) return m;
    m.activeLevelDb = percentileOf (act, 0.5);
    if (pauses.size() >= 10) { m.noiseFloorDb = percentileOf (pauses, 0.5); m.noiseMeasured = true; }
    else if (act.size() + pauses.size() + 10 <= nFrames) { m.noiseFloorDb = -200; m.digitalSilence = true; } // pauses below -110 dBFS

    // long-term spectrum of the sung frames, 1/12-octave bands from 30 Hz
    std::vector<double> ltas ((size_t) nb, 0.0);
    for (size_t i : actIdx) for (int k = 0; k < nb; ++k) ltas[(size_t) k] += spec[i][(size_t) k];
    for (auto& v : ltas) v /= (double) actIdx.size();
    const double fTop = std::min (16000.0, 0.45 * fs);
    for (double fc = 30; fc <= fTop; fc *= std::pow (2.0, 1.0 / 12))
    {
        const double lo = fc * std::pow (2.0, -1.0 / 24), hi = fc * std::pow (2.0, 1.0 / 24);
        int k0 = (int) std::ceil (lo / binHz), k1 = (int) std::floor (hi / binHz);
        if (k1 < k0) k0 = k1 = (int) std::lround (fc / binHz);
        double s = 0;
        for (int k = std::max (0, k0); k <= std::min (nb - 1, k1); ++k) s += ltas[(size_t) k];
        s /= (double) std::max (1, k1 - k0 + 1);
        m.bandHz.push_back (fc);
        m.bandDb.push_back (10 * std::log10 (s + 1e-24));
    }
    const size_t B = m.bandHz.size();
    const double body = meanOver (m.bandHz, m.bandDb, 300, 3000);
    for (auto& v : m.bandDb) v -= body;
    auto smooth = [&] (int half)
    {
        std::vector<double> o (B);
        for (size_t i = 0; i < B; ++i)
        {
            double s = 0; int c = 0;
            for (int d = -half; d <= half; ++d)
            {
                const long long j = (long long) i + d;
                if (j >= 0 && j < (long long) B) { s += m.bandDb[(size_t) j]; ++c; }
            }
            o[i] = s / c;
        }
        return o;
    };
    const auto third = smooth (2);
    m.thirdDb = third;
    // trend: least-squares line (dB vs log2 f) through the 1/3-octave curve, 150 Hz - 8 kHz
    double sx = 0, sy = 0, sxx = 0, sxy = 0; int cnt = 0;
    for (size_t i = 0; i < B; ++i)
        if (m.bandHz[i] >= 150 && m.bandHz[i] <= std::min (8000.0, fTop))
        {
            const double lx = std::log2 (m.bandHz[i]);
            sx += lx; sy += third[i]; sxx += lx * lx; sxy += lx * third[i]; ++cnt;
        }
    const double slope = cnt > 2 ? (cnt * sxy - sx * sy) / (cnt * sxx - sx * sx) : 0, icpt = cnt > 2 ? (sy - slope * sx) / cnt : 0;
    m.trendDb.resize (B);
    std::vector<double> dev (B);
    for (size_t i = 0; i < B; ++i) { m.trendDb[i] = icpt + slope * std::log2 (m.bandHz[i]); dev[i] = third[i] - m.trendDb[i]; }

    m.rumbleDb = meanOver (m.bandHz, m.bandDb, 30, 70) - meanOver (m.bandHz, m.bandDb, 150, 400);
    m.boomDb = meanOver (m.bandHz, dev, 90, 180);
    // mud search starts above the sung fundamentals (cutting those thins the voice instead)
    m.mudDb = -99;
    const double mudLo = std::max (180.0, 1.3 * m.medianF0);
    for (size_t i = 0; i < B; ++i)
        if (m.bandHz[i] >= mudLo && m.bandHz[i] <= 600 && dev[i] > m.mudDb) { m.mudDb = dev[i]; m.mudHz = m.bandHz[i]; }
    m.harshDb = -99;
    for (size_t i = 0; i < B; ++i)
        if (m.bandHz[i] >= 1800 && m.bandHz[i] <= std::min (6500.0, fTop))
        {
            const double pk = sidePeak (m.bandDb, i);
            if (pk > m.harshDb) { m.harshDb = pk; m.harshHz = m.bandHz[i]; }
        }
    m.harshBroadDb = meanOver (m.bandHz, dev, 2500, 5000);
    m.presenceDb = meanOver (m.bandHz, dev, 3000, 6000);
    m.airDb = fTop > 12000 ? meanOver (m.bandHz, m.bandDb, 10000, 14000) - meanOver (m.bandHz, m.bandDb, 1000, 4000) : -40;

    // sibilance: 95th percentile of the 5-10 kHz band level over sung frames, re the sung level;
    // its frequency = spectral peak 4-11 kHz of the frames above the 90th percentile
    std::vector<double> hfAct;
    for (size_t i : actIdx) hfAct.push_back (hfDb[i]);
    m.sibilanceDb = percentileOf (hfAct, 0.95) - m.activeLevelDb;
    const double p90 = percentileOf (hfAct, 0.90);
    std::vector<double> sib ((size_t) nb, 0.0);
    for (size_t i : actIdx) if (hfDb[i] >= p90) for (int k = 0; k < nb; ++k) sib[(size_t) k] += spec[i][(size_t) k];
    double best = 0;
    for (double fc = 4000; fc <= std::min (11000.0, fTop); fc *= std::pow (2.0, 1.0 / 12))
    {
        const int k0 = (int) (fc * std::pow (2.0, -1.0 / 12) / binHz), k1 = std::min (nb - 1, (int) (fc * std::pow (2.0, 1.0 / 12) / binHz));
        double s = 0;
        for (int k = k0; k <= k1; ++k) s += sib[(size_t) k];
        if (s > best) { best = s; m.sibilanceHz = fc; }
    }
    m.valid = true;
    return m;
}

// -------------------------------------------------------------------------------------------
AutoMixResult runAutoMix (const AudioData& vocalIn, const ParamSet& current, const LockSet& locks, const AutoMixSettings& s,
                          ProgressFn progress, const std::atomic<bool>* abort)
{
    AutoMixResult res;
    const BeatAnalysis* beat = s.beat != nullptr && s.beat->valid ? s.beat : nullptr;
    const double balance = std::clamp (s.balanceDb, -6.0, 6.0);
    const double lufsTarget = beat ? std::clamp (beat->lufs + balance, -24.0, -10.0) : kLufsTarget;
    res.lufsTarget = lufsTarget;
    res.usedBeat = beat != nullptr;
    auto prog = [&] (double f, const std::string& l) { if (progress) progress (f, l); };
    auto aborted = [&] { return abort != nullptr && abort->load(); };
    auto& notes = res.notes;

    const AudioData vocal = trimmed (vocalIn, kMaxAnalysisSeconds);
    prog (0.03, "Measuring your vocal");
    const VocalMeasure m = measureVocal (vocal, true);
    if (! m.valid) { res.error = "Your vocal is silent or too short to analyse (needs at least 0.5 s with singing)."; return res; }
    res.before = m;
    if (aborted()) { res.error = "Cancelled"; return res; }

    const int st = std::clamp (s.style, 0, kNumMixStyles - 1);
    const StyleRule& R = kRules[st];
    const double c = std::clamp (s.character, 0.0, 1.0), cf = 0.6 + 0.8 * c;
    const double ef = 2.0 * std::clamp (s.effects, 0.0, 1.0);
    notes.push_back (fmt ("Style %s, character %d %%, effects %d %%. Measured: sung level %.1f dBFS, loudness %.1f LUFS, crest %.1f dB.",
                          kMixStyleNames[st], (int) std::lround (c * 100), (int) std::lround (s.effects * 100), m.activeLevelDb, m.lufs, m.crestDb));

    if (beat)
        notes.push_back (fmt ("Beat: %.1f LUFS, peak %.1f dBFS. Vocal loudness target %.1f LUFS (beat %+.1f dB%s). This assumes the beat plays at unity gain in your session.",
                              beat->lufs, beat->peakDb, lufsTarget, balance,
                              std::abs (lufsTarget - (beat->lufs + balance)) > 0.05 ? ", limited to -24..-10 LUFS" : ""));

    ParamSet p = current;
    auto set = [&] (int id, double v) { setFree (p, locks, id, v); };

    // ---- gain staging warning (the plug-in has no input trim before the dynamics) ----
    if (m.activeLevelDb < -40)
        notes.push_back (fmt ("Your vocal is very quiet (sung level %.1f dBFS). The compressor may not reach its target; record or clip-gain it louder (about -20 dBFS) for the best result.", m.activeLevelDb));

    // ---- noise gate ----
    const double snr = m.activeLevelDb - m.noiseFloorDb;
    if (m.noiseMeasured && m.noiseFloorDb > -72 && snr > 15)
    {
        const double thr = std::min (m.noiseFloorDb + std::clamp (0.35 * snr, 6.0, 20.0), m.activeLevelDb - 18);
        set (gate_on, 1); set (gate_threshold, thr); set (gate_range, R.gateRange); set (gate_release, 150);
        notes.push_back (fmt ("Gate on: noise floor in the pauses %.1f dBFS (%.0f dB below the singing). Threshold %.0f dB, range %.0f dB.",
                              m.noiseFloorDb, snr, p[gate_threshold], p[gate_range]));
    }
    else
    {
        set (gate_on, 0);
        if (m.noiseMeasured && snr <= 15)
            notes.push_back (fmt ("Gate off: the noise (%.1f dBFS) is too close to the singing (%.0f dB) to gate without cutting words. Use noise reduction before mixing.", m.noiseFloorDb, snr));
        else
            notes.push_back (m.noiseMeasured ? fmt ("Gate off: the pauses are already quiet (%.1f dBFS).", m.noiseFloorDb)
                             : m.digitalSilence ? std::string ("Gate off: the pauses are digital silence.")
                                                : std::string ("Gate off: no pauses long enough to measure a noise floor."));
    }

    // ---- EQ ----
    set (eq_on, 1);
    double hpf = m.lowestF0 > 0 ? std::clamp (0.7 * m.lowestF0, 60.0, 140.0) : 90.0;
    if (st == kStyleNatural || st == kStyleLofi) hpf = std::max (60.0, hpf * 0.9);
    if (m.rumbleDb > -10) hpf = std::max (hpf, 90.0);
    if (beat && beat->subDb > 6)
    {
        const double want = m.lowestF0 > 0 ? std::min (100.0, 0.85 * m.lowestF0) : 100.0;
        if (want > hpf + 1)
        {
            hpf = want;
            notes.push_back (fmt ("The beat's sub (40-100 Hz) is %.1f dB above its 200-1000 Hz band: low cut raised to %.0f Hz to keep the vocal out of the 808 / kick range%s.",
                                  beat->subDb, hpf, m.lowestF0 > 0 && hpf < 99.5 ? " (limited by your lowest notes)" : ""));
        }
    }
    set (eq_hpf, hpf);
    notes.push_back (m.lowestF0 > 0
        ? fmt ("Low cut %.0f Hz: your lowest sung notes are around %.0f Hz; rumble below 70 Hz is %.0f dB re the 150-400 Hz band.", p[eq_hpf], m.lowestF0, m.rumbleDb)
        : fmt ("Low cut %.0f Hz: no clear pitch found, using a safe default; rumble below 70 Hz is %.0f dB re 150-400 Hz.", p[eq_hpf], m.rumbleDb));

    set (eq_lowFreq, 180);
    if (m.boomDb > 3)
    {
        set (eq_lowGain, -std::min (4.0, 0.7 * (m.boomDb - 1.5)));
        notes.push_back (fmt ("Low shelf %.1f dB at 180 Hz: 90-180 Hz is %.1f dB above your vocal's spectral trend (boom / proximity effect).", p[eq_lowGain], m.boomDb));
    }
    else set (eq_lowGain, 0);

    if (m.mudDb > R.mudThresh)
    {
        set (eq_lmGain, -std::clamp (0.8 * (m.mudDb - R.mudThresh) + 1.0, 1.0, 6.0));
        set (eq_lmFreq, m.mudHz); set (eq_lmQ, 1.4);
        notes.push_back (fmt ("Low-mid cut %.1f dB at %.0f Hz: a bump %.1f dB above the trend (limit for this style %.1f dB) - mud / boxiness.", p[eq_lmGain], m.mudHz, m.mudDb, R.mudThresh));
    }
    else
    {
        set (eq_lmGain, 0);
        notes.push_back (fmt ("No low-mid cut: largest bump between %.0f and 600 Hz is %.1f dB (limit %.1f dB).", std::max (180.0, 1.3 * m.medianF0), m.mudDb, R.mudThresh));
    }

    bool harshCut = false;
    if (m.harshDb > 2.5)
    {
        set (eq_hmGain, -std::clamp (0.8 * (m.harshDb - 1.0), 1.5, 6.0));
        set (eq_hmFreq, m.harshHz); set (eq_hmQ, 3.0);
        harshCut = true;
        notes.push_back (fmt ("Harsh cut %.1f dB at %.0f Hz: a narrow resonance %.1f dB above both neighbouring regions.", p[eq_hmGain], m.harshHz, m.harshDb));
    }
    else if (m.harshBroadDb > 3)
    {
        set (eq_hmGain, -std::clamp (0.7 * (m.harshBroadDb - 2.0), 1.0, 4.0));
        set (eq_hmFreq, 3500); set (eq_hmQ, 1.2);
        harshCut = true;
        notes.push_back (fmt ("Broad harsh cut %.1f dB around 3.5 kHz: 2.5-5 kHz is %.1f dB above the trend.", p[eq_hmGain], m.harshBroadDb));
    }
    else
    {
        set (eq_hmGain, 0);
        notes.push_back (fmt ("No harshness cut: largest resonance 1.8-6.5 kHz is %.1f dB (limit 2.5 dB).", m.harshDb));
    }

    {
        double lift = std::clamp (R.presenceLift * cf - std::max (0.0, m.presenceDb), 0.0, 4.0);
        if (harshCut) lift *= 0.5;
        const double fq = harshCut && std::abs (p[eq_hmFreq] - 4500.0) < 1200 ? 5500.0 : 4500.0;
        set (eq_midGain, lift); set (eq_midFreq, fq); set (eq_midQ, 0.8);
        notes.push_back (lift > 0.05 ? fmt ("Presence +%.1f dB at %.0f Hz (style lift, 3-6 kHz measured %.1f dB re the trend%s).", lift, fq, m.presenceDb, harshCut ? ", halved because of the harsh cut" : "")
                                     : fmt ("No presence boost: 3-6 kHz is already %.1f dB above the trend.", m.presenceDb));
    }

    {
        double airTarget = R.airTarget;
        if (beat && beat->airDb > -39 && st != kStyleLofi && beat->airDb + 1 > airTarget)
        {
            airTarget = std::min (R.airTarget + 4, beat->airDb + 1);
            notes.push_back (fmt ("The beat is bright (air %.1f dB re 1-4 kHz): vocal air target raised from %.1f to %.1f dB so the top end is not buried.", beat->airDb, R.airTarget, airTarget));
        }
        double air = std::clamp ((airTarget - m.airDb) * 0.6, -4.0, 5.0);
        if (air > 2 && m.noiseMeasured && snr < 40) air = 2;
        set (eq_highGain, air); set (eq_highFreq, 10000);
        notes.push_back (fmt ("High shelf %+.1f dB at 10 kHz: air (10-14 kHz re 1-4 kHz) measured %.1f dB, target %.1f dB%s.",
                              p[eq_highGain], m.airDb, airTarget, air == 2 && snr < 40 ? " (limited: hiss)" : ""));
    }
    set (eq_lpf, R.lpf);
    if (R.lpf < 19999) notes.push_back (fmt ("High cut %.0f Hz: part of the %s sound.", R.lpf, kMixStyleNames[st]));

    // ---- de-esser ----
    double sibExcess = m.sibilanceDb - R.sibTarget;
    set (deess_on, 1); set (deess_freq, std::clamp (m.sibilanceHz, 4000.0, 11000.0)); set (deess_width, 1.0);
    set (deess_amount, std::clamp (15 + 8 * sibExcess, 10.0, 80.0));

    // ---- compressor (threshold from the measured level, refined in the loop) ----
    const double ratio = 1 + (R.ratio - 1) * cf, grTarget = R.compGr * cf;
    set (comp_on, 1); set (comp_ratio, ratio); set (comp_attack, R.attack / cf); set (comp_release, R.release); set (comp_knee, R.knee);
    set (comp_mix, 100); set (comp_makeup, 0);
    set (comp_threshold, m.activeLevelDb + 3 - grTarget / (1 - 1 / p[comp_ratio]));

    // ---- saturation ----
    const double drive = R.satDrive * cf;
    if (drive > 0.5) { set (sat_on, 1); set (sat_drive, drive); set (sat_mix, R.satMix); set (sat_character, R.satChar); set (sat_tone, 0); }
    else set (sat_on, 0);
    notes.push_back (p[sat_on] > 0.5 ? fmt ("Saturation %s, drive %.0f %%, mix %.0f %% (style and character).", choiceLabel (sat_character, (int) p[sat_character]).c_str(), p[sat_drive], p[sat_mix])
                                     : std::string ("Saturation off (style / character)."));

    // ---- effects (style defaults scaled by Effects) ----
    const ParamSet effectsOn = [&]
    {
        ParamSet e = p;
        auto sf = [&] (int id, double v) { setFree (e, locks, id, v); };
        const double rv = R.revMix * ef, dl = R.dlyMix * ef, db = R.dblMix * ef;
        double pre = R.revPre;
        if (beat && beat->bpm > 0 && beat->tempoConfidence >= 0.3)
        {   // the tempo-synced value (1/64 or 1/32 note) closest to the style's pre-delay
            const double a64 = 60000.0 / beat->bpm / 16, a32 = 60000.0 / beat->bpm / 8;
            pre = std::clamp (std::abs (a64 - R.revPre) <= std::abs (a32 - R.revPre) ? a64 : a32, 10.0, 80.0);
        }
        sf (reverb_on, rv >= 1 ? 1 : 0); sf (reverb_mix, std::min (40.0, rv)); sf (reverb_decay, R.revDecay); sf (reverb_predelay, pre); sf (reverb_tone, R.revTone);
        sf (delay_on, dl >= 1 ? 1 : 0); sf (delay_mix, std::min (35.0, dl)); sf (delay_division, R.dlyDiv); sf (delay_feedback, R.dlyFb); sf (delay_tone, 5000);
        sf (double_on, db >= 1 ? 1 : 0); sf (double_mix, std::min (50.0, db));
        sf (chorus_on, 0);
        return e;
    }();
    auto dryOf = [&] (const ParamSet& q)
    {
        ParamSet d = q;
        for (int id : { reverb_on, delay_on, double_on, chorus_on }) d[(size_t) id] = 0;
        return d;
    };

    // ---- closed loop on the dry chain ----
    double makeupNeeded = 0;
    std::vector<std::string> loopNotes;
    for (int pass = 0; pass < 4; ++pass)
    {
        if (aborted()) { res.error = "Cancelled"; return res; }
        prog (0.15 + 0.17 * pass, "Rendering and measuring (pass " + std::to_string (pass + 1) + " of 4)");
        RenderStats rs;
        rs.activeThresholdDb = m.activeLevelDb - 12;
        const AudioData out = renderOffline (vocal, dryOf (p), rs);
        const VocalMeasure o = measureVocal (out, false);
        res.passes = pass + 1;
        res.stats = rs;
        if (! o.valid) break;
        bool changed = false;

        // compression: move the threshold so the average gain reduction meets the target
        const double grErr = grTarget - rs.avgCompGrDb;
        if (std::abs (grErr) > 0.5 && ! locks.test (comp_threshold))
        {
            const double before = p[comp_threshold];
            set (comp_threshold, p[comp_threshold] - 0.8 * grErr / (1 - 1 / p[comp_ratio]));
            changed = changed || std::abs (p[comp_threshold] - before) > 0.05;
        }
        makeupNeeded = std::min (10.0, 0.7 * rs.avgCompGrDb);

        // de-essing: sibilance after processing (includes the EQ) toward the style target
        sibExcess = o.sibilanceDb - R.sibTarget;
        if (sibExcess > 0.5 && p[deess_amount] < 90)
        {
            set (deess_amount, std::min (90.0, p[deess_amount] + 8 * sibExcess)); changed = true;
        }
        else if (sibExcess < -3 && p[deess_amount] > 10)
        {
            set (deess_amount, std::max (10.0, p[deess_amount] + 4 * (sibExcess + 2))); changed = true;
        }

        // gate: it must not bite into the singing
        if (p[gate_on] > 0.5 && rs.avgGateGrDb > 1.5 && ! locks.test (gate_threshold))
        {
            set (gate_threshold, p[gate_threshold] - 3); changed = true;
        }

        // EQ cuts: verify the bumps are now under the limits
        // EQ cuts: verify each bump is now under its limit at the frequency that was cut
        if (p[eq_lmGain] < -0.5 && ! locks.test (eq_lmGain) && o.deviationAt (p[eq_lmFreq]) > R.mudThresh + 1 && p[eq_lmGain] > -8)
        {
            set (eq_lmGain, p[eq_lmGain] - 1); changed = true;
            loopNotes.push_back (fmt ("Pass %d: low-mid still %.1f dB above the trend at %.0f Hz after the cut - cut deepened to %.1f dB.", pass + 1, o.deviationAt (p[eq_lmFreq]), p[eq_lmFreq], p[eq_lmGain]));
        }
        if (p[eq_hmGain] < -0.5 && ! locks.test (eq_hmGain) && o.peakAt (p[eq_hmFreq]) > 3.5 && p[eq_hmGain] > -8)
        {
            set (eq_hmGain, p[eq_hmGain] - 1); changed = true;
            loopNotes.push_back (fmt ("Pass %d: resonance at %.0f Hz still %.1f dB proud - cut deepened to %.1f dB.", pass + 1, p[eq_hmFreq], o.peakAt (p[eq_hmFreq]), p[eq_hmGain]));
        }

        if (! changed) break;
    }
    for (auto& n : loopNotes) notes.push_back (n);
    if (res.stats.avgCompGrDb + 1.5 < grTarget && p[comp_threshold] <= -39.9)
        notes.push_back ("The compressor threshold is at its lowest setting and still under target: the vocal is too quiet for the target compression.");
    notes.push_back (fmt ("Compressor %.1f:1, attack %.0f ms, release %.0f ms, threshold %.1f dB: average gain reduction on the singing %.1f dB (target %.1f dB).",
                          p[comp_ratio], p[comp_attack], p[comp_release], p[comp_threshold], res.stats.avgCompGrDb, grTarget));
    notes.push_back (fmt ("De-esser at %.0f Hz (sibilance peak frequency), amount %.0f %%: sibilance %.1f dB re the singing before, target %.1f dB.",
                          p[deess_freq], p[deess_amount], m.sibilanceDb, R.sibTarget));
    set (comp_makeup, makeupNeeded);

    // ---- effects + loudness / true peak on the full chain ----
    for (int id : { reverb_on, reverb_mix, reverb_decay, reverb_predelay, reverb_tone, delay_on, delay_mix, delay_division, delay_feedback, delay_tone,
                    double_on, double_mix, chorus_on })
        p[(size_t) id] = effectsOn[(size_t) id];
    if (ef <= 0) notes.push_back ("Effects off (Effects 0 %).");
    else
        notes.push_back (fmt ("Effects: reverb %s, delay %s, doubler %s (style defaults x %.1f).",
                              p[reverb_on] > 0.5 ? fmt ("%.0f %% / %.1f s", p[reverb_mix], p[reverb_decay]).c_str() : "off",
                              p[delay_on] > 0.5 ? fmt ("%.0f %% at %s", p[delay_mix], choiceLabel (delay_division, (int) p[delay_division]).c_str()).c_str() : "off",
                              p[double_on] > 0.5 ? fmt ("%.0f %%", p[double_mix]).c_str() : "off", ef));

    auto levelLoop = [&] (double progBase)
    {
        for (int pass = 0; pass < 3; ++pass)
        {
            if (aborted()) return false;
            prog (progBase + 0.03 * pass, "Setting the output level");
            const AudioData out = renderOffline (vocal, p);
            const VocalMeasure o = measureVocal (out, false);
            if (! o.valid || ! o.lufsFinite) break;
            const double err = lufsTarget - o.lufs;
            if (std::abs (err) < 0.3) break;
            // the output knob tops out at +12 dB; the rest goes to compressor makeup (up to +10 dB)
            const double want = p[global_output] + err;
            const double over = std::max (0.0, want - 12.0);
            if (over > 0 && ! locks.test (comp_makeup)) set (comp_makeup, std::min (10.0, p[comp_makeup] + over));
            set (global_output, want);
        }
        return true;
    };
    if (! levelLoop (beat ? 0.78 : 0.85)) { res.error = "Cancelled"; return res; }

    if (beat)
    {
        // ---- masking: where in 1.6-5 kHz is the beat loudest compared with the vocal at its final level ----
        auto worstMask = [&] (const ParamSet& q, double atHz, double& hzOut)
        {
            std::vector<double> vh, vd;
            thirdOctaveSpectrum (renderOffline (vocal, q), vh, vd);
            double worst = -1e9;
            for (size_t i = 0; i < vh.size(); ++i)
                for (size_t j = 0; j < beat->bandHz.size(); ++j)
                    if (std::abs (beat->bandHz[j] - vh[i]) < 1 && vh[i] >= 1550 && vh[i] <= 5100)
                    {
                        const double d = beat->bandDb[j] - vd[i];
                        if (atHz > 0 ? std::abs (std::log2 (vh[i] / atHz)) < 0.01 : d > worst) { worst = d; hzOut = vh[i]; }
                    }
            return worst;
        };
        prog (0.88, "Comparing your vocal with the beat");
        double mHz = 0;
        const double M = worstMask (p, 0, mHz);
        res.maskHz = mHz; res.maskDb = M;
        const bool nearHarsh = p[eq_hmGain] < -0.5 && std::abs (std::log2 (mHz / std::max (1.0, (double) p[eq_hmFreq]))) < 1.0 / 3;
        if (mHz > 0 && M > 3 && ! nearHarsh && ! locks.test (eq_midGain) && ! locks.test (eq_midFreq))
        {
            const double boost = std::clamp (0.5 * (M - 3) + 1, 1.0, 3.0);
            const double was = p[eq_midGain], wasHz = p[eq_midFreq];
            // keep the style's presence lift when the band is close to it; otherwise the bell moves
            const bool close = std::abs (std::log2 (mHz / std::max (1.0, wasHz))) < 2.0 / 3;
            set (eq_midGain, close ? std::max (was, boost) : boost); set (eq_midFreq, mHz); set (eq_midQ, 1.0);
            notes.push_back (fmt ("Masking: at %.0f Hz the beat is %.1f dB louder than your vocal (1/3-octave, 1.6-5 kHz). Presence bell moved from %+.1f dB at %.0f Hz to %+.1f dB at %.0f Hz.",
                                  mHz, M, was, wasHz, p[eq_midGain], mHz));
            if (! levelLoop (0.9)) { res.error = "Cancelled"; return res; }
        }
        else if (mHz > 0 && M > 3)
            notes.push_back (fmt ("Masking: at %.0f Hz the beat is %.1f dB louder than your vocal; no vocal boost there (%s).", mHz, M,
                                  nearHarsh ? "it is next to the harshness cut" : "the presence bell is locked"));
        else if (mHz > 0)
            notes.push_back (M > 0 ? fmt ("Masking: the beat is at most %.1f dB above your vocal in 1.6-5 kHz (at %.0f Hz): no presence change needed.", M, mHz)
                                   : fmt ("Masking: the beat stays at least %.1f dB below your vocal in 1.6-5 kHz (closest at %.0f Hz): no presence change needed.", -M, mHz));
        if (mHz > 0) { double h2 = 0; res.maskAfterDb = worstMask (p, mHz, h2); }
        if (mHz > 0 && M > 3)
            res.beatAdvice.push_back (fmt ("Dip the beat about %.1f dB at %.0f Hz (bell, Q about 1.5), or sidechain that band to the vocal. Not applied: Vocal Matcher does not process the beat.",
                                           std::clamp (M - 3, 1.5, 4.0), mHz));
        if (beat->peakDb > -3 && lufsTarget > beat->lufs - 6)
            res.beatAdvice.push_back (fmt ("The beat peaks at %.1f dBFS: with the vocal on top the mix bus may clip. Turn the beat down (or use a limiter on the master) - the balance stays the same if you lower both.", beat->peakDb));

        // ---- tempo / key from the beat (estimates; not blended with Intensity) ----
        if (beat->bpm > 0 && beat->tempoConfidence >= 0.3)
        {
            set (global_tempo, beat->bpm);
            notes.push_back (fmt ("Tempo %.1f BPM from the beat (estimate; %.1f BPM is the half / double-time alternative). Used for the tempo-synced delay when the host sends no tempo; in a DAW the host tempo wins. Reverb pre-delay %.0f ms (tempo-synced).",
                                  beat->bpm, beat->bpmAlternative, p[reverb_predelay]));
        }
        else notes.push_back ("Tempo: no steady beat found - tempo left unchanged.");
        if (beat->key.reliable && beat->key.key >= 0)
        {
            const int curScale = (int) p[autotune_scale];
            if (locks.test (autotune_key) || locks.test (autotune_scale))
                notes.push_back ("Key: estimated from the beat but your Key / Scale are locked - left unchanged.");
            else if (curScale > 1)
                notes.push_back (fmt ("Key: the beat sounds like %s %s; your scale (%s) was kept. Set it by hand if you want the beat's key.", kChoices_autotune_key[beat->key.key],
                                      beat->key.scale ? "minor" : "major", kChoices_autotune_scale[curScale]));
            else
            {
                set (autotune_key, beat->key.key); set (autotune_scale, beat->key.scale);
                notes.push_back (fmt ("Key %s %s from the beat (estimate, confidence %.0f %%) for Auto-Tune.", kChoices_autotune_key[beat->key.key], beat->key.scale ? "minor" : "major", beat->key.confidence * 100));
            }
        }
        else notes.push_back ("Key: the beat's key is not clear enough to set Auto-Tune (no change).");
    }
    res.proposed = p;

    // ---- blend with the intensity ----
    const double k = std::clamp (s.intensity, 0.0, 100.0) / 100.0;
    ParamSet fin = current;
    for (int id = 0; id < kNumParams; ++id)
    {
        if (locks.test ((size_t) id)) continue;
        const ParamDef& d = kParams[id];
        if (! d.preset && id != global_output && id != global_tempo) continue;
        const double a = current[(size_t) id], b = p[(size_t) id];
        if (a == b) continue;
        if (id == global_tempo) fin[(size_t) id] = (float) (k > 0 ? b : a);
        else if (d.type == PType::Float || d.type == PType::Int) fin[(size_t) id] = sanitize (id, a + (b - a) * k);
        else if (k > 0) fin[(size_t) id] = (float) b;
    }
    res.params = fin;

    prog (0.95, "Verifying the result");
    const AudioData finalOut = renderOffline (vocal, fin);
    res.after = measureVocal (finalOut, false);
    res.after.truePeakDb = truePeakDb (finalOut);
    if (res.after.valid)
        notes.push_back (fmt ("Output %+.1f dB: result %.1f LUFS (target %.1f LUFS at 100 %% intensity), true peak %.1f dBTP.",
                              fin[global_output], res.after.lufs, lufsTarget, res.after.truePeakDb));
    for (auto& a : res.beatAdvice) notes.push_back ("Beat suggestion: " + a);
    res.ok = true;
    prog (1, "Done");
    return res;
}
} // namespace vm
