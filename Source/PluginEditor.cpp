#include "PluginEditor.h"

namespace Colours
{
    const juce::Colour bg { 0xff15171c }, panel { 0xff1f232b }, accent { 0xff4fc3f7 }, accent2 { 0xffffb74d },
        text { 0xffe6e8ec }, dim { 0xff8a93a3 }, grid { 0xff2c323d };
}

//==============================================================================
float EqCurveView::xForFreq (float f) const
{
    const auto b = getLocalBounds().toFloat().reduced (6.0f);
    return b.getX() + b.getWidth() * std::log (f / 20.0f) / std::log (20000.0f / 20.0f);
}

float EqCurveView::yForDb (float db) const
{
    const auto b = getLocalBounds().toFloat().reduced (6.0f);
    return b.getCentreY() - db / 15.0f * b.getHeight() * 0.5f;
}

void EqCurveView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (Colours::panel);
    g.fillRoundedRectangle (bounds, 6.0f);

    g.setFont (11.0f);
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = xForFreq (f);
        g.setColour (Colours::grid);
        g.drawVerticalLine ((int) x, bounds.getY() + 4, bounds.getBottom() - 4);
        g.setColour (Colours::dim);
        g.drawText (f >= 1000.0f ? juce::String ((int) (f / 1000.0f)) + "k" : juce::String ((int) f),
                    (int) x + 2, (int) bounds.getBottom() - 16, 30, 12, juce::Justification::left);
    }
    for (float db : { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f })
    {
        const float y = yForDb (db);
        g.setColour (std::abs (db) < 0.01f ? Colours::dim.withAlpha (0.6f) : Colours::grid);
        g.drawHorizontalLine ((int) y, bounds.getX() + 4, bounds.getRight() - 4);
        g.setColour (Colours::dim);
        g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), 6, (int) y - 12, 30, 12, juce::Justification::left);
    }

    // Target: what the analysis asked for
    const auto& target = proc.getTargetCurve();
    if ((int) target.size() == VocalAnalyzer::numBands)
    {
        juce::Path p;
        for (int b = 0; b < VocalAnalyzer::numBands; ++b)
        {
            const float f = VocalAnalyzer::bandCentreHz (b);
            const float x = xForFreq (f), y = yForDb (target[(size_t) b]);
            b == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y);
        }
        g.setColour (Colours::accent2.withAlpha (0.8f));
        juce::Path dashed;
        const float dashes[] = { 4.0f, 4.0f };
        juce::PathStrokeType (1.5f).createDashedStroke (dashed, p, dashes, 2);
        g.fillPath (dashed);
    }

    // Actual EQ curve from the current parameters (includes Amount)
    const auto s = proc.getSettingsFromParams();
    std::array<float, kNumEqBands> gains {};
    for (int b = 0; b < kNumEqBands; ++b)
        gains[(size_t) b] = s.eqOn ? s.eqGainDb[(size_t) b] * s.amount : 0.0f;
    juce::Path curve;
    const auto inner = bounds.reduced (6.0f);
    for (int i = 0; i <= 200; ++i)
    {
        const float f = 20.0f * std::pow (1000.0f, (float) i / 200.0f);
        const float x = xForFreq (f), y = yForDb (juce::jlimit (-15.0f, 15.0f, eqResponseDb (gains, f)));
        i == 0 ? curve.startNewSubPath (x, y) : curve.lineTo (x, y);
    }
    juce::Path fill (curve);
    fill.lineTo (inner.getRight(), yForDb (0));
    fill.lineTo (inner.getX(), yForDb (0));
    fill.closeSubPath();
    g.setColour (Colours::accent.withAlpha (0.12f));
    g.fillPath (fill);
    g.setColour (Colours::accent);
    g.strokePath (curve, juce::PathStrokeType (2.0f));

    g.setColour (Colours::dim);
    g.drawText ("dashed = difference to reference   solid = EQ applied", bounds.reduced (10, 6).toNearestInt(),
                juce::Justification::topRight);
}

