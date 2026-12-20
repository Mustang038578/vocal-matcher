// VocalMatcherTests — command-line tests for the engine that runs inside the plugin.
//   --parity DIR        compare the engine against the prototype's JS renders (Tests/parity/js-render.js)
//   --pitch             Auto-Tune / shifter / formant accuracy on synthetic voices
//   --realtime          block-size invariance, automation stress (NaN/Inf), bypass, latency
//   --stress            sample rates 22.05-192 kHz, hostile input, 0..4096 blocks, re-prepare, toggling, sweeps
//   --modules           saturator oversampling (aliasing), extra EQ bells, noise gate
//   --automix [FILE [STYLE CHAR FX]]  Auto Mix tests, or the decisions for one file (style 0-5, 0..1, 0..1)
//   --studio            standalone studio engine: monitoring, recording, latency alignment, playback = export, mixer, RT safety
//   --refpreset [FILE]  preset from a reference alone (modelled vocal, hard-tune detection), or the result for one file
//   --beat [FILE]       beat analysis tests (synthetic beats of known tempo / key), or the analysis of one file
//   --presets           every preset x variant: finite output, peaks under the ceiling
//   --bench             CPU cost with every module on
//   --match REF IN [OUT.wav] [intensity]   one-click match between two audio files
//   --vocal FILE        shifter / Auto-Tune accuracy on a vocal file (CI uses test-audio/my_vocal.flac)
//   --pitchreport [FILE] detailed pitch-engine measurements (no pass/fail)
//   --all DIR [VOCAL]   everything except --match
#include <juce_audio_formats/juce_audio_formats.h>
#include "dsp/Engine.h"
#include "core/Analysis.h"
#include "core/AutoMix.h"
#include "core/Beat.h"
#include "core/Studio.h"
#include "core/Match.h"
#include "core/RefPreset.h"
#include "core/Params.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <thread>

using namespace vm;

// Allocation counter for the real-time checks (only counts on the thread that enables it).
static thread_local bool gCountAllocs = false;
static std::atomic<long> gAllocs { 0 };
void* operator new (std::size_t sz)
{
    if (gCountAllocs) ++gAllocs;
    if (void* p = std::malloc (sz ? sz : 1)) return p;
    throw std::bad_alloc();
}
void* operator new[] (std::size_t sz) { return operator new (sz); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

static int failures = 0;
static void check (bool ok, const std::string& what)
{
    std::cout << (ok ? "  PASS  " : "  FAIL  ") << what << "\n";
    if (! ok) ++failures;
}

static std::vector<float> readF32 (const std::string& path)
{
    std::ifstream f (path, std::ios::binary);
    std::vector<char> bytes ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char>());
    std::vector<float> v (bytes.size() / 4);
    std::memcpy (v.data(), bytes.data(), v.size() * 4);
    return v;
}

static ParamSet presetForTest (int pi, int variant, bool noPitch)
{
    ParamSet p = presetValues (pi, variant, defaultParams(), {});
    p[global_tempo] = 140;
    if (noPitch) { p[autotune_on] = 0; p[shifter_pitch] = 0; p[shifter_formant] = 0; p[shifter_wobble] = 0; p[shifter_glide] = 0; }
    return p;
}

static bool loadAudio (const juce::File& f, AudioData& out)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (! r) return false;
    const int len = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 600));
    juce::AudioBuffer<float> b ((int) std::min (2u, r->numChannels), len);
    r->read (&b, 0, len, 0, true, b.getNumChannels() > 1);
    out.sampleRate = r->sampleRate;
    out.channels.clear();
    for (int c = 0; c < b.getNumChannels(); ++c) out.channels.emplace_back (b.getReadPointer (c), b.getReadPointer (c) + len);
    return true;
}

// ---------------------------------------------------------------------------------------------
static void testParity (const std::string& dir)
{
    std::cout << "\n[parity with the prototype JS chain]\n";
    const auto input = readF32 (dir + "/input.f32");
    if (input.empty()) { check (false, "parity data present in " + dir + " (run node Tests/parity/js-render.js " + dir + ")"); return; }
    AudioData in;
    in.sampleRate = 44100;
    in.channels = { input };
    std::ifstream man (dir + "/cases.txt");
    std::string line;
    double worst = 0;
    std::string worstCase;
    int count = 0, presetCases = 0;
    while (std::getline (man, line))
    {
        std::istringstream ls (line);
        std::string id, file, kv;
        int variant = 0;
        if (! (ls >> id >> variant >> file)) continue;
        const auto js = readF32 (dir + "/" + file);
        const int pi = presetIndexById (id);
        if (pi < 0) { check (false, "preset " + id + " exists in C++ table"); continue; }
        ParamSet p = presetForTest (pi, variant, true);
        bool extra = false;
        while (ls >> kv)
        {
            const auto eq = kv.find ('=');
            const int idx = paramIndex (kv.substr (0, eq));
            if (idx >= 0) p[(size_t) idx] = sanitize (idx, std::stod (kv.substr (eq + 1)));
            extra = true;
        }
        if (! extra) ++presetCases;
        const AudioData out = renderOffline (in, p, nullptr, nullptr, true);
        double maxDiff = 0, peak = 0;
        if (std::getenv ("VM_PARITY_DEBUG"))
            for (size_t i = 0; i < input.size(); ++i)
                if (std::abs (js[2 * i] - out.channels[0][i]) > 1e-4)
                {
                    std::cout << "    first diff at " << i << ": js " << js[2 * i] << " c++ " << out.channels[0][i] << "\n";
                    for (size_t k = i; k < i + 4; ++k) std::cout << "      " << js[2 * k] << " / " << out.channels[0][k] << "\n";
                    break;
                }
        for (size_t i = 0; i < input.size(); ++i)
            for (int c = 0; c < 2; ++c)
            {
                const double a = js[2 * i + (size_t) c], b = out.channels[(size_t) c][i];
                maxDiff = std::max (maxDiff, std::abs (a - b));
                peak = std::max (peak, std::abs (a));
            }
        const double rel = linToDb (maxDiff / std::max (1e-9, peak));
        if (rel > worst || count == 0) { worst = rel; worstCase = id + ":" + std::to_string (variant); }
        ++count;
        if (rel > -60) check (false, line + " differs from JS: max error " + std::to_string (rel) + " dB re peak");
    }
    check (presetCases == kNumPresets * 3, std::to_string (presetCases) + " preset renders + " + std::to_string (count - presetCases)
                                              + " single-module cases compared (expected " + std::to_string (kNumPresets * 3) + " presets)");
    check (worst <= -60, "worst-case difference vs JS " + std::to_string (worst) + " dB re peak (" + worstCase + "), limit -60 dB");

    // analysis parity on the input
    std::ifstream fi (dir + "/input-features.txt");
    std::vector<double> js;
    double v;
    while (fi >> v) js.push_back (v);
    const Features f = analyze (in, true);
    const double cpp[] = { f.lufs, f.rmsDb, f.peakDb, f.crestDb, f.dynamicsDb, f.centroidHz, f.sibilanceDb, f.sibilancePeakDb, f.medianHz, f.voicedRatio, f.rt60Estimate };
    const char* names[] = { "LUFS", "RMS", "peak", "crest", "dynamics", "centroid", "sibilance", "sibilance p95", "median f0", "voiced ratio", "RT60 est" };
    bool allOk = js.size() == 11 + 24;
    for (int i = 0; i < 11 && allOk; ++i)
    {
        const double tol = 1e-3 * std::max (1.0, std::abs (js[(size_t) i]));
        const bool bothSilent = js[(size_t) i] < -100 && cpp[i] < -100; // numerical noise floor (< -100 dB), not a measurement
        if (! bothSilent && std::abs (cpp[i] - js[(size_t) i]) > tol) { allOk = false; std::cout << "    " << names[i] << " js " << js[(size_t) i] << " c++ " << cpp[i] << "\n"; }
    }
    for (int b = 0; b < 24 && allOk; ++b)
        if (std::abs (f.shapeDb[(size_t) b] - js[(size_t) (11 + b)]) > 1e-3) { allOk = false; std::cout << "    band " << b << " differs\n"; }
    check (allOk, "analysis features identical to JS (LUFS " + std::to_string (f.lufs) + ", f0 " + std::to_string (f.medianHz) + " Hz)");
}

// ---------------------------------------------------------------------------------------------
static std::vector<float> synthVoice (double fs, double seconds, std::function<double (double)> f0, double formantHz = 0, unsigned seed = 1)
{
    // glottal-pulse-like harmonic source through two resonances (a crude vowel), plus breath noise
    std::vector<float> x ((size_t) (fs * seconds));
    std::mt19937 rng (seed);
    std::normal_distribution<double> nd (0, 1);
    double ph = 0;
    Biquad r1 = Biquad::make (BqType::peak, fs, formantHz > 0 ? formantHz : 700, 14, 4);
    Biquad r2 = Biquad::make (BqType::peak, fs, formantHz > 0 ? formantHz * 1.7 : 1200, 10, 4);
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = (double) i / fs;
        ph += 2 * kPi * f0 (t) / fs;
        double v = 0;
        for (int h = 1; h <= 30; ++h) { if (h * f0 (t) > fs * 0.45) break; v += std::sin (h * ph) / h; }
        v = r2.tick (r1.tick (v * 0.1)) + nd (rng) * 0.0005;
        const double env = std::min (1.0, t / 0.05) * std::min (1.0, (seconds - t) / 0.05);
        x[i] = (float) (0.3 * v * env);
    }
    return x;
}

static Features measure (const std::vector<float>& y, double fs, size_t skip)
{
    AudioData d;
    d.sampleRate = fs;
    d.channels = { std::vector<float> (y.begin() + (long) skip, y.end()) };
    return analyze (d, true);
}

static PitchEngine::Stats lastStats;
static std::vector<float> runEngine (const std::vector<float>& x, double fs, ParamSet p, int block = 512)
{
    Engine e;
    e.prepare (fs, block);
    e.snapParams (p.data());
    std::vector<float> l (x), r (x);
    for (size_t pos = 0; pos < x.size(); pos += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, x.size() - pos);
        float* ch[2] = { l.data() + pos, r.data() + pos };
        e.process (ch, 2, n, p.data());
    }
    lastStats = e.pitch.stats;
    return l;
}

static std::string statStr()
{
    const auto& s = lastStats;
    return "grains " + std::to_string (s.grains) + " leftCut " + std::to_string (s.leftCut) + " rightCut " + std::to_string (s.rightCut)
         + " noNext " + std::to_string (s.noNextMark) + " resync " + std::to_string (s.resyncs) + " starts " + std::to_string (s.starts) + " rewinds " + std::to_string (s.rewinds);
}

static double centsOff (double hz, double targetHz) { return 1200 * std::log2 (hz / targetHz); }

struct Track { std::vector<double> hz; std::vector<double> clar; double hop = 0; };
static Track fineTrack (const std::vector<float>& y, double fs, double hopSec = 0.005);
static double pct (std::vector<double> v, double q);
static double levelDb (const std::vector<float>& x, const std::vector<float>& y, double fs, int lat, bool hf);
static bool statsClean() { return lastStats.leftCut == 0 && lastStats.rightCut == 0 && lastStats.resyncs == 0 && lastStats.starts <= 1; }
static std::string statStr();

// Per-frame distance of the output from the nearest semitone (cents), voiced frames only.
static std::vector<double> gridDistances (const std::vector<float>& y, double fs, int lat)
{
    const Track t = fineTrack (std::vector<float> (y.begin() + lat, y.end()), fs);
    std::vector<double> d;
    for (double hz : t.hz)
        if (hz > 0) { const double m = 69 + 12 * std::log2 (hz / 440); d.push_back (100 * std::abs (m - std::round (m))); }
    return d;
}

// Per-frame shift error (cents) of y against x for a shift of st semitones; octave slips of the measurement folded.
static std::vector<double> shiftErrors (const std::vector<float>& x, const std::vector<float>& y, double fs, int lat, double st)
{
    const Track tx = fineTrack (x, fs), ty = fineTrack (std::vector<float> (y.begin() + lat, y.end()), fs);
    std::vector<double> err;
    for (size_t i = 0; i < std::min (tx.hz.size(), ty.hz.size()); ++i)
        if (tx.hz[i] > 0 && ty.hz[i] > 0)
        {
            double e = 1200 * std::log2 (ty.hz[i] / tx.hz[i]) - st * 100;
            if (std::abs (e - 1200) < 100) e -= 1200; else if (std::abs (e + 1200) < 100) e += 1200;
            err.push_back (std::abs (e));
        }
    return err;
}
static double fracAbove (const std::vector<double>& v, double lim)
{
    return v.empty() ? 1.0 : (double) std::count_if (v.begin(), v.end(), [lim] (double e) { return e > lim; }) / (double) v.size();
}

