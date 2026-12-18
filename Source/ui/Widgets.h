// Parameter-bound controls. Each widget reads its parameter in refresh() (called by the editor's
// 30 Hz timer) and writes through the processor so every user edit is one undo step and one host
// automation gesture.
#pragma once
#include "LookAndFeel.h"
#include "../PluginProcessor.h"
#include <functional>

namespace vmui
{
class Refreshable
{
public:
    virtual ~Refreshable() = default;
    virtual void refresh() = 0;
};

//==============================================================================
class Knob : public juce::Component, public juce::SettableTooltipClient, public Refreshable, private juce::Timer
{
public:
    enum class Style { card, drawer };
    Knob (VocalMatcherProcessor&, int paramIndex, juce::Colour accent, Style style = Style::drawer);
    ~Knob() override;

    void refresh() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    bool keyPressed (const juce::KeyPress&) override;
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    void setAccent (juce::Colour c) { accent = c; repaint(); }
    void setActive (bool a) { if (active != a) { active = a; repaint(); } }
    void setLabel (const juce::String& l) { label = l; repaint(); }
    int getParamIndex() const { return index; }
    std::function<void()> onUserChange;   // after each user edit (used by the intensity re-blend)

    void setNormalised (float norm);      // host-notified, inside the current gesture
    float getNormalised() const;

private:
    void timerCallback() override;
    void nudge (float deltaNorm);
    void resetToDefault();
    void typeValue();
    juce::Rectangle<float> knobArea() const;

    VocalMatcherProcessor& proc;
    int index;
    juce::Colour accent;
    Style style;
    juce::String label;
    bool active = true, dragging = false, wheelOpen = false;
    float lastValue = std::numeric_limits<float>::quiet_NaN();
    bool lastLocked = false;
    float dragStartNorm = 0;   // continuous position during a drag (the parameter may snap)
    juce::Point<float> lastDragPos;
};

//==============================================================================
class ToggleSwitch : public juce::Component, public juce::SettableTooltipClient, public Refreshable
{
public:
    ToggleSwitch (VocalMatcherProcessor&, int paramIndex, juce::Colour accent, const juce::String& text = {});
    void refresh() override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    bool isOn() const { return proc.get (index) > 0.5f; }
    void toggle();
    bool switchFirst = false;         // drawer style: switch, then label
    int preferredWidth() const;

private:
    VocalMatcherProcessor& proc;
    int index;
    juce::Colour accent;
    juce::String text;
    bool last = false;
};

//==============================================================================
class ChoiceBox : public juce::ComboBox, public Refreshable
{
public:
    ChoiceBox (VocalMatcherProcessor&, int paramIndex);
    void refresh() override;

private:
    VocalMatcherProcessor& proc;
    int index;
    bool syncing = false;
};

//==============================================================================
/** 12 note buttons editing autotune.customScale (relative to the key). */
class NoteGrid : public juce::Component, public juce::SettableTooltipClient, public Refreshable
{
public:
    explicit NoteGrid (VocalMatcherProcessor&);
    void refresh() override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> cell (int n) const;
    VocalMatcherProcessor& proc;
    int lastKey = -1, lastScale = -1, lastMask = -1;
};

//==============================================================================
/** Horizontal slider in the prototype's Match Intensity style. */
class HSlider : public juce::Component, public juce::SettableTooltipClient, public Refreshable
{
public:
    HSlider (VocalMatcherProcessor&, int paramIndex);
    void refresh() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    std::function<void()> onUserChange;

private:
    void setFromX (float x);
    juce::Rectangle<float> track() const;
    VocalMatcherProcessor& proc;
    int index;
    float last = -1;
    bool dragging = false;
};

//==============================================================================
enum class Icon { undo, redo, gear, info, power, left, right, close, lock, unlock, copy, paste, reset, star, starFilled, folder, mic, stop, chevronDown, chevronUp, save };
void drawIcon (juce::Graphics&, Icon, juce::Rectangle<float> r, juce::Colour c);

class IconButton : public juce::Button
{
public:
    IconButton (const juce::String& name, Icon icon, const juce::String& tooltip);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void setIcon (Icon i) { icon = i; repaint(); }
    void setHighlight (juce::Colour c) { highlight = c; repaint(); }
    bool framed = true;

private:
    Icon icon;
    juce::Colour highlight = col::accent;
};

/** Small text button (Load, Learn, segment items, A/B/C/D pills). */
class PillButton : public juce::Button
{
public:
    enum class Kind { ghost, segment, slot, primary };
    PillButton (const juce::String& text, Kind kind = Kind::ghost);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void setAccent (juce::Colour c) { accent = c; repaint(); }
    bool dotMarker = false;     // little dot (slot holds settings)

private:
    Kind kind;
    juce::Colour accent = col::accent;
};
} // namespace vmui
