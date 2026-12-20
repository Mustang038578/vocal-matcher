#include "PluginProcessor.h"
#include "core/RefPreset.h"
#include "PluginEditor.h"
#include <map>

using namespace vm;

namespace
{
const char* const kScaleLabels[] = { "Major", "Minor", "Chromatic", "Dorian", "Phrygian", "Major Pentatonic", "Minor Pentatonic", "Blues", "Arabic", "Custom" };
constexpr int kMaxUndo = 100;
constexpr double kKeepSeconds = 60.0;  // the analysis and the match only use the first minute

bool isSkewedFloat (const ParamDef& d)
{
    const std::string f = d.fmt, id = d.id;
    return (f == "hz" && d.min > 0) || id == "comp.release" || id == "comp.attack";
}

/** Host-visible name: module prefix unless the label already names the module ("EQ Low", "Reverb Mix"). */
juce::String hostName (int i)
{
    static const std::map<std::string, juce::String> mod { { "autotune", "Auto-Tune" }, { "shifter", "Shifter" }, { "eq", "EQ" },
        { "deess", "De-ess" }, { "comp", "Comp" }, { "sat", "Sat" }, { "double", "Doubler" }, { "chorus", "Chorus" },
        { "delay", "Delay" }, { "reverb", "Reverb" }, { "global", "" } };
    const juce::String label = kParams[i].label;
    const auto it = mod.find (kParams[i].module);
    const juce::String m = it != mod.end() ? it->second : juce::String();
    if (m.isEmpty() || label.startsWithIgnoreCase (m) || label.startsWithIgnoreCase (m.substring (0, 3))) return label;
    return m + " " + label;
}

juce::String sliceName (const juce::String& s) { return s.length() > 60 ? s.substring (0, 57) + "..." : s; }

/** Prototype JSON value -> table value (choices by name, bools, numbers). */
std::optional<float> jsonToValue (int index, const juce::var& v)
{
    const ParamDef& d = kParams[index];
    if (d.type == PType::Bool)
    {
        if (v.isBool()) return (bool) v ? 1.0f : 0.0f;
        if (v.isInt() || v.isDouble()) return (double) v > 0.5 ? 1.0f : 0.0f;
        if (v.isString()) { const auto s = v.toString().toLowerCase(); if (s == "true" || s == "on") return 1.0f; if (s == "false" || s == "off") return 0.0f; }
        return {};
    }
    if (d.type == PType::Choice)
    {
        if (v.isString())
            for (int c = 0; c < d.numChoices; ++c)
                if (v.toString().equalsIgnoreCase (d.choices[c])) return (float) c;
        if (v.isInt() || v.isDouble())
        {
            // numeric choices (bit depth): nearest; ties go to the higher value like params.js
            int best = -1;
            double bestD = 1e9;
            for (int c = 0; c < d.numChoices; ++c)
            {
                const double cv = juce::String (d.choices[c]).getDoubleValue();
                const double dd = std::abs (cv - (double) v);
                if (dd <= bestD) { bestD = dd; best = c; }
            }
            if (best >= 0) return (float) best;
        }
        return {};
    }
    if (v.isInt() || v.isDouble() || v.isInt64()) return sanitize (index, (double) v);
    if (v.isString() && v.toString().containsAnyOf ("0123456789")) return sanitize (index, v.toString().getDoubleValue());
    return {};
}

juce::var valueToJson (int index, float v)
{
    const ParamDef& d = kParams[index];
    if (d.type == PType::Bool) return v > 0.5f;
    if (d.type == PType::Choice)
    {
        const juce::String c = d.choices[juce::jlimit (0, d.numChoices - 1, (int) v)];
        if (c.containsOnly ("0123456789")) return c.getIntValue();   // bit depth is numeric in the prototype
        return c;
    }
    if (d.type == PType::Int || d.type == PType::Mask) return (int) v;
    return (double) v;
}
} // namespace

//==============================================================================
juce::String VocalMatcherProcessor::prettyChoice (int index, int c)
{
    const ParamDef& d = kParams[index];
    if (d.type != PType::Choice) return {};
    c = juce::jlimit (0, d.numChoices - 1, c);
    const juce::String id = d.id;
    if (id == "autotune.scale") return kScaleLabels[c];
    if (id == "shifter.bitDepth") return juce::String (d.choices[c]) + " bit";
    if (id == "sat.character" || id == "shifter.character")
    {
        juce::String s (d.choices[c]);
        return s.substring (0, 1).toUpperCase() + s.substring (1);
    }
    return d.choices[c];
}

juce::AudioProcessorValueTreeState::ParameterLayout VocalMatcherProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < kNumParams; ++i)
    {
        const ParamDef& d = kParams[i];
        const juce::ParameterID pid { d.id, 2 };
        const juce::String name = hostName (i);
        auto toText = [i] (float v, int) { return juce::String (formatValue (i, v)); };
        auto fromText = [i] (const juce::String& t)
        {
            double v = t.retainCharacters ("-+.0123456789").getDoubleValue();
            if (t.containsIgnoreCase ("k") && std::string (kParams[i].fmt) == "hz") v *= 1000.0;
            return (float) v;
        };
        switch (d.type)
        {
            case PType::Float:
            {
                juce::NormalisableRange<float> r (d.min, d.max);
                if (isSkewedFloat (d)) r.setSkewForCentre (std::sqrt (d.min * d.max));
                layout.add (std::make_unique<juce::AudioParameterFloat> (pid, name, r, d.def,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction (toText).withValueFromStringFunction (fromText)));
                break;
            }
            case PType::Int:
            case PType::Mask:
                layout.add (std::make_unique<juce::AudioParameterInt> (pid, name, (int) d.min, (int) d.max, (int) d.def,
                    juce::AudioParameterIntAttributes().withStringFromValueFunction ([i] (int v, int) { return juce::String (formatValue (i, v)); })));
                break;
            case PType::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, name, d.def > 0.5f));
                break;
            case PType::Choice:
            {
                juce::StringArray labels;
                for (int c = 0; c < d.numChoices; ++c) labels.add (prettyChoice (i, c));
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, name, labels, (int) d.def));
                break;
            }
        }
    }
    return layout;
}

VocalMatcherProcessor::VocalMatcherProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < kNumParams; ++i)
    {
        params.push_back (apvts.getParameter (kParams[i].id));
        raw.push_back (apvts.getRawParameterValue (kParams[i].id));
        jassert (params.back() != nullptr && raw.back() != nullptr);
    }
    paramBlock.assign ((size_t) kNumParams, 0.0f);
    learnBuffer.resize ((size_t) learnFifo.getTotalSize());
    loadGlobalSettings();

    // Start on the Default Match preset (the prototype's default)
    const int dm = presetIndexById ("default-match");
    setParams (presetValues (dm, 1, getParams(), {}), false, true, true);
    presetBaseline = getParams();

    engine.prepare (44100.0, 512);
    setLatencySamples (engine.getLatencySamples());
    initStudio();
    studio.prepare (44100.0, 512, engine.getLatencySamples());
    startTimerHz (30);

    // Test hook (Standalone): VOCALMATCHER_TEST_REF / VOCALMATCHER_TEST_TARGET load two files and press Match.
    const auto testRef = juce::SystemStats::getEnvironmentVariable ("VOCALMATCHER_TEST_REF", {});
    const auto testTgt = juce::SystemStats::getEnvironmentVariable ("VOCALMATCHER_TEST_TARGET", {});
    if (testRef.isNotEmpty() && testTgt.isNotEmpty())
    {
        autoTestMatch = true;
        juce::MessageManager::callAsync ([this, testRef, testTgt, a = alive]
        {
            if (! a->load()) return;
            loadSourceFile (Source::reference, juce::File (testRef));
            loadSourceFile (Source::target, juce::File (testTgt));
        });
    }
}

