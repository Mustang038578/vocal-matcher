#include "Widgets.h"
#include "../dsp/Engine.h"

namespace vmui
{
using namespace vm;

namespace
{
bool isBipolar (int i) { return kParams[i].min < 0 && kParams[i].max > 0; }

/** "−6.3 dB" -> { "−6.3", "dB" } (number part, unit part). */
std::pair<juce::String, juce::String> splitValue (const juce::String& s)
{
    int k = 0;
    while (k < s.length() && (juce::CharacterFunctions::isDigit (s[k]) || s[k] == '.' || s[k] == '-' || s[k] == '+' || s[k] == ',')) ++k;
    if (k == 0) return { s, {} };
    return { s.substring (0, k), s.substring (k).trim() };
}

juce::String valueText (int i, float v) { return juce::String (formatValue (i, v)); }

class RangedValue : public juce::AccessibilityRangedNumericValueInterface
{
public:
    RangedValue (VocalMatcherProcessor& p, int i) : proc (p), index (i) {}
    bool isReadOnly() const override { return false; }
    double getCurrentValue() const override { return proc.get (index); }
    void setValue (double v) override { proc.beginEdit (kParams[index].label); proc.setOne (index, sanitize (index, v)); proc.endEdit(); }
    AccessibleValueRange getRange() const override
    {
        const double step = kParams[index].type == PType::Float ? (kParams[index].max - kParams[index].min) / 100.0 : 1.0;
        return { { kParams[index].min, kParams[index].max }, step };
    }

private:
    VocalMatcherProcessor& proc;
    int index;
};
} // namespace

//==============================================================================
Knob::Knob (VocalMatcherProcessor& p, int i, juce::Colour a, Style s) : proc (p), index (i), accent (a), style (s), label (kParams[i].label)
{
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    juce::String tip = utf8 (kParams[i].help);
    tip << (tip.isNotEmpty() ? "\n" : "") << "Drag (Shift = fine), double-click to reset, right-click for more.";
    setTooltip (tip);
    setTitle (kParams[i].label);
}

Knob::~Knob()
{
    if (wheelOpen) proc.endEdit();
    if (dragging) { proc.param (index)->endChangeGesture(); proc.endEdit(); }
}

float Knob::getNormalised() const { return proc.param (index)->getValue(); }

void Knob::setNormalised (float norm)
{
    auto* prm = proc.param (index);
    norm = juce::jlimit (0.0f, 1.0f, norm);
    if (std::abs (prm->getValue() - norm) < 1e-7f) return;
    prm->setValueNotifyingHost (norm);
    if (onUserChange) onUserChange();
    refresh();
}

void Knob::refresh()
{
    const float v = proc.get (index);
    const bool lk = proc.locks.test ((size_t) index);
    if (v != lastValue || lk != lastLocked)
    {
        lastValue = v;
        lastLocked = lk;
        repaint();
    }
}

juce::Rectangle<float> Knob::knobArea() const
{
    auto b = getLocalBounds().toFloat();
    if (style == Style::card)
    {
        const float s = juce::jmin (b.getWidth() - 24.0f, b.getHeight() - 24.0f, 92.0f);
        const float y = b.getY() + juce::jmax (0.0f, (b.getHeight() - 24.0f - s) * 0.5f);
        return { b.getCentreX() - s * 0.5f, y, s, s };
    }
    const float s = juce::jmin (b.getWidth() - 8.0f, b.getHeight() - 34.0f, 52.0f);
    return { b.getCentreX() - s * 0.5f, b.getY() + 2.0f, s, s };
}

void Knob::paint (juce::Graphics& g)
{
    const float v = proc.get (index);
    const auto k = knobArea();
    const bool hot = dragging || isMouseOver();
    drawKnob (g, k, getNormalised(), accent, isBipolar (index), active, hot);
    if (hasKeyboardFocus (false))
    {
        g.setColour (col::accent400.withAlpha (0.8f));
        g.drawEllipse (k.expanded (3.0f), 1.5f);
    }
    if (proc.locks.test ((size_t) index))
        drawIcon (g, Icon::lock, juce::Rectangle<float> (k.getRight() - 4.0f, k.getY() - 2.0f, 11.0f, 11.0f), col::warning);

    auto b = getLocalBounds().toFloat();
    const auto [num, unit] = splitValue (valueText (index, v));
    if (style == Style::card)
    {
        auto r = b.withTop (k.getBottom() + 4.0f).withHeight (18.0f);
        const auto fn = Fonts::mono (13.5f, true), fu = Fonts::mono (11.0f);
        juce::GlyphArrangement ga;
        const float wn = juce::GlyphArrangement::getStringWidth (fn, num), wu = unit.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (fu, " " + unit);
        const float x0 = r.getCentreX() - (wn + wu) * 0.5f;
        g.setColour (active ? col::text : col::text2);
        g.setFont (fn);
        g.drawText (num, juce::Rectangle<float> (x0, r.getY(), wn + 2.0f, r.getHeight()), juce::Justification::centredLeft, false);
        if (unit.isNotEmpty())
        {
            g.setColour (col::text3);
            g.setFont (fu);
            g.drawText (" " + unit, juce::Rectangle<float> (x0 + wn, r.getY() + 1.0f, wu + 4.0f, r.getHeight()), juce::Justification::centredLeft, false);
        }
    }
    else
    {
        auto r = b.withTop (k.getBottom() + 3.0f);
        drawMicroLabel (g, label, r.removeFromTop (14.0f), hot ? col::text : col::text2, juce::Justification::centred, 10.0f);
        g.setColour (active ? col::text : col::text2);
        g.setFont (Fonts::mono (12.0f, true));
        g.drawText (valueText (index, v), r.removeFromTop (16.0f), juce::Justification::centred, false);
    }
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        m.addSectionHeader (label);
        m.addItem (1, "Type a value...");
        m.addItem (2, "Reset to default");
        m.addSeparator();
        m.addItem (3, "Lock (presets and Match will not change it)", true, proc.locks.test ((size_t) index));
        juce::Component::SafePointer<Knob> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r)
        {
            if (safe == nullptr) return;
            if (r == 1) safe->typeValue();
            else if (r == 2) safe->resetToDefault();
            else if (r == 3) { safe->proc.toggleLock (safe->index); safe->repaint(); }
        });
        return;
    }
    if (e.mods.isCommandDown() || e.mods.isAltDown()) { resetToDefault(); return; }
    grabKeyboardFocus();
    dragging = true;
    proc.beginEdit (label);
    proc.param (index)->beginChangeGesture();
    dragStartNorm = getNormalised();
    lastDragPos = e.position;
    e.source.enableUnboundedMouseMovement (true);
    repaint();
}