static void testPitch()
{
    std::cout << "\n[pitch engine]\n";
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        const std::string tag = " @" + std::to_string ((int) fs) + " Hz";
        ParamSet base = defaultParams();
        base[eq_on] = 0; base[deess_on] = 0; base[comp_on] = 0; base[sat_on] = 0; base[global_ceiling] = 0;

        // 1) Hard tune: a voice 40 cents sharp of A3 (220 Hz) must land on A3 in C major
        {
            const double f = 220 * std::pow (2.0, 40 / 1200.0);
            auto x = synthVoice (fs, 2.0, [f] (double) { return f; });
            ParamSet p = base;
            p[autotune_on] = 1; p[autotune_retune] = 0; p[autotune_humanize] = 0; p[autotune_amount] = 100;
            p[autotune_key] = 0; p[autotune_scale] = 0;
            const auto F = measure (runEngine (x, fs, p), fs, (size_t) (0.3 * fs));
            const double c = centsOff (F.medianHz, 220);
            check (std::abs (c) < 5, "Auto-Tune pulls +40 ct to A3 (result " + std::to_string (c) + " ct)" + tag);
        }
        // 2) Scale awareness: 20 cents above C#4 in C major must go to C4 or D4 (C# is not in the scale)
        {
            const double f = 261.6256 * std::pow (2.0, 120 / 1200.0);
            auto x = synthVoice (fs, 2.0, [f] (double) { return f; });
            ParamSet p = base;
            p[autotune_on] = 1; p[autotune_retune] = 0; p[autotune_humanize] = 0; p[autotune_key] = 0; p[autotune_scale] = 0;
            const auto F = measure (runEngine (x, fs, p), fs, (size_t) (0.3 * fs));
            const double c = centsOff (F.medianHz, 261.6256 * std::pow (2.0, 2 / 12.0)); // D4 is nearer (80 ct) than C4 (120 ct)
            check (std::abs (c) < 5, "Auto-Tune respects the scale (C#+20ct -> D4, result " + std::to_string (c) + " ct off D4)" + tag);
        }
        // 3) Amount 50 % moves halfway
        {
            const double f = 220 * std::pow (2.0, 40 / 1200.0);
            auto x = synthVoice (fs, 2.0, [f] (double) { return f; });
            ParamSet p = base;
            p[autotune_on] = 1; p[autotune_retune] = 0; p[autotune_humanize] = 0; p[autotune_amount] = 50; p[autotune_scale] = 2;
            const auto F = measure (runEngine (x, fs, p), fs, (size_t) (0.3 * fs));
            const double c = centsOff (F.medianHz, 220);
            check (std::abs (c - 20) < 5, "Auto-Tune amount 50% -> +20 ct (result " + std::to_string (c) + " ct)" + tag);
        }
        // 4) Shifter +7 and -12 semitones
        for (double st : { 7.0, -12.0 })
        {
            auto x = synthVoice (fs, 2.0, [] (double) { return 220.0; });
            ParamSet p = base;
            p[shifter_on] = 1; p[shifter_pitch] = (float) st;
            const auto F = measure (runEngine (x, fs, p), fs, (size_t) (0.3 * fs));
            const double c = centsOff (F.medianHz, 220 * std::pow (2.0, st / 12));
            // the same synthetic voice generated directly at the target pitch, measured the same way
            // (YIN can lock onto the 2nd harmonic when it sits on a formant; this shows whether a
            // reading is the engine or the measurement)
            const double tf = 220 * std::pow (2.0, st / 12);
            const auto N = measure (synthVoice (fs, 2.0, [tf] (double) { return tf; }), fs, (size_t) (0.3 * fs));
            const double cn = centsOff (F.medianHz, N.medianHz);
            check (std::abs (c) < 8 || std::abs (cn) < 8, "Shifter " + std::to_string ((int) st) + " st: " + std::to_string (F.medianHz)
                       + " Hz, a natural voice at the target measures " + std::to_string (N.medianHz) + " Hz (" + std::to_string (cn) + " ct apart)" + tag);
        }
        // 5) Formant shift moves the spectral centroid, not the pitch
        {
            auto x = synthVoice (fs, 2.0, [] (double) { return 180.0; }, 800);
            ParamSet p = base;
            p[shifter_on] = 1; p[shifter_formant] = 0.001f; // engine active, no shift
            const auto F0 = measure (runEngine (x, fs, p), fs, (size_t) (0.3 * fs));
            p[shifter_formant] = 5;
            const auto F1 = measure (runEngine (x, fs, p), fs, (size_t) (0.3 * fs));
            const double pc = centsOff (F1.medianHz, F0.medianHz);
            const double cr = F1.centroidHz / F0.centroidHz;
            check (std::abs (pc) < 8 && cr > 1.12, "Formant +5 st: centroid x" + std::to_string (cr) + ", pitch moved " + std::to_string (pc) + " ct" + tag);
        }
        // 6) Retune speed: 60 ms is slower than 0 ms. The voice moves from 30 ct sharp of A3 to 30 ct flat
        //    of B3, so the needed correction swings from -30 to +30 ct at the note change.
        {
            auto x = synthVoice (fs, 2.0, [] (double t) { return t < 1.0 ? 220.0 * std::pow (2.0, 30 / 1200.0) : 246.94 * std::pow (2.0, -30 / 1200.0); });
            auto run = [&] (double retune)
            {
                ParamSet p = base;
                p[autotune_on] = 1; p[autotune_retune] = (float) retune; p[autotune_humanize] = 0; p[autotune_transition] = 0;
                Engine probe;
                probe.prepare (fs, 512);
                const long lat = probe.getLatencySamples();
                const auto y = runEngine (x, fs, p);
                // output is delayed by the latency; look at 30..130 ms after the note change
                const auto F = measure (std::vector<float> (y.begin() + (long) (1.03 * fs) + lat, y.begin() + (long) (1.13 * fs) + lat), fs, 0);
                return centsOff (F.medianHz, 246.94);
            };
            const double hard = run (0), slow = run (60);
            check (std::abs (hard) < 8 && slow < hard - 5, "Retune 0 ms is corrected at once (" + std::to_string (hard) + " ct), 60 ms lags (" + std::to_string (slow) + " ct)" + tag);
        }
        Engine probe;
        probe.prepare (fs, 512);
        const int lat = probe.getLatencySamples();
        // 7) Hard tune flattens vibrato: +-30 ct at 5.5 Hz plus slow drift must land on the note grid
        {
            auto x = synthVoice (fs, 3.0, [] (double t) { return 196.0 * std::pow (2.0, (30 * std::sin (2 * kPi * 5.5 * t) + 12 * std::sin (2 * kPi * 0.3 * t)) / 1200.0); });
            ParamSet p = base;
            p[autotune_on] = 1; p[autotune_retune] = 0; p[autotune_humanize] = 0; p[autotune_transition] = 0; p[autotune_scale] = 2;
            const auto y = runEngine (x, fs, p);
            const auto d = gridDistances (y, fs, lat);
            check (pct (d, 0.9) < 3 && statsClean(), "Hard tune flattens 5.5 Hz vibrato: 90 % of frames within " + std::to_string (pct (d, 0.9))
                                                         + " ct of the note (input median " + std::to_string (pct (gridDistances (x, fs, 0), 0.5)) + " ct)" + tag);
        }
        // 8) Transparent when active but not shifting: output = input delayed (perfect PSOLA reconstruction)
        {
            auto x = synthVoice (fs, 2.0, [] (double t) { return 150.0 * std::pow (2.0, 40 * std::sin (2 * kPi * 4 * t) / 1200.0); });
            ParamSet p = base;
            p[shifter_on] = 1; p[shifter_formant] = 0.0001f;
            const auto y = runEngine (x, fs, p);
            double se = 0, sx = 0;
            for (size_t i = (size_t) (0.1 * fs); i + (size_t) lat < x.size(); ++i) { const double e = y[i + (size_t) lat] - x[i]; se += e * e; sx += (double) x[i] * x[i]; }
            const double r = 10 * std::log10 (se / sx);
            check (r < -40 && statsClean(), "Engine active with no shift is transparent: residual " + std::to_string (r) + " dB" + tag);
        }
        // 9) Shifter -12..+12 st: pitch error, level and no truncated grains (glitch sources)
        {
            auto x = synthVoice (fs, 2.0, [] (double t) { return 180.0 * std::pow (2.0, 25 * std::sin (2 * kPi * 5 * t) / 1200.0); });
            double worstErr = 0, worstLvl = 0;
            bool clean = true;
            for (double st : { -12.0, -7.0, -3.0, 3.0, 7.0, 12.0 })
            {
                ParamSet p = base;
                p[shifter_on] = 1; p[shifter_pitch] = (float) st;
                const auto y = runEngine (x, fs, p);
                clean = clean && statsClean();
                worstErr = std::max (worstErr, pct (shiftErrors (x, y, fs, lat, st), 0.9));
                worstLvl = std::max (worstLvl, std::abs (levelDb (x, y, fs, lat, false)));
            }
            check (worstErr < 5 && worstLvl < 1.5 && clean, "Shifter -12..+12 st with vibrato: 90 % of frames within " + std::to_string (worstErr)
                                                               + " ct, level within " + std::to_string (worstLvl) + " dB, no truncated grains" + tag);
        }
    }
}

// ---------------------------------------------------------------------------------------------
static void testRealtime()
{
    std::cout << "\n[real-time behaviour]\n";
    const double fs = 48000;
    auto x = synthVoice (fs, 3.0, [] (double t) { return 200 + 30 * std::sin (t * 2); });
    // all modules on
    ParamSet p = presetForTest (presetIndexById ("slayr-rage"), 1, false);
    p[double_on] = 1; p[double_mix] = 40; p[chorus_on] = 1; p[chorus_mix] = 30; p[delay_on] = 1; p[delay_mix] = 20;
    p[reverb_on] = 1; p[reverb_mix] = 20; p[shifter_on] = 1; p[shifter_bitMode] = 1; p[shifter_bitMix] = 30; p[autotune_on] = 1;
    p[gate_on] = 1; p[gate_threshold] = -50; p[eq_lmGain] = -3; p[eq_hmGain] = -2; p[sat_on] = 1; p[sat_drive] = 40;

    const auto ref = runEngine (x, fs, p, 512);
    bool same = true;
    for (int bs : { 1, 7, 64, 333, 2048 })
    {
        const auto y = runEngine (x, fs, p, bs);
        double md = 0;
        for (size_t i = 0; i < x.size(); ++i) md = std::max (md, (double) std::abs (y[i] - ref[i]));
        if (md > 1e-6) { same = false; std::cout << "    block " << bs << " max diff " << md << "\n"; }
    }
    check (same, "output independent of host block size (1, 7, 64, 333, 2048 vs 512)");

    // automation stress: random parameter jumps every block, random block sizes
    {
        Engine e;
        e.prepare (fs, 4096);
        std::mt19937 rng (7);
        ParamSet q = p;
        e.snapParams (q.data());
        std::vector<float> l (x), r (x);
        bool finite = true;
        double peak = 0;
        size_t pos = 0;
        while (pos < x.size())
        {
            const int n = (int) std::min<size_t> (1 + rng() % 1500, x.size() - pos);
            for (int k = 0; k < 6; ++k)
            {
                const int id = (int) (rng() % kNumParams);
                if (id == global_bypass) continue;
                const ParamDef& d = kParams[id];
                q[(size_t) id] = sanitize (id, d.min + (d.max - d.min) * (rng() % 1000) / 999.0);
            }
            q[global_output] = std::min (q[global_output], 6.0f);
            float* ch[2] = { l.data() + pos, r.data() + pos };
            e.process (ch, 2, n, q.data());
            for (int i = 0; i < n; ++i)
            {
                finite = finite && std::isfinite (l[pos + (size_t) i]) && std::isfinite (r[pos + (size_t) i]);
                peak = std::max (peak, (double) std::max (std::abs (l[pos + (size_t) i]), std::abs (r[pos + (size_t) i])));
            }
            pos += (size_t) n;
        }
        check (finite, "random automation of all 75 parameters: no NaN/Inf");
        check (peak <= 1.0, "random automation: output peak " + std::to_string (linToDb (peak)) + " dBFS stays <= 0 dBFS (limiter)");
    }
    // bypass = input delayed by the reported latency, exactly
    {
        Engine e;
        e.prepare (fs, 256);
        ParamSet q = p;
        q[global_bypass] = 1;
        e.snapParams (q.data());
        std::vector<float> l (x), r (x);
        for (size_t pos = 0; pos < x.size(); pos += 256)
        {
            float* ch[2] = { l.data() + pos, r.data() + pos };
            e.process (ch, 2, (int) std::min<size_t> (256, x.size() - pos), q.data());
        }
        const int lat = e.getLatencySamples();
        double md = 0;
        for (size_t i = (size_t) lat; i < x.size(); ++i) md = std::max (md, (double) std::abs (l[i] - x[i - (size_t) lat]));
        check (md < 1e-7, "global bypass = dry input delayed by the reported latency (" + std::to_string (lat) + " samples = "
                              + std::to_string (1000.0 * lat / fs) + " ms)");
    }
    // latency compensation is correct with the pitch engine running: a click comes out at `latency`
    {
        Engine e;
        e.prepare (fs, 512);
        ParamSet q = defaultParams();
        q[eq_on] = 0; q[deess_on] = 0; q[comp_on] = 0; q[sat_on] = 0; q[global_ceiling] = 0;
        e.snapParams (q.data());
        std::vector<float> l (8192, 0.0f), r (8192, 0.0f);
        l[1000] = r[1000] = 0.5f;
        for (size_t pos = 0; pos < l.size(); pos += 512) { float* ch[2] = { l.data() + pos, r.data() + pos }; e.process (ch, 2, 512, q.data()); }
        const auto it = std::max_element (l.begin(), l.end(), [] (float a, float b) { return std::abs (a) < std::abs (b); });
        check ((int) (it - l.begin()) == 1000 + e.getLatencySamples(), "reported latency matches the measured delay");
    }
}

// ---------------------------------------------------------------------------------------------
// Robustness: sample rates, hostile input, odd block sizes, re-prepare, module toggling,
// continuous pitch automation, worst-case block time.
static std::vector<float> hostileInput (double fs, double seconds, unsigned seed)
{
    std::vector<float> x ((size_t) (fs * seconds));
    std::mt19937 rng (seed);
    std::normal_distribution<double> nd (0, 1);
    const auto voice = synthVoice (fs, seconds, [] (double t) { return 140 * std::pow (2.0, (300 * std::sin (t * 1.3) + 40 * std::sin (t * 33)) / 1200.0); });
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = (double) i / fs;
        const int seg = (int) (t / 0.25) % 8;
        double v = 0;
        switch (seg)
        {
            case 0: v = voice[i]; break;                                   // voice with wide vibrato
            case 1: v = 0; break;                                          // digital silence
            case 2: v = 1e-30 * nd (rng); break;                           // denormal-range noise
            case 3: v = std::fmod (t * 97.0, 1.0) < 0.5 ? 1.0 : -1.0; break; // full-scale square
            case 4: v = 0.7; break;                                        // DC
            case 5: v = nd (rng) * 0.5; break;                             // loud noise
            case 6: v = voice[i] * 3.0; break;                             // clipped-level voice
            default: v = std::sin (2 * kPi * 1000 * t) * 0.9 + voice[i]; break;
        }
        x[i] = (float) clampv (v, -1.0, 1.0);
    }
    return x;
}