VocalMatcherProcessor::~VocalMatcherProcessor()
{
    stopTimer();
    alive->store (false);
    abortMatch.store (true);
    pool.removeAllJobs (true, 20000);
    shutdownStudio();
}

juce::AudioProcessorParameter* VocalMatcherProcessor::getBypassParameter() const { return params[(size_t) global_bypass]; }

bool VocalMatcherProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in == out) return true;
    return in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo();
}

void VocalMatcherProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    engine.prepare (sampleRate, samplesPerBlock);
    engine.snapParams (getParams().data());
    setLatencySamples (engine.getLatencySamples());
    studioPrepare (sampleRate, samplesPerBlock);
}

void VocalMatcherProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    if (numIn == 1 && numOut == 2) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    else for (int c = numIn; c < numOut; ++c) buffer.clear (c, 0, n);

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) hostTempo.store (*bpm);

    if (learning.load())
    {
        const int chans = juce::jmax (1, juce::jmin (numIn, 2));
        const auto scope = learnFifo.write (n);
        auto put = [&] (int dst, int size, int srcOff)
        {
            for (int i = 0; i < size; ++i)
            {
                float s = 0;
                for (int c = 0; c < chans; ++c) s += buffer.getSample (c, srcOff + i);
                learnBuffer[(size_t) (dst + i)] = s / (float) chans;
            }
        };
        put (scope.startIndex1, scope.blockSize1, 0);
        put (scope.startIndex2, scope.blockSize2, scope.blockSize1);
    }

    for (int i = 0; i < kNumParams; ++i) paramBlock[(size_t) i] = raw[(size_t) i]->load (std::memory_order_relaxed);
    if (isStudioAvailable())
    {
        // standalone: the input is the microphone; output = monitoring + beat / take playback (see core/Studio.h)
        studio.process (buffer.getArrayOfWritePointers(), numIn, numOut, n, engine, paramBlock.data(), hostTempo.load(), sink.get());
        return;
    }
    engine.process (buffer.getArrayOfWritePointers(), juce::jmin (2, numOut), n, paramBlock.data(), hostTempo.load());
}

//==============================================================================
ParamSet VocalMatcherProcessor::getParams() const
{
    ParamSet p {};
    for (int i = 0; i < kNumParams; ++i) p[(size_t) i] = raw[(size_t) i]->load();
    return p;
}

void VocalMatcherProcessor::setOne (int i, float v)
{
    auto* p = params[(size_t) i];
    const float norm = p->convertTo0to1 (v);
    if (std::abs (p->getValue() - norm) < 1e-7f && std::abs (raw[(size_t) i]->load() - v) < 1e-6f) return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (norm);
    p->endChangeGesture();
}

void VocalMatcherProcessor::setParams (const ParamSet& values, bool respectLocks, bool presetParamsOnly, bool keepSongParams)
{
    for (int i = 0; i < kNumParams; ++i)
    {
        if (respectLocks && locks.test ((size_t) i)) continue;
        if (presetParamsOnly && ! kParams[i].preset) continue;
        if (keepSongParams && kParams[i].songDependent) continue;
        setOne (i, values[(size_t) i]);
    }
}

//==============================================================================
void VocalMatcherProcessor::beginEdit (const juce::String& name)
{
    if (editDepth++ == 0) pendingEdit = Step { name, getParams() };
}

void VocalMatcherProcessor::endEdit()
{
    if (editDepth == 0) return;
    if (--editDepth > 0 || ! pendingEdit) return;
    if (getParams() != pendingEdit->values)
    {
        undoStack.push_back (*pendingEdit);
        if ((int) undoStack.size() > kMaxUndo) undoStack.erase (undoStack.begin());
        redoStack.clear();
    }
    pendingEdit.reset();
    markDirtyIfUserEdit();
    sendChangeMessageAsync();
}

void VocalMatcherProcessor::loadPresetValues (const ParamSet& values)
{
    // restore every parameter except the session ones (bypass, match intensity)
    for (int i = 0; i < kNumParams; ++i)
        if (i != global_bypass && i != global_intensity) setOne (i, values[(size_t) i]);
}

void VocalMatcherProcessor::undo()
{
    if (undoStack.empty()) return;
    const Step s = undoStack.back();
    undoStack.pop_back();
    redoStack.push_back ({ s.name, getParams() });
    loadPresetValues (s.values);
    markDirtyIfUserEdit();
    setStatus ("Undo: " + s.name);
}

void VocalMatcherProcessor::redo()
{
    if (redoStack.empty()) return;
    const Step s = redoStack.back();
    redoStack.pop_back();
    undoStack.push_back ({ s.name, getParams() });
    loadPresetValues (s.values);
    markDirtyIfUserEdit();
    setStatus ("Redo: " + s.name);
}

void VocalMatcherProcessor::markDirtyIfUserEdit()
{
    const ParamSet cur = getParams();
    bool dirty = false;
    for (int i = 0; i < kNumParams && ! dirty; ++i)
        if (kParams[i].preset && ! kParams[i].songDependent && std::abs (cur[(size_t) i] - presetBaseline[(size_t) i]) > 1e-5f) dirty = true;
    if (dirty != preset.dirty) { preset.dirty = dirty; sendChangeMessageAsync(); }
}

//==============================================================================
// Presets
juce::File VocalMatcherProcessor::userPresetDir()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("VocalMatcher").getChildFile ("Presets");
}

juce::Array<juce::File> VocalMatcherProcessor::getUserPresetFiles() const
{
    auto files = userPresetDir().findChildFiles (juce::File::findFiles, false, "*.vmpreset");
    files.sort();
    return files;
}

void VocalMatcherProcessor::loadFactoryPreset (int index, int variant)
{
    if (index < 0 || index >= kNumPresets) return;
    variant = juce::jlimit (0, 2, variant);
    beginEdit ("Load " + juce::String (kPresets[index].name));
    setParams (presetValues (index, variant, getParams(), locks), true, true, true);
    endEdit();
    preset = { kPresets[index].id, kPresets[index].name, variant, false, false };
    presetBaseline = getParams();
    lastMatch.valid = false;
    markDirtyIfUserEdit();
    setStatus ("Loaded " + preset.name + " (" + kVariantNames[variant] + ")" + (locks.any() ? " - locked parameters kept" : ""));
}