void Knob::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    // incremental so Shift (fine) can be pressed or released mid-drag without a jump
    const float range = e.mods.isShiftDown() ? 1600.0f : 220.0f;
    const auto pos = e.position;
    const float d = (lastDragPos.y - pos.y) + (pos.x - lastDragPos.x) * 0.25f;
    lastDragPos = pos;
    dragStartNorm = juce::jlimit (0.0f, 1.0f, dragStartNorm + d / range);
    setNormalised (dragStartNorm);
}

void Knob::mouseUp (const juce::MouseEvent& e)
{
    if (! dragging) return;
    dragging = false;
    e.source.enableUnboundedMouseMovement (false);
    proc.param (index)->endChangeGesture();
    proc.endEdit();
    repaint();
}

void Knob::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) resetToDefault();
}

void Knob::resetToDefault()
{
    proc.beginEdit ("Reset " + label);
    proc.setOne (index, kParams[index].def);
    if (onUserChange) onUserChange();
    proc.endEdit();
    refresh();
}

void Knob::nudge (float deltaNorm)
{
    if (! wheelOpen) { proc.beginEdit (label); wheelOpen = true; }
    auto* prm = proc.param (index);
    prm->beginChangeGesture();
    const auto& d = kParams[index];
    if (d.type != PType::Float)
    {
        // discrete: one step per notch
        const float v = proc.get (index) + (deltaNorm > 0 ? 1.0f : -1.0f);
        setNormalised (prm->convertTo0to1 (juce::jlimit (d.min, d.max, v)));
    }
    else setNormalised (getNormalised() + deltaNorm);
    prm->endChangeGesture();
    startTimer (450);
}