static void testStress()
{
    std::cout << "\n[robustness]\n";
    ParamSet all = presetForTest (presetIndexById ("slayr-rage"), 2, false);
    all[double_on] = 1; all[chorus_on] = 1; all[delay_on] = 1; all[reverb_on] = 1; all[shifter_on] = 1; all[shifter_bitMode] = 1;
    all[autotune_on] = 1; all[shifter_pitch] = 5; all[shifter_formant] = 3; all[shifter_wobble] = 1;
    all[gate_on] = 1; all[eq_lmGain] = -4; all[eq_hmGain] = -3; all[sat_on] = 1; all[sat_drive] = 60;
    for (double fs : { 22050.0, 32000.0, 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 })
    {
        const auto x = hostileInput (fs, 2.0, (unsigned) fs);
        Engine e;
        e.prepare (fs, 4096);
        e.snapParams (all.data());
        std::vector<float> l (x), r (x);
        std::mt19937 rng (3);
        bool finite = true;
        double peak = 0, worstBlock = 0;
        size_t pos = 0;
        int blocks = 0;
        while (pos < x.size())
        {
            const int n = (int) std::min<size_t> (rng() % 4 == 0 ? 0 : 1 + rng() % 4096, x.size() - pos);
            float* ch[2] = { l.data() + pos, r.data() + pos };
            const auto t0 = std::chrono::steady_clock::now();
            e.process (ch, 2, n, all.data());
            const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            if (n > 64) worstBlock = std::max (worstBlock, sec / (n / fs));
            for (int i = 0; i < n; ++i)
            {
                finite = finite && std::isfinite (l[pos + (size_t) i]) && std::isfinite (r[pos + (size_t) i]);
                peak = std::max (peak, (double) std::max (std::abs (l[pos + (size_t) i]), std::abs (r[pos + (size_t) i])));
            }
            pos += (size_t) n;
            ++blocks;
        }
        const auto& st = e.pitch.stats;
        const bool clean = st.leftCut == 0 && st.rightCut == 0 && st.resyncs == 0;
        check (finite && peak <= 1.0 && clean && worstBlock < 1.0,
               "@" + std::to_string ((int) fs) + " Hz, everything on, voice/silence/denormals/square/DC/noise, " + std::to_string (blocks)
                   + " blocks of 0..4096: finite, peak " + std::to_string (linToDb (peak)) + " dBFS, worst block " + std::to_string (100 * worstBlock)
                   + " % of real time, grains " + std::to_string (st.grains) + " (cuts " + std::to_string (st.leftCut + st.rightCut) + ", resyncs " + std::to_string (st.resyncs) + ")");
    }
    // re-prepare at another rate in the middle of a stream (hosts do this), mono processing
    {
        Engine e;
        bool finite = true;
        for (double fs : { 44100.0, 96000.0, 48000.0, 22050.0 })
        {
            e.prepare (fs, 512);
            const auto x = hostileInput (fs, 0.6, 5);
            std::vector<float> m (x);
            for (size_t pos = 0; pos < m.size(); pos += 300)
            {
                float* ch[1] = { m.data() + pos };
                e.process (ch, 1, (int) std::min<size_t> (300, m.size() - pos), all.data());
            }
            for (float v : m) finite = finite && std::isfinite (v);
        }
        check (finite, "re-prepare at 44.1 / 96 / 48 / 22.05 kHz mid-stream, mono: finite output");
    }
    // toggling Auto-Tune and the shifter on and off rapidly: no NaN, no step larger than the signal allows
    {
        const double fs = 48000;
        const auto x = synthVoice (fs, 3.0, [] (double t) { return 180 * std::pow (2.0, 50 * std::sin (t * 6) / 1200.0); });
        ParamSet q = defaultParams();
        q[eq_on] = 0; q[deess_on] = 0; q[comp_on] = 0; q[sat_on] = 0; q[global_ceiling] = 0;
        Engine e;
        e.prepare (fs, 256);
        e.snapParams (q.data());
        std::vector<float> l (x), r (x);
        double maxStepIn = 0, maxStepOut = 0;
        for (size_t i = 1; i < x.size(); ++i) maxStepIn = std::max (maxStepIn, (double) std::abs (x[i] - x[i - 1]));
        int k = 0;
        for (size_t pos = 0; pos < x.size(); pos += 256, ++k)
        {
            q[autotune_on] = (float) ((k / 7) % 2);
            q[shifter_on] = (float) ((k / 11) % 2);
            q[shifter_pitch] = (float) ((k / 5) % 2 ? 7 : -5);
            float* ch[2] = { l.data() + pos, r.data() + pos };
            e.process (ch, 2, (int) std::min<size_t> (256, x.size() - pos), q.data());
        }
        for (size_t i = 1; i < l.size(); ++i) maxStepOut = std::max (maxStepOut, (double) std::abs (l[i] - l[i - 1]));
        const auto& st = e.pitch.stats;
        check (maxStepOut < 2.5 * maxStepIn && st.leftCut == 0 && st.rightCut == 0 && st.resyncs == 0,
               "Auto-Tune / shifter toggled every 37-59 ms: largest sample step " + std::to_string (maxStepOut) + " (input " + std::to_string (maxStepIn)
                   + "), engine starts " + std::to_string (st.starts));
    }
    // continuous pitch automation -12..+12 st and formant sweep: no jumps
    {
        const double fs = 48000;
        const auto x = synthVoice (fs, 4.0, [] (double) { return 160.0; });
        ParamSet q = defaultParams();
        q[eq_on] = 0; q[deess_on] = 0; q[comp_on] = 0; q[sat_on] = 0; q[global_ceiling] = 0;
        q[shifter_on] = 1;
        Engine e;
        e.prepare (fs, 128);
        e.snapParams (q.data());
        std::vector<float> l (x), r (x);
        double maxStepIn = 0, maxStepOut = 0;
        for (size_t i = 1; i < x.size(); ++i) maxStepIn = std::max (maxStepIn, (double) std::abs (x[i] - x[i - 1]));
        for (size_t pos = 0; pos < x.size(); pos += 128)
        {
            const double t = (double) pos / fs;
            q[shifter_pitch] = (float) (12 * std::sin (2 * kPi * t / 4.0));
            q[shifter_formant] = (float) (6 * std::sin (2 * kPi * t / 1.7));
            float* ch[2] = { l.data() + pos, r.data() + pos };
            e.process (ch, 2, (int) std::min<size_t> (128, x.size() - pos), q.data());
        }
        for (size_t i = (size_t) fs / 10; i < l.size(); ++i) maxStepOut = std::max (maxStepOut, (double) std::abs (l[i] - l[i - 1]));
        const auto& st = e.pitch.stats;
        check (maxStepOut < 3.0 * maxStepIn && st.leftCut == 0 && st.rightCut == 0 && st.resyncs == 0,
               "pitch swept -12..+12 st with formant -6..+6 st: largest sample step " + std::to_string (maxStepOut) + " (input " + std::to_string (maxStepIn) + "), no truncated grains");
    }
}

// ---------------------------------------------------------------------------------------------

// ---------------------------------------------------------------------------------------------
// C++-only modules: oversampled saturator, extra EQ bells, noise gate.
static ParamSet allModulesOff()
{
    ParamSet p = defaultParams();
    for (int id : { autotune_on, shifter_on, eq_on, deess_on, comp_on, sat_on, double_on, chorus_on, delay_on, reverb_on, gate_on }) p[(size_t) id] = 0;
    return p;
}

static std::vector<float> renderMono (const std::vector<float>& x, double fs, const ParamSet& p, bool compat, int* latOut = nullptr)
{
    Engine e;
    e.setPrototypeCompat (compat);
    e.prepare (fs, 512);
    e.snapParams (p.data());
    if (latOut) *latOut = e.getLatencySamples();
    std::vector<float> l (x), r (x);
    for (size_t pos = 0; pos < x.size(); pos += 512)
    {
        const int n = (int) std::min ((size_t) 512, x.size() - pos);
        float* ch[2] = { l.data() + pos, r.data() + pos };
        e.process (ch, 2, n, p.data());
    }
    return l;
}

/** Hann-windowed single-bin DFT magnitude (linear) of y[start, start + len) at frequency f. */
static double binMag (const std::vector<float>& y, size_t start, size_t len, double fs, double f)
{
    double re = 0, im = 0;
    for (size_t i = 0; i < len; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2 * kPi * (double) i / (double) len);
        const double ph = 2 * kPi * f * (double) i / fs;
        re += w * y[start + i] * std::cos (ph);
        im -= w * y[start + i] * std::sin (ph);
    }
    return std::sqrt (re * re + im * im) / (0.25 * (double) len);
}

static void testModules()
{
    std::cout << "\n[saturator oversampling, extra EQ bells, noise gate]\n";
    const double fs = 48000;

    // 1. aliasing: 7 kHz sine, heavy drive. Odd harmonics above Nyquist fold back to non-harmonic
    //    frequencies; measure their summed level relative to the fundamental.
    {
        const double f = 7000;
        std::vector<float> x ((size_t) fs * 2);
        for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (0.5 * std::sin (2 * kPi * f * (double) i / fs));
        for (int ch : { 0, 2 })
        {
            ParamSet p = allModulesOff();
            p[sat_on] = 1; p[sat_drive] = 100; p[sat_mix] = 100; p[sat_tone] = 0; p[sat_character] = (float) ch;
            double res[2] {};
            for (int compat = 0; compat < 2; ++compat)
            {
                const auto y = renderMono (x, fs, p, compat == 1);
                const size_t st = (size_t) fs / 2, len = (size_t) fs;
                const double fund = binMag (y, st, len, fs, f);
                double alias = 0;
                for (int k = 3; k <= 61; k += 2)
                {
                    double g = std::fmod (k * f, fs);
                    if (g > fs / 2) g = fs - g;
                    if (std::abs (g - f) < 1 || std::abs (g - 3 * f) < 1) continue; // folds onto a real harmonic
                    const double m = binMag (y, st, len, fs, g);
                    alias += m * m;
                }
                res[compat] = 10 * std::log10 (alias / (fund * fund) + 1e-30);
            }
            const char* name = ch == 0 ? "tape" : "hard";
            std::cout << "    " << name << ": aliasing " << res[1] << " dB (no oversampling) -> " << res[0] << " dB (oversampled)\n";
            check (res[0] < res[1] - 12, std::string ("saturator ") + name + " drive 100%: oversampling lowers aliasing by > 12 dB");
        }
    }

    // 2. the saturator keeps the chain aligned: drive 0 = pure delay by the reported latency,
    //    and switching it on / off does not shift timing
    {
        std::mt19937 rng (5);
        std::normal_distribution<float> nd (0.0f, 0.1f);
        std::vector<float> x ((size_t) fs);
        for (auto& v : x) v = nd (rng);
        ParamSet p = allModulesOff();
        p[sat_on] = 1; p[sat_drive] = 0;
        int lat = 0;
        const auto y = renderMono (x, fs, p, false, &lat);
        double err = 0;
        for (size_t i = (size_t) lat; i < x.size(); ++i) err = std::max (err, (double) std::abs (y[i] - x[i - (size_t) lat]));
        p[sat_on] = 0;
        const auto y0 = renderMono (x, fs, p, false);
        double err0 = 0;
        for (size_t i = (size_t) lat; i < x.size(); ++i) err0 = std::max (err0, (double) std::abs (y0[i] - x[i - (size_t) lat]));
        check (err < 1e-6 && err0 < 1e-6, "saturator on at drive 0 and off are both a pure delay of the reported latency (" + std::to_string (lat) + " samples)");
    }

    // 2b. toggling the saturator, gate and bells while a voice plays: no sample steps beyond the signal's own
    {
        const auto x = synthVoice (fs, 3.0, [] (double t) { return 190 + 20 * std::sin (t * 3); });
        ParamSet q = allModulesOff();
        q[sat_drive] = 60; q[sat_mix] = 70; q[gate_threshold] = -40; q[eq_on] = 1; q[eq_hpf] = 20; q[global_ceiling] = 0;
        Engine e;
        e.prepare (fs, 256);
        e.snapParams (q.data());
        std::vector<float> l (x), r (x);
        double maxStepIn = 0, maxStepOut = 0;
        for (size_t i = 1; i < x.size(); ++i) maxStepIn = std::max (maxStepIn, (double) std::abs (x[i] - x[i - 1]));
        int k = 0;
        for (size_t pos = 0; pos < x.size(); pos += 256, ++k)
        {
            q[sat_on] = (float) ((k / 7) % 2);
            q[gate_on] = (float) ((k / 9) % 2);
            q[eq_lmGain] = (k / 5) % 2 ? -8.0f : 0.0f;
            q[eq_hmGain] = (k / 6) % 2 ? 6.0f : 0.0f;
            float* ch[2] = { l.data() + pos, r.data() + pos };
            e.process (ch, 2, (int) std::min<size_t> (256, x.size() - pos), q.data());
        }
        bool finite = true;
        for (size_t i = 1; i < l.size(); ++i) { maxStepOut = std::max (maxStepOut, (double) std::abs (l[i] - l[i - 1])); finite = finite && std::isfinite (l[i]); }
        check (finite && maxStepOut < 2.0 * maxStepIn, "saturator / gate / bells toggled every 27-48 ms: largest step " + std::to_string (maxStepOut)
                                                          + " (input " + std::to_string (maxStepIn) + ")");
    }

    // 3. extra EQ bells: measured response of the engine equals the drawn curve (eqCurveDb)
    {
        std::vector<float> imp ((size_t) fs, 0.0f);
        imp[0] = 0.25f;
        ParamSet p = allModulesOff();
        p[eq_on] = 1; p[eq_hpf] = 20; p[eq_lpf] = 20000;
        p[eq_lmGain] = -6; p[eq_lmFreq] = 300; p[eq_lmQ] = 1.5;
        p[eq_hmGain] = 4; p[eq_hmFreq] = 3500; p[eq_hmQ] = 3;
        int lat = 0;
        const auto y = renderMono (imp, fs, p, false, &lat);
        const std::vector<double> fr { 100, 300, 1000, 3500, 8000 };
        const auto want = eqCurveDb (p, fs, fr);
        double worst = 0;
        for (size_t k = 0; k < fr.size(); ++k)
        {
            double re = 0, im = 0;
            for (size_t i = (size_t) lat; i < y.size(); ++i)
            {
                const double ph = 2 * kPi * fr[k] * (double) (i - (size_t) lat) / fs;
                re += y[i] * std::cos (ph); im -= y[i] * std::sin (ph);
            }
            const double got = 20 * std::log10 (std::sqrt (re * re + im * im) / 0.25);
            worst = std::max (worst, std::abs (got - want[k]));
        }
        check (std::abs (want[1] + 6) < 0.3 && std::abs (want[3] - 4) < 0.3 && worst < 0.05,
               "low-mid -6 dB @ 300 Hz and harsh +4 dB @ 3.5 kHz: engine matches the curve within " + std::to_string (worst) + " dB");
    }

    // 4. noise gate: quiet noise is turned down by the range, the voice passes unchanged
    {
        std::mt19937 rng (9);
        std::normal_distribution<float> nd (0.0f, 1.0f);
        std::vector<float> x ((size_t) fs * 3, 0.0f);
        const double noiseAmp = dbToLin (-70), toneAmp = dbToLin (-20);
        for (size_t i = 0; i < x.size(); ++i)
        {
            const double t = (double) i / fs;
            x[i] = (float) (noiseAmp * nd (rng) + (t >= 1.0 && t < 2.0 ? toneAmp * std::sin (2 * kPi * 220 * t) : 0.0));
        }
        ParamSet p = allModulesOff();
        p[gate_on] = 1; p[gate_threshold] = -50; p[gate_range] = 30; p[gate_release] = 100;
        int lat = 0;
        const auto y = renderMono (x, fs, p, false, &lat);
        auto rmsDb = [&] (const std::vector<float>& v, double t0, double t1, int off)
        {
            double s = 0; size_t n = 0;
            for (size_t i = (size_t) (t0 * fs) + (size_t) off; i < (size_t) (t1 * fs) + (size_t) off && i < v.size(); ++i) { s += v[i] * v[i]; ++n; }
            return 10 * std::log10 (s / (double) std::max<size_t> (1, n) + 1e-30);
        };
        const double noiseRed = rmsDb (x, 0.5, 0.95, 0) - rmsDb (y, 0.5, 0.95, lat);
        const double toneDiff = rmsDb (y, 1.05, 1.95, lat) - rmsDb (x, 1.05, 1.95, 0);
        const double tailRed = rmsDb (x, 2.4, 2.95, 0) - rmsDb (y, 2.4, 2.95, lat);
        check (std::abs (noiseRed - 30) < 1.0 && std::abs (tailRed - 30) < 1.0,
               "gate turns -70 dB noise down by its 30 dB range (" + std::to_string (noiseRed) + " / " + std::to_string (tailRed) + " dB)");
        check (std::abs (toneDiff) < 0.1, "gate passes the -20 dB voice unchanged (" + std::to_string (toneDiff) + " dB)");
        // clicks: content above 8 kHz (a 220 Hz tone has none; a hard gain step would put about
        // half the tone amplitude there)
        // half the tone amplitude there). Same tone bursts with 10 ms fades and no noise floor, so only the gate's own transients count.
        std::vector<float> x2 (x.size());
        for (size_t i = 0; i < x.size(); ++i)
        {
            const double t = (double) i / fs;
            const double fade = t < 1.0 || t >= 2.0 ? 0.0 : std::min (1.0, std::min (t - 1.0, 2.0 - t) / 0.01); // 10 ms ramps: a click-free input
            x2[i] = (float) (fade * toneAmp * std::sin (2 * kPi * 220 * t));
        }
        const auto y2 = renderMono (x2, fs, p, false);
        Biquad hp = Biquad::make (BqType::hp, fs, 8000, 0, 0.707);
        double hfPeak = 0;
        for (size_t i = 0; i < y2.size(); ++i) { const double v = hp.tick (y2[i]); if (i > (size_t) (0.05 * fs)) hfPeak = std::max (hfPeak, std::abs (v)); }
        Biquad hpx = Biquad::make (BqType::hp, fs, 8000, 0, 0.707);
        double hfIn = 0;
        for (size_t i = 0; i < x2.size(); ++i) hfIn = std::max (hfIn, std::abs (hpx.tick (x2[i])));
        const double clickDb = linToDb (hfPeak / toneAmp), inDb = linToDb (hfIn / toneAmp);
        check (clickDb < inDb + 1, "gate opens and closes without clicks (HF transients " + std::to_string (clickDb) + " dB re the voice, input "
                                      + std::to_string (inDb) + " dB)");
    }
}


