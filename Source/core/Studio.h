// Studio engine for the standalone app: transport, beat playback, take playback through the vocal
// chain, input monitoring, recording with round-trip latency compensation, and a small mixer
// (beat, vocal, master: gain / mute / solo). Plain C++17, no JUCE: the processor feeds it the
// device's input and output buffers; tests drive it directly.
//
// Inside a DAW none of this runs: the plug-in only processes the audio the host gives it.
//
// Timeline: one sample clock at the device rate. The beat starts at 0. A take starts at its
// startSample (can be negative: recording that began at 0 is shifted earlier by the round-trip
// latency so it lines up with what the singer heard).
//
// Real-time rules: process() never allocates, never blocks (content is swapped under a mutex that
// the audio thread only try-locks; a failed try-lock plays silence for that block) and never frees
// audio (old content is released on the thread that replaces it).
#pragma once
#include "Analysis.h"
#include "Params.h"
#include "../dsp/Engine.h"
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace vm
{
enum class Monitor { off = 0, dry = 1, processed = 2 };

struct StudioTrack
{
    float gainDb = 0;
    bool mute = false, solo = false;
};

struct StudioMix
{
    StudioTrack beat, vocal;
    float masterDb = 0;
    /** Linear gains after mute / solo (solo on any track mutes the tracks that are not soloed). */
    float beatGain() const;
    float vocalGain() const;
    float masterGain() const;
};

/** Receives the raw input (mono, before any processing) while recording. Must be real-time safe. */
struct RecordSink
{
    virtual ~RecordSink() = default;
    virtual void write (const float* mono, int n) = 0;
};

class StudioEngine
{
public:
    void prepare (double sampleRate, int maxBlock, int engineLatency);

    // ---- content (message thread) ----
    void setBeat (std::shared_ptr<const AudioData> beat);            // at the device rate, 1-2 channels
    void setTake (std::shared_ptr<const AudioData> take, int64_t startSample); // mono at the device rate
    void clearTake() { setTake (nullptr, 0); }
    int64_t contentLength() const { return contentEnd.load(); }

    // ---- transport (any thread) ----
    void play();
    void stop();                   // stops playback / recording; position returns to where play started
    void startRecording();         // plays the beat and records from the current position
    void seek (int64_t sample);
    bool isPlaying() const { return playing.load(); }
    bool isRecording() const { return recording.load(); }
    int64_t position() const { return pos.load(); }
    /** Transport position where the current / last recording started (valid after recording began). */
    int64_t recordStart() const { return recStart.load(); }

    // ---- settings (any thread) ----
    std::atomic<int> monitor { (int) Monitor::off };
    std::atomic<int> roundTripSamples { 0 };   // device input + output latency (+ user offset)
    void setMix (const StudioMix& m);
    StudioMix getMix() const;

    // ---- meters (peak dBFS since the last read; clip latches until clearClip) ----
    std::atomic<float> inPeakDb { -100 }, beatPeakDb { -100 }, vocalPeakDb { -100 }, masterPeakDb { -100 };
    std::atomic<bool> inClip { false }, masterClip { false };
    void clearClip() { inClip = false; masterClip = false; }

    /** Audio thread. io: numIn input channels on entry (the device input), numOut output channels on
        exit. The engine is the plug-in's vocal chain (prepared for this rate / block size). */
    void process (float* const* io, int numIn, int numOut, int n, Engine& engine, const float* params, double tempo, RecordSink* sink);

private:
    void processChunk (float* const* io, int numIn, int numOut, int off, int n, Engine& engine, const float* params, double tempo, RecordSink* sink,
                       const AudioData* beat, const AudioData* take, int64_t takeStart);
    void primeEngine (Engine& engine, const float* params, double tempo, const AudioData* take, int64_t takeStart, int64_t at);
    void updateEnd();

    double fs = 48000;
    int maxBlock = 512, latency = 0;
    std::mutex contentLock;
    std::shared_ptr<const AudioData> beatData, takeData;
    int64_t takeStartSample = 0;
    std::atomic<int64_t> contentEnd { 0 };

    std::atomic<bool> playing { false }, recording { false };
    std::atomic<int64_t> pos { 0 }, seekTo { -1 }, recStart { 0 }, playStart { 0 };
    std::atomic<bool> stopRequest { false };
    bool wasPlaying = false, recStarted = false, wasTakeAudible = false;

    std::atomic<float> mixBeatDb { 0 }, mixVocalDb { 0 }, mixMasterDb { 0 };
    std::atomic<bool> beatMute { false }, beatSolo { false }, vocalMute { false }, vocalSolo { false };
    float gB = 1, gV = 1, gM = 1;   // smoothed (per block ramps)

    std::vector<float> mic, vl, vr, scratchL, scratchR;
};

/** Offline render of the studio timeline for export: the take placed at takeStart (mono), rendered
    through the vocal chain with the given parameters (latency compensated), the beat, and the mix.
    Length = end of the longest item + tailSeconds. Samples before 0 are dropped. */
struct StudioRender
{
    AudioData mix, vocal;          // stereo
    double mixPeakDb = -200, vocalPeakDb = -200;
};
StudioRender renderStudio (const AudioData* take, int64_t takeStart, const AudioData* beat, const ParamSet& params, const StudioMix& mix,
                           double sampleRate, double tailSeconds = 2.0);
} // namespace vm
