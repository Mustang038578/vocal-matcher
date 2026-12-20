#include "Panels.h"
#include "../dsp/Engine.h"
#include "../core/Match.h"

namespace vmui
{
using namespace vm;
using Source = VocalMatcherProcessor::Source;

const std::vector<ModuleSpec>& moduleSpecs()
{
    static const std::vector<ModuleSpec> specs {
        { "eq", "eq", "EQ", col::accent, eq_on, eq_midGain,
          { eq_hpf, eq_lowGain, eq_lowFreq, eq_lmGain, eq_lmFreq, eq_lmQ, eq_midGain, eq_midFreq, eq_midQ, eq_hmGain, eq_hmFreq, eq_hmQ, eq_highGain, eq_highFreq, eq_lpf }, VizKind::eqCurve, 0 },
        { "comp", "comp", "Comp", col::accent, comp_on, comp_makeup,
          { comp_threshold, comp_ratio, comp_attack, comp_release, comp_makeup, comp_knee, comp_mix, gate_threshold, gate_range, gate_release }, VizKind::compGr, 0 },
        { "deess", "deess", "De-ess", col::accent, deess_on, deess_amount, { deess_freq, deess_amount, deess_width }, VizKind::deess, 0 },
        { "sat", "sat", "Sat", col::accent, sat_on, sat_drive, { sat_drive, sat_mix, sat_tone }, VizKind::satCurve, 0 },
        { "autotune", "autotune", "Auto-Tune", col::autotune, autotune_on, autotune_amount,
          { autotune_amount, autotune_retune, autotune_humanize, autotune_transition, autotune_vibrato, autotune_vibratoRate }, VizKind::pitchTrace, 0 },
        { "shifter", "shifter", "Shifter", col::shifter, shifter_on, shifter_pitch,
          { shifter_pitch, shifter_formant, shifter_glide, shifter_wobbleRate, shifter_wobbleDepth, shifter_bitDepth, shifter_srReduce, shifter_bitMix }, VizKind::shifter, 0 },
        { "double", "double", "Doubler", col::space, double_on, double_mix, { double_mix, double_detune, double_delay, double_width }, VizKind::doubler, 1 },
        { "chorus", "chorus", "Chorus", col::space, chorus_on, chorus_mix, { chorus_mix, chorus_rate, chorus_depth }, VizKind::chorus, 1 },
        { "delay", "delay", "Delay", col::space, delay_on, delay_mix, { delay_mix, delay_feedback, delay_tone }, VizKind::delayTaps, 1 },
        { "reverb", "reverb", "Reverb", col::space, reverb_on, reverb_mix, { reverb_mix, reverb_decay, reverb_predelay, reverb_tone }, VizKind::reverb, 1 },
        { "width", "global", "Width", col::accent, -1, global_width, { global_width }, VizKind::width, 1 },
        { "output", "global", "Output", col::accent, -1, global_output, { global_output, global_ceiling, global_tempo }, VizKind::output, 1 },
    };
    return specs;
}

namespace
{
juce::String noteName (float midi)
{
    if (midi < 0) return "-";
    const int n = juce::roundToInt (midi);
    return juce::String (kParams[autotune_key].choices[((n % 12) + 12) % 12]) + juce::String (n / 12 - 1);
}

juce::String dbText (float v, int dp = 1) { return (v > 0 ? "+" : "") + juce::String (v, dp); }

float freqToX (double f, juce::Rectangle<float> r)
{
    return r.getX() + r.getWidth() * (float) (std::log (f / 20.0) / std::log (20000.0 / 20.0));
}
} // namespace

//==============================================================================
ModuleViz::ModuleViz (VocalMatcherProcessor& p, VizKind k, juce::Colour a) : proc (p), kind (k), accent (a)
{
    setInterceptsMouseClicks (false, false);
    detHist.fill (-1.0f);
    tgtHist.fill (-1.0f);
}

void ModuleViz::tick()
{
    auto& m = proc.getEngine().meters;
    switch (kind)
    {
        case VizKind::compGr:
        case VizKind::deess:
        case VizKind::output:
        {
            const float gr = kind == VizKind::compGr ? m.compGrDb.load() : kind == VizKind::deess ? m.deessGrDb.load() : m.limiterGrDb.load();
            const float a = std::abs (gr);
            grSmooth = a > grSmooth ? a : grSmooth * 0.85f + a * 0.15f;
            grPeak = juce::jmax (grSmooth, grPeak - 0.3f);
            if (kind == VizKind::output) levelSmooth = juce::jmax (m.outPeakDb.load(), levelSmooth - 1.5f);
            repaint();
            break;
        }
        case VizKind::pitchTrace:
            detHist[(size_t) histPos] = proc.getEngine().pitch.detectedMidi.load();
            tgtHist[(size_t) histPos] = proc.getEngine().pitch.targetMidi.load();
            histPos = (histPos + 1) % (int) detHist.size();
            repaint();
            break;
        default:
        {
            const auto p = proc.getParams();
            if (first || p != lastParams)
            {
                lastParams = p;
                first = false;
                if (kind == VizKind::eqCurve)
                {
                    std::vector<double> freqs;
                    for (int i = 0; i < 96; ++i) freqs.push_back (20.0 * std::pow (1000.0, i / 95.0));
                    eqDb = eqCurveDb (p, 48000.0, freqs);
                }
                repaint();
            }
            break;
        }
    }
}

void ModuleViz::paintEq (juce::Graphics& g, juce::Rectangle<float> r)
{
    if (eqDb.empty()) return;
    juce::Path p;
    for (size_t i = 0; i < eqDb.size(); ++i)
    {
        const float x = r.getX() + r.getWidth() * (float) i / (float) (eqDb.size() - 1);
        const float y = r.getCentreY() - (float) juce::jlimit (-18.0, 18.0, eqDb[i]) / 18.0f * (r.getHeight() * 0.48f);
        if (i == 0) p.startNewSubPath (x, y);
        else p.lineTo (x, y);
    }
    juce::Path fill (p);
    fill.lineTo (r.getRight(), r.getCentreY());
    fill.lineTo (r.getX(), r.getCentreY());
    fill.closeSubPath();
    g.setColour (accent.withAlpha (0.12f));
    g.fillPath (fill);
    g.setColour (accent);
    g.strokePath (p, juce::PathStrokeType (1.6f));
}

void ModuleViz::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (col::inset);
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (col::borderSubtle);
    g.drawRoundedRectangle (b.reduced (0.5f), 6.0f, 1.0f);
    auto r = b.reduced (6.0f, 4.0f);
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (b.reduced (1.0f).toNearestInt());
    if (! active) g.setOpacity (0.35f);
    const auto c = active ? accent : col::text3;
    const auto& p = lastParams;
    g.setColour (col::borderSubtle);
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight());
    auto small = [&] (const juce::String& t, juce::Justification j = juce::Justification::topRight)
    {
        g.setColour (col::text2);
        g.setFont (Fonts::mono (9.5f));
        g.drawText (t, b.reduced (6.0f, 2.0f), j, false);
    };

    switch (kind)
    {
        case VizKind::eqCurve:
            g.setColour (c);
            paintEq (g, r);
            break;
        case VizKind::compGr:
        case VizKind::deess:
        {
            const float maxDb = kind == VizKind::compGr ? 18.0f : 12.0f;
            auto bar = r.withTrimmedLeft (r.getWidth() * 0.42f).withSizeKeepingCentre (r.getWidth() * 0.58f, 5.0f);
            g.setColour (col::borderSubtle);
            g.fillRoundedRectangle (bar, 2.5f);
            const float w = bar.getWidth() * juce::jlimit (0.0f, 1.0f, grSmooth / maxDb);
            g.setColour (c);
            g.fillRoundedRectangle (bar.withLeft (bar.getRight() - w), 2.5f);
            const float px = bar.getRight() - bar.getWidth() * juce::jlimit (0.0f, 1.0f, grPeak / maxDb);
            g.fillRect (px - 1.0f, bar.getY() - 2.0f, 2.0f, bar.getHeight() + 4.0f);
            small ("GR " + juce::String (grSmooth < 0.05f ? 0.0f : -grSmooth, 1), juce::Justification::centredLeft);
            break;
        }
        case VizKind::satCurve:
        {
            const double drive = p[sat_drive] / 100.0, mix = p[sat_mix] / 100.0;
            const double pre = std::pow (10.0, drive * 18.0 / 20.0);
            const int ch = (int) p[sat_character];
            juce::Path path;
            for (int i = 0; i <= 64; ++i)
            {
                const double s = -1.0 + 2.0 * i / 64.0, u = s * pre;
                double y = ch == 1 ? std::tanh (u + 0.15 * u * u) : ch == 2 ? juce::jlimit (-1.0, 1.0, u) : std::tanh (u);
                y = s * (1.0 - mix) + (drive > 0 ? y / pre : s) * mix;
                const float x = r.getX() + r.getWidth() * (float) i / 64.0f;
                const float yy = r.getCentreY() - (float) y * r.getHeight() * 0.48f;
                if (i == 0) path.startNewSubPath (x, yy);
                else path.lineTo (x, yy);
            }
            g.setColour (col::borderStrong);
            g.drawLine (r.getX(), r.getBottom(), r.getRight(), r.getY(), 1.0f);
            g.setColour (c);
            g.strokePath (path, juce::PathStrokeType (1.6f));
            break;
        }
        case VizKind::pitchTrace:
        {
            // centre the view on the recent median note
            std::vector<float> v;
            for (float d : detHist) if (d > 0) v.push_back (d);
            float centre = 60.0f;
            if (! v.empty()) { std::nth_element (v.begin(), v.begin() + (long) v.size() / 2, v.end()); centre = v[v.size() / 2]; }
            const float span = 7.0f;
            auto yOf = [&] (float midi) { return r.getCentreY() - (midi - centre) / span * r.getHeight() * 0.5f; };
            const int n = (int) detHist.size();
            for (int pass = 0; pass < 2; ++pass)
            {
                const auto& h = pass == 0 ? tgtHist : detHist;
                juce::Path path;
                bool pen = false;
                for (int i = 0; i < n; ++i)
                {
                    const float m = h[(size_t) ((histPos + i) % n)];
                    const float x = r.getX() + r.getWidth() * (float) i / (float) (n - 1);
                    if (m <= 0) { pen = false; continue; }
                    if (! pen) path.startNewSubPath (x, yOf (m));
                    else path.lineTo (x, yOf (m));
                    pen = true;
                }
                g.setColour (pass == 0 ? c.withAlpha (0.9f) : col::text.withAlpha (0.55f));
                g.strokePath (path, juce::PathStrokeType (pass == 0 ? 1.8f : 1.2f));
            }
            const float det = proc.getEngine().pitch.detectedMidi.load();
            const float tgt = proc.getEngine().pitch.targetMidi.load();
            if (det > 0 && tgt > 0 && active)
            {
                const int cents = juce::roundToInt ((tgt - det) * 100.0f);
                small (noteName (tgt) + "  " + (cents >= 0 ? "+" : "") + juce::String (cents) + " ct");
            }
            break;
        }
        case VizKind::shifter:
        {
            const bool bits = p[shifter_bitMode] > 0.5f;
            const int depth = juce::String (kParams[shifter_bitDepth].choices[(int) p[shifter_bitDepth]]).getIntValue();
            const int levels = juce::jlimit (3, 24, 1 << juce::jmin (depth, 4));
            const int hold = bits ? (int) p[shifter_srReduce] : 1;
            juce::Path path;
            for (int i = 0; i <= 120; ++i)
            {
                const int k = (i / juce::jmax (1, hold / 2 + 1)) * juce::jmax (1, hold / 2 + 1);
                double s = std::sin ((bits ? k : i) / 120.0 * juce::MathConstants<double>::twoPi * 2.0 * std::pow (2.0, p[shifter_pitch] / 12.0));
                if (bits) s = std::round (s * levels * 0.5) / (levels * 0.5);
                const float x = r.getX() + r.getWidth() * (float) i / 120.0f;
                const float y = r.getCentreY() - (float) s * r.getHeight() * 0.42f;
                if (i == 0) path.startNewSubPath (x, y);
                else path.lineTo (x, y);
            }
            g.setColour (c);
            g.strokePath (path, juce::PathStrokeType (1.5f));
            break;
        }
        case VizKind::doubler:
        case VizKind::chorus:
        {
            for (int voice = 0; voice < 2; ++voice)
            {
                juce::Path path;
                const double off = kind == VizKind::doubler ? voice * p[double_delay] / 40.0 : 0.0;
                for (int i = 0; i <= 100; ++i)
                {
                    const double t = i / 100.0;
                    const double mod = kind == VizKind::chorus && voice == 1 ? 0.25 * p[chorus_depth] / 100.0 * std::sin (t * p[chorus_rate] * 6.0) : 0.0;
                    const double s = std::sin ((t * 3.0 + off + mod) * juce::MathConstants<double>::twoPi);
                    const float x = r.getX() + r.getWidth() * (float) t;
                    const float y = r.getCentreY() - (float) s * r.getHeight() * 0.4f;
                    if (i == 0) path.startNewSubPath (x, y);
                    else path.lineTo (x, y);
                }
                g.setColour (voice == 0 ? c : c.withAlpha (0.45f));
                g.strokePath (path, juce::PathStrokeType (1.4f));
            }
            break;
        }
        case VizKind::delayTaps:
        {
            const double bpm = proc.getHostTempo() > 0 ? juce::jlimit (20.0, 400.0, proc.getHostTempo()) : (double) p[global_tempo];
            const double sec = kDivBeats[(int) p[delay_division]] * 60.0 / bpm;
            const double view = 2.0;   // seconds shown
            double amp = p[delay_mix] / 100.0 * 1.5;
            g.setColour (col::text2);
            g.fillRect (r.getX(), r.getY(), 2.0f, r.getHeight());
            for (int k = 1; k < 16 && sec * k < view; ++k)
            {
                const float x = r.getX() + r.getWidth() * (float) (sec * k / view);
                const float h = r.getHeight() * (float) juce::jlimit (0.06, 1.0, amp);
                g.setColour (c.withAlpha (k % 2 ? 1.0f : 0.6f));
                g.fillRect (x - 1.0f, r.getBottom() - h, 2.0f, h);
                amp *= p[delay_feedback] / 100.0;
            }
            small (juce::String (juce::roundToInt (sec * 1000.0)) + " ms");
            break;
        }
        case VizKind::reverb:
        {
            const double pre = p[reverb_predelay] / 1000.0, decay = p[reverb_decay];
            const double view = 4.0;
            juce::Path path;
            path.startNewSubPath (r.getX(), r.getBottom());
            for (int i = 0; i <= 100; ++i)
            {
                const double t = view * i / 100.0;
                const double e = t < pre ? 0.0 : std::pow (10.0, -3.0 * (t - pre) / decay);
                path.lineTo (r.getX() + r.getWidth() * (float) i / 100.0f, r.getBottom() - (float) e * r.getHeight() * (0.3f + 0.7f * p[reverb_mix] / 100.0f));
            }
            path.lineTo (r.getRight(), r.getBottom());
            path.closeSubPath();
            g.setColour (c.withAlpha (0.3f));
            g.fillPath (path);
            g.setColour (c);
            g.strokePath (path, juce::PathStrokeType (1.2f));
            small (juce::String (decay, 1) + " s");
            break;
        }
        case VizKind::width:
        {
            const float w = juce::jlimit (0.0f, 1.5f, p[global_width] / 100.0f) / 1.5f;
            auto bar = r.withSizeKeepingCentre (r.getWidth() * w, 6.0f);
            g.setColour (c.withAlpha (0.35f));
            g.fillRoundedRectangle (r.withSizeKeepingCentre (r.getWidth(), 6.0f), 3.0f);
            g.setColour (c);
            g.fillRoundedRectangle (bar.withWidth (juce::jmax (4.0f, bar.getWidth())).withCentre (r.getCentre()), 3.0f);
            small ("L", juce::Justification::centredLeft);
            small ("R", juce::Justification::centredRight);
            break;
        }
        case VizKind::output:
        {
            auto bar = r.withTrimmedLeft (r.getWidth() * 0.42f).withSizeKeepingCentre (r.getWidth() * 0.58f, 5.0f);
            const float norm = juce::jlimit (0.0f, 1.0f, (levelSmooth + 48.0f) / 48.0f);
            g.setColour (col::borderSubtle);
            g.fillRoundedRectangle (bar, 2.5f);
            g.setColour (levelSmooth > p[global_ceiling] - 0.5f ? col::warning : col::success);
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * norm), 2.5f);
            const float cx = bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, (p[global_ceiling] + 48.0f) / 48.0f);
            g.setColour (col::danger);
            g.fillRect (cx - 1.0f, bar.getY() - 3.0f, 2.0f, bar.getHeight() + 6.0f);
            small ("LIM " + juce::String (grSmooth < 0.05f ? 0.0f : -grSmooth, 1), juce::Justification::centredLeft);
            break;
        }
    }
}

