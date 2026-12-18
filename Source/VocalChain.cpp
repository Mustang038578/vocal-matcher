#include "VocalChain.h"
#include <cmath>

//==============================================================================
void SimpleCompressor::prepare (double sampleRate)
{
    sr = sampleRate;
    setParams (thr, ratio, 5.0f, 80.0f, knee);
    reset();
}

void SimpleCompressor::setParams (float thresholdDb, float r, float attackMs, float releaseMs, float kneeDb)
{
    thr = thresholdDb;
    ratio = juce::jmax (1.0f, r);
    knee = juce::jmax (0.0f, kneeDb);
    attackCoef = (float) std::exp (-1.0 / (juce::jmax (0.05f, attackMs) * 0.001 * sr));
    releaseCoef = (float) std::exp (-1.0 / (juce::jmax (1.0f, releaseMs) * 0.001 * sr));
}

float SimpleCompressor::gainForPower (float p)
{
    const float coef = p > envPower ? attackCoef : releaseCoef;
    envPower = coef * envPower + (1.0f - coef) * p;

    if (ratio <= 1.0001f)
    {
        lastGrDb = 0.0f;
        return 1.0f;
    }

    const float levelDb = 10.0f * std::log10 (envPower + 1.0e-12f);
    const float over = levelDb - thr;
    float grDb = 0.0f;
    const float slope = 1.0f - 1.0f / ratio;
    if (2.0f * over > knee)
        grDb = over * slope;
    else if (2.0f * std::abs (over) <= knee && knee > 0.0f)
        grDb = slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
    lastGrDb = grDb;
    return std::pow (10.0f, -grDb / 20.0f);
}

//==============================================================================
void VocalChain::prepare (double sr, int maxBlockSize, int numChannels)
{
    sampleRate = sr;
    channels = juce::jlimit (1, 2, numChannels);

    for (int b = 0; b < kNumEqBands; ++b)
    {
        eqCoefs[(size_t) b] = new juce::dsp::IIR::Coefficients<float> (1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
        for (auto& ch : eqFilters)
            ch[(size_t) b] = juce::dsp::IIR::Filter<float> (eqCoefs[(size_t) b]);
    }
    appliedEqDb.fill (1000.0f); // force a coefficient update

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlockSize, (juce::uint32) channels };
    deCrossover.prepare (spec);
    deCrossover.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
    deCrossover.setCutoffFrequency (juce::jmin (5000.0f, (float) sr * 0.4f));

    deComp.prepare (sr);
    comp.prepare (sr);
    reverb.prepare (spec);
    wetBuffer.setSize (channels, maxBlockSize);

    for (auto* s : { &outGain, &makeupGain, &wetGain })
        s->reset (sr, 0.05);

    firstSettings = true;
    reset();
}

void VocalChain::reset()
{
    for (auto& ch : eqFilters)
        for (auto& f : ch)
            f.reset();
    deCrossover.reset();
    deComp.reset();
    comp.reset();
    reverb.reset();
}

void VocalChain::setSettings (const ChainSettings& s)
{
    current = s;
    const float amt = juce::jlimit (0.0f, 1.0f, s.amount);

    for (int b = 0; b < kNumEqBands; ++b)
    {
        const float g = s.eqOn ? s.eqGainDb[(size_t) b] * amt : 0.0f;
        if (std::abs (g - appliedEqDb[(size_t) b]) > 0.01f)
        {
            appliedEqDb[(size_t) b] = g;
            const float f = juce::jmin (eqBandFreq (b), (float) sampleRate * 0.45f);
            *eqCoefs[(size_t) b] = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter (
                sampleRate, f, kEqQ, juce::Decibels::decibelsToGain (g));
        }
    }

    deComp.setParams (s.deThrDb, 1.0f + (s.deRatio - 1.0f) * amt, 1.0f, 60.0f, 4.0f);
    comp.setParams (s.compThrDb, 1.0f + (s.compRatio - 1.0f) * amt, s.compAttackMs, s.compReleaseMs, 6.0f);

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = juce::jlimit (0.0f, 1.0f, s.revSize);
    rp.damping = juce::jlimit (0.0f, 1.0f, s.revDamping);
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    reverb.setParameters (rp);

    const float makeup = s.compOn ? juce::Decibels::decibelsToGain (s.compMakeupDb * amt) : 1.0f;
    const float wet = s.revOn ? s.revWet * amt : 0.0f;
    const float out = juce::Decibels::decibelsToGain (s.outputDb);
    if (firstSettings)
    {
        makeupGain.setCurrentAndTargetValue (makeup);
        wetGain.setCurrentAndTargetValue (wet);
        outGain.setCurrentAndTargetValue (out);
        firstSettings = false;
    }
    else
    {
        makeupGain.setTargetValue (makeup);
        wetGain.setTargetValue (wet);
        outGain.setTargetValue (out);
    }
}

