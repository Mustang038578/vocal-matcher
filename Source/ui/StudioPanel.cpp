#include "StudioPanel.h"

namespace vmui
{
namespace
{
juce::String timeText (double sec)
{
    const bool neg = sec < 0;
    sec = std::abs (sec);
    const int m = (int) (sec / 60.0);
    const double s = sec - 60.0 * m;
    return (neg ? "-" : "") + juce::String (m) + ":" + juce::String (s, 1).paddedLeft ('0', 4);
}

juce::String dbText (float db)
{
    if (db <= -59.95f) return "-inf";
    return (db > 0.05f ? "+" : "") + juce::String (db, 1);
}

/** Peak meter (vertical when tall), -60..+6 dB, clip mark at the top. */
void drawMeter (juce::Graphics& g, juce::Rectangle<float> r, float db, bool clip)
{
    g.setColour (col::inset);
    g.fillRoundedRectangle (r, 2.0f);
    const float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 66.0f);
    const bool vertical = r.getHeight() > r.getWidth();
    auto fill = vertical ? r.withTop (r.getBottom() - r.getHeight() * norm) : r.withWidth (r.getWidth() * norm);
    const juce::Colour c = db > -0.1f ? col::danger : db > -6.0f ? col::warning : col::success;
    g.setColour (c.withAlpha (0.85f));
    g.fillRoundedRectangle (fill, 2.0f);
    if (clip)
    {
        g.setColour (col::danger);
        g.fillRect (vertical ? r.withHeight (4.0f) : r.withLeft (r.getRight() - 4.0f));
    }
}

void drawWave (juce::Graphics& g, const std::vector<float>& ov, double startSec, double viewSec, juce::Rectangle<float> lane, juce::Colour c)
{
    if (ov.empty() || viewSec <= 0) return;
    const double bucketSec = 0.02;   // studioOverview: one peak per 20 ms
    const float mid = lane.getCentreY(), half = lane.getHeight() * 0.45f;
    juce::Path p;
    const int w = (int) lane.getWidth();
    bool any = false;
    for (int x = 0; x < w; ++x)
    {
        const double t0 = viewSec * x / w - startSec, t1 = viewSec * (x + 1) / w - startSec;
        int b0 = (int) std::floor (t0 / bucketSec), b1 = (int) std::ceil (t1 / bucketSec);
        b0 = juce::jmax (0, b0);
        b1 = juce::jmin ((int) ov.size(), juce::jmax (b1, b0 + 1));
        if (b0 >= (int) ov.size() || t1 < 0) continue;
        float pk = 0;
        for (int b = b0; b < b1; ++b) pk = juce::jmax (pk, ov[(size_t) b]);
        const float h = juce::jmax (0.5f, pk * half);
        p.addRectangle (lane.getX() + (float) x, mid - h, 1.0f, 2.0f * h);
        any = true;
    }
    if (! any) return;
    g.setColour (c.withAlpha (0.75f));
    g.fillPath (p);
}
} // namespace

//==============================================================================
juce::Rectangle<float> Fader::track() const { return getLocalBounds().toFloat().reduced (0.0f, 8.0f).withTrimmedRight (12.0f); }

float Fader::yOf (float d) const
{
    const auto t = track();
    // 0..1 with more resolution near 0 dB (-60..+12, sqrt-shaped below 0 dB)
    const float norm = d >= 0 ? 0.8f + 0.2f * d / 12.0f : 0.8f * std::sqrt (juce::jlimit (0.0f, 1.0f, (d + 60.0f) / 60.0f));
    return t.getBottom() - t.getHeight() * norm;
}