// ---------------------------------------------------------------------------------------------
// Auto Mix: decisions follow the measurements (cases with a known answer), the closed loop meets
// its targets, the result is deterministic, locks and intensity are honoured.
static AudioData phrasedVoice (double fs, double noiseDb, unsigned seed, std::function<void (std::vector<float>&)> colour = {})
{
    // 8 s: four 1.4 s phrases on a melody, 0.6 s pauses, optional steady noise floor
    auto x = synthVoice (fs, 8.0, [] (double t) { const double notes[] = { 196, 220, 247, 220, 262, 247, 196, 175 }; return notes[(int) (t * 1.0) % 8]; }, 1000, seed); // formants at 1 and 1.7 kHz
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = std::fmod ((double) i / fs, 2.0);
        const double g = t < 1.4 ? std::min (1.0, std::min (t, 1.4 - t) / 0.03) : 0.0;
        x[i] *= (float) g;
    }
    if (colour) colour (x);
    if (noiseDb > -150)
    {
        std::mt19937 rng (seed + 100);
        std::normal_distribution<float> nd (0.0f, (float) dbToLin (noiseDb));
        for (auto& v : x) v += nd (rng);
    }
    AudioData a;
    a.sampleRate = fs;
    a.channels = { x };
    return a;
}

static void addPeak (std::vector<float>& x, double fs, double f, double db, double q)
{
    Biquad b = Biquad::make (BqType::peak, fs, f, db, q);
    for (auto& v : x) v = (float) b.tick (v);
}

static void testAutoMix (const std::string& vocalFile)
{
    std::cout << "\n[Auto Mix]\n";
    const double fs = 48000;
    const ParamSet cur = presetValues (presetIndexById ("default-match"), 1, defaultParams(), {});
    AutoMixSettings set;
    auto run = [&] (const AudioData& a, const AutoMixSettings& st, const LockSet& lk = {}) { return runAutoMix (a, cur, lk, st); };

    const auto clean = phrasedVoice (fs, -200, 3);
    const auto r0 = run (clean, set);
    check (r0.ok, "runs on a synthetic phrased vocal" + (r0.ok ? std::string() : ": " + r0.error));
    if (! r0.ok) return;
    for (auto& n : r0.notes) std::cout << "      " << n << "\n";
    const auto r0b = run (clean, set);
    check (r0b.params == r0.params, "deterministic: the same vocal gives the same settings");

    // closed loop met its targets
    const double grTarget = 6.0 * (0.6 + 0.8 * set.character);
    check (std::abs (r0.stats.avgCompGrDb - grTarget) < 1.5,
           "compressor gain reduction on the singing " + std::to_string (r0.stats.avgCompGrDb) + " dB (target " + std::to_string (grTarget) + " dB)");
    check (std::abs (r0.after.lufs - r0.lufsTarget) < 1.0, "output loudness " + std::to_string (r0.after.lufs) + " LUFS (target -18)");
    check (r0.after.truePeakDb < 0.0, "true peak " + std::to_string (r0.after.truePeakDb) + " dBTP below 0");

    // gate follows the noise floor
    const auto noisy = phrasedVoice (fs, -55, 3);
    const auto rn = run (noisy, set);
    check (rn.ok && rn.params[gate_on] > 0.5 && r0.params[gate_on] < 0.5,
           "gate on for a -55 dBFS noise floor (measured " + std::to_string (rn.before.noiseFloorDb) + " dBFS), off for a clean recording");
    // pause average includes the 30 ms hold and the 150 ms release after each phrase (0.6 s pauses)
    check (rn.ok && rn.stats.idleGateGrDb > 0.6 * rn.params[gate_range] && rn.stats.avgGateGrDb < 1.0,
           "gate closes in the pauses (" + std::to_string (rn.stats.idleGateGrDb) + " dB) and stays open on the singing (" + std::to_string (rn.stats.avgGateGrDb) + " dB)");

    // mud bump at 350 Hz is found and cut near its frequency; a clean vocal gets a smaller cut
    const auto muddy = phrasedVoice (fs, -200, 3, [&] (std::vector<float>& x) { addPeak (x, fs, 350, 9, 1.5); });
    const auto rm = run (muddy, set);
    check (rm.ok && rm.params[eq_lmGain] < -1.5 && std::abs (std::log2 (rm.params[eq_lmFreq] / 350.0)) < 0.34 && rm.params[eq_lmGain] < r0.params[eq_lmGain] - 1,
           "+9 dB bump at 350 Hz: low-mid cut " + std::to_string (rm.params[eq_lmGain]) + " dB at " + std::to_string (rm.params[eq_lmFreq]) + " Hz (clean vocal "
               + std::to_string (r0.params[eq_lmGain]) + " dB)");

    // narrow resonance at 3.2 kHz
    const auto harsh = phrasedVoice (fs, -200, 3, [&] (std::vector<float>& x) { addPeak (x, fs, 3200, 9, 6); });
    const auto rh = run (harsh, set);
    check (rh.ok && rh.params[eq_hmGain] < -1.5 && std::abs (std::log2 (rh.params[eq_hmFreq] / 3200.0)) < 0.17,
           "+9 dB resonance at 3.2 kHz: harsh cut " + std::to_string (rh.params[eq_hmGain]) + " dB at " + std::to_string (rh.params[eq_hmFreq]) + " Hz");

    // sibilance: noise bursts at 7 kHz raise the de-esser amount and set its frequency
    const auto sibil = phrasedVoice (fs, -200, 3, [&] (std::vector<float>& x)
    {
        std::mt19937 rng (77);
        std::normal_distribution<double> nd (0, 1);
        Biquad bp = Biquad::make (BqType::bp, fs, 7000, 0, 2);
        for (size_t i = 0; i < x.size(); ++i)
        {
            const double t = std::fmod ((double) i / fs, 2.0);
            const double burst = (t > 1.15 && t < 1.35) ? 0.25 : 0.0;
            x[i] += (float) (bp.tick (nd (rng)) * burst);
        }
    });
    const auto rs = run (sibil, set);
    check (rs.ok && rs.params[deess_amount] > r0.params[deess_amount] + 10 && std::abs (std::log2 (rs.params[deess_freq] / 7000.0)) < 0.34,
           "sibilant bursts at 7 kHz: de-esser " + std::to_string (rs.params[deess_amount]) + " % at " + std::to_string (rs.params[deess_freq])
               + " Hz (clean vocal " + std::to_string (r0.params[deess_amount]) + " %)");

    // styles, character, effects
    AutoMixSettings nat = set, trap = set;
    nat.style = kStyleNatural; nat.effects = 0;
    trap.style = kStyleTrap; trap.character = 1;
    const auto rNat = run (clean, nat), rTrap = run (clean, trap);
    check (rNat.ok && rTrap.ok && rTrap.params[comp_ratio] > rNat.params[comp_ratio] + 2 && rTrap.params[sat_drive] > 20 && rNat.params[sat_on] < 0.5,
           "Trap at full character compresses harder and saturates; Natural does not saturate");
    check (rNat.ok && rNat.params[reverb_on] < 0.5 && rNat.params[delay_on] < 0.5 && rNat.params[double_on] < 0.5, "Effects 0 %: no reverb, delay or doubler");
    check (rTrap.ok && rTrap.params[reverb_on] > 0.5 && rTrap.params[delay_on] > 0.5, "Trap at Effects 50 %: reverb and delay on");

    // locks and intensity
    LockSet lk;
    lk.set (comp_threshold); lk.set (eq_hpf);
    const auto rl = run (clean, set, lk);
    check (rl.ok && rl.params[comp_threshold] == cur[comp_threshold] && rl.params[eq_hpf] == cur[eq_hpf], "locked parameters are not changed");
    AutoMixSettings zero = set;
    zero.intensity = 0;
    const auto rz = run (clean, zero);
    check (rz.ok && rz.params == cur, "intensity 0 % leaves every setting as it was");
    AutoMixSettings half = set;
    half.intensity = 50;
    const auto rh50 = run (clean, half);
    check (rh50.ok && std::abs (rh50.params[comp_threshold] - 0.5 * (cur[comp_threshold] + rh50.proposed[comp_threshold])) < 0.01,
           "intensity 50 % lands half-way between the old and the proposed settings");

    // silent input
    AudioData silent;
    silent.sampleRate = fs;
    silent.channels = { std::vector<float> ((size_t) fs * 2, 0.0f) };
    const auto rsil = run (silent, set);
    check (! rsil.ok && ! rsil.error.empty(), "silent input is refused with a message");

    if (! vocalFile.empty())
    {
        AudioData v;
        if (loadAudio (juce::File (vocalFile), v))
        {
            const auto rv = run (v, set);
            check (rv.ok && std::abs (rv.after.lufs + 18) < 1.0 && std::abs (rv.stats.avgCompGrDb - grTarget) < 2.0,
                   "test vocal (synthetic file): " + std::to_string (rv.after.lufs) + " LUFS, comp GR " + std::to_string (rv.stats.avgCompGrDb) + " dB, " + std::to_string (rv.passes) + " passes");
        }
    }
}

static void autoMixReport (const std::string& file, int style, double character, double effects)
{
    AudioData v;
    if (! loadAudio (juce::File (file), v)) { std::cout << "cannot read " << file << "\n"; return; }
    AutoMixSettings st;
    st.style = style; st.character = character; st.effects = effects;
    const auto r = runAutoMix (v, defaultParams(), {}, st);
    if (! r.ok) { std::cout << "Auto Mix failed: " << r.error << "\n"; return; }
    for (auto& n : r.notes) std::cout << "  " << n << "\n";
    std::cout << "  settings:\n";
    for (int i = 0; i < kNumParams; ++i)
        if (r.params[(size_t) i] != defaultParams()[(size_t) i]) std::cout << "    " << kParams[i].id << " = " << formatValue (i, r.params[(size_t) i]) << "\n";
}

// ---------------------------------------------------------------------------------------------
// Synthetic beats with a known tempo and key: kick on every beat, snare on 2 and 4, hats on 8ths,
// one chord per bar (3 harmonics per note) and a bass on the chord root. Deterministic.
struct SynthBeatSpec
{
    double bpm = 120, seconds = 20, fs = 44100;
    std::vector<std::vector<int>> chords; // MIDI notes per bar, first = root
    double kick = 0.7, snare = 0.25, hats = 0.08, chordAmp = 0.06, bassAmp = 0.18;
    double hatsHpf = 6000;
    unsigned seed = 7;
};

static AudioData synthBeat (const SynthBeatSpec& s)
{
    AudioData a;
    a.sampleRate = s.fs;
    const size_t n = (size_t) (s.seconds * s.fs);
    std::vector<float> y (n, 0.0f);
    std::mt19937 rng (s.seed);
    std::uniform_real_distribution<double> U (-1, 1);
    const double beat = 60.0 / s.bpm;
    auto hz = [] (int midi) { return 440.0 * std::pow (2.0, (midi - 69) / 12.0); };
    const int beats = (int) (s.seconds / beat) + 1;
    for (int b = 0; b < beats; ++b)
    {
        const size_t t0 = (size_t) std::lround (b * beat * s.fs);
        // kick: 120 -> 45 Hz sweep
        double ph = 0;
        for (size_t i = 0; i < (size_t) (0.35 * s.fs) && t0 + i < n; ++i)
        {
            const double t = i / s.fs, f = 45 + 75 * std::exp (-t / 0.04);
            ph += 2 * kPi * f / s.fs;
            y[t0 + i] += (float) (s.kick * std::sin (ph) * std::exp (-t / 0.12));
        }
        if (b % 2 == 1)
            for (size_t i = 0; i < (size_t) (0.2 * s.fs) && t0 + i < n; ++i)
            {
                const double t = i / s.fs;
                y[t0 + i] += (float) (s.snare * std::exp (-t / 0.05) * (0.7 * U (rng) + 0.3 * std::sin (2 * kPi * 190 * t)));
            }
        for (int h = 0; h < 2; ++h)
        {
            const size_t th = t0 + (size_t) std::lround (h * beat * 0.5 * s.fs);
            double lp = 0;
            const double c = std::exp (-2 * kPi * s.hatsHpf / s.fs);
            for (size_t i = 0; i < (size_t) (0.05 * s.fs) && th + i < n; ++i)
            {
                const double w = U (rng);
                lp = c * lp + (1 - c) * w;
                y[th + i] += (float) (s.hats * (w - lp) * std::exp (-(i / s.fs) / 0.015));
            }
        }
    }
    if (! s.chords.empty())
    {
        const size_t bar = (size_t) std::lround (4 * beat * s.fs);
        for (size_t i = 0; i < n; ++i)
        {
            const size_t bi = i / bar;
            const auto& ch = s.chords[bi % s.chords.size()];
            const double t = i / s.fs, tb = (double) (i % bar) / s.fs;
            const double env = std::min (1.0, tb / 0.01) * std::min (1.0, (4 * beat - tb) / 0.02);
            double v = 0;
            for (int m : ch)
                for (int h = 1; h <= 3; ++h) v += s.chordAmp / h * std::sin (2 * kPi * hz (m) * h * t);
            v += s.bassAmp * (std::sin (2 * kPi * hz (ch[0] - 24) * t) + 0.3 * std::sin (4 * kPi * hz (ch[0] - 24) * t));
            y[i] += (float) (v * env);
        }
    }
    a.channels = { y, y };
    return a;
}

