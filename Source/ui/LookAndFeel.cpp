#include "LookAndFeel.h"
#include "BinaryData.h"

namespace vmui
{
namespace
{
juce::Typeface::Ptr load (const char* data, int size) { return juce::Typeface::createSystemTypefaceFor (data, (size_t) size); }

struct FontCache
{
    juce::Typeface::Ptr regular = load (BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);
    juce::Typeface::Ptr semibold = load (BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize);
    juce::Typeface::Ptr bold = load (BinaryData::InterBold_ttf, BinaryData::InterBold_ttfSize);
    juce::Typeface::Ptr mono = load (BinaryData::JetBrainsMonoRegular_ttf, BinaryData::JetBrainsMonoRegular_ttfSize);
    juce::Typeface::Ptr monoMedium = load (BinaryData::JetBrainsMonoMedium_ttf, BinaryData::JetBrainsMonoMedium_ttfSize);
};

FontCache& fonts()
{
    static FontCache f;
    return f;
}
} // namespace

juce::Font Fonts::ui (float height, Weight w, float kerning)
{
    auto& f = fonts();
    auto tf = w == bold ? f.bold : w == semibold ? f.semibold : f.regular;
    return juce::Font (juce::FontOptions (tf).withHeight (height).withKerningFactor (kerning));
}

juce::Font Fonts::mono (float height, bool medium)
{
    auto& f = fonts();
    return juce::Font (juce::FontOptions (medium ? f.monoMedium : f.mono).withHeight (height));
}

//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColourScheme ({ col::panel, col::charcoal, col::panelHi, col::borderStrong, col::text, col::accent, col::text, col::panelHi, col::text });
    setColour (juce::ComboBox::backgroundColourId, col::inset);
    setColour (juce::ComboBox::outlineColourId, col::borderStrong);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::arrowColourId, col::text2);
    setColour (juce::PopupMenu::backgroundColourId, col::panelHi);
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, col::text);
    setColour (juce::PopupMenu::headerTextColourId, col::text3);
    setColour (juce::TooltipWindow::backgroundColourId, col::panelHi);
    setColour (juce::TooltipWindow::textColourId, col::text);
    setColour (juce::TooltipWindow::outlineColourId, col::borderStrong);
    setColour (juce::TextButton::buttonColourId, col::panelHi);
    setColour (juce::TextButton::buttonOnColourId, col::accent);
    setColour (juce::TextButton::textColourOffId, col::text);
    setColour (juce::TextButton::textColourOnId, col::text);
    setColour (juce::TextEditor::backgroundColourId, col::inset);
    setColour (juce::TextEditor::textColourId, col::text);
    setColour (juce::TextEditor::outlineColourId, col::borderStrong);
    setColour (juce::TextEditor::focusedOutlineColourId, col::accent);
    setColour (juce::TextEditor::highlightColourId, col::accent.withAlpha (0.35f));
    setColour (juce::CaretComponent::caretColourId, col::accent400);
    setColour (juce::Label::textColourId, col::text);
    setColour (juce::AlertWindow::backgroundColourId, col::panelHi);
    setColour (juce::AlertWindow::textColourId, col::text);
    setColour (juce::AlertWindow::outlineColourId, col::borderStrong);
    setColour (juce::ListBox::backgroundColourId, col::inset);
    setColour (juce::ScrollBar::thumbColourId, col::borderStrong);
    setColour (juce::ResizableWindow::backgroundColourId, col::charcoal);
    setColour (juce::DocumentWindow::textColourId, col::text);
    setColour (juce::FileChooserDialogBox::titleTextColourId, col::text);
    setColour (juce::DirectoryContentsDisplayComponent::highlightColourId, col::accent.withAlpha (0.3f));
    setColour (juce::DirectoryContentsDisplayComponent::textColourId, col::text);
    setDefaultSansSerifTypeface (fonts().regular);
}

juce::Typeface::Ptr LookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
        return f.isBold() ? fonts().bold : fonts().regular;
    if (f.getTypefaceName() == juce::Font::getDefaultMonospacedFontName()) return fonts().mono;
    return LookAndFeel_V4::getTypefaceForFont (f);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    const bool over = box.isMouseOver (true) && box.isEnabled();
    g.setColour (col::inset);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.hasKeyboardFocus (true) ? col::accent : over ? col::borderStrong.brighter (0.3f) : col::borderStrong);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
    juce::Path chev;
    const float cx = (float) w - 11.0f, cy = (float) h * 0.5f;
    chev.startNewSubPath (cx - 3.5f, cy - 1.5f);
    chev.lineTo (cx, cy + 2.0f);
    chev.lineTo (cx + 3.5f, cy - 1.5f);
    g.setColour (box.isEnabled() ? col::text2 : col::text3);
    g.strokePath (chev, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox& b) { return Fonts::ui (juce::jmin (13.0f, (float) b.getHeight() * 0.5f), Fonts::semibold); }

