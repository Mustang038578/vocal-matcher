// Offline test tool for Vocal Matcher.
//   VocalMatchTest match <reference> <my-vocal> <output.wav>
//   VocalMatchTest profile <file>
//   VocalMatchTest calibrate <dry-vocal>
#include <juce_audio_formats/juce_audio_formats.h>
#include "VocalAnalyzer.h"
#include "VocalMatch.h"
#include <iostream>

static bool load (const juce::File& f, juce::AudioBuffer<float>& buf, double& sr)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr)
    {
        std::cerr << "Cannot read " << f.getFullPathName() << "\n";
        return false;
    }
    buf.setSize ((int) r->numChannels, (int) r->lengthInSamples);
    r->read (&buf, 0, (int) r->lengthInSamples, 0, true, true);
    sr = r->sampleRate;
    return true;
}

static void save (const juce::File& f, const juce::AudioBuffer<float>& buf, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    auto opts = juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (buf.getNumChannels()).withBitsPerSample (24);
    std::unique_ptr<juce::OutputStream> out (f.createOutputStream().release());
    auto w = wav.createWriterFor (out, opts);
    w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
}

static void render (juce::AudioBuffer<float>& buf, double sr, const ChainSettings& s) { renderChain (buf, sr, s); }
static float tonalDistance (const VocalProfile& a, const VocalProfile& b) { return toneDistanceDb (a, b); }

static void print (const char* name, const VocalProfile& p)
{
    std::printf ("%-10s valid=%d  %.1fs  range=%5.1f dB  median=%6.1f dBFS  sibilance=%5.1f dB  decay=%6.0f ms  tail=%6.1f dB\n",
                 name, (int) p.valid, p.seconds, p.levelRangeDb, p.medianLevelDb, p.sibilanceDb, p.decayMs, p.tailDb);
}

int main (int argc, char* argv[])
{
    if (argc < 3)
    {
        std::cerr << "usage: VocalMatchTest match <ref> <mine> <out.wav> | profile <file> | calibrate <dry>\n";
        return 2;
    }
    const juce::String mode (argv[1]);
    auto cwd = juce::File::getCurrentWorkingDirectory();

    if (mode == "profile")
    {
        juce::AudioBuffer<float> b;
        double sr;
        if (! load (cwd.getChildFile (argv[2]), b, sr))
            return 1;
        print ("file", VocalAnalyzer::analyseBuffer (b, sr));
        return 0;
    }

    if (mode == "calibrate")
    {
        juce::AudioBuffer<float> dry;
        double sr;
        if (! load (cwd.getChildFile (argv[2]), dry, sr))
            return 1;
        print ("dry", VocalAnalyzer::analyseBuffer (dry, sr));
        for (float size : { 0.3f, 0.5f, 0.7f, 0.85f, 0.95f })
            for (float wet : { 0.1f, 0.25f, 0.5f })
            {
                juce::AudioBuffer<float> b (dry);
                ChainSettings s;
                s.compOn = s.deOn = s.eqOn = false;
                s.revSize = size;
                s.revWet = wet;
                render (b, sr, s);
                auto p = VocalAnalyzer::analyseBuffer (b, sr);
                std::printf ("size=%.2f wet=%.2f -> decay=%6.0f ms tail=%6.1f dB\n", size, wet, p.decayMs, p.tailDb);
            }
        return 0;
    }

    if (mode == "match" && argc >= 5)
    {
        juce::AudioBuffer<float> ref, mine;
        double srRef, srMine;
        if (! load (cwd.getChildFile (argv[2]), ref, srRef) || ! load (cwd.getChildFile (argv[3]), mine, srMine))
            return 1;
        const auto pRef = VocalAnalyzer::analyseBuffer (ref, srRef);
        const auto pMine = VocalAnalyzer::analyseBuffer (mine, srMine);
        print ("reference", pRef);
        print ("mine", pMine);
        if (! pRef.valid || ! pMine.valid)
        {
            std::cerr << "Analysis failed (too short or silent)\n";
            return 1;
        }
        const int iters = argc >= 6 ? juce::String (argv[5]).getIntValue() : 6;
        const auto m = matchVocals (pMine, pRef, &mine, srMine, iters);
        std::cout << "\n" << m.summary << "\n\nEQ bands (dB):";
        for (int k = 0; k < kNumEqBands; ++k)
            std::printf (" %.0fHz:%+.1f", eqBandFreq (k), m.settings.eqGainDb[(size_t) k]);
        std::cout << "\n\n";

        render (mine, srMine, m.settings);
        float peak = mine.getMagnitude (0, mine.getNumSamples());
        save (cwd.getChildFile (argv[4]), mine, srMine);
        const auto pOut = VocalAnalyzer::analyseBuffer (mine, srMine);
        print ("output", pOut);
        std::printf ("\nTone distance to reference (RMS dB, 100 Hz-12 kHz): before %.2f  after %.2f\n",
                     tonalDistance (pMine, pRef), tonalDistance (pOut, pRef));
        std::printf ("Level range: reference %.1f  before %.1f  after %.1f dB\n", pRef.levelRangeDb, pMine.levelRangeDb, pOut.levelRangeDb);
        std::printf ("Sibilance:   reference %.1f  before %.1f  after %.1f dB\n", pRef.sibilanceDb, pMine.sibilanceDb, pOut.sibilanceDb);
        std::printf ("Decay:       reference %.0f  before %.0f  after %.0f ms\n", pRef.decayMs, pMine.decayMs, pOut.decayMs);
        std::printf ("Output peak: %.2f dBFS\n", juce::Decibels::gainToDecibels (peak));

        // Pass/fail: the match must move my vocal measurably toward the reference.
        const bool toneOk = tonalDistance (pOut, pRef) < tonalDistance (pMine, pRef) * 0.85f;
        const bool rangeOk = std::abs (pOut.levelRangeDb - pRef.levelRangeDb) <= std::abs (pMine.levelRangeDb - pRef.levelRangeDb) + 0.5f;
        const bool peakOk = peak < 1.0f;
        std::printf ("\nRESULT: tone %s, dynamics %s, no clipping %s -> %s\n", toneOk ? "OK" : "FAIL", rangeOk ? "OK" : "FAIL",
                     peakOk ? "OK" : "FAIL", (toneOk && rangeOk && peakOk) ? "PASS" : "FAIL");
        return (toneOk && rangeOk && peakOk) ? 0 : 1;
    }

    std::cerr << "bad arguments\n";
    return 2;
}
