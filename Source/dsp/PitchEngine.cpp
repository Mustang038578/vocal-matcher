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

int chooseNote (double midi, int absMask, int current, double hysteresisSemis)
{
    const int cand = nearestAllowedNote (midi, absMask);
    if (current < -100 || cand == current) return cand;
    const int pc = ((current % 12) + 12) % 12;
    if (absMask != 0 && ! (absMask & (1 << pc))) return cand;     // scale changed: current note no longer allowed
    if (std::abs (midi - current) > 1.0) return cand;              // far from the held note: no hysteresis
    return std::abs (midi - cand) + hysteresisSemis < std::abs (midi - current) ? cand : current;
}

void PitchEngine::prepare (double sampleRate)
{
    fs = sampleRate;
    latency = (int) std::lround (0.025 * fs);
    decStep = std::max (1, (int) std::lround (fs / 16000.0));
    fsd = fs / decStep;
    yinW = (int) std::lround (0.025 * fsd);
    yinTauMax = (int) std::ceil (fsd / 70.0);
    yinTauMin = std::max (2, (int) std::floor (fsd / 1000.0));
    hopDec = std::max (1, (int) std::lround (0.005 * fsd));
    unvoicedT = std::round (0.005 * fs);
    maxHalf = std::round (0.030 * fs);

    in.allocate ((int) (0.5 * fs));
    bpIn.allocate ((int) (0.5 * fs));
    dec.allocate (yinW + yinTauMax + 16);
    acc.allocate ((int) (0.5 * fs));
    yinD.assign ((size_t) yinTauMax + 2, 0.0);
    yinC.assign ((size_t) yinTauMax + 2, 0.0);
    aa1 = Biquad::make (BqType::lp, fs, 4000.0, 0, 0.707);
    aa2 = Biquad::make (BqType::lp, fs, 4000.0, 0, 0.707);
    wetStep = 1.0 / (0.010 * fs);
    reset();
}

void PitchEngine::reset()
{
    in.clear(); bpIn.clear(); dec.clear(); acc.clear();
    aa1.reset(); aa2.reset(); bpF0.reset(); bpHz = 0;
    decPhase = hopCount = 0;
    voiced = false; unvoicedHops = 0; periodDet = 0; lastTauDec = 0; octaveHold = 0;
    smoothTarget = corr = heldFor = vibPhase = 0; lastNote = -1000; hasTarget = false;
    glidedPitch = 0; wobblePhase = 0; glideInit = false;
    markTotal = 0; lastMarkPos = -1;
    synthStarted = false; ts = 0; curMark = -1; curCf = 1;
    wetMix = 0; engineRunning = false;
    shiftSemisNow = 0; formantBaseNow = 1;
    detectedMidi = -1.0f; targetMidi = -1.0f; correctionCents = 0.0f;
}

bool PitchEngine::wetActive (const PitchSettings& s) const
{
    const bool at = s.atOn && s.amount > 0;
    const bool sh = s.shOn && (std::abs (s.pitchSt) > 1e-6 || std::abs (s.formantSt) > 1e-6 || s.wobble || std::abs (glidedPitch) > 1e-4);
    return at || sh;
}

// ---------------------------------------------------------------------------------------------
// Detection

bool PitchEngine::computeCmnd()
{
    // Frame: the newest yinW + yinTauMax decimated samples. Same difference function / CMND as
    // analysis.js yinPitch.
    const int N = yinW + yinTauMax;
    const int64_t start = dec.w - N;
    if (start < 0) return false;
    auto f = [&] (int i) { return dec.buf[(uint32_t) (start + i) & dec.mask]; };
    double e = 0;
    for (int i = 0; i < yinW; ++i) e += f (i) * f (i);
    if (e / yinW < 3e-7) return false; // below -65 dBFS: silence, unvoiced
    for (int t = 1; t <= yinTauMax; ++t)
    {
        double s = 0;
        for (int i = 0; i < yinW; ++i) { const double df = f (i) - f (i + t); s += df * df; }
        yinD[(size_t) t] = s;
    }
    double run = 0;
    yinC[0] = 1;
    for (int t = 1; t <= yinTauMax; ++t) { run += yinD[(size_t) t]; yinC[(size_t) t] = run > 0 ? yinD[(size_t) t] * t / run : 1; }
    return true;
}

