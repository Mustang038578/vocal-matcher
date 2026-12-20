#include "PluginEditor.h"
#if JucePlugin_Build_Standalone
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

using namespace vmui;
using Source = VocalMatcherProcessor::Source;

namespace
{
/** In the standalone app, give the processor the device dialog and the device facts the studio needs.
    Inside a DAW (VST3 / AU) nothing is installed: the host owns the audio devices. */
void installStandaloneBridge (VocalMatcherProcessor& proc)
{
#if JucePlugin_Build_Standalone
    if (proc.wrapperType != juce::AudioProcessor::wrapperType_Standalone) return;
    auto* holder = juce::StandalonePluginHolder::getInstance();
    if (holder == nullptr) return;
    proc.showDeviceSettings = [] { if (auto* h = juce::StandalonePluginHolder::getInstance()) h->showAudioSettingsDialog(); };
    proc.deviceInfo = []
    {
        DeviceInfo d;
        auto* h = juce::StandalonePluginHolder::getInstance();
        if (h == nullptr) return d;
        auto* dev = h->deviceManager.getCurrentAudioDevice();
        if (dev == nullptr) return d;
        const auto setup = h->deviceManager.getAudioDeviceSetup();
        d.valid = true;
        d.name = dev->getName();
        d.inputName = setup.inputDeviceName;
        d.outputName = setup.outputDeviceName;
        d.sampleRate = dev->getCurrentSampleRate();
        d.blockSize = dev->getCurrentBufferSizeSamples();
        d.inputLatency = dev->getInputLatencyInSamples();
        d.outputLatency = dev->getOutputLatencyInSamples();
        d.numInputs = dev->getActiveInputChannels().countNumberOfSetBits();
        d.inputMuted = (bool) h->getMuteInputValue().getValue();
        return d;
    };
    // JUCE mutes the input by default (feedback protection). The studio needs the input to record; what is heard
    // from the microphone is chosen by the studio's Monitor setting, which starts at Off.
    holder->getMuteInputValue().setValue (false);
#else
    juce::ignoreUnused (proc);
#endif
}
} // namespace

//==============================================================================
void VocalMatcherEditor::Content::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff14171b), 0, 0, col::charcoal, 0, b.getBottom(), false));
    g.fillAll();
    // soft accent glow at the top like the prototype's body background
    g.setGradientFill (juce::ColourGradient (col::accent.withAlpha (0.05f), b.getCentreX(), 0, col::accent.withAlpha (0.0f), b.getCentreX(), 360.0f, true));
    g.fillRect (b.withHeight (360.0f));
    g.setColour (col::borderSubtle);
    g.drawHorizontalLine (667, 0.0f, b.getRight());
}

void VocalMatcherEditor::Content::resized()
{
    auto& e = editor;
    e.header.setBounds (0, 0, baseWidth, 56);
    e.refCard.setBounds (24, 72, 488, 180);
    e.tgtCard.setBounds (528, 72, 488, 180);
    e.matchBar.setBounds (24, 268, 992, 104);
    e.tabs.setBounds (24, 388, 992, 28);
    const float gap = 12.0f, w = (992.0f - 5.0f * gap) / 6.0f;
    for (int i = 0; i < e.cards.size(); ++i)
    {
        const auto& spec = moduleSpecs()[(size_t) i];
        const int col = i - (spec.page == 0 ? 0 : 6);
        const int x0 = juce::roundToInt (24.0f + col * (w + gap)), x1 = juce::roundToInt (24.0f + col * (w + gap) + w);
        e.cards[i]->setBounds (x0, 428, x1 - x0, 228);
    }
    e.footer.setBounds (0, 668, baseWidth, 44);
    if (e.drawer != nullptr) e.drawer->setBounds (24, 660 - e.drawer->preferredHeight(), 992, e.drawer->preferredHeight());
    if (e.autoPanel != nullptr) e.autoPanel->setBounds (24, 660 - 332, 992, 332);
    if (e.studioPanel != nullptr) e.studioPanel->setBounds (24, 268, 992, 392);
    e.overlay.setBounds (getLocalBounds());
}