//==============================================================================
ModuleCard::ModuleCard (VocalMatcherProcessor& p, EditorHost& h, int si)
    : proc (p), host (h), specIndex (si), spec (moduleSpecs()[(size_t) si]),
      knob (p, spec.cardParam, spec.accent, Knob::Style::card), viz (p, spec.viz, spec.accent)
{
    if (spec.onParam >= 0) { onSwitch = std::make_unique<ToggleSwitch> (p, spec.onParam, spec.accent); addAndMakeVisible (*onSwitch); }
    if (spec.viz == VizKind::pitchTrace)
    {
        keyBox = std::make_unique<ChoiceBox> (p, autotune_key);
        scaleBox = std::make_unique<ChoiceBox> (p, autotune_scale);
        addAndMakeVisible (*keyBox);
        addAndMakeVisible (*scaleBox);
    }
    if (spec.viz == VizKind::shifter) { bitSwitch = std::make_unique<ToggleSwitch> (p, shifter_bitMode, spec.accent, "8-Bit Mode"); addAndMakeVisible (*bitSwitch); }
    if (spec.viz == VizKind::delayTaps) { divisionBox = std::make_unique<ChoiceBox> (p, delay_division); addAndMakeVisible (*divisionBox); }
    addAndMakeVisible (knob);
    addAndMakeVisible (viz);
    expand.framed = false;
    expand.onClick = [this] { host.openDrawer (specIndex); };
    addAndMakeVisible (expand);
    setTitle (spec.title);
    refresh();
}

bool ModuleCard::isOn() const { return spec.onParam < 0 || proc.get (spec.onParam) > 0.5f; }

void ModuleCard::refresh()
{
    const bool on = isOn();
    const bool locked = proc.isModuleLocked (spec.module);
    const bool expanded = host.openDrawerIndex() == specIndex;
    if (on != lastOn || locked != lastLocked || expanded != lastExpanded)
    {
        lastOn = on;
        lastLocked = locked;
        lastExpanded = expanded;
        knob.setActive (on);
        viz.setActive (on);
        expand.setIcon (expanded ? Icon::chevronUp : Icon::chevronDown);
        repaint();
    }
    if (onSwitch) onSwitch->refresh();
    if (bitSwitch) bitSwitch->refresh();
    if (keyBox) { keyBox->refresh(); scaleBox->refresh(); }
    if (divisionBox) divisionBox->refresh();
    knob.refresh();
    if (isVisible()) viz.tick();
}

void ModuleCard::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    const bool expanded = host.openDrawerIndex() == specIndex;
    drawPanel (g, b, 12.0f, col::panel, expanded ? col::accent.withAlpha (0.5f) : isMouseOver (true) ? col::borderStrong : col::borderSubtle);
    if (expanded)
    {
        g.setColour (col::accent.withAlpha (0.25f));
        g.drawRoundedRectangle (b.expanded (1.0f), 13.0f, 1.0f);
    }
    auto title = b.reduced (12.0f, 10.0f).removeFromTop (16.0f);
    const auto tc = ! isOn() ? col::text2 : (spec.accent == col::accent ? col::text : spec.accent);
    g.setColour (tc);
    g.setFont (Fonts::ui (11.0f, Fonts::bold, 0.08f));
    g.drawText (juce::String (spec.title).toUpperCase(), title, juce::Justification::centredLeft, false);
    if (lastLocked)
    {
        const float tw = juce::GlyphArrangement::getStringWidth (Fonts::ui (11.0f, Fonts::bold, 0.08f), juce::String (spec.title).toUpperCase());
        drawIcon (g, Icon::lock, { title.getX() + tw + 6.0f, title.getCentreY() - 5.5f, 11.0f, 11.0f }, col::warning);
    }
    if (spec.viz == VizKind::pitchTrace && keyBox != nullptr)
    {
        drawMicroLabel (g, "Key", keyBox->getBounds().toFloat().withX (b.getX() + 12.0f).withWidth (40.0f), col::text3, juce::Justification::centredLeft, 9.5f);
        drawMicroLabel (g, "Scale", scaleBox->getBounds().toFloat().withX (b.getX() + 12.0f).withWidth (40.0f), col::text3, juce::Justification::centredLeft, 9.5f);
    }
    if (divisionBox != nullptr)
        drawMicroLabel (g, "Time", divisionBox->getBounds().toFloat().withX (b.getX() + 12.0f).withWidth (40.0f), col::text3, juce::Justification::centredLeft, 9.5f);
}