void Fader::setFromY (float y)
{
    const auto t = track();
    const float norm = juce::jlimit (0.0f, 1.0f, (t.getBottom() - y) / t.getHeight());
    float d = norm >= 0.8f ? (norm - 0.8f) / 0.2f * 12.0f : (norm / 0.8f) * (norm / 0.8f) * 60.0f - 60.0f;
    d = std::round (d * 2.0f) / 2.0f;   // 0.5 dB steps
    if (std::abs (d) < 0.75f) d = 0;      // snap to 0 dB
    db = juce::jlimit (-60.0f, 12.0f, d);
    if (onChange) onChange (db);
    repaint();
}

void Fader::paint (juce::Graphics& g)
{
    const auto t = track();
    const float cx = t.getCentreX();
    g.setColour (col::inset);
    g.fillRoundedRectangle (juce::Rectangle<float> (cx - 2.5f, t.getY(), 5.0f, t.getHeight()), 2.5f);
    g.setColour (col::text3);
    for (float mark : { 12.0f, 6.0f, 0.0f, -6.0f, -12.0f, -24.0f, -48.0f })
        g.fillRect (juce::Rectangle<float> (cx - (mark == 0 ? 9.0f : 6.0f), yOf (mark) - 0.5f, mark == 0 ? 18.0f : 12.0f, 1.0f));
    drawMeter (g, juce::Rectangle<float> ((float) getWidth() - 7.0f, t.getY(), 6.0f, t.getHeight()), meterDb, clip);
    const float y = yOf (db);
    auto cap = juce::Rectangle<float> (cx - 11.0f, y - 7.0f, 22.0f, 14.0f);
    g.setColour (col::knobBody);
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (isEnabled() ? col::text : col::text3);
    g.fillRect (cap.withSizeKeepingCentre (16.0f, 2.0f));
    g.setColour (col::borderStrong);
    g.drawRoundedRectangle (cap, 3.0f, 1.0f);
}

//==============================================================================
double Timeline::viewSeconds() const
{
    double len = proc.studioLengthSec();
    if (proc.getStudio().isRecording()) len = juce::jmax (len, proc.studioPositionSec() + 10.0);
    return juce::jmax (30.0, std::ceil ((len + 2.0) / 10.0) * 10.0);
}

void Timeline::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (col::inset);
    g.fillRoundedRectangle (b, 8.0f);
    g.setColour (col::borderSubtle);
    g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);
    const auto l = lanes();
    const double view = viewSeconds();
    // ruler
    g.setFont (Fonts::mono (9.5f));
    const double step = view <= 60 ? 5.0 : view <= 180 ? 15.0 : 30.0;
    for (double s = 0; s <= view; s += step)
    {
        const float x = l.getX() + (float) (s / view) * l.getWidth();
        g.setColour (col::borderSubtle);
        g.fillRect (juce::Rectangle<float> (x, l.getY(), 1.0f, l.getHeight()));
        g.setColour (col::text3);
        g.drawText (timeText (s).upToLastOccurrenceOf (".", false, false), juce::Rectangle<float> (x + 3.0f, 2.0f, 50.0f, 12.0f), juce::Justification::centredLeft, false);
    }
    auto beatLane = l.withHeight (l.getHeight() * 0.5f).reduced (0.0f, 4.0f);
    auto takeLane = l.withTrimmedTop (l.getHeight() * 0.5f).reduced (0.0f, 4.0f);
    const auto& bt = proc.getBeat();
    drawMicroLabel (g, "BEAT", juce::Rectangle<float> (12.0f, beatLane.getY(), 50.0f, beatLane.getHeight()), bt.loaded ? col::text2 : col::text3);
    drawMicroLabel (g, "TAKE", juce::Rectangle<float> (12.0f, takeLane.getY(), 50.0f, takeLane.getHeight()), proc.getActiveTake() >= 0 ? col::text2 : col::text3);
    drawWave (g, proc.getBeatOverview(), 0.0, view, beatLane, col::ref);
    drawWave (g, proc.getTakeOverview(), proc.getTakeStartSec(), view, takeLane, col::target);
    g.setFont (Fonts::ui (11.0f));
    g.setColour (col::text3);
    if (proc.getBeatOverview().empty())
        g.drawText (bt.loaded ? "Beat loaded (waveform is shown once it is prepared for playback)" : "No beat. Load or drop an instrumental (optional).",
                    beatLane.reduced (8.0f, 0.0f), juce::Justification::centredLeft, true);
    auto& st = proc.getStudio();
    const double fs = juce::jmax (1.0, proc.getSampleRateHz());
    if (st.isRecording())
    {
        const float x0 = l.getX() + (float) (((double) st.recordStart() / fs) / view) * l.getWidth();
        const float x1 = l.getX() + (float) (proc.studioPositionSec() / view) * l.getWidth();
        g.setColour (col::danger.withAlpha (0.25f));
        g.fillRect (juce::Rectangle<float> (x0, takeLane.getY(), juce::jmax (1.0f, x1 - x0), takeLane.getHeight()));
        g.setColour (col::danger);
        g.drawText ("Recording...", juce::Rectangle<float> (x0 + 6.0f, takeLane.getY(), 120.0f, takeLane.getHeight()), juce::Justification::centredLeft, false);
    }
    else if (proc.getTakeOverview().empty())
        g.drawText ("No take yet. Press Record (the beat plays while you record).", takeLane.reduced (8.0f, 0.0f), juce::Justification::centredLeft, true);
    // playhead
    const float px = l.getX() + (float) (proc.studioPositionSec() / view) * l.getWidth();
    g.setColour (st.isRecording() ? col::danger : col::text);
    g.fillRect (juce::Rectangle<float> (px - 0.5f, l.getY() - 2.0f, 1.5f, l.getHeight() + 2.0f));
    juce::Path tri;
    tri.addTriangle (px - 5.0f, l.getY() - 6.0f, px + 5.0f, l.getY() - 6.0f, px, l.getY());
    g.fillPath (tri);
}

