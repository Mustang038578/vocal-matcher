// Standalone studio: recording to WAV, takes, session folder, beat / take playback audio at the
// device rate, monitoring, mixer and export. The real-time part is vm::StudioEngine (core/Studio.*).
#include "PluginProcessor.h"

using namespace vm;
using Source = VocalMatcherProcessor::Source;

namespace
{
constexpr double kOverviewSec = 0.02;   // one waveform-overview bucket per 20 ms

/** Resample with JUCE's windowed-sinc interpolator, compensating its 100-sample delay. */
std::shared_ptr<const AudioData> resampled (const AudioData& in, double rate)
{
    if (std::abs (in.sampleRate - rate) < 1e-6) return std::make_shared<const AudioData> (in);
    auto out = std::make_shared<AudioData>();
    out->sampleRate = rate;
    const double ratio = in.sampleRate / rate;
    const int outN = (int) std::floor ((double) in.length() / ratio);
    const int skip = (int) std::lround (100.0 / ratio);
    for (const auto& c : in.channels)
    {
        std::vector<float> src (c);
        src.resize (src.size() + 512, 0.0f);
        std::vector<float> o ((size_t) (outN + skip), 0.0f);
        juce::WindowedSincInterpolator it;
        it.process (ratio, src.data(), o.data(), outN + skip);
        out->channels.emplace_back (o.begin() + skip, o.end());
    }
    return out;
}

std::vector<float> overviewOf (const AudioData& a)
{
    const size_t per = (size_t) juce::jmax (1.0, kOverviewSec * a.sampleRate);
    std::vector<float> o ((a.length() + per - 1) / per, 0.0f);
    for (const auto& c : a.channels)
        for (size_t i = 0; i < c.size(); ++i) o[i / per] = juce::jmax (o[i / per], std::abs (c[i]));
    for (auto& v : o) v = juce::jmin (1.0f, v);
    return o;
}

bool readFile (const juce::File& f, AudioData& out, double maxSeconds, bool mono, juce::String& err)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (f));
    if (reader == nullptr) { err = "Cannot open " + f.getFileName() + "."; return false; }
    const int len = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (reader->sampleRate * maxSeconds));
    const int ch = (int) juce::jmin (2u, reader->numChannels);
    juce::AudioBuffer<float> buf (ch, juce::jmax (1, len));
    buf.clear();
    reader->read (&buf, 0, len, 0, true, ch > 1);
    out.sampleRate = reader->sampleRate;
    out.channels.clear();
    if (mono)
    {
        std::vector<float> m ((size_t) len, 0.0f);
        for (int c = 0; c < ch; ++c)
            for (int i = 0; i < len; ++i) m[(size_t) i] += buf.getSample (c, i) / (float) ch;
        out.channels.push_back (std::move (m));
    }
    else
        for (int c = 0; c < ch; ++c) out.channels.emplace_back (buf.getReadPointer (c), buf.getReadPointer (c) + len);
    return true;
}

bool writeWav (const juce::File& f, const AudioData& a, juce::String& err)
{
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release());
    if (os == nullptr) { err = "Cannot write " + f.getFullPathName(); return false; }
    juce::WavAudioFormat wav;
    auto w = wav.createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (a.sampleRate).withNumChannels ((int) a.channels.size()).withBitsPerSample (24));
    if (w == nullptr) { err = "Cannot create a WAV writer for " + f.getFileName(); return false; }
    std::vector<const float*> ptrs;
    for (const auto& c : a.channels) ptrs.push_back (c.data());
    if (! w->writeFromFloatArrays (ptrs.data(), (int) ptrs.size(), (int) a.length())) { err = "Writing " + f.getFileName() + " failed (disk full?)"; return false; }
    return true;
}
} // namespace

std::shared_ptr<const AudioData> resampledForStudio (const AudioData& in, double rate) { return resampled (in, rate); }
std::vector<float> studioOverview (const AudioData& a) { return overviewOf (a); }

//==============================================================================
struct VocalMatcherProcessor::StudioSink : vm::RecordSink
{
    explicit StudioSink (VocalMatcherProcessor& p) : proc (p) {}
    void write (const float* mono, int n) override
    {
        const juce::SpinLock::ScopedTryLockType tl (proc.writerLock);
        if (! tl.isLocked()) { proc.droppedSamples += n; return; }
        if (proc.recWriter == nullptr) return;
        const float* chans[1] = { mono };
        if (! proc.recWriter->write (chans, n)) proc.droppedSamples += n;
    }
    VocalMatcherProcessor& proc;
};

void VocalMatcherProcessor::initStudio()
{
    sink = std::make_unique<StudioSink> (*this);
    sessionsRoot = defaultSessionsRoot();
}

