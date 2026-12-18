#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using APB = juce::AudioParameterBool;
using Range = juce::NormalisableRange<float>;

juce::AudioProcessorValueTreeState::ParameterLayout VocalMatcherProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto db = juce::AudioParameterFloatAttributes().withLabel ("dB");
    auto ms = juce::AudioParameterFloatAttributes().withLabel ("ms");

    l.add (std::make_unique<APF> (juce::ParameterID { "amount", 1 }, "Match Amount", Range (0.0f, 100.0f, 1.0f), 100.0f,
                                  juce::AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<APB> (juce::ParameterID { "eqOn", 1 }, "EQ On", true));
    for (int b = 0; b < kNumEqBands; ++b)
    {
        const float f = eqBandFreq (b);
        const auto name = "EQ " + (f >= 1000.0f ? juce::String (f / 1000.0f, 1) + " kHz" : juce::String ((int) f) + " Hz");
        l.add (std::make_unique<APF> (juce::ParameterID { eqParamId (b), 1 }, name, Range (-12.0f, 12.0f, 0.1f), 0.0f, db));
    }
    l.add (std::make_unique<APB> (juce::ParameterID { "deOn", 1 }, "De-esser On", true));
    l.add (std::make_unique<APF> (juce::ParameterID { "deThr", 1 }, "De-esser Threshold", Range (-80.0f, 0.0f, 0.1f), -20.0f, db));
    l.add (std::make_unique<APF> (juce::ParameterID { "deRatio", 1 }, "De-esser Ratio", Range (1.0f, 20.0f, 0.1f, 0.4f), 1.0f));
    l.add (std::make_unique<APB> (juce::ParameterID { "compOn", 1 }, "Compressor On", true));
    l.add (std::make_unique<APF> (juce::ParameterID { "compThr", 1 }, "Comp Threshold", Range (-60.0f, 0.0f, 0.1f), -20.0f, db));
    l.add (std::make_unique<APF> (juce::ParameterID { "compRatio", 1 }, "Comp Ratio", Range (1.0f, 20.0f, 0.1f, 0.4f), 1.0f));
    l.add (std::make_unique<APF> (juce::ParameterID { "compAtk", 1 }, "Comp Attack", Range (0.5f, 100.0f, 0.1f, 0.4f), 5.0f, ms));
    l.add (std::make_unique<APF> (juce::ParameterID { "compRel", 1 }, "Comp Release", Range (10.0f, 1000.0f, 1.0f, 0.4f), 80.0f, ms));
    l.add (std::make_unique<APF> (juce::ParameterID { "compMakeup", 1 }, "Comp Makeup", Range (0.0f, 24.0f, 0.1f), 0.0f, db));
    l.add (std::make_unique<APB> (juce::ParameterID { "revOn", 1 }, "Reverb On", true));
    l.add (std::make_unique<APF> (juce::ParameterID { "revSize", 1 }, "Reverb Size", Range (0.0f, 1.0f, 0.01f), 0.5f));
    l.add (std::make_unique<APF> (juce::ParameterID { "revDamp", 1 }, "Reverb Damping", Range (0.0f, 1.0f, 0.01f), 0.5f));
    l.add (std::make_unique<APF> (juce::ParameterID { "revWet", 1 }, "Reverb Mix", Range (0.0f, 100.0f, 1.0f), 0.0f,
                                  juce::AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<APF> (juce::ParameterID { "out", 1 }, "Output", Range (-24.0f, 24.0f, 0.1f), 0.0f, db));
    return l;
}

VocalMatcherProcessor::VocalMatcherProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VocalMatcher", createLayout())
{
    pAmount = apvts.getRawParameterValue ("amount");
    pEqOn = apvts.getRawParameterValue ("eqOn");
    for (int b = 0; b < kNumEqBands; ++b)
        pEq[(size_t) b] = apvts.getRawParameterValue (eqParamId (b));
    pDeOn = apvts.getRawParameterValue ("deOn");
    pDeThr = apvts.getRawParameterValue ("deThr");
    pDeRatio = apvts.getRawParameterValue ("deRatio");
    pCompOn = apvts.getRawParameterValue ("compOn");
    pCompThr = apvts.getRawParameterValue ("compThr");
    pCompRatio = apvts.getRawParameterValue ("compRatio");
    pCompAtk = apvts.getRawParameterValue ("compAtk");
    pCompRel = apvts.getRawParameterValue ("compRel");
    pCompMakeup = apvts.getRawParameterValue ("compMakeup");
    pRevOn = apvts.getRawParameterValue ("revOn");
    pRevSize = apvts.getRawParameterValue ("revSize");
    pRevDamp = apvts.getRawParameterValue ("revDamp");
    pRevWet = apvts.getRawParameterValue ("revWet");
    pOut = apvts.getRawParameterValue ("out");
    learnBuffer.resize ((size_t) learnFifo.getTotalSize());

    // Test hook (Standalone only): VOCALMATCHER_TEST_REF / VOCALMATCHER_TEST_MINE load two files and press Match.
    const auto testRef = juce::SystemStats::getEnvironmentVariable ("VOCALMATCHER_TEST_REF", {});
    const auto testMine = juce::SystemStats::getEnvironmentVariable ("VOCALMATCHER_TEST_MINE", {});
    if (wrapperType == wrapperType_Standalone && testRef.isNotEmpty() && testMine.isNotEmpty())
    {
        autoMatchForTest = true;
        juce::MessageManager::callAsync ([this, testRef, testMine, aliveFlag = alive]
        {
            if (! aliveFlag->load())
                return;
            analyseFileAsync (Slot::reference, juce::File (testRef));
            analyseFileAsync (Slot::mine, juce::File (testMine));
        });
    }
}

VocalMatcherProcessor::~VocalMatcherProcessor()
{
    alive->store (false);
    analysisPool.removeAllJobs (true, 10000);
}

bool VocalMatcherProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void VocalMatcherProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    chain.prepare (sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    chain.setSettings (getSettingsFromParams());
}

ChainSettings VocalMatcherProcessor::getSettingsFromParams() const
{
    ChainSettings s;
    s.amount = pAmount->load() / 100.0f;
    s.eqOn = pEqOn->load() > 0.5f;
    for (int b = 0; b < kNumEqBands; ++b)
        s.eqGainDb[(size_t) b] = pEq[(size_t) b]->load();
    s.deOn = pDeOn->load() > 0.5f;
    s.deThrDb = pDeThr->load();
    s.deRatio = pDeRatio->load();
    s.compOn = pCompOn->load() > 0.5f;
    s.compThrDb = pCompThr->load();
    s.compRatio = pCompRatio->load();
    s.compAttackMs = pCompAtk->load();
    s.compReleaseMs = pCompRel->load();
    s.compMakeupDb = pCompMakeup->load();
    s.revOn = pRevOn->load() > 0.5f;
    s.revSize = pRevSize->load();
    s.revDamping = pRevDamp->load();
    s.revWet = pRevWet->load() / 100.0f;
    s.outputDb = pOut->load();
    return s;
}

void VocalMatcherProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Capture the dry input for "learn from playback".
    if (learning.load())
    {
        const int n = buffer.getNumSamples();
        const int chans = juce::jmax (1, getTotalNumInputChannels());
        auto scope = learnFifo.write (n);
        auto writeRange = [&] (int dst, int size, int srcOffset)
        {
            for (int i = 0; i < size; ++i)
            {
                float s = 0.0f;
                for (int c = 0; c < chans; ++c)
                    s += buffer.getSample (c, srcOffset + i);
                learnBuffer[(size_t) (dst + i)] = s / (float) chans;
            }
        };
        writeRange (scope.startIndex1, scope.blockSize1, 0);
        writeRange (scope.startIndex2, scope.blockSize2, scope.blockSize1);
    }

    chain.setSettings (getSettingsFromParams());
    chain.process (buffer);
    compGr.store (chain.getCompGainReductionDb());
    deGr.store (chain.getDeEssGainReductionDb());
}