//==============================================================================
VocalMatcherEditor::VocalMatcherEditor (VocalMatcherProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      header (p, *this), refCard (p, *this, Source::reference), tgtCard (p, *this, Source::target),
      matchBar (p, *this), tabs (p, *this), footer (p)
{
    refPresetsShown = p.referencePresetsMade();
    setLookAndFeel (&laf);
    juce::LookAndFeel::setDefaultLookAndFeel (&laf);
    tooltips.setLookAndFeel (&laf);
    addAndMakeVisible (content);
    content.setSize (baseWidth, baseHeight);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &header, &refCard, &tgtCard, &matchBar, &tabs, &footer }) content.addAndMakeVisible (c);
    for (int i = 0; i < (int) moduleSpecs().size(); ++i)
    {
        auto* c = cards.add (new ModuleCard (p, *this, i));
        content.addChildComponent (c);
        refreshables.push_back (c);
    }
    content.addChildComponent (overlay);
    overlay.onClose = [this] { overlay.setVisible (false); grabKeyboardFocus(); };
    for (Refreshable* r : std::initializer_list<Refreshable*> { &header, &refCard, &tgtCard, &matchBar, &tabs, &footer }) refreshables.push_back (r);
    updatePageVisibility();

    installStandaloneBridge (p);
    setWantsKeyboardFocus (true);
    setResizable (true, true);
    if (auto* c = getConstrainer())
    {
        c->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);
        c->setSizeLimits (baseWidth * 3 / 4, baseHeight * 3 / 4, baseWidth * 2, baseHeight * 2);
    }
    const int w = proc.uiWidth >= baseWidth * 3 / 4 && proc.uiWidth <= baseWidth * 2 ? proc.uiWidth : baseWidth;
    setSize (w, juce::roundToInt (w * (double) baseHeight / baseWidth));

    proc.changes.addChangeListener (this);
    startTimerHz (30);
}

VocalMatcherEditor::~VocalMatcherEditor()
{
    stopTimer();
    proc.changes.removeChangeListener (this);
    drawer.reset();
    autoPanel.reset();
    studioPanel.reset();
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    tooltips.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void VocalMatcherEditor::paint (juce::Graphics& g) { g.fillAll (col::charcoal); }

void VocalMatcherEditor::resized()
{
    const float s = (float) getWidth() / (float) baseWidth;
    content.setTransform (juce::AffineTransform::scale (s));
    proc.uiWidth = getWidth();
}

void VocalMatcherEditor::setScale (float s) { setSize (juce::roundToInt (baseWidth * s), juce::roundToInt (baseHeight * s)); }

void VocalMatcherEditor::timerCallback()
{
    for (auto* r : refreshables) r->refresh();
    if (drawer != nullptr) drawer->refresh();
    if (autoPanel != nullptr) autoPanel->refresh();
    if (studioPanel != nullptr) studioPanel->refresh();
    if (proc.isMatching()) matchBar.repaint();
    if (proc.referencePresetsMade() != refPresetsShown)
    {
        refPresetsShown = proc.referencePresetsMade();
        showReferencePresetNotes();
    }
}

void VocalMatcherEditor::showReferencePresetNotes()
{
    const auto& m = proc.getLastMatch();
    if (! m.valid || ! m.referenceOnly) return;
    juce::String text;
    for (auto& n : m.notes) text << "- " << n << "\n\n";
    auto* w = new juce::AlertWindow ("Preset from " + (m.referenceName.isNotEmpty() ? m.referenceName : juce::String ("the reference")),
                                     "Every setting below is a normal control: edit, lock or undo it (Undo Match).", juce::MessageBoxIconType::NoIcon, this);
    auto* notes = new juce::TextEditor();
    notes->setMultiLine (true, true);
    notes->setReadOnly (true);
    notes->setScrollbarsShown (true);
    notes->setCaretVisible (false);
    notes->setFont (Fonts::ui (12.5f));
    notes->setText (text.trimEnd(), false);
    notes->setSize (560, 300);
    w->addCustomComponent (notes);
    w->addButton ("Save As...", 1);
    w->addButton ("Close", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    const juce::String suggested = juce::File::createLegalFileName ((m.referenceName.isNotEmpty() ? juce::File (m.referenceName).getFileNameWithoutExtension() : juce::String ("Reference")) + " (ref)");
    juce::Component::SafePointer<VocalMatcherEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, notes, suggested] (int r)
    {
        w->removeCustomComponent (0);
        delete notes;
        if (r == 1 && safe != nullptr) safe->saveAs (suggested);
    }), true);
}