void VocalChain::process (juce::AudioBuffer<float>& buffer)
{
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (channels, buffer.getNumChannels());
    if (n == 0 || nch == 0)
        return;

    // ---- matched EQ
    if (current.eqOn)
        for (int c = 0; c < nch; ++c)
        {
            auto* d = buffer.getWritePointer (c);
            for (int b = 0; b < kNumEqBands; ++b)
            {
                if (std::abs (appliedEqDb[(size_t) b]) < 0.01f)
                    continue;
                auto& f = eqFilters[(size_t) c][(size_t) b];
                for (int i = 0; i < n; ++i)
                    d[i] = f.processSample (d[i]);
            }
        }

    // ---- de-esser: compress only the band above 5 kHz
    float maxDe = 0.0f;
    if (current.deOn && current.deRatio > 1.001f && current.amount > 0.0f)
    {
        for (int i = 0; i < n; ++i)
        {
            float lows[2] {}, highs[2] {};
            float detect = 0.0f;
            for (int c = 0; c < nch; ++c)
            {
                deCrossover.processSample (c, buffer.getSample (c, i), lows[c], highs[c]);
                detect = juce::jmax (detect, highs[c] * highs[c]);
            }
            const float g = deComp.gainForPower (detect);
            maxDe = juce::jmax (maxDe, deComp.lastGainReductionDb());
            for (int c = 0; c < nch; ++c)
                buffer.setSample (c, i, lows[c] + highs[c] * g);
        }
    }
    deGr = maxDe;

    // ---- compressor
    float maxGr = 0.0f;
    if (current.compOn)
    {
        for (int i = 0; i < n; ++i)
        {
            float detect = 0.0f;
            for (int c = 0; c < nch; ++c)
            {
                const float x = buffer.getSample (c, i);
                detect = juce::jmax (detect, x * x);
            }
            const float g = comp.gainForPower (detect) * makeupGain.getNextValue();
            maxGr = juce::jmax (maxGr, comp.lastGainReductionDb());
            for (int c = 0; c < nch; ++c)
                buffer.setSample (c, i, buffer.getSample (c, i) * g);
        }
    }
    compGr = maxGr;

    // ---- reverb (parallel send, mixed back in)
    if (current.revOn && (wetGain.getTargetValue() > 0.0f || wetGain.isSmoothing()))
    {
        wetBuffer.setSize (nch, n, false, false, true);
        for (int c = 0; c < nch; ++c)
            wetBuffer.copyFrom (c, 0, buffer, c, 0, n);
        juce::dsp::AudioBlock<float> block (wetBuffer);
        reverb.process (juce::dsp::ProcessContextReplacing<float> (block));
        for (int i = 0; i < n; ++i)
        {
            const float w = wetGain.getNextValue();
            for (int c = 0; c < nch; ++c)
                buffer.addSample (c, i, wetBuffer.getSample (c, i) * w);
        }
    }

    // ---- output
    for (int i = 0; i < n; ++i)
    {
        const float g = outGain.getNextValue();
        for (int c = 0; c < nch; ++c)
            buffer.setSample (c, i, buffer.getSample (c, i) * g);
    }
}
