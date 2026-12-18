#include "Engine.h"

namespace vm
{
namespace
{
constexpr int kChunk = 32;
constexpr int kCombT[8] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
constexpr int kApT[4] = { 556, 441, 341, 225 };
constexpr int kBitDepths[4] = { 4, 8, 12, 16 };
// scale intervals, same order as autotune.scale choices
const int kScaleIntervals[10][13] = {
    { 0, 2, 4, 5, 7, 9, 11, -1 },              // major
    { 0, 2, 3, 5, 7, 8, 10, -1 },              // minor
    { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -1 }, // chromatic
    { 0, 2, 3, 5, 7, 9, 10, -1 },              // dorian
    { 0, 1, 3, 5, 7, 8, 10, -1 },              // phrygian
    { 0, 2, 4, 7, 9, -1 },                     // majorPentatonic
    { 0, 3, 5, 7, 10, -1 },                    // minorPentatonic
    { 0, 3, 5, 6, 7, 10, -1 },                 // blues
    { 0, 1, 4, 5, 7, 8, 11, -1 },              // arabic
    { -1 },                                    // custom (uses the mask)
};

double besselI0 (double x)
{
    double sum = 1, term = 1;
    for (int k = 1; k < 50; ++k)
    {
        term *= (x / (2 * k)) * (x / (2 * k));
        sum += term;
        if (term < 1e-12 * sum) break;
    }
    return sum;
}
} // namespace

/** Absolute pitch-class mask for key index + scale index (port of scales.js absoluteMask). */
int absoluteScaleMask (int key, int scale, int customMask)
{
    int rel = 0;
    if (scale == 9) rel = (customMask & 0xfff) != 0 ? (customMask & 0xfff) : 0xAB5;
    else
        for (int k = 0; k < 13 && kScaleIntervals[clampv (scale, 0, 8)][k] >= 0; ++k) rel |= 1 << kScaleIntervals[clampv (scale, 0, 8)][k];
    int abs = 0;
    for (int i = 0; i < 12; ++i)
        if (rel & (1 << i)) abs |= 1 << ((i + key) % 12);
    return abs;
}

void Engine::prepare (double sampleRate, int maxBlockSize)
{
    fs = sampleRate;
    maxBlock = std::max (1, maxBlockSize);
    mono.assign ((size_t) kChunk, 0.0);
    pitch.prepare (fs);
    smoothCoef = 1 - std::exp (-(double) kChunk / (0.020 * fs));
    modStep = 1.0 / (0.010 * fs);

    dblRing.allocate ((int) (0.12 * fs));
    choL.allocate ((int) (0.04 * fs)); choR.allocate ((int) (0.04 * fs));
    dlyL.allocate ((int) (6.0 * fs) + 2); dlyR.allocate ((int) (6.0 * fs) + 2);
    preL.allocate ((int) (0.16 * fs)); preR.allocate ((int) (0.16 * fs));
    const double scale = fs / 44100.0;
    auto mk = [&] (RevCh& ch, int spread)
    {
        for (int c = 0; c < 8; ++c) { ch.combs[c].buf.assign ((size_t) std::max (1L, std::lround ((kCombT[c] + spread) * scale)), 0.0); }
        for (int a = 0; a < 4; ++a) { ch.aps[a].buf.assign ((size_t) std::max (1L, std::lround ((kApT[a] + spread) * scale)), 0.0); }
    };
    mk (revL, 0);
    mk (revR, 23);

    limLa = std::max (1, (int) std::lround (0.005 * fs));
    limDL.allocate (limLa + 2); limDR.allocate (limLa + 2);
    needRing.assign ((size_t) (4 * limLa + 8), 1.0);
    dq.assign ((size_t) (4 * limLa + 8), 0);
    limRel = std::exp (-1.0 / (0.08 * fs));
    const int lat = getLatencySamples();
    dryL.allocate (lat + 2); dryR.allocate (lat + 2);

    dsAtk = std::exp (-1.0 / (0.001 * fs));
    dsRel = std::exp (-1.0 / (0.06 * fs));
    dsSlow = std::exp (-1.0 / (0.3 * fs));
    cDet = std::exp (-1.0 / (0.005 * fs));
    satDc = Biquad::make (BqType::hp, fs, 15, 0, 0.707);

    // Saturator oversampling filter: Kaiser-windowed sinc at the 4x rate. Cut-off at the base-rate
    // Nyquist, transition 0.42..0.58 fs, beta 8 (about 80 dB stop-band). DC gain normalised to 1.
    {
        const double fc = 0.5 / kOs, beta = 8.0, mid = (kOsTaps - 1) / 2.0;
        double sum = 0;
        for (int k = 0; k < kOsTaps; ++k)
        {
            const double t = k - mid;
            const double sinc = t == 0 ? 2 * fc : std::sin (2 * kPi * fc * t) / (kPi * t);
            const double r = t / mid;
            osH[k] = sinc * besselI0 (beta * std::sqrt (std::max (0.0, 1 - r * r))) / besselI0 (beta);
            sum += osH[k];
        }
        for (double& h : osH) h /= sum;
    }
    satDry.allocate (kOsLatency + 2);

    gtDet = std::exp (-1.0 / (0.010 * fs));
    gtAtk = std::exp (-1.0 / (0.001 * fs));
    gtRise = std::exp (-1.0 / (0.001 * fs));
    gtHoldLen = (int) std::lround (0.030 * fs);
    gtSc = Biquad::make (BqType::hp, fs, 100, 0, 0.707);
    snapped = false;
    reset();
}

void Engine::reset()
{
    pitch.reset();
    eqHp.reset(); eqLs.reset(); eqPk.reset(); eqHs.reset(); eqLp.reset(); eqLm.reset(); eqHm.reset();
    gtSc.reset(); gtLvl = 0; gtG = 1; gtHold = 0; gtOpen = true;
    std::fill (std::begin (osX), std::end (osX), 0.0);
    std::fill (std::begin (osW), std::end (osW), 0.0);
    osXi = osWi = 0;
    satDry.clear();
    dsSc.reset(); dsHp.reset(); dsEnv = dsFull = 0; dsG = 1;
    cLvl = cGr = 0;
    satDc.reset(); satLs.reset(); satHs.reset();
    bitLp.reset(); bitHeld = 0;
    dblRing.clear(); choL.clear(); choR.clear(); dlyL.clear(); dlyR.clear(); preL.clear(); preR.clear();
    alignPhases();
    dlyLpL.reset(); dlyLpR.reset();
    for (auto* ch : { &revL, &revR })
    {
        for (auto& c : ch->combs) { std::fill (c.buf.begin(), c.buf.end(), 0.0); c.i = 0; c.lp = 0; }
        for (auto& a : ch->aps) { std::fill (a.buf.begin(), a.buf.end(), 0.0); a.i = 0; }
    }
    limDL.clear(); limDR.clear();
    std::fill (needRing.begin(), needRing.end(), 1.0);
    dqHead = dqTail = 0; limIdx = 0; limG = 1;
    dryL.clear(); dryR.clear();
    if (snapped)
    {
        for (int m = 0; m < kNumMods; ++m) modMix[m] = modMix[m] > 0.5 ? 1.0 : 0.0;
        bypassMix = bypassMix > 0.5 ? 1.0 : 0.0;
    }
}

void Engine::snapParams (const float* params)
{
    for (int i = 0; i < kNumParams; ++i) { target[i] = params[i]; sm[i] = params[i]; used[i] = std::nan (""); }
    auto on = [&] (int id) { return params[id] > 0.5f ? 1.0 : 0.0; };
    modMix[mEq] = on (eq_on); modMix[mDeess] = on (deess_on); modMix[mComp] = on (comp_on); modMix[mSat] = on (sat_on);
    modMix[mBit] = on (shifter_on) * on (shifter_bitMode);
    modMix[mGate] = on (gate_on);
    modMix[mDouble] = on (double_on); modMix[mChorus] = on (chorus_on); modMix[mDelay] = on (delay_on); modMix[mReverb] = on (reverb_on);
    bypassMix = on (global_bypass);
    snapped = true;
    updateCoefs();
    alignPhases();
}

void Engine::alignPhases()
{
    // The pitch engine delays everything by its latency, so the first real input sample reaches the
    // time-varying modules at t = L. Start their LFOs / hold counter at -L so that, like the prototype,
    // they are at phase 0 on the first input sample (keeps renders sample-identical with the JS chain).
    const double L = pitch.getLatencySamples();
    dblPhA = -2 * kPi * 0.31 * L / fs;
    dblPhB = 1.7 - 2 * kPi * 0.23 * L / fs;
    choPh = -2 * kPi * (snapped ? sm[chorus_rate] : 0.8) * L / fs;
    bitCounter = -(int64_t) L;
}

void Engine::updateCoefs()
{
    auto changed = [&] (std::initializer_list<int> ids)
    {
        bool c = false;
        for (int id : ids) if (used[id] != sm[id]) c = true;
        if (c) for (int id : ids) used[id] = sm[id];
        return c;
    };
    if (changed ({ eq_hpf }))   { eqHpOn = sm[eq_hpf] > 20; eqHp.setCoefs (BqType::hp, fs, sm[eq_hpf], 0, 0.707); }
    if (changed ({ eq_lowGain, eq_lowFreq })) eqLs.setCoefs (BqType::lowshelf, fs, sm[eq_lowFreq], sm[eq_lowGain], 0.707);
    if (changed ({ eq_midGain, eq_midFreq, eq_midQ })) eqPk.setCoefs (BqType::peak, fs, sm[eq_midFreq], sm[eq_midGain], sm[eq_midQ]);
    if (changed ({ eq_lmGain, eq_lmFreq, eq_lmQ })) eqLm.setCoefs (BqType::peak, fs, sm[eq_lmFreq], sm[eq_lmGain], sm[eq_lmQ]);
    if (changed ({ eq_hmGain, eq_hmFreq, eq_hmQ })) eqHm.setCoefs (BqType::peak, fs, sm[eq_hmFreq], sm[eq_hmGain], sm[eq_hmQ]);
    if (changed ({ eq_highGain, eq_highFreq })) eqHs.setCoefs (BqType::highshelf, fs, sm[eq_highFreq], sm[eq_highGain], 0.707);
    if (changed ({ eq_lpf }))   { eqLpOn = sm[eq_lpf] < 19999; eqLp.setCoefs (BqType::lp, fs, sm[eq_lpf], 0, 0.707); }
    if (changed ({ deess_freq, deess_width }))
    {
        dsSc.setCoefs (BqType::bp, fs, sm[deess_freq], 0, 1.0 / std::max (0.1, sm[deess_width]));
        dsHp.setCoefs (BqType::hp, fs, sm[deess_freq] * 0.7, 0, 0.707);
    }
    if (changed ({ sat_tone }))
    {
        satLs.setCoefs (BqType::lowshelf, fs, 800, -sm[sat_tone] / 2, 0.707);
        satHs.setCoefs (BqType::highshelf, fs, 2500, sm[sat_tone] / 2, 0.707);
    }
    if (changed ({ shifter_srReduce }))
    {
        const double hold = std::max (1.0, sm[shifter_srReduce]);
        bitLp.setCoefs (BqType::lp, fs, std::min (fs * 0.45, (fs / hold) * 0.45), 0, 0.707);
    }
    if (changed ({ delay_tone }))
    {
        dlyLpL.setCoefs (BqType::lp, fs, sm[delay_tone], 0, 0.707);
        dlyLpR.setCoefs (BqType::lp, fs, sm[delay_tone], 0, 0.707);
    }
    if (changed ({ reverb_decay }))
        for (auto* ch : { &revL, &revR })
            for (auto& c : ch->combs) c.fb = std::pow (10.0, -3.0 * (double) c.buf.size() / (fs * sm[reverb_decay]));
    if (changed ({ reverb_tone })) revDamp = clampv (1 - sm[reverb_tone] / 12000.0, 0.0, 0.9);
}

void Engine::process (float* const* ch, int numCh, int n, const float* params, double hostTempo)
{
    if (! snapped) snapParams (params);
    for (int i = 0; i < kNumParams; ++i) target[i] = params[i];
    pkIn = pkOut = 0; grMaxComp = grMaxDs = grMaxLim = grMaxGate = 0;
    const double tempo = hostTempo > 0 ? clampv (hostTempo, 20.0, 400.0) : (double) target[global_tempo];
    for (int start = 0; start < n; start += kChunk)
    {
        for (int i = 0; i < kNumParams; ++i)
        {
            const ParamDef& d = kParams[i];
            if (d.type == PType::Float)
            {
                const double diff = target[i] - sm[i];
                if (std::abs (diff) <= 1e-6 * (d.max - d.min)) sm[i] = target[i];
                else sm[i] += diff * smoothCoef;
            }
            else sm[i] = target[i];
        }
        updateCoefs();
        processChunk (ch, numCh, start, std::min (kChunk, n - start), tempo);
    }
    meters.inPeakDb = (float) linToDb (pkIn);
    meters.outPeakDb = (float) linToDb (pkOut);
    meters.compGrDb = grMaxComp;
    meters.deessGrDb = grMaxDs;
    meters.limiterGrDb = grMaxLim;
    meters.gateGrDb = grMaxGate;
}

double Engine::satShape (double u) const
{
    // same curves as the prototype; the character is read from the smoothed parameter
    const int c = (int) sm[sat_character];
    if (c == 1) return std::tanh (u + 0.15 * u * u);
    if (c == 2) return clampv (u, -1.0, 1.0);
    return std::tanh (u);
}

double Engine::satOversampled (double u)
{
    // polyphase 4x up-sampling of the (pre-gained) input, shaping at 4x, decimation at phase 0.
    // Total delay: (kOsTaps - 1) / kOs base-rate samples (= kOsLatency).
    osX[osXi] = u;
    constexpr int perPhase = (kOsTaps + kOs - 1) / kOs;
    for (int ph = 0; ph < kOs; ++ph)
    {
        double acc = 0;
        for (int k = 0; k < perPhase; ++k)
        {
            const int tap = kOs * k + ph;
            if (tap >= kOsTaps) break;
            acc += osH[tap] * osX[(osXi - k) & 63];
        }
        osW[(osWi + ph) & 255] = satShape (acc * kOs);
    }
    osXi = (osXi + 1) & 63;
    // the newest 4x sample is osWi + kOs - 1; decimate at phase 0 (index osWi)
    double y = 0;
    for (int j = 0; j < kOsTaps; ++j) y += osH[j] * osW[(osWi - j) & 255];
    osWi = (osWi + kOs) & 255;
    return y;
}

void Engine::processChunk (float* const* ch, int numCh, int start, int n, double tempo)
{
    const double* p = sm;
    auto on = [&] (int id) { return p[id] > 0.5; };

    // ---- input: mono sum + pitch engine ----
    for (int i = 0; i < n; ++i)
    {
        const double l = ch[0][start + i], r = numCh > 1 ? ch[1][start + i] : l;
        pkIn = (float) std::max ((double) pkIn, std::max (std::abs (l), std::abs (r)));
        dryL.push (l); dryR.push (r);
        mono[(size_t) i] = numCh > 1 ? (l + r) / 2.0 : l;
    }
    PitchSettings ps;
    ps.atOn = on (autotune_on);
    ps.amount = p[autotune_amount]; ps.retune = p[autotune_retune]; ps.humanize = p[autotune_humanize];
    ps.vibrato = p[autotune_vibrato]; ps.vibratoRate = p[autotune_vibratoRate]; ps.transition = p[autotune_transition];
    ps.formantPreserve = on (autotune_formantPreserve);
    ps.scaleMask = absoluteScaleMask ((int) p[autotune_key], (int) p[autotune_scale], (int) p[autotune_customScale]);
    ps.shOn = on (shifter_on);
    ps.pitchSt = p[shifter_pitch]; ps.formantSt = p[shifter_formant]; ps.glideMs = p[shifter_glide];
    ps.wobble = on (shifter_wobble); ps.wobbleRate = p[shifter_wobbleRate]; ps.wobbleDepthCents = p[shifter_wobbleDepth];
    pitch.process (mono.data(), n, ps);

    // ---- per-module constants ----
    const bool modOn[kNumMods] = { on (eq_on), on (deess_on), on (comp_on), on (sat_on), on (shifter_on) && on (shifter_bitMode),
                                   on (double_on), on (chorus_on), on (delay_on), on (reverb_on), on (gate_on) };
    const double gtOpenLvl = dbToLin (2 * p[gate_threshold]) /* power */, gtCloseLvl = dbToLin (2 * (p[gate_threshold] - 4));
    const double gtFloor = dbToLin (-p[gate_range]);
    // release = time to fall by the full range (a constant dB/s slope, like hardware gates)
    const double gtRelC = std::pow (gtFloor, 1.0 / (std::max (20.0, p[gate_release]) * 0.001 * fs));
    const bool lmOn = std::abs (p[eq_lmGain]) > 1e-4, hmOn = std::abs (p[eq_hmGain]) > 1e-4;
    const double dsAmt = p[deess_amount] / 100.0, dsMaxRed = 12 * dsAmt;
    const double cThr = p[comp_threshold], cRatio = p[comp_ratio], cKnee = p[comp_knee];
    const double cAtk = std::exp (-1.0 / (std::max (0.1, p[comp_attack]) * 0.001 * fs));
    const double cRel = std::exp (-1.0 / (std::max (10.0, p[comp_release]) * 0.001 * fs));
    const double cMakeup = dbToLin (p[comp_makeup]), cMix = p[comp_mix] / 100.0;
    const double sDrive = p[sat_drive] / 100.0, sMix = p[sat_mix] / 100.0, sPre = dbToLin (sDrive * 18);
    const bool sTilt = p[sat_tone] != 0;
    const int bBits = kBitDepths[clampv ((int) p[shifter_bitDepth], 0, 3)];
    const int bHold = std::max (1, (int) p[shifter_srReduce]);
    const double bMix = p[shifter_bitMix] / 100.0, bLevels = std::pow (2.0, bBits - 1);
    const int bChar = (int) p[shifter_character];
    const double bGrit = bChar == 2 ? 2.2 : 1.0;
    const double dMix = p[double_mix] / 100.0, dBase = p[double_delay] * 0.001 * fs;
    const double dDepth = (std::pow (2.0, p[double_detune] / 1200.0) - 1) * fs * 0.25, dWidth = p[double_width] / 100.0, dG = dMix * 0.7;
    const double chMix = p[chorus_mix] / 100.0, chRate = p[chorus_rate], chDepth = p[chorus_depth] / 100.0 * 0.004 * fs, chBase = 0.012 * fs;
    const double dlMix = p[delay_mix] / 100.0, dlFb = p[delay_feedback] / 100.0;
    const int64_t dlD = std::max<int64_t> (1, std::llround ((60.0 / tempo) * kDivBeats[clampv ((int) p[delay_division], 0, 5)] * fs));
    const double rvMix = p[reverb_mix] / 100.0;
    const int rvPre = (int) std::lround (p[reverb_predelay] * 0.001 * fs);
    const double width = p[global_width] / 100.0, outG = dbToLin (p[global_output]);
    const double ceil = dbToLin (p[global_ceiling]);
    const double bypassTarget = on (global_bypass) ? 1.0 : 0.0;
    const int lat = getLatencySamples();

    auto revTick = [&] (RevCh& rc, double input)
    {
        double out = 0;
        for (auto& c : rc.combs)
        {
            const double y = c.buf[(size_t) c.i];
            c.lp = y * (1 - revDamp) + c.lp * revDamp;
            c.buf[(size_t) c.i] = input + c.lp * c.fb;
            if (++c.i >= (int) c.buf.size()) c.i = 0;
            out += y;
        }
        for (auto& a : rc.aps)
        {
            const double b = a.buf[(size_t) a.i];
            const double y = -out + b;
            a.buf[(size_t) a.i] = out + b * 0.5;
            if (++a.i >= (int) a.buf.size()) a.i = 0;
            out = y;
        }
        return out;
    };

    const uint32_t needMask = (uint32_t) needRing.size(); // not a power of two: use modulo
    const int64_t dryBase = dryL.w - n;                    // absolute index of this chunk's first input sample
    for (int i = 0; i < n; ++i)
    {
        // module crossfades
        for (int m = 0; m < kNumMods; ++m)
        {
            const double t = modOn[m] ? 1.0 : 0.0;
            if (modMix[m] < t) modMix[m] = std::min (t, modMix[m] + modStep);
            else if (modMix[m] > t) modMix[m] = std::max (t, modMix[m] - modStep);
        }
        double x = mono[(size_t) i];

        // Noise gate / expander: power envelope (1 ms rise, 10 ms fall) of a 100 Hz high-passed side-chain,
        // 4 dB hysteresis, 30 ms hold, 1 ms open; release = time to fall by the range; closed gain = -range dB.
        if (modMix[mGate] > 0)
        {
            const double sc = gtSc.tick (x);
            const double e = sc * sc;
            gtLvl = e > gtLvl ? gtRise * gtLvl + (1 - gtRise) * e : gtDet * gtLvl + (1 - gtDet) * e; // 1 ms rise, 10 ms fall
            if (gtLvl > gtOpenLvl) { gtOpen = true; gtHold = gtHoldLen; }
            else if (gtLvl < gtCloseLvl)
            {
                if (gtHold > 0) --gtHold;
                else gtOpen = false;
            }
            if (gtOpen) gtG = gtAtk * gtG + (1 - gtAtk);                     // open: 1 ms, linear
            else gtG = std::max (gtFloor, gtG * gtRelC);                       // close: exponential in dB, stops at the floor
            grMaxGate = std::max (grMaxGate, (float) -linToDb (gtG));
            const double y = x * gtG;
            x = modMix[mGate] >= 1 ? y : x + modMix[mGate] * (y - x);
        }
        else { gtSc.reset(); gtLvl = 0; gtG = 1; gtHold = 0; gtOpen = true; }

        // EQ
        if (modMix[mEq] > 0)
        {
            double y = x;
            if (eqHpOn) y = eqHp.tick (y);
            y = eqLs.tick (y);
            if (lmOn) y = eqLm.tick (y); else eqLm.reset();
            y = eqPk.tick (y);
            if (hmOn) y = eqHm.tick (y); else eqHm.reset();
            y = eqHs.tick (y);
            if (eqLpOn) y = eqLp.tick (y);
            x = modMix[mEq] >= 1 ? y : x + modMix[mEq] * (y - x);
        }
        else { eqHp.reset(); eqLs.reset(); eqPk.reset(); eqHs.reset(); eqLp.reset(); eqLm.reset(); eqHm.reset(); }

        // De-esser
        if (modMix[mDeess] > 0)
        {
            const double s = x;
            const double b = dsSc.tick (s);
            const double e = b * b;
            dsEnv = e > dsEnv ? dsAtk * dsEnv + (1 - dsAtk) * e : dsRel * dsEnv + (1 - dsRel) * e;
            dsFull = dsSlow * dsFull + (1 - dsSlow) * s * s;
            const double over = 10 * std::log10 ((dsEnv + 1e-12) / (dsFull * 0.25 + 1e-12));
            const double red = std::min (dsMaxRed, std::max (0.0, over) * dsAmt * 1.2);
            const double tg = dbToLin (-red);
            dsG = tg < dsG ? 0.6 * dsG + 0.4 * tg : 0.995 * dsG + 0.005 * tg;
            const double hi = dsHp.tick (s);
            const double y = dsAmt > 0 ? s - hi + hi * dsG : s;
            if (dsAmt > 0) grMaxDs = std::max (grMaxDs, (float) -linToDb (dsG));
            x = modMix[mDeess] >= 1 ? y : x + modMix[mDeess] * (y - x);
        }
        else { dsSc.reset(); dsHp.reset(); dsEnv = dsFull = 0; dsG = 1; }

        // Compressor
        if (modMix[mComp] > 0)
        {
            const double s = x;
            cLvl = cDet * cLvl + (1 - cDet) * s * s;
            const double inDb = 10 * std::log10 (cLvl + 1e-12) + 3;
            const double over = inDb - cThr;
            double want;
            if (2 * over < -cKnee) want = 0;
            else if (2 * std::abs (over) <= cKnee && cKnee > 0) want = (1 / cRatio - 1) * std::pow (over + cKnee / 2, 2) / (2 * cKnee);
            else want = (1 / cRatio - 1) * over;
            want = -want;
            cGr = want > cGr ? cAtk * cGr + (1 - cAtk) * want : cRel * cGr + (1 - cRel) * want;
            grMaxComp = std::max (grMaxComp, (float) cGr);
            const double wet = s * dbToLin (-cGr) * cMakeup;
            const double y = s * (1 - cMix) + wet * cMix;
            x = modMix[mComp] >= 1 ? y : x + modMix[mComp] * (y - x);
        }
        else { cLvl = 0; cGr = 0; }

        // Saturator (4x oversampled unless in prototype-compatible mode). The dry signal is delayed by
        // the oversampler latency whether the module is on or not, so the chain timing never changes.
        if (protoCompat)
        {
            if (modMix[mSat] > 0)
            {
                const double s = x;
                double y = s;
                if (sDrive > 0 && sMix > 0)
                {
                    double v = satShape (s * sPre);
                    v = satDc.tick (v / sPre);
                    if (sTilt) { v = satLs.tick (v); v = satHs.tick (v); }
                    y = s * (1 - sMix) + v * sMix;
                }
                x = modMix[mSat] >= 1 ? y : x + modMix[mSat] * (y - x);
            }
            else { satDc.reset(); satLs.reset(); satHs.reset(); }
        }
        else
        {
            satDry.push (x);
            const double s = satDry.at (satDry.w - 1 - kOsLatency);
            if (modMix[mSat] > 0)
            {
                // the oversampler always runs while the module is on, so drive / mix changes are click-free
                double v = satOversampled (x * sPre);
                double y = s;
                if (sDrive > 0 && sMix > 0)
                {
                    v = satDc.tick (v / sPre);
                    if (sTilt) { v = satLs.tick (v); v = satHs.tick (v); }
                    y = s * (1 - sMix) + v * sMix;
                }
                x = modMix[mSat] >= 1 ? y : s + modMix[mSat] * (y - s);
            }
            else
            {
                satDc.reset(); satLs.reset(); satHs.reset();
                osX[osXi] = x * sPre; osXi = (osXi + 1) & 63; // keep the input history current
                x = s;
            }
        }

        // 8-bit
        if (modMix[mBit] > 0)
        {
            const double s = x;
            if (((bitCounter % bHold) + bHold) % bHold == 0)
            {
                double v = s * bGrit;
                if (bChar == 2) v = std::tanh (v) / std::tanh (bGrit);
                bitHeld = std::floor (v * bLevels + 0.5) / bLevels; // JS Math.round (halves round up)
            }
            ++bitCounter;
            double y = bitHeld;
            if (bChar == 0) y = bitLp.tick (y);
            y = s * (1 - bMix) + y * bMix;
            x = modMix[mBit] >= 1 ? y : x + modMix[mBit] * (y - x);
        }
        else { bitLp.reset(); bitHeld = 0; ++bitCounter; }

        double L = x, R = x;

        // Doubler
        dblRing.push (x);
        if (modMix[mDouble] > 0)
        {
            const double a = dblRing.readDelayed (dBase + dDepth * (1 + std::sin (dblPhA)));
            const double b = dblRing.readDelayed (dBase * 1.37 + dDepth * (1 + std::sin (dblPhB)));
            const double g = dG * modMix[mDouble];
            L += g * (a * (0.5 + 0.5 * dWidth) + b * (0.5 - 0.5 * dWidth));
            R += g * (b * (0.5 + 0.5 * dWidth) + a * (0.5 - 0.5 * dWidth));
        }
        dblPhA += 2 * kPi * 0.31 / fs; if (dblPhA > 2 * kPi) dblPhA -= 2 * kPi;
        dblPhB += 2 * kPi * 0.23 / fs; if (dblPhB > 2 * kPi) dblPhB -= 2 * kPi;

        // Chorus
        choL.push (L); choR.push (R);
        if (modMix[mChorus] > 0)
        {
            const double m = chMix * modMix[mChorus];
            const double l0 = L, r0 = R;
            L = l0 * (1 - m * 0.5) + m * 0.5 * choL.readDelayed (chBase + chDepth * (1 + std::sin (choPh)));
            R = r0 * (1 - m * 0.5) + m * 0.5 * choR.readDelayed (chBase + chDepth * (1 + std::cos (choPh)));
        }
        choPh += 2 * kPi * chRate / fs; if (choPh > 2 * kPi) choPh -= 2 * kPi;

        // Delay (ping-pong)
        if (modMix[mDelay] > 0)
        {
            const double yl = dlyL.at (dlyL.w - dlD), yr = dlyR.at (dlyR.w - dlD);
            dlyL.push (dlyLpL.tick (L + yr * dlFb));
            dlyR.push (dlyLpR.tick (yl * dlFb));
            const double m = dlMix * modMix[mDelay];
            L += m * yl; R += m * yr;
        }
        else if (dlyL.w != 0) { dlyL.clear(); dlyR.clear(); dlyLpL.reset(); dlyLpR.reset(); }

        // Reverb
        if (modMix[mReverb] > 0)
        {
            const double inMono = (L + R) * 0.5 * 0.015;
            preL.push (inMono); preR.push (inMono);
            const double xl = preL.at (preL.w - 1 - rvPre), xr = preR.at (preR.w - 1 - rvPre);
            const double wl = revTick (revL, xl), wr = revTick (revR, xr);
            const double m = rvMix * modMix[mReverb];
            L += m * wl * 3; R += m * wr * 3;
        }

        // Width + output
        {
            const double mid = (L + R) * 0.5, side = (L - R) * 0.5 * width;
            L = (mid + side) * outG; R = (mid - side) * outG;
        }

        // Safety limiter: delay by la, gain = min of the required gain over [i - 2la, i]
        {
            const double a = std::max (std::abs (L), std::abs (R));
            const double need = a > ceil ? ceil / a : 1.0;
            const int64_t idx = limIdx++;
            needRing[(size_t) (idx % needMask)] = need;
            const size_t cap = dq.size();
            while (dqTail != dqHead && needRing[(size_t) (dq[(size_t) ((dqTail - 1 + (int) cap) % (int) cap)] % needMask)] >= need)
                dqTail = (dqTail - 1 + (int) cap) % (int) cap;
            dq[(size_t) dqTail] = idx; dqTail = (dqTail + 1) % (int) cap;
            while (dq[(size_t) dqHead] < idx - 2 * limLa) dqHead = (dqHead + 1) % (int) cap;
            const double t = needRing[(size_t) (dq[(size_t) dqHead] % needMask)];
            limDL.push (L); limDR.push (R);
            const double dl = limDL.at (limDL.w - 1 - limLa), dr = limDR.at (limDR.w - 1 - limLa);
            limG = t < limG ? t : limRel * limG + (1 - limRel) * t;
            if (limG > t) limG = t;
            L = dl * limG; R = dr * limG;
            grMaxLim = std::max (grMaxLim, (float) -linToDb (limG));
        }

        // Global bypass (latency-matched dry), crossfaded
        if (bypassMix < bypassTarget) bypassMix = std::min (bypassTarget, bypassMix + modStep);
        else if (bypassMix > bypassTarget) bypassMix = std::max (bypassTarget, bypassMix - modStep);
        if (bypassMix > 0)
        {
            const double bl = dryL.at (dryBase + i - lat), br = dryR.at (dryBase + i - lat);
            L += bypassMix * (bl - L); R += bypassMix * (br - R);
        }

        pkOut = (float) std::max ((double) pkOut, std::max (std::abs (L), std::abs (R)));
        if (numCh > 1) { ch[0][start + i] = (float) L; ch[1][start + i] = (float) R; }
        else ch[0][start + i] = (float) ((L + R) * 0.5);
    }
}
} // namespace vm