void VocalMatcherEditor::changeListenerCallback (juce::ChangeBroadcaster*) { refreshAll(); }

void VocalMatcherEditor::refreshAll()
{
    for (auto* r : refreshables) r->refresh();
    if (drawer != nullptr) drawer->refresh();
    if (autoPanel != nullptr) autoPanel->refresh();
    if (studioPanel != nullptr) studioPanel->refresh();
    tabs.repaint();
    for (auto* c : cards) c->repaint();
}

void VocalMatcherEditor::updatePageVisibility()
{
    for (int i = 0; i < cards.size(); ++i) cards[i]->setVisible (moduleSpecs()[(size_t) i].page == proc.uiPage);
    tabs.refresh();
    content.resized();
}

void VocalMatcherEditor::setPage (int page)
{
    if (page == proc.uiPage) return;
    closeDrawer();
    proc.uiPage = page;
    updatePageVisibility();
}

//==============================================================================
void VocalMatcherEditor::openDrawer (int spec)
{
    if (drawer != nullptr && drawer->getSpecIndex() == spec) { closeDrawer(); return; }
    autoPanel.reset();
    studioPanel.reset();
    drawer = std::make_unique<Drawer> (proc, *this, spec);
    content.addAndMakeVisible (*drawer);
    drawer->setBounds (24, 660 - drawer->preferredHeight(), 992, drawer->preferredHeight());
    if (overlay.isVisible()) overlay.toFront (false);
    refreshAll();
}

void VocalMatcherEditor::openAutoMixPanel()
{
    if (autoPanel != nullptr) return;
    drawer.reset();
    studioPanel.reset();
    autoPanel = std::make_unique<AutoMixPanel> (proc, *this);
    content.addAndMakeVisible (*autoPanel);
    autoPanel->setBounds (24, 660 - 332, 992, 332);
    if (overlay.isVisible()) overlay.toFront (false);
    refreshAll();
}

void VocalMatcherEditor::closeAutoMixPanel()
{
    if (autoPanel == nullptr) return;
    autoPanel.reset();
    refreshAll();
}

void VocalMatcherEditor::openStudio()
{
    if (studioPanel != nullptr || ! proc.isStudioAvailable()) return;
    drawer.reset();
    autoPanel.reset();
    studioPanel = std::make_unique<StudioPanel> (proc, *this);
    content.addAndMakeVisible (*studioPanel);
    studioPanel->setBounds (24, 268, 992, 392);
    if (overlay.isVisible()) overlay.toFront (false);
    refreshAll();
}

void VocalMatcherEditor::closeStudio()
{
    if (studioPanel == nullptr) return;
    studioPanel.reset();
    refreshAll();
}

void VocalMatcherEditor::closeDrawer()
{
    if (drawer == nullptr) return;
    drawer.reset();
    refreshAll();
}

bool VocalMatcherEditor::keyPressed (const juce::KeyPress& k)
{
    const auto mods = k.getModifiers();
    if (k.getKeyCode() == juce::KeyPress::escapeKey)
    {
        if (overlay.isVisible()) { overlay.setVisible (false); return true; }
        if (drawer != nullptr) { closeDrawer(); return true; }
        if (autoPanel != nullptr) { closeAutoMixPanel(); return true; }
        if (studioPanel != nullptr) { closeStudio(); return true; }
        return false;
    }
    if (studioPanel != nullptr && k.getKeyCode() == juce::KeyPress::spaceKey && ! mods.isAnyModifierKeyDown())
    {
        if (proc.getStudio().isRecording()) proc.studioStop();
        else proc.studioPlay();
        return true;
    }
    if (mods.isCommandDown() && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z'))
    {
        if (mods.isShiftDown()) proc.redo();
        else proc.undo();
        return true;
    }
    if (mods.isCommandDown() && (k.getKeyCode() == 'Y' || k.getKeyCode() == 'y')) { proc.redo(); return true; }
    return false;
}

//==============================================================================
void VocalMatcherEditor::chooseSourceFile (Source s)
{
    chooser = std::make_unique<juce::FileChooser> (s == Source::reference ? "Choose the reference vocal" : "Choose your vocal",
                                                   juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                   "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.m4a;*.ogg;*.caf");
    juce::Component::SafePointer<VocalMatcherEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe, s] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto f = fc.getResult();
        if (f.existsAsFile()) safe->proc.loadSourceFile (s, f);
    });
}