void Knob::timerCallback()
{
    stopTimer();
    if (wheelOpen) { wheelOpen = false; proc.endEdit(); }
}

void Knob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const float d = (std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : -w.deltaX) * (w.isReversed ? -1.0f : 1.0f);
    if (d == 0) return;
    nudge (d * (e.mods.isShiftDown() ? 0.02f : 0.12f));
}

bool Knob::keyPressed (const juce::KeyPress& k)
{
    const bool fine = k.getModifiers().isShiftDown();
    const float step = fine ? 0.002f : 0.02f;
    if (k.isKeyCode (juce::KeyPress::upKey) || k.isKeyCode (juce::KeyPress::rightKey)) { nudge (step); return true; }
    if (k.isKeyCode (juce::KeyPress::downKey) || k.isKeyCode (juce::KeyPress::leftKey)) { nudge (-step); return true; }
    if (k.isKeyCode (juce::KeyPress::deleteKey) || k.isKeyCode (juce::KeyPress::backspaceKey)) { resetToDefault(); return true; }
    if (k.isKeyCode (juce::KeyPress::returnKey)) { typeValue(); return true; }
    return false;
}

void Knob::typeValue()
{
    auto* w = new juce::AlertWindow (label, "Type a value (" + juce::String (formatValue (index, kParams[index].min)) + " to "
                                                + juce::String (formatValue (index, kParams[index].max)) + ")", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("v", juce::String (proc.get (index)));
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<Knob> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (r == 1 && safe != nullptr)
        {
            const auto t = w->getTextEditorContents ("v");
            auto* prm = safe->proc.param (safe->index);
            float v = prm->convertFrom0to1 (prm->getValueForText (t));
            if (t.trim().isEmpty()) return;
            safe->proc.beginEdit (safe->label);
            safe->proc.setOne (safe->index, sanitize (safe->index, v));
            if (safe->onUserChange) safe->onUserChange();
            safe->proc.endEdit();
            safe->refresh();
        }
    }), true);
}

std::unique_ptr<juce::AccessibilityHandler> Knob::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::slider, juce::AccessibilityActions(),
                                                        juce::AccessibilityHandler::Interfaces { std::make_unique<RangedValue> (proc, index) });
}

//==============================================================================
ToggleSwitch::ToggleSwitch (VocalMatcherProcessor& p, int i, juce::Colour a, const juce::String& t) : proc (p), index (i), accent (a), text (t)
{
    setWantsKeyboardFocus (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTitle (kParams[i].label);
    if (utf8 (kParams[i].help).isNotEmpty()) setTooltip (utf8 (kParams[i].help));
    else setTooltip (juce::String (kParams[i].label) + " (click to toggle)");
}

void ToggleSwitch::refresh()
{
    if (isOn() != last) { last = isOn(); repaint(); }
}

int ToggleSwitch::preferredWidth() const
{
    return 28 + (text.isEmpty() ? 0 : 12 + (int) std::ceil (juce::GlyphArrangement::getStringWidth (Fonts::micro (10.0f), text.toUpperCase())));
}

void ToggleSwitch::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    auto sw = (switchFirst ? b.removeFromLeft (28.0f) : b.removeFromRight (28.0f)).withSizeKeepingCentre (28.0f, 14.0f);
    const bool on = isOn();
    g.setColour (on ? accent : col::borderStrong);
    g.fillRoundedRectangle (sw, 7.0f);
    if (on)
    {
        g.setColour (accent.withAlpha (0.25f));
        g.drawRoundedRectangle (sw.expanded (1.5f), 8.5f, 2.0f);
    }
    const float d = 10.0f;
    const float x = on ? sw.getRight() - d - 2.0f : sw.getX() + 2.0f;
    g.setColour (on ? juce::Colours::white : col::text2);
    g.fillEllipse (x, sw.getCentreY() - d * 0.5f, d, d);
    if (hasKeyboardFocus (false))
    {
        g.setColour (col::accent400);
        g.drawRoundedRectangle (sw.expanded (3.0f), 9.0f, 1.2f);
    }
    if (text.isNotEmpty())
        drawMicroLabel (g, text, switchFirst ? b.withTrimmedLeft (10.0f) : b.withTrimmedRight (6.0f), isMouseOver() || on ? col::text : col::text2,
                        juce::Justification::centredLeft, 10.0f);
}