void VocalMatcherProcessor::shutdownStudio()
{
    studio.stop();
    {
        const juce::SpinLock::ScopedLockType sl (writerLock);
        recWriter.reset(); // flushes the take to disk
    }
    writerThread.stopThread (4000);
}

juce::File VocalMatcherProcessor::defaultSessionsRoot()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Vocal Matcher").getChildFile ("Sessions");
}

void VocalMatcherProcessor::studioPrepare (double sampleRate, int block)
{
    studio.prepare (sampleRate, block, engine.getLatencySamples());
    if (isStudioAvailable() && std::abs (sampleRate - studioRate) > 1e-6 && (beatOriginal != nullptr || activeTake >= 0))
        juce::MessageManager::callAsync ([this, a = alive] { if (a->load()) rebuildStudioContent(); });
}

int VocalMatcherProcessor::roundTripSamples() const
{
    int rt = 0;
    if (deviceInfo)
    {
        const auto di = deviceInfo();
        if (di.valid) rt = di.inputLatency + di.outputLatency;
    }
    return rt + (int) std::lround (latencyOffsetMs * 0.001 * currentSampleRate);
}

void VocalMatcherProcessor::setMonitor (Monitor m)
{
    studio.monitor = (int) m;
    sendChangeMessageAsync();
}

//==============================================================================
void VocalMatcherProcessor::rebuildStudioContent()
{
    const double rate = currentSampleRate;
    studioRate = rate;
    if (beatOriginal != nullptr)
    {
        auto orig = beatOriginal;
        pool.addJob ([this, orig, rate, a = alive]
        {
            auto bp = resampled (*orig, rate);
            juce::MessageManager::callAsync ([this, bp, a]
            {
                if (! a->load()) return;
                beatPlay = bp;
                studio.setBeat (bp);
                sendChangeMessageAsync();
            });
        });
    }
    if (activeTake >= 0) loadTakeAudio (activeTake, false);
}

void VocalMatcherProcessor::loadTakeAudio (int index, bool makeYourVocal)
{
    if (index < 0 || index >= (int) takes.size()) return;
    const auto info = takes[(size_t) index];
    const double rate = currentSampleRate;
    pool.addJob ([this, index, info, rate, makeYourVocal, a = alive]
    {
        auto orig = std::make_shared<AudioData>();
        juce::String err;
        const bool ok = info.file.existsAsFile() && readFile (info.file, *orig, 3600.0, true, err);
        auto play = ok ? resampled (*orig, rate) : nullptr;
        auto ov = ok ? overviewOf (*play) : std::vector<float>();
        juce::MessageManager::callAsync ([this, index, info, orig, play, ov, ok, rate, makeYourVocal, a]
        {
            if (! a->load()) return;
            if (index >= (int) takes.size() || takes[(size_t) index].file != info.file) return; // list changed meanwhile
            auto& t = takes[(size_t) index];
            t.missing = ! ok;
            if (! ok) { setStatus (info.name + ": file not found (" + info.file.getFullPathName() + ")."); return; }
            t.lengthSec = (double) orig->length() / orig->sampleRate;
            activeTake = index;
            takePlay = play;
            takeOverview = ov;
            studioRate = rate;
            studio.setTake (play, (int64_t) std::llround (t.startSec * rate));
            if (makeYourVocal) analyseInBackground (Source::target, orig, info.name, info.file.getFullPathName());
            sendChangeMessageAsync();
        });
    });
}

juce::File VocalMatcherProcessor::nextTakeFile()
{
    for (int n = (int) takes.size() + 1;; ++n)
    {
        auto f = sessionFolder.getChildFile ("Take " + juce::String (n) + ".wav");
        if (! f.exists()) return f;
    }
}

bool VocalMatcherProcessor::canRecord (juce::String* whyNot) const
{
    auto fail = [&] (const juce::String& s) { if (whyNot) *whyNot = s; return false; };
    if (! isStudioAvailable()) return fail ("Recording is available in the standalone app. In a DAW, record on a track and use Learn or Load.");
    if (getTotalNumInputChannels() == 0) return fail ("No audio input. Open Audio Settings and choose an input device.");
    if (deviceInfo)
    {
        const auto di = deviceInfo();
        if (! di.valid) return fail ("No audio device. Open Audio Settings and choose the input and output devices.");
        if (di.numInputs == 0) return fail ("No input channel is active. Open Audio Settings and enable your microphone's input channel.");
        if (di.inputMuted) return fail ("The input is muted. Open Audio Settings and untick \"Mute audio input\" (the studio's Monitor setting controls what you hear).");
    }
    if (exporting.load()) return fail ("Wait for the export to finish.");
    return true;
}