void ModuleCard::paintOverChildren (juce::Graphics& g)
{
    if (! isOn())
    {
        g.setColour (col::charcoal.withAlpha (0.35f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f).withTrimmedTop (32.0f), 12.0f);
    }
}

void ModuleCard::resized()
{
    auto b = getLocalBounds().reduced (12, 10);
    auto head = b.removeFromTop (16);
    if (onSwitch) onSwitch->setBounds (head.removeFromRight (34));
    b.removeFromTop (6);
    auto bottom = b.removeFromBottom (28);
    expand.setBounds (bottom.removeFromRight (18).withSizeKeepingCentre (18, 18).translated (6, 8));
    viz.setBounds (bottom.withTrimmedRight (2).withHeight (24).translated (0, 2));
    b.removeFromBottom (4);
    if (keyBox)
    {
        auto row = b.removeFromTop (22);
        keyBox->setBounds (row.withTrimmedLeft (44));
        b.removeFromTop (4);
        row = b.removeFromTop (22);
        scaleBox->setBounds (row.withTrimmedLeft (44));
        b.removeFromTop (6);
    }
    if (bitSwitch) { bitSwitch->setBounds (b.removeFromTop (18)); b.removeFromTop (6); }
    if (divisionBox) { divisionBox->setBounds (b.removeFromTop (22).withTrimmedLeft (44)); b.removeFromTop (6); }
    knob.setBounds (b);
}

void ModuleCard::mouseUp (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        m.addSectionHeader (spec.title);
        m.addItem (1, "Open details");
        m.addItem (2, proc.isModuleLocked (spec.module) ? "Unlock module" : "Lock module (presets and Match keep it)");
        m.addItem (3, "Copy settings");
        m.addItem (4, "Paste settings", proc.hasClipboard (spec.module));
        m.addItem (5, "Reset to the loaded preset");
        juce::Component::SafePointer<ModuleCard> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r)
        {
            if (safe == nullptr) return;
            auto& pr = safe->proc;
            const juce::String mod = safe->spec.module;
            if (r == 1) safe->host.openDrawer (safe->specIndex);
            else if (r == 2) pr.setModuleLocked (mod, ! pr.isModuleLocked (mod));
            else if (r == 3) pr.copyModule (mod);
            else if (r == 4) pr.pasteModule (mod);
            else if (r == 5) pr.resetModule (mod);
        });
        return;
    }
    if (e.mouseWasClicked()) host.openDrawer (specIndex);
}

//==============================================================================
Drawer::Drawer (VocalMatcherProcessor& p, EditorHost& h, int si) : proc (p), host (h), specIndex (si), spec (moduleSpecs()[(size_t) si])
{
    for (int idx : spec.drawerKnobs)
    {
        auto* k = knobs.add (new Knob (p, idx, spec.accent, Knob::Style::drawer));
        addAndMakeVisible (k);
    }
    auto addToggle = [&] (int idx, const juce::String& text)
    {
        auto* t = toggles.add (new ToggleSwitch (p, idx, spec.accent, text));
        t->switchFirst = true;
        addAndMakeVisible (t);
    };
    auto addChoice = [&] (int idx, const juce::String& text)
    {
        auto* c = choices.add (new ChoiceBox (p, idx));
        choiceLabels.add (text);
        addAndMakeVisible (c);
    };
    if (spec.onParam >= 0) addToggle (spec.onParam, "Enabled");
    switch (spec.viz)
    {
        case VizKind::satCurve: addChoice (sat_character, "Character"); break;
        case VizKind::compGr: addToggle (gate_on, "Noise Gate"); break;
        case VizKind::pitchTrace:
            addChoice (autotune_key, "Key");
            addChoice (autotune_scale, "Scale");
            addToggle (autotune_formantPreserve, "Formant Preserve");
            notes = std::make_unique<NoteGrid> (p);
            addAndMakeVisible (*notes);
            break;
        case VizKind::shifter:
            addToggle (shifter_bitMode, "8-Bit Mode");
            addToggle (shifter_wobble, "Auto-Wobble");
            addChoice (shifter_character, "8-Bit Character");
            break;
        case VizKind::delayTaps: addChoice (delay_division, "Time"); break;
        default: break;
    }
    for (auto* b : { &lock, &copy, &paste, &reset, &close }) { b->framed = false; addAndMakeVisible (b); }
    lock.setClickingTogglesState (false);
    lock.onClick = [this] { proc.setModuleLocked (spec.module, ! proc.isModuleLocked (spec.module)); refresh(); };
    copy.onClick = [this] { proc.copyModule (spec.module); refresh(); };
    paste.onClick = [this] { proc.pasteModule (spec.module); };
    reset.onClick = [this] { proc.resetModule (spec.module); };
    close.onClick = [this] { host.closeDrawer(); };
    if (juce::String (spec.module) == "global")
        lock.setTooltip ("Lock Width and Output: presets and Match will not change them");
    setWantsKeyboardFocus (false);
    refresh();
}

void Drawer::refresh()
{
    for (auto* k : knobs) k->refresh();
    for (auto* t : toggles) t->refresh();
    for (auto* c : choices) c->refresh();
    if (notes) notes->refresh();
    const bool locked = proc.isModuleLocked (spec.module);
    lock.setIcon (locked ? Icon::lock : Icon::unlock);
    lock.setToggleState (locked, juce::dontSendNotification);
    lock.setHighlight (col::warning);
    paste.setEnabled (proc.hasClipboard (spec.module));
    const bool on = spec.onParam < 0 || proc.get (spec.onParam) > 0.5f;
    const bool gateOn = proc.get (gate_on) > 0.5f;
    for (int i = 0; i < knobs.size(); ++i)
    {
        const int idx = spec.drawerKnobs[(size_t) i];
        knobs[i]->setActive (idx == gate_threshold || idx == gate_range || idx == gate_release ? gateOn : on);
    }

    juce::String line;
    if (spec.viz == VizKind::delayTaps || spec.viz == VizKind::output)
    {
        const double host = proc.getHostTempo();
        line = host > 0 ? "Host tempo " + juce::String (host, 1) + " BPM is used for the delay (the Tempo knob is ignored while the host sends tempo)."
                        : "No host tempo: the delay uses the Tempo knob (" + juce::String (proc.get (global_tempo), 1) + " BPM).";
    }
    else if (spec.viz == VizKind::pitchTrace)
        line = "Key and Scale belong to your song: presets never change them. Match may set them from the reference (estimate).";
    else if (spec.viz == VizKind::shifter)
        line = "Pitch and formant shift run in real time (PSOLA). Formant Preserve on the Auto-Tune keeps the voice character.";
    if (line != infoLine) { infoLine = line; repaint(); }
}

void Drawer::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    juce::Path p;
    p.addRoundedRectangle (b.reduced (1.0f), 12.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.6f), 30, { 0, -6 }).drawForPath (g, p);
    g.setColour (col::panelHi);
    g.fillPath (p);
    g.setColour (col::borderStrong);
    g.strokePath (p, juce::PathStrokeType (1.0f));
    auto head = b.reduced (20.0f, 0.0f).removeFromTop (44.0f);
    g.setColour (spec.accent == col::accent ? col::text : spec.accent);
    g.setFont (Fonts::ui (12.0f, Fonts::bold, 0.06f));
    g.drawText (juce::String (spec.title).toUpperCase() + juce::String (L" \u2014 DETAILS"), head, juce::Justification::centredLeft, false);
    for (int i = 0; i < choices.size(); ++i)
        drawMicroLabel (g, choiceLabels[i], choices[i]->getBounds().toFloat().translated (0.0f, -15.0f).withHeight (13.0f), col::text2, juce::Justification::centredLeft, 9.5f);
    if (notes) drawMicroLabel (g, "Allowed notes", notes->getBounds().toFloat().translated (0.0f, -15.0f).withHeight (13.0f), col::text2, juce::Justification::centredLeft, 9.5f);
    if (infoLine.isNotEmpty())
    {
        g.setColour (col::text3);
        g.setFont (Fonts::ui (11.5f));
        g.drawText (infoLine, b.reduced (20.0f, 10.0f).removeFromBottom (16.0f), juce::Justification::centredLeft, true);
    }
}

int Drawer::preferredHeight() const { return spec.drawerKnobs.size() > 10 ? 332 : 240; }

void Drawer::resized()
{
    auto b = getLocalBounds().reduced (20, 0);
    auto head = b.removeFromTop (44);
    close.setBounds (head.removeFromRight (28).withSizeKeepingCentre (28, 28));
    head.removeFromRight (8);
    for (auto* btn : { &reset, &paste, &copy, &lock })
    {
        btn->setBounds (head.removeFromRight (28).withSizeKeepingCentre (28, 28));
        head.removeFromRight (2);
    }
    b.removeFromBottom (30);
    // knobs: one row, or two rows for long modules (EQ)
    const int n = knobs.size();
    const int rows = n > 10 ? 2 : 1;
    const int perRow = (n + rows - 1) / rows;
    const int kw = juce::jmin (110, b.getWidth() / juce::jmax (1, perRow));
    for (int r = 0; r < rows; ++r)
    {
        auto row = b.removeFromTop (92);
        const int first = r * perRow, count = juce::jmin (perRow, n - first);
        int x = row.getCentreX() - kw * count / 2;
        for (int i = first; i < first + count; ++i) { knobs[i]->setBounds (x, row.getY(), kw, row.getHeight()); x += kw; }
    }
    // extras row
    b.removeFromTop (20);
    auto extras = b.removeFromTop (26);
    const int items = toggles.size() + choices.size() + (notes ? 1 : 0);
    if (items == 0) return;
    const int noteW = notes ? 300 : 0, choiceW = 140, gap = 22;
    int total = choices.size() * choiceW + noteW + (items - 1) * gap;
    for (auto* t : toggles) total += t->preferredWidth();
    int ex = extras.getCentreX() - total / 2;
    for (auto* t : toggles)
    {
        t->setBounds (ex, extras.getY() + 2, t->preferredWidth(), 22);
        ex += t->preferredWidth() + gap;
    }
    for (auto* c : choices) { c->setBounds (ex, extras.getY(), choiceW, 24); ex += choiceW + gap; }
    if (notes) notes->setBounds (ex, extras.getY(), noteW, 24);
}

