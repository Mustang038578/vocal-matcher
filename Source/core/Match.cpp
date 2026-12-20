#include "Match.h"
#include "../dsp/Engine.h"
#include <cmath>
#include <memory>

namespace vm
{
const char* const kQualityMetricNames[6] = { "Tonal balance", "Brightness", "Sibilance", "Crest factor", "Dynamics", "Loudness" };

namespace
{
constexpr double kKeyConfidenceMin = 0.6;
constexpr double kW[6] = { 0.35, 0.15, 0.15, 0.15, 0.10, 0.10 };
constexpr double kScale[6] = { 4, 0.35, 5, 4, 6, 4 };
const int kEqGains[3] = { eq_lowGain, eq_midGain, eq_highGain };

double bandWeight (double f) { return f >= 100 && f <= 12000 ? 1.0 : 0.3; }

std::array<double, 6> distances (const Features& ref, const Features& out)
{
    double s = 0; int c = 0;
    for (int i = 0; i < 24; ++i)
    {
        const double f = ref.bandFreqs[(size_t) i];
        if (f < 100 || f > 12000) continue;
        const double d = ref.shapeDb[(size_t) i] - out.shapeDb[(size_t) i];
        s += d * d; ++c;
    }
    return { std::sqrt (s / std::max (1, c)),
             std::abs (std::log2 (std::max (1.0, ref.centroidHz) / std::max (1.0, out.centroidHz))),
             std::abs (ref.sibilanceDb - out.sibilanceDb),
             std::abs (ref.crestDb - out.crestDb),
             std::abs (ref.dynamicsDb - out.dynamicsDb),
             ref.lufsFinite && out.lufsFinite ? std::abs (ref.lufs - out.lufs) : 20.0 };
}

double jsRound (double v) { return std::floor (v + 0.5); }

void setIfFree (ParamSet& p, const LockSet& locks, int id, double v)
{
    if (! locks.test ((size_t) id)) p[(size_t) id] = sanitize (id, v);
}

bool solve (std::vector<std::vector<double>> M, std::vector<double>& x)
{
    const int n = (int) M.size();
    for (int c = 0; c < n; ++c)
    {
        int piv = c;
        for (int r = c + 1; r < n; ++r) if (std::abs (M[(size_t) r][(size_t) c]) > std::abs (M[(size_t) piv][(size_t) c])) piv = r;
        std::swap (M[(size_t) c], M[(size_t) piv]);
        if (std::abs (M[(size_t) c][(size_t) c]) < 1e-12) return false;
        for (int r = 0; r < n; ++r)
            if (r != c)
            {
                const double k = M[(size_t) r][(size_t) c] / M[(size_t) c][(size_t) c];
                for (int j = c; j <= n; ++j) M[(size_t) r][(size_t) j] -= k * M[(size_t) c][(size_t) j];
            }
    }
    x.assign ((size_t) n, 0.0);
    for (int i = 0; i < n; ++i) x[(size_t) i] = M[(size_t) i][(size_t) n] / M[(size_t) i][(size_t) i];
    return true;
}

struct EqCfg { double lowFreq, midFreq, midQ, highFreq; };

std::array<std::vector<double>, 3> eqBasis (double fs, const std::vector<double>& freqs, const EqCfg& cfg)
{
    std::array<std::vector<double>, 3> out;
    for (int b = 0; b < 3; ++b)
    {
        ParamSet p = defaultParams();
        p[eq_hpf] = 0; p[eq_lpf] = 20000;
        p[eq_lowGain] = p[eq_midGain] = p[eq_highGain] = 0;
        p[eq_lowFreq] = (float) cfg.lowFreq; p[eq_midFreq] = (float) cfg.midFreq; p[eq_midQ] = (float) cfg.midQ; p[eq_highFreq] = (float) cfg.highFreq;
        p[(size_t) kEqGains[b]] = 6;
        auto c = eqCurveDb (p, fs, freqs);
        for (auto& v : c) v /= 6;
        out[(size_t) b] = std::move (c);
    }
    return out;
}

std::vector<double> fitGains (const std::vector<double>& resid, const std::vector<double>& freqs,
                              const std::array<std::vector<double>, 3>& basis, const std::vector<int>& freeIdx, double lambda)
{
    std::vector<std::vector<double>> cols;
    for (int i : freeIdx) cols.push_back (basis[(size_t) i]);
    cols.push_back (std::vector<double> (freqs.size(), 1.0));
    const size_t n = cols.size();
    std::vector<std::vector<double>> M (n, std::vector<double> (n + 1, 0.0));
    for (size_t k = 0; k < freqs.size(); ++k)
    {
        const double w = bandWeight (freqs[k]);
        for (size_t i = 0; i < n; ++i)
        {
            M[i][n] += w * cols[i][k] * resid[k];
            for (size_t j = 0; j < n; ++j) M[i][j] += w * cols[i][k] * cols[j][k];
        }
    }
    for (size_t i = 0; i + 1 < n; ++i) M[i][i] += lambda;
    std::vector<double> x;
    if (! solve (M, x)) x.assign (n, 0.0);
    x.resize (freeIdx.size());
    return x;
}

double weightedErr (const std::vector<double>& resid, const std::vector<double>& freqs,
                    const std::array<std::vector<double>, 3>& basis, const std::array<double, 3>& gains)
{
    std::vector<double> r (resid.size());
    for (size_t k = 0; k < resid.size(); ++k)
    {
        double s = 0;
        for (int i = 0; i < 3; ++i) s += gains[(size_t) i] * basis[(size_t) i][k];
        r[k] = resid[k] - s;
    }
    double sw = 0, so = 0;
    for (size_t k = 0; k < freqs.size(); ++k) { const double w = bandWeight (freqs[k]); sw += w; so += w * r[k]; }
    const double off = so / sw;
    double e = 0;
    for (size_t k = 0; k < freqs.size(); ++k) e += bandWeight (freqs[k]) * (r[k] - off) * (r[k] - off);
    return e / sw;
}

double bandMean (const Features& f, const std::vector<double>& resid, double lo, double hi)
{
    double s = 0; int c = 0;
    for (int i = 0; i < 24; ++i) if (f.bandFreqs[(size_t) i] >= lo && f.bandFreqs[(size_t) i] < hi) { s += resid[(size_t) i]; ++c; }
    return c ? s / c : 0;
}

/** Shape smoothed over +-oct/2 octaves (power average); oct <= 0 returns it unchanged. */
std::array<double, 24> smoothedShape (const Features& f, double oct)
{
    if (oct <= 0) return f.shapeDb;
    std::array<double, 24> r {};
    for (int i = 0; i < 24; ++i)
    {
        double s = 0; int c = 0;
        for (int j = 0; j < 24; ++j)
            if (std::abs (std::log2 (f.bandFreqs[(size_t) j] / f.bandFreqs[(size_t) i])) <= oct / 2) { s += std::pow (10.0, f.shapeDb[(size_t) j] / 10); ++c; }
        r[(size_t) i] = 10 * std::log10 (s / std::max (1, c) + 1e-20);
    }
    return r;
}

void refine (ParamSet& p, const Features& ref, const Features& out, const LockSet& locks, int iter, const MatchOptions& opt = {})
{
    const double eqLimit = opt.eqLimitDb;
    const auto refShape = smoothedShape (ref, opt.shapeSmoothOctaves), outShape = smoothedShape (out, opt.shapeSmoothOctaves);
    const double fs = ref.sampleRate;
    const std::vector<double> freqs (ref.bandFreqs.begin(), ref.bandFreqs.end());
    std::vector<double> resid (24);
    for (int i = 0; i < 24; ++i) resid[(size_t) i] = refShape[(size_t) i] - outShape[(size_t) i];
    std::vector<int> freeIdx;
    for (int i = 0; i < 3; ++i) if (! locks.test ((size_t) kEqGains[i])) freeIdx.push_back (i);
    std::array<double, 3> cur { p[eq_lowGain], p[eq_midGain], p[eq_highGain] };
    auto applyFit = [&] (const std::vector<double>& inc, double damp)
    {
        std::array<double, 3> g = cur;
        for (size_t j = 0; j < freeIdx.size(); ++j)
            g[(size_t) freeIdx[j]] = clampv (cur[(size_t) freeIdx[j]] + damp * inc[j], -eqLimit, eqLimit);
        return g;
    };
    if (! freeIdx.empty())
    {
        if (iter == 0)
        {
            std::vector<double> mids { 400, 600, 900, 1400, 2000, 2800, 3800, 5000 }, qs { 0.7, 1.2 }, highs { 5000, 7000, 9000, 12000 }, lows { 150, 250 };
            if (locks.test (eq_midFreq)) mids = { p[eq_midFreq] };
            if (opt.bellQ > 0) qs = { opt.bellQ };
            if (locks.test (eq_midQ)) qs = { p[eq_midQ] };
            if (locks.test (eq_highFreq)) highs = { p[eq_highFreq] };
            if (locks.test (eq_lowFreq)) lows = { p[eq_lowFreq] };
            bool have = false;
            double bestE = 0;
            EqCfg bestCfg {};
            std::array<double, 3> bestG {};
            for (double lf : lows) for (double mf : mids) for (double mq : qs) for (double hf : highs)
            {
                const EqCfg cfg { lf, mf, mq, hf };
                const auto basis = eqBasis (fs, freqs, cfg);
                const auto inc = fitGains (resid, freqs, basis, freeIdx, 0.05);
                const auto g = applyFit (inc, 1);
                std::array<double, 3> delta { g[0] - cur[0], g[1] - cur[1], g[2] - cur[2] };
                const double e = weightedErr (resid, freqs, basis, delta) + 0.002 * (delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
                if (! have || e < bestE) { have = true; bestE = e; bestCfg = cfg; bestG = g; }
            }
            p[eq_lowFreq] = (float) bestCfg.lowFreq; p[eq_midFreq] = (float) bestCfg.midFreq;
            p[eq_midQ] = (float) bestCfg.midQ; p[eq_highFreq] = (float) bestCfg.highFreq;
            for (int i = 0; i < 3; ++i) setIfFree (p, locks, kEqGains[i], bestG[(size_t) i]);
        }
        else
        {
            const EqCfg cfg { p[eq_lowFreq], p[eq_midFreq], p[eq_midQ], p[eq_highFreq] };
            const auto basis = eqBasis (fs, freqs, cfg);
            const auto inc = fitGains (resid, freqs, basis, freeIdx, 0.1);
            const auto g = applyFit (inc, 0.7);
            for (int i = 0; i < 3; ++i) setIfFree (p, locks, kEqGains[i], g[(size_t) i]);
        }
    }
    const double sub = bandMean (ref, resid, 55, 95) - bandMean (ref, resid, 150, 400);
    if (iter == 0) setIfFree (p, locks, eq_hpf, sub < -8 ? 120 : sub < -4 ? 100 : 80);
    setIfFree (p, locks, eq_on, 1);

    const double sibOver = out.sibilancePeakDb - ref.sibilancePeakDb;
    if (sibOver > 1)
    {
        setIfFree (p, locks, deess_on, 1);
        setIfFree (p, locks, deess_amount, clampv (p[deess_amount] + sibOver * 6, 0.0, 85.0));
    }
    else if (sibOver < -2 && p[deess_amount] > 0)
        setIfFree (p, locks, deess_amount, clampv (p[deess_amount] + sibOver * 4, 0.0, 85.0));

    const double crestOver = out.crestDb - ref.crestDb, dynOver = out.dynamicsDb - ref.dynamicsDb;
    const double want = 0.6 * crestOver + 0.4 * dynOver;
    if (std::abs (want) > 0.5)
    {
        setIfFree (p, locks, comp_on, 1);
        if (iter == 0) setIfFree (p, locks, comp_threshold, clampv (out.rmsDb + 4, -40.0, -6.0));
        setIfFree (p, locks, comp_threshold, clampv (p[comp_threshold] - want * 0.8, -40.0, -6.0));
        setIfFree (p, locks, comp_ratio, clampv (p[comp_ratio] + want * 0.25, 1.5, 6.0));
    }

    const double rr = ref.rt60Estimate, ro = out.rt60Estimate;
    if (rr > 0 && ro >= 0) // JS: rr truthy && ro !== null  (ro is null when no estimate; here -1)
    {
        const double diff = rr - ro;
        if (diff > 0.25)
        {
            setIfFree (p, locks, reverb_on, 1);
            setIfFree (p, locks, reverb_decay, clampv (rr * 1.2, 0.4, 4.0));
            setIfFree (p, locks, reverb_mix, clampv (p[reverb_mix] + diff * 10, 0.0, 35.0));
        }
        else if (diff < -0.25 && p[reverb_mix] > 0)
            setIfFree (p, locks, reverb_mix, clampv (p[reverb_mix] + diff * 10, 0.0, 35.0));
    }

    if (ref.lufsFinite && out.lufsFinite)
        setIfFree (p, locks, global_output, clampv (p[global_output] + (ref.lufs - out.lufs), -24.0, 12.0));
}
} // namespace

Quality quality (const Features& ref, const Features& out)
{
    Quality q;
    q.distances = distances (ref, out);
    double sum = 0;
    for (int i = 0; i < 6; ++i)
    {
        const double m = q.distances[(size_t) i] / kScale[i];
        sum += kW[i] * m;
        q.parts[(size_t) i] = (int) jsRound (100 * std::exp (-m));
    }
    q.score = (int) jsRound (100 * std::exp (-sum));
    return q;
}

std::vector<double> eqCurveDb (const ParamSet& p, double fs, const std::vector<double>& freqs)
{
    std::vector<Biquad> fl;
    if (p[eq_hpf] > 20) fl.push_back (Biquad::make (BqType::hp, fs, p[eq_hpf], 0, 0.707));
    if (p[eq_lowGain] != 0) fl.push_back (Biquad::make (BqType::lowshelf, fs, p[eq_lowFreq], p[eq_lowGain], 0.707));
    if (std::abs (p[eq_lmGain]) > 1e-4f) fl.push_back (Biquad::make (BqType::peak, fs, p[eq_lmFreq], p[eq_lmGain], p[eq_lmQ]));
    if (p[eq_midGain] != 0) fl.push_back (Biquad::make (BqType::peak, fs, p[eq_midFreq], p[eq_midGain], p[eq_midQ]));
    if (std::abs (p[eq_hmGain]) > 1e-4f) fl.push_back (Biquad::make (BqType::peak, fs, p[eq_hmFreq], p[eq_hmGain], p[eq_hmQ]));
    if (p[eq_highGain] != 0) fl.push_back (Biquad::make (BqType::highshelf, fs, p[eq_highFreq], p[eq_highGain], 0.707));
    if (p[eq_lpf] < 19999) fl.push_back (Biquad::make (BqType::lp, fs, p[eq_lpf], 0, 0.707));
    std::vector<double> out;
    out.reserve (freqs.size());
    for (double f : freqs) { double s = 0; for (auto& c : fl) s += c.magDb (fs, f); out.push_back (s); }
    return out;
}

namespace
{
AudioData renderImpl (const AudioData& input, const ParamSet& params, bool prototypeCompat, int block, RenderStats* st)
{
    const size_t n = input.length();
    AudioData out;
    out.sampleRate = input.sampleRate;
    out.channels.assign (2, std::vector<float> (n, 0.0f));
    auto eng = std::make_unique<Engine>();
    eng->setPrototypeCompat (prototypeCompat);
    eng->prepare (input.sampleRate, block);
    eng->snapParams (params.data());
    const int lat = eng->getLatencySamples();
    std::vector<float> l ((size_t) block), r ((size_t) block);
    float* chp[2] = { l.data(), r.data() };
    const bool stereo = input.channels.size() > 1;
    double peak = 0, maxGr = 0;
    double sumC = 0, sumD = 0, sumG = 0, sumIdle = 0;
    int act = 0, idle = 0;
    const double thr = st != nullptr ? std::pow (10.0, st->activeThresholdDb / 10.0) : 0.0; // mean-square threshold
    std::vector<double> inPow; // mean square of each block's input, to label the block when its output appears
    for (size_t pos = 0; pos < n + (size_t) lat; pos += (size_t) block)
    {
        const int len = (int) std::min ((size_t) block, n + (size_t) lat - pos);
        double ms = 0;
        for (int i = 0; i < len; ++i)
        {
            const size_t s = pos + (size_t) i;
            l[(size_t) i] = s < n ? input.channels[0][s] : 0.0f;
            r[(size_t) i] = s < n ? (stereo ? input.channels[1][s] : input.channels[0][s]) : 0.0f;
            ms += 0.5 * ((double) l[(size_t) i] * l[(size_t) i] + (double) r[(size_t) i] * r[(size_t) i]);
        }
        eng->process (chp, 2, len, params.data());
        maxGr = std::max (maxGr, (double) eng->meters.compGrDb.load());
        if (st != nullptr && pos < n)
        {
            // gain reduction reported now acts on input that entered the pitch look-ahead earlier,
            // but the dynamics modules sit after it: label with the input that is leaving the pitch stage
            inPow.push_back (ms / std::max (1, len));
            const long long srcBlock = (long long) inPow.size() - 1 - (long long) (eng->pitch.getLatencySamples() / block);
            if (srcBlock >= 0)
            {
                if (inPow[(size_t) srcBlock] > thr)
                {
                    sumC += eng->meters.compGrDb.load(); sumD += eng->meters.deessGrDb.load(); sumG += eng->meters.gateGrDb.load(); ++act;
                }
                else { sumIdle += eng->meters.gateGrDb.load(); ++idle; }
            }
        }
        for (int i = 0; i < len; ++i)
        {
            const long long o = (long long) (pos + (size_t) i) - lat;
            if (o < 0 || o >= (long long) n) continue;
            out.channels[0][(size_t) o] = l[(size_t) i];
            out.channels[1][(size_t) o] = r[(size_t) i];
            peak = std::max (peak, (double) std::max (std::abs (l[(size_t) i]), std::abs (r[(size_t) i])));
        }
    }
    if (st != nullptr)
    {
        st->peakDb = linToDb (peak);
        st->maxCompGrDb = maxGr;
        st->activeBlocks = act; st->idleBlocks = idle;
        st->avgCompGrDb = act ? sumC / act : 0; st->avgDeessGrDb = act ? sumD / act : 0; st->avgGateGrDb = act ? sumG / act : 0;
        st->idleGateGrDb = idle ? sumIdle / idle : 0;
    }
    return out;
}
} // namespace

AudioData renderOffline (const AudioData& input, const ParamSet& params, double* peakDbOut, double* maxGrDbOut, bool prototypeCompat)
{
    RenderStats st;
    auto out = renderImpl (input, params, prototypeCompat, 1024, &st);
    if (peakDbOut) *peakDbOut = st.peakDb;
    if (maxGrDbOut) *maxGrDbOut = st.maxCompGrDb;
    return out;
}

AudioData renderOffline (const AudioData& input, const ParamSet& params, RenderStats& stats)
{
    return renderImpl (input, params, false, 256, &stats);
}

MatchResult runMatch (const AudioData& refBuf, const AudioData& tgtBuf, const ParamSet& current, const LockSet& locks,
                      double intensity, ProgressFn progress, const std::atomic<bool>* abort, int iterations, const MatchOptions& options)
{
    MatchResult res;
    auto prog = [&] (double f, const std::string& l) { if (progress) progress (f, l); };
    auto aborted = [&] { return abort != nullptr && abort->load(); };

    prog (0.02, "Analysing reference");
    const Features ref = analyze (refBuf, true);
    if (! ref.valid) { res.error = "The reference is silent or too short to analyse."; return res; }
    prog (0.15, "Analysing your vocal");
    const Features tgt = analyze (tgtBuf, false);
    if (! tgt.valid) { res.error = "Your vocal is silent or too short to analyse."; return res; }
    if (aborted()) { res.error = "Cancelled"; return res; }

    // Render on a trimmed copy (first 60 s) — the analysis only looks at the first minute anyway.
    AudioData tgtCut = tgtBuf;
    const size_t maxN = (size_t) std::lround (kMaxAnalysisSeconds * tgtBuf.sampleRate);
    for (auto& c : tgtCut.channels) if (c.size() > maxN) c.resize (maxN);

    prog (0.25, "Measuring current settings");
    const Features beforeOut = analyze (renderOffline (tgtCut, current), false);
    res.before = quality (ref, beforeOut);

    ParamSet p = current;
    const std::pair<int, double> neutral[] = {
        { eq_lowGain, 0 }, { eq_midGain, 0 }, { eq_highGain, 0 }, { eq_midQ, 0.9 }, { eq_lowFreq, 180 }, { eq_highFreq, 9000 },
        { deess_amount, 0 }, { deess_freq, 6500 }, { deess_width, 1 },
        { comp_ratio, 2.5 }, { comp_attack, 10 }, { comp_release, 120 }, { comp_makeup, 0 }, { comp_knee, 6 }, { comp_mix, 100 },
        { reverb_mix, 0 }, { global_output, 0 } };
    for (auto& [id, v] : neutral) setIfFree (p, locks, id, v);
    Features out = analyze (renderOffline (tgtCut, p), false);
    ParamSet bestP = p;
    int bestQ = quality (ref, out).score;
    for (int it = 0; it < iterations; ++it)
    {
        if (aborted()) { res.error = "Cancelled"; return res; }
        prog (0.3 + 0.6 * it / iterations, "Matching (pass " + std::to_string (it + 1) + " of " + std::to_string (iterations) + ")");
        refine (p, ref, out, locks, it, options);
        out = analyze (renderOffline (tgtCut, p), false);
        const int q = quality (ref, out).score;
        if (q >= bestQ) { bestQ = q; bestP = p; }
    }
    ParamSet proposed = bestP;

    res.keyEstimate = ref.key;
    if (ref.hasPitch && ref.key.key >= 0 && ref.key.reliable && ref.key.confidence >= kKeyConfidenceMin
        && ! locks.test (autotune_key) && ! locks.test (autotune_scale))
    {
        proposed[autotune_key] = (float) ref.key.key;
        proposed[autotune_scale] = (float) ref.key.scale; // choice index 0 = major, 1 = minor
        res.keyApplied = true;
    }

    const double k = clampv (intensity, 0.0, 100.0) / 100.0;
    ParamSet fin = current;
    for (int id = 0; id < kNumParams; ++id)
    {
        if (locks.test ((size_t) id)) continue;
        const ParamDef& d = kParams[id];
        if (! d.preset && id != global_output) continue;
        const double a = current[(size_t) id], b = proposed[(size_t) id];
        if (a == b) continue;
        if (d.type == PType::Float || d.type == PType::Int) fin[(size_t) id] = sanitize (id, a + (b - a) * k);
        else if (k > 0) fin[(size_t) id] = (float) b;
    }

    prog (0.95, "Verifying result");
    const AudioData finalRender = renderOffline (tgtCut, fin, &res.peakDb, &res.maxGainReductionDb);
    res.outFeatures = analyze (finalRender, false);
    res.after = quality (ref, res.outFeatures);
    res.params = fin;
    res.proposed = proposed;
    res.refFeatures = ref;
    res.tgtFeatures = tgt;
    res.ok = true;
    prog (1, "Done");
    return res;
}
} // namespace vm