void VocalMatcherProcessor::setVariant (int variant)
{
    if (preset.user) return;
    const int idx = presetIndexById (preset.id.toStdString());
    if (idx >= 0) loadFactoryPreset (idx, variant);
}

bool VocalMatcherProcessor::loadUserPreset (const juce::File& file, juce::String& error)
{
    const auto json = juce::JSON::parse (file);
    auto* obj = json.getDynamicObject();
    if (obj == nullptr || ! obj->hasProperty ("params")) { error = file.getFileName() + " is not a Vocal Matcher preset."; return false; }
    auto* po = obj->getProperty ("params").getDynamicObject();
    if (po == nullptr) { error = file.getFileName() + " has no parameters."; return false; }
    // Params a preset does not list fall back to their default (no leftovers), like the prototype.
    ParamSet vals = getParams();
    for (int i = 0; i < kNumParams; ++i)
        if (kParams[i].preset && ! kParams[i].songDependent) vals[(size_t) i] = kParams[i].def;
    int found = 0;
    for (auto& prop : po->getProperties())
    {
        const int idx = paramIndex (prop.name.toString().toStdString());
        if (idx < 0) continue;
        if (auto v = jsonToValue (idx, prop.value)) { vals[(size_t) idx] = *v; ++found; }
    }
    if (found == 0) { error = file.getFileName() + " contains no known parameters."; return false; }
    const juce::String name = obj->hasProperty ("name") ? obj->getProperty ("name").toString() : file.getFileNameWithoutExtension();
    beginEdit ("Load " + name);
    setParams (vals, true, true, true);
    endEdit();
    preset = { "user:" + file.getFileName(), name, 1, false, true };
    presetBaseline = getParams();
    lastMatch.valid = false;
    markDirtyIfUserEdit();
    setStatus ("Loaded user preset " + name);
    return true;
}

juce::var VocalMatcherProcessor::presetToVar (const juce::String& name) const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("name", name);
    o->setProperty ("category", "User");
    o->setProperty ("schema", kParamSchemaVersion);
    o->setProperty ("version", 1);
    o->setProperty ("app", "Vocal Matcher plugin " + juce::String (JucePlugin_VersionString));
    auto* p = new juce::DynamicObject();
    const ParamSet cur = getParams();
    for (int i = 0; i < kNumParams; ++i)
        if (kParams[i].preset) p->setProperty (kParams[i].id, valueToJson (i, cur[(size_t) i]));
    o->setProperty ("params", juce::var (p));
    return juce::var (o);
}

bool VocalMatcherProcessor::saveUserPreset (const juce::String& nameIn, juce::String& error)
{
    const juce::String name = sliceName (nameIn.trim());
    if (name.isEmpty()) { error = "Please type a name."; return false; }
    auto dir = userPresetDir();
    if (! dir.createDirectory()) { error = "Cannot create " + dir.getFullPathName(); return false; }
    auto file = dir.getChildFile (juce::File::createLegalFileName (name) + ".vmpreset");
    auto v = presetToVar (name);
    if (file.existsAsFile())
    {
        const auto old = juce::JSON::parse (file);
        if (auto* oo = old.getDynamicObject()) v.getDynamicObject()->setProperty ("version", (int) oo->getProperty ("version") + 1);
    }
    if (! file.replaceWithText (juce::JSON::toString (v))) { error = "Cannot write " + file.getFullPathName(); return false; }
    preset = { "user:" + file.getFileName(), name, 1, false, true };
    presetBaseline = getParams();
    markDirtyIfUserEdit();
    setStatus ("Saved user preset " + name);
    return true;
}

bool VocalMatcherProcessor::deleteUserPreset (const juce::File& file)
{
    const bool ok = file.existsAsFile() && file.isAChildOf (userPresetDir()) && file.deleteFile();
    if (ok)
    {
        favourites.removeString ("user:" + file.getFileName());
        saveGlobalSettings();
        if (preset.id == "user:" + file.getFileName()) { preset.user = false; preset.id = {}; preset.dirty = true; }
        setStatus ("Deleted " + file.getFileNameWithoutExtension());
    }
    return ok;
}

bool VocalMatcherProcessor::exportPreset (const juce::File& file) const
{
    return file.replaceWithText (juce::JSON::toString (presetToVar (preset.name)));
}

bool VocalMatcherProcessor::importPreset (const juce::File& file, juce::String& error)
{
    const auto json = juce::JSON::parse (file);
    auto* obj = json.getDynamicObject();
    if (obj == nullptr || ! obj->hasProperty ("params")) { error = file.getFileName() + " is not a Vocal Matcher (v2) preset."; return false; }
    if (! userPresetDir().createDirectory()) { error = "Cannot create the preset folder."; return false; }
    const juce::String name = obj->hasProperty ("name") ? obj->getProperty ("name").toString() : file.getFileNameWithoutExtension();
    auto dest = userPresetDir().getNonexistentChildFile (juce::File::createLegalFileName (name), ".vmpreset", false);
    if (! file.copyFileTo (dest)) { error = "Cannot copy to " + dest.getFullPathName(); return false; }
    return loadUserPreset (dest, error);
}

void VocalMatcherProcessor::stepPreset (int delta)
{
    struct Item { bool user; int index; juce::File file; };
    std::vector<Item> items;
    for (int i = 0; i < kNumPresets; ++i) items.push_back ({ false, i, {} });
    for (auto& f : getUserPresetFiles()) items.push_back ({ true, -1, f });
    int cur = -1;
    for (int k = 0; k < (int) items.size(); ++k)
        if ((! items[(size_t) k].user && ! preset.user && preset.id == kPresets[items[(size_t) k].index].id)
            || (items[(size_t) k].user && preset.user && preset.id == "user:" + items[(size_t) k].file.getFileName()))
            cur = k;
    const int n = (int) items.size();
    const int next = cur < 0 ? 0 : ((cur + delta) % n + n) % n;
    const auto& it = items[(size_t) next];
    if (it.user) { juce::String e; loadUserPreset (it.file, e); }
    else loadFactoryPreset (it.index, preset.user ? 1 : preset.variant);
}

void VocalMatcherProcessor::toggleFavourite (const juce::String& id)
{
    if (favourites.contains (id)) favourites.removeString (id);
    else favourites.add (id);
    saveGlobalSettings();
    sendChangeMessageAsync();
}

int VocalMatcherProcessor::getCurrentProgram()
{
    const int i = preset.user ? -1 : presetIndexById (preset.id.toStdString());
    return juce::jmax (0, i);
}
void VocalMatcherProcessor::setCurrentProgram (int i) { if (i >= 0 && i < kNumPresets) loadFactoryPreset (i, 1); }
const juce::String VocalMatcherProcessor::getProgramName (int i) { return i >= 0 && i < kNumPresets ? kPresets[i].name : ""; }

void VocalMatcherProcessor::loadGlobalSettings()
{
    const auto f = userPresetDir().getParentDirectory().getChildFile ("settings.json");
    const auto j = juce::JSON::parse (f);
    if (auto* o = j.getDynamicObject())
        if (auto* arr = o->getProperty ("favourites").getArray())
            for (auto& v : *arr) favourites.addIfNotAlreadyThere (v.toString());
}

