// App-level tests for the plug-in (processor + editor, no host):
//   VocalMatcherAppTests --selftest [REFERENCE YOUR_VOCAL]   presets, locks, undo/redo, slots, module copy/paste,
//                                                           user presets (prototype JSON), favourites, state save/restore,
//                                                           bus layouts, bypass, and (with audio files) Match + intensity re-blend
//   VocalMatcherAppTests --snapshot OUT_DIR [REFERENCE YOUR_VOCAL]   renders the editor to PNG files
// Exit code 0 = everything passed.
// The self-test writes user presets and settings under the user application-data folder:
// run it with HOME pointing at a scratch folder (CI does).
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

namespace
{
using namespace vm;
using Src = VocalMatcherProcessor::Source;

// A 16 s synthetic beat (120 BPM: kick on every beat, A minor chords Am-Dm-E-Am), written as a WAV.
juce::File writeTestBeat()
{
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("vm-test-beat-120.wav");
    const double fs = 48000, beat = 0.5;
    const int n = (int) (16 * fs);
    juce::AudioBuffer<float> b (2, n);
    b.clear();
    const int bars[4][3] = { { 57, 60, 64 }, { 62, 65, 69 }, { 64, 68, 71 }, { 57, 60, 64 } };
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs, tb = std::fmod (t, beat);
        const double kick = 0.6 * std::sin (2 * juce::MathConstants<double>::pi * (45 * tb + 75 * 0.04 * (1 - std::exp (-tb / 0.04)))) * std::exp (-tb / 0.12);
        const int bar = (int) (t / (4 * beat)) % 4;
        double v = kick;
        for (int m : bars[bar])
            for (int h = 1; h <= 3; ++h) v += 0.05 / h * std::sin (2 * juce::MathConstants<double>::pi * 440.0 * std::pow (2.0, (m - 69) / 12.0) * h * t);
        v += 0.15 * std::sin (2 * juce::MathConstants<double>::pi * 440.0 * std::pow (2.0, (bars[bar][0] - 24 - 69) / 12.0) * t);
        b.setSample (0, i, (float) v);
        b.setSample (1, i, (float) v);
    }
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), fs, 2, 24, {}, 0));
    if (w) { os.release(); w->writeFromAudioSampleBuffer (b, 0, n); }
    return f;
}

bool near (int i, float a, float b)
{
    const float tol = kParams[i].type == PType::Float ? (kParams[i].max - kParams[i].min) * 2e-4f : 0.01f;
    return std::abs (a - b) <= tol;
}