void Timeline::mouseDown (const juce::MouseEvent& e)
{
    const auto l = lanes();
    if (e.position.x < l.getX() || proc.getStudio().isRecording()) return;
    proc.studioSeekSeconds (viewSeconds() * (e.position.x - l.getX()) / l.getWidth());
    repaint();
}

//==============================================================================
int TakesList::rowAt (float y) const
{
    const int r = (int) std::floor ((y - 22.0f) / rowH);
    const int idx = firstRow + r;
    return (y >= 22.0f && idx >= 0 && idx < (int) proc.getTakes().size()) ? idx : -1;
}

void TakesList::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (col::inset);
    g.fillRoundedRectangle (b, 8.0f);
    g.setColour (col::borderSubtle);
    g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);
    drawMicroLabel (g, "TAKES", juce::Rectangle<float> (10.0f, 4.0f, 100.0f, 16.0f), col::text2);
    const auto& takes = proc.getTakes();
    const int visible = (getHeight() - 24) / rowH;
    firstRow = juce::jlimit (0, juce::jmax (0, (int) takes.size() - visible), firstRow);
    if (takes.empty())
    {
        g.setColour (col::text3);
        g.setFont (Fonts::ui (11.0f));
        g.drawFittedText ("Each recording is saved as a new WAV file in the session folder. Recordings are never changed or deleted by the app.",
                          getLocalBounds().reduced (10, 0).withTrimmedTop (24).withHeight (44), juce::Justification::topLeft, 3);
        return;
    }
    for (int i = 0; i < visible && firstRow + i < (int) takes.size(); ++i)
    {
        const int idx = firstRow + i;
        const auto& t = takes[(size_t) idx];
        auto row = juce::Rectangle<float> (4.0f, 22.0f + (float) (i * rowH), b.getWidth() - 8.0f, (float) rowH - 2.0f);
        const bool active = idx == proc.getActiveTake();
        if (active || idx == hover)
        {
            g.setColour (active ? col::target.withAlpha (0.18f) : col::panelHi);
            g.fillRoundedRectangle (row, 4.0f);
        }
        g.setColour (t.missing ? col::warning : active ? col::text : col::text2);
        g.setFont (Fonts::ui (12.0f, active ? Fonts::semibold : Fonts::regular));
        g.drawText (t.name + (t.missing ? " (file missing)" : ""), row.withTrimmedLeft (8.0f).withTrimmedRight (90.0f), juce::Justification::centredLeft, true);
        g.setFont (Fonts::mono (10.5f));
        g.setColour (col::text3);
        g.drawText (timeText (t.lengthSec), row.withTrimmedRight (28.0f).withLeft (row.getRight() - 90.0f), juce::Justification::centredRight, false);
        if (idx == hover) drawIcon (g, Icon::close, row.withLeft (row.getRight() - 22.0f).withSizeKeepingCentre (12.0f, 12.0f), col::text2);
    }
}