//==============================================================================
VocalMatcherEditor::VocalMatcherEditor (VocalMatcherProcessor& p)
    : AudioProcessorEditor (&p), proc (p), curve (p)
{
    lnf.setColour (juce::Slider::rotarySliderFillColourId, Colours::accent);
    lnf.setColour (juce::Slider::thumbColourId, Colours::text);
    lnf.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    lnf.setColour (juce::TextButton::buttonColourId, Colours::panel);
    lnf.setColour (juce::TextButton::textColourOffId, Colours::text);
    lnf.setColour (juce::Label::textColourId, Colours::text);
    lnf.setColour (juce::ToggleButton::tickColourId, Colours::accent);
    setLookAndFeel (&lnf);

    for (auto* b : { &loadRefButton, &loadMineButton, &learnButton, &matchButton })
        addAndMakeVisible (b);
    matchButton.setColour (juce::TextButton::buttonColourId, Colours::accent.darker (0.3f));
    matchButton.setColour (juce::TextButton::textColourOffId, juce::Colours::black);

    loadRefButton.onClick = [this] { chooseFile (VocalMatcherProcessor::Slot::reference); };
    loadMineButton.onClick = [this] { chooseFile (VocalMatcherProcessor::Slot::mine); };
    learnButton.onClick = [this]
    {
        if (proc.isLearning())
            proc.stopLearning();
        else
            proc.startLearning();
        refreshInfo();
    };
    matchButton.onClick = [this]
    {
        if (proc.isLearning())
            proc.stopLearning();
        if (! proc.startMatch())
            statusLabel.setText ("Need both: a reference vocal and your vocal (load a file or learn from playback).",
                                 juce::dontSendNotification);
        refreshInfo();
    };

    for (auto* l : { &refLabel, &mineLabel })
    {
        l->setColour (juce::Label::textColourId, Colours::dim);
        addAndMakeVisible (l);
    }
    statusLabel.setColour (juce::Label::textColourId, Colours::accent);
    addAndMakeVisible (statusLabel);
    summaryLabel.setJustificationType (juce::Justification::topLeft);
    summaryLabel.setFont (juce::FontOptions (12.5f));
    summaryLabel.setColour (juce::Label::backgroundColourId, Colours::panel);
    summaryLabel.setBorderSize (juce::BorderSize<int> (10, 12, 10, 12));
    addAndMakeVisible (summaryLabel);
    addAndMakeVisible (curve);

    addKnob (amount, "amount", "Amount");
    addKnob (deThr, "deThr", "Threshold");
    addKnob (deRatio, "deRatio", "Ratio");
    addKnob (compThr, "compThr", "Threshold");
    addKnob (compRatio, "compRatio", "Ratio");
    addKnob (compAtk, "compAtk", "Attack");
    addKnob (compRel, "compRel", "Release");
    addKnob (compMakeup, "compMakeup", "Makeup");
    addKnob (revSize, "revSize", "Size");
    addKnob (revDamp, "revDamp", "Damping");
    addKnob (revWet, "revWet", "Mix");
    addKnob (output, "out", "Output");
    addToggle (eqOn, "eqOn", "MATCH EQ");
    addToggle (deOn, "deOn", "DE-ESSER");
    addToggle (compOn, "compOn", "COMPRESSOR");
    addToggle (revOn, "revOn", "REVERB");

    proc.stateChanged.addChangeListener (this);
    setSize (960, 600);
    refreshInfo();
    startTimerHz (20);
}

VocalMatcherEditor::~VocalMatcherEditor()
{
    proc.stateChanged.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void VocalMatcherEditor::addKnob (Knob& k, const juce::String& paramId, const juce::String& text)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
    k.slider.onValueChange = [this] { curve.repaint(); };
    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::FontOptions (12.0f));
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, k.slider);
}

void VocalMatcherEditor::addToggle (Toggle& t, const juce::String& paramId, const juce::String& text)
{
    t.button.setButtonText (text);
    t.button.onClick = [this] { curve.repaint(); };
    addAndMakeVisible (t.button);
    t.attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, paramId, t.button);
}

void VocalMatcherEditor::chooseFile (VocalMatcherProcessor::Slot slot)
{
    chooser = std::make_unique<juce::FileChooser> (
        slot == VocalMatcherProcessor::Slot::reference ? "Choose a reference vocal" : "Choose your vocal",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.m4a;*.ogg");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this, slot] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f.existsAsFile())
                                  proc.analyseFileAsync (slot, f);
                          });
}