class Runner : public juce::JUCEApplication, private juce::Timer
{
public:
    const juce::String getApplicationName() override { return "VocalMatcherAppTests"; }
    const juce::String getApplicationVersion() override { return "2.1.0"; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void anotherInstanceStarted (const juce::String&) override {}
    void systemRequestedQuit() override { quit(); }

    void initialise (const juce::String& cmd) override
    {
        auto args = juce::StringArray::fromTokens (cmd, true);
        args.removeEmptyStrings();
        for (auto& a : args) a = a.unquoted();
        const auto cwd = juce::File::getCurrentWorkingDirectory();
        if (args.size() >= 2 && args[0] == "--snapshot")
        {
            outDir = cwd.getChildFile (args[1]);
            outDir.createDirectory();
            if (args.size() >= 4) { ref = cwd.getChildFile (args[2]); mine = cwd.getChildFile (args[3]); }
            buildSnapshotSteps();
        }
        else if (args.size() >= 1 && args[0] == "--selftest")
        {
            if (args.size() >= 3) { ref = cwd.getChildFile (args[1]); mine = cwd.getChildFile (args[2]); }
            buildSelfTestSteps();
        }
        else
        {
            std::fprintf (stderr, "usage:\n  VocalMatcherAppTests --selftest [REF YOUR]\n  VocalMatcherAppTests --snapshot OUT_DIR [REF YOUR]\n");
            setApplicationReturnValue (2);
            quit();
            return;
        }
        startTimer (20);
    }

    void shutdown() override
    {
        editor.reset();
        proc.reset();
        proc2.reset();
        studioProc.reset();
    }

private:
    using Step = std::function<bool()>;   // returns true when the step is finished
    std::vector<std::pair<juce::String, Step>> steps;
    size_t cur = 0;
    int waited = 0, refMadeBefore = 0;
    int ticks = 0;

    void timerCallback() override
    {
        if (cur >= steps.size()) { finish(); return; }
        const bool done = steps[cur].second();
        ++ticks;
        if (done) { ++cur; ticks = 0; }
        else if (ticks > 3000) { fail (steps[cur].first + ": timed out"); ++cur; ticks = 0; }
    }

    void check (bool ok, const juce::String& what)
    {
        std::printf ("  [%s] %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
        if (! ok) ++failures;
        else ++passes;
    }
    void fail (const juce::String& what) { check (false, what); }

    void finish()
    {
        stopTimer();
        std::printf ("\n%d passed, %d failed\n%s\n", passes, failures, failures == 0 ? "ALL APP TESTS PASSED" : "APP TESTS FAILED");
        setApplicationReturnValue (failures == 0 ? 0 : 1);
        quit();
    }

    bool matchesPreset (VocalMatcherProcessor& p, int pi, int variant, const LockSet& locks, const ParamSet& before, juce::String& bad)
    {
        const auto expect = presetValues (pi, variant, before, locks);
        const auto got = p.getParams();
        for (int i = 0; i < kNumParams; ++i)
        {
            if (! kParams[i].preset || kParams[i].songDependent || locks.test ((size_t) i)) continue;
            if (! near (i, got[(size_t) i], expect[(size_t) i])) { bad = juce::String (kParams[i].id) + " got " + juce::String (got[(size_t) i]) + " want " + juce::String (expect[(size_t) i]); return false; }
        }
        return true;
    }

    void edit (VocalMatcherProcessor& p, int i, float v)
    {
        p.beginEdit (kParams[i].label);
        p.setOne (i, v);
        p.endEdit();
    }

    //==========================================================================
    void buildSelfTestSteps()
    {
        auto add = [this] (const juce::String& name, Step s) { steps.push_back ({ name, std::move (s) }); };

        add ("setup", [this]
        {
            std::printf ("Vocal Matcher app self-test\n");
            VocalMatcherProcessor::userPresetDir().deleteRecursively();
            VocalMatcherProcessor::userPresetDir().getParentDirectory().getChildFile ("settings.json").deleteFile();
            proc = std::make_unique<VocalMatcherProcessor>();
            proc->prepareToPlay (48000.0, 512);
            return true;
        });

        add ("defaults", [this]
        {
            auto& p = *proc;
            std::printf ("Parameters and default preset\n");
            check (p.getParameters().size() == kNumParams, "host sees " + juce::String (p.getParameters().size()) + " parameters (expected " + juce::String (kNumParams) + ")");
            juce::String bad;
            check (p.preset.id == "default-match" && matchesPreset (p, presetIndexById ("default-match"), 1, {}, defaultParams(), bad), "starts on Default Match (Medium) " + bad);
            check (p.getLatencySamples() == 1472, "latency at 48 kHz = " + juce::String (p.getLatencySamples()) + " samples (30.7 ms)");
            check (p.getNumPrograms() == kNumPresets && p.getProgramName (6) == juce::String (kPresets[6].name), "host programs = factory presets");
            // every parameter's text round trip
            bool ok = true;
            for (int i = 0; i < kNumParams && ok; ++i)
            {
                auto* prm = p.param (i);
                const auto t = prm->getText (prm->getValue(), 64);
                ok = t.isNotEmpty();
            }
            check (ok, "every parameter shows a value text");
            check (p.param (eq_midFreq)->getText (p.param (eq_midFreq)->getValue(), 64).isNotEmpty() && p.param (autotune_scale)->getCurrentValueAsText() == "Major", "choice labels (scale = Major)");
            return true;
        });

        add ("presets", [this]
        {
            auto& p = *proc;
            std::printf ("Factory presets\n");
            edit (p, autotune_key, 5.0f);
            edit (p, autotune_scale, 1.0f);
            int bad = 0;
            juce::String why;
            for (int pi = 0; pi < kNumPresets; ++pi)
                for (int v = 0; v < 3; ++v)
                {
                    const auto before = p.getParams();
                    p.loadFactoryPreset (pi, v);
                    juce::String b;
                    if (! matchesPreset (p, pi, v, {}, before, b) || p.preset.dirty || p.preset.variant != v) { ++bad; why = juce::String (kPresets[pi].id) + ":" + juce::String (v) + " " + b; }
                }
            check (bad == 0, "all 78 preset variants load exactly " + why);
            check ((int) p.get (autotune_key) == 5 && (int) p.get (autotune_scale) == 1, "presets keep the song's key and scale");
            const int wi = presetIndexById ("westwood-emo");
            p.loadFactoryPreset (wi, 1);
            p.setVariant (2);
            juce::String b2;
            check (p.preset.variant == 2 && matchesPreset (p, wi, 2, {}, p.getParams(), b2), "variant switch (Medium -> Aggressive)");
            p.stepPreset (1);
            check (p.preset.id == juce::String (kPresets[wi + 1].id), "next preset");
            p.stepPreset (-1);
            check (p.preset.id == juce::String (kPresets[wi].id), "previous preset");
            edit (p, eq_midGain, 4.0f);
            check (p.preset.dirty, "editing marks the preset modified");
            return true;
        });

        add ("undo", [this]
        {
            auto& p = *proc;
            std::printf ("Undo / redo\n");
            p.loadFactoryPreset (0, 1);
            const auto a = p.getParams();
            p.loadFactoryPreset (presetIndexById ("phonk-grit"), 2);
            const auto b = p.getParams();
            edit (p, comp_ratio, 7.5f);
            check (p.canUndo() && p.undoName() == "Ratio", "undo step named after the edit (" + p.undoName() + ")");
            p.undo();
            check (p.getParams() == b, "undo restores the previous values");
            p.undo();
            check (p.getParams() == a, "second undo goes back to the earlier preset");
            p.redo();
            p.redo();
            check (near (comp_ratio, p.get (comp_ratio), 7.5f), "redo re-applies both steps");
            // a gesture (begin..end with many changes) is one step
            const auto before = p.getParams();
            p.beginEdit ("drag");
            for (int k = 0; k < 20; ++k) p.setOne (eq_lowGain, (float) k * 0.5f);
            p.endEdit();
            p.undo();
            check (p.getParams() == before, "a drag is a single undo step");
            return true;
        });

        add ("locks", [this]
        {
            auto& p = *proc;
            std::printf ("Locks\n");
            p.loadFactoryPreset (0, 1);
            edit (p, eq_midGain, 3.0f);
            edit (p, comp_threshold, -33.0f);
            p.setModuleLocked ("eq", true);
            check (p.isModuleLocked ("eq") && ! p.isModuleLocked ("comp"), "lock one module");
            const auto before = p.getParams();
            const int bp = presetIndexById ("bright-pop");
            p.loadFactoryPreset (bp, 2);
            juce::String b;
            LockSet lk;
            for (int i = 0; i < kNumParams; ++i) if (juce::String (kParams[i].module) == "eq") lk.set ((size_t) i);
            check (near (eq_midGain, p.get (eq_midGain), 3.0f) && matchesPreset (p, bp, 2, lk, before, b), "preset skips locked EQ, loads the rest " + b);
            edit (p, eq_midGain, -2.0f);
            check (near (eq_midGain, p.get (eq_midGain), -2.0f), "locked parameters still follow your own edits");
            p.toggleLock (comp_threshold);
            check (p.locks.test ((size_t) comp_threshold) && ! p.isModuleLocked ("comp"), "single-parameter lock");
            p.setModuleLocked ("eq", false);
            p.toggleLock (comp_threshold);
            check (! p.locks.any(), "unlock");
            return true;
        });

        add ("slots", [this]
        {
            auto& p = *proc;
            std::printf ("A/B/C/D slots\n");
            p.loadFactoryPreset (0, 1);
            edit (p, global_intensity, 40.0f);
            const auto a = p.getParams();
            p.switchSlot (1);
            check (p.getActiveSlot() == 1 && p.getParams() == a && p.slotUsed (1), "empty slot B starts from A");
            edit (p, reverb_mix, 77.0f);
            edit (p, global_intensity, 90.0f);
            p.switchSlot (0);
            check (near (reverb_mix, p.get (reverb_mix), a[(size_t) reverb_mix]), "back to A restores A");
            check (near (global_intensity, p.get (global_intensity), 90.0f), "slots keep the current intensity (session setting)");
            p.switchSlot (1);
            check (near (reverb_mix, p.get (reverb_mix), 77.0f), "B keeps its own settings");
            p.loadFactoryPreset (presetIndexById ("trap-sing"), 0);
            p.switchSlot (0);
            check (p.preset.id == "default-match", "slot A brings back its preset name");
            p.switchSlot (1);
            check (p.preset.id == "trap-sing" && p.preset.variant == 0, "slot B keeps the preset loaded into it");
            p.copyActiveSlotTo (3);
            check (p.slotUsed (3), "copy B to D");
            p.switchSlot (0);
            return true;
        });

        add ("modules", [this]
        {
            auto& p = *proc;
            std::printf ("Module copy / paste / reset\n");
            p.loadFactoryPreset (presetIndexById ("rap-hiphop"), 1);
            const float th = p.get (comp_threshold), ra = p.get (comp_ratio);
            p.copyModule ("comp");
            edit (p, comp_threshold, -5.0f);
            edit (p, comp_ratio, 1.5f);
            check (p.hasClipboard ("comp") && ! p.hasClipboard ("eq"), "clipboard holds the comp module only");
            p.pasteModule ("comp");
            check (near (comp_threshold, p.get (comp_threshold), th) && near (comp_ratio, p.get (comp_ratio), ra), "paste restores the copied values");
            edit (p, comp_threshold, -5.0f);
            p.resetModule ("comp");
            check (near (comp_threshold, p.get (comp_threshold), th), "reset module goes back to the loaded preset");
            return true;
        });

        add ("user presets", [this]
        {
            auto& p = *proc;
            std::printf ("User presets\n");
            p.loadFactoryPreset (presetIndexById ("slayr-rage"), 2);
            edit (p, eq_highGain, 5.5f);
            edit (p, sat_character, 1.0f);
            const auto saved = p.getParams();
            juce::String err;
            check (p.saveUserPreset ("My Test Preset", err), "save user preset " + err);
            auto file = VocalMatcherProcessor::userPresetDir().getChildFile ("My Test Preset.vmpreset");
            check (file.existsAsFile() && p.preset.user && ! p.preset.dirty, "file written: " + file.getFullPathName());
            const auto json = juce::JSON::parse (file);
            auto* po = json.getProperty ("params", {}).getDynamicObject();
            check (po != nullptr && po->getProperty ("sat.character").toString() == "tube" && (bool) po->getProperty ("eq.on")
                       && po->getProperty ("shifter.bitDepth").isInt()
                       && (int) po->getProperty ("shifter.bitDepth") == juce::String (kParams[shifter_bitDepth].choices[(int) saved[(size_t) shifter_bitDepth]]).getIntValue() && ! po->hasProperty ("global.bypass") && ! po->hasProperty ("global.intensity"),
                   "prototype-compatible JSON (choices by name, numeric bit depth, no session params)");
            p.loadFactoryPreset (0, 1);
            check (p.loadUserPreset (file, err), "load user preset " + err);
            bool same = true;
            for (int i = 0; i < kNumParams; ++i)
                if (kParams[i].preset && ! kParams[i].songDependent && ! near (i, p.get (i), saved[(size_t) i])) same = false;
            check (same && p.preset.name == "My Test Preset", "user preset restores every preset parameter");
            check (p.saveUserPreset ("My Test Preset", err) && (int) juce::JSON::parse (file).getProperty ("version", 0) == 2, "saving again bumps the preset version");
            // a preset written by the browser prototype (store.js export)
            auto proto = VocalMatcherProcessor::userPresetDir().getParentDirectory().getChildFile ("proto.json");
            proto.replaceWithText (R"({"name":"From Prototype","schema":2,"version":1,"params":{"eq.midGain":-3.5,"sat.character":"hard","shifter.bitDepth":8,"reverb.on":true,"reverb.decay":2.5,"delay.division":"1/8d","unknown.param":5}})");
            check (p.importPreset (proto, err), "import a prototype preset " + err);
            check (near (eq_midGain, p.get (eq_midGain), -3.5f) && (int) p.get (sat_character) == 2 && (int) p.get (shifter_bitDepth) == 1
                       && p.get (reverb_on) > 0.5f && near (reverb_decay, p.get (reverb_decay), 2.5f) && (int) p.get (delay_division) == 2
                       && near (comp_ratio, p.get (comp_ratio), kParams[comp_ratio].def),
                   "prototype values mapped (choices, bools, numbers; missing params -> defaults)");
            auto exported = VocalMatcherProcessor::userPresetDir().getParentDirectory().getChildFile ("export.vmpreset");
            check (p.exportPreset (exported) && juce::JSON::parse (exported).getProperty ("params", {}).getDynamicObject() != nullptr, "export");
            auto bad = VocalMatcherProcessor::userPresetDir().getParentDirectory().getChildFile ("bad.vmpreset");
            bad.replaceWithText ("not json");
            check (! p.loadUserPreset (bad, err) && err.isNotEmpty(), "broken file is refused with a message (" + err + ")");
            check (p.getUserPresetFiles().size() == 2, "user preset list (" + juce::String (p.getUserPresetFiles().size()) + ")");
            p.toggleFavourite ("user:My Test Preset.vmpreset");
            p.toggleFavourite ("bright-pop");
            check (p.isFavourite ("bright-pop"), "favourite added");
            check (p.deleteUserPreset (file) && ! file.existsAsFile() && ! p.isFavourite ("user:My Test Preset.vmpreset"), "delete user preset (and its favourite)");
            return true;
        });

        add ("state", [this]
        {
            auto& p = *proc;
            std::printf ("Session state (host save / load)\n");
            p.loadFactoryPreset (presetIndexById ("westwood-punch"), 0);
            edit (p, eq_lowGain, -4.25f);
            edit (p, autotune_key, 9.0f);
            p.setModuleLocked ("reverb", true);
            p.switchSlot (2);
            edit (p, delay_mix, 33.0f);
            p.uiPage = 1;
            p.uiWidth = 1300;
            juce::MemoryBlock mb;
            p.getStateInformation (mb);
            proc2 = std::make_unique<VocalMatcherProcessor>();
            proc2->setStateInformation (mb.getData(), (int) mb.getSize());
            auto& q = *proc2;
            bool same = true;
            for (int i = 0; i < kNumParams; ++i) if (! near (i, q.get (i), p.get (i))) same = false;
            check (same, "all 75 parameters restored");
            check (q.preset.id == p.preset.id && q.preset.variant == 0 && q.preset.dirty == p.preset.dirty, "preset name / variant / modified flag restored");
            check (q.isModuleLocked ("reverb") && ! q.isModuleLocked ("eq"), "locks restored");
            check (q.getActiveSlot() == 2 && q.slotUsed (0) && q.slotUsed (2), "slots restored");
            check (q.uiPage == 1 && q.uiWidth == 1300, "editor page and size restored");
            check (VocalMatcherProcessor::userPresetDir().getParentDirectory().getChildFile ("settings.json").existsAsFile() && q.isFavourite ("bright-pop"), "favourites are global (settings.json)");
            p.setModuleLocked ("reverb", false);
            p.switchSlot (0);
            p.uiPage = 0;
            return true;
        });

        add ("audio", [this]
        {
            std::printf ("Audio: layouts, bypass, mono -> stereo\n");
            VocalMatcherProcessor p;
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses.add (juce::AudioChannelSet::mono());
            l.outputBuses.add (juce::AudioChannelSet::stereo());
            check (p.checkBusesLayoutSupported (l) && p.setBusesLayout (l), "mono in / stereo out supported");
            juce::AudioProcessor::BusesLayout bad;
            bad.inputBuses.add (juce::AudioChannelSet::create5point1());
            bad.outputBuses.add (juce::AudioChannelSet::create5point1());
            check (! p.checkBusesLayoutSupported (bad), "5.1 refused");
            p.prepareToPlay (48000.0, 256);
            juce::AudioBuffer<float> buf (2, 256);
            juce::MidiBuffer midi;
            double ph = 0;
            float peak = 0;
            bool finite = true;
            for (int blk = 0; blk < 400; ++blk)
            {
                buf.clear();
                for (int i = 0; i < 256; ++i) { buf.setSample (0, i, 0.3f * (float) std::sin (ph)); ph += 2 * juce::MathConstants<double>::pi * 220.0 / 48000.0; }
                p.processBlock (buf, midi);
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < 256; ++i) { const float s = buf.getSample (c, i); finite &= std::isfinite (s); if (blk > 50) peak = juce::jmax (peak, std::abs (s)); }
            }
            check (finite && peak > 0.05f, "mono input reaches both outputs (peak " + juce::String (peak, 3) + ")");
            p.getBypassParameter()->setValueNotifyingHost (1.0f);
            // bypassed output = input delayed by the reported latency (both channels, mono input)
            const int lat = p.getLatencySamples();
            std::vector<float> in, outL, outR;
            for (int blk = 0; blk < 200; ++blk)
            {
                for (int i = 0; i < 256; ++i) { const float x = 0.3f * (float) std::sin (ph); in.push_back (x); buf.setSample (0, i, x); buf.setSample (1, i, 0.0f); ph += 2 * juce::MathConstants<double>::pi * 220.0 / 48000.0; }
                p.processBlock (buf, midi);
                for (int i = 0; i < 256; ++i) { outL.push_back (buf.getSample (0, i)); outR.push_back (buf.getSample (1, i)); }
            }
            float maxDiff = 0;
            for (size_t n = 4096; n < in.size(); ++n)
                maxDiff = juce::jmax (maxDiff, std::abs (outL[n] - in[n - (size_t) lat]), std::abs (outR[n] - in[n - (size_t) lat]));
            check (maxDiff < 1e-5f, "bypass = dry input delayed by the latency, both channels (max error " + juce::String (maxDiff, 7) + ")");
            check (p.getBypassParameter() == p.getParameters()[global_bypass], "host bypass = global.bypass");
            return true;
        });

        if (ref == juce::File()) return;

        add ("load sources", [this]
        {
            std::printf ("Match through the processor (%s vs %s)\n", ref.getFileName().toRawUTF8(), mine.getFileName().toRawUTF8());
            proc->loadFactoryPreset (0, 1);
            proc->loadSourceFile (Src::reference, ref);
            proc->loadSourceFile (Src::target, mine);
            return true;
        });
        add ("wait sources", [this] { return proc->hasBothSources() && proc->canMatch(); });
        add ("start match", [this]
        {
            auto& p = *proc;
            check (p.getSource (Src::reference).loaded && p.getSource (Src::target).lufsFinite, "both files analysed");
            edit (p, global_intensity, 100.0f);
            before = p.getParams();
            p.startMatch();
            check (p.isMatching(), "match started in the background");
            return true;
        });
        add ("wait match", [this] { return ! proc->isMatching(); });
        add ("check match", [this]
        {
            auto& p = *proc;
            const auto& m = p.getLastMatch();
            check (m.valid && m.qualityAfter > m.qualityBefore, "quality improved " + juce::String (m.qualityBefore) + "% -> " + juce::String (m.qualityAfter) + "%");
            check (p.canUndo() && p.undoName() == "Match", "match is one undo step");
            int changed = 0;
            for (int i = 0; i < kNumParams; ++i) if (! near (i, p.get (i), before[(size_t) i])) ++changed;
            check (changed > 5, juce::String (changed) + " parameters set by Match");
            // live intensity re-blend
            const float full = p.get (eq_lowGain), orig = before[(size_t) eq_lowGain];
            p.setOne (global_intensity, 50.0f);
            p.applyIntensity();
            check (near (eq_lowGain, p.get (eq_lowGain), sanitize (eq_lowGain, orig + (full - orig) * 0.5)), "intensity 50% re-blends halfway (eq.lowGain " + juce::String (p.get (eq_lowGain), 2) + ")");
            p.setOne (global_intensity, 0.0f);
            p.applyIntensity();
            bool back = true;
            for (int i = 0; i < kNumParams; ++i)
                if ((kParams[i].preset || i == global_output) && ! near (i, p.get (i), before[(size_t) i])) back = false;
            check (back, "intensity 0% returns to the pre-match settings");
            p.undo();
            return true;
        });
        add ("lock vs match", [this]
        {
            auto& p = *proc;
            p.loadFactoryPreset (0, 1);
            p.setModuleLocked ("eq", true);
            before = p.getParams();
            p.startMatch();
            return true;
        });
        add ("wait match 2", [this] { return ! proc->isMatching(); });
        add ("check lock", [this]
        {
            auto& p = *proc;
            bool eqSame = true;
            for (int i = 0; i < kNumParams; ++i) if (juce::String (kParams[i].module) == "eq" && ! near (i, p.get (i), before[(size_t) i])) eqSame = false;
            check (eqSame && p.getLastMatch().valid, "Match leaves the locked EQ alone");
            p.setModuleLocked ("eq", false);
            return true;
        });
        // MATCH with only a reference: a preset estimated from the reference alone
        add ("reference only", [this]
        {
            auto& p = *proc;
            p.loadFactoryPreset (0, 1);
            p.clearSource (Src::target);
            check (p.canMatch() && p.matchIsReferenceOnly(), "MATCH available with only a reference loaded");
            edit (p, global_intensity, 100.0f);
            before = p.getParams();
            refMadeBefore = p.referencePresetsMade();
            waited = 0;
            editor.reset (dynamic_cast<VocalMatcherEditor*> (p.createEditorAndMakeActive()));
            p.startMatch();
            check (p.isMatching(), "reference-only preset started in the background");
            return true;
        });
        add ("wait reference only", [this] { return ! proc->isMatching(); });
        add ("w", [this] { return ++waited > 10; });
        add ("check reference only", [this]
        {
            auto& p = *proc;
            const auto& m = p.getLastMatch();
            check (m.valid && m.referenceOnly && ! m.autoMix && m.notes.size() >= 5, "reference-only result with " + juce::String (m.notes.size()) + " notes");
            check (p.referencePresetsMade() == refMadeBefore + 1, "counted once");
            check (p.canUndo() && p.undoName() == "Preset from reference", "one undo step (" + p.undoName() + ")");
            int changed = 0;
            for (int i = 0; i < kNumParams; ++i) if (! near (i, p.get (i), before[(size_t) i])) ++changed;
            check (changed >= 3, juce::String (changed) + " parameters set from the reference alone");
            bool untouched = true;
            for (int id : { sat_on, double_on, chorus_on, delay_on, shifter_on })
                if (! near (id, p.get (id), before[(size_t) id])) untouched = false;
            check (untouched, "saturation / doubler / chorus / delay / pitch shift not touched");
            auto* mm = juce::ModalComponentManager::getInstance();
            const bool dialog = mm->getNumModalComponents() > 0 && dynamic_cast<juce::AlertWindow*> (mm->getModalComponent (0)) != nullptr;
            check (dialog, "editor shows the notes with Save As");
            mm->cancelAllModalComponents();
            p.undo();
            bool back = true;
            for (int i = 0; i < kNumParams; ++i) if (! near (i, p.get (i), before[(size_t) i])) back = false;
            check (back, "undo restores the settings from before");
            p.loadSourceFile (Src::target, mine);
            waited = 0;
            return true;
        });
        add ("close editor", [this] { if (++waited < 5) return false; editor.reset(); return true; });
        add ("wait target", [this] { return proc->hasBothSources(); });
        add ("start auto mix", [this]
        {
            auto& p = *proc;
            p.loadFactoryPreset (0, 1);
            edit (p, global_intensity, 100.0f);
            p.autoMixPrefs.style = vm::kStyleTrap;
            p.autoMixPrefs.character = 0.8f;
            p.autoMixPrefs.effects = 0.5f;
            before = p.getParams();
            check (p.canAutoMix(), "Auto Mix available with only your vocal loaded");
            p.startAutoMix();
            check (p.isMatching() && p.isAutoMixRunning(), "Auto Mix started in the background");
            return true;
        });
        add ("wait auto mix", [this] { return ! proc->isMatching(); });
        add ("check auto mix", [this]
        {
            auto& p = *proc;
            const auto& m = p.getLastMatch();
            check (m.valid && m.autoMix && m.notes.size() >= 8, "Auto Mix result with " + juce::String (m.notes.size()) + " explained decisions");
            check (std::abs (m.lufsAfter + 18.0f) < 1.0f && m.truePeakAfter < 0.0f,
                   "Auto Mix result " + juce::String (m.lufsAfter, 1) + " LUFS, true peak " + juce::String (m.truePeakAfter, 1) + " dBTP");
            check (p.canUndo() && p.undoName() == "Auto Mix", "Auto Mix is one undo step");
            int changed = 0;
            for (int i = 0; i < kNumParams; ++i) if (! near (i, p.get (i), before[(size_t) i])) ++changed;
            check (changed > 10, juce::String (changed) + " parameters set by Auto Mix");
            const auto after = p.getParams();
            p.setCompareBefore (true);
            bool atBefore = true;
            for (int i = 0; i < kNumParams; ++i) if ((kParams[i].preset || i == global_output) && ! near (i, p.get (i), before[(size_t) i])) atBefore = false;
            p.setCompareBefore (false);
            bool atAfter = true;
            for (int i = 0; i < kNumParams; ++i) if (! near (i, p.get (i), after[(size_t) i])) atAfter = false;
            check (atBefore && atAfter, "Show Before / Show After switch between the two settings");

            // state round trip keeps the result, its notes and the Auto Mix settings
            juce::MemoryBlock mb;
            p.getStateInformation (mb);
            VocalMatcherProcessor q;
            q.setStateInformation (mb.getData(), (int) mb.getSize());
            const auto& qm = q.getLastMatch();
            check (qm.valid && qm.autoMix && qm.notes.size() == m.notes.size() && q.autoMixPrefs.style == vm::kStyleTrap
                       && std::abs (q.autoMixPrefs.character - 0.8f) < 1e-4f,
                   "saved session restores the Auto Mix result, notes and settings");

            p.revertLastMatch();
            bool reverted = true;
            for (int i = 0; i < kNumParams; ++i) if ((kParams[i].preset || i == global_output) && ! near (i, p.get (i), before[(size_t) i])) reverted = false;
            check (reverted && ! p.getLastMatch().valid, "Undo Auto Mix restores every setting");
            p.undo();
            bool redone = true;
            for (int i = 0; i < kNumParams; ++i) if (! near (i, p.get (i), after[(size_t) i])) redone = false;
            check (redone, "undoing the revert brings the Auto Mix settings back");
            return true;
        });
        add ("load beat", [this]
        {
            beatFile = writeTestBeat();
            check (beatFile.existsAsFile(), "wrote a synthetic test beat");
            proc->loadBeatFile (beatFile);
            check (proc->getBeat().analysing, "beat analysis started in the background");
            return true;
        });
        add ("wait beat", [this] { return ! proc->getBeat().analysing; });
        add ("check beat", [this]
        {
            auto& p = *proc;
            const auto& bt = p.getBeat();
            check (bt.loaded && (std::abs (bt.bpm - 120) < 1 || std::abs (bt.bpmAlternative - 120) < 1),
                   "beat analysed: " + juce::String (bt.bpm, 2) + " BPM (alt " + juce::String (bt.bpmAlternative, 2) + "), " + bt.keyText + ", " + juce::String (bt.lufs, 1) + " LUFS");
            check (bt.keyText.startsWith ("A minor"), "beat key A minor (" + bt.keyText + ")");
            const float b0 = bt.bpm, alt = bt.bpmAlternative;
            p.swapBeatTempo();
            check (std::abs (p.getBeat().bpm - alt) < 1e-3f && std::abs (p.getBeat().bpmAlternative - b0) < 1e-3f, "x2 / 1/2 tempo swaps the estimate and its alternative");
            p.swapBeatTempo();
            // a saved session reloads the beat (and the tempo choice) from its file
            juce::MemoryBlock mb;
            p.getStateInformation (mb);
            proc2 = std::make_unique<VocalMatcherProcessor>();
            proc2->setStateInformation (mb.getData(), (int) mb.getSize());
            check (proc2->getBeat().analysing && proc2->getBeat().path == beatFile.getFullPathName(), "saved session reloads the beat file");
            edit (p, global_intensity, 100.0f);
            p.autoMixPrefs.style = vm::kStyleHipHop;
            p.autoMixPrefs.balanceDb = -2.0f;
            before = p.getParams();
            p.startAutoMix();
            return true;
        });
        add ("wait beat 2", [this] { return ! proc->isMatching() && ! proc2->getBeat().analysing; });
        add ("check auto mix beat", [this]
        {
            auto& p = *proc;
            const auto& m = p.getLastMatch();
            const auto& bt = p.getBeat();
            check (proc2->getBeat().loaded && std::abs (proc2->getBeat().bpm - bt.bpm) < 0.01f, "reloaded beat has the same tempo");
            check (m.valid && m.autoMix && m.beatName == bt.name, "Auto Mix used the beat (" + m.beatName + ")");
            check (std::abs (m.lufsTarget - (bt.lufs - 2.0f)) < 0.05f && std::abs (m.lufsAfter - m.lufsTarget) < 1.0f,
                   "vocal " + juce::String (m.lufsAfter, 1) + " LUFS for target " + juce::String (m.lufsTarget, 1) + " (beat " + juce::String (bt.lufs, 1) + " LUFS - 2 dB)");
            juce::String tempoNote;
            for (auto& n : m.notes) if (n.startsWith ("Tempo")) tempoNote = n;
            check (std::abs (p.get (global_tempo) - bt.bpm) < 0.05f, "tempo parameter set from the beat (" + juce::String (p.get (global_tempo), 2) + " BPM): " + tempoNote);
            p.revertLastMatch();
            check (near (global_tempo, p.get (global_tempo), before[(size_t) global_tempo]) && near (autotune_key, p.get (autotune_key), before[(size_t) autotune_key]),
                   "Undo Auto Mix restores tempo and key too");
            p.clearBeat();
            check (! p.getBeat().loaded, "beat removed");
            proc2.reset();
            beatFile.deleteFile();
            return true;
        });
        buildStudioSteps (add);
    }

    //==========================================================================
    // Standalone studio (forced on: the test app is not the standalone wrapper). No audio device here:
    // processBlock is called directly with a synthetic "microphone" signal.
    static float micSignal (int64_t i)
    {
        const double t = (double) i / 48000.0;
        return (float) (0.4 * std::sin (2 * juce::MathConstants<double>::pi * 220.0 * t) * (0.6 + 0.4 * std::sin (2 * juce::MathConstants<double>::pi * 3.0 * t))
                        + ((i % 12000) == 0 ? 0.5 : 0.0));
    }

    /** Run n blocks of 512 through processBlock with the mic signal (or silence) on every input. Returns the output peak. */
    float runBlocks (VocalMatcherProcessor& p, int blocks, bool withMic, int64_t& pos)
    {
        juce::AudioBuffer<float> buf (juce::jmax (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), 512);
        juce::MidiBuffer midi;
        float peak = 0;
        for (int b = 0; b < blocks; ++b)
        {
            buf.clear();
            for (int c = 0; c < p.getTotalNumInputChannels(); ++c)
                for (int i = 0; i < 512; ++i) buf.setSample (c, i, withMic ? micSignal (pos + i) : 0.0f);
            pos += 512;
            p.processBlock (buf, midi);
            for (int c = 0; c < p.getTotalNumOutputChannels(); ++c) peak = juce::jmax (peak, buf.getMagnitude (c, 0, 512));
        }
        return peak;
    }

    static bool readWav (const juce::File& f, juce::AudioBuffer<float>& out, double& rate, int& bits)
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> r (wav.createReaderFor (f.createInputStream().release(), true));
        if (r == nullptr) return false;
        out.setSize ((int) r->numChannels, (int) r->lengthInSamples);
        r->read (&out, 0, (int) r->lengthInSamples, 0, true, true);
        rate = r->sampleRate;
        bits = (int) r->bitsPerSample;
        return true;
    }