void PitchEngine::detect()
{
    const bool loud = computeCmnd();
    double tau = 0;
    if (loud)
    {
        int best = -1;
        for (int t = yinTauMin; t <= yinTauMax; ++t)
            if (yinC[(size_t) t] < 0.15)
            {
                while (t + 1 <= yinTauMax && yinC[(size_t) t + 1] < yinC[(size_t) t]) ++t;
                best = t;
                break;
            }
        if (lastTauDec > 0)
        {
            // the dip nearest the previous period (continuity)
            const int lo = std::max (yinTauMin + 1, (int) std::floor (0.85 * lastTauDec));
            const int hi = std::min (yinTauMax - 1, (int) std::ceil (1.15 * lastTauDec));
            int nearT = -1;
            for (int t = lo; t <= hi; ++t)
                if (nearT < 0 || yinC[(size_t) t] < yinC[(size_t) nearT]) nearT = t;
            const bool nearIsDip = nearT > 0 && yinC[(size_t) nearT] <= yinC[(size_t) nearT - 1] && yinC[(size_t) nearT] <= yinC[(size_t) nearT + 1];
            if (best < 0)
            {
                // voicing hysteresis: keep tracking while the previous period is still clearly present
                if (nearIsDip && yinC[(size_t) nearT] < 0.3) best = nearT;
            }
            else if (best < 0.6 * lastTauDec && nearIsDip && yinC[(size_t) nearT] < 0.2 && octaveHold < 4)
            {
                // a sudden jump to (about) half the period while the old period is still a strong dip is
                // usually YIN locking onto the 2nd harmonic: hold the old octave for up to 20 ms
                best = nearT;
                ++octaveHold;
            }
            else octaveHold = 0;
        }
        if (best > 0 && best < yinTauMax)
        {
            const double a = yinC[(size_t) best - 1], b = yinC[(size_t) best], c = yinC[(size_t) best + 1];
            const double den = a + c - 2 * b;
            tau = best + (den != 0 ? clampv (0.5 * (a - c) / den, -1.0, 1.0) : 0.0);
        }
    }
    const double hz = tau > 0 ? fsd / tau : 0;
    if (hz >= 70.0 && hz <= 1000.0)
    {
        if (! voiced) rewindMarks();
        voiced = true;
        unvoicedHops = 0;
        periodDet = fs / hz;
        lastTauDec = tau;
        if (bpHz <= 0 || std::abs (hz / bpHz - 1) > 0.02)
        {
            bpHz = hz;
            bpF0.setCoefs (BqType::bp, fs, hz, 0, 1.0);
        }
    }
    else if (! loud || ++unvoicedHops >= 2)
    {
        voiced = false;
        lastTauDec = 0;
        octaveHold = 0;
    }
}

// ---------------------------------------------------------------------------------------------
// Analysis marks

void PitchEngine::placeMarks()
{
    const int64_t now = in.w - 1;
    if (lastMarkPos < 0 || lastMarkPos < (double) now - 0.25 * fs)
        lastMarkPos = (double) std::max<int64_t> (0, now - latency - (int64_t) maxHalf);
    for (int guard = 0; guard < 64; ++guard)
    {
        const bool v = voiced && periodDet > 0;
        double pos;
        if (v)
        {
            const double T = periodDet;
            const int64_t lo = (int64_t) std::ceil (lastMarkPos + 0.8 * T), hi = (int64_t) std::floor (lastMarkPos + 1.2 * T);
            if (hi + 1 > now) break;
            int64_t k = lo;
            double best = -1e30;
            for (int64_t q = lo; q <= hi; ++q)
            {
                const double val = bpIn.at (q); // fundamental only: one peak per period
                if (val > best) { best = val; k = q; }
            }
            pos = (double) k;
            if (k > lo && k < hi)
            {
                const double a = bpIn.at (k - 1), b = bpIn.at (k), c = bpIn.at (k + 1);
                const double den = a + c - 2 * b;
                if (den < 0) pos += clampv (0.5 * (a - c) / den, -0.5, 0.5);
            }
        }
        else
        {
            pos = lastMarkPos + unvoicedT;
            if (pos > (double) now) break;
        }
        marks[(size_t) (markTotal & (kMaxMarks - 1))] = { pos, v };
        ++markTotal;
        lastMarkPos = pos;
    }
}

