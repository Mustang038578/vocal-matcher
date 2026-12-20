#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "dsp/Engine.h"
#include "core/Analysis.h"
#include "core/AutoMix.h"
#include "core/Match.h"
#include "core/Params.h"
#include "core/Studio.h"
#include <optional>

/** Display data for one analysed source (reference or your vocal). */
struct SourceInfo
{
    bool loaded = false;      // features valid
    bool analysing = false;
    bool hasAudio = false;    // audio kept in memory (needed to match)
    juce::String name, path, error;
    std::array<float, 56> displayDb {};
    float rmsDb = 0, crestDb = 0, lufs = 0;
    bool lufsFinite = false;
    juce::String keyText;     // "A minor (estimate, 72 %)"
};

struct MatchInfo
{
    bool valid = false;
    vm::ParamSet before {}, proposed {};
    int qualityBefore = 0, qualityAfter = 0;
    std::array<int, 6> partsBefore {}, partsAfter {};
    bool keyApplied = false;
    juce::String keyText;
    float intensityAtMatch = 100;
    // Auto Mix results (autoMix = true): the quality fields are unused, these are shown instead
    bool autoMix = false;
    juce::String styleName;
    juce::StringArray notes;            // one line per decision, with its measurement
    float lufsAfter = 0, truePeakAfter = 0, compGrAfter = 0;
    juce::String beatName;              // the beat Auto Mix used (empty = none)
    float lufsTarget = -18;
    // Match from the reference alone (no YOUR VOCAL): quality fields compare a modelled voice, notes explain each setting
    bool referenceOnly = false;
    juce::String referenceName;
};

/** Display data for the loaded instrumental (beat). Tempo / key are estimates from the audio. */
struct BeatInfo
{
    bool loaded = false, analysing = false;
    juce::String name, path, error;
    float bpm = 0, bpmAlternative = 0, tempoConfidence = 0, lufs = -200, peakDb = -200, durationSec = 0;
    juce::String keyText;               // "A minor (est. 88%)", "... (unclear)" or empty
    bool keyReliable = false;
};

/** Auto Mix settings (saved with the session; they are inputs to Auto Mix, not real-time parameters). */
struct AutoMixPrefs
{
    int style = vm::kStylePop;
    float character = 0.5f, effects = 0.5f;
    float balanceDb = 0.0f;   // vocal loudness re the beat (-6..+6 dB), used when a beat is loaded
};

/** Resample to the device rate (windowed sinc, delay-compensated) / waveform overview (peak per 20 ms). */
std::shared_ptr<const vm::AudioData> resampledForStudio (const vm::AudioData& in, double rate);
std::vector<float> studioOverview (const vm::AudioData& a);

/** One recorded take of the standalone studio (a WAV file in the session folder; never modified). */
struct TakeInfo
{
    juce::String name;
    juce::File file;
    double startSec = 0;      // position on the beat's timeline (after latency compensation; can be < 0)
    double lengthSec = 0;
    bool missing = false;     // file not found when the session was reopened
};

/** Audio device facts for the studio, supplied by the standalone app (empty in a DAW / tests). */
struct DeviceInfo
{
    bool valid = false;
    juce::String name, inputName, outputName;
    double sampleRate = 0;
    int blockSize = 0, inputLatency = 0, outputLatency = 0;   // samples, as reported by the driver
    int numInputs = 0;
    bool inputMuted = false;  // the standalone app's "Mute audio input" option
};

