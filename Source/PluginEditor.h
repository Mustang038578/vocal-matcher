#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class EqCurveView : public juce::Component
{
public:
    explicit EqCurveView (VocalMatcherProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;

private:
    float xForFreq (float f) const;
    float yForDb (float db) const;
    VocalMatcherProcessor& proc;
};

class VocalMatcherEditor : public juce::AudioProcessorEditor,
                           private juce::Timer,
                           private juce::ChangeListener
{
public:
    explicit VocalMatcherEditor (VocalMatcherProcessor&);
    ~VocalMatcherEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void refreshInfo();
    void chooseFile (VocalMatcherProcessor::Slot slot);

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    void addKnob (Knob& k, const juce::String& paramId, const juce::String& text);

    struct Toggle
    {
        juce::ToggleButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };
    void addToggle (Toggle& t, const juce::String& paramId, const juce::String& text);

    VocalMatcherProcessor& proc;
    juce::LookAndFeel_V4 lnf;

    juce::TextButton loadRefButton { "Load Reference..." }, loadMineButton { "Load My Vocal..." },
        learnButton { "Learn From Playback" }, matchButton { "MATCH" };
    juce::Label refLabel, mineLabel, statusLabel, summaryLabel;
    EqCurveView curve;

    Knob amount, deThr, deRatio, compThr, compRatio, compAtk, compRel, compMakeup, revSize, revDamp, revWet, output;
    Toggle eqOn, deOn, compOn, revOn;

    std::unique_ptr<juce::FileChooser> chooser;
    juce::String lastStatus;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalMatcherEditor)
};