void VocalMatcherEditor::chooseBeatFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose the beat (instrumental)", juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                   "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.m4a;*.ogg;*.caf");
    juce::Component::SafePointer<VocalMatcherEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto f = fc.getResult();
        if (f.existsAsFile()) safe->proc.loadBeatFile (f);
    });
}

void VocalMatcherEditor::showPresetMenu (juce::Component& target)
{
    using namespace vm;
    juce::PopupMenu m;
    auto isCurrent = [this] (const juce::String& id) { return proc.preset.id == id; };
    // ids: factory i -> 1 + i ; user file k -> 1000 + k ; actions 5000+
    const auto favs = proc.getFavourites();
    const auto userFiles = proc.getUserPresetFiles();
    if (! favs.isEmpty())
    {
        m.addSectionHeader ("Favourites");
        for (int i = 0; i < kNumPresets; ++i)
            if (favs.contains (kPresets[i].id)) m.addItem (1 + i, kPresets[i].name, true, isCurrent (kPresets[i].id));
        for (int k = 0; k < userFiles.size(); ++k)
            if (favs.contains ("user:" + userFiles[k].getFileName())) m.addItem (1000 + k, userFiles[k].getFileNameWithoutExtension(), true, isCurrent ("user:" + userFiles[k].getFileName()));
    }
    juce::StringArray cats;
    for (int i = 0; i < kNumPresets; ++i) cats.addIfNotAlreadyThere (kPresets[i].category);
    for (auto& c : cats)
    {
        m.addSectionHeader (c);
        for (int i = 0; i < kNumPresets; ++i)
            if (c == kPresets[i].category) m.addItem (1 + i, kPresets[i].name, true, isCurrent (kPresets[i].id));
    }
    m.addSectionHeader ("User");
    if (userFiles.isEmpty()) m.addItem (4999, "(no user presets yet)", false);
    for (int k = 0; k < userFiles.size(); ++k)
        m.addItem (1000 + k, userFiles[k].getFileNameWithoutExtension(), true, isCurrent ("user:" + userFiles[k].getFileName()));
    m.addSeparator();
    m.addItem (5001, "Save As...");
    m.addItem (5002, "Import preset...");

    juce::Component::SafePointer<VocalMatcherEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target).withMinimumWidth (target.getWidth()).withMaximumNumColumns (2),
                     [safe, userFiles] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& pr = safe->proc;
        if (r >= 1 && r <= vm::kNumPresets) pr.loadFactoryPreset (r - 1, pr.preset.user ? 1 : pr.preset.variant);
        else if (r >= 1000 && r < 1000 + userFiles.size())
        {
            juce::String err;
            if (! pr.loadUserPreset (userFiles[r - 1000], err)) safe->showError ("Cannot load preset", err);
        }
        else if (r == 5001) safe->saveAs();
        else if (r == 5002) safe->importPreset();
    });
}

juce::File VocalMatcherEditor::currentUserPresetFile() const
{
    if (! proc.preset.user) return {};
    return VocalMatcherProcessor::userPresetDir().getChildFile (proc.preset.id.fromFirstOccurrenceOf ("user:", false, false));
}