void TakesList::mouseDown (const juce::MouseEvent& e)
{
    const int idx = rowAt (e.position.y);
    if (idx < 0 || proc.getStudio().isRecording()) return;
    if (e.position.x > (float) getWidth() - 30.0f)
    {
        const auto name = proc.getTakes()[(size_t) idx].name;
        juce::Component::SafePointer<TakesList> safe (this);
        juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon).withTitle ("Remove take?")
                                          .withMessage ("Remove \"" + name + "\" from the session? The WAV file stays in the session folder.")
                                          .withButton ("Remove", 1).withButton ("Cancel", 0).withAssociatedComponent (this),
                                      [safe, idx, name] (int r)
        {
            if (r != 1 || safe == nullptr) return;
            const auto& t = safe->proc.getTakes();
            if (idx < (int) t.size() && t[(size_t) idx].name == name) safe->proc.removeTake (idx);
            safe->repaint();
        });
        return;
    }
    if (idx != proc.getActiveTake()) proc.selectTake (idx);
    repaint();
}

void TakesList::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    firstRow += w.deltaY < 0 ? 1 : w.deltaY > 0 ? -1 : 0;
    repaint();
}

//==============================================================================
StudioPanel::StudioPanel (VocalMatcherProcessor& p, EditorHost& h) : proc (p), host (h), timeline (p), takesList (p)
{
    close.framed = false;
    close.onClick = [this] { host.closeStudio(); };
    settings.setTooltip ("Choose the input (microphone / interface) and output devices, sample rate and buffer size.");
    settings.onClick = [this] { if (proc.showDeviceSettings) proc.showDeviceSettings(); };
    const double latMs = 1000.0 * proc.getLatencySamples() / juce::jmax (1.0, proc.getSampleRateHz());
    monOff.setTooltip ("Hear only the beat and takes, not the microphone (use this with speakers, or when your interface has direct monitoring).");
    monDry.setTooltip ("Hear the microphone unprocessed (adds only the audio device's buffer latency).");
    monProc.setTooltip ("Hear the microphone through the whole Vocal Matcher chain. The chain adds " + juce::String (latMs, 1)
                        + " ms on top of the device latency, which some singers notice. Takes are always recorded dry.");
    monOff.onClick = [this] { proc.setMonitor (vm::Monitor::off); refresh(); };
    monDry.onClick = [this] { proc.setMonitor (vm::Monitor::dry); refresh(); };
    monProc.onClick = [this] { proc.setMonitor (vm::Monitor::processed); refresh(); };
    rec.setAccent (col::danger);
    rec.onClick = [this] { proc.studioRecord(); refresh(); };
    play.onClick = [this] { proc.studioPlay(); refresh(); };
    toStart.setTooltip ("Move the playhead to the start.");
    toStart.onClick = [this] { if (proc.getStudio().isPlaying()) proc.studioStop(); proc.studioSeekSeconds (0); refresh(); };
    latency.setTooltip ("Recording offset added to the latency the audio driver reports. If takes sound late against the beat, move right; early, move left. "
                        "Double-click: 0 ms. Applies to the next recording.");
    latency.onChange = [this] (float v) { proc.latencyOffsetMs = std::round ((v - 0.5f) * 100.0f); repaint(); };
    for (juce::Component* c : std::initializer_list<juce::Component*> { &close, &settings, &monOff, &monDry, &monProc, &rec, &play, &toStart, &latency, &timeline, &takesList })
        addAndMakeVisible (c);

    auto mixer = [this] (Fader& f, const juce::String& tip)
    {
        f.setTooltip (tip + " Drag; double-click: 0 dB.");
        f.onChange = [this] (float) { pushMix(); };
        addAndMakeVisible (f);
    };
    mixer (beatFader, "Beat playback level (the beat file is not changed).");
    mixer (vocalFader, "Take playback level (after the Vocal Matcher chain).");
    mixer (masterFader, "Master level of the playback and the exported mix.");
    for (auto* b : { &beatMute, &beatSolo, &vocalMute, &vocalSolo })
    {
        b->setClickingTogglesState (true);
        b->onClick = [this] { pushMix(); };
        addAndMakeVisible (b);
    }
    beatMute.setTooltip ("Mute the beat");
    vocalMute.setTooltip ("Mute the take");
    beatSolo.setTooltip ("Solo the beat");
    vocalSolo.setTooltip ("Solo the take");
    beatMute.setAccent (col::warning);
    vocalMute.setAccent (col::warning);

    loadBeat.setTooltip ("Load the instrumental to record over (WAV, AIFF, FLAC, MP3, M4A; up to 10 minutes) or drop it on this panel. "
                         "Its tempo, key and loudness are also used by Auto Mix.");
    loadBeat.onClick = [this] { host.chooseBeatFile(); };
    exportBtn.setTooltip ("Render the active take through the current settings and write two 24-bit WAV files to the session's Exports folder: "
                          "the mix (beat + vocal, with these mixer levels) and the processed vocal alone. The recording itself is not changed.");
    exportBtn.setAccent (col::target);
    exportBtn.onClick = [this] { proc.exportStudio(); refresh(); };
    openFolder.onClick = [this]
    {
        auto f = proc.getSessionFolder();
        if (f == juce::File()) f = VocalMatcherProcessor::defaultSessionsRoot();
        if (f.isDirectory()) f.revealToUser();
        else if (f.getParentDirectory().isDirectory()) f.getParentDirectory().revealToUser();
    };
    newSession.setTooltip ("Start a new session: the next recording goes to a new folder. The current session's files are kept.");
    newSession.onClick = [this] { proc.newSession(); refresh(); };
    autoMix.setTooltip ("The active take is YOUR VOCAL. Opens Auto Mix to mix it against the beat.");
    autoMix.onClick = [this] { host.closeStudio(); host.openAutoMixPanel(); };
    for (juce::Component* c : std::initializer_list<juce::Component*> { &loadBeat, &exportBtn, &openFolder, &newSession, &autoMix }) addAndMakeVisible (c);
    refresh();
}