void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (4, 1, box.getWidth() - 20, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (col::panelHi);
    g.setColour (col::borderStrong);
    g.drawRect (0, 0, w, h);
}

void LookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                                     bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText,
                                     const juce::Drawable*, const juce::Colour* textColour)
{
    if (isSeparator)
    {
        g.setColour (col::borderStrong);
        g.fillRect (area.reduced (8, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }
    auto r = area.reduced (4, 1).toFloat();
    if (isHighlighted && isActive)
    {
        g.setColour (col::accent.withAlpha (0.2f));
        g.fillRoundedRectangle (r, 5.0f);
    }
    auto c = textColour != nullptr ? *textColour : col::text;
    if (! isActive) c = col::text3;
    if (isTicked)
    {
        g.setColour (col::accent400);
        g.fillEllipse (r.getX() + 7.0f, r.getCentreY() - 3.0f, 6.0f, 6.0f);
    }
    g.setColour (c);
    g.setFont (getPopupMenuFont());
    auto tr = r.withTrimmedLeft (20.0f).withTrimmedRight (hasSubMenu ? 18.0f : 8.0f);
    g.drawFittedText (text, tr.toNearestInt(), juce::Justification::centredLeft, 1);
    if (shortcutKeyText.isNotEmpty())
    {
        g.setColour (col::text3);
        g.setFont (Fonts::mono (11.0f));
        g.drawText (shortcutKeyText, tr, juce::Justification::centredRight);
    }
    if (hasSubMenu)
    {
        juce::Path p;
        const float x = r.getRight() - 10.0f, y = r.getCentreY();
        p.startNewSubPath (x - 2.0f, y - 3.5f);
        p.lineTo (x + 1.5f, y);
        p.lineTo (x - 2.0f, y + 3.5f);
        g.setColour (col::text2);
        g.strokePath (p, juce::PathStrokeType (1.3f));
    }
}

void LookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& text)
{
    drawMicroLabel (g, text.toUpperCase(), area.toFloat().withTrimmedLeft (12.0f), col::text3, juce::Justification::bottomLeft, 10.0f);
}

juce::Font LookAndFeel::getPopupMenuFont() { return Fonts::ui (13.0f); }

void LookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h);
    g.setColour (col::panelHi);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (col::borderStrong);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    juce::AttributedString s;
    s.setJustification (juce::Justification::centredLeft);
    s.append (text, Fonts::ui (12.5f), col::text);
    juce::TextLayout tl;
    tl.createLayoutWithBalancedLineLengths (s, (float) w - 20.0f);
    tl.draw (g, r.reduced (10.0f, 7.0f));
}

juce::Rectangle<int> LookAndFeel::getTooltipBounds (const juce::String& tipText, juce::Point<int> pos, juce::Rectangle<int> parent)
{
    juce::AttributedString s;
    s.append (tipText, Fonts::ui (12.5f), col::text);
    juce::TextLayout tl;
    tl.createLayoutWithBalancedLineLengths (s, 320.0f);
    const int w = (int) std::ceil (tl.getWidth() + 22.0f), h = (int) std::ceil (tl.getHeight() + 16.0f);
    return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 12,
                                 pos.y > parent.getCentreY() ? pos.y - (h + 6) : pos.y + 18, w, h)
        .constrainedWithin (parent);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    auto fill = on ? col::accent.withAlpha (0.22f) : col::panelHi;
    if (over) fill = fill.brighter (0.08f);
    if (down) fill = fill.brighter (0.15f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (on ? col::accent.withAlpha (0.7f) : col::borderStrong);
    g.drawRoundedRectangle (r, 7.0f, 1.0f);
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int h) { return Fonts::ui (juce::jmin (13.0f, (float) h * 0.48f), Fonts::semibold); }

void LookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool)
{
    auto r = vertical ? juce::Rectangle<int> (x + w / 2 - 2, thumbStart, 4, thumbSize) : juce::Rectangle<int> (thumbStart, y + h / 2 - 2, thumbSize, 4);
    g.setColour (over ? col::text3 : col::borderStrong);
    g.fillRoundedRectangle (r.toFloat(), 2.0f);
}

