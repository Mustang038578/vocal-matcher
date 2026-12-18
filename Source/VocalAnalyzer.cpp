#include "VocalAnalyzer.h"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace
{
    float percentile (std::vector<float> v, float p)
    {
        if (v.empty())
            return 0.0f;
        const auto idx = (size_t) juce::jlimit (0.0f, (float) (v.size() - 1), p * (float) (v.size() - 1));
        std::nth_element (v.begin(), v.begin() + (long) idx, v.end());
        return v[idx];
    }

    float toDb (double power) { return (float) (10.0 * std::log10 (power + 1.0e-12)); }
}

//==============================================================================
float VocalAnalyzer::bandCentreHz (int band) { return 31.25f * std::pow (2.0f, (float) band / 6.0f); }

VocalAnalyzer::VocalAnalyzer (double sr) : sampleRate (sr)
{
    fftOrder = sampleRate > 60000.0 ? 13 : 12;
    fftSize = 1 << fftOrder;
    hopSize = fftSize / 2;
    fft = std::make_unique<juce::dsp::FFT> (fftOrder);

    window.resize ((size_t) fftSize);
    double sumW2 = 0.0;
    for (int i = 0; i < fftSize; ++i)
    {
        window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) fftSize);
        sumW2 += (double) window[(size_t) i] * window[(size_t) i];
    }
    // Mean-square of the frame = 2 * sum(|X_k|^2) / (N * sum(w^2)) over positive bins.
    powerScale = 2.0 / ((double) fftSize * sumW2);
    fftData.resize ((size_t) fftSize * 2);

    const double binHz = sampleRate / fftSize;
    const int maxBin = fftSize / 2 - 1;
    for (int b = 0; b < numBands; ++b)
    {
        const double fc = bandCentreHz (b);
        int lo = (int) std::ceil (fc * std::pow (2.0, -1.0 / 12.0) / binHz);
        int hi = (int) std::floor (fc * std::pow (2.0, 1.0 / 12.0) / binHz);
        lo = juce::jlimit (1, maxBin, lo);
        hi = juce::jlimit (1, maxBin, hi);
        if (hi < lo)
            lo = hi = juce::jlimit (1, maxBin, (int) std::lround (fc / binHz));
        bandBins.emplace_back (lo, hi);
    }
    hfLoBin = juce::jlimit (1, maxBin, (int) std::lround (5000.0 / binHz));
    hfHiBin = juce::jlimit (1, maxBin, (int) std::lround (std::min (12000.0, sampleRate * 0.45) / binHz));

    shortBlockLen = juce::jmax (1, (int) std::lround (sampleRate * 0.01));
    reset();
}

void VocalAnalyzer::reset()
{
    pending.clear();
    frameBands.clear();
    frameLevelDb.clear();
    frameHfDb.clear();
    shortPower.clear();
    shortAcc = 0.0;
    shortFill = 0;
    totalSamples = 0;
}

void VocalAnalyzer::push (const float* mono, int numSamples)
{
    if (numSamples <= 0)
        return;
    totalSamples += numSamples;
    pushShortBlock (mono, numSamples);
    pending.insert (pending.end(), mono, mono + numSamples);
    while ((int) pending.size() >= fftSize)
    {
        processFrame();
        pending.erase (pending.begin(), pending.begin() + hopSize);
    }
}

void VocalAnalyzer::pushShortBlock (const float* x, int n)
{
    for (int i = 0; i < n; ++i)
    {
        shortAcc += (double) x[i] * x[i];
        if (++shortFill == shortBlockLen)
        {
            shortPower.push_back ((float) (shortAcc / shortBlockLen));
            shortAcc = 0.0;
            shortFill = 0;
        }
    }
}

