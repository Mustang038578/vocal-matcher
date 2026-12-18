#include "VocalMatch.h"
#include <cmath>
#include <complex>

namespace
{
    constexpr float kFitLoHz = 35.0f, kFitHiHz = 16000.0f;

    float maxBoostAt (float f)
    {
        if (f < 80.0f)  return 3.0f;   // don't pump up rumble
        if (f > 12000.0f) return 6.0f; // don't pump up hiss
        return 12.0f;
    }

    std::vector<float> smoothBands (const std::vector<float>& v)
    {
        // ~1/2-octave smoothing (Gaussian over +-3 sixth-octave bands)
        static const float w[] = { 0.05f, 0.11f, 0.2f, 0.28f, 0.2f, 0.11f, 0.05f };
        std::vector<float> out (v.size());
        const int n = (int) v.size();
        for (int i = 0; i < n; ++i)
        {
            float s = 0.0f, ws = 0.0f;
            for (int k = -3; k <= 3; ++k)
            {
                const int j = i + k;
                if (j < 0 || j >= n)
                    continue;
                s += w[k + 3] * v[(size_t) j];
                ws += w[k + 3];
            }
            out[(size_t) i] = s / ws;
        }
        return out;
    }

    // Regularised least-squares fit of the 18 peaking bands to a target curve.
    class EqFitter
    {
    public:
        EqFitter()
        {
            for (int i = 0; i < VocalAnalyzer::numBands; ++i)
            {
                const float f = VocalAnalyzer::bandCentreHz (i);
                if (f >= kFitLoHz && f <= kFitHiHz)
                    points.push_back (i);
            }
            const int m = (int) points.size();
            A.assign ((size_t) m * kNumEqBands, 0.0);
            for (int j = 0; j < kNumEqBands; ++j)
            {
                std::array<float, kNumEqBands> g {};
                g[(size_t) j] = 6.0f;
                for (int r = 0; r < m; ++r)
                    A[(size_t) r * kNumEqBands + (size_t) j] = eqResponseDb (g, VocalAnalyzer::bandCentreHz (points[(size_t) r])) / 6.0;
            }
            // M = (A^T A + lambda I)^-1 A^T
            constexpr int n = kNumEqBands;
            std::vector<double> N ((size_t) n * n), inv ((size_t) n * n, 0.0);
            for (int a = 0; a < n; ++a)
                for (int b = 0; b < n; ++b)
                {
                    double s = 0.0;
                    for (int r = 0; r < m; ++r)
                        s += A[(size_t) r * n + (size_t) a] * A[(size_t) r * n + (size_t) b];
                    N[(size_t) a * n + (size_t) b] = s + (a == b ? 0.1 : 0.0);
                }
            // smoothness penalty: mu * sum (g[k+1] - g[k])^2  ->  mu * D^T D
            constexpr double mu = 1.5;
            for (int k = 0; k + 1 < n; ++k)
            {
                N[(size_t) k * n + (size_t) k] += mu;
                N[(size_t) (k + 1) * n + (size_t) (k + 1)] += mu;
                N[(size_t) k * n + (size_t) (k + 1)] -= mu;
                N[(size_t) (k + 1) * n + (size_t) k] -= mu;
            }
            for (int i = 0; i < n; ++i)
                inv[(size_t) i * n + (size_t) i] = 1.0;
            for (int c = 0; c < n; ++c) // Gauss-Jordan (matrix is SPD, no pivoting needed)
            {
                const double p = N[(size_t) c * n + (size_t) c];
                for (int k = 0; k < n; ++k)
                {
                    N[(size_t) c * n + (size_t) k] /= p;
                    inv[(size_t) c * n + (size_t) k] /= p;
                }
                for (int r = 0; r < n; ++r)
                    if (r != c)
                    {
                        const double f = N[(size_t) r * n + (size_t) c];
                        for (int k = 0; k < n; ++k)
                        {
                            N[(size_t) r * n + (size_t) k] -= f * N[(size_t) c * n + (size_t) k];
                            inv[(size_t) r * n + (size_t) k] -= f * inv[(size_t) c * n + (size_t) k];
                        }
                    }
            }
            M.assign ((size_t) n * (size_t) m, 0.0);
            for (int a = 0; a < n; ++a)
                for (int r = 0; r < m; ++r)
                {
                    double s = 0.0;
                    for (int b = 0; b < n; ++b)
                        s += inv[(size_t) a * n + (size_t) b] * A[(size_t) r * n + (size_t) b];
                    M[(size_t) a * (size_t) m + (size_t) r] = s;
                }
        }

