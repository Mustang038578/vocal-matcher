#pragma once

#include "VocalAnalyzer.h"
#include "VocalChain.h"
#include <functional>

struct MatchResult
{
    ChainSettings settings;
    std::vector<float> targetDb;  // EQ change asked for per analysis band
    juce::String summary;         // plain-language explanation
    VocalProfile predicted;       // profile of my vocal rendered through the chain (if audio was given)
    float score = 0.0f;           // remaining mismatch (lower is better)
};

// Turns "my vocal" + "reference vocal" profiles into chain settings.
// If my vocal's audio is supplied, the match is refined in a closed loop: render through the
// chain, re-measure, correct, repeat. Processors interact (reverb fills gaps, compression changes
// tone...), so the loop gets much closer than a one-shot estimate.
MatchResult matchVocals (const VocalProfile& mine, const VocalProfile& reference,
                         const juce::AudioBuffer<float>* mineAudio = nullptr, double mineSampleRate = 0.0,
                         int refineIterations = 6,
                         std::function<bool()> shouldAbort = {});

// Render a buffer through the chain offline (used by the matcher and the test tool).
void renderChain (juce::AudioBuffer<float>& buffer, double sampleRate, const ChainSettings& settings);

float toneDistanceDb (const VocalProfile& a, const VocalProfile& b);

// Magnitude (dB) of the EQ at a frequency, for display and fitting.
float eqResponseDb (const std::array<float, kNumEqBands>& gainsDb, float freqHz, double sampleRate = 48000.0);