static const std::vector<std::vector<int>> kAMinorBars = { { 57, 60, 64 }, { 62, 65, 69 }, { 64, 68, 71 }, { 57, 60, 64 } }; // Am Dm E Am
static const std::vector<std::vector<int>> kCMajorBars = { { 60, 64, 67 }, { 65, 69, 72 }, { 67, 71, 74 }, { 60, 64, 67 } }; // C F G C

static std::string beatText (const BeatAnalysis& b)
{
    static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    char buf[256];
    std::snprintf (buf, sizeof buf, "%.2f BPM (alt %.2f, conf %.2f), key %s %s (conf %.2f%s), %.1f LUFS, sub %+.1f dB, air %+.1f dB",
                   b.bpm, b.bpmAlternative, b.tempoConfidence, b.key.key >= 0 ? names[b.key.key] : "-", b.key.scale ? "minor" : "major",
                   b.key.confidence, b.key.reliable ? "" : ", unreliable", b.lufs, b.subDb, b.airDb);
    return buf;
}

static void testBeat()
{
    std::cout << "\n== Beat analysis (synthetic beats; tempo / key are known) ==\n";
    struct Case { double bpm, fs; bool minor; bool octaveOk; };
    for (const Case c : { Case { 90, 44100, true, false }, Case { 128, 48000, false, false }, Case { 140, 44100, true, false }, Case { 75, 44100, true, true }, Case { 174, 96000, false, true } })
    {
        SynthBeatSpec s;
        s.bpm = c.bpm; s.fs = c.fs; s.chords = c.minor ? kAMinorBars : kCMajorBars;
        const auto b = analyzeBeat (synthBeat (s));
        // 75 and 174 BPM are half / double-time ambiguous (8th-note hats at 75 = quarter notes at 150): the
        // true tempo must then be the estimate or its reported alternative.
        const bool tempoOk = std::abs (b.bpm - c.bpm) <= 1.0 || (c.octaveOk && std::abs (b.bpmAlternative - c.bpm) <= 1.0);
        const bool keyOk = b.key.key == (c.minor ? 9 : 0) && b.key.scale == (c.minor ? 1 : 0);
        check (b.valid && tempoOk && keyOk, "beat " + std::to_string ((int) c.bpm) + " BPM " + (c.minor ? "A minor" : "C major") + " @ "
                                                + std::to_string ((int) c.fs) + " Hz: " + beatText (b));
    }
    {   // drums only: tempo, no key claim
        SynthBeatSpec s; s.bpm = 100; s.chords.clear();
        const auto b = analyzeBeat (synthBeat (s));
        check (b.valid && std::abs (b.bpm - 100) <= 1.0, "drums-only 100 BPM: " + beatText (b));
    }
    {   // kick + chords only (no hats / snare): the tempo must still be confident enough for Auto Mix (>= 0.3)
        SynthBeatSpec s; s.bpm = 120; s.fs = 48000; s.snare = 0; s.hats = 0; s.chords = kAMinorBars;
        const auto b = analyzeBeat (synthBeat (s));
        check (b.valid && std::abs (b.bpm - 120) <= 1.0 && b.tempoConfidence >= 0.3, "kick + chords 120 BPM: " + beatText (b));
    }
    {   // with a steady noise floor 30 dB under the peaks (tape hiss / vinyl bed)
        SynthBeatSpec s; s.bpm = 95; s.chords = kAMinorBars;
        auto a = synthBeat (s);
        std::mt19937 rng (5);
        std::normal_distribution<float> nd (0.0f, (float) dbToLin (-36));
        for (auto& c : a.channels) for (auto& v : c) v += nd (rng);
        const auto b = analyzeBeat (a);
        check (b.valid && std::abs (b.bpm - 95) <= 1.0 && b.key.key == 9 && b.key.scale == 1, "95 BPM A minor with a noise bed: " + beatText (b));
    }
    {   // no rhythm: sustained chords, and plain noise -> low tempo confidence (Auto Mix then leaves the tempo alone)
        SynthBeatSpec s; s.bpm = 120; s.kick = 0; s.snare = 0; s.hats = 0; s.chords = { { 57, 60, 64 } };
        const auto b = analyzeBeat (synthBeat (s));
        AudioData nz; nz.sampleRate = 44100;
        std::mt19937 rng (9);
        std::normal_distribution<float> nd (0.0f, 0.1f);
        nz.channels = { std::vector<float> (44100 * 15) };
        for (auto& v : nz.channels[0]) v = nd (rng);
        const auto bn = analyzeBeat (nz);
        check (b.tempoConfidence < 0.3 && bn.tempoConfidence < 0.3, "no rhythm -> low tempo confidence: pad " + beatText (b) + " | noise " + beatText (bn));
    }
    {   // silence / too short are rejected
        AudioData sil; sil.sampleRate = 44100; sil.channels = { std::vector<float> (44100 * 10, 0.0f) };
        AudioData shortA; shortA.sampleRate = 44100; shortA.channels = { std::vector<float> (44100 * 2, 0.1f) };
        check (! analyzeBeat (sil).valid && ! analyzeBeat (shortA).valid, "silent / 2 s beat rejected");
    }
    {   // loudness and spectrum: a beat at a known level
        SynthBeatSpec s; s.bpm = 120; s.chords = kAMinorBars;
        auto a = synthBeat (s);
        const auto b0 = analyzeBeat (a);
        for (auto& ch : a.channels) for (auto& v : ch) v *= 0.5f;
        const auto b1 = analyzeBeat (a);
        check (std::abs ((b0.lufs - b1.lufs) - 6.02) < 0.1 && b0.subDb > 0, "beat LUFS tracks gain (" + std::to_string (b0.lufs - b1.lufs) + " dB for -6.02 dB), sub " + std::to_string (b0.subDb) + " dB");
    }
}

static void beatReport (const std::string& file)
{
    AudioData v;
    if (! loadAudio (juce::File (file), v)) { std::cout << "cannot read " << file << "\n"; return; }
    const auto b = analyzeBeat (v);
    std::cout << (b.valid ? beatText (b) : std::string ("no analysis (silent or shorter than 4 s)")) << "\n";
}

static void testAutoMixBeat()
{
    std::cout << "\n[Auto Mix with a beat]\n";
    const double fs = 48000;
    const ParamSet cur = presetValues (presetIndexById ("default-match"), 1, defaultParams(), {});
    const auto voice = phrasedVoice (fs, -200, 3);
    auto scaled = [] (AudioData a, double db) { for (auto& c : a.channels) for (auto& v : c) v *= (float) dbToLin (db); return a; };

    SynthBeatSpec bs; bs.bpm = 90; bs.fs = fs; bs.chords = kAMinorBars;
    const AudioData beatA = scaled (synthBeat (bs), -6);
    const BeatAnalysis ba = analyzeBeat (beatA);
    check (ba.valid, "beat analysed: " + beatText (ba));
    if (! ba.valid) return;

    AutoMixSettings st;
    st.beat = &ba;
    const auto r = runAutoMix (voice, cur, {}, st);
    check (r.ok && r.usedBeat, "runs with a beat");
    if (! r.ok) return;
    for (auto& n : r.notes) std::cout << "      " << n << "\n";
    check (std::abs (r.after.lufs - ba.lufs) < 1.0, "vocal loudness follows the beat: " + std::to_string (r.after.lufs) + " LUFS (beat " + std::to_string (ba.lufs) + ")");
    check (std::abs (r.params[global_tempo] - ba.bpm) < 0.01, "tempo set from the beat (" + std::to_string (r.params[global_tempo]) + " BPM)");
    check ((int) r.params[autotune_key] == 9 && (int) r.params[autotune_scale] == 1, "key / scale set to A minor from the beat");
    const double pre16 = 60000.0 / ba.bpm / 16, pre8 = 60000.0 / ba.bpm / 8;
    check (r.params[reverb_on] < 0.5 || std::abs (r.params[reverb_predelay] - pre16) < 0.6 || std::abs (r.params[reverb_predelay] - pre8) < 0.6,
           "reverb pre-delay tempo-synced (" + std::to_string (r.params[reverb_predelay]) + " ms)");

    // balance
    for (double bal : { -4.0, 3.0 })
    {
        AutoMixSettings sb = st; sb.balanceDb = bal;
        const auto rb = runAutoMix (voice, cur, {}, sb);
        check (rb.ok && std::abs (rb.after.lufs - (ba.lufs + bal)) < 1.0,
               "balance " + std::to_string ((int) bal) + " dB: vocal " + std::to_string (rb.after.lufs) + " LUFS for beat " + std::to_string (ba.lufs) + " LUFS");
    }

    // intensity 0: nothing changes, tempo / key included
    {
        AutoMixSettings s0 = st; s0.intensity = 0;
        const auto r0 = runAutoMix (voice, cur, {}, s0);
        check (r0.ok && r0.params == cur, "intensity 0 leaves every setting (tempo / key too) as it was");
    }
    // locks
    {
        LockSet lk; lk.set (autotune_key); lk.set (autotune_scale); lk.set (global_tempo);
        const auto rl = runAutoMix (voice, cur, lk, st);
        check (rl.ok && rl.params[autotune_key] == cur[autotune_key] && rl.params[autotune_scale] == cur[autotune_scale] && rl.params[global_tempo] == cur[global_tempo],
               "locked key / scale / tempo are not changed by the beat");
    }

    // masking: a beat with a loud 2.5-3.5 kHz region
    {
        AudioData bright = beatA;
        {   // a sustained band of noise around 3 kHz (a bright synth / hats wash), -24 dBFS RMS
            std::mt19937 rng (11);
            std::normal_distribution<float> nd (0.0f, 1.0f);
            Biquad bp = Biquad::make (BqType::bp, fs, 3000, 0, 1.5);
            std::vector<float> w (bright.length());
            double ms = 0;
            for (auto& v : w) { v = (float) bp.tick (nd (rng)); ms += (double) v * v; }
            const float g = (float) (dbToLin (-24) / std::sqrt (ms / (double) w.size()));
            for (auto& c : bright.channels) for (size_t i = 0; i < c.size(); ++i) c[i] += g * w[i];
        }
        const BeatAnalysis bb = analyzeBeat (bright);
        AutoMixSettings sm; sm.beat = &bb;
        const auto rm = runAutoMix (voice, cur, {}, sm);
        const bool found = rm.ok && rm.maskHz >= 2000 && rm.maskHz <= 4100 && rm.maskDb > 3;
        check (found, "masking found near 3 kHz: " + std::to_string (rm.maskHz) + " Hz, beat " + std::to_string (rm.maskDb) + " dB above the vocal");
        if (found)
        {
            for (auto& n : rm.notes) if (n.rfind ("Masking", 0) == 0 || n.rfind ("Beat suggestion", 0) == 0) std::cout << "      " << n << "\n";
            check (std::abs (rm.params[eq_midFreq] - rm.maskHz) < 1 && rm.params[eq_midGain] >= 1 && rm.maskAfterDb < rm.maskDb - 0.5,
                   "presence bell moved to the masked band (" + std::to_string (rm.params[eq_midGain]) + " dB), masking " + std::to_string (rm.maskDb) + " -> " + std::to_string (rm.maskAfterDb) + " dB");
            check (! rm.beatAdvice.empty(), "beat EQ suggestion given (not applied)");
        }
    }
    // a dark, quiet beat: no masking boost
    {
        AudioData dark = beatA;
        for (auto& c : dark.channels) { Biquad lp = Biquad::make (BqType::lp, fs, 800, 0, 0.707); Biquad lp2 = lp; for (auto& v : c) v = (float) lp2.tick (lp.tick (v)); }
        const BeatAnalysis bd = analyzeBeat (dark);
        AutoMixSettings sd; sd.beat = &bd;
        const auto rd = runAutoMix (voice, cur, {}, sd);
        check (rd.ok && rd.maskDb <= 3 && rd.beatAdvice.empty() == (bd.peakDb <= -3), "dark beat: no masking boost (worst " + std::to_string (rd.maskDb) + " dB)");
    }
}

// ---------------------------------------------------------------------------------------------
// Standalone studio engine
namespace
{
struct VecSink : RecordSink
{
    std::vector<float> data;
    void write (const float* x, int n) override { data.insert (data.end(), x, x + n); }
};

std::shared_ptr<AudioData> monoData (const std::vector<float>& x, double fs)
{
    auto a = std::make_shared<AudioData>();
    a->sampleRate = fs;
    a->channels = { x };
    return a;
}

/** Runs the studio for `samples` samples in blocks; input from `mic` (or the callback), output L/R. */
struct StudioRun
{
    std::vector<float> L, R;
};
StudioRun runStudio (StudioEngine& st, Engine& eng, const ParamSet& p, size_t samples, int block, const std::vector<float>* mic, RecordSink* sink,
                     std::function<void (size_t, std::vector<float>&)> micFn = {})
{
    StudioRun r;
    r.L.assign (samples, 0.0f); r.R.assign (samples, 0.0f);
    std::vector<float> a ((size_t) block), b ((size_t) block);
    for (size_t pos = 0; pos < samples; pos += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, samples - pos);
        for (int i = 0; i < n; ++i) a[(size_t) i] = mic != nullptr && pos + (size_t) i < mic->size() ? (*mic)[pos + (size_t) i] : 0.0f;
        if (micFn) { std::vector<float> blk ((size_t) n); micFn (pos, blk); std::copy (blk.begin(), blk.end(), a.begin()); }
        std::copy (a.begin(), a.begin() + n, b.begin());
        float* io[2] = { a.data(), b.data() };
        st.process (io, 2, 2, n, eng, p.data(), 0.0, sink);
        std::copy (a.begin(), a.begin() + n, r.L.begin() + (long) pos);
        std::copy (b.begin(), b.begin() + n, r.R.begin() + (long) pos);
    }
    return r;
}

double maxDiffDb (const std::vector<float>& x, const std::vector<float>& y, size_t from, size_t to, double scale = 1.0)
{
    double d = 0, pk = 1e-12;
    for (size_t i = from; i < to && i < x.size() && i < y.size(); ++i) { d = std::max (d, (double) std::abs (x[i] - y[i] * scale)); pk = std::max (pk, (double) std::abs (x[i])); }
    return linToDb (d / pk);
}

std::vector<size_t> clickPositions (const std::vector<float>& x, float thr)
{
    std::vector<size_t> out;
    for (size_t i = 1; i + 1 < x.size(); ++i)
        if (std::abs (x[i]) > thr && std::abs (x[i]) >= std::abs (x[i - 1]) && std::abs (x[i]) >= std::abs (x[i + 1]) && (out.empty() || i - out.back() > 1000)) out.push_back (i);
    return out;
}
} // namespace

