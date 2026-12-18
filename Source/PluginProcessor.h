#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "VocalAnalyzer.h"
#include "VocalChain.h"
#include "VocalMatch.h"

class VocalMatcherProcessor : public juce::AudioProcessor
{
public:
    VocalMatcherProcessor();
    ~VocalMatcherProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Vocal Matcher"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Message-thread API used by the editor.
    enum class Slot { reference, mine };
    void analyseFileAsync (Slot slot, const juce::File& file);  // runs on a background thread
    void startLearning();
    void stopLearning();
    bool isLearning() const { return learning.load(); }
    double learnedSeconds() const;
    void drainLearnFifo();                                       // call regularly from a timer while learning

    bool canMatch() const { return referenceProfile.valid && mineProfile.valid && ! matching.load(); }
    bool startMatch();                                           // analyses in the background, then writes the parameters
    bool isMatching() const { return matching.load(); }

    const VocalProfile& getReferenceProfile() const { return referenceProfile; }
    const VocalProfile& getMineProfile() const { return mineProfile; }
    juce::String getReferenceName() const { return referenceName; }
    juce::String getMineName() const { return mineName; }
    juce::String getSummary() const { return summary; }
    const std::vector<float>& getTargetCurve() const { return targetCurve; }
    juce::String getStatus() const { const juce::ScopedLock sl (statusLock); return status; }
    ChainSettings getSettingsFromParams() const;
    float getCompGr() const { return compGr.load(); }
    float getDeEssGr() const { return deGr.load(); }

    juce::AudioProcessorValueTreeState apvts;
    juce::ChangeBroadcaster stateChanged;  // fired (message thread) when analysis/match info changes

    static juce::String eqParamId (int band) { return "eq" + juce::String (band); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setStatus (const juce::String&);
    void notifyStateChanged();

    VocalChain chain;
    double currentSampleRate = 44100.0;

    void applyMatchResult (const MatchResult&);

    VocalProfile referenceProfile, mineProfile;
    // My vocal's audio (mono, up to 60 s), used to refine the match in a closed loop.
    std::shared_ptr<juce::AudioBuffer<float>> mineAudio;
    double mineAudioRate = 44100.0;
    std::vector<float> learnedAudio;
    std::atomic<bool> matching { false };
    bool autoMatchForTest = false;
    juce::String referenceName, mineName, summary;
    std::vector<float> targetCurve;
    juce::String status { "Load a reference vocal, then load or learn your own vocal." };
    juce::CriticalSection statusLock;

    // learning from playback
    std::atomic<bool> learning { false };
    juce::AbstractFifo learnFifo { 1 << 18 };
    std::vector<float> learnBuffer;
    std::unique_ptr<VocalAnalyzer> learnAnalyzer;

    juce::ThreadPool analysisPool { 1 };
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);
    std::atomic<float> compGr { 0.0f }, deGr { 0.0f };

    // cached parameter pointers
    std::atomic<float>* pAmount = nullptr;
    std::atomic<float>* pEqOn = nullptr;
    std::array<std::atomic<float>*, kNumEqBands> pEq {};
    std::atomic<float> *pDeOn = nullptr, *pDeThr = nullptr, *pDeRatio = nullptr;
    std::atomic<float> *pCompOn = nullptr, *pCompThr = nullptr, *pCompRatio = nullptr, *pCompAtk = nullptr,
                       *pCompRel = nullptr, *pCompMakeup = nullptr;
    std::atomic<float> *pRevOn = nullptr, *pRevSize = nullptr, *pRevDamp = nullptr, *pRevWet = nullptr;
    std::atomic<float>* pOut = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalMatcherProcessor)
};