//==============================================================================
AnalysisCard::AnalysisCard (VocalMatcherProcessor& p, EditorHost& h, Source s) : proc (p), host (h), source (s)
{
    load.setTooltip ("Load an audio file (WAV, AIFF, FLAC, MP3, M4A) - or drop one here. The first 60 s are analysed.");
    load.onClick = [this] { host.chooseSourceFile (source); };
    addAndMakeVisible (load);
    if (source == Source::target)
    {
        learn.setTooltip ("Learn your vocal from the audio playing through this plug-in. Press, play 10-60 s of the vocal, press Stop.");
        learn.onClick = [this] { if (proc.isLearning()) proc.stopLearning(); else proc.startLearning(); };
        addAndMakeVisible (learn);
    }
    clear.framed = false;
    clear.onClick = [this] { proc.clearSource (source); };
    addChildComponent (clear);
    refresh();
}

void AnalysisCard::refresh()
{
    const auto& s = proc.getSource (source);
    const bool learning = source == Source::target && proc.isLearning();
    juce::String sig;
    sig << (int) s.loaded << (int) s.analysing << (int) s.hasAudio << s.name << s.error << (int) learning << (learning ? juce::String (proc.learnedSeconds(), 1) : juce::String())
        << (source == Source::target ? juce::String ((int) proc.getSource (Source::reference).loaded) : juce::String());
    if (sig == lastSig) return;
    lastSig = sig;
    learn.setButtonText (learning ? "Stop" : "Learn");
    learn.setToggleState (learning, juce::dontSendNotification);
    clear.setVisible (s.loaded && ! learning);
    repaint();
}

void AnalysisCard::resized()
{
    auto b = getLocalBounds().reduced (1);
    auto head = b.removeFromTop (38).reduced (12, 7);
    clear.setBounds (head.removeFromRight (24).withSizeKeepingCentre (22, 22));
    head.removeFromRight (4);
    load.setBounds (head.removeFromRight (58));
    if (source == Source::target)
    {
        head.removeFromRight (6);
        learn.setBounds (head.removeFromRight (62));
    }
    well = b.reduced (12, 0).removeFromTop (b.getHeight() - 50).toFloat().translated (0, 2);
}

void AnalysisCard::paint (juce::Graphics& g)
{
    const bool isRef = source == Source::reference;
    const auto accent = isRef ? col::ref : col::target;
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    drawPanel (g, b, 12.0f, col::panel, dragOver ? accent : col::borderSubtle);
    // header
    auto head = b.removeFromTop (38.0f);
    g.setColour (col::borderSubtle);
    g.drawHorizontalLine ((int) head.getBottom(), b.getX(), b.getRight());
    const auto& s = proc.getSource (source);
    auto ht = head.reduced (14.0f, 0.0f);
    g.setColour (accent);
    g.fillEllipse (ht.getX(), ht.getCentreY() - 3.0f, 6.0f, 6.0f);
    juce::DropShadow (accent.withAlpha (0.6f), 6, {}).drawForRectangle (g, juce::Rectangle<int> ((int) ht.getX(), (int) ht.getCentreY() - 3, 6, 6));
    drawMicroLabel (g, isRef ? "Reference Vocal" : "Your Vocal", ht.withTrimmedLeft (14.0f), col::text2);

    // spectrum well
    g.setColour (col::inset);
    g.fillRoundedRectangle (well, 8.0f);
    g.setColour (col::borderSubtle);
    g.drawRoundedRectangle (well.reduced (0.5f), 8.0f, 1.0f);
    auto plot = well.reduced (8.0f, 8.0f).withTrimmedBottom (8.0f);
    const bool learning = ! isRef && proc.isLearning();

    auto drawBars = [&] (const SourceInfo& info, juce::Colour c, bool outline)
    {
        const int n = 56;
        const float bw = plot.getWidth() / (float) n;
        float mx = -200.0f;
        for (float d : info.displayDb) mx = juce::jmax (mx, d);
        for (int i = 0; i < n; ++i)
        {
            const float rel = juce::jlimit (0.0f, 1.0f, (info.displayDb[(size_t) i] - (mx - 48.0f)) / 48.0f);
            const float h = juce::jmax (2.0f, rel * plot.getHeight());
            auto bar = juce::Rectangle<float> (plot.getX() + i * bw + bw * 0.18f, plot.getBottom() - h, bw * 0.64f, h);
            if (outline)
            {
                g.setColour (c.withAlpha (0.55f));
                g.fillRect (bar.withHeight (1.5f));
            }
            else
            {
                g.setGradientFill (juce::ColourGradient (c.withAlpha (0.95f), 0, bar.getY(), c.withAlpha (0.25f), 0, plot.getBottom(), false));
                g.fillRoundedRectangle (bar, 1.5f);
            }
        }
    };

    if (s.loaded)
    {
        drawBars (s, accent, false);
        if (! isRef && proc.getSource (Source::reference).loaded) drawBars (proc.getSource (Source::reference), col::ref, true);
    }
    // axis
    g.setFont (Fonts::mono (9.5f));
    g.setColour (col::text3);
    for (auto [f, t] : { std::pair<double, const char*> { 20.0, "20" }, { 100.0, "100" }, { 1000.0, "1k" }, { 10000.0, "10k" } })
    {
        const float x = plot.getX() + plot.getWidth() * (float) (std::log (f / 30.0) / std::log (16000.0 / 30.0));
        g.drawText (t, juce::Rectangle<float> (juce::jmax (plot.getX(), x - 2.0f), well.getBottom() - 14.0f, 30.0f, 12.0f), juce::Justification::centredLeft, false);
    }
    // overlay text
    auto msgArea = well.reduced (14.0f, 10.0f);
    if (learning)
    {
        g.setColour (col::danger);
        g.fillEllipse (msgArea.getX(), msgArea.getY() + 3.0f, 8.0f, 8.0f);
        g.setColour (col::text);
        g.setFont (Fonts::ui (12.5f, Fonts::semibold));
        g.drawText ("Learning from playback  " + juce::String (proc.learnedSeconds(), 1) + " s", msgArea.withTrimmedLeft (14.0f).removeFromTop (14.0f), juce::Justification::centredLeft, false);
    }
    else if (s.analysing)
    {
        g.setColour (col::text);
        g.setFont (Fonts::ui (12.5f, Fonts::semibold));
        g.drawText ("Analysing...", msgArea, juce::Justification::centred, false);
    }
    else if (s.error.isNotEmpty() && ! s.loaded)
    {
        g.setColour (col::danger);
        g.setFont (Fonts::ui (12.0f));
        g.drawFittedText (s.error, msgArea.toNearestInt(), juce::Justification::centred, 3);
    }
    else if (! s.loaded)
    {
        g.setColour (col::text3);
        g.setFont (Fonts::ui (12.5f));
        g.drawFittedText (isRef ? "Drop the vocal you want to sound like, or click Load"
                                : "Drop your own vocal, click Load, or Learn it from playback",
                          msgArea.toNearestInt(), juce::Justification::centred, 2);
    }
    else
    {
        g.setColour (col::text2);
        g.setFont (Fonts::ui (11.5f, Fonts::semibold));
        g.drawText (s.name, msgArea.removeFromTop (14.0f), juce::Justification::centredLeft, true);
        if (! s.hasAudio)
        {
            g.setColour (col::warning);
            g.setFont (Fonts::ui (11.0f));
            g.drawText ("File not found - load it again to match", msgArea.removeFromTop (14.0f), juce::Justification::centredLeft, true);
        }
    }

    // stats
    auto stats = b.removeFromBottom (46.0f).reduced (14.0f, 6.0f);
    const float w = stats.getWidth() / 4.0f;
    const juce::String vals[4] = {
        s.loaded ? juce::String (s.rmsDb, 1) + " dB" : juce::String ("-"),
        s.loaded ? juce::String (s.crestDb, 1) + " dB" : juce::String ("-"),
        s.loaded ? (s.lufsFinite ? juce::String (s.lufs, 1) : juce::String ("-inf")) : juce::String ("-"),
        s.loaded && s.keyText.isNotEmpty() ? s.keyText.upToFirstOccurrenceOf (" (", false, false) : juce::String ("-")
    };
    const char* labels[4] = { "RMS", "Crest", "LUFS", "Key" };
    for (int i = 0; i < 4; ++i)
    {
        auto cell = stats.withX (stats.getX() + w * i).withWidth (w);
        drawMicroLabel (g, labels[i], cell.removeFromTop (16.0f), col::text3, juce::Justification::centred, 9.5f);
        g.setColour (col::text);
        g.setFont (Fonts::mono (12.5f, true));
        g.drawText (vals[i], cell, juce::Justification::centredTop, false);
    }
}

bool AnalysisCard::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg;caf")) return true;
    return false;
}

void AnalysisCard::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    for (auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg;caf"))
        {
            proc.loadSourceFile (source, juce::File (f));
            break;
        }
    repaint();
}

//==============================================================================
Header::Header (VocalMatcherProcessor& p, EditorHost& h) : proc (p), host (h)
{
    undo.onClick = [this] { proc.undo(); };
    redo.onClick = [this] { proc.redo(); };
    prev.onClick = [this] { proc.stepPreset (-1); };
    next.onClick = [this] { proc.stepPreset (1); };
    presetPill.onClick = [this] { host.showPresetMenu (presetPill); };
    presetPill.setTooltip ("Choose a preset");
    presetPill.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    fav.framed = false;
    fav.setHighlight (col::warning);
    fav.onClick = [this] { proc.toggleFavourite (proc.preset.id); refresh(); };
    for (int v = 0; v < 3; ++v)
    {
        varBtn[v].setTooltip (juce::String ("Load the ") + kVariantNames[v] + " version of this preset");
        varBtn[v].onClick = [this, v] { proc.setVariant (v); };
        addAndMakeVisible (varBtn[v]);
    }
    bypass.setHighlight (col::danger);
    bypass.onClick = [this] { proc.setOne (global_bypass, proc.get (global_bypass) > 0.5f ? 0.0f : 1.0f); refresh(); };
    gear.onClick = [this] { host.showSettingsMenu (gear); };
    info.onClick = [this] { host.showInfo(); };
    for (juce::Component* c : std::initializer_list<juce::Component*> { &undo, &redo, &prev, &presetPill, &fav, &next, &bypass, &gear, &info }) addAndMakeVisible (c);
    refresh();
}