static void testStudio()
{
    std::cout << "\n== Standalone studio engine ==\n";
    const double fs = 48000;
    const int block = 256;
    const ParamSet passP = allModulesOff();
    const ParamSet fullP = presetValues (presetIndexById ("default-match"), 1, defaultParams(), {});
    auto makeEngine = [&] (const ParamSet& p) { auto e = std::make_unique<Engine>(); e->prepare (fs, block); e->snapParams (p.data()); return e; };
    const int lat = makeEngine (passP)->getLatencySamples();

    // a short beat (stereo noise-ish drum loop) and a mic signal
    SynthBeatSpec bs; bs.bpm = 120; bs.fs = fs; bs.seconds = 4; bs.chords = kAMinorBars;
    auto beat = std::make_shared<AudioData> (synthBeat (bs));
    for (auto& c : beat->channels) for (auto& v : c) v *= 0.5f;
    std::vector<float> mic = synthVoice (fs, 3.0, [] (double) { return 220.0; }, 0, 4);

    // ---- monitoring modes ----
    {
        StudioEngine st; auto eng = makeEngine (fullP);
        st.prepare (fs, block, lat); st.setBeat (beat);
        st.monitor = (int) Monitor::off; st.play();
        const auto r = runStudio (st, *eng, fullP, 48000, block, &mic, nullptr);
        check (maxDiffDb (r.L, beat->channels[0], 0, 48000) < -120 && maxDiffDb (r.R, beat->channels[1], 0, 48000) < -120,
               "monitor Off: output = the beat only (the microphone is not heard)");
    }
    {
        StudioEngine st; auto eng = makeEngine (fullP);
        st.prepare (fs, block, lat); st.setBeat (beat);
        st.monitor = (int) Monitor::dry; st.play();
        const auto r = runStudio (st, *eng, fullP, 48000, block, &mic, nullptr);
        std::vector<float> want (48000);
        for (size_t i = 0; i < want.size(); ++i) want[i] = mic[i] + beat->channels[0][i];
        check (maxDiffDb (r.L, want, 0, 48000) < -120, "monitor Dry: output = microphone + beat, no processing, no added latency");
    }
    {
        StudioEngine st; auto eng = makeEngine (fullP);
        st.prepare (fs, block, lat);
        st.monitor = (int) Monitor::processed;
        const auto r = runStudio (st, *eng, fullP, 48000, block, &mic, nullptr);
        auto ref = makeEngine (fullP);
        std::vector<float> l (mic.begin(), mic.begin() + 48000), rr (l);
        for (size_t pos = 0; pos < l.size(); pos += (size_t) block)
        {
            float* ch[2] = { l.data() + pos, rr.data() + pos };
            ref->process (ch, 2, (int) std::min ((size_t) block, l.size() - pos), fullP.data());
        }
        check (maxDiffDb (r.L, l, 0, 48000) < -120, "monitor Processed: output = the vocal chain on the microphone (same code as the plug-in)");
    }

    // ---- recording: exact raw input, start position ----
    {
        StudioEngine st; auto eng = makeEngine (fullP);
        st.prepare (fs, block, lat); st.setBeat (beat);
        st.seek (12345);
        VecSink sink;
        st.startRecording();
        runStudio (st, *eng, fullP, 48000, block, &mic, &sink);
        st.stop();
        bool same = sink.data.size() == 48000;
        for (size_t i = 0; same && i < sink.data.size(); ++i) same = sink.data[i] == mic[i];
        check (same && st.recordStart() == 12345, "recording stores the raw input sample-exact, starting at the transport position (12345)");
        check (st.position() == 12345 || ! st.isPlaying(), "stop returns the transport to where recording started");
    }

    // ---- round-trip latency: what the singer hears lines up with the beat after compensation ----
    {
        const int outLat = 300, inLat = 213, rt = outLat + inLat;
        auto clicks = std::make_shared<AudioData>();
        clicks->sampleRate = fs;
        clicks->channels.assign (2, std::vector<float> ((size_t) (3 * fs), 0.0f));
        for (size_t k = 4800; k < clicks->length(); k += 24000) clicks->channels[0][k] = clicks->channels[1][k] = 0.5f;
        StudioEngine st; auto eng = makeEngine (passP);
        st.prepare (fs, block, lat); st.setBeat (clicks);
        st.roundTripSamples = rt;
        // the "singer" echoes exactly what they hear: mic(t) = output(t - outLat - inLat)
        std::vector<float> history;
        VecSink sink;
        st.startRecording();
        StudioRun out;
        {
            std::vector<float> a ((size_t) block), b ((size_t) block);
            for (size_t pos = 0; pos < clicks->length(); pos += (size_t) block)
            {
                const int n = (int) std::min ((size_t) block, clicks->length() - pos);
                for (int i = 0; i < n; ++i) { const long long src = (long long) (pos + (size_t) i) - rt; a[(size_t) i] = src >= 0 && src < (long long) history.size() ? history[(size_t) src] : 0.0f; }
                std::copy (a.begin(), a.begin() + n, b.begin());
                float* io[2] = { a.data(), b.data() };
                st.process (io, 2, 2, n, *eng, passP.data(), 0.0, &sink);
                history.insert (history.end(), a.begin(), a.begin() + n);
            }
        }
        st.stop();
        const int64_t takeStart = st.recordStart() - rt;
        st.setTake (monoData (sink.data, fs), takeStart);
        StudioMix m; m.beat.mute = true; st.setMix (m);
        st.seek (0); st.play();
        const auto r = runStudio (st, *eng, passP, clicks->length(), block, nullptr, nullptr);
        const auto want = clickPositions (clicks->channels[0], 0.25f), got = clickPositions (r.L, 0.25f);
        bool aligned = ! want.empty() && got.size() == want.size();
        for (size_t i = 0; aligned && i < want.size(); ++i) aligned = got[i] == want[i];
        check (aligned, "recorded take plays back on the beat after round-trip compensation (" + std::to_string (rt) + " samples simulated): "
                            + std::to_string (got.size()) + " clicks, first at " + (got.empty() ? std::string ("-") : std::to_string (got[0])) + " (beat " + std::to_string (want[0]) + ")");
        const auto off = renderStudio (st.isPlaying() ? nullptr : monoData (sink.data, fs).get(), takeStart, clicks.get(), passP, m, fs, 0.5);
        const auto gotOff = clickPositions (off.mix.channels[0], 0.25f);
        bool alignedOff = gotOff.size() == want.size();
        for (size_t i = 0; alignedOff && i < want.size(); ++i) alignedOff = gotOff[i] == want[i];
        check (alignedOff, "export render places the take at the same position");
    }

    // ---- take playback through the full chain = export render ----
    {
        std::vector<float> voc = synthVoice (fs, 3.0, [] (double t) { return 200.0 + 40 * std::sin (t * 3); }, 900, 6);
        const int64_t ts = 6000;
        StudioEngine st; auto eng = makeEngine (fullP);
        st.prepare (fs, block, lat); st.setBeat (beat); st.setTake (monoData (voc, fs), ts);
        StudioMix m; m.beat.gainDb = -3; m.vocal.gainDb = 1.5f; m.masterDb = -2; st.setMix (m);
        st.play();
        const size_t len = (size_t) st.contentLength();
        const auto r = runStudio (st, *eng, fullP, len, block, nullptr, nullptr);
        const auto off = renderStudio (monoData (voc, fs).get(), ts, beat.get(), fullP, m, fs, 1.0);
        const double d = std::max (maxDiffDb (off.mix.channels[0], r.L, 0, len), maxDiffDb (off.mix.channels[1], r.R, 0, len));
        check (d < -60, "playback of a take (full Default Match chain) + beat = exported mix, worst difference " + std::to_string (d) + " dB");
        check (! st.isPlaying() && st.position() == 0, "transport stops at the end of the content and returns to the start");
        // block-size invariance
        StudioRun rb[2];
        int k = 0;
        for (int bsz : { 64, 1000 })
        {
            StudioEngine s2; auto e2 = makeEngine (fullP);
            s2.prepare (fs, 256, lat); s2.setBeat (beat); s2.setTake (monoData (voc, fs), ts); s2.setMix (m); s2.play();
            rb[k++] = runStudio (s2, *e2, fullP, len, bsz, nullptr, nullptr);
        }
        check (maxDiffDb (rb[0].L, rb[1].L, 0, len) < -100 && maxDiffDb (rb[0].L, r.L, 0, len) < -100, "same output at device blocks of 64, 256 and 1000 samples");
        // starting in the middle: first output sample is already the processed take (engine primed)
        StudioEngine s3; auto e3 = makeEngine (passP);
        s3.prepare (fs, block, lat); s3.setTake (monoData (voc, fs), ts); s3.seek (48000); s3.play();
        const auto r3 = runStudio (s3, *e3, passP, 4800, block, nullptr, nullptr);
        std::vector<float> want3 (voc.begin() + (48000 - ts), voc.begin() + (48000 - ts) + 4800);
        check (maxDiffDb (want3, r3.L, 0, 4800) < -80, "playback from 1.0 s: no gap or old audio at the start (chain primed), difference " + std::to_string (maxDiffDb (want3, r3.L, 0, 4800)) + " dB");
    }

    // ---- mixer ----
    {
        StudioEngine st; auto eng = makeEngine (fullP);
        st.prepare (fs, block, lat); st.setBeat (beat);
        st.monitor = (int) Monitor::dry;
        StudioMix m; m.vocal.solo = true; st.setMix (m); st.play();
        auto r = runStudio (st, *eng, fullP, 9600, block, &mic, nullptr);
        check (maxDiffDb (r.L, mic, block, 9600) < -120, "vocal Solo silences the beat");
        StudioEngine s2; auto e2 = makeEngine (fullP);
        s2.prepare (fs, block, lat); s2.setBeat (beat);
        StudioMix m2; m2.beat.gainDb = -6; m2.masterDb = -3; s2.setMix (m2); s2.play();
        r = runStudio (s2, *e2, fullP, 9600, block, nullptr, nullptr);
        check (maxDiffDb (r.L, beat->channels[0], block, 9600, dbToLin (-9)) < -100, "beat -6 dB and master -3 dB give -9 dB");
        StudioMix m3; m3.beat.mute = true; s2.setMix (m3);
        r = runStudio (s2, *e2, fullP, 4800, block, nullptr, nullptr);
        float pk = 0;
        for (size_t i = (size_t) block; i < r.L.size(); ++i) pk = std::max (pk, std::abs (r.L[i]));
        check (pk == 0.0f, "beat Mute silences it (after a one-block fade)");
    }

    // ---- real-time safety: no allocation in process() (play, record, every monitor mode, take playback) ----
    {
        StudioEngine st; auto eng = makeEngine (fullP);
        st.prepare (fs, block, lat); st.setBeat (beat); st.setTake (monoData (mic, fs), 0);
        struct NullSink : RecordSink { void write (const float*, int) override {} } ns;
        std::vector<float> a ((size_t) block, 0.1f), b ((size_t) block, 0.1f);
        float* io[2] = { a.data(), b.data() };
        gAllocs = 0;
        gCountAllocs = true;
        for (int mode = 0; mode < 3; ++mode)
        {
            st.monitor = mode;
            st.play();
            for (int i = 0; i < 40; ++i) st.process (io, 2, 2, block, *eng, fullP.data(), 0, nullptr);
            st.stop();
            st.startRecording();
            for (int i = 0; i < 40; ++i) st.process (io, 2, 2, block, *eng, fullP.data(), 0, &ns);
            st.stop();
            for (int i = 0; i < 10; ++i) st.process (io, 2, 2, block, *eng, fullP.data(), 0, nullptr);
        }
        gCountAllocs = false;
        check (gAllocs.load() == 0, "no memory allocation in the audio callback (" + std::to_string (gAllocs.load()) + " allocations)");
    }

    // ---- content swapped from another thread while playing (no crash, no stall) ----
    {
        StudioEngine st; auto eng = makeEngine (passP);
        st.prepare (fs, block, lat); st.setBeat (beat); st.play();
        std::atomic<bool> run { true };
        std::thread t ([&] { int i = 0; while (run.load()) { st.setBeat (i++ % 2 ? beat : nullptr); st.setTake (monoData (mic, fs), i % 1000); } });
        std::vector<float> a ((size_t) block), b ((size_t) block);
        float* io[2] = { a.data(), b.data() };
        bool finite = true;
        for (int i = 0; i < 4000; ++i)
        {
            if (! st.isPlaying()) st.play();
            st.process (io, 2, 2, block, *eng, passP.data(), 0, nullptr);
            for (float v : a) finite = finite && std::isfinite (v);
        }
        run = false;
        t.join();
        check (finite, "beat / take replaced 1000s of times from another thread during playback: no crash, finite output");
    }
}

static void testPresets()
{
    std::cout << "\n[presets]\n";
    const double fs = 44100;
    auto x = synthVoice (fs, 2.0, [] (double t) { return 180 + 60 * std::sin (t * 3); });
    for (auto& v : x) v *= 2.5f; // hot input (about -4 dBFS peaks)
    int ok = 0;
    for (int pi = 0; pi < kNumPresets; ++pi)
        for (int v = 0; v < 3; ++v)
        {
            ParamSet p = presetForTest (pi, v, false);
            AudioData d;
            d.sampleRate = fs;
            d.channels = { x };
            double pk = 0;
            const auto out = renderOffline (d, p, &pk);
            bool finite = true;
            for (auto& c : out.channels) for (float s : c) finite = finite && std::isfinite (s);
            if (finite && pk <= p[global_ceiling] + 0.05) ++ok;
            else std::cout << "    " << kPresets[pi].id << " v" << v << " finite=" << finite << " peak=" << pk << "\n";
        }
    check (ok == kNumPresets * 3, std::to_string (ok) + "/" + std::to_string (kNumPresets * 3) + " preset variants render finite audio with peaks under their ceiling");
    int names = 0;
    for (int pi = 0; pi < kNumPresets; ++pi) names += std::string (kPresets[pi].name).empty() ? 0 : 1;
    check (names == 26 && kNumPresets == 26, "26 presets with names");
}

// ---------------------------------------------------------------------------------------------
static void bench()
{
    std::cout << "\n[CPU]\n";
    const double fs = 48000;
    auto x = synthVoice (fs, 10.0, [] (double t) { return 200 + 30 * std::sin (t * 2); });
    ParamSet p = presetForTest (presetIndexById ("slayr-rage"), 1, false);
    for (int id : { autotune_on, shifter_on, shifter_bitMode, double_on, chorus_on, delay_on, reverb_on, eq_on, deess_on, comp_on, sat_on, gate_on }) p[(size_t) id] = 1;
    p[shifter_pitch] = 3; p[sat_drive] = 50; p[eq_lmGain] = -3; p[eq_hmGain] = -2;
    const auto t0 = std::chrono::steady_clock::now();
    runEngine (x, fs, p, 256);
    const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    const double pct = 100.0 * sec / 10.0;
    std::cout << "  every module on, stereo 48 kHz: " << pct << " % of one core (real-time factor " << 10.0 / sec << "x)\n";
    check (pct < 25, "CPU below 25 % of one core with everything on");
}

// ---------------------------------------------------------------------------------------------