void VocalAnalyzer::processFrame()
{
    std::fill (fftData.begin(), fftData.end(), 0.0f);
    for (int i = 0; i < fftSize; ++i)
        fftData[(size_t) i] = pending[(size_t) i] * window[(size_t) i];
    fft->performFrequencyOnlyForwardTransform (fftData.data(), true);

    const int half = fftSize / 2;
    double total = 0.0, hf = 0.0;
    for (int k = 1; k < half; ++k)
    {
        const double p = (double) fftData[(size_t) k] * fftData[(size_t) k];
        total += p;
        if (k >= hfLoBin && k <= hfHiBin)
            hf += p;
    }
    frameLevelDb.push_back (toDb (total * powerScale));
    frameHfDb.push_back (toDb (hf * powerScale));

    for (auto [lo, hi] : bandBins)
    {
        double sum = 0.0;
        for (int k = lo; k <= hi; ++k)
            sum += (double) fftData[(size_t) k] * fftData[(size_t) k];
        frameBands.push_back ((float) (sum * powerScale / (hi - lo + 1)));
    }
}

VocalProfile VocalAnalyzer::finalise() const
{
    VocalProfile prof;
    prof.seconds = secondsAnalysed();

    const size_t numFrames = frameLevelDb.size();
    if (numFrames < 10)
        return prof;

    // ---- active frames: within 30 dB of the loud parts (skips silence / breaths)
    const float loud = percentile (frameLevelDb, 0.95f);
    const float gate = std::max (loud - 30.0f, -70.0f);
    std::vector<size_t> active;
    for (size_t f = 0; f < numFrames; ++f)
        if (frameLevelDb[f] > gate)
            active.push_back (f);
    if (active.size() < 10)
        return prof;

    // ---- tonal balance
    prof.bandDb.assign (numBands, 0.0f);
    for (int b = 0; b < numBands; ++b)
    {
        double sum = 0.0;
        for (auto f : active)
            sum += frameBands[f * numBands + (size_t) b];
        prof.bandDb[(size_t) b] = toDb (sum / (double) active.size());
    }
    double refSum = 0.0;
    int refCount = 0;
    for (int b = 0; b < numBands; ++b)
        if (bandCentreHz (b) >= 200.0f && bandCentreHz (b) <= 4000.0f)
        {
            refSum += prof.bandDb[(size_t) b];
            ++refCount;
        }
    const auto norm = (float) (refSum / refCount);
    std::vector<float> smoothed (numBands);
    for (int b = 0; b < numBands; ++b)
    {
        const float l = prof.bandDb[(size_t) std::max (0, b - 1)];
        const float c = prof.bandDb[(size_t) b];
        const float r = prof.bandDb[(size_t) std::min (numBands - 1, b + 1)];
        smoothed[(size_t) b] = 0.25f * l + 0.5f * c + 0.25f * r - norm;
    }
    prof.bandDb = smoothed;

    // ---- sibilance
    std::vector<float> hfRatio, hfAbs;
    for (auto f : active)
    {
        hfRatio.push_back (frameHfDb[f] - frameLevelDb[f]);
        hfAbs.push_back (frameHfDb[f]);
    }
    prof.sibilanceDb = percentile (hfRatio, 0.95f) - percentile (hfRatio, 0.5f);
    prof.hfP50Db = percentile (hfAbs, 0.5f);
    prof.hfP95Db = percentile (hfAbs, 0.95f);

    // ---- dynamics on 50 ms windows (5 x 10 ms blocks)
    const size_t nShort = shortPower.size();
    if (nShort >= 10)
    {
        std::vector<float> st;
        for (size_t i = 0; i + 5 <= nShort; ++i)
        {
            double s = 0.0;
            for (size_t j = 0; j < 5; ++j)
                s += shortPower[i + j];
            st.push_back (toDb (s / 5.0));
        }
        const float stGate = std::max (percentile (st, 0.95f) - 30.0f, -70.0f);
        std::vector<float> stActive;
        for (auto v : st)
            if (v > stGate)
                stActive.push_back (v);
        if (stActive.size() >= 10)
        {
            prof.p10LevelDb = percentile (stActive, 0.10f);
            prof.medianLevelDb = percentile (stActive, 0.5f);
            prof.levelRangeDb = percentile (stActive, 0.90f) - prof.p10LevelDb;
        }

        // ---- ambience: how fast the level falls after each phrase ends
        std::vector<float> L (nShort);
        for (size_t i = 0; i < nShort; ++i)
            L[i] = toDb (shortPower[i]);
        const float noiseFloor = percentile (L, 0.05f);
        const float minPeak = prof.medianLevelDb;
        std::vector<float> decays, tails;
        for (size_t i = 20; i + 100 < nShort; ++i)
        {
            if (L[i] < minPeak || L[i] - 15.0f < noiseFloor + 3.0f)
                continue;
            const float localMax = *std::max_element (L.begin() + (long) (i - 20), L.begin() + (long) (i + 101));
            if (L[i] < localMax)
                continue;
            size_t j = i + 1;
            const size_t limit = std::min (nShort, i + 150);
            while (j < limit && L[j] > L[i] - 15.0f)
                ++j;
            decays.push_back ((float) (j - i) * 10.0f);
            double t = 0.0;
            for (size_t k = i + 15; k <= i + 40; ++k)
                t += L[k];
            tails.push_back ((float) (t / 26.0) - L[i]);
            i += 100; // next phrase
        }
        if (decays.size() >= 3)
        {
            prof.decayMs = percentile (decays, 0.5f);
            prof.tailDb = percentile (tails, 0.5f);
        }
    }

    prof.valid = prof.levelRangeDb > 0.0f;
    return prof;
}