class VocalMatcherProcessor : public juce::AudioProcessor,
                              private juce::Timer
{
public:
    VocalMatcherProcessor();
    ~VocalMatcherProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Vocal Matcher"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    juce::AudioProcessorParameter* getBypassParameter() const override;

    // Host programs = factory presets (medium variants)
    int getNumPrograms() override { return vm::kNumPresets; }
    int getCurrentProgram() override;
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Parameters (message thread)
    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter* param (int index) const { return params[(size_t) index]; }
    float get (int index) const { return raw[(size_t) index]->load(); }
    vm::ParamSet getParams() const;
    /** Set values (host-notified). Skips locked params when respectLocks, and non-preset / song-dependent ones as asked. */
    void setParams (const vm::ParamSet& values, bool respectLocks, bool presetParamsOnly, bool keepSongParams);
    void setOne (int index, float value);
    static juce::String paramId (int index) { return vm::kParams[index].id; }
    static juce::String prettyChoice (int index, int choice);

    // Undo / redo (snapshots of every parameter; host automation is not recorded)
    void beginEdit (const juce::String& name);   // call before a user edit (gesture start / discrete action)
    void endEdit();                              // call after; records the step if anything changed
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }
    juce::String undoName() const { return undoStack.empty() ? juce::String() : undoStack.back().name; }
    juce::String redoName() const { return redoStack.empty() ? juce::String() : redoStack.back().name; }
    void undo();
    void redo();

    // Presets
    struct PresetState { juce::String id { "default-match" }, name { "Default Match" }; int variant = 1; bool dirty = false; bool user = false; };
    PresetState preset;
    void loadFactoryPreset (int index, int variant);
    bool loadUserPreset (const juce::File& file, juce::String& error);
    bool saveUserPreset (const juce::String& name, juce::String& error);
    bool deleteUserPreset (const juce::File& file);
    bool exportPreset (const juce::File& file) const;
    bool importPreset (const juce::File& file, juce::String& error);
    juce::Array<juce::File> getUserPresetFiles() const;
    static juce::File userPresetDir();
    void stepPreset (int delta);           // previous / next in menu order (favourites not included)
    void setVariant (int variant);         // natural / medium / aggressive of the current factory preset
    bool isFavourite (const juce::String& id) const { return favourites.contains (id); }
    void toggleFavourite (const juce::String& id);
    juce::StringArray getFavourites() const { return favourites; }

    // A/B/C/D slots — restore everything and ignore locks (like the prototype)
    int getActiveSlot() const { return activeSlot; }
    bool slotUsed (int s) const { return slots[(size_t) s].has_value(); }
    void switchSlot (int s);
    void copyActiveSlotTo (int s);

    // Locks protect parameters from presets and Match (never from the user's own edits)
    vm::LockSet locks;
    bool isModuleLocked (const juce::String& module) const;
    void setModuleLocked (const juce::String& module, bool locked);
    void toggleLock (int index) { locks.flip ((size_t) index); sendChangeMessageAsync(); }

    // Module copy / paste
    bool hasClipboard (const juce::String& module) const { return clipboardModule == module; }
    void copyModule (const juce::String& module);
    void pasteModule (const juce::String& module);
    void resetModule (const juce::String& module);   // back to the loaded preset's values for that module

    // Reference / your vocal
    enum class Source { reference, target };
    void loadSourceFile (Source s, const juce::File& file);
    void clearSource (Source s);
    void startLearning();
    void stopLearning();
    bool isLearning() const { return learning.load(); }
    double learnedSeconds() const { return (double) learnedSamples.load() / juce::jmax (1.0, currentSampleRate); }
    const SourceInfo& getSource (Source s) const { return s == Source::reference ? refInfo : tgtInfo; }

    // Match
    /** MATCH needs a reference; without YOUR VOCAL it makes a preset from the reference alone. */
    bool canMatch() const { return refAudio != nullptr && ! matching.load(); }
    bool matchIsReferenceOnly() const { return tgtAudio == nullptr; }
    bool hasBothSources() const { return refAudio != nullptr && tgtAudio != nullptr; }
    /** Counts finished reference-only Matches (the editor shows their notes and offers Save As once per count). */
    int referencePresetsMade() const { return refPresetCount; }
    void startMatch();
    void cancelMatch() { abortMatch.store (true); }
    bool isMatching() const { return matching.load(); }
    float matchProgress() const { return progress.load(); }
    juce::String matchLabel() const { const juce::ScopedLock sl (labelLock); return progressLabel; }
    const MatchInfo& getLastMatch() const { return lastMatch; }
    /** Re-blend the last match at a new intensity (no re-render; quality shown is from match time). */
    void applyIntensity();

    // Auto Mix (needs only your vocal)
    bool canAutoMix() const { return tgtAudio != nullptr && ! matching.load(); }
    void startAutoMix();
    bool isAutoMixRunning() const { return matching.load() && runningAutoMix; }
    AutoMixPrefs autoMixPrefs;

    // Beat / instrumental (analysed for Auto Mix: loudness, masking, tempo, key; not played back yet)
    void loadBeatFile (const juce::File& file);
    void clearBeat();
    /** Use the half / double-time alternative as the tempo (the estimate can be an octave off). */
    void swapBeatTempo();
    const BeatInfo& getBeat() const { return beatInfo; }
    /** Put back the settings from before the last Match / Auto Mix (one undo step). */
    void revertLastMatch();
    /** Before / after comparison of the last Match / Auto Mix (switches the settings, undoable). */
    void setCompareBefore (bool before);
    bool isComparingBefore() const { return comparingBefore; }

    // ---- Standalone studio (record / takes / beat playback / monitoring / mixer / export) ----
    // Active only in the standalone app (or when forced by the self-test). In a DAW the plug-in only
    // processes the audio the host gives it and never opens audio devices.
    bool isStudioAvailable() const { return studioForced || wrapperType == wrapperType_Standalone; }
    void forceStudioForTests (bool on) { studioForced = on; }
    vm::StudioEngine& getStudio() { return studio; }
    void studioPlay();
    void studioStop();
    void studioRecord();
    void studioSeekSeconds (double sec);
    bool canRecord (juce::String* whyNot = nullptr) const;
    double studioPositionSec() const { return (double) studio.position() / juce::jmax (1.0, currentSampleRate); }
    double studioLengthSec() const { return (double) studio.contentLength() / juce::jmax (1.0, currentSampleRate); }
    const std::vector<TakeInfo>& getTakes() const { return takes; }
    int getActiveTake() const { return activeTake; }
    void selectTake (int index);        // plays it and makes it YOUR VOCAL (for Match / Auto Mix)
    void removeTake (int index);        // removes it from the session; the WAV file is kept
    juce::File getSessionFolder() const { return sessionFolder; }
    void newSession();                  // next recording goes to a new folder
    static juce::File defaultSessionsRoot();
    void setSessionsRootForTests (const juce::File& f) { sessionsRoot = f; }
    void exportStudio();                // background: <session>/Exports/<name> - Mix.wav and - Vocal.wav
    bool isExporting() const { return exporting.load(); }
    juce::File lastExportMix, lastExportVocal;
    void setMonitor (vm::Monitor m);
    vm::Monitor getMonitor() const { return (vm::Monitor) studio.monitor.load(); }
    void setStudioMix (const vm::StudioMix& m) { studio.setMix (m); }
    vm::StudioMix getStudioMix() const { return studio.getMix(); }
    float latencyOffsetMs = 0;          // added to the driver's round trip (positive = take moves earlier)
    int roundTripSamples() const;
    // the standalone app installs these (device dialog, device facts)
    std::function<void()> showDeviceSettings;
    std::function<DeviceInfo()> deviceInfo;
    // waveform overviews for the editor (peak per bucket, 0..1)
    const std::vector<float>& getBeatOverview() const { return beatOverview; }
    const std::vector<float>& getTakeOverview() const { return takeOverview; }
    double getTakeStartSec() const { return activeTake >= 0 && activeTake < (int) takes.size() ? takes[(size_t) activeTake].startSec : 0.0; }
    bool recordDropped() const { return droppedSamples.load() > 0; }

    // Status line + change notifications for the editor
    juce::String getStatus() const { return status; }
    juce::ChangeBroadcaster changes;
    void sendChangeMessageAsync() { changes.sendChangeMessage(); }

    // Real-time read-outs
    vm::Engine& getEngine() { return engine; }
    double getSampleRateHz() const { return currentSampleRate; }
    double getHostTempo() const { return hostTempo.load(); }

    // Editor UI state (saved with the session)
    int uiPage = 0;                     // 0 = VOICE, 1 = SPACE
    int uiWidth = 0;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void setStatus (const juce::String& s) { status = s; sendChangeMessageAsync(); }
    void analyseInBackground (Source s, std::shared_ptr<vm::AudioData> audio, const juce::String& name, const juce::String& path);
    void markDirtyIfUserEdit();
    juce::ValueTree paramsToTree (const vm::ParamSet& p, const juce::String& type) const;
    vm::ParamSet treeToParams (const juce::ValueTree& t, const vm::ParamSet& fallback) const;
    juce::var presetToVar (const juce::String& name) const;
    void loadGlobalSettings();
    void saveGlobalSettings() const;
    void loadPresetValues (const vm::ParamSet& values);

    std::vector<juce::RangedAudioParameter*> params;
    std::vector<std::atomic<float>*> raw;
    vm::Engine engine;
    double currentSampleRate = 44100.0;
    std::atomic<double> hostTempo { 0.0 };
    std::vector<float> paramBlock;

    // undo
    struct Step { juce::String name; vm::ParamSet values; };
    std::vector<Step> undoStack, redoStack;
    std::optional<Step> pendingEdit;
    int editDepth = 0;

    vm::ParamSet presetBaseline {};    // values of the loaded preset (for dirty flag / module reset)
    juce::StringArray favourites;
    std::array<std::optional<vm::ParamSet>, 4> slots;
    std::array<PresetState, 4> slotPresets;     // preset name / variant shown with each slot (like the prototype)
    int activeSlot = 0;
    juce::String clipboardModule;
    std::map<int, float> clipboard;

    SourceInfo refInfo, tgtInfo;
    std::shared_ptr<vm::AudioData> refAudio, tgtAudio;
    BeatInfo beatInfo;
    std::shared_ptr<const vm::BeatAnalysis> beatAnalysis;
    float pendingBeatBpm = 0;          // tempo choice to restore after a session reload
    void updateBeatInfo();

    // studio
    struct StudioSink;
    friend struct StudioSink;
    vm::StudioEngine studio;
    bool studioForced = false;
    std::shared_ptr<const vm::AudioData> beatOriginal, beatPlay, takePlay;   // beatPlay / takePlay at the device rate
    std::vector<TakeInfo> takes;
    int activeTake = -1;
    juce::File sessionFolder, sessionsRoot;
    juce::TimeSliceThread writerThread { "VocalMatcher recorder" };
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> recWriter;
    juce::SpinLock writerLock;
    juce::File recFile;
    int recRoundTrip = 0;
    std::atomic<long long> droppedSamples { 0 };
    std::atomic<bool> exporting { false };
    std::vector<float> beatOverview, takeOverview;
    std::unique_ptr<vm::RecordSink> sink;
    double studioRate = 0;              // rate beatPlay / takePlay were made for
    void initStudio();
    void shutdownStudio();
    void studioPrepare (double sampleRate, int block);
    void rebuildStudioContent();        // resample beat / active take to the device rate (background)
    void loadTakeAudio (int index, bool makeYourVocal);
    void stopRecordingAndKeepTake();
    juce::File nextTakeFile();
    void saveStudioState (juce::ValueTree& session) const;
    void loadStudioState (const juce::ValueTree& session);

    // learn from playback (audio thread -> FIFO -> message thread)
    std::atomic<bool> learning { false };
    std::atomic<long long> learnedSamples { 0 };
    juce::AbstractFifo learnFifo { 1 << 18 };
    std::vector<float> learnBuffer;
    std::vector<float> learned;

    // match
    std::atomic<bool> matching { false }, abortMatch { false };
    std::atomic<float> progress { 0.0f };
    juce::String progressLabel;
    juce::CriticalSection labelLock;
    MatchInfo lastMatch;
    int refPresetCount = 0;
    bool runningAutoMix = false, comparingBefore = false;
    void applyBlend (double k);

    juce::String status { "Load a reference vocal and your vocal, then press MATCH." };
    juce::ThreadPool pool { juce::ThreadPoolOptions{}.withThreadName ("VocalMatcher analysis").withNumberOfThreads (1) };
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);
    bool autoTestMatch = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalMatcherProcessor)
};