void Header::refresh()
{
    juce::String sig;
    sig << proc.preset.id << proc.preset.name << (int) proc.preset.dirty << proc.preset.variant << (int) proc.preset.user << (int) proc.canUndo() << (int) proc.canRedo()
        << proc.undoName() << proc.redoName() << (int) (proc.get (global_bypass) > 0.5f) << (int) proc.isFavourite (proc.preset.id);
    if (sig == lastSig) return;
    lastSig = sig;
    undo.setEnabled (proc.canUndo());
    redo.setEnabled (proc.canRedo());
    undo.setTooltip (proc.canUndo() ? "Undo " + proc.undoName() + " (Cmd/Ctrl+Z)" : juce::String ("Nothing to undo"));
    redo.setTooltip (proc.canRedo() ? "Redo " + proc.redoName() + " (Cmd/Ctrl+Shift+Z)" : juce::String ("Nothing to redo"));
    presetPill.setButtonText (proc.preset.name.isEmpty() ? juce::String ("No preset") : proc.preset.name + (proc.preset.dirty ? " *" : ""));
    fav.setVisible (proc.preset.id.isNotEmpty());
    fav.setIcon (proc.isFavourite (proc.preset.id) ? Icon::starFilled : Icon::star);
    fav.setToggleState (proc.isFavourite (proc.preset.id), juce::dontSendNotification);
    for (int v = 0; v < 3; ++v)
    {
        varBtn[v].setEnabled (! proc.preset.user && proc.preset.id.isNotEmpty());
        varBtn[v].setToggleState (! proc.preset.user && proc.preset.variant == v, juce::dontSendNotification);
    }
    const bool byp = proc.get (global_bypass) > 0.5f;
    bypass.setToggleState (byp, juce::dontSendNotification);
    repaint();
}

void Header::resized()
{
    auto b = getLocalBounds().reduced (20, 12);
    b.removeFromLeft (190);   // brand
    info.setBounds (b.removeFromRight (32));
    b.removeFromRight (6);
    gear.setBounds (b.removeFromRight (32));
    b.removeFromRight (6);
    bypass.setBounds (b.removeFromRight (32));
    b.removeFromRight (16);
    auto seg = b.removeFromRight (240);
    variantArea = seg.toFloat();
    auto segIn = seg.reduced (3);
    const int w = segIn.getWidth() / 3;
    for (int v = 0; v < 3; ++v) varBtn[v].setBounds (segIn.removeFromLeft (w));
    b.removeFromRight (12);
    next.setBounds (b.removeFromRight (28));
    b.removeFromRight (4);
    auto pill = b.removeFromRight (232);
    presetPill.setBounds (pill);
    fav.setBounds (pill.removeFromRight (30).withSizeKeepingCentre (22, 22).translated (-4, 0));
    b.removeFromRight (4);
    prev.setBounds (b.removeFromRight (28));
    b.removeFromRight (14);
    redo.setBounds (b.removeFromRight (32));
    b.removeFromRight (4);
    undo.setBounds (b.removeFromRight (32));
}

void Header::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (col::borderSubtle);
    g.drawHorizontalLine ((int) b.getBottom() - 1, 0.0f, b.getRight());
    // brand glyph: three bars
    const float gx = 22.0f, cy = b.getCentreY();
    const float heights[3] = { 10.0f, 18.0f, 13.0f };
    for (int i = 0; i < 3; ++i)
    {
        auto bar = juce::Rectangle<float> (gx + i * 6.0f, cy - heights[i] * 0.5f, 3.0f, heights[i]);
        g.setGradientFill (juce::ColourGradient (col::accent400, 0, bar.getY(), col::accent600, 0, bar.getBottom(), false));
        g.fillRoundedRectangle (bar, 1.5f);
    }
    auto word = juce::Rectangle<float> (gx + 26.0f, 0.0f, 170.0f, b.getHeight());
    const auto f = Fonts::ui (17.0f, Fonts::bold, -0.01f);
    g.setFont (f);
    g.setColour (col::text);
    g.drawText ("VOCAL", word, juce::Justification::centredLeft, false);
    const float vw = juce::GlyphArrangement::getStringWidth (f, "VOCAL ");
    g.setColour (col::accent);
    g.drawText ("MATCHER", word.withTrimmedLeft (vw), juce::Justification::centredLeft, false);
    // variant segment background
    g.setColour (col::inset);
    g.fillRoundedRectangle (variantArea, 9.0f);
    g.setColour (col::borderSubtle);
    g.drawRoundedRectangle (variantArea.reduced (0.5f), 9.0f, 1.0f);
    if (proc.get (global_bypass) > 0.5f)
    {
        g.setColour (col::danger);
        g.setFont (Fonts::micro (10.0f));
        g.drawText ("BYPASSED", bypass.getBounds().toFloat().translated (-70.0f, 0.0f).withWidth (64.0f), juce::Justification::centredRight, false);
    }
}

//==============================================================================
void MatchButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (8.0f);
    const bool busy = proc.isMatching() && proc.isAutoMixRunning() == isAutoMix;
    const bool en = isEnabled() || busy;
    const juce::Colour c400 = isAutoMix ? juce::Colour (0xff9b85ff) : col::accent400, c600 = isAutoMix ? juce::Colour (0xff6346e0) : col::accent600;
    juce::Path p;
    p.addRoundedRectangle (r, 14.0f);
    if (en) juce::DropShadow ((isAutoMix ? col::target : col::accent).withAlpha (over ? 0.6f : 0.45f), over ? 26 : 20, { 0, 4 }).drawForPath (g, p);
    if (en)
    {
        auto top = over ? c400.brighter (0.1f) : c400;
        g.setGradientFill (juce::ColourGradient (down ? c600 : top, 0, r.getY(), c600, 0, r.getBottom(), false));
    }
    else g.setColour (col::panelHi);
    g.fillPath (p);
    if (busy)
    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (p);
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.fillRect (r.withWidth (r.getWidth() * proc.matchProgress()));
    }
    g.setColour (en ? juce::Colours::white.withAlpha (0.12f) : col::borderStrong);
    g.strokePath (p, juce::PathStrokeType (1.0f));
    g.setColour (en ? juce::Colours::white : col::text3);
    if (busy)
    {
        g.setFont (Fonts::ui (isAutoMix ? 13.0f : 15.0f, Fonts::bold, 0.12f));
        g.drawText ((isAutoMix ? "MIXING  " : "MATCHING  ") + juce::String (juce::roundToInt (proc.matchProgress() * 100.0f)) + "%", r.withTrimmedBottom (14.0f), juce::Justification::centred, false);
        g.setFont (Fonts::ui (10.0f));
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.drawFittedText (isAutoMix ? juce::String ("click to cancel") : proc.matchLabel() + "  -  click to cancel",
                          r.withTrimmedTop (r.getHeight() * 0.52f).reduced (6.0f, 0.0f).toNearestInt(), juce::Justification::centredTop, 1);
    }
    else
    {
        g.setFont (Fonts::ui (isAutoMix ? 14.0f : 16.0f, Fonts::bold, 0.12f));
        g.drawText (isAutoMix ? "AUTO MIX" : "MATCH", r, juce::Justification::centred, false);
    }
}

MatchBar::MatchBar (VocalMatcherProcessor& p, EditorHost& h) : proc (p), host (h), match (p), autoMix (p, true), intensity (p, global_intensity)
{
    match.onClick = [this]
    {
        if (proc.isMatching()) { if (! proc.isAutoMixRunning()) proc.cancelMatch(); }
        else proc.startMatch();
    };
    autoMix.onClick = [this]
    {
        if (proc.isMatching()) { if (proc.isAutoMixRunning()) proc.cancelMatch(); }
        else { proc.startAutoMix(); host.openAutoMixPanel(); }
    };
    autoMixOptions.framed = false;
    autoMixOptions.onClick = [this] { if (host.isAutoMixPanelOpen()) host.closeAutoMixPanel(); else host.openAutoMixPanel(); };
    intensity.setTooltip ("How far the last Match or Auto Mix moves your settings from where they were before (re-blends live). Double-click: 60%.");
    intensity.onUserChange = [this] { proc.applyIntensity(); };
    addAndMakeVisible (match);
    addAndMakeVisible (autoMix);
    addAndMakeVisible (autoMixOptions);
    addAndMakeVisible (intensity);
    for (int s = 0; s < 4; ++s)
    {
        slots[s].setAccent (col::accent);
        slots[s].setTooltip (juce::String ("Settings slot ") + "ABCD"[s] + ". Click to switch (every setting except bypass and intensity). Right-click to copy the current slot here.");
        slots[s].onClick = [this, s]
        {
            if (popupClick) { popupClick = false; return; }
            proc.switchSlot (s);
            refresh();
        };
        slots[s].addMouseListener (this, false);
        addAndMakeVisible (slots[s]);
    }
    refresh();
}

void MatchBar::mouseDown (const juce::MouseEvent& e)
{
    if (e.eventComponent == this && qualityArea.contains (e.position) && proc.getLastMatch().valid && proc.getLastMatch().referenceOnly)
    {
        host.showReferencePresetNotes();
        return;
    }
    for (int s = 0; s < 4; ++s)
        if (e.eventComponent == &slots[s] && e.mods.isPopupMenu())
        {
            popupClick = true;
            slotMenu (s);
        }
}

void MatchBar::slotMenu (int s)
{
    juce::PopupMenu m;
    m.addSectionHeader (juce::String ("Slot ") + "ABCD"[s]);
    m.addItem (1, juce::String ("Copy ") + "ABCD"[proc.getActiveSlot()] + " to " + "ABCD"[s], s != proc.getActiveSlot());
    juce::Component::SafePointer<MatchBar> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&slots[s]), [safe, s] (int r)
    {
        if (safe != nullptr && r == 1) { safe->proc.copyActiveSlotTo (s); safe->refresh(); }
    });
}