//==============================================================================
void VocalMatcherProcessor::setStatus (const juce::String& s)
{
    const juce::ScopedLock sl (statusLock);
    status = s;
}

void VocalMatcherProcessor::notifyStateChanged()
{
    stateChanged.sendChangeMessage();
}

void VocalMatcherProcessor::analyseFileAsync (Slot slot, const juce::File& file)
{
    setStatus ("Analysing " + file.getFileName() + "...");
    notifyStateChanged();

    analysisPool.addJob ([this, slot, file, aliveFlag = alive]
    {
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
        VocalProfile prof;
        juce::String err;
        std::shared_ptr<juce::AudioBuffer<float>> monoAudio;
        double rate = 44100.0;
        if (reader == nullptr)
            err = "Couldn't open " + file.getFileName() + " (use WAV, AIFF, FLAC, MP3 or M4A).";
        else
        {
            const auto maxLen = (juce::int64) (reader->sampleRate * 600.0); // first 10 minutes
            const int len = (int) juce::jmin (reader->lengthInSamples, maxLen);
            juce::AudioBuffer<float> buf ((int) juce::jmin (2u, reader->numChannels), len);
            reader->read (&buf, 0, len, 0, true, buf.getNumChannels() > 1);
            prof = VocalAnalyzer::analyseBuffer (buf, reader->sampleRate);
            if (! prof.valid)
                err = file.getFileName() + " is too short or too quiet to analyse (use at least ~5 seconds of singing).";
            else if (slot == Slot::mine)
            {
                const int keep = (int) juce::jmin ((juce::int64) len, (juce::int64) (reader->sampleRate * 60.0));
                monoAudio = std::make_shared<juce::AudioBuffer<float>> (1, keep);
                monoAudio->clear();
                for (int c = 0; c < buf.getNumChannels(); ++c)
                    monoAudio->addFrom (0, 0, buf, c, 0, keep, 1.0f / (float) buf.getNumChannels());
            }
            rate = reader->sampleRate;
        }

        juce::MessageManager::callAsync ([this, slot, file, prof, err, aliveFlag, monoAudio, rate]
        {
            if (! aliveFlag->load())
                return;
            if (err.isNotEmpty())
                setStatus (err);
            else
            {
                if (slot == Slot::reference)
                {
                    referenceProfile = prof;
                    referenceName = file.getFileName();
                }
                else
                {
                    mineProfile = prof;
                    mineName = file.getFileName();
                    mineAudio = monoAudio;
                    mineAudioRate = rate;
                }
                setStatus (canMatch() ? "Ready - press Match." : "Analysed " + file.getFileName() + ".");
            }
            notifyStateChanged();
            if (autoMatchForTest && canMatch())
            {
                autoMatchForTest = false;
                startMatch();
            }
        });
    });
}