void VocalMatcherProcessor::studioRecord()
{
    if (studio.isRecording()) { stopRecordingAndKeepTake(); return; }
    juce::String why;
    if (! canRecord (&why)) { setStatus (why); return; }
    if (sessionFolder == juce::File())
    {
        auto f = sessionsRoot.getChildFile ("Session " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S"));
        sessionFolder = f.getNonexistentSibling (false);
    }
    if (! sessionFolder.createDirectory()) { setStatus ("Cannot create the session folder " + sessionFolder.getFullPathName()); return; }
    recFile = nextTakeFile();
    std::unique_ptr<juce::OutputStream> os (recFile.createOutputStream().release());
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w;
    if (os != nullptr) w = wav.createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (currentSampleRate).withNumChannels (1).withBitsPerSample (24));
    if (w == nullptr) { setStatus ("Cannot write " + recFile.getFullPathName()); return; }
    if (! writerThread.isThreadRunning()) writerThread.startThread();
    auto tw = std::make_unique<juce::AudioFormatWriter::ThreadedWriter> (w.release(), writerThread, (int) (currentSampleRate * 8));
    {
        const juce::SpinLock::ScopedLockType sl (writerLock);
        recWriter = std::move (tw);
    }
    recRoundTrip = roundTripSamples();
    droppedSamples = 0;
    studio.startRecording();
    setStatus ("Recording " + recFile.getFileNameWithoutExtension() + " - press Stop (or Record) to finish.");
}

void VocalMatcherProcessor::stopRecordingAndKeepTake()
{
    studio.stop();
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> w;
    {
        const juce::SpinLock::ScopedLockType sl (writerLock);
        w = std::move (recWriter);
    }
    if (w == nullptr) return;
    w.reset(); // writes what is still buffered and closes the file
    TakeInfo t;
    t.name = recFile.getFileNameWithoutExtension();
    t.file = recFile;
    t.startSec = (double) (studio.recordStart() - recRoundTrip) / currentSampleRate;
    takes.push_back (t);
    loadTakeAudio ((int) takes.size() - 1, true);
    setStatus (t.name + " saved to " + recFile.getFullPathName() + (droppedSamples.load() > 0 ? " - WARNING: " + juce::String (droppedSamples.load()) + " samples were lost (disk too slow)." : juce::String())
               + " It is now YOUR VOCAL (for Match / Auto Mix).");
}

void VocalMatcherProcessor::studioPlay()
{
    if (studio.isRecording()) return;
    if (studio.isPlaying()) { studio.stop(); sendChangeMessageAsync(); return; }
    studio.play();
    sendChangeMessageAsync();
}

void VocalMatcherProcessor::studioStop()
{
    if (studio.isRecording()) stopRecordingAndKeepTake();
    else studio.stop();
    sendChangeMessageAsync();
}

void VocalMatcherProcessor::studioSeekSeconds (double sec)
{
    if (studio.isRecording()) return;
    studio.seek ((int64_t) std::llround (juce::jmax (0.0, sec) * currentSampleRate));
}

void VocalMatcherProcessor::selectTake (int index)
{
    if (index < 0 || index >= (int) takes.size() || studio.isRecording()) return;
    loadTakeAudio (index, true);
}

void VocalMatcherProcessor::removeTake (int index)
{
    if (index < 0 || index >= (int) takes.size() || studio.isRecording()) return;
    const auto t = takes[(size_t) index];
    takes.erase (takes.begin() + index);
    if (index == activeTake)
    {
        activeTake = -1;
        takePlay.reset();
        takeOverview.clear();
        studio.clearTake();
        if (! takes.empty()) loadTakeAudio ((int) takes.size() - 1, false);
    }
    else if (index < activeTake) --activeTake;
    setStatus (t.name + " removed from the session. The file is kept: " + t.file.getFullPathName());
}

void VocalMatcherProcessor::newSession()
{
    if (studio.isRecording()) stopRecordingAndKeepTake();
    studio.stop();
    sessionFolder = juce::File();
    takes.clear();
    activeTake = -1;
    takePlay.reset();
    takeOverview.clear();
    studio.clearTake();
    setStatus ("New session: the next recording starts a new folder in " + sessionsRoot.getFullPathName());
}