void MatchBar::refresh()
{
    intensity.refresh();
    const auto& m = proc.getLastMatch();
    juce::String sig;
    sig << (int) proc.canMatch() << (int) proc.canAutoMix() << (int) proc.isMatching() << (proc.isMatching() ? juce::String (proc.matchProgress(), 2) + proc.matchLabel() : juce::String())
        << (int) m.valid << (int) m.autoMix << (int) m.referenceOnly << (int) proc.matchIsReferenceOnly() << m.qualityAfter << m.qualityBefore << m.lufsAfter << proc.getActiveSlot();
    for (int s = 0; s < 4; ++s) sig << (int) proc.slotUsed (s);
    if (sig == lastSig) return;
    lastSig = sig;
    match.setEnabled (proc.canMatch() || (proc.isMatching() && ! proc.isAutoMixRunning()));
    autoMix.setEnabled (proc.canAutoMix() || proc.isAutoMixRunning());
    autoMix.setTooltip (proc.getSource (Source::target).hasAudio || proc.isAutoMixRunning()
                            ? "Mix your vocal on its own (no reference needed): measures it, sets every unlocked module, checks the result by rendering it. Options: the arrow."
                            : "Load your vocal (or Learn it from playback) first.");
    const auto& ref = proc.getSource (Source::reference);
    const auto& tgt = proc.getSource (Source::target);
    juce::String tip = "Analyse both vocals and set every unlocked module so your vocal moves toward the reference.";
    if (! proc.isMatching())
    {
        if (! ref.hasAudio) tip = "Load a reference vocal first (your own vocal is optional).";
        else if (! tgt.hasAudio)
            tip = "Make a preset from the reference alone: EQ (broad tone), de-esser, compressor, reverb, level, key and hard Auto-Tune are estimated from it, "
                  "with a modelled untreated voice standing in for yours. Estimates - load your vocal too for a real match. Then save it with Presets > Save As.";
    }
    match.setTooltip (tip);
    for (int s = 0; s < 4; ++s)
    {
        slots[s].setToggleState (proc.getActiveSlot() == s, juce::dontSendNotification);
        slots[s].dotMarker = proc.slotUsed (s);
        slots[s].repaint();
    }
    repaint();
}

void MatchBar::resized()
{
    auto b = getLocalBounds().reduced (20, 0);
    qualityArea = b.removeFromLeft (290).toFloat();
    b.removeFromLeft (10);
    auto buttons = b.removeFromLeft (306);
    match.setBounds (buttons.removeFromLeft (180).withSizeKeepingCentre (180, 72));
    buttons.removeFromLeft (4);
    autoMix.setBounds (buttons.withSizeKeepingCentre (buttons.getWidth(), 72));
    autoMixOptions.setBounds (autoMix.getRight() - 32, autoMix.getBottom() - 30, 22, 22);
    b.removeFromLeft (20);
    auto right = b.withSizeKeepingCentre (b.getWidth(), 60);
    auto top = right.removeFromTop (26);
    slotArea = top.removeFromRight (128).toFloat();
    auto sa = slotArea.toNearestInt().reduced (3);
    const int w = sa.getWidth() / 4;
    for (int s = 0; s < 4; ++s) slots[s].setBounds (sa.removeFromLeft (w));
    right.removeFromTop (6);
    intensity.setBounds (right.removeFromTop (26).withTrimmedRight (56).translated (-10, 0).withTrimmedRight (-10));
}

void MatchBar::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    drawPanel (g, b, 12.0f, col::panel, col::borderSubtle);
    // glow behind the button
    auto mb = match.getBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (col::accent.withAlpha (0.10f), mb.getCentreX(), mb.getCentreY(), col::accent.withAlpha (0.0f), mb.getCentreX() + 260.0f, mb.getCentreY(), true));
    g.fillRect (b.reduced (2.0f));

    // quality
    auto q = qualityArea.reduced (2.0f, 16.0f);
    const auto& m = proc.getLastMatch();
    drawMicroLabel (g, m.valid && m.autoMix ? "Auto Mix Result" : m.valid && m.referenceOnly ? "Preset From Reference" : "Match Quality", q.removeFromTop (14.0f), col::text2);
    auto line = q.removeFromTop (34.0f);
    if (m.valid && m.referenceOnly)
    {
        g.setColour (col::text);
        g.setFont (Fonts::mono (26.0f, true));
        const juce::String big = "EST.";
        g.drawText (big, line, juce::Justification::centredLeft, false);
        const float bw = juce::GlyphArrangement::getStringWidth (Fonts::mono (26.0f, true), big);
        g.setColour (col::text3);
        g.setFont (Fonts::ui (11.5f));
        g.drawText (proc.isComparingBefore() ? juce::String ("showing BEFORE") : "no vocal of yours  at " + juce::String (juce::roundToInt (m.intensityAtMatch)) + "%",
                    line.withTrimmedLeft (bw + 8.0f), juce::Justification::centredLeft, false);
        g.setFont (Fonts::ui (11.0f));
        g.drawFittedText ("From " + (m.referenceName.isNotEmpty() ? m.referenceName : juce::String ("the reference")) + " alone  ·  click here for the "
                              + juce::String (m.notes.size()) + " notes and Save As",
                          q.withHeight (30.0f).toNearestInt(), juce::Justification::topLeft, 2);
    }
    else if (m.valid && m.autoMix)
    {
        g.setColour (col::text);
        g.setFont (Fonts::mono (26.0f, true));
        const juce::String big = juce::String (m.lufsAfter, 1);
        g.drawText (big, line, juce::Justification::centredLeft, false);
        const float bw = juce::GlyphArrangement::getStringWidth (Fonts::mono (26.0f, true), big);
        g.setColour (col::text3);
        g.setFont (Fonts::ui (11.5f));
        g.drawText ("LUFS  " + m.styleName + (m.beatName.isNotEmpty() ? " + beat" : "") + (proc.isComparingBefore() ? "  (showing BEFORE)" : "  at " + juce::String (juce::roundToInt (m.intensityAtMatch)) + "%"),
                    line.withTrimmedLeft (bw + 8.0f), juce::Justification::centredLeft, false);
        g.setFont (Fonts::ui (11.0f));
        g.drawFittedText ("Comp " + juce::String (m.compGrAfter, 1) + " dB GR  ·  true peak " + juce::String (m.truePeakAfter, 1) + " dBTP  ·  "
                              + juce::String (m.notes.size()) + " decisions explained (arrow on AUTO MIX)",
                          q.withHeight (30.0f).toNearestInt(), juce::Justification::topLeft, 2);
    }
    else if (m.valid)
    {
        const auto c = m.qualityAfter >= 70 ? col::success : m.qualityAfter >= 40 ? col::warning : col::danger;
        g.setColour (c);
        g.setFont (Fonts::mono (26.0f, true));
        const juce::String big = juce::String (m.qualityAfter) + "%";
        g.drawText (big, line, juce::Justification::centredLeft, false);
        const float bw = juce::GlyphArrangement::getStringWidth (Fonts::mono (26.0f, true), big);
        g.setColour (col::text3);
        g.setFont (Fonts::ui (11.5f));
        g.drawText ("from " + juce::String (m.qualityBefore) + "%  at " + juce::String (juce::roundToInt (m.intensityAtMatch)) + "% intensity",
                    line.withTrimmedLeft (bw + 8.0f), juce::Justification::centredLeft, false);
        // six part bars
        auto bars = q.withHeight (22.0f).translated (0.0f, 2.0f);
        const float w = bars.getWidth() / 6.0f;
        for (int i = 0; i < 6; ++i)
        {
            auto cell = bars.withX (bars.getX() + w * i).withWidth (w - 6.0f);
            auto track = cell.removeFromTop (4.0f);
            g.setColour (col::borderSubtle);
            g.fillRoundedRectangle (track, 2.0f);
            const float v = (float) m.partsAfter[(size_t) i] / 100.0f;
            g.setColour (v >= 0.7f ? col::success : v >= 0.4f ? col::warning : col::danger);
            g.fillRoundedRectangle (track.withWidth (track.getWidth() * v), 2.0f);
            g.setColour (col::text3);
            g.setFont (Fonts::ui (9.0f));
            g.drawText (juce::String (kQualityMetricNames[i]).upToFirstOccurrenceOf (" ", false, false), cell.withTrimmedTop (2.0f), juce::Justification::centredLeft, true);
        }
    }
    else
    {
        g.setColour (col::text3);
        g.setFont (Fonts::mono (26.0f, true));
        g.drawText ("--", line, juce::Justification::centredLeft, false);
        g.setFont (Fonts::ui (11.5f));
        g.drawFittedText ("MATCH copies a reference vocal's sound (your vocal is optional). AUTO MIX mixes your vocal on its own.",
                          q.withHeight (30.0f).toNearestInt(), juce::Justification::topLeft, 2);
    }

    // intensity header + value
    auto ib = intensity.getBounds().toFloat();
    drawMicroLabel (g, "Intensity", juce::Rectangle<float> (ib.getX() + 10.0f, slotArea.getY(), 160.0f, slotArea.getHeight()), col::text2);
    g.setColour (col::text);
    g.setFont (Fonts::mono (13.0f, true));
    g.drawText (juce::String (juce::roundToInt (proc.get (global_intensity))) + "%", juce::Rectangle<float> (ib.getRight() + 4.0f, ib.getY(), 50.0f, ib.getHeight()), juce::Justification::centredLeft, false);
    g.setColour (col::inset);
    g.fillRoundedRectangle (slotArea, slotArea.getHeight() * 0.5f);
    g.setColour (col::borderSubtle);
    g.drawRoundedRectangle (slotArea.reduced (0.5f), slotArea.getHeight() * 0.5f, 1.0f);
}

//==============================================================================
juce::Rectangle<float> ValueSlider::track() const
{
    return getLocalBounds().toFloat().withTrimmedLeft (70.0f).withTrimmedRight (78.0f).withSizeKeepingCentre ((float) getWidth() - 160.0f, 6.0f);
}

void ValueSlider::setFromX (float x)
{
    const auto t = track();
    setValue ((x - t.getX()) / t.getWidth());
    if (onChange) onChange (value);
}