        std::array<float, kNumEqBands> fit (const std::vector<float>& targetBands) const
        {
            // Penalised least squares (accurate but smooth), then gain limits.
            std::array<float, kNumEqBands> g {};
            const int m = (int) points.size();
            for (int a = 0; a < kNumEqBands; ++a)
            {
                double s = 0.0;
                for (int r = 0; r < m; ++r)
                    s += M[(size_t) a * (size_t) m + (size_t) r] * targetBands[(size_t) points[(size_t) r]];
                g[(size_t) a] = juce::jlimit (-12.0f, 12.0f, (float) s);
            }
            return g;
        }

    private:
        std::vector<int> points;
        std::vector<double> A, M;
    };

    const EqFitter& fitter()
    {
        static const EqFitter f;
        return f;
    }

    juce::String describeEq (const std::array<float, kNumEqBands>& g)
    {
        struct Region { const char* name; float lo, hi; };
        const Region regions[] = { { "low end", 80, 250 }, { "low-mids", 250, 800 }, { "mids", 800, 3000 },
                                   { "presence", 3000, 6000 }, { "air", 6000, 14000 } };
        juce::StringArray out;
        for (auto& r : regions)
        {
            float sum = 0.0f;
            int count = 0;
            for (float f = r.lo; f <= r.hi; f *= 1.1f, ++count)
                sum += eqResponseDb (g, f);
            const float avg = sum / (float) juce::jmax (1, count);
            if (std::abs (avg) >= 1.0f)
                out.add ((avg > 0 ? "+" : "") + juce::String (avg, 1) + " dB " + r.name);
        }
        return out.isEmpty() ? juce::String ("tone already close") : out.joinIntoString (", ");
    }

    float score (const VocalProfile& out, const VocalProfile& ref)
    {
        float s = toneDistanceDb (out, ref);
        s += 0.3f * std::abs (out.levelRangeDb - ref.levelRangeDb);
        s += 0.2f * juce::jmax (0.0f, out.sibilanceDb - ref.sibilanceDb);
        s += 0.15f * std::abs (out.tailDb - ref.tailDb);
        if (out.decayMs > 0.0f && ref.decayMs > 0.0f)
            s += 0.004f * std::abs (out.decayMs - ref.decayMs);
        return s;
    }
}