void VocalMatcherEditor::showSettingsMenu (juce::Component& target)
{
    juce::PopupMenu m;
    const bool user = proc.preset.user && currentUserPresetFile().existsAsFile();
    m.addSectionHeader ("Preset");
    m.addItem (1, user ? "Save \"" + proc.preset.name + "\"" : juce::String ("Save (factory presets are read-only)"), user);
    m.addItem (2, "Save As...");
    m.addItem (3, "Delete \"" + proc.preset.name + "\"", user);
    m.addItem (4, "Import preset...");
    m.addItem (5, "Export current settings...");
    m.addItem (6, "Show preset folder");
    m.addSectionHeader ("Session");
    juce::PopupMenu copyTo;
    for (int s = 0; s < 4; ++s)
        if (s != proc.getActiveSlot()) copyTo.addItem (20 + s, juce::String ("Copy ") + "ABCD"[proc.getActiveSlot()] + " to " + "ABCD"[s]);
    m.addSubMenu ("A/B/C/D slots", copyTo);
    m.addItem (10, "Lock all modules");
    m.addItem (11, "Unlock all modules", proc.locks.any());
    m.addSectionHeader ("Window");
    juce::PopupMenu size;
    const float cur = (float) getWidth() / baseWidth;
    const float scales[] = { 0.75f, 0.9f, 1.0f, 1.25f, 1.5f, 2.0f };
    for (int i = 0; i < 6; ++i) size.addItem (30 + i, juce::String (juce::roundToInt (scales[i] * 100)) + "%", true, std::abs (cur - scales[i]) < 0.01f);
    m.addSubMenu ("Size", size);
    m.addItem (40, "About Vocal Matcher");

    juce::Component::SafePointer<VocalMatcherEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target), [safe, scales] (int r) mutable
    {
        if (safe == nullptr || r == 0) return;
        auto& e = *safe;
        switch (r)
        {
            case 1: e.savePreset(); break;
            case 2: e.saveAs(); break;
            case 3: e.deleteCurrentUserPreset(); break;
            case 4: e.importPreset(); break;
            case 5: e.exportPreset(); break;
            case 6:
                VocalMatcherProcessor::userPresetDir().createDirectory();
                VocalMatcherProcessor::userPresetDir().revealToUser();
                break;
            case 10: for (auto mod : { "eq", "comp", "deess", "sat", "autotune", "shifter", "double", "chorus", "delay", "reverb", "global" }) e.proc.setModuleLocked (mod, true); break;
            case 11: for (auto mod : { "eq", "comp", "deess", "sat", "autotune", "shifter", "double", "chorus", "delay", "reverb", "global" }) e.proc.setModuleLocked (mod, false); break;
            case 40: e.showInfo(); break;
            default:
                if (r >= 20 && r < 24) e.proc.copyActiveSlotTo (r - 20);
                else if (r >= 30 && r < 36) e.setScale (scales[r - 30]);
                break;
        }
        e.refreshAll();
    });
}

void VocalMatcherEditor::showError (const juce::String& title, const juce::String& message)
{
    juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::WarningIcon).withTitle (title).withMessage (message).withButton ("OK", 1).withAssociatedComponent (this), nullptr);
}

void VocalMatcherEditor::savePreset()
{
    juce::String err;
    if (! proc.saveUserPreset (proc.preset.name, err)) showError ("Cannot save preset", err);
}

void VocalMatcherEditor::saveAs (const juce::String& suggestedName)
{
    auto* w = new juce::AlertWindow ("Save preset", "Name for the new user preset:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", suggestedName.isNotEmpty() ? suggestedName : proc.preset.user ? proc.preset.name : proc.preset.name + " (my version)");
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<VocalMatcherEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (r != 1 || safe == nullptr) return;
        const auto name = w->getTextEditorContents ("name").trim();
        auto file = VocalMatcherProcessor::userPresetDir().getChildFile (juce::File::createLegalFileName (name) + ".vmpreset");
        auto doSave = [safe, name]
        {
            if (safe == nullptr) return;
            juce::String err;
            if (! safe->proc.saveUserPreset (name, err)) safe->showError ("Cannot save preset", err);
        };
        if (file.existsAsFile())
        {
            juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon).withTitle ("Replace preset?")
                                              .withMessage ("A user preset called \"" + name + "\" already exists. Replace it?").withButton ("Replace", 1).withButton ("Cancel", 0),
                                          [doSave] (int res) { if (res == 1) doSave(); });
        }
        else doSave();
    }), true);
}