void ValueSlider::paint (juce::Graphics& g)
{
    const auto t = track();
    g.setFont (Fonts::ui (11.0f));
    g.setColour (col::text2);
    g.drawText (left, getLocalBounds().toFloat().withWidth (64.0f), juce::Justification::centredRight, false);
    g.drawText (right, getLocalBounds().toFloat().withTrimmedLeft ((float) getWidth() - 72.0f), juce::Justification::centredLeft, false);
    g.setColour (col::inset);
    g.fillRoundedRectangle (t, 3.0f);
    g.setColour (col::borderSubtle);
    g.drawRoundedRectangle (t, 3.0f, 1.0f);
    auto fill = t.withWidth (t.getWidth() * value);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6346e0), fill.getX(), 0, juce::Colour (0xff9b85ff), fill.getRight(), 0, false));
    g.fillRoundedRectangle (fill, 3.0f);
    const float x = t.getX() + t.getWidth() * value, r = 8.0f;
    g.setColour (juce::Colours::white);
    g.fillEllipse (x - r, t.getCentreY() - r, 2 * r, 2 * r);
    g.setColour (col::target);
    g.drawEllipse (x - r + 1.0f, t.getCentreY() - r + 1.0f, 2 * r - 2.0f, 2 * r - 2.0f, 2.0f);
}

//==============================================================================
AutoMixPanel::AutoMixPanel (VocalMatcherProcessor& p, EditorHost& h) : proc (p), host (h)
{
    for (int i = 0; i < kNumMixStyles; ++i)
    {
        auto* b = styles.add (new PillButton (kMixStyleNames[i], PillButton::Kind::segment));
        b->setAccent (col::target);
        b->onClick = [this, i] { proc.autoMixPrefs.style = i; refresh(); };
        addAndMakeVisible (b);
    }
    character.setTooltip ("Natural: gentle compression, little saturation and presence. Aggressive: more of all three. Double-click: middle.");
    effects.setTooltip ("Amount of reverb, delay and doubler relative to the style's default (middle). Left end: no effects. Double-click: middle.");
    character.onChange = [this] (float v) { proc.autoMixPrefs.character = v; };
    effects.onChange = [this] (float v) { proc.autoMixPrefs.effects = v; };
    addAndMakeVisible (character);
    addAndMakeVisible (effects);
    run.setAccent (col::target);
    run.onClick = [this] { if (! proc.isMatching()) proc.startAutoMix(); else if (proc.isAutoMixRunning()) proc.cancelMatch(); };
    compare.setTooltip ("Switch between the settings from before and after the last Auto Mix / Match (undoable).");
    compare.onClick = [this] { proc.setCompareBefore (! proc.isComparingBefore()); refresh(); };
    undo.setTooltip ("Put back every setting from before the last Auto Mix / Match.");
    undo.onClick = [this] { proc.revertLastMatch(); refresh(); };
    close.framed = false;
    close.onClick = [this] { host.closeAutoMixPanel(); };
    for (juce::Component* c : std::initializer_list<juce::Component*> { &run, &compare, &undo, &close }) addAndMakeVisible (c);
    loadBeat.setTooltip ("Load the instrumental (WAV, AIFF, FLAC, MP3, M4A) or drop it on this panel. Auto Mix then sets your vocal's level, "
                         "presence, low cut and air against the beat and takes the tempo and key from it (estimates).");
    loadBeat.onClick = [this] { host.chooseBeatFile(); };
    tempoSwap.setTooltip ("Tempo estimates can be an octave off (half / double time). Click to use the other one.");
    tempoSwap.onClick = [this] { proc.swapBeatTempo(); refresh(); };
    clearBeat.onClick = [this] { proc.clearBeat(); refresh(); };
    balance.setTooltip ("Vocal loudness relative to the beat's integrated loudness (middle = equal). Double-click: 0 dB.");
    balance.onChange = [this] (float v) { proc.autoMixPrefs.balanceDb = juce::jlimit (-6.0f, 6.0f, (v - 0.5f) * 12.0f); repaint(); };
    for (juce::Component* c : std::initializer_list<juce::Component*> { &loadBeat, &tempoSwap, &clearBeat, &balance }) addAndMakeVisible (c);
    notes.setMultiLine (true, true);
    notes.setReadOnly (true);
    notes.setCaretVisible (false);
    notes.setScrollbarsShown (true);
    notes.setFont (Fonts::ui (12.0f));
    notes.setColour (juce::TextEditor::backgroundColourId, col::inset);
    notes.setColour (juce::TextEditor::outlineColourId, col::borderSubtle);
    notes.setColour (juce::TextEditor::focusedOutlineColourId, col::borderSubtle);
    notes.setColour (juce::TextEditor::textColourId, col::text2);
    addAndMakeVisible (notes);
    refresh();
}

void AutoMixPanel::refresh()
{
    const auto& m = proc.getLastMatch();
    juce::String sig;
    sig << proc.autoMixPrefs.style << (int) proc.isMatching() << (int) proc.isAutoMixRunning() << (int) m.valid << (int) m.autoMix
        << m.notes.size() << m.lufsAfter << (int) proc.isComparingBefore() << (int) proc.canAutoMix();
    const auto& bt = proc.getBeat();
    sig << (int) bt.loaded << (int) bt.analysing << bt.name << bt.bpm << bt.error;
    character.setValue (proc.autoMixPrefs.character);
    effects.setValue (proc.autoMixPrefs.effects);
    balance.setValue (proc.autoMixPrefs.balanceDb / 12.0f + 0.5f);
    if (sig == lastSig) return;
    lastSig = sig;
    loadBeat.setButtonText (bt.loaded ? "Change Beat..." : "Load Beat...");
    loadBeat.setEnabled (! bt.analysing);
    tempoSwap.setVisible (bt.loaded && bt.bpmAlternative > 0);
    tempoSwap.setButtonText (bt.bpmAlternative > bt.bpm ? "x2" : "1/2");
    tempoSwap.setTooltip ("Tempo estimates can be an octave off (half / double time). Click to use " + juce::String (bt.bpmAlternative, 1) + " BPM instead of "
                          + juce::String (bt.bpm, 1) + " BPM. Key: " + (bt.keyText.isNotEmpty() ? bt.keyText : juce::String ("not found")) + ".");
    clearBeat.setVisible (bt.loaded || bt.error.isNotEmpty());
    balance.setEnabled (bt.loaded);
    balance.setAlpha (bt.loaded ? 1.0f : 0.45f);
    for (int i = 0; i < styles.size(); ++i) styles[i]->setToggleState (proc.autoMixPrefs.style == i, juce::dontSendNotification);
    run.setButtonText (proc.isAutoMixRunning() ? "Cancel" : "Run Auto Mix");
    run.setEnabled (proc.canAutoMix() || proc.isAutoMixRunning());
    compare.setButtonText (proc.isComparingBefore() ? "Show After" : "Show Before");
    compare.setEnabled (m.valid && ! proc.isMatching());
    undo.setButtonText (m.valid && ! m.autoMix ? "Undo Match" : "Undo Auto Mix");
    undo.setEnabled (m.valid && ! proc.isMatching());
    juce::String text;
    if (proc.isAutoMixRunning()) text = "Measuring and rendering your vocal...";
    else if (m.valid && m.autoMix) text = "- " + m.notes.joinIntoString ("\n- ");
    else if (bt.loaded && ! proc.getSource (VocalMatcherProcessor::Source::target).hasAudio)
        text = "Beat loaded. Now load your vocal in YOUR VOCAL (or press Learn and play it), then Run Auto Mix.\n\n"
               "With a beat, Auto Mix sets your vocal's loudness relative to the beat (Vocal vs Beat), moves the presence bell to where the beat covers the vocal most, "
               "raises the low cut when the beat has a strong sub, matches the air to the beat, and takes the tempo (delay sync, reverb pre-delay) and key (Auto-Tune) from it. "
               "The beat itself is never processed; suggestions for it are listed here.";
    else if (! proc.getSource (VocalMatcherProcessor::Source::target).hasAudio)
        text = "Load your vocal in YOUR VOCAL (or press Learn and play it), choose a style, then Run Auto Mix.\n\n"
               "Auto Mix measures your recording (noise floor, level, spectrum, resonances, sibilance, dynamics), sets the gate, EQ, de-esser, "
               "compressor, saturation, effects and output level from those measurements, then renders the result and corrects it until the targets are met. "
               "Every change is a normal setting you can edit, lock or undo. Pitch modules are not touched.";
    else text = "Choose a style, then Run Auto Mix. Each decision and the measurement behind it will be listed here.";
    if (notes.getText() != text) notes.setText (text, false);
    repaint();
}

void AutoMixPanel::paint (juce::Graphics& g)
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
    g.drawText ("AUTO MIX", juce::Rectangle<float> (20.0f, 12.0f, 200.0f, 22.0f), juce::Justification::centredLeft, false);
    drawMicroLabel (g, "Style", styleRow.toFloat().withWidth (60.0f).translated (-70.0f, 0.0f), col::text2);
    drawMicroLabel (g, "Character", charRow.toFloat().withWidth (80.0f).translated (-80.0f, 0.0f), col::text2);
    drawMicroLabel (g, "Effects", fxRow.toFloat().withWidth (80.0f).translated (-80.0f, 0.0f), col::text2);
    g.setColour (col::text3);
    g.setFont (Fonts::ui (10.5f));
    g.drawFittedText ("Intensity (match bar) blends the result with your previous settings. Style values are common mixing conventions, not any artist's chain.",
                      juce::Rectangle<int> (20, getHeight() - 40, 440, 30), juce::Justification::topLeft, 2);

    // beat
    const auto& bt = proc.getBeat();
    drawMicroLabel (g, "Beat", beatRow.toFloat().withWidth (60.0f), col::text2);
    juce::String l1, l2;
    if (bt.analysing) { l1 = bt.name.isNotEmpty() ? bt.name : juce::String ("Beat"); l2 = "Analysing tempo, key and loudness..."; }
    else if (bt.loaded)
    {
        l1 = bt.name;
        const juce::String key = bt.keyText.isEmpty() ? juce::String ("key ?") : bt.keyText.upToFirstOccurrenceOf (" (", false, false) + (bt.keyReliable ? "" : "?");
        l2 = "est. " + (bt.tempoConfidence >= 0.3f ? juce::String (bt.bpm, 1) + " BPM" : juce::String ("tempo ?")) + "  ·  " + key + "  ·  " + juce::String (bt.lufs, 1) + " LUFS";
    }
    else if (bt.error.isNotEmpty()) { l1 = "No beat"; l2 = bt.error; }
    else { l1 = "No beat loaded (optional)"; l2 = "Load or drop the instrumental to mix your vocal to it."; }
    g.setColour (bt.loaded ? col::text : col::text2);
    g.setFont (Fonts::ui (12.0f, Fonts::semibold));
    g.drawText (l1, beatText.withHeight (16), juce::Justification::centredLeft, true);
    g.setColour (bt.error.isNotEmpty() && ! bt.loaded ? col::warning : col::text3);
    g.setFont (Fonts::ui (11.0f));
    g.drawText (l2, beatText.withTrimmedTop (17), juce::Justification::centredLeft, true);
    drawMicroLabel (g, "Vocal vs Beat", balanceRow.toFloat().withWidth (100.0f), bt.loaded ? col::text2 : col::text3);
    g.setColour (bt.loaded ? col::text : col::text3);
    g.setFont (Fonts::mono (12.0f, true));
    g.drawText ((proc.autoMixPrefs.balanceDb >= 0 ? "+" : "") + juce::String (proc.autoMixPrefs.balanceDb, 1) + " dB",
                balanceRow.withTrimmedLeft (100).withWidth (64).toFloat(), juce::Justification::centredLeft, false);
    if (dragOver)
    {
        g.setColour (col::target.withAlpha (0.12f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (4.0f), 10.0f);
        g.setColour (col::target);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (4.0f), 10.0f, 2.0f);
    }
}