void PitchEngine::rewindMarks()
{
    // The detector needs most of its ~40 ms window to be periodic before it reports a pitch, so the
    // first part of a note has already been marked as unvoiced. Marks after the grain being output
    // have not been used yet: drop the unvoiced ones from the last 30 ms so the note is re-marked
    // pitch-synchronously from (almost) its start. The look-ahead (latency) makes this possible.
    const double limit = (double) (in.w - 1) - 0.030 * fs;
    const int64_t keep = synthStarted ? curMark : -1;
    int64_t last = markTotal - 1;
    while (last > keep && markExists (last) && ! mark (last).voiced && mark (last).pos > limit) --last;
    if (last == markTotal - 1 || ! markExists (last)) return;
    markTotal = last + 1;
    lastMarkPos = mark (last).pos;
    ++stats.rewinds;
}

double PitchEngine::periodBefore (int64_t i) const
{
    if (markExists (i) && markExists (i - 1)) return mark (i).pos - mark (i - 1).pos;
    return mark (i).voiced && periodDet > 0 ? periodDet : unvoicedT;
}

double PitchEngine::periodAfter (int64_t i) const
{
    if (markExists (i) && markExists (i + 1)) return mark (i + 1).pos - mark (i).pos;
    return periodBefore (i); // next mark not found yet (very low voice): assume the period continues
}

int64_t PitchEngine::nearestMark (double t) const
{
    int64_t best = -1;
    double bestDist = 1e30;
    for (int64_t i = markTotal - 1; markExists (i); --i)
    {
        const double d = std::abs (mark (i).pos - t);
        if (d < bestDist) { bestDist = d; best = i; }
        else if (mark (i).pos < t) break; // time-ordered: further back only gets worse
    }
    return best;
}

// ---------------------------------------------------------------------------------------------
// Synthesis

double PitchEngine::readCubic (double pos) const
{
    const int64_t i = (int64_t) std::floor (pos);
    const double f = pos - (double) i;
    const double p0 = in.at (i - 1), p1 = in.at (i), p2 = in.at (i + 1), p3 = in.at (i + 2);
    if (f == 0.0) return p1;
    const double c1 = 0.5 * (p2 - p0);
    const double c2 = p0 - 2.5 * p1 + 2.0 * p2 - 0.5 * p3;
    const double c3 = 0.5 * (p3 - p0) + 1.5 * (p1 - p2);
    return ((c3 * f + c2) * f + c1) * f + p1;
}

void PitchEngine::addHalf (double centre, const Mark& m, double half, double cf, bool rightHalf, int64_t o, double g)
{
    if (half < 1.0) return;
    int64_t j0, j1;
    if (rightHalf) { j0 = (int64_t) std::ceil (centre); j1 = (int64_t) std::floor (centre + half); }
    else { j0 = (int64_t) std::floor (centre - half) + 1; j1 = (int64_t) std::ceil (centre) - 1; }
    if (j0 < o) { ++stats.leftCut; j0 = o; }
    for (int64_t j = j0; j <= j1; ++j)
    {
        const double u = (double) j - centre;
        const double w = 0.5 + 0.5 * std::cos (kPi * u / half);
        acc.buf[(uint32_t) j & acc.mask] += g * w * readCubic (m.pos + u * cf);
    }
}

void PitchEngine::startSynthesis (int64_t o)
{
    // first grain: the first mark at or after the output position
    int64_t first = -1;
    for (int64_t i = markTotal - 1; markExists (i) && mark (i).pos >= (double) o; --i) first = i;
    if (first < 0) return;
    curMark = first;
    ts = mark (first).pos;
    curCf = formantBaseNow;
    addHalf (ts, mark (first), std::min ({ periodBefore (first), ts - (double) o, maxHalf }), curCf, false, o, 1.0);
    synthStarted = true;
}