void ToggleSwitch::toggle()
{
    proc.beginEdit (juce::String (kParams[index].label) + (isOn() ? " off" : " on"));
    proc.setOne (index, isOn() ? 0.0f : 1.0f);
    proc.endEdit();
    refresh();
}

void ToggleSwitch::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasClicked() && contains (e.getPosition())) toggle();
}

bool ToggleSwitch::keyPressed (const juce::KeyPress& k)
{
    if (k.isKeyCode (juce::KeyPress::returnKey) || k.isKeyCode (juce::KeyPress::spaceKey)) { toggle(); return true; }
    return false;
}

std::unique_ptr<juce::AccessibilityHandler> ToggleSwitch::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::toggleButton,
        juce::AccessibilityActions().addAction (juce::AccessibilityActionType::toggle, [this] { toggle(); }));
}

//==============================================================================
ChoiceBox::ChoiceBox (VocalMatcherProcessor& p, int i) : proc (p), index (i)
{
    for (int c = 0; c < kParams[i].numChoices; ++c) addItem (VocalMatcherProcessor::prettyChoice (i, c), c + 1);
    setTitle (kParams[i].label);
    setTooltip (utf8 (kParams[i].help).isNotEmpty() ? utf8 (kParams[i].help) : juce::String (kParams[i].label));
    onChange = [this]
    {
        if (syncing || getSelectedId() <= 0) return;
        const float v = (float) (getSelectedId() - 1);
        if (v == proc.get (index)) return;
        proc.beginEdit (kParams[index].label);
        proc.setOne (index, v);
        proc.endEdit();
    };
    refresh();
}

void ChoiceBox::refresh()
{
    const int id = (int) proc.get (index) + 1;
    if (getSelectedId() != id)
    {
        const juce::ScopedValueSetter<bool> s (syncing, true);
        setSelectedId (id, juce::dontSendNotification);
    }
}

//==============================================================================
NoteGrid::NoteGrid (VocalMatcherProcessor& p) : proc (p)
{
    setTooltip ("Notes Auto-Tune may use. Click a note to switch it on or off (sets Scale to Custom).");
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void NoteGrid::refresh()
{
    const int k = (int) proc.get (autotune_key), s = (int) proc.get (autotune_scale), m = (int) proc.get (autotune_customScale);
    if (k != lastKey || s != lastScale || m != lastMask) { lastKey = k; lastScale = s; lastMask = m; repaint(); }
}

juce::Rectangle<float> NoteGrid::cell (int n) const
{
    const float w = (float) getWidth() / 12.0f;
    return { n * w, 0.0f, w, (float) getHeight() };
}

void NoteGrid::paint (juce::Graphics& g)
{
    const int key = (int) proc.get (autotune_key), scale = (int) proc.get (autotune_scale);
    const int abs = absoluteScaleMask (key, scale, (int) proc.get (autotune_customScale));
    const bool custom = scale == 9;
    for (int n = 0; n < 12; ++n)
    {
        const int note = (key + n) % 12;
        const bool on = (abs >> note) & 1;
        auto r = cell (n).reduced (2.0f, 0.0f);
        g.setColour (on ? col::autotune.withAlpha (custom ? 0.85f : 0.45f) : col::inset);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (on ? col::autotune : col::borderStrong);
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
        g.setColour (on ? col::bgVoid : col::text3);
        g.setFont (Fonts::ui (11.0f, Fonts::semibold));
        g.drawText (kParams[autotune_key].choices[note], r, juce::Justification::centred, false);
    }
}

void NoteGrid::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mouseWasClicked()) return;
    const int n = juce::jlimit (0, 11, (int) (e.position.x / ((float) getWidth() / 12.0f)));
    const int key = (int) proc.get (autotune_key), scale = (int) proc.get (autotune_scale);
    // relative mask of what is currently allowed
    const int abs = absoluteScaleMask (key, scale, (int) proc.get (autotune_customScale));
    int rel = 0;
    for (int i = 0; i < 12; ++i)
        if ((abs >> ((key + i) % 12)) & 1) rel |= 1 << i;
    rel ^= 1 << n;
    if (rel == 0) return;   // at least one note must stay allowed
    proc.beginEdit ("Custom scale");
    proc.setOne (autotune_customScale, (float) rel);
    proc.setOne (autotune_scale, 9.0f);
    proc.endEdit();
    refresh();
}