void VocalMatcherProcessor::saveGlobalSettings() const
{
    auto dir = userPresetDir().getParentDirectory();
    if (! dir.createDirectory()) return;
    auto* o = new juce::DynamicObject();
    juce::Array<juce::var> fav;
    for (auto& s : favourites) fav.add (s);
    o->setProperty ("favourites", fav);
    dir.getChildFile ("settings.json").replaceWithText (juce::JSON::toString (juce::var (o)));
}

//==============================================================================
// Slots, locks, module clipboard
void VocalMatcherProcessor::switchSlot (int s)
{
    if (s < 0 || s > 3 || s == activeSlot) return;
    slots[(size_t) activeSlot] = getParams();
    slotPresets[(size_t) activeSlot] = preset;
    activeSlot = s;
    if (slots[(size_t) s])
    {
        beginEdit (juce::String ("Recall ") + "ABCD"[s]);
        loadPresetValues (*slots[(size_t) s]);
        endEdit();
        preset = slotPresets[(size_t) s];
        presetBaseline = getParams();
        if (! preset.user)
            if (const int pi = presetIndexById (preset.id.toStdString()); pi >= 0)
                presetBaseline = presetValues (pi, preset.variant, getParams(), {});
        preset.dirty = false;
        markDirtyIfUserEdit();
        setStatus (juce::String ("Slot ") + "ABCD"[s] + " recalled");
    }
    else
    {
        slots[(size_t) s] = getParams();
        slotPresets[(size_t) s] = preset;
        setStatus (juce::String ("Slot ") + "ABCD"[s] + " started from the current settings");
    }
}

void VocalMatcherProcessor::copyActiveSlotTo (int s)
{
    if (s < 0 || s > 3) return;
    slots[(size_t) s] = getParams();
    slotPresets[(size_t) s] = preset;
    setStatus (juce::String ("Copied ") + "ABCD"[activeSlot] + " to " + "ABCD"[s]);
}

bool VocalMatcherProcessor::isModuleLocked (const juce::String& module) const
{
    bool any = false;
    for (int i = 0; i < kNumParams; ++i)
        if (module == kParams[i].module && kParams[i].preset && ! kParams[i].songDependent)
        {
            if (! locks.test ((size_t) i)) return false;
            any = true;
        }
    return any;
}

void VocalMatcherProcessor::setModuleLocked (const juce::String& module, bool locked)
{
    for (int i = 0; i < kNumParams; ++i)
        if (module == kParams[i].module) locks.set ((size_t) i, locked);
    sendChangeMessageAsync();
}

void VocalMatcherProcessor::copyModule (const juce::String& module)
{
    clipboard.clear();
    for (int i = 0; i < kNumParams; ++i)
        if (module == kParams[i].module && kParams[i].preset) clipboard[i] = get (i);
    clipboardModule = module;
    setStatus ("Copied " + module.toUpperCase() + " settings");
}

void VocalMatcherProcessor::pasteModule (const juce::String& module)
{
    if (clipboardModule != module) return;
    beginEdit ("Paste " + module.toUpperCase());
    for (auto& [i, v] : clipboard)
        if (! locks.test ((size_t) i) && ! kParams[i].songDependent) setOne (i, v);
    endEdit();
}

void VocalMatcherProcessor::resetModule (const juce::String& module)
{
    beginEdit ("Reset " + module.toUpperCase());
    for (int i = 0; i < kNumParams; ++i)
        if (module == kParams[i].module && kParams[i].preset && ! kParams[i].songDependent && ! locks.test ((size_t) i))
            setOne (i, presetBaseline[(size_t) i]);
    endEdit();
}

//==============================================================================
// Sources and match
void VocalMatcherProcessor::analyseInBackground (Source s, std::shared_ptr<AudioData> audio, const juce::String& name, const juce::String& path)
{
    auto& startInfo = s == Source::reference ? refInfo : tgtInfo;
    startInfo.analysing = true;
    startInfo.error.clear();
    sendChangeMessageAsync();
    pool.addJob ([this, s, audio, name, path, a = alive]
    {
        const Features f = analyze (*audio, true);
        juce::MessageManager::callAsync ([this, s, audio, name, path, f, a]
        {
            if (! a->load()) return;
            auto& info = s == Source::reference ? refInfo : tgtInfo;
            info.analysing = false;
            if (! f.valid)
            {
                info.error = name + " is silent or too short to analyse.";
                setStatus (info.error);
                return;
            }
            info.loaded = true;
            info.hasAudio = true;
            info.name = name;
            info.path = path;
            for (size_t b = 0; b < 56; ++b) info.displayDb[b] = (float) f.displayDb[b];
            info.rmsDb = (float) f.rmsDb;
            info.crestDb = (float) f.crestDb;
            info.lufs = (float) f.lufs;
            info.lufsFinite = f.lufsFinite;
            info.keyText.clear();
            if (f.key.key >= 0)
                info.keyText = juce::String (kParams[autotune_key].choices[f.key.key]) + (f.key.scale ? " minor" : " major")
                               + " (estimate, " + juce::String (juce::roundToInt (f.key.confidence * 100)) + "% confidence)";
            (s == Source::reference ? refAudio : tgtAudio) = audio;
            setStatus (hasBothSources() ? "Ready - press MATCH."
                       : refAudio != nullptr && s == Source::reference ? "Reference ready - press MATCH to make a preset from it alone, or load your vocal to match it to your voice."
                       : "Analysed " + name + ".");
            if (autoTestMatch && hasBothSources() && canMatch()) { autoTestMatch = false; startMatch(); }
        });
    });
}

void VocalMatcherProcessor::loadSourceFile (Source s, const juce::File& file)
{
    auto& startInfo = s == Source::reference ? refInfo : tgtInfo;
    startInfo.analysing = true;
    startInfo.error.clear();
    setStatus ("Reading " + file.getFileName() + "...");
    pool.addJob ([this, s, file, a = alive]
    {
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
        auto audio = std::make_shared<AudioData>();
        juce::String err;
        if (reader == nullptr) err = "Cannot open " + file.getFileName() + " (use WAV, AIFF, FLAC, MP3 or M4A).";
        else
        {
            const int len = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (reader->sampleRate * kKeepSeconds));
            const int ch = (int) juce::jmin (2u, reader->numChannels);
            juce::AudioBuffer<float> buf (ch, juce::jmax (1, len));
            buf.clear();
            reader->read (&buf, 0, len, 0, true, ch > 1);
            audio->sampleRate = reader->sampleRate;
            for (int c = 0; c < ch; ++c) audio->channels.emplace_back (buf.getReadPointer (c), buf.getReadPointer (c) + len);
            if (len < (int) (reader->sampleRate * 1.0)) err = file.getFileName() + " is too short (needs at least 1 second; 10 seconds or more of singing works best).";
        }
        juce::MessageManager::callAsync ([this, s, file, audio, err, a]
        {
            if (! a->load()) return;
            if (err.isNotEmpty())
            {
                auto& info = s == Source::reference ? refInfo : tgtInfo;
                info.analysing = false;
                info.error = err;
                setStatus (err);
                return;
            }
            analyseInBackground (s, audio, file.getFileName(), file.getFullPathName());
        });
    });
}

