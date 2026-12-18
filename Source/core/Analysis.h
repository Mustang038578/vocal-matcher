// Audio analysis — port of prototype/js/analysis.js (same measurements, same numbers).
#pragma once
#include <array>
#include <vector>

namespace vm
{
struct AudioData
{
    double sampleRate = 44100.0;
    std::vector<std::vector<float>> channels; // 1 or 2 channels
    size_t length() const { return channels.empty() ? 0 : channels[0].size(); }
};

struct KeyEstimate
{
    int key = -1;          // 0 = C .. 11 = B, -1 = none
    int scale = 0;         // 0 = major, 1 = minor
    double confidence = 0;
    bool reliable = false;
};

struct Features
{
    bool valid = false;
    double sampleRate = 44100, duration = 0, analysedSeconds = 0;
    double peakDb = -200, rmsDb = -200, crestDb = 0, lufs = -200, dynamicsDb = 0;
    bool lufsFinite = false;
    double centroidHz = 0, sibilanceDb = -60, sibilancePeakDb = -60;
    double balanceLowDb = 0, balanceMidDb = 0, balanceHighDb = 0;
    std::array<double, 24> bandFreqs {}, bandsDb {}, shapeDb {};
    std::array<double, 56> displayDb {};
    double rt60Estimate = -1;   // -1 = no estimate
    int ambienceSamples = 0;
    // pitch
    bool hasPitch = false;
    double medianHz = 0, lowHz = 0, highHz = 0, voicedRatio = 0;
    int voicedFrames = 0;
    std::array<double, 12> pcHist {};
    KeyEstimate key;
};

constexpr double kMaxAnalysisSeconds = 60.0;
std::array<double, 24> analysisBandFreqs();
Features analyze (const AudioData& input, bool withPitch = true);
double integratedLufs (const std::vector<const float*>& channels, size_t n, double fs);
KeyEstimate estimateKey (const std::array<double, 12>& pcHist);
} // namespace vm
