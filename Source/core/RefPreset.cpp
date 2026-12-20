#include "RefPreset.h"
#include "../dsp/DspCore.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace vm
{
namespace
{
double clampd (double v, double lo, double hi) { return std::min (hi, std::max (lo, v)); }

struct Vowel { double f[3]; };
// Peterson & Barney (1952) average formants F1-F3, Hz: /i/ /ɛ/ /ɑ/ /ɔ/ /u/ /ʌ/
const Vowel kMale[6]   = { { { 270, 2290, 3010 } }, { { 530, 1840, 2480 } }, { { 730, 1090, 2440 } },
                           { { 570, 840, 2410 } },  { { 300, 870, 2240 } },  { { 640, 1190, 2390 } } };
const Vowel kFemale[6] = { { { 310, 2790, 3310 } }, { { 610, 2330, 2990 } }, { { 850, 1220, 2810 } },
                           { { 590, 920, 2710 } },  { { 370, 950, 2670 } },  { { 760, 1400, 2780 } } };

/** Two-pole resonator, unity gain at DC (Klatt). */
struct Reso
{
    double a1 = 0, a2 = 0, g = 1, y1 = 0, y2 = 0;
    void set (double f, double bw, double fs)
    {
        const double r = std::exp (-kPi * bw / fs);
        a1 = 2 * r * std::cos (2 * kPi * f / fs);
        a2 = -r * r;
        g = 1 - a1 - a2;
    }
    double run (double x)
    {
        const double y = g * x + a1 * y1 + a2 * y2;
        y2 = y1;
        y1 = y;
        return y;
    }
};

/** RBJ band-pass (constant 0 dB peak). */
struct BandPass
{
    double b0 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    void set (double f, double q, double fs)
    {
        const double w = 2 * kPi * f / fs, al = std::sin (w) / (2 * q), a0 = 1 + al;
        b0 = al / a0; b2 = -al / a0; a1 = -2 * std::cos (w) / a0; a2 = (1 - al) / a0;
    }
    double run (double x)
    {
        const double y = b0 * x + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1; x1 = x; y2 = y1; y1 = y;
        return y;
    }
};

struct Note
{
    size_t start = 0, len = 0;
    double midi = 60, levelDb = 0;
    int vowel = 2;
    bool fricative = false, gapAfter = false;
};

std::string fmt (double v, int decimals)
{
    char b[32];
    std::snprintf (b, sizeof (b), "%.*f", decimals, v);
    return b;
}
} // namespace

AudioData makeNeutralVocal (double fs, double lowHz, double highHz, double seconds, uint32_t seed)
{
    if (! (lowHz > 50 && highHz > lowHz)) { lowHz = 150; highHz = 300; }
    std::array<double, 11> q {};
    for (int i = 0; i <= 10; ++i) q[(size_t) i] = lowHz * std::pow (highHz / lowHz, i / 10.0);   // even in semitones
    return makeNeutralVocal (fs, q, seconds, seed);
}

AudioData makeNeutralVocal (double fs, const std::array<double, 11>& f0Quantiles, double seconds, uint32_t seed)
{
    // std::mt19937 is the same everywhere, but the standard distributions are not (libc++, libstdc++ and MSVC
    // differ), so uniform and Gaussian draws are made here: the model voice, and the preset, are identical on every platform
    std::mt19937 rng (seed);
    auto uni = [] (std::mt19937& r) { return ((double) r() + 0.5) / 4294967296.0; };
    bool haveSpare = false;
    double spare = 0;
    auto gauss = [&uni, &haveSpare, &spare] (std::mt19937& r)
    {
        if (haveSpare) { haveSpare = false; return spare; }
        const double u1 = uni (r), u2 = uni (r);
        const double mag = std::sqrt (-2.0 * std::log (u1));
        spare = mag * std::sin (2.0 * kPi * u2);
        haveSpare = true;
        return mag * std::cos (2.0 * kPi * u2);
    };
    // pitch distribution in MIDI notes (inverse CDF from the quantiles)
    std::array<double, 11> qm {};
    const bool haveQ = f0Quantiles[0] > 50 && f0Quantiles[10] > f0Quantiles[0];
    for (int i = 0; i <= 10; ++i)
    {
        const double hz = haveQ ? clampd (f0Quantiles[(size_t) i], 60, 1100) : 150 * std::pow (2.0, i / 10.0);
        qm[(size_t) i] = 69 + 12 * std::log2 (hz / 440);
        if (i > 0) qm[(size_t) i] = std::max (qm[(size_t) i], qm[(size_t) i - 1]);
    }
    auto drawMidi = [&] (double u)
    {
        const double x = clampd (u, 0, 1) * 10;
        const int i = std::min (9, (int) x);
        return qm[(size_t) i] + (qm[(size_t) i + 1] - qm[(size_t) i]) * (x - i);
    };
    const double loM = qm[0], hiM = std::max (qm[10], qm[0] + 1);
    const double lowHz = 440 * std::pow (2.0, (qm[1] - 69) / 12), highHz = 440 * std::pow (2.0, (qm[9] - 69) / 12);
    const bool female = std::sqrt (lowHz * highHz) > 180;
    const Vowel* vt = female ? kFemale : kMale;
    const size_t n = (size_t) (seconds * fs);

    // ---- score: phrases of notes with rests ----
    std::vector<Note> notes;
    double t = 0.4;
    double prevM = 0.5 * (loM + hiM);
    double vowelTime[6] = { 0.003, 0.001, 0.005, 0.0, 0.002, 0.004 };   // tiny offsets set the first order
    while (t < seconds - 1.0)
    {
        const double phraseLen = 2.0 + 2.0 * uni (rng), phraseLevel = -3.0 * uni (rng);
        const double pEnd = std::min (seconds - 0.6, t + phraseLen);
        while (t < pEnd - 0.2)
        {
            Note nt;
            // one draw per statement: the order of draws inside one expression is unspecified in C++
            const double u1 = uni (rng);
            const double u2 = uni (rng);
            const double u3 = uni (rng);
            const double len = std::min (pEnd - t, 0.22 + 0.6 * u1 * u2 + (u3 < 0.15 ? 0.6 : 0.0));
            nt.start = (size_t) (t * fs);
            nt.len = (size_t) (len * fs);
            // drawn from the pitch distribution, kept near the previous note half of the time (melodic steps)
            double m = drawMidi (uni (rng));
            if (uni (rng) < 0.5) m = 0.5 * (m + prevM);
            nt.midi = std::round (clampd (m, loM, hiM));
            prevM = nt.midi;
            nt.levelDb = phraseLevel + 3.0 * gauss (rng) + 2.0 * (nt.midi - hiM) / std::max (1.0, hiM - loM);   // higher notes a little louder
            // balanced by time: each vowel gets the same share of singing, and "s" starts a fixed share of
            // notes, so the long-term spectrum does not depend on the random seed
            nt.vowel = (int) (std::min_element (vowelTime, vowelTime + 6) - vowelTime);
            vowelTime[nt.vowel] += len;
            nt.fricative = notes.size() % 3 == 0;
            nt.gapAfter = uni (rng) < 0.35;
            notes.push_back (nt);
            t += len;
        }
        t = pEnd + 0.4 + 0.5 * uni (rng);
    }

    // ---- per-sample control curves ----
    std::vector<float> f0 (n, 0.0f), amp (n, 0.0f), fric (n, 0.0f);
    std::vector<float> F1 (n, 0.0f), F2 (n, 0.0f), F3 (n, 0.0f);
    const double vibRate = 5.2 + 0.8 * uni (rng);
    double drift = 0, driftV = 0;
    for (size_t k = 0; k < notes.size(); ++k)
    {
        const auto& nt = notes[k];
        const double scoop = -(20 + 40 * uni (rng)), scoopTau = 0.03 + 0.04 * uni (rng);
        const bool vib = nt.len > (size_t) (0.45 * fs);
        const double vibDepth = 20 + 25 * uni (rng);
        // untrained-to-good singers miss note centres by tens of cents; modelled as a per-note offset (sd 15 cents)
        const double target = 440 * std::pow (2.0, (nt.midi - 69 + 0.15 * clampd (gauss (rng), -2.5, 2.5)) / 12);
        const double prevHz = k > 0 && notes[k - 1].start + notes[k - 1].len >= nt.start ? 440 * std::pow (2.0, (notes[k - 1].midi - 69) / 12) : target;
        const double lvl = std::pow (10.0, nt.levelDb / 20);
        const double attack = 0.025 * fs, release = (nt.gapAfter ? 0.06 : 0.035) * fs;
        for (size_t i = 0; i < nt.len && nt.start + i < n; ++i)
        {
            const size_t s = nt.start + i;
            const double ti = (double) i / fs;
            // slow drift: damped random walk, about +-10 cents
            driftV = 0.999 * driftV + 0.02 * gauss (rng);
            drift = 0.9995 * drift + driftV * 0.004;
            double cents = scoop * std::exp (-ti / scoopTau) + drift;
            if (vib && ti > 0.2)
                cents += vibDepth * std::min (1.0, (ti - 0.2) / 0.25) * std::sin (2 * kPi * vibRate * ti);
            // legato glide from the previous note
            const double glide = std::exp (-ti / 0.04);
            const double hz = std::exp (std::log (target) * (1 - glide) + std::log (prevHz) * glide) * std::pow (2.0, cents / 1200);
            f0[s] = (float) hz;
            double env = std::min (1.0, (double) i / attack);
            const double toEnd = (double) (nt.len - i);
            if (toEnd < release) env *= nt.gapAfter || k + 1 == notes.size() ? toEnd / release : 0.55 + 0.45 * toEnd / release;
            amp[s] = (float) (lvl * env);
            const auto& v = vt[nt.vowel];
            F1[s] = (float) v.f[0]; F2[s] = (float) v.f[1]; F3[s] = (float) v.f[2];
            if (nt.fricative && i < (size_t) (0.09 * fs))
            {
                const double fi = (double) i / (0.09 * fs);
                fric[s] = (float) (lvl * std::sin (kPi * fi));
            }
        }
    }
    // fill unvoiced gaps with the next note's pitch / formants so filters stay smooth
    for (size_t s = n; s-- > 0;)
        if (f0[s] <= 0) { const size_t nx = s + 1 < n ? s + 1 : s; f0[s] = f0[nx] > 0 ? f0[nx] : 200.0f; F1[s] = F1[nx] > 0 ? F1[nx] : 600.0f; F2[s] = F2[nx] > 0 ? F2[nx] : 1500.0f; F3[s] = F3[nx] > 0 ? F3[nx] : 2500.0f; }

    // ---- synthesis: harmonics (1/h, i.e. -6 dB/oct: glottal source -12 dB/oct, lip radiation +6) ----
    AudioData out;
    out.sampleRate = fs;
    out.channels.assign (1, std::vector<float> (n, 0.0f));
    auto& y = out.channels[0];
    Reso r[5];
    BandPass sBand;
    sBand.set (6500, 1.6, fs);
    double phase = 0, sm1 = 600, sm2 = 1500, sm3 = 2500, smAmp = 0;
    const double fsm = 1 - std::exp (-1 / (0.03 * fs)), asm_ = 1 - std::exp (-1 / (0.005 * fs));
    const double maxH = 0.45 * fs;
    for (size_t s = 0; s < n; ++s)
    {
        const double hz = f0[s] * (1 + 0.002 * gauss (rng) * 0.3);   // light jitter
        phase += 2 * kPi * hz / fs;
        if (phase > 2 * kPi) phase -= 2 * kPi;
        smAmp += asm_ * (amp[s] - smAmp);
        double v = 0;
        if (smAmp > 1e-5)
        {
            // sum_h sin(h phi) / h via the Chebyshev recursion, fading harmonics near the top
            const double c2 = 2 * std::cos (phase);
            double sPrev = 0, sCur = std::sin (phase);
            const int H = (int) (maxH / hz);
            for (int h = 1; h <= H; ++h)
            {
                const double fh = h * hz;
                const double fade = fh > 0.38 * fs ? (maxH - fh) / (maxH - 0.38 * fs) : 1.0;
                v += sCur * fade / h;
                const double sNext = c2 * sCur - sPrev;
                sPrev = sCur;
                sCur = sNext;
            }
            v *= smAmp;
        }
        // breath noise on the voice (about -30 dB) and "s" fricatives
        const double breath = gauss (rng) * smAmp * 0.03;
        sm1 += fsm * (F1[s] - sm1); sm2 += fsm * (F2[s] - sm2); sm3 += fsm * (F3[s] - sm3);
        if ((s & 31) == 0)
        {
            const double scale = female ? 1.12 : 1.0;
            r[0].set (sm1, 80, fs); r[1].set (sm2, 100, fs); r[2].set (sm3, 130, fs);
            r[3].set (3500 * scale, 200, fs); r[4].set (4500 * scale, 280, fs);
        }
        double x = v + breath;
        for (auto& rr : r) x = rr.run (x);
        const double s_ = sBand.run (gauss (rng)) * fric[s] * 0.9;
        y[s] = (float) (x + s_);
    }

    // ---- level: -20 LUFS integrated, then a -72 dBFS noise floor (preamp / room) ----
    std::vector<const float*> ch { y.data() };
    const double l = integratedLufs (ch, n, fs);
    double g = std::isfinite (l) ? std::pow (10.0, (-20.0 - l) / 20) : 1.0;
    float pk = 0;
    for (float v : y) pk = std::max (pk, std::abs (v));
    if (pk * g > 0.95) g = 0.95 / pk;
    const double nf = std::pow (10.0, -72.0 / 20);
    for (auto& v : y) v = (float) (v * g + nf * gauss (rng));
    return out;
}

RefPresetResult runReferencePreset (const AudioData& ref, const ParamSet& current, const LockSet& locks, double intensity,
                                    ProgressFn progress, const std::atomic<bool>* abort)
{
    RefPresetResult res;
    auto prog = [&] (double f, const std::string& l) { if (progress) progress (f, l); };
    auto aborted = [&] { return abort != nullptr && abort->load(); };
    prog (0.01, "Analysing reference");
    const Features rf = analyze (ref, true);
    if (! rf.valid) { res.match.error = "The reference is silent or too short to analyse."; return res; }
    const double lo = rf.lowHz > 0 ? rf.lowHz : 150, hi = rf.highHz > lo ? rf.highHz : lo * 2;
    const AudioData model = rf.f0Quantiles[0] > 0 ? makeNeutralVocal (ref.sampleRate, rf.f0Quantiles, 24.0, 1) : makeNeutralVocal (ref.sampleRate, lo, hi, 24.0, 1);

    // Match against the model, comparing broad tone only (1 octave, broad bell, +-6 dB): finer spectral
    // detail is mostly the singer's own voice, not processing.
    MatchOptions opt;
    opt.shapeSmoothOctaves = 1.0;
    opt.eqLimitDb = 6.0;
    opt.bellQ = 0.7;
    res.match = runMatch (ref, model, current, locks, 100.0,
                          [&] (double f, const std::string& l) { prog (0.02 + 0.78 * f, l); }, abort, 4, opt);
    if (! res.match.ok) return res;
    ParamSet prop = res.match.proposed;
    prop[global_output] = res.match.params[global_output];   // Match levels the final (full-intensity) render
    auto& n = res.notes;
    n.push_back ("Made from the reference alone. A modelled untreated vocal (singing the reference's pitches, " + fmt (lo, 0) + "-" + fmt (hi, 0)
                 + " Hz, at -20 LUFS) stood in for your voice: the settings move that model toward the reference. "
                   "Load your vocal and press MATCH to fit them to your voice.");

    // ---- reverb from the phrase tails (replaces Match's decay-based guess) ----
    const bool revFree = ! locks.test (reverb_on) && ! locks.test (reverb_mix) && ! locks.test (reverb_decay);
    if (revFree && rf.phraseEnds >= 3)
    {
        prog (0.82, "Measuring the reverb");
        ParamSet dry = prop;
        dry[reverb_on] = 0;
        const Features dryF = analyze (renderOffline (model, dry), false);
        if (dryF.phraseEnds >= 3 && rf.phraseTailDb > std::max (dryF.phraseTailDb, -60.0) + 12)
        {
            prop[reverb_on] = 1;
            // decay: the reverb's Decay setting is not exactly RT60, so it is calibrated by rendering: find the
            // setting whose tail falls as fast as the reference's (the slope hardly depends on the mix)
            double decay = 1.5;
            if (rf.phraseTailSlopeDbPerS > 1)
            {
                double lo = std::log (0.4), hi = std::log (4.0);
                prop[reverb_mix] = 15;
                for (int it = 0; it < 6 && ! aborted(); ++it)
                {
                    const double mid = 0.5 * (lo + hi);
                    prop[reverb_decay] = (float) std::exp (mid);
                    const Features t = analyze (renderOffline (model, prop), false);
                    if (t.phraseEnds < 3) { hi = mid; continue; }
                    (t.phraseTailSlopeDbPerS > rf.phraseTailSlopeDbPerS ? lo : hi) = mid;   // falls faster than the reference: longer decay
                }
                decay = std::exp (0.5 * (lo + hi));
            }
            prop[reverb_decay] = (float) decay;
            // mix: the level that gives the reference's tail; a render so wet that no phrase end is found counts as too wet
            double a = 0, b = 60;
            for (int it = 0; it < 7 && ! aborted(); ++it)
            {
                const double mid = 0.5 * (a + b);
                prop[reverb_mix] = (float) mid;
                const Features t = analyze (renderOffline (model, prop), false);
                (t.phraseEnds >= 3 && t.phraseTailDb < rf.phraseTailDb ? a : b) = mid;
            }
            prop[reverb_mix] = (float) std::round (0.5 * (a + b));
            if (prop[reverb_mix] < 1) prop[reverb_on] = 0;
            n.push_back ("Reverb: the reference keeps ringing after phrases end (" + fmt (rf.phraseTailDb, 1) + " dB 100-300 ms after the voice stops, "
                         "a dry voice measures " + fmt (dryF.phraseTailDb, 1) + " dB). Reverb on, decay " + fmt (decay, 1) + " s to give the same slope, mix "
                         + fmt (prop[reverb_mix], 0) + "% to give the same tail.");
        }
        else
        {
            prop[reverb_on] = 0;
            n.push_back ("Reverb: no tail after phrase ends (" + fmt (rf.phraseTailDb, 1) + " dB vs " + fmt (dryF.phraseTailDb, 1)
                         + " dB for a dry voice), so reverb is off. Short room sound or reverb hidden under continuous singing cannot be measured.");
        }
    }
    else if (revFree)
        n.push_back ("Reverb: fewer than 3 phrase ends followed by a gap were found, so the reverb comes from Match's decay estimate (less reliable). Check by ear.");
    else
        n.push_back ("Reverb is locked, so it was not changed.");

    // ---- hard pitch correction ----
    res.tunedRatio = rf.tunedRatio;
    const bool tuneFree = ! locks.test (autotune_on) && ! locks.test (autotune_amount) && ! locks.test (autotune_retune);
    if (rf.tunedRatio >= kHardTuneRatio && rf.voicedFrames >= 200)
    {
        res.hardTuneDetected = true;
        if (tuneFree)
        {
            prop[autotune_on] = 1; prop[autotune_amount] = 100; prop[autotune_retune] = 0;
            if (! locks.test (autotune_humanize)) prop[autotune_humanize] = 0;
            if (! locks.test (autotune_transition)) prop[autotune_transition] = 10;
            if (! res.match.keyApplied && ! locks.test (autotune_scale)) prop[autotune_scale] = 2.0f;   // chromatic: every semitone, no key needed
        }
        n.push_back ("Pitch: " + fmt (100 * rf.tunedRatio, 0) + "% of the sung frames sit within 12 cents of a semitone, which points to hard pitch correction. "
                     + (tuneFree ? std::string ("Auto-Tune set on, 100%, retune 0 ms, ") + (res.match.keyApplied ? "in the estimated key." : "chromatic (the key was not clear).")
                                 : std::string ("Auto-Tune is locked, so it was not changed.")));
    }
    else if (rf.tunedRatio >= 0)
        n.push_back ("Pitch: " + fmt (100 * rf.tunedRatio, 0) + "% of the sung frames sit within 12 cents of a semitone; no hard correction detected, Auto-Tune left as it was. "
                     "Light correction cannot be told apart from accurate singing, and the check can miss hard tuning on some voices: if the reference sounds robotic, turn Auto-Tune on with Retune 0 ms.");
    if (res.match.keyApplied)
        n.push_back ("Key / Scale set from the reference (estimate, " + fmt (100 * res.match.keyEstimate.confidence, 0) + "% confidence).");

    // ---- level again (reverb changes it), then blend with Intensity ----
    if (aborted()) { res.match.ok = false; res.match.error = "Cancelled"; return res; }
    prog (0.95, "Verifying result");
    if (! locks.test (global_output))
    {
        const Features o = analyze (renderOffline (model, prop), false);
        if (o.lufsFinite && rf.lufsFinite) prop[global_output] = (float) sanitize (global_output, prop[global_output] + (rf.lufs - o.lufs));
    }
    const double k = clampd (intensity, 0, 100) / 100;
    ParamSet fin = current;
    for (int id = 0; id < kNumParams; ++id)
    {
        if (locks.test ((size_t) id)) continue;
        const ParamDef& d = kParams[id];
        if (! d.preset && id != global_output) continue;
        const double a = current[(size_t) id], b = prop[(size_t) id];
        if (a == b) continue;
        if (d.type == PType::Float || d.type == PType::Int) fin[(size_t) id] = sanitize (id, a + (b - a) * k);
        else if (k > 0) fin[(size_t) id] = (float) b;
    }
    res.match.proposed = prop;
    res.match.params = fin;
    res.match.outFeatures = analyze (renderOffline (model, fin, &res.match.peakDb, &res.match.maxGainReductionDb), false);
    res.match.after = quality (rf, res.match.outFeatures);
    res.match.refFeatures = rf;

    {
        const auto& p = prop;
        const double eqMax = std::max ({ std::abs ((double) p[eq_lowGain]), std::abs ((double) p[eq_midGain]), std::abs ((double) p[eq_highGain]) });
        n.push_back ("EQ: low " + fmt (p[eq_lowGain], 1) + " dB, bell " + fmt (p[eq_midGain], 1) + " dB at " + fmt (p[eq_midFreq], 0) + " Hz, high " + fmt (p[eq_highGain], 1)
                     + " dB. From one recording, the singer's natural tone and the EQ that was applied cannot be told apart, so this EQ is the reference "
                       "minus an average voice, compared in broad (1-octave) bands and limited to +-6 dB"
                     + (eqMax >= 5.5 ? std::string (". Moves at the limit usually mean the reference voice itself differs a lot from average: check by ear.") : std::string (".")));
    }
    {
        const auto& p = prop;
        n.push_back ("Dynamics: compressor " + (p[comp_on] > 0.5f ? "threshold " + fmt (p[comp_threshold], 1) + " dB, ratio " + fmt (p[comp_ratio], 1) + ":1" : std::string ("off"))
                     + ", de-esser " + (p[deess_on] > 0.5f ? fmt (p[deess_amount], 0) + "% at " + fmt (p[deess_freq], 0) + " Hz" : std::string ("off"))
                     + ", set so the modelled voice reaches the reference's crest factor, level spread and sibilance. They assume a fairly even "
                       "input like the model; a very dynamic or very sibilant take may need more.");
    }
    n.push_back ("Reference measured: " + fmt (rf.lufs, 1) + " LUFS, crest " + fmt (rf.crestDb, 1) + " dB, sibilance peak " + fmt (rf.sibilancePeakDb, 1)
                 + " dB. Output is set for that loudness from a -20 LUFS input; a much quieter or louder recording also changes how hard the compressor works.");
    n.push_back ("Not estimated: saturation, doubler, chorus, delay, width and pitch shift are left as they were (they cannot be measured reliably from a single vocal).");
    prog (1, "Done");
    return res;
}
} // namespace vm