void VocalMatcherProcessor::loadBeatFile (const juce::File& file)
{
    beatInfo.analysing = true;
    beatInfo.error.clear();
    setStatus ("Reading the beat " + file.getFileName() + "...");
    const bool keepAudio = isStudioAvailable();
    const double rate = currentSampleRate;
    pool.addJob ([this, file, keepAudio, rate, a = alive]
    {
        std::shared_ptr<AudioData> orig;
        std::shared_ptr<const AudioData> play;
        std::vector<float> ov;
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
        auto ba = std::make_shared<BeatAnalysis>();
        juce::String err;
        if (reader == nullptr) err = "Cannot open " + file.getFileName() + " (use WAV, AIFF, FLAC, MP3 or M4A).";
        else
        {
            // the analysis uses up to 3 minutes; in the standalone studio up to 10 minutes are kept for playback
            AudioData audio;
            const int len = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (reader->sampleRate * (keepAudio ? 600.0 : 180.0)));
            const int ch = (int) juce::jmin (2u, reader->numChannels);
            juce::AudioBuffer<float> buf (ch, juce::jmax (1, len));
            buf.clear();
            reader->read (&buf, 0, len, 0, true, ch > 1);
            audio.sampleRate = reader->sampleRate;
            for (int c = 0; c < ch; ++c) audio.channels.emplace_back (buf.getReadPointer (c), buf.getReadPointer (c) + len);
            *ba = analyzeBeat (audio);
            ba->durationSec = (double) reader->lengthInSamples / reader->sampleRate;
            if (! ba->valid) err = file.getFileName() + " is silent or shorter than 4 seconds.";
            if (keepAudio && err.isEmpty())
            {
                orig = std::make_shared<AudioData> (std::move (audio));
                play = resampledForStudio (*orig, rate);
                ov = studioOverview (*play);
            }
        }
        juce::MessageManager::callAsync ([this, file, ba, err, orig, play, ov, rate, a]
        {
            if (! a->load()) return;
            beatInfo.analysing = false;
            if (err.isNotEmpty()) { beatInfo.error = err; pendingBeatBpm = 0; setStatus (err); return; }
            if (pendingBeatBpm > 0 && std::abs (ba->bpmAlternative - pendingBeatBpm) < 0.5) std::swap (ba->bpm, ba->bpmAlternative);
            pendingBeatBpm = 0;
            beatAnalysis = ba;
            beatOriginal = orig;
            beatPlay = play;
            beatOverview = ov;
            if (play != nullptr) { studioRate = rate; studio.setBeat (play); }
            beatInfo.name = file.getFileName();
            beatInfo.path = file.getFullPathName();
            updateBeatInfo();
            setStatus ("Beat analysed: " + juce::String (ba->bpm, 1) + " BPM (estimate)" + (beatInfo.keyText.isNotEmpty() ? ", " + beatInfo.keyText : juce::String())
                       + ", " + juce::String (ba->lufs, 1) + " LUFS. Auto Mix will mix your vocal to it.");
        });
    });
}

void VocalMatcherProcessor::updateBeatInfo()
{
    if (beatAnalysis == nullptr) return;
    const auto& b = *beatAnalysis;
    beatInfo.loaded = true;
    beatInfo.bpm = (float) b.bpm;
    beatInfo.bpmAlternative = (float) b.bpmAlternative;
    beatInfo.tempoConfidence = (float) b.tempoConfidence;
    beatInfo.lufs = (float) b.lufs;
    beatInfo.peakDb = (float) b.peakDb;
    beatInfo.durationSec = (float) b.durationSec;
    beatInfo.keyReliable = b.key.reliable;
    beatInfo.keyText.clear();
    if (b.key.key >= 0)
        beatInfo.keyText = juce::String (kParams[autotune_key].choices[b.key.key]) + (b.key.scale ? " minor" : " major")
                           + (b.key.reliable ? " (est. " + juce::String (juce::roundToInt (b.key.confidence * 100)) + "%)" : " (unclear)");
    sendChangeMessageAsync();
}

void VocalMatcherProcessor::swapBeatTempo()
{
    if (beatAnalysis == nullptr || beatAnalysis->bpmAlternative <= 0) return;
    auto b = std::make_shared<BeatAnalysis> (*beatAnalysis); // jobs in flight keep the old copy
    std::swap (b->bpm, b->bpmAlternative);
    beatAnalysis = b;
    updateBeatInfo();
    setStatus ("Beat tempo set to " + juce::String (b->bpm, 1) + " BPM (run Auto Mix again to apply it).");
}

void VocalMatcherProcessor::clearBeat()
{
    beatInfo = BeatInfo();
    beatAnalysis.reset();
    pendingBeatBpm = 0;
    beatOriginal.reset();
    beatPlay.reset();
    beatOverview.clear();
    studio.setBeat (nullptr);
    sendChangeMessageAsync();
}

void VocalMatcherProcessor::clearSource (Source s)
{
    (s == Source::reference ? refInfo : tgtInfo) = SourceInfo();
    (s == Source::reference ? refAudio : tgtAudio).reset();
    sendChangeMessageAsync();
}

void VocalMatcherProcessor::startLearning()
{
    if (learning.load()) return;
    learnFifo.reset();
    learned.clear();
    learned.reserve ((size_t) (currentSampleRate * kKeepSeconds));
    learnedSamples.store (0);
    learning.store (true);
    setStatus ("Learning your vocal - play your track (20 s or more works best), then press STOP.");
}

void VocalMatcherProcessor::stopLearning()
{
    if (! learning.exchange (false)) return;
    timerCallback(); // drain what is left
    if (learned.size() < (size_t) (currentSampleRate * 3.0))
    {
        tgtInfo.error = "Only " + juce::String (learnedSeconds(), 1) + " s captured - play at least 5 seconds of vocal while learning.";
        setStatus (tgtInfo.error);
        return;
    }
    auto audio = std::make_shared<AudioData>();
    audio->sampleRate = currentSampleRate;
    audio->channels.push_back (learned);
    analyseInBackground (Source::target, audio, "Learned from playback (" + juce::String (learnedSeconds(), 1) + " s)", {});
}

