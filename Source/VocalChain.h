#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>

static constexpr int kNumEqBands = 18;          // half-octave peaking bands, 40 Hz .. 14.5 kHz
static constexpr float kEqQ = 2.0f;

inline float eqBandFreq (int band) { return 40.0f * std::pow (2.0f, (float) band * 0.5f); }

// Everything the vocal chain needs. Produced by the matcher, edited by the user.
struct ChainSettings
{
    float amount = 1.0f;                 // 0..1, scales the whole match

    bool eqOn = true;
    std::array<float, kNumEqBands> eqGainDb {};

    bool deOn = true;
    float deThrDb = -40.0f, deRatio = 1.0f;

    bool compOn = true;
    float compThrDb = -20.0f, compRatio = 1.0f, compAttackMs = 5.0f, compReleaseMs = 80.0f, compMakeupDb = 0.0f;

    bool revOn = true;
    float revSize = 0.5f, revDamping = 0.5f, revWet = 0.0f;

    float outputDb = 0.0f;
};

// Feed-forward RMS compressor with a soft knee; stereo-linked.
class SimpleCompressor
{
public:
    void prepare (double sampleRate);
    void reset() { envPower = 0.0f; }
    void setParams (float thresholdDb, float ratio, float attackMs, float releaseMs, float kneeDb = 6.0f);
    float gainForPower (float detectorPower); // returns linear gain, advances the envelope one sample
    float lastGainReductionDb() const { return lastGrDb; }

private:
    double sr = 44100.0;
    float envPower = 0.0f, attackCoef = 0.0f, releaseCoef = 0.0f;
    float thr = -20.0f, ratio = 1.0f, knee = 6.0f, lastGrDb = 0.0f;
};

// EQ -> de-esser -> compressor -> reverb -> output gain.
class VocalChain
{
public:
    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();
    void setSettings (const ChainSettings& s);   // call from the audio thread before process()
    void process (juce::AudioBuffer<float>& buffer);

    float getCompGainReductionDb() const { return compGr; }
    float getDeEssGainReductionDb() const { return deGr; }

private:
    double sampleRate = 44100.0;
    int channels = 2;
    ChainSettings current;
    bool firstSettings = true;

    std::array<juce::dsp::IIR::Coefficients<float>::Ptr, kNumEqBands> eqCoefs;
    std::array<std::array<juce::dsp::IIR::Filter<float>, kNumEqBands>, 2> eqFilters;
    std::array<float, kNumEqBands> appliedEqDb {};

    juce::dsp::LinkwitzRileyFilter<float> deCrossover;
    SimpleCompressor deComp, comp;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> wetBuffer;
    juce::SmoothedValue<float> outGain, makeupGain, wetGain;

    float compGr = 0.0f, deGr = 0.0f;
};