//==============================================================================
HSlider::HSlider (VocalMatcherProcessor& p, int i) : proc (p), index (i)
{
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    setTitle (kParams[i].label);
}

juce::Rectangle<float> HSlider::track() const { return getLocalBounds().toFloat().reduced (10.0f, 0.0f).withSizeKeepingCentre ((float) getWidth() - 20.0f, 6.0f); }

void HSlider::refresh()
{
    const float v = proc.get (index);
    if (v != last) { last = v; repaint(); }
}

void HSlider::paint (juce::Graphics& g)
{
    const auto t = track();
    const float norm = proc.param (index)->getValue();
    g.setColour (col::inset);
    g.fillRoundedRectangle (t, 3.0f);
    g.setColour (col::borderSubtle);
    g.drawRoundedRectangle (t, 3.0f, 1.0f);
    auto fill = t.withWidth (t.getWidth() * norm);
    g.setGradientFill (juce::ColourGradient (col::accent600, fill.getX(), 0, col::accent400, fill.getRight(), 0, false));
    g.fillRoundedRectangle (fill, 3.0f);
    const float x = t.getX() + t.getWidth() * norm;
    const float r = dragging || isMouseOver() ? 10.0f : 9.0f;
    juce::Path thumb;
    thumb.addEllipse (x - r, t.getCentreY() - r, r * 2, r * 2);
    juce::DropShadow (col::accent.withAlpha (0.5f), 12, {}).drawForPath (g, thumb);
    g.setColour (juce::Colours::white);
    g.fillPath (thumb);
    g.setColour (col::accent);
    g.drawEllipse (x - r + 1.0f, t.getCentreY() - r + 1.0f, r * 2 - 2.0f, r * 2 - 2.0f, 2.0f);
}

void HSlider::setFromX (float x)
{
    const auto t = track();
    const float norm = juce::jlimit (0.0f, 1.0f, (x - t.getX()) / t.getWidth());
    auto* prm = proc.param (index);
    if (std::abs (prm->getValue() - norm) < 1e-6f) return;
    prm->setValueNotifyingHost (norm);
    if (onUserChange) onUserChange();
    refresh();
}

void HSlider::mouseDown (const juce::MouseEvent& e)
{
    dragging = true;
    proc.beginEdit (kParams[index].label);
    proc.param (index)->beginChangeGesture();
    setFromX (e.position.x);
}

void HSlider::mouseDrag (const juce::MouseEvent& e) { if (dragging) setFromX (e.position.x); }

void HSlider::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    proc.param (index)->endChangeGesture();
    proc.endEdit();
    repaint();
}

void HSlider::mouseDoubleClick (const juce::MouseEvent&)
{
    proc.beginEdit ("Reset " + juce::String (kParams[index].label));
    proc.setOne (index, kParams[index].def);
    if (onUserChange) onUserChange();
    proc.endEdit();
}