void VocalMatcherProcessor::exportStudio()
{
    if (exporting.load()) return;
    if (takePlay == nullptr || activeTake < 0) { setStatus ("Record or select a take to export."); return; }
    const auto take = takePlay, beat = beatPlay;
    const auto info = takes[(size_t) activeTake];
    const double rate = currentSampleRate;
    const auto params = getParams();
    const auto mix = studio.getMix();
    const auto folder = (sessionFolder != juce::File() ? sessionFolder : sessionsRoot).getChildFile ("Exports");
    exporting = true;
    setStatus ("Exporting " + info.name + "...");
    pool.addJob ([this, take, beat, info, rate, params, mix, folder, a = alive]
    {
        const auto r = renderStudio (take.get(), (int64_t) std::llround (info.startSec * rate), beat.get(), params, mix, rate, 2.0);
        juce::String err;
        folder.createDirectory();
        const auto fm = folder.getChildFile (info.name + " - Mix.wav").getNonexistentSibling (false);
        const auto fv = folder.getChildFile (info.name + " - Vocal.wav").getNonexistentSibling (false);
        const bool ok = writeWav (fm, r.mix, err) && writeWav (fv, r.vocal, err);
        juce::MessageManager::callAsync ([this, ok, err, fm, fv, r, a]
        {
            if (! a->load()) return;
            exporting = false;
            if (! ok) { setStatus ("Export failed: " + err); return; }
            lastExportMix = fm;
            lastExportVocal = fv;
            juce::String msg = "Exported " + fm.getFileName() + " (peak " + juce::String (r.mixPeakDb, 1) + " dBFS) and " + fv.getFileName() + " to " + fm.getParentDirectory().getFullPathName() + ".";
            if (r.mixPeakDb > -0.1) msg << " The mix clips: lower Master by " << juce::String (r.mixPeakDb + 0.3, 1) << " dB and export again.";
            setStatus (msg);
        });
    });
}

//==============================================================================
void VocalMatcherProcessor::saveStudioState (juce::ValueTree& s) const
{
    juce::ValueTree t ("Studio");
    t.setProperty ("folder", sessionFolder.getFullPathName(), nullptr);
    t.setProperty ("active", activeTake, nullptr);
    t.setProperty ("monitor", studio.monitor.load(), nullptr);
    t.setProperty ("latencyOffsetMs", latencyOffsetMs, nullptr);
    const auto m = studio.getMix();
    t.setProperty ("beatDb", m.beat.gainDb, nullptr);   t.setProperty ("beatMute", m.beat.mute, nullptr);   t.setProperty ("beatSolo", m.beat.solo, nullptr);
    t.setProperty ("vocalDb", m.vocal.gainDb, nullptr); t.setProperty ("vocalMute", m.vocal.mute, nullptr); t.setProperty ("vocalSolo", m.vocal.solo, nullptr);
    t.setProperty ("masterDb", m.masterDb, nullptr);
    for (const auto& tk : takes)
    {
        juce::ValueTree c ("Take");
        c.setProperty ("name", tk.name, nullptr);
        c.setProperty ("file", tk.file.getFullPathName(), nullptr);
        c.setProperty ("start", tk.startSec, nullptr);
        c.setProperty ("length", tk.lengthSec, nullptr);
        t.appendChild (c, nullptr);
    }
    s.appendChild (t, nullptr);
}

void VocalMatcherProcessor::loadStudioState (const juce::ValueTree& s)
{
    auto t = s.getChildWithName ("Studio");
    takes.clear();
    activeTake = -1;
    takePlay.reset();
    takeOverview.clear();
    studio.clearTake();
    if (! t.isValid()) return;
    const auto folder = t.getProperty ("folder").toString();
    sessionFolder = juce::File::isAbsolutePath (folder) ? juce::File (folder) : juce::File();
    studio.monitor = juce::jlimit (0, 2, (int) t.getProperty ("monitor", 0));
    latencyOffsetMs = juce::jlimit (-100.0f, 100.0f, (float) t.getProperty ("latencyOffsetMs", 0.0f));
    StudioMix m;
    m.beat.gainDb = juce::jlimit (-60.0f, 12.0f, (float) t.getProperty ("beatDb", 0.0f));
    m.beat.mute = (bool) t.getProperty ("beatMute", false); m.beat.solo = (bool) t.getProperty ("beatSolo", false);
    m.vocal.gainDb = juce::jlimit (-60.0f, 12.0f, (float) t.getProperty ("vocalDb", 0.0f));
    m.vocal.mute = (bool) t.getProperty ("vocalMute", false); m.vocal.solo = (bool) t.getProperty ("vocalSolo", false);
    m.masterDb = juce::jlimit (-60.0f, 12.0f, (float) t.getProperty ("masterDb", 0.0f));
    studio.setMix (m);
    for (auto c : t)
        if (c.hasType ("Take"))
        {
            TakeInfo tk;
            tk.name = c.getProperty ("name").toString();
            const auto path = c.getProperty ("file").toString();
            tk.file = juce::File::isAbsolutePath (path) ? juce::File (path) : juce::File();
            tk.startSec = (double) c.getProperty ("start", 0.0);
            tk.lengthSec = (double) c.getProperty ("length", 0.0);
            tk.missing = ! tk.file.existsAsFile();
            takes.push_back (tk);
        }
    const int act = (int) t.getProperty ("active", -1);
    if (act >= 0 && act < (int) takes.size())
    {
        activeTake = act;
        if (isStudioAvailable()) loadTakeAudio (act, false);
    }
}