void StudioPanel::pushMix()
{
    vm::StudioMix m = proc.getStudioMix();
    m.beat.gainDb = beatFader.getDb();
    m.vocal.gainDb = vocalFader.getDb();
    m.masterDb = masterFader.getDb();
    m.beat.mute = beatMute.getToggleState();
    m.beat.solo = beatSolo.getToggleState();
    m.vocal.mute = vocalMute.getToggleState();
    m.vocal.solo = vocalSolo.getToggleState();
    proc.setStudioMix (m);
    repaint();
}

void StudioPanel::refresh()
{
    auto& st = proc.getStudio();
    auto decay = [] (float& v, float db) { v = juce::jmax (db, v - 1.5f); };
    decay (inLvl, st.inPeakDb.load());
    decay (beatLvl, st.beatPeakDb.load());
    decay (vocalLvl, st.vocalPeakDb.load());
    decay (masterLvl, st.masterPeakDb.load());
    beatFader.meterDb = beatLvl;
    vocalFader.meterDb = vocalLvl;
    masterFader.meterDb = masterLvl;
    masterFader.clip = st.masterClip.load();
    masterFader.setTooltip ("Master level of the playback and the exported mix. Drag; double-click: 0 dB."
                            + juce::String (masterFader.clip ? " The output clipped: lower the master or the tracks (click the INPUT meter area to clear the marks)." : ""));

    const auto m = proc.getStudioMix();
    beatFader.setDb (m.beat.gainDb);
    vocalFader.setDb (m.vocal.gainDb);
    masterFader.setDb (m.masterDb);
    beatMute.setToggleState (m.beat.mute, juce::dontSendNotification);
    beatSolo.setToggleState (m.beat.solo, juce::dontSendNotification);
    vocalMute.setToggleState (m.vocal.mute, juce::dontSendNotification);
    vocalSolo.setToggleState (m.vocal.solo, juce::dontSendNotification);
    latency.setValue (proc.latencyOffsetMs / 100.0f + 0.5f);

    const auto mon = proc.getMonitor();
    monOff.setToggleState (mon == vm::Monitor::off, juce::dontSendNotification);
    monDry.setToggleState (mon == vm::Monitor::dry, juce::dontSendNotification);
    monProc.setToggleState (mon == vm::Monitor::processed, juce::dontSendNotification);

    juce::String why;
    const bool canRec = proc.canRecord (&why);
    rec.setButtonText (st.isRecording() ? "Stop Recording" : "Record");
    rec.setEnabled (st.isRecording() || canRec);
    rec.setTooltip (st.isRecording() ? juce::String ("Stop and keep this take")
                                     : canRec ? juce::String ("Record a new take from the playhead while the beat plays. Saved as 24-bit WAV in the session folder.") : why);
    play.setButtonText (st.isPlaying() && ! st.isRecording() ? "Stop" : "Play");
    play.setEnabled (! st.isRecording() && st.contentLength() > 0);
    play.setTooltip ("Play the beat and the active take (the take through the current Vocal Matcher settings). Stop returns to where playback started.");
    toStart.setEnabled (! st.isRecording());
    exportBtn.setEnabled (! st.isRecording() && ! proc.isExporting() && proc.getActiveTake() >= 0);
    exportBtn.setButtonText (proc.isExporting() ? "Exporting..." : "Export Mix + Vocal");
    loadBeat.setEnabled (! st.isRecording() && ! proc.getBeat().analysing);
    loadBeat.setButtonText (proc.getBeat().loaded ? "Change Beat..." : "Load Beat...");
    newSession.setEnabled (! st.isRecording());
    autoMix.setEnabled (! st.isRecording() && proc.getActiveTake() >= 0);

    deviceText = {};
    if (proc.deviceInfo)
    {
        const auto di = proc.deviceInfo();
        if (di.valid)
        {
            const double fs = juce::jmax (1.0, di.sampleRate);
            deviceText << (di.inputName.isNotEmpty() ? di.inputName : juce::String ("no input")) << "  ->  "
                       << (di.outputName.isNotEmpty() ? di.outputName : di.name) << "   " << juce::String (di.sampleRate / 1000.0, 1) << " kHz, "
                       << di.blockSize << " samples (" << juce::String (1000.0 * di.blockSize / fs, 1) << " ms)";
        }
        else deviceText = "No audio device. Open Audio Settings.";
    }
    else deviceText = "Audio device: managed by the host";

    for (juce::Component* c : std::initializer_list<juce::Component*> { &timeline, &takesList }) c->repaint();
    beatFader.repaint();
    vocalFader.repaint();
    masterFader.repaint();
    repaint();
}

