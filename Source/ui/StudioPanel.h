// STUDIO panel (standalone app only): device, monitoring, transport, timeline with the beat and the
// active take, takes list, mixer (beat / vocal / master) and export.
#pragma once
#include "Panels.h"

namespace vmui
{
/** Vertical fader in dB (-60 .. +12, 0 dB marked). Double-click: 0 dB. */
class Fader : public juce::Component, public juce::SettableTooltipClient
{
public:
    void setDb (float d) { if (! dragging) { db = juce::jlimit (-60.0f, 12.0f, d); repaint(); } }
    float getDb() const { return db; }
    std::function<void (float)> onChange;
    float meterDb = -100;   // drawn beside the fader
    bool clip = false;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { dragging = true; setFromY (e.position.y); }
    void mouseDrag (const juce::MouseEvent& e) override { setFromY (e.position.y); }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
    void mouseDoubleClick (const juce::MouseEvent&) override { db = 0; if (onChange) onChange (db); repaint(); }

private:
    juce::Rectangle<float> track() const;
    float yOf (float d) const;
    void setFromY (float y);
    float db = 0;
    bool dragging = false;
};

/** Beat and take waveforms on one timeline, playhead, click to move the playhead. */
class Timeline : public juce::Component
{
public:
    explicit Timeline (VocalMatcherProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent& e) override { mouseDown (e); }
    double viewSeconds() const;

private:
    juce::Rectangle<float> lanes() const { return getLocalBounds().toFloat().withTrimmedLeft (64.0f).withTrimmedTop (16.0f); }
    VocalMatcherProcessor& proc;
};

/** Takes of the session; click to use one, x to remove it from the session (the file is kept). */
class TakesList : public juce::Component
{
public:
    explicit TakesList (VocalMatcherProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { hover = rowAt (e.position.y); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override;

private:
    int rowAt (float y) const;
    static constexpr int rowH = 22;
    int firstRow = 0, hover = -1;
    VocalMatcherProcessor& proc;
};

class StudioPanel : public juce::Component, public Refreshable, public juce::FileDragAndDropTarget
{
public:
    StudioPanel (VocalMatcherProcessor&, EditorHost&);
    void refresh() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    void mouseDown (const juce::MouseEvent&) override;   // click a meter: clear its clip mark

private:
    void pushMix();
    VocalMatcherProcessor& proc;
    EditorHost& host;
    IconButton close { "close", Icon::close, "Close the studio (playback keeps running)" };
    PillButton settings { "Audio Settings", PillButton::Kind::ghost };
    PillButton monOff { "Off", PillButton::Kind::segment }, monDry { "Dry", PillButton::Kind::segment }, monProc { "Processed", PillButton::Kind::segment };
    PillButton rec { "Record", PillButton::Kind::primary }, play { "Play", PillButton::Kind::ghost }, toStart { "To Start", PillButton::Kind::ghost };
    ValueSlider latency { "-50 ms", "+50 ms" };
    Timeline timeline;
    TakesList takesList;
    Fader beatFader, vocalFader, masterFader;
    PillButton beatMute { "M", PillButton::Kind::segment }, beatSolo { "S", PillButton::Kind::segment },
               vocalMute { "M", PillButton::Kind::segment }, vocalSolo { "S", PillButton::Kind::segment };
    PillButton loadBeat { "Load Beat...", PillButton::Kind::ghost }, exportBtn { "Export Mix + Vocal", PillButton::Kind::primary },
               openFolder { "Show Session Folder", PillButton::Kind::ghost }, newSession { "New Session", PillButton::Kind::ghost },
               autoMix { "Auto Mix this Take...", PillButton::Kind::ghost };
    juce::Rectangle<int> rowA, rowB, mixerArea, takesArea, actionsArea, timeArea, inMeterArea, latencyArea;
    float inLvl = -100, beatLvl = -100, vocalLvl = -100, masterLvl = -100;
    juce::String deviceText;
};
} // namespace vmui
