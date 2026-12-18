#pragma once

#include <juce_dsp/juce_dsp.h>
#include <vector>

// Summary of how a vocal sounds: tonal balance, dynamics, sibilance, ambience.
struct VocalProfile
{
    bool valid = false;
    double seconds = 0.0;

    std::vector<float> bandDb;   // tonal balance per 1/6-octave band, normalised to 0 dB (200 Hz-4 kHz)

    float levelRangeDb = 0.0f;   // 90th - 10th percentile of active 50 ms levels
    float medianLevelDb = -100.0f;
    float p10LevelDb = -100.0f;

    float sibilanceDb = 0.0f;    // how far sibilant frames stick out (95th - 50th pct of HF/total ratio)
    float hfP50Db = -100.0f;     // absolute level of the >5 kHz band (median / 95th pct of active frames)
    float hfP95Db = -100.0f;

    float decayMs = -1.0f;       // median time to fall 15 dB after phrase ends (-1 = unknown)
    float tailDb = -60.0f;       // median level 150-400 ms after phrase ends, relative to the phrase peak

    juce::String toString() const;
    static VocalProfile fromString (const juce::String&);
};

// Streaming analyser: push mono audio in any block size, then call finalise().
class VocalAnalyzer
{
public:
    explicit VocalAnalyzer (double sampleRate);

    void reset();
    void push (const float* mono, int numSamples);
    VocalProfile finalise() const;
    double secondsAnalysed() const { return (double) totalSamples / sampleRate; }

    static VocalProfile analyseBuffer (const juce::AudioBuffer<float>& buffer, double sampleRate);

    // Fixed analysis band layout shared by every profile.
    static constexpr int numBands = 55;              // 31.25 Hz * 2^(k/6), k = 0..54 -> 16 kHz
    static float bandCentreHz (int band);

private:
    void processFrame();
    void pushShortBlock (const float* x, int n);

    double sampleRate;
    int fftOrder, fftSize, hopSize;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> window, pending, fftData;
    std::vector<std::pair<int, int>> bandBins;
    int hfLoBin = 0, hfHiBin = 0;
    double powerScale = 1.0;

    std::vector<float> frameBands;      // numBands per frame (linear mean power)
    std::vector<float> frameLevelDb, frameHfDb;

    int shortBlockLen = 480;
    double shortAcc = 0.0;
    int shortFill = 0;
    std::vector<float> shortPower;      // 10 ms mean-square blocks

    long long totalSamples = 0;
};