void StudioPanel::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    juce::Path p;
    p.addRoundedRectangle (b.reduced (1.0f), 12.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.6f), 30, { 0, -6 }).drawForPath (g, p);
    g.setColour (col::panelHi);
    g.fillPath (p);
    g.setColour (col::borderStrong);
    g.strokePath (p, juce::PathStrokeType (1.0f));

    g.setColour (col::text);
    g.setFont (Fonts::ui (13.0f, Fonts::bold, 0.08f));
    g.drawText ("STUDIO", rowA.withWidth (80).toFloat(), juce::Justification::centredLeft, false);
    g.setColour (col::text3);
    g.setFont (Fonts::ui (11.0f));
    g.drawText (deviceText, rowA.withTrimmedLeft (80).withWidth (420).toFloat(), juce::Justification::centredLeft, true);
    drawMicroLabel (g, "Monitor", juce::Rectangle<float> ((float) monOff.getX() - 62.0f, (float) rowA.getY(), 58.0f, (float) rowA.getHeight()), col::text2,
                    juce::Justification::centredRight);

    // time + input meter + latency
    auto& st = proc.getStudio();
    g.setColour (st.isRecording() ? col::danger : col::text);
    g.setFont (Fonts::mono (17.0f, true));
    g.drawText (timeText (proc.studioPositionSec()), timeArea.withWidth (84).toFloat(), juce::Justification::centredLeft, false);
    g.setColour (col::text3);
    g.setFont (Fonts::mono (11.0f));
    g.drawText ("/ " + timeText (proc.studioLengthSec()), timeArea.withTrimmedLeft (80).toFloat(), juce::Justification::centredLeft, false);

    drawMicroLabel (g, "Input", inMeterArea.withWidth (40).toFloat(), col::text2);
    auto mr = inMeterArea.withTrimmedLeft (44).toFloat().withSizeKeepingCentre ((float) inMeterArea.getWidth() - 44.0f, 8.0f);
    drawMeter (g, mr, inLvl, st.inClip.load());
    g.setColour (st.inClip.load() ? col::danger : col::text3);
    g.setFont (Fonts::mono (10.0f));
    g.drawText (st.inClip.load() ? "CLIP" : dbText (inLvl), inMeterArea.withTrimmedLeft (44).withY (inMeterArea.getBottom() - 2).withHeight (12).toFloat(),
                juce::Justification::centredRight, false);

    const double fs = juce::jmax (1.0, proc.getSampleRateHz());
    drawMicroLabel (g, "Rec offset", latencyArea.withWidth (70).toFloat(), col::text2);
    g.setColour (col::text3);
    g.setFont (Fonts::mono (10.0f));
    g.drawText ("comp. " + juce::String (1000.0 * proc.roundTripSamples() / fs, 1) + " ms", latencyArea.withY (latencyArea.getBottom() - 2).withHeight (12).toFloat(),
                juce::Justification::centredLeft, false);

    // mixer
    drawPanel (g, mixerArea.toFloat(), 8.0f, col::inset, col::borderSubtle, false);
    const juce::String names[] = { "BEAT", "VOCAL", "MASTER" };
    Fader* faders[] = { &beatFader, &vocalFader, &masterFader };
    for (int i = 0; i < 3; ++i)
    {
        auto f = faders[i]->getBounds();
        drawMicroLabel (g, names[i], juce::Rectangle<float> ((float) f.getX() - 10.0f, (float) mixerArea.getY() + 6.0f, (float) f.getWidth() + 20.0f, 14.0f), col::text2,
                        juce::Justification::centred);
        g.setColour (col::text);
        g.setFont (Fonts::mono (11.0f, true));
        g.drawText (dbText (faders[i]->getDb()) + " dB", juce::Rectangle<float> ((float) f.getX() - 10.0f, (float) f.getBottom() + 2.0f, (float) f.getWidth() + 20.0f, 14.0f),
                    juce::Justification::centred, false);
    }
    g.setColour (col::text3);
    g.setFont (Fonts::ui (10.0f));
    g.drawFittedText (proc.recordDropped() ? "Warning: the disk could not keep up and part of a recording was lost." : "Takes are recorded dry (no processing).",
                      actionsArea.withTrimmedTop (actionsArea.getHeight() - 16), juce::Justification::centredLeft, 1);
}

