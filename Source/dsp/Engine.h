// The Vocal Matcher processing chain (real-time and offline).
// Order: Auto-Tune/Shifter (PitchEngine) -> EQ -> De-ess -> Comp -> Sat -> 8-bit -> Doubler ->
//        Chorus -> Delay -> Reverb -> Width -> Output -> safety limiter (5 ms look-ahead).
// Every module from EQ on is a sample-by-sample port of prototype/js/dsp.js; with static
// parameters the output equals the JS render (delayed by the reported latency).
#pragma once
#include "DspCore.h"
#include "PitchEngine.h"
#include "../generated/ParamTable.h"
#include <atomic>

namespace vm
{
struct Meters
{
    std::atomic<float> inPeakDb { -100.0f }, outPeakDb { -100.0f };
    std::atomic<float> compGrDb { 0.0f }, deessGrDb { 0.0f }, limiterGrDb { 0.0f };
};

class Engine
{
public:
    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    int getLatencySamples() const { return pitch.getLatencySamples() + limLa; }

    /** Process in place. ch[0] (and ch[1] if numCh == 2) hold the input and receive the output.
        params: kNumParams values in table units (choices = index, bools = 0/1).
        hostTempo > 0 overrides global.tempo for the tempo-synced delay. */
    void process (float* const* ch, int numCh, int n, const float* params, double hostTempo = 0.0);

    /** Jump all smoothed parameters to these values (no ramps), e.g. before an offline render. */
    void snapParams (const float* params);

    Meters meters;
    PitchEngine pitch;

private:
    void updateCoefs();
    void alignPhases();
    void processChunk (float* const* ch, int numCh, int start, int n, double tempo);

    double fs = 44100.0;
    int maxBlock = 512;
    std::vector<double> mono, bypassDryL, bypassDryR;

    float target[kNumParams] {};
    double sm[kNumParams] {};       // smoothed values (floats ramp, others jump)
    double used[kNumParams] {};     // values the coefficients were last computed from
    bool snapped = false;
    double smoothCoef = 0.1;

    // module on/off crossfades (0..1)
    enum Mod { mEq, mDeess, mComp, mSat, mBit, mDouble, mChorus, mDelay, mReverb, kNumMods };
    double modMix[kNumMods] {};
    double modStep = 0.001;
    double bypassMix = 0.0;          // 1 = fully bypassed

    // EQ
    Biquad eqHp, eqLs, eqPk, eqHs, eqLp;
    bool eqHpOn = false, eqLpOn = false;
    // De-esser
    Biquad dsSc, dsHp;
    double dsEnv = 0, dsFull = 0, dsG = 1, dsAtk = 0, dsRel = 0, dsSlow = 0;
    // Compressor
    double cLvl = 0, cGr = 0, cDet = 0;
    // Saturator
    Biquad satDc, satLs, satHs;
    // Bitcrusher
    Biquad bitLp;
    double bitHeld = 0;
    int64_t bitCounter = 0;
    // Doubler / chorus / delay / reverb
    Ring dblRing, choL, choR, dlyL, dlyR, preL, preR;
    double dblPhA = 0, dblPhB = 1.7, choPh = 0;
    Biquad dlyLpL, dlyLpR;
    struct Comb { std::vector<double> buf; int i = 0; double fb = 0, lp = 0; };
    struct Ap { std::vector<double> buf; int i = 0; };
    struct RevCh { Comb combs[8]; Ap aps[4]; } revL, revR;
    double revDamp = 0;
    // Limiter (stereo-linked, look-ahead)
    int limLa = 220;
    Ring limDL, limDR;
    std::vector<double> needRing;
    std::vector<int64_t> dq;
    int dqHead = 0, dqTail = 0;
    int64_t limIdx = 0;
    double limG = 1, limRel = 0;
    // Latency-matched dry path for global bypass
    Ring dryL, dryR;

    float pkIn = 0, pkOut = 0, grMaxComp = 0, grMaxDs = 0, grMaxLim = 0;
};

/** Absolute pitch-class mask (bit n = pitch class n) for key index + scale index (scales.js absoluteMask). */
int absoluteScaleMask (int key, int scale, int customMask);

/** Delay divisions in beats, index = delay.division choice. */
inline constexpr double kDivBeats[6] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0 };
} // namespace vm