void VocalMatcherProcessor::startLearning()
{
    learnAnalyzer = std::make_unique<VocalAnalyzer> (currentSampleRate);
    learnFifo.reset();
    learnedAudio.clear();
    learnedAudio.reserve ((size_t) (currentSampleRate * 60.0));
    learning.store (true);
    setStatus ("Learning your vocal - play the track (20 s or more works best), then press Stop.");
    notifyStateChanged();
}

double VocalMatcherProcessor::learnedSeconds() const
{
    return learnAnalyzer != nullptr ? learnAnalyzer->secondsAnalysed() : 0.0;
}

void VocalMatcherProcessor::drainLearnFifo()
{
    if (learnAnalyzer == nullptr)
        return;
    const int ready = learnFifo.getNumReady();
    auto scope = learnFifo.read (ready);
    const auto maxKeep = (size_t) (currentSampleRate * 60.0);
    auto take = [this, maxKeep] (const float* d, int n)
    {
        if (n <= 0)
            return;
        learnAnalyzer->push (d, n);
        const auto room = maxKeep > learnedAudio.size() ? maxKeep - learnedAudio.size() : (size_t) 0;
        learnedAudio.insert (learnedAudio.end(), d, d + std::min ((size_t) n, room));
    };
    take (learnBuffer.data() + scope.startIndex1, scope.blockSize1);
    take (learnBuffer.data() + scope.startIndex2, scope.blockSize2);
}