bool AutoMixPanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg;caf")) return true;
    return false;
}

void AutoMixPanel::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    for (auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg;caf")) { proc.loadBeatFile (juce::File (f)); break; }
    repaint();
}

void AutoMixPanel::resized()
{
    close.setBounds (getWidth() - 48, 12, 28, 28);
    auto left = juce::Rectangle<int> (100, 48, 370, getHeight() - 96);
    styleRow = left.removeFromTop (56);
    {
        auto r = styleRow;
        auto top = r.removeFromTop (26), bottom = r.withTrimmedTop (4).withHeight (26);
        const int w = top.getWidth() / 3;
        for (int i = 0; i < styles.size(); ++i)
            styles[i]->setBounds ((i < 3 ? top : bottom).withX ((i < 3 ? top : bottom).getX() + (i % 3) * w).withWidth (w - 4));
    }
    left.removeFromTop (14);
    charRow = left.removeFromTop (30);
    character.setBounds (charRow.withTrimmedLeft (-10));
    left.removeFromTop (8);
    fxRow = left.removeFromTop (30);
    effects.setBounds (fxRow.withTrimmedLeft (-10));
    left.removeFromTop (16);
    auto btns = left.removeFromTop (30).withX (20).withWidth (450);
    run.setBounds (btns.removeFromLeft (150));
    btns.removeFromLeft (10);
    compare.setBounds (btns.removeFromLeft (130));
    btns.removeFromLeft (10);
    undo.setBounds (btns.removeFromLeft (140));
    // right column: beat, balance, then the notes
    auto right = getLocalBounds().withTrimmedLeft (490).withTrimmedRight (20).withTrimmedTop (48).withTrimmedBottom (20);
    beatRow = right.removeFromTop (34);
    {
        auto r = beatRow.withTrimmedLeft (44);
        clearBeat.setBounds (r.removeFromRight (28).withSizeKeepingCentre (28, 28));
        r.removeFromRight (4);
        tempoSwap.setBounds (r.removeFromRight (48).withSizeKeepingCentre (48, 28));
        r.removeFromRight (8);
        loadBeat.setBounds (r.removeFromLeft (112).withSizeKeepingCentre (112, 28));
        r.removeFromLeft (10);
        beatText = r;
    }
    right.removeFromTop (8);
    balanceRow = right.removeFromTop (26);
    balance.setBounds (balanceRow.withTrimmedLeft (170));
    right.removeFromTop (10);
    notes.setBounds (right);
}

//==============================================================================
PageTabs::PageTabs (VocalMatcherProcessor& p, EditorHost& h) : proc (p), host (h)
{
    voice.setTooltip ("EQ, Comp, De-ess, Sat, Auto-Tune, Shifter");
    space.setTooltip ("Doubler, Chorus, Delay, Reverb, Width, Output");
    voice.onClick = [this] { host.setPage (0); };
    space.onClick = [this] { host.setPage (1); };
    studio.setTooltip ("Recording studio: record takes over a beat, monitor, mix and export (standalone app)");
    studio.setAccent (col::danger);
    studio.onClick = [this] { if (host.isStudioOpen()) host.closeStudio(); else host.openStudio(); };
    addAndMakeVisible (voice);
    addAndMakeVisible (space);
    addChildComponent (studio);
    refresh();
}

void PageTabs::refresh()
{
    voice.setToggleState (proc.uiPage == 0, juce::dontSendNotification);
    space.setToggleState (proc.uiPage == 1, juce::dontSendNotification);
    studio.setVisible (proc.isStudioAvailable());
    studio.setToggleState (host.isStudioOpen(), juce::dontSendNotification);
    const auto& st = proc.getStudio();
    const juce::String text = st.isRecording() ? "STUDIO  REC" : "STUDIO";
    if (studio.getButtonText() != text) studio.setButtonText (text);
}

void PageTabs::resized()
{
    auto b = getLocalBounds().removeFromLeft (180).reduced (3);
    voice.setBounds (b.removeFromLeft (b.getWidth() / 2));
    space.setBounds (b);
    studio.setBounds (getLocalBounds().removeFromRight (120).reduced (3));
}

void PageTabs::paint (juce::Graphics& g)
{
    auto seg = getLocalBounds().removeFromLeft (180).toFloat();
    g.setColour (col::inset);
    g.fillRoundedRectangle (seg, 9.0f);
    g.setColour (col::borderSubtle);
    g.drawRoundedRectangle (seg.reduced (0.5f), 9.0f, 1.0f);
    // module status dots for the hidden page
    if (proc.isStudioAvailable())
    {
        auto st = getLocalBounds().removeFromRight (120).toFloat();
        g.setColour (col::inset);
        g.fillRoundedRectangle (st, 9.0f);
        g.setColour (col::borderSubtle);
        g.drawRoundedRectangle (st.reduced (0.5f), 9.0f, 1.0f);
    }
    auto r = getLocalBounds().toFloat().withTrimmedLeft (196.0f).withTrimmedRight (proc.isStudioAvailable() ? 132.0f : 0.0f);
    g.setFont (Fonts::ui (11.0f));
    juce::String onList;
    for (auto& s : moduleSpecs())
        if (s.onParam >= 0 && proc.get (s.onParam) > 0.5f) onList << (onList.isEmpty() ? "" : "  ·  ") << s.title;
    g.setColour (col::text3);
    g.drawText ("Active: " + (onList.isEmpty() ? juce::String ("none") : onList), r, juce::Justification::centredLeft, true);
}

//==============================================================================
Footer::Footer (VocalMatcherProcessor& p) : proc (p) {}

void Footer::refresh()
{
    auto& m = proc.getEngine().meters;
    inLvl = juce::jmax (m.inPeakDb.load(), inLvl - 1.5f);
    outLvl = juce::jmax (m.outPeakDb.load(), outLvl - 1.5f);
    lim = m.limiterGrDb.load();
    lastStatus = proc.getStatus();
    repaint();
}

void Footer::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (24.0f, 0.0f);
    auto meters = b.removeFromRight (330.0f);
    g.setColour (col::text2);
    g.setFont (Fonts::ui (12.0f));
    g.drawText (lastStatus, b, juce::Justification::centredLeft, true);
    const double lat = 1000.0 * proc.getLatencySamples() / juce::jmax (1.0, proc.getSampleRateHz());
    g.setColour (col::text3);
    g.setFont (Fonts::mono (10.5f));
    g.drawText ("LAT " + juce::String (lat, 1) + " ms", meters.removeFromLeft (90.0f), juce::Justification::centredLeft, false);
    auto meter = [&] (const juce::String& label, float db)
    {
        auto cell = meters.removeFromLeft (120.0f);
        g.setColour (col::text3);
        g.drawText (label, cell.removeFromLeft (30.0f), juce::Justification::centredLeft, false);
        auto bar = cell.withSizeKeepingCentre (cell.getWidth() - 8.0f, 4.0f).withX (cell.getX());
        g.setColour (col::borderSubtle);
        g.fillRoundedRectangle (bar, 2.0f);
        const float n = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        g.setColour (db > -1.0f ? col::danger : db > -6.0f ? col::warning : col::success);
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * n), 2.0f);
    };
    meter ("IN", inLvl);
    meter ("OUT", outLvl);
}

//==============================================================================
InfoOverlay::InfoOverlay()
{
    text.setMultiLine (true, true);
    text.setReadOnly (true);
    text.setCaretVisible (false);
    text.setScrollbarsShown (true);
    text.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    text.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    text.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (text);
    close.framed = false;
    close.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (close);
}

juce::Rectangle<int> InfoOverlay::panelBounds() const { return getLocalBounds().withSizeKeepingCentre (juce::jmin (720, getWidth() - 80), getHeight() - 90); }

void InfoOverlay::setContent (const juce::String& t, const std::vector<std::pair<juce::String, juce::String>>& sections)
{
    title = t;
    text.clear();
    for (auto& [head, body] : sections)
    {
        if (body.trim().isEmpty()) continue;
        text.setFont (Fonts::ui (10.5f, Fonts::semibold, 0.09f));
        text.setColour (juce::TextEditor::textColourId, col::accent400);
        text.insertTextAtCaret (head.toUpperCase() + "\n");
        text.setFont (Fonts::ui (13.0f));
        text.setColour (juce::TextEditor::textColourId, col::text);
        text.insertTextAtCaret (body.trim() + "\n\n");
    }
    text.setCaretPosition (0);
    text.scrollEditorToPositionCaret (0, 0);
    repaint();
}

void InfoOverlay::paint (juce::Graphics& g)
{
    g.fillAll (col::bgVoid.withAlpha (0.72f));
    auto p = panelBounds().toFloat();
    drawPanel (g, p, 14.0f, col::panelHi, col::borderStrong);
    g.setColour (col::text);
    g.setFont (Fonts::ui (16.0f, Fonts::bold));
    g.drawText (title, p.reduced (24.0f, 0.0f).removeFromTop (54.0f), juce::Justification::centredLeft, true);
    g.setColour (col::borderSubtle);
    g.drawHorizontalLine ((int) p.getY() + 54, p.getX() + 1.0f, p.getRight() - 1.0f);
}

void InfoOverlay::resized()
{
    auto p = panelBounds();
    close.setBounds (p.getRight() - 46, p.getY() + 13, 28, 28);
    text.setBounds (p.withTrimmedTop (62).reduced (20, 10));
}

void InfoOverlay::mouseUp (const juce::MouseEvent& e)
{
    if (! panelBounds().contains (e.getPosition()) && onClose) onClose();
}
} // namespace vmui