void LookAndFeel::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    g.setColour (col::inset);
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 6.0f);
}

void LookAndFeel::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& e)
{
    g.setColour (e.hasKeyboardFocus (true) ? col::accent : col::borderStrong);
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f, 6.0f, 1.0f);
}

void LookAndFeel::drawAlertBox (juce::Graphics& g, juce::AlertWindow& a, const juce::Rectangle<int>& textArea, juce::TextLayout& tl)
{
    auto r = a.getLocalBounds().toFloat();
    g.setColour (col::panelHi);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (col::borderStrong);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    tl.draw (g, textArea.toFloat());
}

//==============================================================================
void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour fill, juce::Colour border, bool shadow)
{
    if (shadow)
    {
        juce::Path p;
        p.addRoundedRectangle (r, radius);
        juce::DropShadow (juce::Colours::black.withAlpha (0.35f), 14, { 0, 4 }).drawForPath (g, p);
    }
    g.setGradientFill (juce::ColourGradient (fill.brighter (0.04f), r.getX(), r.getY(), fill, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, radius);
    g.setColour (border);
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    // top highlight like the CSS inset shadow
    g.setColour (juce::Colours::white.withAlpha (0.025f));
    g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + radius, r.getRight() - radius);
}

void drawMicroLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Colour c, juce::Justification j, float size)
{
    g.setColour (c);
    g.setFont (Fonts::micro (size));
    g.drawText (text.toUpperCase(), r, j, false);
}

void drawKnob (juce::Graphics& g, juce::Rectangle<float> r, float norm, juce::Colour accent, bool bipolar, bool active, bool hot)
{
    norm = juce::jlimit (0.0f, 1.0f, norm);
    const float size = juce::jmin (r.getWidth(), r.getHeight());
    const auto c = r.getCentre();
    const float radius = size * 0.5f - 2.0f;
    const float a0 = juce::MathConstants<float>::pi * 1.25f, sweep = juce::MathConstants<float>::pi * 1.5f;
    const float thickness = juce::jmax (2.5f, size * 0.065f);

    juce::Path track;
    track.addCentredArc (c.x, c.y, radius, radius, 0.0f, -sweep * 0.5f, sweep * 0.5f, true);
    g.setColour (col::borderStrong);
    g.strokePath (track, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float from = bipolar ? 0.0f : -sweep * 0.5f;
    const float to = -sweep * 0.5f + sweep * norm;
    if (std::abs (to - from) > 0.001f)
    {
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, radius, radius, 0.0f, juce::jmin (from, to), juce::jmax (from, to), true);
        const auto ac = active ? (hot ? accent.brighter (0.25f) : accent) : col::text3;
        if (active && hot)
        {
            g.setColour (ac.withAlpha (0.25f));
            g.strokePath (arc, juce::PathStrokeType (thickness * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (ac);
        g.strokePath (arc, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    juce::ignoreUnused (a0);

    // body
    const float br = radius * 0.62f;
    juce::Path body;
    body.addEllipse (c.x - br, c.y - br, br * 2, br * 2);
    juce::DropShadow (juce::Colours::black.withAlpha (0.6f), (int) (size * 0.12f), { 0, (int) (size * 0.05f) }).drawForPath (g, body);
    auto bodyCol = hot ? col::knobBody.brighter (0.2f) : col::knobBody;
    g.setGradientFill (juce::ColourGradient (bodyCol.brighter (0.25f), c.x - br * 0.4f, c.y - br, bodyCol.darker (0.45f), c.x + br * 0.4f, c.y + br, false));
    g.fillPath (body);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawEllipse (c.x - br + 0.5f, c.y - br + 0.5f, br * 2 - 1, br * 2 - 1, 1.0f);
    // pointer
    const float ang = -sweep * 0.5f + sweep * norm;
    const juce::Point<float> p1 (c.x + std::sin (ang) * br * 0.35f, c.y - std::cos (ang) * br * 0.35f);
    const juce::Point<float> p2 (c.x + std::sin (ang) * br * 0.82f, c.y - std::cos (ang) * br * 0.82f);
    g.setColour (active ? col::text : col::text2);
    g.drawLine ({ p1, p2 }, juce::jmax (1.8f, size * 0.045f));
}
} // namespace vmui