void VocalMatcherEditor::refreshInfo()
{
    refLabel.setText (proc.getReferenceName().isNotEmpty() ? proc.getReferenceName() : "(none loaded)", juce::dontSendNotification);
    if (proc.isLearning())
        mineLabel.setText ("Learning... " + juce::String (proc.learnedSeconds(), 0) + " s heard", juce::dontSendNotification);
    else
        mineLabel.setText (proc.getMineName().isNotEmpty() ? proc.getMineName() : "(none yet)", juce::dontSendNotification);
    learnButton.setButtonText (proc.isLearning() ? "Stop Learning" : "Learn From Playback");
    statusLabel.setText (proc.getStatus(), juce::dontSendNotification);
    summaryLabel.setText (proc.getSummary().isNotEmpty() ? proc.getSummary()
                                                         : "1. Load a reference vocal you want to sound like.\n"
                                                           "2. Load your dry vocal, or press Learn and play your track.\n"
                                                           "3. Press MATCH. Every processor below is set automatically.",
                          juce::dontSendNotification);
    matchButton.setEnabled ((proc.canMatch() || proc.isLearning()) && ! proc.isMatching());
    matchButton.setButtonText (proc.isMatching() ? "MATCHING..." : "MATCH");
    curve.repaint();
}

void VocalMatcherEditor::changeListenerCallback (juce::ChangeBroadcaster*) { refreshInfo(); }

void VocalMatcherEditor::timerCallback()
{
    if (proc.isLearning())
    {
        proc.drainLearnFifo();
        refreshInfo();
    }
    repaint (0, getHeight() - 40, getWidth(), 40);
}

void VocalMatcherEditor::paint (juce::Graphics& g)
{
    g.fillAll (Colours::bg);
    g.setColour (Colours::text);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("VOCAL MATCHER", 16, 10, 300, 28, juce::Justification::left);

    g.setFont (juce::FontOptions (13.0f));
    g.setColour (Colours::dim);
    g.drawText ("1. Reference", 16, 48, 100, 26, juce::Justification::left);
    g.drawText ("2. Your vocal", 16, 80, 100, 26, juce::Justification::left);

    // section panels behind the knobs
    const int top = 392;
    struct Sec { int x, w; };
    const Sec secs[] = { { 12, 160 }, { 178, 160 }, { 344, 364 }, { 714, 234 } };
    for (auto s : secs)
    {
        g.setColour (Colours::panel);
        g.fillRoundedRectangle ((float) s.x, (float) top, (float) s.w, 160.0f, 6.0f);
    }

    // gain reduction readouts
    g.setFont (juce::FontOptions (11.5f));
    g.setColour (Colours::accent2);
    g.drawText ("GR " + juce::String (proc.getDeEssGr(), 1) + " dB", 186, getHeight() - 36, 150, 16, juce::Justification::left);
    g.drawText ("GR " + juce::String (proc.getCompGr(), 1) + " dB", 352, getHeight() - 36, 150, 16, juce::Justification::left);
}

void VocalMatcherEditor::resized()
{
    loadRefButton.setBounds (120, 48, 150, 26);
    refLabel.setBounds (280, 48, 480, 26);
    loadMineButton.setBounds (120, 80, 150, 26);
    learnButton.setBounds (280, 80, 160, 26);
    mineLabel.setBounds (450, 80, 330, 26);
    matchButton.setBounds (800, 48, 148, 58);
    statusLabel.setBounds (12, 112, 936, 22);

    curve.setBounds (12, 140, 560, 244);
    summaryLabel.setBounds (580, 140, 368, 244);

    const int top = 392;
    auto knob = [top] (Knob& k, int x)
    {
        k.label.setBounds (x, top + 28, 72, 16);
        k.slider.setBounds (x, top + 46, 72, 84);
    };
    eqOn.button.setBounds (18, top + 4, 140, 22);
    knob (amount, 16);
    knob (output, 88);
    deOn.button.setBounds (184, top + 4, 150, 22);
    knob (deThr, 182);
    knob (deRatio, 254);
    compOn.button.setBounds (350, top + 4, 200, 22);
    knob (compThr, 348);
    knob (compRatio, 420);
    knob (compAtk, 492);
    knob (compRel, 564);
    knob (compMakeup, 636);
    revOn.button.setBounds (720, top + 4, 150, 22);
    knob (revSize, 718);
    knob (revDamp, 790);
    knob (revWet, 862);
}
