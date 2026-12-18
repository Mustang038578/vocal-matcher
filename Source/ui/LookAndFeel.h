// Visual theme: colours, fonts and drawing helpers taken from the prototype (prototype/styles.css).
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace vmui
{
/** Text from the generated tables is UTF-8 (a plain const char* -> juce::String conversion assumes ASCII). */
inline juce::String utf8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s != nullptr ? s : "")); }

namespace col
{
inline const juce::Colour bgVoid { 0xff0a0b0d }, charcoal { 0xff121417 }, panel { 0xff181b20 }, panelHi { 0xff1e2229 },
    inset { 0xff0e1013 }, borderSubtle { 0xff23272e }, borderStrong { 0xff2e343d },
    accent { 0xff2e8bff }, accent400 { 0xff5aa3ff }, accent600 { 0xff1c6fe0 },
    text { 0xfff2f4f7 }, text2 { 0xff9aa3af }, text3 { 0xff5c6572 },
    ref { 0xff2e8bff }, target { 0xff7c5cff }, success { 0xff34d399 }, warning { 0xfffbbf24 }, danger { 0xfff87171 },
    autotune { 0xff22d3ee }, shifter { 0xfff472b6 }, space { 0xffa78bfa }, knobBody { 0xff2a2f37 };
}

/** Embedded fonts (Inter + JetBrains Mono, SIL OFL). */
struct Fonts
{
    enum Weight { regular, semibold, bold };
    static juce::Font ui (float height, Weight w = regular, float kerning = 0.0f);
    static juce::Font mono (float height, bool medium = false);
    static juce::Font micro (float height = 10.5f) { return ui (height, semibold, 0.09f); }
};

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                            const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
    juce::Font getPopupMenuFont() override;
    int getPopupMenuBorderSize() override { return 6; }
    void drawTooltip (juce::Graphics&, const juce::String& text, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool down) override;
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawAlertBox (juce::Graphics&, juce::AlertWindow&, const juce::Rectangle<int>& textArea, juce::TextLayout&) override;
    juce::Font getAlertWindowTitleFont() override { return Fonts::ui (15.0f, Fonts::bold); }
    juce::Font getAlertWindowMessageFont() override { return Fonts::ui (13.0f); }
    juce::Font getAlertWindowFont() override { return Fonts::ui (13.0f); }
};

// drawing helpers
void drawPanel (juce::Graphics&, juce::Rectangle<float> r, float radius, juce::Colour fill, juce::Colour border, bool shadow = true);
void drawMicroLabel (juce::Graphics&, const juce::String& text, juce::Rectangle<float> r, juce::Colour c,
                     juce::Justification j = juce::Justification::centredLeft, float size = 10.5f);
/** Rotary knob in the prototype style. norm = 0..1; bipolar draws the arc from the centre. */
void drawKnob (juce::Graphics&, juce::Rectangle<float> r, float norm, juce::Colour accent, bool bipolar, bool active, bool hot);
} // namespace vmui