void VocalMatcherEditor::deleteCurrentUserPreset()
{
    const auto f = currentUserPresetFile();
    if (! f.existsAsFile()) return;
    juce::Component::SafePointer<VocalMatcherEditor> safe (this);
    juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon).withTitle ("Delete preset?")
                                      .withMessage ("Delete the user preset \"" + proc.preset.name + "\"? This cannot be undone.").withButton ("Delete", 1).withButton ("Cancel", 0),
                                  [safe, f] (int res)
    {
        if (res == 1 && safe != nullptr) safe->proc.deleteUserPreset (f);
    });
}

void VocalMatcherEditor::importPreset()
{
    chooser = std::make_unique<juce::FileChooser> ("Import a Vocal Matcher preset", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.vmpreset;*.json");
    juce::Component::SafePointer<VocalMatcherEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr || ! fc.getResult().existsAsFile()) return;
        juce::String err;
        if (! safe->proc.importPreset (fc.getResult(), err)) safe->showError ("Cannot import preset", err);
    });
}

void VocalMatcherEditor::exportPreset()
{
    const auto def = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::File::createLegalFileName (proc.preset.name.isEmpty() ? "Vocal Matcher" : proc.preset.name) + ".vmpreset");
    chooser = std::make_unique<juce::FileChooser> ("Export preset", def, "*.vmpreset");
    juce::Component::SafePointer<VocalMatcherEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr || fc.getResult() == juce::File()) return;
        auto f = fc.getResult().withFileExtension ("vmpreset");
        if (! safe->proc.exportPreset (f)) safe->showError ("Cannot export preset", "Could not write " + f.getFullPathName());
    });
}

void VocalMatcherEditor::showInfo()
{
    using namespace vm;
    std::vector<std::pair<juce::String, juce::String>> s;
    juce::String title = "About Vocal Matcher";
    const int pi = proc.preset.user ? -1 : presetIndexById (proc.preset.id.toStdString());
    if (pi >= 0)
    {
        const auto& p = kPresets[pi];
        title = utf8 (p.name) + "  -  " + kVariantNames[juce::jlimit (0, 2, proc.preset.variant)];
        s.push_back ({ "Category", utf8 (p.category) + (utf8 (p.artist).isNotEmpty() ? utf8 (" \u00b7 ") + utf8 (p.artist) : juce::String()) });
        s.push_back ({ "Sound", utf8 (p.identity) });
        s.push_back ({ "Use it for", utf8 (p.useCase) });
        s.push_back ({ "Description", utf8 (p.description) });
        s.push_back ({ "Recommended input", utf8 (p.recommendedInput) });
        s.push_back ({ "Mix notes", utf8 (p.mixNotes) });
        s.push_back ({ "Limitations", utf8 (p.limitations) });
        s.push_back ({ "Suggested scale", utf8 (p.suggestedScale) });
        s.push_back ({ "References", utf8 (p.references) + "\n\n[D] documented in a cited source  [W] widely described  [I] inference  [M] measured from audio" });
    }
    else if (proc.preset.user)
    {
        title = proc.preset.name + "  -  user preset";
        s.push_back ({ "File", currentUserPresetFile().getFullPathName() });
    }
    const double lat = 1000.0 * proc.getLatencySamples() / juce::jmax (1.0, proc.getSampleRateHz());
    s.push_back ({ "About", "Vocal Matcher " + juce::String (JucePlugin_VersionString) + "\n"
                   "Chain: Auto-Tune / Shifter -> EQ -> De-ess -> Comp -> Sat -> 8-bit -> Doubler -> Chorus -> Delay -> Reverb -> Width -> Output -> safety limiter.\n"
                   "Latency: " + juce::String (lat, 1) + " ms (" + juce::String (proc.getLatencySamples()) + " samples, reported to the host).\n"
                   "Analysis and Match run on this computer; no audio leaves it.\n"
                   "Locks protect modules from presets and Match. Slots A-D hold complete settings.\n"
                   "Keys: Cmd/Ctrl+Z undo, Cmd/Ctrl+Shift+Z redo, Esc closes panels. Knobs: drag, Shift-drag fine, double-click reset, right-click to type a value or lock." });
    s.push_back ({ "Credits", "Fonts: Inter and JetBrains Mono (SIL Open Font License 1.1). Built with JUCE." });
    overlay.setContent (title, s);
    overlay.setVisible (true);
    overlay.toFront (true);
}