void VocalMatcherProcessor::startMatch()
{
    if (! canMatch()) return;
    runningAutoMix = false;
    comparingBefore = false;
    matching.store (true);
    abortMatch.store (false);
    progress.store (0.0f);
    const ParamSet current = getParams();
    const LockSet lk = locks;
    const double intensity = get (global_intensity);
    auto ref = refAudio, tgt = tgtAudio;
    const juce::String refName = refInfo.name;
    setStatus (tgt != nullptr ? "Matching..." : "Making a preset from the reference...");
    pool.addJob ([this, current, lk, intensity, ref, tgt, refName, a = alive]
    {
        auto onProgress = [this, a] (double f, const std::string& l)
        {
            if (! a->load()) return;
            progress.store ((float) f);
            const juce::ScopedLock sl (labelLock);
            progressLabel = l;
        };
        auto rp = std::make_shared<RefPresetResult>();
        if (tgt != nullptr) rp->match = runMatch (*ref, *tgt, current, lk, intensity, onProgress, &abortMatch);
        else *rp = runReferencePreset (*ref, current, lk, intensity, onProgress, &abortMatch);
        const bool refOnly = tgt == nullptr;
        juce::MessageManager::callAsync ([this, rp, refOnly, refName, current, intensity, a]
        {
            if (! a->load()) return;
            matching.store (false);
            const MatchResult* res = &rp->match;
            if (! res->ok) { setStatus (res->error == "Cancelled" ? "Match cancelled." : "Match failed: " + juce::String (res->error)); return; }
            beginEdit (refOnly ? "Preset from reference" : "Match");
            for (int i = 0; i < kNumParams; ++i)
                if (res->params[(size_t) i] != current[(size_t) i] && ! locks.test ((size_t) i)) setOne (i, res->params[(size_t) i]);
            endEdit();
            lastMatch = MatchInfo();
            lastMatch.valid = true;
            lastMatch.before = current;
            lastMatch.proposed = res->proposed;
            lastMatch.qualityBefore = res->before.score;
            lastMatch.qualityAfter = res->after.score;
            lastMatch.partsBefore = res->before.parts;
            lastMatch.partsAfter = res->after.parts;
            lastMatch.keyApplied = res->keyApplied;
            lastMatch.intensityAtMatch = (float) intensity;
            lastMatch.keyText = res->keyApplied ? juce::String (kParams[autotune_key].choices[res->keyEstimate.key]) + (res->keyEstimate.scale ? " minor" : " major") : juce::String();
            if (refOnly)
            {
                lastMatch.referenceOnly = true;
                lastMatch.referenceName = refName;
                for (auto& n : rp->notes) lastMatch.notes.add (n);
                ++refPresetCount;
                setStatus ("Preset estimated from the reference alone" + juce::String (rp->hardTuneDetected ? " (hard Auto-Tune detected)" : "")
                           + ". Click the result for the notes and Save As.");
            }
            else
                setStatus ("Matched: quality " + juce::String (res->before.score) + "% -> " + juce::String (res->after.score) + "% at "
                           + juce::String (juce::roundToInt (intensity)) + "% intensity"
                           + (res->keyApplied ? ", key set to " + lastMatch.keyText + " (estimate)" : juce::String()));
        });
    });
}

void VocalMatcherProcessor::startAutoMix()
{
    if (! canAutoMix()) return;
    runningAutoMix = true;
    comparingBefore = false;
    matching.store (true);
    abortMatch.store (false);
    progress.store (0.0f);
    const ParamSet current = getParams();
    const LockSet lk = locks;
    AutoMixSettings st;
    st.style = autoMixPrefs.style;
    st.character = autoMixPrefs.character;
    st.effects = autoMixPrefs.effects;
    st.intensity = get (global_intensity);
    st.balanceDb = autoMixPrefs.balanceDb;
    auto tgt = tgtAudio;
    auto beat = beatAnalysis;
    const juce::String beatName = beat ? beatInfo.name : juce::String();
    setStatus (beat ? "Auto Mix to the beat..." : "Auto Mix...");
    pool.addJob ([this, current, lk, st, tgt, beat, beatName, a = alive]
    {
        AutoMixSettings s2 = st;
        s2.beat = beat.get();
        auto res = std::make_shared<AutoMixResult> (runAutoMix (*tgt, current, lk, s2,
            [this, a] (double f, const std::string& l)
            {
                if (! a->load()) return;
                progress.store ((float) f);
                const juce::ScopedLock sl (labelLock);
                progressLabel = l;
            }, &abortMatch));
        juce::MessageManager::callAsync ([this, res, current, st, beatName, a]
        {
            if (! a->load()) return;
            matching.store (false);
            runningAutoMix = false;
            if (! res->ok) { setStatus (res->error == "Cancelled" ? "Auto Mix cancelled." : "Auto Mix failed: " + juce::String (res->error)); return; }
            beginEdit ("Auto Mix");
            for (int i = 0; i < kNumParams; ++i)
                if (res->params[(size_t) i] != current[(size_t) i] && ! locks.test ((size_t) i)) setOne (i, res->params[(size_t) i]);
            endEdit();
            lastMatch = MatchInfo();
            lastMatch.valid = true;
            lastMatch.autoMix = true;
            lastMatch.before = current;
            lastMatch.proposed = res->proposed;
            lastMatch.intensityAtMatch = (float) st.intensity;
            lastMatch.styleName = kMixStyleNames[st.style];
            for (auto& n : res->notes) lastMatch.notes.add (n);
            lastMatch.lufsAfter = (float) res->after.lufs;
            lastMatch.truePeakAfter = (float) res->after.truePeakDb;
            lastMatch.compGrAfter = (float) res->stats.avgCompGrDb;
            lastMatch.lufsTarget = (float) res->lufsTarget;
            lastMatch.beatName = res->usedBeat ? beatName : juce::String();
            setStatus ("Auto Mix (" + lastMatch.styleName + (res->usedBeat ? ", to the beat" : "") + "): " + juce::String (res->after.lufs, 1) + " LUFS, true peak "
                       + juce::String (res->after.truePeakDb, 1) + " dBTP at " + juce::String (juce::roundToInt (st.intensity)) + "% intensity. Every change is a normal setting: edit, lock or undo it.");
        });
    });
}

void VocalMatcherProcessor::revertLastMatch()
{
    if (! lastMatch.valid || matching.load()) return;
    beginEdit (lastMatch.autoMix ? "Undo Auto Mix" : "Undo Match");
    applyBlend (0.0);
    endEdit();
    lastMatch.valid = false;
    comparingBefore = false;
    setStatus ("Settings from before the last " + juce::String (lastMatch.autoMix ? "Auto Mix" : "Match") + " restored.");
}

void VocalMatcherProcessor::setCompareBefore (bool before)
{
    if (! lastMatch.valid || matching.load() || before == comparingBefore) return;
    comparingBefore = before;
    beginEdit (before ? "Compare: before" : "Compare: after");
    applyBlend (before ? 0.0 : juce::jlimit (0.0, 100.0, (double) get (global_intensity)) / 100.0);
    endEdit();
}

void VocalMatcherProcessor::applyIntensity()
{
    if (! lastMatch.valid) return;
    comparingBefore = false;
    applyBlend (juce::jlimit (0.0, 100.0, (double) get (global_intensity)) / 100.0);
}

void VocalMatcherProcessor::applyBlend (double k)
{
    if (! lastMatch.valid) return;
    for (int id = 0; id < kNumParams; ++id)
    {
        if (locks.test ((size_t) id)) continue;
        const ParamDef& d = kParams[id];
        if (! d.preset && id != global_output && id != global_tempo) continue;
        const double a = lastMatch.before[(size_t) id], b = lastMatch.proposed[(size_t) id];
        if (a == b) continue;
        float v;
        if (id == global_tempo) v = (float) (k > 0 ? b : a); // a tempo is not blended
        else if (d.type == PType::Float || d.type == PType::Int) v = sanitize (id, a + (b - a) * k);
        else v = (float) (k > 0 ? b : a);
        setOne (id, v);
    }
}