    template <typename Add>
    void buildStudioSteps (Add& add)
    {
        add ("studio setup", [this]
        {
            sessionsRoot = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("vm-test-sessions");
            sessionsRoot.deleteRecursively();
            {
                VocalMatcherProcessor plain;
                juce::String why;
                const bool refused = ! plain.canRecord (&why);
                check (! plain.isStudioAvailable() && refused && why.contains ("standalone"),
                       "outside the standalone app the studio is off and recording is refused (" + why + ")");
            }
            studioProc = std::make_unique<VocalMatcherProcessor>();
            auto& p = *studioProc;
            p.forceStudioForTests (true);
            p.setSessionsRootForTests (sessionsRoot);
            p.prepareToPlay (48000.0, 512);
            juce::String why;
            const bool can = p.canRecord (&why);
            check (p.isStudioAvailable() && can, "studio available, recording possible " + why);
            beatFile = writeTestBeat();
            p.loadBeatFile (beatFile);
            return true;
        });
        add ("studio wait beat", [this] { return ! studioProc->getBeat().analysing && studioProc->getStudio().contentLength() > 0 && ! studioProc->getBeatOverview().empty(); });
        add ("studio record", [this]
        {
            auto& p = *studioProc;
            check (std::abs (p.studioLengthSec() - 16.0) < 0.01, "beat ready for playback (" + juce::String (p.studioLengthSec(), 3) + " s, overview "
                   + juce::String ((int) p.getBeatOverview().size()) + " points)");
            p.setMonitor (vm::Monitor::off);
            p.studioSeekSeconds (1.0);
            p.studioRecord();
            check (p.getStudio().isRecording() && p.getSessionFolder().isDirectory(), "recording into " + p.getSessionFolder().getFullPathName());
            micPos = 0;
            const float pk = runBlocks (p, recBlocks, true, micPos);
            check (pk > 0.05f, "the beat plays while recording (output peak " + juce::String (pk, 3) + ", monitor off)");
            p.studioRecord();   // stop
            check (! p.getStudio().isRecording() && p.getTakes().size() == 1, "stop keeps the take");
            return true;
        });
        add ("studio wait take", [this] { return studioProc->getActiveTake() == 0 && ! studioProc->getTakeOverview().empty() && studioProc->getSource (Src::target).loaded; });
        add ("studio check take", [this]
        {
            auto& p = *studioProc;
            const auto t = p.getTakes()[0];
            juce::AudioBuffer<float> b;
            double rate = 0;
            int bits = 0;
            const bool ok = readWav (t.file, b, rate, bits);
            check (ok && t.name == "Take 1" && t.file.getFileName() == "Take 1.wav", "take file " + t.file.getFullPathName());
            check (ok && b.getNumChannels() == 1 && bits == 24 && std::abs (rate - 48000.0) < 1e-6 && b.getNumSamples() == recBlocks * 512,
                   "24-bit mono WAV at 48 kHz with every recorded sample (" + juce::String (b.getNumSamples()) + " of " + juce::String (recBlocks * 512) + ")");
            float maxErr = 0;
            for (int i = 0; ok && i < b.getNumSamples(); ++i) maxErr = juce::jmax (maxErr, std::abs (b.getSample (0, i) - micSignal (i)));
            check (ok && maxErr < 1e-6f, "the file is the dry input, sample for sample (max error " + juce::String (maxErr, 9) + ")");
            check (std::abs (t.startSec - 1.0) < 1e-9 && std::abs (p.getTakeStartSec() - 1.0) < 1e-9, "take placed at the record position (1.000 s; no device latency here)");
            check (p.getSource (Src::target).loaded && p.getSource (Src::target).name == "Take 1", "the take is YOUR VOCAL (" + p.getSource (Src::target).name + ")");
            // playback: beat + take through the chain
            p.studioSeekSeconds (0.0);
            p.studioPlay();
            check (p.getStudio().isPlaying(), "play");
            int64_t mp = 0;
            const float pk = runBlocks (p, 200, false, mp);
            check (pk > 0.05f && p.studioPositionSec() > 2.0, "playback runs (" + juce::String (p.studioPositionSec(), 2) + " s, peak " + juce::String (pk, 3) + ")");
            p.studioStop();
            runBlocks (p, 1, false, mp);   // the audio thread applies the stop on its next block
            check (! p.getStudio().isPlaying() && p.studioPositionSec() < 0.001, "stop returns to where playback started");
            // a second, shorter take at 5 s
            p.studioSeekSeconds (5.0);
            p.studioRecord();
            micPos = 0;
            runBlocks (p, 94, true, micPos);
            p.studioStop();
            check (p.getTakes().size() == 2 && p.getTakes()[1].name == "Take 2", "second take");
            return true;
        });
        add ("studio wait take 2", [this] { return studioProc->getActiveTake() == 1 && ! studioProc->getSource (Src::target).analysing && studioProc->getSource (Src::target).name == "Take 2"; });
        add ("studio select", [this]
        {
            auto& p = *studioProc;
            check (std::abs (p.getTakeStartSec() - 5.0) < 1e-9, "take 2 at 5.000 s");
            p.selectTake (0);
            return true;
        });
        add ("studio wait select", [this] { return studioProc->getActiveTake() == 0 && ! studioProc->getSource (Src::target).analysing && studioProc->getSource (Src::target).name == "Take 1"; });
        add ("studio export", [this]
        {
            auto& p = *studioProc;
            check (std::abs (p.getTakeStartSec() - 1.0) < 1e-9, "selecting take 1 makes it active and YOUR VOCAL again");
            vm::StudioMix m = p.getStudioMix();
            m.beat.gainDb = -3.0f;
            m.masterDb = -1.0f;
            p.setStudioMix (m);
            p.exportStudio();
            check (p.isExporting(), "export started in the background");
            return true;
        });
        add ("studio wait export", [this] { return ! studioProc->isExporting(); });
        add ("studio check export", [this]
        {
            auto& p = *studioProc;
            juce::AudioBuffer<float> mix, voc;
            double r1 = 0, r2 = 0;
            int b1 = 0, b2 = 0;
            const bool ok = readWav (p.lastExportMix, mix, r1, b1) && readWav (p.lastExportVocal, voc, r2, b2);
            check (ok && p.lastExportMix.getFileName() == "Take 1 - Mix.wav" && p.lastExportMix.getParentDirectory().getFileName() == "Exports",
                   "export files " + p.lastExportMix.getFullPathName() + " / " + p.lastExportVocal.getFileName());
            const double len = ok ? mix.getNumSamples() / r1 : 0;
            check (ok && b1 == 24 && mix.getNumChannels() == 2 && voc.getNumChannels() == 2 && voc.getNumSamples() == mix.getNumSamples() && std::abs (len - 18.0) < 0.01,
                   "24-bit stereo, beat length + 2 s tail (" + juce::String (len, 3) + " s)");
            float pre = 0, during = 0;
            for (int c = 0; ok && c < 2; ++c)
            {
                pre = juce::jmax (pre, voc.getMagnitude (c, 0, (int) (0.9 * 48000)));
                during = juce::jmax (during, voc.getMagnitude (c, (int) (1.1 * 48000), (int) (2.0 * 48000)));
            }
            check (ok && pre < 1e-4f && during > 0.01f, "vocal stem is silent before the take and has the take at 1 s (peak before "
                   + juce::String (juce::Decibels::gainToDecibels (pre, -200.0f), 1) + " dB, during " + juce::String (juce::Decibels::gainToDecibels (during), 1) + " dB)");
            // state round trip
            p.latencyOffsetMs = 7.0f;
            p.setMonitor (vm::Monitor::dry);
            juce::MemoryBlock mb;
            p.getStateInformation (mb);
            proc2 = std::make_unique<VocalMatcherProcessor>();
            proc2->forceStudioForTests (true);
            proc2->prepareToPlay (48000.0, 512);
            proc2->setStateInformation (mb.getData(), (int) mb.getSize());
            const auto& t2 = proc2->getTakes();
            const auto m2 = proc2->getStudioMix();
            check (t2.size() == 2 && t2[0].file == p.getTakes()[0].file && std::abs (t2[1].startSec - 5.0) < 1e-9 && proc2->getActiveTake() == 0
                       && proc2->getSessionFolder() == p.getSessionFolder(),
                   "saved session restores the takes, their positions and the active take");
            check (std::abs (m2.beat.gainDb + 3.0f) < 1e-4f && std::abs (m2.masterDb + 1.0f) < 1e-4f && proc2->getMonitor() == vm::Monitor::dry
                       && std::abs (proc2->latencyOffsetMs - 7.0f) < 1e-4f,
                   "saved session restores the mixer, monitor and record offset");
            // remove keeps the file
            const auto f0 = p.getTakes()[0].file;
            p.removeTake (0);
            check (p.getTakes().size() == 1 && f0.existsAsFile(), "removing a take keeps its WAV file");
            p.newSession();
            check (p.getTakes().empty() && p.getSessionFolder() == juce::File(), "new session starts empty");
            return true;
        });
        add ("studio wait reload", [this] { return proc2->getActiveTake() == 0 && ! proc2->getTakeOverview().empty(); });
        add ("studio cleanup", [this]
        {
            check (std::abs (proc2->getTakeStartSec() - 1.0) < 1e-9, "reloaded session plays the active take from its file");
            proc2.reset();
            studioProc.reset();
            sessionsRoot.deleteRecursively();
            beatFile.deleteFile();
            return true;
        });
    }