// Vocal file (test-audio/my_vocal.flac in CI): shifter accuracy and Auto-Tune effect, segment by segment.
static std::vector<double> segmentShifts (const std::vector<float>& x, const std::vector<float>& y, double fs, int lat, bool gridDeviation)
{
    std::vector<double> sh;
    const size_t seg = (size_t) (0.15 * fs);
    for (size_t st = 0; st + seg + (size_t) lat < x.size(); st += seg)
    {
        AudioData a, b;
        a.sampleRate = b.sampleRate = fs;
        a.channels = { std::vector<float> (x.begin() + (long) st, x.begin() + (long) (st + seg)) };
        b.channels = { std::vector<float> (y.begin() + lat + (long) st, y.begin() + lat + (long) (st + seg)) };
        const auto A = analyze (a, true), B = analyze (b, true);
        if (A.voicedFrames < 5 || B.voicedFrames < 5) continue;
        if (gridDeviation) { const double m = 69 + 12 * std::log2 (B.medianHz / 440); sh.push_back (100 * std::abs (m - std::round (m))); }
        else sh.push_back (1200 * std::log2 (B.medianHz / A.medianHz));
    }
    std::sort (sh.begin(), sh.end());
    return sh;
}

static void testRealVocal (const std::string& file)
{
    std::cout << "\n[test vocal: " << file << "]\n";
    AudioData d;
    if (! loadAudio (juce::File (file), d)) { check (false, "read " + file); return; }
    const double fs = d.sampleRate;
    std::vector<float> x (d.channels[0].begin(), d.channels[0].begin() + (long) std::min (d.length(), (size_t) (30 * fs)));
    ParamSet base = defaultParams();
    base[eq_on] = 0; base[deess_on] = 0; base[comp_on] = 0; base[sat_on] = 0; base[global_ceiling] = 0;
    Engine probe;
    probe.prepare (fs, 512);
    const int lat = probe.getLatencySamples();
    for (double st : { 7.0, 3.0, -5.0 })
    {
        ParamSet p = base;
        p[shifter_on] = 1; p[shifter_pitch] = (float) st;
        const auto y = runEngine (x, fs, p);
        const bool clean = statsClean();
        const auto sh = segmentShifts (x, y, fs, lat, false);
        const double med = sh.empty() ? 1e9 : sh[sh.size() / 2];
        check (std::abs (med - st * 100) < 15, "shifter " + std::to_string ((int) st) + " st on the test vocal: median " + std::to_string (med)
                                                   + " ct over " + std::to_string (sh.size()) + " voiced segments");
        const auto err = shiftErrors (x, y, fs, lat, st);
        check (pct (err, 0.5) < 4 && fracAbove (err, 50) < 0.03 && clean,
               "shifter " + std::to_string ((int) st) + " st, frame by frame: median error " + std::to_string (pct (err, 0.5)) + " ct, "
                   + std::to_string (100 * fracAbove (err, 50)) + " % of " + std::to_string (err.size()) + " frames missed (>50 ct), " + statStr());
    }
    {
        ParamSet p = base;
        p[autotune_on] = 1; p[autotune_retune] = 0; p[autotune_humanize] = 0; p[autotune_transition] = 0; p[autotune_scale] = 2;
        const auto y = runEngine (x, fs, p);
        const bool clean = statsClean();
        const auto dIn = gridDistances (x, fs, 0), dOut = gridDistances (y, fs, lat);
        check (pct (dOut, 0.5) < 3 && clean, "hard tune (0 ms, no transition), frame by frame: median distance from the note "
                                                  + std::to_string (pct (dIn, 0.5)) + " -> " + std::to_string (pct (dOut, 0.5)) + " ct, " + statStr());
    }
    ParamSet p = base;
    const auto dry = segmentShifts (x, runEngine (x, fs, p), fs, lat, true);
    p[autotune_on] = 1; p[autotune_retune] = 0; p[autotune_humanize] = 0; p[autotune_scale] = 2;
    const auto tuned = segmentShifts (x, runEngine (x, fs, p), fs, lat, true);
    const double a = dry.empty() ? 0 : dry[dry.size() / 2], b = tuned.empty() ? 1e9 : tuned[tuned.size() / 2];
    check (b < 0.6 * a, "Auto-Tune (hard, chromatic) on the test vocal: median distance from the note grid " + std::to_string (a) + " -> " + std::to_string (b) + " ct");
}


// ---------------------------------------------------------------------------------------------
// --pitchreport FILE : detailed measurements (no pass/fail) used while tuning the pitch engine.
static Track fineTrack (const std::vector<float>& y, double fs, double hopSec)
{
    // full-rate YIN, 30 ms window, threshold 0.1; hz = 0 where not clearly periodic
    Track t;
    t.hop = hopSec;
    const int W = (int) std::lround (0.030 * fs), tMax = (int) std::ceil (fs / 70.0), tMin = (int) std::floor (fs / 1000.0);
    const int hop = (int) std::lround (hopSec * fs);
    std::vector<double> d ((size_t) tMax + 2), c ((size_t) tMax + 2);
    for (size_t st = 0; st + (size_t) (W + tMax + 1) < y.size(); st += (size_t) hop)
    {
        const float* f = y.data() + st;
        double e = 0;
        for (int i = 0; i < W; ++i) e += (double) f[i] * f[i];
        double hz = 0, cl = 0;
        if (e / W > 1e-6)
        {
            for (int tau = 1; tau <= tMax; ++tau)
            {
                double s = 0;
                for (int i = 0; i < W; ++i) { const double df = (double) f[i] - f[i + tau]; s += df * df; }
                d[(size_t) tau] = s;
            }
            double run = 0;
            c[0] = 1;
            for (int tau = 1; tau <= tMax; ++tau) { run += d[(size_t) tau]; c[(size_t) tau] = run > 0 ? d[(size_t) tau] * tau / run : 1; }
            int best = -1;
            for (int tau = tMin; tau <= tMax; ++tau)
                if (c[(size_t) tau] < 0.1) { while (tau + 1 <= tMax && c[(size_t) tau + 1] < c[(size_t) tau]) ++tau; best = tau; break; }
            if (best > 1 && best < tMax)
            {
                const double a = c[(size_t) best - 1], b = c[(size_t) best], cc = c[(size_t) best + 1];
                const double den = a + cc - 2 * b;
                hz = fs / (best + (den != 0 ? 0.5 * (a - cc) / den : 0));
                cl = 1 - b;
            }
        }
        t.hz.push_back (hz);
        t.clar.push_back (cl);
    }
    return t;
}

static double pct (std::vector<double> v, double q)
{
    if (v.empty()) return std::nan ("");
    std::sort (v.begin(), v.end());
    return v[(size_t) std::lround (q * (double) (v.size() - 1))];
}

// Count of 1 ms windows where the output's >5 kHz energy jumps 12 dB above the input's (aligned) and above -70 dBFS.
static int clickCount (const std::vector<float>& x, const std::vector<float>& y, double fs, int lat)
{
    Biquad hx1 = Biquad::make (BqType::hp, fs, 5000, 0, 0.707), hx2 = hx1, hy1 = hx1, hy2 = hx1;
    const int w = (int) (0.001 * fs);
    int clicks = 0;
    double ex = 0, ey = 0;
    int k = 0;
    for (size_t i = 0; i + (size_t) lat < y.size(); ++i)
    {
        const double a = hx2.tick (hx1.tick (x[i])), b = hy2.tick (hy1.tick (y[i + (size_t) lat]));
        ex += a * a; ey += b * b;
        if (++k == w)
        {
            if (ey / w > 1e-7 && ey > 16 * ex) ++clicks;
            ex = ey = 0; k = 0;
        }
    }
    return clicks;
}

// Output level re input (dB), whole signal or only above 5 kHz.
static double levelDb (const std::vector<float>& x, const std::vector<float>& y, double fs, int lat, bool hf)
{
    Biquad hx1 = Biquad::make (BqType::hp, fs, 5000, 0, 0.707), hx2 = hx1, hy1 = hx1, hy2 = hx1;
    double ex = 0, ey = 0;
    for (size_t i = 0; i + (size_t) lat < y.size(); ++i)
    {
        double a = x[i], b = y[i + (size_t) lat];
        if (hf) { a = hx2.tick (hx1.tick (a)); b = hy2.tick (hy1.tick (b)); }
        ex += a * a; ey += b * b;
    }
    return 10 * std::log10 ((ey + 1e-20) / (ex + 1e-20));
}

static void pitchReport (const std::string& file)
{
    AudioData d;
    std::vector<std::pair<std::string, std::vector<float>>> inputs;
    double fs = 48000;
    if (! file.empty() && loadAudio (juce::File (file), d))
    {
        fs = d.sampleRate;
        inputs.push_back ({ "test vocal", std::vector<float> (d.channels[0].begin(), d.channels[0].begin() + (long) std::min (d.length(), (size_t) (30 * fs))) });
    }
    // synthetic: 196 Hz +- 60 ct vibrato at 5.5 Hz, slow drift, glide between notes
    inputs.push_back ({ "synthetic vibrato", synthVoice (fs, 4.0, [] (double t) { return 196.0 * std::pow (2.0, (30 * std::sin (2 * kPi * 5.5 * t) + 12 * std::sin (2 * kPi * 0.3 * t)) / 1200.0); }) });
    inputs.push_back ({ "synthetic low male 95 Hz", synthVoice (fs, 3.0, [] (double t) { return 95.0 * std::pow (2.0, 35 * std::sin (2 * kPi * 0.7 * t) / 1200.0); }, 600) });
    inputs.push_back ({ "synthetic high 620 Hz", synthVoice (fs, 3.0, [] (double t) { return 620.0 * std::pow (2.0, 35 * std::sin (2 * kPi * 0.7 * t) / 1200.0); }, 1100) });

    ParamSet base = defaultParams();
    base[eq_on] = 0; base[deess_on] = 0; base[comp_on] = 0; base[sat_on] = 0; base[global_ceiling] = 0;
    Engine probe;
    probe.prepare (fs, 512);
    const int lat = probe.getLatencySamples();
    for (auto& [name, x] : inputs)
    {
        std::cout << "\n== " << name << " (" << x.size() / fs << " s @ " << fs << ")\n";
        const Track tx = fineTrack (x, fs);
        // Auto-Tune hard chromatic: distance from grid per frame
        for (double retune : { 0.0, -1.0, 25.0 })
        {
            ParamSet p = base;
            p[autotune_on] = 1; p[autotune_retune] = (float) std::max (0.0, retune); p[autotune_humanize] = 0; p[autotune_scale] = 2;
            if (retune < 0) p[autotune_transition] = 0; // -1 = hard tune with no note-transition glide
            const auto y = runEngine (x, fs, p);
            std::vector<float> ya (y.begin() + lat, y.end());
            const Track ty = fineTrack (ya, fs);
            std::vector<double> dIn, dOut, jit;
            double prev = 0;
            for (size_t i = 0; i < std::min (tx.hz.size(), ty.hz.size()); ++i)
            {
                if (tx.hz[i] <= 0 || ty.hz[i] <= 0) { prev = 0; continue; }
                const double mi = 69 + 12 * std::log2 (tx.hz[i] / 440), mo = 69 + 12 * std::log2 (ty.hz[i] / 440);
                dIn.push_back (100 * std::abs (mi - std::round (mi)));
                dOut.push_back (100 * std::abs (mo - std::round (mo)));
                if (prev > 0 && std::abs (mo - prev) < 0.5) jit.push_back (100 * std::abs (mo - prev));
                prev = mo;
            }
            std::cout << "  autotune retune " << retune << " ms: grid dist in med " << pct (dIn, 0.5) << " / out med " << pct (dOut, 0.5)
                      << " p90 " << pct (dOut, 0.9) << " p99 " << pct (dOut, 0.99) << " ct; frame jitter med " << pct (jit, 0.5) << " p95 " << pct (jit, 0.95)
                      << "; voiced frames " << dOut.size() << "/" << tx.hz.size() << "; " << statStr() << "\n";
        }
        for (double st : { -12.0, -7.0, -3.0, 3.0, 7.0, 12.0 })
        {
            ParamSet p = base;
            p[shifter_on] = 1; p[shifter_pitch] = (float) st;
            const auto y = runEngine (x, fs, p);
            std::vector<float> ya (y.begin() + lat, y.end());
            const Track ty = fineTrack (ya, fs);
            std::vector<double> err;
            for (size_t i = 0; i < std::min (tx.hz.size(), ty.hz.size()); ++i)
                if (tx.hz[i] > 0 && ty.hz[i] > 0)
                {
                    double e = 1200 * std::log2 (ty.hz[i] / tx.hz[i]) - st * 100;
                    // the measurement may pick an octave of the true pitch
                    if (std::abs (e - 1200) < 100) e -= 1200; else if (std::abs (e + 1200) < 100) e += 1200;
                    err.push_back (std::abs (e));
                    if (std::getenv ("VM_DEBUG_BAD") && st == 3 && std::abs (e) > 50)
                        std::cout << "    bad t=" << i * tx.hop << " in " << tx.hz[i] << " (cl " << tx.clar[i] << ") out " << ty.hz[i] << " err " << e << "\n";
                }
            const double bad = (double) std::count_if (err.begin(), err.end(), [] (double e) { return e > 50; }) / std::max<size_t> (1, err.size());
            std::cout << "  shifter " << st << " st: |error| med " << pct (err, 0.5) << " p90 " << pct (err, 0.9) << " ct over " << err.size()
                      << " frames, " << 100 * bad << " % off by >50 ct; level " << levelDb (x, y, fs, lat, false) << " dB, >5k " << levelDb (x, y, fs, lat, true)
                      << " dB; " << statStr() << "\n";
        }
        {
            ParamSet p = base;
            p[shifter_on] = 1; p[shifter_formant] = 0.001f;
            const auto y = runEngine (x, fs, p);
            int k = 0;
            double se = 0, sx = 0;
            for (size_t i = 0; i + (size_t) lat < x.size(); ++i) { const double e = y[i + (size_t) lat] - x[i]; se += e * e; sx += (double) x[i] * x[i]; ++k; }
            std::cout << "  engine on, no shift: residual vs dry " << 10 * std::log10 (se / std::max (1e-20, sx)) << " dB; " << statStr() << "\n";
        }
    }
}

static int doMatch (const std::string& refPath, const std::string& inPath, const std::string& outPath, double intensity)
{
    AudioData ref, in;
    if (! loadAudio (juce::File (refPath), ref)) { std::cerr << "cannot read " << refPath << "\n"; return 2; }
    if (! loadAudio (juce::File (inPath), in)) { std::cerr << "cannot read " << inPath << "\n"; return 2; }
    const auto t0 = std::chrono::steady_clock::now();
    const auto res = runMatch (ref, in, presetValues (presetIndexById ("default-match"), 1, defaultParams(), {}), {}, intensity,
                               [] (double f, const std::string& l) { std::cout << "  " << (int) (f * 100) << "% " << l << "\n"; });
    if (! res.ok) { std::cerr << res.error << "\n"; return 1; }
    std::cout << "Match Quality " << res.before.score << " -> " << res.after.score << " ("
              << std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() << " s)\n";
    for (int i = 0; i < 6; ++i) std::cout << "  " << kQualityMetricNames[i] << ": " << res.before.parts[(size_t) i] << " -> " << res.after.parts[(size_t) i] << "\n";
    for (int id = 0; id < kNumParams; ++id)
        if (res.params[(size_t) id] != presetValues (presetIndexById ("default-match"), 1, defaultParams(), {})[(size_t) id])
            std::cout << "  " << kParams[id].id << " = " << formatValue (id, res.params[(size_t) id]) << "\n";
    if (res.keyApplied) std::cout << "  key from reference: " << choiceLabel (autotune_key, res.keyEstimate.key) << " " << (res.keyEstimate.scale ? "minor" : "major") << "\n";
    if (! outPath.empty())
    {
        const auto out = renderOffline (in, res.params);
        juce::AudioBuffer<float> b (2, (int) out.length());
        for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, out.channels[(size_t) c].data(), (int) out.length());
        juce::File of (outPath);
        of.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> os (of.createOutputStream().release());
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), out.sampleRate, 2, 24, {}, 0));
        if (w) { os.release(); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
        std::cout << "  wrote " << outPath << "\n";
    }
    return res.after.score >= res.before.score ? 0 : 1;
}