//==============================================================================
void VocalMatcherProcessor::timerCallback()
{
    if (learning.load() || learnFifo.getNumReady() > 0)
    {
        const int ready = learnFifo.getNumReady();
        const auto scope = learnFifo.read (ready);
        const auto maxKeep = (size_t) (currentSampleRate * kKeepSeconds);
        auto take = [&] (int start, int size)
        {
            for (int i = 0; i < size && learned.size() < maxKeep; ++i) learned.push_back (learnBuffer[(size_t) (start + i)]);
        };
        take (scope.startIndex1, scope.blockSize1);
        take (scope.startIndex2, scope.blockSize2);
        learnedSamples.store ((long long) learned.size());
        if (learning.load() && learned.size() >= maxKeep) stopLearning();
    }
    markDirtyIfUserEdit();
}

//==============================================================================
juce::ValueTree VocalMatcherProcessor::paramsToTree (const ParamSet& p, const juce::String& type) const
{
    juce::ValueTree t (type);
    for (int i = 0; i < kNumParams; ++i) t.setProperty (kParams[i].id, p[(size_t) i], nullptr);
    return t;
}

ParamSet VocalMatcherProcessor::treeToParams (const juce::ValueTree& t, const ParamSet& fallback) const
{
    ParamSet p = fallback;
    for (int i = 0; i < kNumParams; ++i)
        if (t.hasProperty (kParams[i].id)) p[(size_t) i] = sanitize (i, (double) t.getProperty (kParams[i].id));
    return p;
}

static juce::String floatsToString (const float* v, int n)
{
    juce::StringArray s;
    for (int i = 0; i < n; ++i) s.add (juce::String (v[i], 2));
    return s.joinIntoString (",");
}
static void stringToFloats (const juce::String& str, float* v, int n)
{
    juce::StringArray s;
    s.addTokens (str, ",", "");
    for (int i = 0; i < n && i < s.size(); ++i) v[i] = s[i].getFloatValue();
}

void VocalMatcherProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root ("VocalMatcherState");
    root.setProperty ("version", 2, nullptr);
    root.appendChild (apvts.copyState(), nullptr);

    juce::ValueTree s ("Session");
    s.setProperty ("presetId", preset.id, nullptr);
    s.setProperty ("presetName", preset.name, nullptr);
    s.setProperty ("presetVariant", preset.variant, nullptr);
    s.setProperty ("presetUser", preset.user, nullptr);
    s.appendChild (paramsToTree (presetBaseline, "Baseline"), nullptr);
    juce::StringArray lk;
    for (int i = 0; i < kNumParams; ++i) if (locks.test ((size_t) i)) lk.add (kParams[i].id);
    s.setProperty ("locks", lk.joinIntoString (" "), nullptr);
    s.setProperty ("activeSlot", activeSlot, nullptr);
    for (int k = 0; k < 4; ++k)
        if (slots[(size_t) k])
        {
            auto t = paramsToTree (*slots[(size_t) k], "Slot");
            t.setProperty ("index", k, nullptr);
            const auto& sp = slotPresets[(size_t) k];
            t.setProperty ("presetId", sp.id, nullptr);
            t.setProperty ("presetName", sp.name, nullptr);
            t.setProperty ("presetVariant", sp.variant, nullptr);
            t.setProperty ("presetUser", sp.user, nullptr);
            s.appendChild (t, nullptr);
        }
    s.setProperty ("uiPage", uiPage, nullptr);
    s.setProperty ("uiWidth", uiWidth, nullptr);
    s.setProperty ("autoMixStyle", autoMixPrefs.style, nullptr);
    s.setProperty ("autoMixCharacter", autoMixPrefs.character, nullptr);
    s.setProperty ("autoMixEffects", autoMixPrefs.effects, nullptr);
    s.setProperty ("autoMixBalance", autoMixPrefs.balanceDb, nullptr);
    saveStudioState (s);
    if (beatInfo.loaded || pendingBeatBpm > 0)
    {
        juce::ValueTree t ("Beat");
        t.setProperty ("name", beatInfo.name, nullptr);
        t.setProperty ("path", beatInfo.path, nullptr);
        t.setProperty ("bpm", beatInfo.loaded ? beatInfo.bpm : pendingBeatBpm, nullptr);
        s.appendChild (t, nullptr);
    }
    for (int k = 0; k < 2; ++k)
    {
        const auto& info = k == 0 ? refInfo : tgtInfo;
        if (! info.loaded) continue;
        juce::ValueTree t (k == 0 ? "Reference" : "Target");
        t.setProperty ("name", info.name, nullptr);
        t.setProperty ("path", info.path, nullptr);
        t.setProperty ("rms", info.rmsDb, nullptr);
        t.setProperty ("crest", info.crestDb, nullptr);
        t.setProperty ("lufs", info.lufsFinite ? info.lufs : -200.0f, nullptr);
        t.setProperty ("key", info.keyText, nullptr);
        t.setProperty ("spectrum", floatsToString (info.displayDb.data(), 56), nullptr);
        s.appendChild (t, nullptr);
    }
    if (lastMatch.valid)
    {
        juce::ValueTree m ("LastMatch");
        m.setProperty ("qBefore", lastMatch.qualityBefore, nullptr);
        m.setProperty ("qAfter", lastMatch.qualityAfter, nullptr);
        m.setProperty ("key", lastMatch.keyText, nullptr);
        m.setProperty ("intensity", lastMatch.intensityAtMatch, nullptr);
        if (lastMatch.referenceOnly)
        {
            m.setProperty ("referenceOnly", true, nullptr);
            m.setProperty ("refName", lastMatch.referenceName, nullptr);
            m.setProperty ("notes", lastMatch.notes.joinIntoString ("\n"), nullptr);
        }
        if (lastMatch.autoMix)
        {
            m.setProperty ("autoMix", true, nullptr);
            m.setProperty ("style", lastMatch.styleName, nullptr);
            m.setProperty ("notes", lastMatch.notes.joinIntoString ("\n"), nullptr);
            m.setProperty ("lufsAfter", lastMatch.lufsAfter, nullptr);
            m.setProperty ("tpAfter", lastMatch.truePeakAfter, nullptr);
            m.setProperty ("grAfter", lastMatch.compGrAfter, nullptr);
            m.setProperty ("beat", lastMatch.beatName, nullptr);
            m.setProperty ("lufsTarget", lastMatch.lufsTarget, nullptr);
        }
        juce::StringArray pb, pa;
        for (int i = 0; i < 6; ++i) { pb.add (juce::String (lastMatch.partsBefore[(size_t) i])); pa.add (juce::String (lastMatch.partsAfter[(size_t) i])); }
        m.setProperty ("partsBefore", pb.joinIntoString (","), nullptr);
        m.setProperty ("partsAfter", pa.joinIntoString (","), nullptr);
        m.appendChild (paramsToTree (lastMatch.before, "Before"), nullptr);
        m.appendChild (paramsToTree (lastMatch.proposed, "Proposed"), nullptr);
        s.appendChild (m, nullptr);
    }
    root.appendChild (s, nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, destData);
}

void VocalMatcherProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto root = juce::ValueTree::fromXml (*xml);
    if (! root.hasType ("VocalMatcherState")) return;
    auto ps = root.getChildWithName (apvts.state.getType());
    if (ps.isValid())
    {
        apvts.replaceState (ps);
        // APVTS skips parameters whose stored (denormalised) value did not change; a bool or choice
        // can still sit at an in-between normalised value set by the host. Snap every parameter.
        for (int i = 0; i < kNumParams; ++i)
        {
            auto* prm = params[(size_t) i];
            const float norm = prm->convertTo0to1 (raw[(size_t) i]->load());
            if (std::abs (prm->getValue() - norm) > 1e-6f) prm->setValueNotifyingHost (norm);
        }
    }

    auto s = root.getChildWithName ("Session");
    if (! s.isValid()) return;
    preset.id = s.getProperty ("presetId", preset.id).toString();
    preset.name = s.getProperty ("presetName", preset.name).toString();
    preset.variant = (int) s.getProperty ("presetVariant", 1);
    preset.user = (bool) s.getProperty ("presetUser", false);
    presetBaseline = treeToParams (s.getChildWithName ("Baseline"), getParams());
    locks.reset();
    juce::StringArray lk;
    lk.addTokens (s.getProperty ("locks").toString(), " ", "");
    for (auto& id : lk) { const int i = paramIndex (id.toStdString()); if (i >= 0) locks.set ((size_t) i); }
    activeSlot = juce::jlimit (0, 3, (int) s.getProperty ("activeSlot", 0));
    for (auto& sl : slots) sl.reset();
    for (auto c : s)
        if (c.hasType ("Slot"))
        {
            const int k = (int) c.getProperty ("index", -1);
            if (k < 0 || k > 3) continue;
            slots[(size_t) k] = treeToParams (c, getParams());
            auto& sp = slotPresets[(size_t) k];
            sp.id = c.getProperty ("presetId").toString();
            sp.name = c.getProperty ("presetName").toString();
            sp.variant = (int) c.getProperty ("presetVariant", 1);
            sp.user = (bool) c.getProperty ("presetUser", false);
            sp.dirty = false;
        }
    uiPage = (int) s.getProperty ("uiPage", 0);
    uiWidth = (int) s.getProperty ("uiWidth", 0);
    autoMixPrefs.style = juce::jlimit (0, (int) kNumMixStyles - 1, (int) s.getProperty ("autoMixStyle", (int) kStylePop));
    autoMixPrefs.character = juce::jlimit (0.0f, 1.0f, (float) s.getProperty ("autoMixCharacter", 0.5f));
    autoMixPrefs.effects = juce::jlimit (0.0f, 1.0f, (float) s.getProperty ("autoMixEffects", 0.5f));
    autoMixPrefs.balanceDb = juce::jlimit (-6.0f, 6.0f, (float) s.getProperty ("autoMixBalance", 0.0f));
    loadStudioState (s);
    clearBeat();
    if (auto bt = s.getChildWithName ("Beat"); bt.isValid())
    {
        const juce::String path = bt.getProperty ("path").toString();
        beatInfo.name = bt.getProperty ("name").toString();
        beatInfo.path = path;
        const bool ok = juce::File::isAbsolutePath (path) && juce::File (path).existsAsFile();
        const juce::File f = ok ? juce::File (path) : juce::File();
        if (ok) { pendingBeatBpm = (float) bt.getProperty ("bpm", 0.0f); loadBeatFile (f); }
        else beatInfo.error = "Beat file not found: " + beatInfo.path;
    }
    for (int k = 0; k < 2; ++k)
    {
        auto t = s.getChildWithName (k == 0 ? "Reference" : "Target");
        auto& info = k == 0 ? refInfo : tgtInfo;
        if (! t.isValid()) continue;
        info.loaded = true;
        info.hasAudio = false;
        info.name = t.getProperty ("name").toString();
        info.path = t.getProperty ("path").toString();
        info.rmsDb = (float) t.getProperty ("rms");
        info.crestDb = (float) t.getProperty ("crest");
        info.lufs = (float) t.getProperty ("lufs");
        info.lufsFinite = info.lufs > -150;
        info.keyText = t.getProperty ("key").toString();
        stringToFloats (t.getProperty ("spectrum").toString(), info.displayDb.data(), 56);
        // reload the audio in the background so Match works again after reopening a session
        if (info.path.isNotEmpty() && juce::File (info.path).existsAsFile())
            loadSourceFile (k == 0 ? Source::reference : Source::target, juce::File (info.path));
    }
    auto m = s.getChildWithName ("LastMatch");
    lastMatch = MatchInfo();
    comparingBefore = false;
    lastMatch.valid = m.isValid();
    if (m.isValid())
    {
        lastMatch.autoMix = (bool) m.getProperty ("autoMix", false);
        lastMatch.referenceOnly = (bool) m.getProperty ("referenceOnly", false);
        lastMatch.referenceName = m.getProperty ("refName").toString();
        lastMatch.styleName = m.getProperty ("style").toString();
        lastMatch.notes.addLines (m.getProperty ("notes").toString());
        lastMatch.notes.removeEmptyStrings();
        lastMatch.lufsAfter = (float) m.getProperty ("lufsAfter", 0.0f);
        lastMatch.truePeakAfter = (float) m.getProperty ("tpAfter", 0.0f);
        lastMatch.compGrAfter = (float) m.getProperty ("grAfter", 0.0f);
        lastMatch.beatName = m.getProperty ("beat").toString();
        lastMatch.lufsTarget = (float) m.getProperty ("lufsTarget", -18.0f);
        lastMatch.qualityBefore = (int) m.getProperty ("qBefore");
        lastMatch.qualityAfter = (int) m.getProperty ("qAfter");
        lastMatch.keyText = m.getProperty ("key").toString();
        lastMatch.keyApplied = lastMatch.keyText.isNotEmpty();
        lastMatch.intensityAtMatch = (float) m.getProperty ("intensity");
        juce::StringArray pb, pa;
        pb.addTokens (m.getProperty ("partsBefore").toString(), ",", "");
        pa.addTokens (m.getProperty ("partsAfter").toString(), ",", "");
        for (int i = 0; i < 6; ++i) { lastMatch.partsBefore[(size_t) i] = pb[i].getIntValue(); lastMatch.partsAfter[(size_t) i] = pa[i].getIntValue(); }
        lastMatch.before = treeToParams (m.getChildWithName ("Before"), getParams());
        lastMatch.proposed = treeToParams (m.getChildWithName ("Proposed"), getParams());
    }
    undoStack.clear();
    redoStack.clear();
    markDirtyIfUserEdit();
    sendChangeMessageAsync();
}

//==============================================================================
juce::AudioProcessorEditor* VocalMatcherProcessor::createEditor() { return new VocalMatcherEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalMatcherProcessor(); }
