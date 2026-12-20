#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "ui/Panels.h"
#include "ui/StudioPanel.h"

/** Fixed-layout UI (1040 x 712 design size) scaled to the window; aspect ratio is locked. */
class VocalMatcherEditor : public juce::AudioProcessorEditor,
                           public vmui::EditorHost,
                           private juce::Timer,
                           private juce::ChangeListener
{
public:
    static constexpr int baseWidth = 1040, baseHeight = 712;

    explicit VocalMatcherEditor (VocalMatcherProcessor&);
    ~VocalMatcherEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    // EditorHost
    void openDrawer (int spec) override;
    void closeDrawer() override;
    int openDrawerIndex() const override { return drawer != nullptr ? drawer->getSpecIndex() : -1; }
    void chooseSourceFile (VocalMatcherProcessor::Source) override;
    void chooseBeatFile() override;
    void showPresetMenu (juce::Component& target) override;
    void showSettingsMenu (juce::Component& target) override;
    void showInfo() override;
    void setPage (int page) override;
    void openAutoMixPanel() override;
    void closeAutoMixPanel() override;
    bool isAutoMixPanelOpen() const override { return autoPanel != nullptr; }
    void openStudio() override;
    void closeStudio() override;
    bool isStudioOpen() const override { return studioPanel != nullptr; }
    void showReferencePresetNotes() override;

private:
    class Content : public juce::Component
    {
    public:
        explicit Content (VocalMatcherEditor& e) : editor (e) {}
        void paint (juce::Graphics&) override;
        void resized() override;
        VocalMatcherEditor& editor;
    };

    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void refreshAll();
    void updatePageVisibility();
    void saveAs (const juce::String& suggestedName = {});
    void savePreset();
    void deleteCurrentUserPreset();
    void importPreset();
    void exportPreset();
    void showError (const juce::String& title, const juce::String& message);
    void setScale (float s);
    juce::File currentUserPresetFile() const;

    VocalMatcherProcessor& proc;
    vmui::LookAndFeel laf;
    Content content { *this };
    juce::TooltipWindow tooltips { this, 700 };

    vmui::Header header;
    vmui::AnalysisCard refCard, tgtCard;
    vmui::MatchBar matchBar;
    vmui::PageTabs tabs;
    juce::OwnedArray<vmui::ModuleCard> cards;
    vmui::Footer footer;
    std::unique_ptr<vmui::Drawer> drawer;
    std::unique_ptr<vmui::AutoMixPanel> autoPanel;
    std::unique_ptr<vmui::StudioPanel> studioPanel;
    vmui::InfoOverlay overlay;
    std::unique_ptr<juce::FileChooser> chooser;
    std::vector<vmui::Refreshable*> refreshables;
    int refPresetsShown = 0;   // reference-only presets whose notes were already shown

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalMatcherEditor)
};