VocalProfile VocalAnalyzer::analyseBuffer (const juce::AudioBuffer<float>& buffer, double sr)
{
    VocalAnalyzer an (sr);
    const int n = buffer.getNumSamples();
    const int chans = buffer.getNumChannels();
    std::vector<float> mono ((size_t) std::min (n, 65536));
    for (int start = 0; start < n; start += (int) mono.size())
    {
        const int len = std::min ((int) mono.size(), n - start);
        for (int i = 0; i < len; ++i)
        {
            float s = 0.0f;
            for (int c = 0; c < chans; ++c)
                s += buffer.getSample (c, start + i);
            mono[(size_t) i] = s / (float) juce::jmax (1, chans);
        }
        an.push (mono.data(), len);
    }
    return an.finalise();
}

//==============================================================================
juce::String VocalProfile::toString() const
{
    if (! valid)
        return {};
    juce::StringArray parts;
    parts.add (juce::String (seconds, 2));
    parts.add (juce::String (levelRangeDb, 3));
    parts.add (juce::String (medianLevelDb, 3));
    parts.add (juce::String (p10LevelDb, 3));
    parts.add (juce::String (sibilanceDb, 3));
    parts.add (juce::String (hfP50Db, 3));
    parts.add (juce::String (hfP95Db, 3));
    parts.add (juce::String (decayMs, 1));
    parts.add (juce::String (tailDb, 3));
    for (auto b : bandDb)
        parts.add (juce::String (b, 3));
    return parts.joinIntoString (" ");
}

VocalProfile VocalProfile::fromString (const juce::String& s)
{
    VocalProfile p;
    auto t = juce::StringArray::fromTokens (s, " ", "");
    t.removeEmptyStrings();
    if (t.size() != 9 + VocalAnalyzer::numBands)
        return p;
    p.seconds = t[0].getDoubleValue();
    p.levelRangeDb = t[1].getFloatValue();
    p.medianLevelDb = t[2].getFloatValue();
    p.p10LevelDb = t[3].getFloatValue();
    p.sibilanceDb = t[4].getFloatValue();
    p.hfP50Db = t[5].getFloatValue();
    p.hfP95Db = t[6].getFloatValue();
    p.decayMs = t[7].getFloatValue();
    p.tailDb = t[8].getFloatValue();
    for (int i = 9; i < t.size(); ++i)
        p.bandDb.push_back (t[i].getFloatValue());
    p.valid = true;
    return p;
}
