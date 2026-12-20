// The editor's sections, laid out like the prototype (prototype/index.html + styles.css).
#pragma once
#include "Widgets.h"

namespace vmui
{
/** Things panels ask the editor to do. */
class EditorHost
{
public:
    virtual ~EditorHost() = default;
    virtual void openDrawer (int moduleSpec) = 0;
    virtual void closeDrawer() = 0;
    virtual int openDrawerIndex() const = 0;
    virtual void chooseSourceFile (VocalMatcherProcessor::Source) = 0;
    virtual void showPresetMenu (juce::Component& target) = 0;
    virtual void showSettingsMenu (juce::Component& target) = 0;
    virtual void showInfo() = 0;
    virtual void setPage (int page) = 0;
    virtual void openAutoMixPanel() = 0;
    virtual void closeAutoMixPanel() = 0;
    virtual bool isAutoMixPanelOpen() const = 0;
    virtual void chooseBeatFile() = 0;
    virtual void openStudio() = 0;
    virtual void closeStudio() = 0;
    virtual bool isStudioOpen() const = 0;
    virtual void showReferencePresetNotes() = 0;   // notes of the last preset made from a reference alone, with Save As
};

//==============================================================================
enum class VizKind { eqCurve, compGr, deess, satCurve, pitchTrace, shifter, doubler, chorus, delayTaps, reverb, width, output };

struct ModuleSpec
{
    const char* key;          // spec key ("eq", "width", ...)
    const char* module;       // parameter module ("eq", "global", ...)
    const char* title;
    juce::Colour accent;
    int onParam;              // -1 = no on/off switch
    int cardParam;
    std::vector<int> drawerKnobs;
    VizKind viz;
    int page;                 // 0 VOICE, 1 SPACE
};
const std::vector<ModuleSpec>& moduleSpecs();

class ModuleViz : public juce::Component
{
public:
    ModuleViz (VocalMatcherProcessor&, VizKind, juce::Colour accent);
    void tick();                // 30 Hz
    void paint (juce::Graphics&) override;
    void setActive (bool a) { if (a != active) { active = a; repaint(); } }

private:
    void paintEq (juce::Graphics&, juce::Rectangle<float>);
    VocalMatcherProcessor& proc;
    VizKind kind;
    juce::Colour accent;
    bool active = true;
    vm::ParamSet lastParams {};
    bool first = true;
    std::vector<double> eqDb;
    std::array<float, 96> detHist {}, tgtHist {};
    int histPos = 0;
    float grSmooth = 0, grPeak = 0, levelSmooth = -100;
};

//==============================================================================
class ModuleCard : public juce::Component, public Refreshable
{
public:
    ModuleCard (VocalMatcherProcessor&, EditorHost&, int specIndex);
    void refresh() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    int getSpecIndex() const { return specIndex; }

private:
    bool isOn() const;
    VocalMatcherProcessor& proc;
    EditorHost& host;
    int specIndex;
    const ModuleSpec& spec;
    std::unique_ptr<ToggleSwitch> onSwitch, bitSwitch;
    std::unique_ptr<ChoiceBox> keyBox, scaleBox, divisionBox;
    Knob knob;
    ModuleViz viz;
    IconButton expand { "expand", Icon::chevronDown, "More settings" };
    bool lastOn = true, lastLocked = false, lastExpanded = false;
};

//==============================================================================
class Drawer : public juce::Component, public Refreshable
{
public:
    Drawer (VocalMatcherProcessor&, EditorHost&, int specIndex);
    void refresh() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    int getSpecIndex() const { return specIndex; }
    /** 240 px, or 332 px for modules with two knob rows (EQ). */
    int preferredHeight() const;

private:
    VocalMatcherProcessor& proc;
    EditorHost& host;
    int specIndex;
    const ModuleSpec& spec;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<ToggleSwitch> toggles;
    juce::OwnedArray<ChoiceBox> choices;
    juce::StringArray choiceLabels;
    std::unique_ptr<NoteGrid> notes;
    IconButton lock { "lock", Icon::unlock, "Lock this module: presets and Match will not change it (your own edits still do)" };
    IconButton copy { "copy", Icon::copy, "Copy this module's settings" };
    IconButton paste { "paste", Icon::paste, "Paste copied settings into this module" };
    IconButton reset { "reset", Icon::reset, "Reset this module to the loaded preset" };
    IconButton close { "close", Icon::close, "Close (Esc)" };
    juce::String infoLine;
};

//==============================================================================
class AnalysisCard : public juce::Component, public juce::FileDragAndDropTarget, public Refreshable
{
public:
    AnalysisCard (VocalMatcherProcessor&, EditorHost&, VocalMatcherProcessor::Source);
    void refresh() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped (const juce::StringArray&, int, int) override;

private:
    VocalMatcherProcessor& proc;
    EditorHost& host;
    VocalMatcherProcessor::Source source;
    PillButton load { "Load" }, learn { "Learn" };
    IconButton clear { "clear", Icon::close, "Remove this vocal" };
    bool dragOver = false;
    juce::String lastSig;
    juce::Rectangle<float> well;
};

//==============================================================================
class Header : public juce::Component, public Refreshable
{
public:
    Header (VocalMatcherProcessor&, EditorHost&);
    void refresh() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    VocalMatcherProcessor& proc;
    EditorHost& host;
    IconButton undo { "undo", Icon::undo, "Undo (Cmd/Ctrl+Z)" }, redo { "redo", Icon::redo, "Redo (Cmd/Ctrl+Shift+Z)" };
    IconButton prev { "prev", Icon::left, "Previous preset" }, next { "next", Icon::right, "Next preset" };
    juce::TextButton presetPill;
    IconButton fav { "fav", Icon::star, "Add the preset to favourites" };
    PillButton varBtn[3] { PillButton ("Natural", PillButton::Kind::segment), PillButton ("Medium", PillButton::Kind::segment), PillButton ("Aggressive", PillButton::Kind::segment) };
    IconButton bypass { "bypass", Icon::power, "Bypass the whole plug-in (latency stays the same)" };
    IconButton gear { "gear", Icon::gear, "Presets, A/B slots, locks, window size" };
    IconButton info { "info", Icon::info, "Preset notes and About" };
    juce::String lastSig;
    juce::Rectangle<float> variantArea;
};

//==============================================================================
class MatchButton : public juce::Button
{
public:
    MatchButton (VocalMatcherProcessor& p, bool autoMixButton = false)
        : juce::Button (autoMixButton ? "Auto Mix" : "Match"), proc (p), isAutoMix (autoMixButton) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics&, bool over, bool down) override;

private:
    VocalMatcherProcessor& proc;
    bool isAutoMix;
};