std::unique_ptr<juce::AccessibilityHandler> HSlider::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::slider, juce::AccessibilityActions(),
                                                        juce::AccessibilityHandler::Interfaces { std::make_unique<RangedValue> (proc, index) });
}

//==============================================================================
void drawIcon (juce::Graphics& g, Icon icon, juce::Rectangle<float> r, juce::Colour c)
{
    const float s = juce::jmin (r.getWidth(), r.getHeight());
    r = r.withSizeKeepingCentre (s, s);
    const float x = r.getX(), y = r.getY();
    auto P = [&] (float px, float py) { return juce::Point<float> (x + px * s / 16.0f, y + py * s / 16.0f); };
    juce::Path p;
    float lw = juce::jmax (1.2f, s * 0.085f);
    bool fill = false;
    switch (icon)
    {
        case Icon::undo:
            p.startNewSubPath (P (5.5f, 3.5f)); p.lineTo (P (2.5f, 6.5f)); p.lineTo (P (5.5f, 9.5f));
            p.startNewSubPath (P (2.5f, 6.5f)); p.lineTo (P (10.0f, 6.5f));
            p.quadraticTo (P (13.5f, 6.5f), P (13.5f, 10.0f)); p.quadraticTo (P (13.5f, 13.0f), P (10.0f, 13.0f)); p.lineTo (P (7.0f, 13.0f));
            break;
        case Icon::redo:
            p.startNewSubPath (P (10.5f, 3.5f)); p.lineTo (P (13.5f, 6.5f)); p.lineTo (P (10.5f, 9.5f));
            p.startNewSubPath (P (13.5f, 6.5f)); p.lineTo (P (6.0f, 6.5f));
            p.quadraticTo (P (2.5f, 6.5f), P (2.5f, 10.0f)); p.quadraticTo (P (2.5f, 13.0f), P (6.0f, 13.0f)); p.lineTo (P (9.0f, 13.0f));
            break;
        case Icon::gear:
        {
            const auto cc = r.getCentre();
            for (int k = 0; k < 8; ++k)
            {
                const float a = (float) k * juce::MathConstants<float>::pi / 4.0f;
                p.startNewSubPath (cc + juce::Point<float> (std::sin (a), -std::cos (a)) * s * 0.30f);
                p.lineTo (cc + juce::Point<float> (std::sin (a), -std::cos (a)) * s * 0.42f);
            }
            p.addEllipse (cc.x - s * 0.27f, cc.y - s * 0.27f, s * 0.54f, s * 0.54f);
            p.addEllipse (cc.x - s * 0.1f, cc.y - s * 0.1f, s * 0.2f, s * 0.2f);
            break;
        }
        case Icon::info:
            p.addEllipse (x + s * 0.12f, y + s * 0.12f, s * 0.76f, s * 0.76f);
            p.startNewSubPath (P (8, 7.3f)); p.lineTo (P (8, 11));
            p.startNewSubPath (P (8, 5.0f)); p.lineTo (P (8, 5.2f));
            break;
        case Icon::power:
            p.addCentredArc (r.getCentreX(), r.getCentreY() + s * 0.04f, s * 0.34f, s * 0.34f, 0.0f, 0.75f, juce::MathConstants<float>::twoPi - 0.75f, true);
            p.startNewSubPath (P (8, 2.0f)); p.lineTo (P (8, 8.0f));
            break;
        case Icon::left: p.startNewSubPath (P (10, 3.5f)); p.lineTo (P (5.5f, 8)); p.lineTo (P (10, 12.5f)); break;
        case Icon::right: p.startNewSubPath (P (6, 3.5f)); p.lineTo (P (10.5f, 8)); p.lineTo (P (6, 12.5f)); break;
        case Icon::chevronDown: p.startNewSubPath (P (4, 6)); p.lineTo (P (8, 10)); p.lineTo (P (12, 6)); break;
        case Icon::chevronUp: p.startNewSubPath (P (4, 10)); p.lineTo (P (8, 6)); p.lineTo (P (12, 10)); break;
        case Icon::close:
            p.startNewSubPath (P (4, 4)); p.lineTo (P (12, 12)); p.startNewSubPath (P (12, 4)); p.lineTo (P (4, 12)); break;
        case Icon::lock:
        case Icon::unlock:
            p.addRoundedRectangle (P (3.5f, 7.5f).x, P (3.5f, 7.5f).y, s * 9.0f / 16.0f, s * 6.5f / 16.0f, s * 0.08f);
            if (icon == Icon::lock) { p.startNewSubPath (P (5.5f, 7.5f)); p.lineTo (P (5.5f, 5.0f)); p.quadraticTo (P (5.5f, 2.5f), P (8, 2.5f)); p.quadraticTo (P (10.5f, 2.5f), P (10.5f, 5.0f)); p.lineTo (P (10.5f, 7.5f)); }
            else { p.startNewSubPath (P (5.5f, 7.5f)); p.lineTo (P (5.5f, 5.0f)); p.quadraticTo (P (5.5f, 2.5f), P (8, 2.5f)); p.quadraticTo (P (10.5f, 2.5f), P (10.5f, 4.5f)); }
            break;
        case Icon::copy:
            p.addRoundedRectangle (P (5.5f, 5.5f).x, P (5.5f, 5.5f).y, s * 8.0f / 16.0f, s * 8.0f / 16.0f, s * 0.08f);
            p.startNewSubPath (P (3.0f, 10.5f)); p.lineTo (P (3.0f, 3.0f)); p.lineTo (P (10.5f, 3.0f));
            break;
        case Icon::paste:
            p.addRoundedRectangle (P (3.5f, 3.5f).x, P (3.5f, 3.5f).y, s * 9.0f / 16.0f, s * 10.5f / 16.0f, s * 0.08f);
            p.startNewSubPath (P (6.0f, 3.5f)); p.lineTo (P (6.0f, 2.0f)); p.lineTo (P (10.0f, 2.0f)); p.lineTo (P (10.0f, 3.5f));
            p.startNewSubPath (P (6.0f, 8.0f)); p.lineTo (P (10.0f, 8.0f)); p.startNewSubPath (P (6.0f, 10.5f)); p.lineTo (P (9.0f, 10.5f));
            break;
        case Icon::reset:
            p.addCentredArc (r.getCentreX(), r.getCentreY(), s * 0.32f, s * 0.32f, 0.0f, -2.2f, 2.6f, true);
            p.startNewSubPath (P (2.3f, 4.0f)); p.lineTo (P (3.2f, 6.7f)); p.lineTo (P (6.0f, 6.0f));
            break;
        case Icon::star:
        case Icon::starFilled:
        {
            const auto cc = r.getCentre();
            p.addStar (cc, 5, s * 0.2f, s * 0.44f, 0.0f);
            fill = icon == Icon::starFilled;
            break;
        }
        case Icon::folder:
            p.startNewSubPath (P (2, 4)); p.lineTo (P (6.5f, 4)); p.lineTo (P (8, 5.5f)); p.lineTo (P (14, 5.5f)); p.lineTo (P (14, 12.5f)); p.lineTo (P (2, 12.5f)); p.closeSubPath();
            break;
        case Icon::mic:
            p.addRoundedRectangle (P (6, 2).x, P (6, 2).y, s * 4.0f / 16.0f, s * 7.5f / 16.0f, s * 2.0f / 16.0f);
            p.startNewSubPath (P (3.8f, 7.5f)); p.quadraticTo (P (4, 11.5f), P (8, 11.5f)); p.quadraticTo (P (12, 11.5f), P (12.2f, 7.5f));
            p.startNewSubPath (P (8, 11.5f)); p.lineTo (P (8, 14));
            break;
        case Icon::stop:
            p.addRoundedRectangle (P (4, 4).x, P (4, 4).y, s * 0.5f, s * 0.5f, s * 0.06f);
            fill = true;
            break;
        case Icon::save:
            p.startNewSubPath (P (3, 2.5f)); p.lineTo (P (11, 2.5f)); p.lineTo (P (13.5f, 5)); p.lineTo (P (13.5f, 13.5f)); p.lineTo (P (3, 13.5f)); p.closeSubPath();
            p.startNewSubPath (P (5.5f, 2.5f)); p.lineTo (P (5.5f, 6)); p.lineTo (P (10, 6)); p.lineTo (P (10, 2.5f));
            break;
    }
    g.setColour (c);
    if (fill) g.fillPath (p);
    else g.strokePath (p, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

IconButton::IconButton (const juce::String& name, Icon i, const juce::String& tip) : juce::Button (name), icon (i)
{
    setTooltip (tip);
    setTitle (tip.upToFirstOccurrenceOf ("\n", false, false));
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void IconButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();
    if (framed || over || on)
    {
        g.setColour (on ? highlight.withAlpha (0.18f) : over ? col::panelHi.brighter (0.06f) : juce::Colours::transparentBlack);
        g.fillRoundedRectangle (r, 8.0f);
        if (framed || on)
        {
            g.setColour (on ? highlight.withAlpha (0.6f) : col::borderSubtle);
            g.drawRoundedRectangle (r, 8.0f, 1.0f);
        }
    }
    const auto c = ! isEnabled() ? col::text3.withAlpha (0.5f) : on ? highlight : (over ? col::text : col::text2);
    const float s = juce::jmin (16.0f, r.getHeight() * 0.55f);
    drawIcon (g, icon, r.withSizeKeepingCentre (s, s).translated (0.0f, down ? 0.5f : 0.0f), c);
}

PillButton::PillButton (const juce::String& label, Kind k) : juce::Button (label), kind (k)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTitle (label);
}

void PillButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();
    const bool en = isEnabled();
    const float rad = kind == Kind::slot ? r.getHeight() * 0.5f : 7.0f;
    juce::Colour fill, border, textCol;
    switch (kind)
    {
        case Kind::ghost:
            fill = over ? col::panelHi.brighter (0.08f) : col::panelHi;
            border = col::borderStrong;
            textCol = en ? (over ? col::text : col::text2) : col::text3;
            if (on) { fill = accent.withAlpha (0.2f); border = accent.withAlpha (0.7f); textCol = col::text; }
            break;
        case Kind::segment:
        case Kind::slot:
            fill = on ? accent : (over ? col::panelHi : juce::Colours::transparentBlack);
            border = juce::Colours::transparentBlack;
            textCol = on ? juce::Colours::white : (over ? col::text : col::text2);
            if (! en) textCol = col::text3;
            break;
        case Kind::primary:
            fill = en ? (over ? accent.brighter (0.1f) : accent) : col::panelHi;
            border = juce::Colours::transparentBlack;
            textCol = en ? juce::Colours::white : col::text3;
            break;
    }
    if (down) fill = fill.brighter (0.1f);
    if (on && (kind == Kind::slot || kind == Kind::segment))
    {
        juce::Path p;
        p.addRoundedRectangle (r, rad);
        juce::DropShadow (accent.withAlpha (0.45f), 8, {}).drawForPath (g, p);
    }
    g.setColour (fill);
    g.fillRoundedRectangle (r, rad);
    if (! border.isTransparent())
    {
        g.setColour (border);
        g.drawRoundedRectangle (r, rad, 1.0f);
    }
    g.setColour (textCol);
    g.setFont (Fonts::ui (kind == Kind::slot ? 11.5f : 12.0f, Fonts::semibold));
    g.drawText (getButtonText(), r, juce::Justification::centred, false);
    if (dotMarker && ! on)
    {
        g.setColour (col::accent400);
        g.fillEllipse (r.getCentreX() - 1.5f, r.getBottom() - 5.0f, 3.0f, 3.0f);
    }
}
} // namespace vmui