//==============================================================================
// Preset from a reference alone
static ParamSet knownChain()
{
    ParamSet p = defaultParams();
    p[eq_on] = 1; p[eq_highGain] = 6; p[eq_highFreq] = 9000;
    p[comp_on] = 1; p[comp_threshold] = -32; p[comp_ratio] = 6; p[comp_attack] = 5;
    p[reverb_on] = 1; p[reverb_mix] = 25; p[reverb_decay] = 1.8f;
    p[global_output] = 3;
    return p;
}

static std::string f1 (double v) { std::ostringstream o; o.setf (std::ios::fixed); o.precision (1); o << v; return o.str(); }

static void testRefPreset()
{
    std::cout << "\n== Preset from a reference alone ==\n";
    const double fs = 48000;
    // the modelled untreated vocal
    const AudioData m = makeNeutralVocal (fs, 130, 330, 24.0, 1);
    const Features mf = analyze (m, true);
    check (mf.valid && mf.hasPitch && mf.medianHz > 130 * 0.95 && mf.medianHz < 330 * 1.05,
           "modelled vocal sings in the requested range (median " + f1 (mf.medianHz) + " Hz, 5-95% " + f1 (mf.lowHz) + "-" + f1 (mf.highHz) + ")");
    check (std::abs (mf.lufs + 20) < 0.5 && mf.peakDb < -0.5, "modelled vocal at -20 LUFS (" + f1 (mf.lufs) + "), peak " + f1 (mf.peakDb) + " dBFS");
    std::cout << "  info  modelled vocal: crest " << f1 (mf.crestDb) << " dB, dynamics " << f1 (mf.dynamicsDb) << " dB, centroid " << f1 (mf.centroidHz)
              << " Hz, sibilance peak " << f1 (mf.sibilancePeakDb) << " dB, rt60 " << f1 (mf.rt60Estimate) << " s, voiced " << f1 (100 * mf.voicedRatio) << "%\n";
    const AudioData mHigh = makeNeutralVocal (fs, 230, 560, 12.0, 3);
    const Features mh = analyze (mHigh, true);
    check (mh.valid && mh.medianHz > 230 * 0.95 && mh.medianHz < 560 * 1.05, "higher (female-range) model in range (median " + f1 (mh.medianHz) + " Hz)");
    check (mf.tunedRatio >= 0 && mf.tunedRatio < 0.65 && mh.tunedRatio < 0.65,
           "natural singing model is not seen as hard-tuned (" + f1 (100 * mf.tunedRatio) + "%, " + f1 (100 * mh.tunedRatio) + "% within 12 cents)");

    // hard-tune detection on three model voices (our Auto-Tune at 0 ms), and on the two bundled synthetic vocals (info: known misses)
    ParamSet hard = defaultParams();
    hard[autotune_on] = 1; hard[autotune_amount] = 100; hard[autotune_retune] = 0; hard[autotune_humanize] = 0; hard[autotune_scale] = 2;
    ParamSet soft = hard;
    soft[autotune_retune] = 25; soft[autotune_humanize] = 20;
    for (uint32_t seed : { 7u, 11u, 13u })
    {
        const AudioData v = makeNeutralVocal (fs, 100 + seed * 8, 260 + seed * 15, 20.0, seed);
        const double nat = analyze (v, true).tunedRatio, hd = analyze (renderOffline (v, hard), true).tunedRatio, sf = analyze (renderOffline (v, soft), true).tunedRatio;
        check (hd >= kHardTuneRatio && nat < kHardTuneRatio && sf < kHardTuneRatio,
               "voice " + std::to_string (seed) + ": hard-tuned " + f1 (100 * hd) + "% >= " + f1 (100 * kHardTuneRatio) + "%, natural " + f1 (100 * nat) + "%, 25 ms " + f1 (100 * sf) + "% below");
    }
    AudioData myVocal;
    const bool haveMy = loadAudio (juce::File::getCurrentWorkingDirectory().getChildFile ("test-audio/my_vocal.flac"), myVocal);
    check (haveMy, "test-audio/my_vocal.flac loaded (run from the repository root)");
    if (! haveMy) return;
    for (const char* name : { "test-audio/my_vocal.flac", "test-audio/reference.flac" })
    {
        AudioData a;
        if (! loadAudio (juce::File::getCurrentWorkingDirectory().getChildFile (name), a)) continue;
        std::cout << "  info  " << name << " (synthetic): natural " << f1 (100 * analyze (a, true).tunedRatio) << "%, hard-tuned "
                  << f1 (100 * analyze (renderOffline (a, hard), true).tunedRatio) << "% (a miss when below the threshold)\n";
    }

    const ParamSet start = defaultParams();
    const LockSet none {};
    const std::vector<double> fr { 1000, 10000 };
    // processed vs dry reference of the same singer: the difference must be the processing that was added,
    // whatever the singer's own voice (a model-family voice, and the bundled synthetic vocal from another generator)
    const std::pair<std::string, AudioData> singers[] = { { "model voice 7", makeNeutralVocal (fs, 110, 280, 20.0, 7) }, { "my_vocal.flac", myVocal } };
    for (const auto& [name, singer] : singers)
    {
        const AudioData proc = renderOffline (singer, knownChain());
        const auto rp = runReferencePreset (proc, start, none, 100);
        const auto rd = runReferencePreset (singer, start, none, 100);
        check (rp.match.ok && rd.match.ok, name + ": presets made from the processed and the dry reference");
        if (! (rp.match.ok && rd.match.ok)) continue;
        const auto& p = rp.match.params;
        const auto& q = rd.match.params;
        auto desc = [] (const ParamSet& x)
        {
            return "eq " + f1 (x[eq_lowGain]) + " / " + f1 (x[eq_midGain]) + "@" + f1 (x[eq_midFreq]) + " / " + f1 (x[eq_highGain]) + " dB, comp "
                   + (x[comp_on] > 0.5f ? "thr " + f1 (x[comp_threshold]) + " ratio " + f1 (x[comp_ratio]) : std::string ("off")) + ", reverb "
                   + (x[reverb_on] > 0.5f ? f1 (x[reverb_mix]) + "%" : std::string ("off")) + ", out " + f1 (x[global_output]);
        };
        std::cout << "  info  " << name << " processed -> " << desc (p) << "\n  info  " << name << " dry       -> " << desc (q) << "\n";
        const auto cp = eqCurveDb (p, fs, fr), cd = eqCurveDb (q, fs, fr);
        const double tilt = (cp[1] - cp[0]) - (cd[1] - cd[0]);
        check (tilt > 2.0 && tilt < 10.0, name + ": treble added by the processing found (10 kHz vs 1 kHz: " + f1 (tilt) + " dB more; +6 dB shelf was added)");
        const double revP = p[reverb_on] > 0.5f ? p[reverb_mix] : 0.0, revD = q[reverb_on] > 0.5f ? q[reverb_mix] : 0.0;
        check (revP > revD + 4, name + ": added reverb found (" + f1 (revP) + "% vs " + f1 (revD) + "% for the dry reference; 25%, 1.8 s was added, decay found "
               + f1 (p[reverb_decay]) + " s)");
        check (revD == 0, name + ": no reverb added for the dry reference");
        // the preset expects a vocal at about -20 LUFS (like the model): bring the singer's take there first
        AudioData take = singer;
        {
            std::vector<const float*> ch;
            for (auto& c : take.channels) ch.push_back (c.data());
            const double g = std::pow (10.0, (-20.0 - integratedLufs (ch, take.length(), take.sampleRate)) / 20);
            for (auto& c : take.channels) for (auto& v : c) v = (float) (v * g);
        }
        const Features rf = analyze (proc, false), out = analyze (renderOffline (take, p), false);
        check (std::abs (out.lufs - rf.lufs) < 2.0 && std::abs (out.crestDb - rf.crestDb) < 3.0,
               name + ": the singer's dry take through the preset: " + f1 (out.lufs) + " LUFS / crest " + f1 (out.crestDb) + " dB vs reference "
               + f1 (rf.lufs) + " / " + f1 (rf.crestDb));
        check (! rp.hardTuneDetected && p[autotune_on] < 0.5f, name + ": no Auto-Tune added (untuned reference)");
        if (name != "model voice 7")
            for (auto& line : rd.notes) if (line.rfind ("EQ:", 0) == 0) std::cout << "  note  " << line << "\n";
    }
    // dry references from several different voices: one voice's own tone can pull the EQ several dB (that is the
    // honest limit, reported), but across voices the EQ must centre on flat and no reverb may be invented
    {
        const std::vector<double> fq { 200, 1000, 3000, 10000 };
        std::vector<double> mean (fq.size(), 0.0);
        double worst = 0;
        bool noRev = true;
        const int voices[] = { 4, 5, 6, 8 };
        for (int vs : voices)
        {
            const auto r = runReferencePreset (makeNeutralVocal (fs, 110, 280, 20.0, vs), start, none, 100);
            if (! r.match.ok) { noRev = false; continue; }
            const auto c = eqCurveDb (r.match.params, fs, fq);
            for (size_t i = 0; i < fq.size(); ++i) { mean[i] += c[i] / 4; worst = std::max (worst, std::abs (c[i])); }
            if (r.match.params[reverb_on] > 0.5f) noRev = false;
        }
        double mx = 0;
        for (double m : mean) mx = std::max (mx, std::abs (m));
        check (noRev, "dry references of 4 other voices: no reverb invented");
        check (mx <= 3.0, "dry references of 4 other voices: EQ centres on flat (mean curve within " + f1 (mx) + " dB at 200 / 1k / 3k / 10k Hz)");
        std::cout << "  info  largest EQ move for a single dry voice: " << f1 (worst) << " dB (the voice's own tone, limited to 6 dB per band)\n";
    }
    // hard-tuned reference -> Auto-Tune on, 0 ms
    {
        const AudioData tuned = renderOffline (makeNeutralVocal (fs, 110, 280, 20.0, 7), hard);
        const auto r = runReferencePreset (tuned, start, none, 100);
        const auto& p = r.match.params;
        check (r.match.ok && r.hardTuneDetected && p[autotune_on] > 0.5f && p[autotune_retune] < 0.5f && p[autotune_amount] > 99,
               "hard-tuned reference: Auto-Tune on, 100%, 0 ms (scale " + std::string (kParams[autotune_scale].choices[(int) p[autotune_scale]]) + ")");
        LockSet lk {};
        lk.set ((size_t) autotune_on); lk.set ((size_t) autotune_amount); lk.set ((size_t) autotune_retune);
        const auto r2 = runReferencePreset (tuned, start, lk, 100);
        check (r2.match.ok && r2.match.params[autotune_on] == start[autotune_on], "locked Auto-Tune is left alone");
        const auto r0 = runReferencePreset (tuned, start, none, 0);
        bool same = r0.match.ok;
        for (int i = 0; i < kNumParams && same; ++i) if (r0.match.params[(size_t) i] != start[(size_t) i] && i != autotune_key && i != autotune_scale) same = false;
        check (same, "intensity 0 changes nothing");
        for (auto& line : r.notes) std::cout << "  note  " << line << "\n";
    }
}

static void refPresetReport (const std::string& path)
{
    AudioData a;
    if (! loadAudio (juce::File::getCurrentWorkingDirectory().getChildFile (path), a)) { std::cout << "cannot read " << path << "\n"; return; }
    const auto r = runReferencePreset (a, defaultParams(), LockSet {}, 100);
    if (! r.match.ok) { std::cout << "failed: " << r.match.error << "\n"; return; }
    for (auto& n : r.notes) std::cout << "- " << n << "\n";
    const ParamSet d = defaultParams();
    for (int i = 0; i < kNumParams; ++i)
        if (r.match.params[(size_t) i] != d[(size_t) i]) std::cout << "  " << kParams[i].id << " = " << r.match.params[(size_t) i] << "\n";
}

int main (int argc, char** argv)
{
    std::vector<std::string> a (argv + 1, argv + argc);
    if (a.empty()) { std::cout << "usage: VocalMatcherTests --all PARITY_DIR [VOCAL_FILE] | --vocal FILE | --parity DIR | --pitch | --realtime | --presets | --bench | --match REF IN [OUT] [intensity]\n"; return 2; }
    if (a[0] == "--match" && a.size() >= 3) return doMatch (a[1], a[2], a.size() > 3 ? a[3] : "", a.size() > 4 ? std::stod (a[4]) : 100);
    if (a[0] == "--parity" && a.size() > 1) testParity (a[1]);
    if (a[0] == "--pitch") testPitch();
    if (a[0] == "--realtime") testRealtime();
    if (a[0] == "--presets") testPresets();
    if (a[0] == "--bench") bench();
    if (a[0] == "--stress") testStress();
    if (a[0] == "--modules") testModules();
    if (a[0] == "--automix") { if (a.size() > 1 && a[1] != "-") { autoMixReport (a[1], a.size() > 2 ? std::stoi (a[2]) : 1, a.size() > 3 ? std::stod (a[3]) : 0.5, a.size() > 4 ? std::stod (a[4]) : 0.5); return 0; } testAutoMix (""); testAutoMixBeat(); }
    if (a[0] == "--studio") testStudio();
    if (a[0] == "--refpreset") { if (a.size() > 1) { refPresetReport (a[1]); return 0; } testRefPreset(); }
    if (a[0] == "--beat") { if (a.size() > 1) { beatReport (a[1]); return 0; } testBeat(); }
    if (a[0] == "--vocal" && a.size() > 1) testRealVocal (a[1]);
    if (a[0] == "--pitchreport") { pitchReport (a.size() > 1 ? a[1] : ""); return 0; }
    if (a[0] == "--all" && a.size() > 1)
    {
        testParity (a[1]); testPitch(); testRealtime(); testStress(); testModules(); testPresets(); bench(); testBeat(); testStudio(); testRefPreset();
        if (a.size() > 2) testRealVocal (a[2]);
        testAutoMix (a.size() > 2 ? a[2] : "");
        testAutoMixBeat();
    }
    std::cout << "\n" << (failures == 0 ? "ALL TESTS PASSED" : std::to_string (failures) + " TEST(S) FAILED") << "\n";
    return failures == 0 ? 0 : 1;
}