class MatchBar : public juce::Component, public Refreshable
{
public:
    MatchBar (VocalMatcherProcessor&, EditorHost&);
    void refresh() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void mouseDown (const juce::MouseEvent&) override;
    void slotMenu (int slot);
    bool popupClick = false;
    VocalMatcherProcessor& proc;
    EditorHost& host;
    MatchButton match, autoMix;
    IconButton autoMixOptions { "automixoptions", Icon::chevronDown, "Auto Mix options: style, character, effects and the list of decisions" };
    HSlider intensity;
    PillButton slots[4] { PillButton ("A", PillButton::Kind::slot), PillButton ("B", PillButton::Kind::slot), PillButton ("C", PillButton::Kind::slot), PillButton ("D", PillButton::Kind::slot) };
    juce::String lastSig;
    juce::Rectangle<float> qualityArea, slotArea;
};

//==============================================================================
/** 0..1 slider with text at both ends (Auto Mix Character / Effects). Not a host parameter. */
class ValueSlider : public juce::Component, public juce::SettableTooltipClient
{
public:
    ValueSlider (juce::String leftText, juce::String rightText) : left (std::move (leftText)), right (std::move (rightText))
    {
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    }
    void setValue (float v) { value = juce::jlimit (0.0f, 1.0f, v); repaint(); }
    float getValue() const { return value; }
    std::function<void (float)> onChange;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { setFromX (e.position.x); }
    void mouseDrag (const juce::MouseEvent& e) override { setFromX (e.position.x); }
    void mouseDoubleClick (const juce::MouseEvent&) override { setValue (0.5f); if (onChange) onChange (value); }

private:
    juce::Rectangle<float> track() const;
    void setFromX (float x);
    juce::String left, right;
    float value = 0.5f;
};

/** Auto Mix settings, actions and the explanation of every decision. Opens where the drawers open. */
class AutoMixPanel : public juce::Component, public Refreshable, public juce::FileDragAndDropTarget
{
public:
    AutoMixPanel (VocalMatcherProcessor&, EditorHost&);
    void refresh() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    // drop a beat anywhere on the panel
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped (const juce::StringArray&, int, int) override;

private:
    VocalMatcherProcessor& proc;
    EditorHost& host;
    juce::OwnedArray<PillButton> styles;
    ValueSlider character { "Natural", "Aggressive" }, effects { "Dry", "Wet" };
    PillButton run { "Run Auto Mix", PillButton::Kind::primary }, compare { "Before", PillButton::Kind::ghost }, undo { "Undo Auto Mix", PillButton::Kind::ghost };
    IconButton close { "close", Icon::close, "Close" };
    juce::TextEditor notes;
    juce::String lastSig;
    juce::Rectangle<int> styleRow, charRow, fxRow;
    // beat
    PillButton loadBeat { "Load Beat...", PillButton::Kind::ghost }, tempoSwap { "x2", PillButton::Kind::ghost };
    IconButton clearBeat { "clearbeat", Icon::close, "Remove the beat (Auto Mix then targets -18 LUFS on its own)" };
    ValueSlider balance { "-6 dB", "+6 dB" };
    juce::Rectangle<int> beatRow, beatText, balanceRow;
    bool dragOver = false;
};

//==============================================================================
class PageTabs : public juce::Component, public Refreshable
{
public:
    PageTabs (VocalMatcherProcessor&, EditorHost&);
    void refresh() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    VocalMatcherProcessor& proc;
    EditorHost& host;
    PillButton voice { "VOICE", PillButton::Kind::segment }, space { "SPACE", PillButton::Kind::segment }, studio { "STUDIO", PillButton::Kind::segment };
};

class Footer : public juce::Component, public Refreshable
{
public:
    explicit Footer (VocalMatcherProcessor&);
    void refresh() override;
    void paint (juce::Graphics&) override;

private:
    VocalMatcherProcessor& proc;
    juce::String lastStatus;
    float inLvl = -100, outLvl = -100, lim = 0;
};

//==============================================================================
/** Dimmed overlay with a read-only text panel (preset notes / about). */
class InfoOverlay : public juce::Component
{
public:
    InfoOverlay();
    void setContent (const juce::String& title, const std::vector<std::pair<juce::String, juce::String>>& sections);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void()> onClose;

private:
    juce::String title;
    juce::TextEditor text;
    IconButton close { "close", Icon::close, "Close (Esc)" };
    juce::Rectangle<int> panelBounds() const;
};
} // namespace vmui
