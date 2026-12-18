#include "PitchEngine.h"

namespace vm
{
int nearestAllowedNote (double midi, int absMask)
{
    const int base = (int) std::lround (midi);
    if (absMask == 0) return base;
    int best = 0;
    bool found = false;
    for (int d = 0; d <= 12; ++d)
    {
        const int cands[2] = { base - d, base + d };
        for (int c = 0; c < (d == 0 ? 1 : 2); ++c)
        {
            const int cand = d == 0 ? base : cands[c];
            const int pc = ((cand % 12) + 12) % 12;
            if (absMask & (1 << pc))
                if (! found || std::abs (cand - midi) < std::abs (best - midi) - 1e-9) { best = cand; found = true; }
        }
        if (found && d >= 1) break;
    }
    return found ? best : base;
}

void PitchEngine::prepare (double sampleRate)
{
    fs = sampleRate;
    latency = (int) std::lround (0.020 * fs);
    decStep = std::max (1, (int) std::lround (fs / 16000.0));
    fsd = fs / decStep;
    yinW = (int) std::lround (0.025 * fsd);
    yinTauMax = (int) std::ceil (fsd / 70.0);
    yinTauMin = std::max (2, (int) std::floor (fsd / 1000.0));
    hopDec = std::max (1, (int) std::lround (0.005 * fsd));
    maxHalf = std::round (0.030 * fs);

    in.allocate ((int) (0.5 * fs));
    lpIn.allocate ((int) (0.5 * fs));
    bpIn.allocate ((int) (0.5 * fs));
    dec.allocate (yinW + yinTauMax + 16);
    acc.allocate ((int) (0.5 * fs));
    wsum.allocate ((int) (0.5 * fs));
    yinD.assign ((size_t) yinTauMax + 2, 0.0);
    yinC.assign ((size_t) yinTauMax + 2, 0.0);
    aa1 = Biquad::make (BqType::lp, fs, 4000.0, 0, 0.707);
    aa2 = Biquad::make (BqType::lp, fs, 4000.0, 0, 0.707);
    wetStep = 1.0 / (0.010 * fs);
    reset();
}

void PitchEngine::reset()
{
    in.clear(); lpIn.clear(); bpIn.clear(); dec.clear(); acc.clear(); wsum.clear();
    aa1.reset(); aa2.reset(); bpF0.reset(); bpHz = 0;
    decPhase = hopCount = 0;
    voiced = false; periodDet = 0; smoothTarget = corr = heldFor = vibPhase = 0; lastNote = -1000; hasTarget = false;
    atShiftSt = 0; atRatio = 1;
    glidedPitch = 0; wobblePhase = 0; glideInit = false;
    markHead = markCount = 0; lastMarkPos = -1; synPos = -1;
    curRatio = curFormant = 1;
    wetMix = 0; engineRunning = false;
    detectedMidi = -1.0f; targetMidi = -1.0f; correctionCents = 0.0f;
}

bool PitchEngine::wetActive (const PitchSettings& s) const
{
    const bool at = s.atOn && s.amount > 0;
    const bool sh = s.shOn && (std::abs (s.pitchSt) > 1e-6 || std::abs (s.formantSt) > 1e-6 || s.wobble || std::abs (glidedPitch) > 1e-4);
    return at || sh;
}

double PitchEngine::yin (double& clarity)
{
    // Frame: the newest yinW + yinTauMax decimated samples. Same CMND / threshold / parabolic
    // interpolation as analysis.js yinPitch.
    const int N = yinW + yinTauMax;
    const int64_t start = dec.w - N;
    clarity = 0;
    if (start < 0) return 0;
    auto f = [&] (int i) { return dec.buf[(uint32_t) (start + i) & dec.mask]; };
    double e = 0;
    for (int i = 0; i < yinW; ++i) e += f (i) * f (i);
    if (e / yinW < 1e-5) return 0; // below -50 dBFS: treat as unvoiced
    for (int t = 1; t <= yinTauMax; ++t)
    {
        double s = 0;
        for (int i = 0; i < yinW; ++i) { const double df = f (i) - f (i + t); s += df * df; }
        yinD[(size_t) t] = s;
    }
    double run = 0;
    yinC[0] = 1;
    for (int t = 1; t <= yinTauMax; ++t) { run += yinD[(size_t) t]; yinC[(size_t) t] = run > 0 ? yinD[(size_t) t] * t / run : 1; }
    int best = -1;
    for (int t = yinTauMin; t <= yinTauMax; ++t)
        if (yinC[(size_t) t] < 0.15)
        {
            while (t + 1 <= yinTauMax && yinC[(size_t) t + 1] < yinC[(size_t) t]) ++t;
            best = t;
            break;
        }
    if (best < 0) return 0;
    const double a = yinC[(size_t) best - 1], b = yinC[(size_t) best], c = best + 1 <= yinTauMax ? yinC[(size_t) best + 1] : b;
    const double den = a + c - 2 * b;
    const double shift = den != 0 ? 0.5 * (a - c) / den : 0;
    clarity = 1 - b;
    return fsd / (best + shift);
}

void PitchEngine::detect (const PitchSettings& s)
{
    double clarity = 0;
    const double hz = yin (clarity);
    const double dt = (double) hopDec * decStep / fs;
    voiced = hz >= 70.0 && hz <= 1000.0 && clarity > 0.8;
    if (! voiced)
    {
        smoothTarget = 0; hasTarget = false; lastNote = -1000; heldFor = 0; corr = 0; atShiftSt = 0;
        detectedMidi = -1.0f; targetMidi = -1.0f; correctionCents = 0.0f;
        return;
    }
    periodDet = fs / hz;
    if (bpHz <= 0 || std::abs (hz / bpHz - 1) > 0.02)
    {
        bpHz = hz;
        bpF0.setCoefs (BqType::bp, fs, hz, 0, 1.0);
    }
    const double midi = 69.0 + 12.0 * std::log2 (hz / 440.0);
    const int note = nearestAllowedNote (midi, s.scaleMask);
    if (note == lastNote) heldFor += dt; else { heldFor = 0; lastNote = note; }
    if (! hasTarget || s.transition <= 0) { smoothTarget = note; hasTarget = true; }
    else smoothTarget += (note - smoothTarget) * (1 - std::exp (-dt / (s.transition / 1000.0)));
    const double humanFactor = 1 + (s.humanize / 100.0) * std::min (1.0, heldFor / 0.3) * 4;
    const double tau = (s.retune / 1000.0) * humanFactor;
    const double wanted = (smoothTarget - midi) * (s.amount / 100.0);
    corr = tau <= 0 ? wanted : corr + (wanted - corr) * (1 - std::exp (-dt / tau));
    vibPhase += 2 * kPi * s.vibratoRate * dt;
    if (vibPhase > 2 * kPi) vibPhase -= 2 * kPi;
    const double vib = (s.vibrato / 100.0) * 0.5 * std::sin (vibPhase) * std::min (1.0, heldFor / 0.25);
    atShiftSt = s.atOn ? clampv (corr + vib, -12.0, 12.0) : 0.0;
    detectedMidi = (float) midi;
    targetMidi = s.atOn ? (float) note : -1.0f;
    correctionCents = (float) (atShiftSt * 100.0);
}

void PitchEngine::placeMarks()
{
    const int64_t now = in.w - 1;
    const double Tu = std::round (0.005 * fs);
    if (lastMarkPos < 0 || lastMarkPos < now - (int64_t) (0.25 * fs))
        lastMarkPos = std::max<int64_t> (0, now - latency - (int64_t) maxHalf);
    for (int guard = 0; guard < 64; ++guard)
    {
        const bool v = voiced && periodDet > 0;
        const double T = v ? periodDet : Tu;
        int64_t pos;
        if (v)
        {
            const int64_t lo = lastMarkPos + (int64_t) std::floor (0.8 * T), hi = lastMarkPos + (int64_t) std::ceil (1.2 * T);
            if (hi > now) break;
            pos = lo;
            double best = -1e30;
            for (int64_t k = lo; k <= hi; ++k)
            {
                const double val = bpIn.at (k); // fundamental only: one peak per period
                if (val > best) { best = val; pos = k; }
            }
        }
        else
        {
            pos = lastMarkPos + (int64_t) T;
            if (pos > now) break;
        }
        // Voiced: the grain period is the actual distance to the previous mark (the local period at this
        // point of the waveform), which is more exact than the detector's estimate from ~20 ms earlier.
        double period = T;
        if (v && markCount > 0)
        {
            const Mark& prev = marks[(size_t) ((markHead - 1 + kMaxMarks) % kMaxMarks)];
            const double sp = (double) (pos - prev.pos);
            if (prev.voiced && sp > 0.7 * T && sp < 1.3 * T) period = sp;
        }
        marks[(size_t) markHead] = { pos, period, v };
        markHead = (markHead + 1) % kMaxMarks;
        markCount = std::min (markCount + 1, kMaxMarks);
        lastMarkPos = pos;
    }
}

void PitchEngine::placeGrains (int64_t o)
{
    const int64_t now = in.w - 1;
    if (synPos < 0 || synPos < (double) o - maxHalf) synPos = (double) o + 1;
    for (int guard = 0; guard < 64; ++guard)
    {
        const bool v = voiced && periodDet > 0;
        const double Test = v ? periodDet : std::round (0.005 * fs);
        const double Hest = std::min (maxHalf, Test);
        if (synPos - Hest > (double) o + 1) break;

        // choose the analysis mark nearest the synthesis position whose grain is fully available
        int chosen = -1;
        double bestDist = 1e30;
        for (int k = 0; k < markCount; ++k)
        {
            const int idx = (markHead - 1 - k + kMaxMarks) % kMaxMarks;
            const Mark& m = marks[(size_t) idx];
            const double H = std::min (maxHalf, m.period);
            if ((double) m.pos + H * curFormant + 1 > (double) now) continue;
            const double dist = std::abs ((double) m.pos - synPos);
            if (dist < bestDist) { bestDist = dist; chosen = idx; }
            else if ((double) m.pos < synPos) break; // marks are time-ordered; going further back only gets worse
        }
        double aPos, Ta;
        bool av;
        if (chosen >= 0) { aPos = (double) marks[(size_t) chosen].pos; Ta = marks[(size_t) chosen].period; av = marks[(size_t) chosen].voiced; }
        else { Ta = std::round (0.005 * fs); av = false; aPos = std::min (synPos, (double) now - Ta * curFormant - 1); }

        const double b = av ? curRatio : 1.0;
        const double H = std::min (maxHalf, Ta);
        const int64_t j0 = std::max<int64_t> (o, (int64_t) std::ceil (synPos - H));
        const int64_t j1 = (int64_t) std::floor (synPos + H);
        for (int64_t j = j0; j <= j1; ++j)
        {
            const double u = (double) j - synPos;
            const double w = 0.5 + 0.5 * std::cos (kPi * u / H);
            const double rp = aPos + u * curFormant;
            const int64_t r0 = (int64_t) std::floor (rp);
            const double fr = rp - (double) r0;
            const double xv = in.at (r0) * (1 - fr) + in.at (r0 + 1) * fr;
            acc.buf[(uint32_t) j & acc.mask] += w * xv;
            wsum.buf[(uint32_t) j & wsum.mask] += w;
        }
        synPos += Ta / b;
    }
}

void PitchEngine::process (double* x, int n, const PitchSettings& s)
{
    const bool active = wetActive (s);
    if (! engineRunning && (active || wetMix > 0))
    {
        engineRunning = true;
        markHead = markCount = 0; lastMarkPos = -1; synPos = -1;
        hasTarget = false; corr = 0; heldFor = 0; lastNote = -1000; atShiftSt = 0;
        std::fill (acc.buf.begin(), acc.buf.end(), 0.0);
        std::fill (wsum.buf.begin(), wsum.buf.end(), 0.0);
        if (! glideInit) { glidedPitch = s.shOn ? s.pitchSt : 0; glideInit = true; }
    }
    const double glideCoef = s.glideMs > 0 ? 1 - std::exp (-1.0 / (s.glideMs * 0.001 * fs)) : 1.0;
    const double formantBase = s.shOn ? std::pow (2.0, s.formantSt / 12.0) : 1.0;

    for (int i = 0; i < n; ++i)
    {
        const double xi = x[i];
        in.push (xi);
        const double lp = aa2.tick (aa1.tick (xi));
        lpIn.push (lp);
        bpIn.push (bpF0.tick (xi));
        const int64_t now = in.w - 1;
        const int64_t o = now - latency;
        const double dry = in.at (o);
        double out = dry;

        if (engineRunning)
        {
            if (++decPhase >= decStep)
            {
                decPhase = 0;
                dec.push (lp);
                if (++hopCount >= hopDec) { hopCount = 0; detect (s); }
            }
            // shifter pitch (glide + wobble) and total ratio
            const double tgt = s.shOn ? s.pitchSt : 0.0;
            glidedPitch += (tgt - glidedPitch) * glideCoef;
            double wob = 0;
            if (s.shOn && s.wobble)
            {
                wobblePhase += 2 * kPi * s.wobbleRate / fs;
                if (wobblePhase > 2 * kPi) wobblePhase -= 2 * kPi;
                wob = (s.wobbleDepthCents / 100.0) * std::sin (wobblePhase);
            }
            const double semis = atShiftSt + glidedPitch + wob;
            curRatio = std::pow (2.0, clampv (semis, -24.0, 24.0) / 12.0);
            curFormant = formantBase * (s.atOn && ! s.formantPreserve ? std::pow (2.0, atShiftSt / 12.0) : 1.0);

            placeMarks();
            placeGrains (o);
            // TD-PSOLA output: plain overlap-add. At unchanged pitch the Hann grains (half-length = one
            // period, hop = one period) sum to exactly one; when pitch is lowered the gaps between grains
            // are the natural silence between glottal pulses, so no window-sum normalisation is applied.
            const uint32_t oi = (uint32_t) o & acc.mask;
            const double wet = acc.buf[oi];
            acc.buf[oi] = 0; wsum.buf[oi] = 0;
            out = o >= 0 ? wet : 0.0;
        }

        const double targetMix = active ? 1.0 : 0.0;
        if (wetMix < targetMix) wetMix = std::min (targetMix, wetMix + wetStep);
        else if (wetMix > targetMix) wetMix = std::max (targetMix, wetMix - wetStep);
        x[i] = dry + wetMix * (out - dry);
    }
    if (! active && wetMix <= 0)
    {
        engineRunning = false;
        glidedPitch = s.shOn ? s.pitchSt : 0;
        detectedMidi = -1.0f; targetMidi = -1.0f; correctionCents = 0.0f;
    }
    last = s;
}
} // namespace vm