void PitchEngine::synthStep (int64_t o, const PitchSettings& s)
{
    const int64_t now = in.w - 1;
    const Mark m = mark (curMark);
    const double Tf = clampv (periodAfter (curMark), 8.0, maxHalf);
    double b = 1.0, cfNext = formantBaseNow;
    if (m.voiced)
    {
        // correction for the period that starts at this grain (scales.js correctPitchTrack, per grain)
        const double midi = 69.0 + 12.0 * std::log2 (fs / Tf / 440.0);
        const double dt = Tf / fs;
        const int note = chooseNote (midi, s.scaleMask, lastNote, 0.12);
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
        const double atShift = s.atOn ? clampv (corr + vib, -12.0, 12.0) : 0.0;
        b = std::pow (2.0, clampv (atShift + shiftSemisNow, -24.0, 24.0) / 12.0);
        if (s.atOn && ! s.formantPreserve) cfNext *= std::pow (2.0, atShift / 12.0);
        detectedMidi = (float) midi;
        targetMidi = s.atOn ? (float) note : -1.0f;
        correctionCents = (float) (atShift * 100.0);
    }
    else
    {
        hasTarget = false; corr = 0; heldFor = 0; lastNote = -1000;
        detectedMidi = -1.0f; targetMidi = -1.0f; correctionCents = 0.0f;
    }

    const double Ps = Tf / b;
    const double tsNext = ts + Ps;
    int64_t n = nearestMark (tsNext);
    if (n < 0) n = curMark;

    // right half of the current grain (shortened if the audio after its mark is not in yet)
    double Hr = std::min ({ Tf, Ps, maxHalf });
    const double avail = ((double) now - 2.0 - m.pos) / std::max (0.25, curCf);
    if (avail < Hr) { Hr = avail; ++stats.rightCut; }
    if (! markExists (curMark + 1)) ++stats.noNextMark;
    ++stats.grains;
    // Lowering the pitch leaves gaps between the pulses (fewer pulses per second, as in a real lower
    // voice); a power-preserving gain keeps the loudness. Both halves inside this interval get it.
    const double g = std::sqrt (clampv (Ps / Tf, 1.0, 4.0));
    addHalf (ts, m, Hr, curCf, true, o, g);

    // left half of the next grain; it starts no earlier than this grain's centre
    const double Hl = std::min ({ periodBefore (n), Ps, maxHalf });
    addHalf (tsNext, mark (n), Hl, cfNext, false, o, g);

    ts = tsNext;
    curMark = n;
    curCf = cfNext;
}

void PitchEngine::process (double* x, int n, const PitchSettings& s)
{
    const bool active = wetActive (s);
    if (! engineRunning && (active || wetMix > 0))
    {
        engineRunning = true;
        lastMarkPos = -1; synthStarted = false;
        voiced = false; unvoicedHops = 0; lastTauDec = 0; octaveHold = 0;
        hasTarget = false; corr = 0; heldFor = 0; lastNote = -1000;
        dec.clear(); decPhase = hopCount = 0;
        std::fill (acc.buf.begin(), acc.buf.end(), 0.0);
        if (! glideInit) { glidedPitch = s.shOn ? s.pitchSt : 0; glideInit = true; }
    }
    const double glideCoef = s.glideMs > 0 ? 1 - std::exp (-1.0 / (s.glideMs * 0.001 * fs)) : 1.0;
    formantBaseNow = s.shOn ? std::pow (2.0, s.formantSt / 12.0) : 1.0;

    for (int i = 0; i < n; ++i)
    {
        const double xi = x[i];
        in.push (xi);
        const double lp = aa2.tick (aa1.tick (xi));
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
                if (++hopCount >= hopDec) { hopCount = 0; detect(); }
            }
            // shifter pitch (glide + wobble)
            const double tgt = s.shOn ? s.pitchSt : 0.0;
            glidedPitch += (tgt - glidedPitch) * glideCoef;
            double wob = 0;
            if (s.shOn && s.wobble)
            {
                wobblePhase += 2 * kPi * s.wobbleRate / fs;
                if (wobblePhase > 2 * kPi) wobblePhase -= 2 * kPi;
                wob = (s.wobbleDepthCents / 100.0) * std::sin (wobblePhase);
            }
            shiftSemisNow = glidedPitch + wob;

            placeMarks();
            if (synthStarted && ts < (double) o - maxHalf) { synthStarted = false; ++stats.resyncs; } // lost sync (should not happen)
            if (! synthStarted && o >= 0) { startSynthesis (o); ++stats.starts; }
            for (int guard = 0; synthStarted && ts < (double) o + 1.0 && guard < 32; ++guard) synthStep (o, s);

            const uint32_t oi = (uint32_t) o & acc.mask;
            const double wet = acc.buf[oi];
            acc.buf[oi] = 0;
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
}
} // namespace vm