void StudioPanel::resized()
{
    auto b = getLocalBounds().reduced (20, 12);
    rowA = b.removeFromTop (28);
    {
        auto r = rowA;
        close.setBounds (r.removeFromRight (28));
        r.removeFromRight (12);
        monProc.setBounds (r.removeFromRight (86));
        monDry.setBounds (r.removeFromRight (52));
        monOff.setBounds (r.removeFromRight (52));
        r.removeFromRight (74);
        settings.setBounds (r.removeFromRight (118));
    }
    b.removeFromTop (10);
    rowB = b.removeFromTop (32);
    {
        auto r = rowB;
        rec.setBounds (r.removeFromLeft (128));
        r.removeFromLeft (8);
        play.setBounds (r.removeFromLeft (76));
        r.removeFromLeft (8);
        toStart.setBounds (r.removeFromLeft (76));
        r.removeFromLeft (16);
        timeArea = r.removeFromLeft (140);
        r.removeFromLeft (10);
        inMeterArea = r.removeFromLeft (150).withTrimmedBottom (10);
        r.removeFromLeft (16);
        latencyArea = r.withTrimmedBottom (10);
        latency.setBounds (latencyArea.withTrimmedLeft (70).withTrimmedRight (-4));
    }
    b.removeFromTop (12);
    mixerArea = b.removeFromRight (250);
    b.removeFromRight (16);
    timeline.setBounds (b.removeFromTop (150));
    b.removeFromTop (12);
    takesArea = b.removeFromLeft (320);
    takesList.setBounds (takesArea);
    b.removeFromLeft (14);
    actionsArea = b;
    {
        auto r = actionsArea;
        auto row1 = r.removeFromTop (30), row2 = r.withTrimmedTop (8).removeFromTop (30), row3 = r.withTrimmedTop (46).removeFromTop (30);
        const int w = (row1.getWidth() - 8) / 2;
        loadBeat.setBounds (row1.removeFromLeft (w));
        exportBtn.setBounds (row1.withTrimmedLeft (8));
        openFolder.setBounds (row2.removeFromLeft (w));
        newSession.setBounds (row2.withTrimmedLeft (8));
        autoMix.setBounds (row3.removeFromLeft (w));
    }
    {
        auto m = mixerArea.reduced (10, 0).withTrimmedTop (24).withTrimmedBottom (20);
        const int w = m.getWidth() / 3;
        Fader* faders[] = { &beatFader, &vocalFader, &masterFader };
        PillButton* mutes[] = { &beatMute, &vocalMute, nullptr };
        PillButton* solos[] = { &beatSolo, &vocalSolo, nullptr };
        for (int i = 0; i < 3; ++i)
        {
            auto s = m.withX (m.getX() + i * w).withWidth (w).reduced (8, 0);
            auto btns = s.removeFromTop (24);
            if (mutes[i] != nullptr)
            {
                mutes[i]->setBounds (btns.removeFromLeft (btns.getWidth() / 2).reduced (2, 0));
                solos[i]->setBounds (btns.reduced (2, 0));
            }
            s.removeFromTop (6);
            faders[i]->setBounds (s.withSizeKeepingCentre (40, s.getHeight()));
        }
    }
}

void StudioPanel::mouseDown (const juce::MouseEvent& e)
{
    if (inMeterArea.contains (e.getPosition())) { proc.getStudio().clearClip(); repaint(); }
}

bool StudioPanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg;caf")) return true;
    return false;
}

void StudioPanel::filesDropped (const juce::StringArray& files, int, int)
{
    if (proc.getStudio().isRecording()) return;
    for (auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg;caf")) { proc.loadBeatFile (juce::File (f)); break; }
}
} // namespace vmui