    //==========================================================================
    void shot (const juce::String& name)
    {
        editor->resized();
        auto img = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
        auto f = outDir.getChildFile (name + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat png;
        check (os.openedOk() && png.writeImageToStream (img, os), "wrote " + f.getFileName());
    }

    void buildSnapshotSteps()
    {
        auto add = [this] (const juce::String& name, Step s) { steps.push_back ({ name, std::move (s) }); };
        add ("open", [this]
        {
            proc = std::make_unique<VocalMatcherProcessor>();
            proc->prepareToPlay (48000.0, 512);
            editor.reset (dynamic_cast<VocalMatcherEditor*> (proc->createEditorAndMakeActive()));
            editor->setSize (VocalMatcherEditor::baseWidth, VocalMatcherEditor::baseHeight);
            return true;
        });
        auto wait = [this] (int n) { return [this, n] { return ticks >= n; }; };
        add ("w", wait (5));
        add ("voice", [this] { shot ("01-voice"); editor->openDrawer (0); return true; });
        add ("w", wait (3));
        add ("eq", [this] { shot ("02-drawer-eq"); editor->openDrawer (4); proc->setOne (autotune_on, 1.0f); return true; });
        add ("w", wait (3));
        add ("at", [this] { shot ("03-drawer-autotune"); editor->openDrawer (5); return true; });
        add ("w", wait (3));
        add ("sh", [this] { shot ("04-drawer-shifter"); editor->closeDrawer(); editor->setPage (1); return true; });
        add ("w", wait (3));
        add ("space", [this] { shot ("05-space"); editor->openDrawer (11); return true; });
        add ("w", wait (3));
        add ("out", [this] { shot ("06-drawer-output"); editor->closeDrawer(); editor->setPage (0); proc->loadFactoryPreset (presetIndexById ("westwood-emo"), 1); editor->showInfo(); return true; });
        add ("w", wait (3));
        add ("info", [this] { shot ("07-preset-info"); editor->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); return true; });
        add ("scale", [this] { editor->setSize (780, 534); return true; });
        add ("w", wait (3));
        add ("small", [this] { shot ("08-size-75"); editor->setSize (VocalMatcherEditor::baseWidth, VocalMatcherEditor::baseHeight); return true; });
        if (ref == juce::File()) return;
        add ("load", [this] { proc->loadSourceFile (Src::reference, ref); proc->loadSourceFile (Src::target, mine); return true; });
        add ("wait", [this] { return proc->hasBothSources() && proc->canMatch(); });
        add ("w", wait (3));
        add ("loaded", [this] { shot ("09-loaded"); proc->setOne (global_intensity, 100.0f); proc->startMatch(); return true; });
        add ("mid", [this] { if (proc->matchProgress() > 0.3f || ! proc->isMatching()) { shot ("10-matching"); return true; } return false; });
        add ("wait", [this] { return ! proc->isMatching(); });
        add ("w", wait (3));
        add ("matched", [this] { shot ("11-matched"); std::printf ("status: %s\n", proc->getStatus().toRawUTF8()); proc->clearSource (Src::target); proc->startMatch(); return true; });
        add ("wait", [this] { return ! proc->isMatching(); });
        add ("w", wait (8));
        add ("refonly", [this]
        {
            auto* mm = juce::ModalComponentManager::getInstance();
            auto* alert = mm->getNumModalComponents() > 0 ? dynamic_cast<juce::AlertWindow*> (mm->getModalComponent (0)) : nullptr;
            check (alert != nullptr, "reference-only notes dialog open");
            if (alert != nullptr)
            {
                auto img = alert->createComponentSnapshot (alert->getLocalBounds(), true, 2.0f);
                auto f = outDir.getChildFile ("11c-refonly-notes.png");
                f.deleteFile();
                juce::FileOutputStream os (f);
                juce::PNGImageFormat png;
                check (os.openedOk() && png.writeImageToStream (img, os), "wrote " + f.getFileName());
            }
            mm->cancelAllModalComponents();
            shot ("11b-refonly");
            std::printf ("status: %s\n", proc->getStatus().toRawUTF8());
            proc->loadSourceFile (Src::target, mine);
            return true;
        });
        add ("wait", [this] { return proc->hasBothSources(); });
        add ("beatload", [this] { beatFile = writeTestBeat(); proc->loadBeatFile (beatFile); return true; });
        add ("wait", [this] { return ! proc->getBeat().analysing; });
        add ("beat", [this] { proc->startAutoMix(); editor->openAutoMixPanel(); return true; });
        add ("wait", [this] { return ! proc->isMatching(); });
        add ("w", wait (3));
        add ("automix", [this]
        {
            shot ("12-automix");
            std::printf ("status: %s\n", proc->getStatus().toRawUTF8());
            // studio (forced on; the snapshot app is not the standalone wrapper)
            sessionsRoot = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("vm-snapshot-sessions");
            sessionsRoot.deleteRecursively();
            proc->forceStudioForTests (true);
            proc->setSessionsRootForTests (sessionsRoot);
            proc->loadBeatFile (beatFile);
            return true;
        });
        add ("wait", [this] { return ! proc->getBeat().analysing && ! proc->getBeatOverview().empty(); });
        add ("record", [this]
        {
            proc->studioSeekSeconds (2.0);
            proc->studioRecord();
            micPos = 0;
            runBlocks (*proc, 470, true, micPos);   // ~5 s
            proc->studioRecord();
            return true;
        });
        add ("wait", [this] { return proc->getActiveTake() == 0 && ! proc->getTakeOverview().empty() && ! proc->getSource (Src::target).analysing; });
        add ("studio", [this]
        {
            proc->setMonitor (vm::Monitor::dry);
            proc->studioSeekSeconds (3.0);
            proc->studioPlay();
            int64_t mp = 0;
            runBlocks (*proc, 60, true, mp);
            editor->openStudio();
            return true;
        });
        add ("w", wait (2));
        add ("studio shot", [this]
        {
            shot ("13-studio");
            proc->studioStop();
            editor->closeStudio();
            sessionsRoot.deleteRecursively();
            return true;
        });
    }

    std::unique_ptr<VocalMatcherProcessor> proc, proc2, studioProc;
    juce::File sessionsRoot;
    int64_t micPos = 0;
    static constexpr int recBlocks = 282;   // 3.008 s
    std::unique_ptr<VocalMatcherEditor> editor;
    juce::File outDir, ref, mine, beatFile;
    ParamSet before {};
    int passes = 0, failures = 0;
};
} // namespace

START_JUCE_APPLICATION (Runner)