//==============================================================================
float eqResponseDb (const std::array<float, kNumEqBands>& gainsDb, float freqHz, double fs)
{
    const double w = juce::MathConstants<double>::twoPi * freqHz / fs;
    const std::complex<double> z1 = std::polar (1.0, -w), z2 = std::polar (1.0, -2.0 * w);
    double totalDb = 0.0;
    for (int b = 0; b < kNumEqBands; ++b)
    {
        const double g = gainsDb[(size_t) b];
        if (std::abs (g) < 1.0e-4)
            continue;
        const double f0 = std::min ((double) eqBandFreq (b), fs * 0.45);
        const double A = std::pow (10.0, g / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * f0 / fs;
        const double alpha = std::sin (w0) / (2.0 * kEqQ);
        const double c = std::cos (w0);
        const auto num = (1.0 + alpha * A) + (-2.0 * c) * z1 + (1.0 - alpha * A) * z2;
        const auto den = (1.0 + alpha / A) + (-2.0 * c) * z1 + (1.0 - alpha / A) * z2;
        totalDb += 20.0 * std::log10 (std::abs (num / den));
    }
    return (float) totalDb;
}

float toneDistanceDb (const VocalProfile& a, const VocalProfile& b)
{
    if (a.bandDb.size() != b.bandDb.size() || a.bandDb.empty())
        return 0.0f;
    double sum = 0.0;
    int n = 0;
    for (int i = 0; i < (int) a.bandDb.size(); ++i)
    {
        const float f = VocalAnalyzer::bandCentreHz (i);
        if (f < 100.0f || f > 12000.0f)
            continue;
        const double d = a.bandDb[(size_t) i] - b.bandDb[(size_t) i];
        sum += d * d;
        ++n;
    }
    return (float) std::sqrt (sum / n);
}

void renderChain (juce::AudioBuffer<float>& buf, double sr, const ChainSettings& s)
{
    VocalChain chain;
    const int block = 512;
    chain.prepare (sr, block, buf.getNumChannels());
    chain.setSettings (s);
    for (int start = 0; start < buf.getNumSamples(); start += block)
    {
        const int n = std::min (block, buf.getNumSamples() - start);
        juce::AudioBuffer<float> view (buf.getArrayOfWritePointers(), buf.getNumChannels(), start, n);
        chain.process (view);
    }
}

//==============================================================================
MatchResult matchVocals (const VocalProfile& mine, const VocalProfile& ref,
                         const juce::AudioBuffer<float>* mineAudio, double mineSr,
                         int refineIterations, std::function<bool()> shouldAbort)
{
    MatchResult res;
    auto& s = res.settings;

    // ---------------- 1. one-shot estimate from the two profiles
    std::vector<float> eqTarget (VocalAnalyzer::numBands);
    for (int b = 0; b < VocalAnalyzer::numBands; ++b)
        eqTarget[(size_t) b] = ref.bandDb[(size_t) b] - mine.bandDb[(size_t) b];
    eqTarget = smoothBands (eqTarget);
    auto clampTarget = [] (std::vector<float>& t)
    {
        for (int b = 0; b < (int) t.size(); ++b)
            t[(size_t) b] = juce::jlimit (-12.0f, maxBoostAt (VocalAnalyzer::bandCentreHz (b)), t[(size_t) b]);
    };
    clampTarget (eqTarget);
    res.targetDb = eqTarget;
    s.eqGainDb = fitter().fit (eqTarget);

    auto hfEqGain = [&s]
    {
        float sum = 0.0f;
        int count = 0;
        for (float f = 5000.0f; f <= 11000.0f; f *= 1.12f, ++count)
            sum += eqResponseDb (s.eqGainDb, f);
        return sum / (float) count;
    };

    // De-esser: tame sibilants that stick out more than the reference's
    const float sibExcess = mine.sibilanceDb - ref.sibilanceDb;
    {
        const float hfEq = hfEqGain();
        const float p50 = mine.hfP50Db + hfEq, p95 = mine.hfP95Db + hfEq;
        s.deThrDb = juce::jlimit (-80.0f, -3.0f, p50 + 0.5f * (p95 - p50));
        if (sibExcess > 1.0f)
        {
            const float span = juce::jmax (0.5f, p95 - s.deThrDb);
            s.deRatio = sibExcess >= span * 0.95f ? 20.0f : juce::jlimit (1.0f, 20.0f, 1.0f / (1.0f - sibExcess / span));
        }
        else
            s.deRatio = 1.0f;
    }

    // Compressor: shrink my loudness range to the reference's
    s.compThrDb = juce::jlimit (-60.0f, -6.0f, mine.p10LevelDb);
    s.compAttackMs = 5.0f;
    s.compReleaseMs = 80.0f;
    if (mine.levelRangeDb > ref.levelRangeDb + 1.0f && ref.levelRangeDb > 0.5f)
        s.compRatio = juce::jlimit (1.0f, 8.0f, mine.levelRangeDb / ref.levelRangeDb);
    else
        s.compRatio = 1.0f;
    auto updateMakeup = [&s, &mine]
    {
        s.compMakeupDb = juce::jlimit (0.0f, 24.0f, (mine.medianLevelDb - s.compThrDb) * (1.0f - 1.0f / s.compRatio));
    };
    updateMakeup();

    // Reverb: add ambience if the reference's phrase endings ring out longer / louder
    s.revDamping = 0.5f;
    s.revSize = 0.5f;
    s.revWet = 0.0f;
    const bool wantReverb = ref.decayMs > 0.0f && (mine.decayMs < 0.0f || ref.tailDb > mine.tailDb + 3.0f);
    if (wantReverb)
    {
        s.revSize = juce::jlimit (0.3f, 0.95f, 0.3f + (ref.decayMs - 100.0f) / 900.0f * 0.6f);
        s.revWet = juce::jlimit (0.02f, 0.8f, std::pow (10.0f, (juce::jlimit (-40.0f, 0.0f, ref.tailDb) - 6.0f) / 20.0f));
    }

    // ---------------- 2. closed-loop refinement on my actual audio
    if (mineAudio != nullptr && mineAudio->getNumSamples() > 0 && refineIterations > 0)
    {
        ChainSettings best = s;
        float bestScore = 1.0e9f;
        VocalProfile bestProfile;
        std::vector<float> curTarget = eqTarget;

        for (int iter = 0; iter <= refineIterations; ++iter)
        {
            if (shouldAbort && shouldAbort())
                break;

            juce::AudioBuffer<float> work (*mineAudio);
            renderChain (work, mineSr, s);
            const auto out = VocalAnalyzer::analyseBuffer (work, mineSr);
            if (! out.valid)
                break;

            // Output gain: same median loudness as my dry vocal, but keep peaks below -1 dBFS
            {
                const float peakDb = juce::Decibels::gainToDecibels (work.getMagnitude (0, work.getNumSamples()), -100.0f);
                float gain = mine.medianLevelDb - out.medianLevelDb;
                gain = juce::jmin (gain, -1.0f - peakDb);
                s.outputDb = juce::jlimit (-24.0f, 24.0f, s.outputDb + gain);
            }
            const float sc = score (out, ref);
            if (sc < bestScore)
            {
                bestScore = sc;
                best = s;
                bestProfile = out;
            }
            if (iter == refineIterations)
                break;

            // EQ: push the remaining tonal error back into the target and refit
            std::vector<float> err (VocalAnalyzer::numBands);
            for (int b = 0; b < VocalAnalyzer::numBands; ++b)
                err[(size_t) b] = ref.bandDb[(size_t) b] - out.bandDb[(size_t) b];
            err = smoothBands (err);
            for (int b = 0; b < VocalAnalyzer::numBands; ++b)
                curTarget[(size_t) b] += 0.8f * err[(size_t) b];
            clampTarget (curTarget);
            s.eqGainDb = fitter().fit (curTarget);

            // Compressor: ratio follows the remaining range error
            if (ref.levelRangeDb > 0.5f && out.levelRangeDb > 0.5f)
            {
                const float r = std::pow (out.levelRangeDb / ref.levelRangeDb, 0.8f);
                s.compRatio = juce::jlimit (1.0f, 10.0f, s.compRatio * r);
                updateMakeup();
            }

            // De-esser: ratio follows the remaining sibilance error (only ever reduces sibilance)
            const float sibErr = out.sibilanceDb - ref.sibilanceDb;
            if (sibErr > 0.5f)
                s.deRatio = juce::jlimit (1.0f, 20.0f, s.deRatio * std::pow (10.0f, sibErr / 20.0f) + 0.5f);
            else if (sibErr < -0.5f && s.deRatio > 1.0f)
                s.deRatio = juce::jlimit (1.0f, 20.0f, 1.0f + (s.deRatio - 1.0f) * std::pow (10.0f, sibErr / 10.0f));

            // Reverb: wet follows the tail level, size follows the decay time
            if (wantReverb)
            {
                const float tailErr = juce::jlimit (-12.0f, 12.0f, ref.tailDb - out.tailDb);
                s.revWet = juce::jlimit (0.0f, 1.0f, s.revWet * std::pow (10.0f, 0.8f * tailErr / 20.0f));
                if (out.decayMs > 0.0f)
                    s.revSize = juce::jlimit (0.2f, 0.97f, s.revSize + 0.25f * (ref.decayMs - out.decayMs) / 1000.0f);
            }
        }
        s = best;
        res.predicted = bestProfile;
        res.score = bestScore;
    }

    // ---------------- 3. explanation
    juce::StringArray lines;
    lines.add ("EQ: " + describeEq (s.eqGainDb));
    lines.add (s.deRatio > 1.05f ? "De-esser: \"s\" sounds " + juce::String (sibExcess, 1) + " dB more prominent than the reference -> "
                                       + juce::String (s.deRatio, 1) + ":1 above " + juce::String (s.deThrDb, 1) + " dB"
                                 : juce::String ("De-esser: not needed"));
    lines.add (s.compRatio > 1.05f ? "Compressor: level range " + juce::String (mine.levelRangeDb, 1) + " dB vs reference "
                                         + juce::String (ref.levelRangeDb, 1) + " dB -> " + juce::String (s.compRatio, 1) + ":1 at "
                                         + juce::String (s.compThrDb, 1) + " dB, +" + juce::String (s.compMakeupDb, 1) + " dB makeup"
                                   : juce::String ("Compressor: not needed (reference is not more compressed)"));
    if (s.revWet > 0.005f)
        lines.add ("Reverb: reference rings out ~" + juce::String ((int) ref.decayMs) + " ms -> size " + juce::String (s.revSize, 2)
                   + ", mix " + juce::String ((int) std::round (s.revWet * 100.0f)) + "%");
    else
        lines.add (ref.decayMs < 0.0f ? "Reverb: couldn't measure the reference's ambience (needs pauses between phrases)"
                                      : "Reverb: not needed (reference is not wetter)");
    if (std::abs (s.outputDb) >= 0.5f)
        lines.add ("Output: " + juce::String (s.outputDb, 1) + " dB to keep your level (peaks under -1 dBFS)");
    if (res.predicted.valid)
        lines.add ("Predicted: tone within " + juce::String (toneDistanceDb (res.predicted, ref), 1) + " dB (was "
                   + juce::String (toneDistanceDb (mine, ref), 1) + "), range " + juce::String (res.predicted.levelRangeDb, 1)
                   + " dB (ref " + juce::String (ref.levelRangeDb, 1) + ")");

    s.amount = 1.0f;
    res.summary = lines.joinIntoString ("\n");
    return res;
}