void VocalMatcherProcessor::stopLearning()
{
    learning.store (false);
    drainLearnFifo();
    if (learnAnalyzer != nullptr)
    {
        auto prof = learnAnalyzer->finalise();
        if (prof.valid)
        {
            mineProfile = prof;
            mineName = "Learned from playback (" + juce::String (prof.seconds, 0) + " s)";
            mineAudio = std::make_shared<juce::AudioBuffer<float>> (1, (int) learnedAudio.size());
            if (! learnedAudio.empty())
                mineAudio->copyFrom (0, 0, learnedAudio.data(), (int) learnedAudio.size());
            mineAudioRate = currentSampleRate;
            setStatus (canMatch() ? "Ready - press Match." : "Learned your vocal. Now load a reference.");
        }
        else
            setStatus ("Not enough vocal heard - play at least ~5 seconds of singing while learning.");
    }
    learnAnalyzer.reset();
    learnedAudio = {};
    notifyStateChanged();
}

bool VocalMatcherProcessor::startMatch()
{
    if (! canMatch())
        return false;

    matching.store (true);
    setStatus ("Matching... (testing settings on your vocal)");
    notifyStateChanged();

    analysisPool.addJob ([this, aliveFlag = alive, mine = mineProfile, ref = referenceProfile, audio = mineAudio,
                          rate = mineAudioRate]
    {
        auto result = matchVocals (mine, ref, audio.get(), rate, 6, [aliveFlag] { return ! aliveFlag->load(); });
        juce::MessageManager::callAsync ([this, aliveFlag, result]
        {
            if (! aliveFlag->load())
                return;
            applyMatchResult (result);
            matching.store (false);
            notifyStateChanged();
        });
    });
    return true;
}

void VocalMatcherProcessor::applyMatchResult (const MatchResult& result)
{
    const auto& s = result.settings;
    auto set = [this] (const juce::String& id, float value)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            p->endChangeGesture();
        }
    };
    set ("amount", 100.0f);
    set ("eqOn", 1.0f);
    for (int b = 0; b < kNumEqBands; ++b)
        set (eqParamId (b), s.eqGainDb[(size_t) b]);
    set ("deOn", 1.0f);
    set ("deThr", s.deThrDb);
    set ("deRatio", s.deRatio);
    set ("compOn", 1.0f);
    set ("compThr", s.compThrDb);
    set ("compRatio", s.compRatio);
    set ("compAtk", s.compAttackMs);
    set ("compRel", s.compReleaseMs);
    set ("compMakeup", s.compMakeupDb);
    set ("revOn", 1.0f);
    set ("revSize", s.revSize);
    set ("revDamp", s.revDamping);
    set ("revWet", s.revWet * 100.0f);
    set ("out", s.outputDb);

    targetCurve = result.targetDb;
    summary = result.summary;
    setStatus ("Matched to " + referenceName + ". Tweak the knobs or lower Amount to taste.");
}

//==============================================================================
void VocalMatcherProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("refProfile", referenceProfile.toString(), nullptr);
    state.setProperty ("refName", referenceName, nullptr);
    state.setProperty ("mineProfile", mineProfile.toString(), nullptr);
    state.setProperty ("mineName", mineName, nullptr);
    state.setProperty ("summary", summary, nullptr);
    juce::StringArray curve;
    for (auto v : targetCurve)
        curve.add (juce::String (v, 2));
    state.setProperty ("targetCurve", curve.joinIntoString (" "), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VocalMatcherProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;
    auto state = juce::ValueTree::fromXml (*xml);
    referenceProfile = VocalProfile::fromString (state.getProperty ("refProfile").toString());
    referenceName = state.getProperty ("refName").toString();
    mineProfile = VocalProfile::fromString (state.getProperty ("mineProfile").toString());
    mineName = state.getProperty ("mineName").toString();
    summary = state.getProperty ("summary").toString();
    targetCurve.clear();
    auto toks = juce::StringArray::fromTokens (state.getProperty ("targetCurve").toString(), " ", "");
    toks.removeEmptyStrings();
    for (auto& t : toks)
        targetCurve.push_back (t.getFloatValue());
    for (auto key : { "refProfile", "refName", "mineProfile", "mineName", "summary", "targetCurve" })
        state.removeProperty (key, nullptr);
    apvts.replaceState (state);
    if (summary.isNotEmpty())
        setStatus ("Restored match to " + referenceName + ".");
    notifyStateChanged();
}

juce::AudioProcessorEditor* VocalMatcherProcessor::createEditor()
{
    return new VocalMatcherEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalMatcherProcessor();
}
