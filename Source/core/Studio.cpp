#include "Studio.h"
#include "Match.h"
#include "../dsp/DspCore.h"
#include <algorithm>
#include <cmath>

namespace vm
{
namespace
{
bool anySolo (const StudioMix& m) { return m.beat.solo || m.vocal.solo; }
float trackGain (const StudioTrack& t, bool soloActive)
{
    if (t.mute || (soloActive && ! t.solo)) return 0.0f;
    return (float) dbToLin (t.gainDb);
}
float peakOf (const float* x, int n)
{
    float p = 0;
    for (int i = 0; i < n; ++i) p = std::max (p, std::abs (x[i]));
    return p;
}
void meterMax (std::atomic<float>& m, float lin)
{
    const float db = (float) linToDb (lin);
    if (db > m.load (std::memory_order_relaxed)) m.store (db, std::memory_order_relaxed);
}
} // namespace

float StudioMix::beatGain() const { return trackGain (beat, anySolo (*this)); }
float StudioMix::vocalGain() const { return trackGain (vocal, anySolo (*this)); }
float StudioMix::masterGain() const { return (float) dbToLin (masterDb); }

//==============================================================================
void StudioEngine::prepare (double sampleRate, int maxBlockSize, int engineLatency)
{
    fs = sampleRate;
    maxBlock = std::max (16, maxBlockSize);
    latency = std::max (0, engineLatency);
    for (auto* v : { &mic, &vl, &vr, &scratchL, &scratchR }) v->assign ((size_t) maxBlock, 0.0f);
    wasPlaying = wasTakeAudible = recStarted = false;
    const auto m = getMix();
    gB = m.beatGain(); gV = m.vocalGain(); gM = m.masterGain();
}

void StudioEngine::updateEnd()
{
    int64_t e = 0;
    if (beatData != nullptr) e = std::max (e, (int64_t) beatData->length());
    if (takeData != nullptr) e = std::max (e, takeStartSample + (int64_t) takeData->length());
    contentEnd.store (std::max<int64_t> (0, e));
}

void StudioEngine::setBeat (std::shared_ptr<const AudioData> beat)
{
    std::shared_ptr<const AudioData> old;
    {
        std::lock_guard<std::mutex> lk (contentLock);
        old = std::move (beatData);
        beatData = std::move (beat);
        updateEnd();
    }
    // `old` is released here, on the calling thread
}

void StudioEngine::setTake (std::shared_ptr<const AudioData> take, int64_t startSample)
{
    std::shared_ptr<const AudioData> old;
    {
        std::lock_guard<std::mutex> lk (contentLock);
        old = std::move (takeData);
        takeData = std::move (take);
        takeStartSample = startSample;
        updateEnd();
    }
}

void StudioEngine::play()
{
    if (playing.load()) return;
    const int64_t s = seekTo.load();
    playStart.store (s >= 0 ? s : pos.load());
    playing.store (true);
}

void StudioEngine::startRecording()
{
    if (recording.load()) return;
    if (! playing.load())
    {
        const int64_t s = seekTo.load();
        playStart.store (s >= 0 ? s : pos.load());
    }
    recording.store (true);
    playing.store (true);
}

void StudioEngine::stop()
{
    recording.store (false);
    playing.store (false);
    seekTo.store (playStart.load());
}

void StudioEngine::seek (int64_t sample)
{
    const int64_t s = std::max<int64_t> (0, sample);
    seekTo.store (s);
    if (! playing.load()) playStart.store (s);
}

void StudioEngine::setMix (const StudioMix& m)
{
    mixBeatDb = m.beat.gainDb; mixVocalDb = m.vocal.gainDb; mixMasterDb = m.masterDb;
    beatMute = m.beat.mute; beatSolo = m.beat.solo; vocalMute = m.vocal.mute; vocalSolo = m.vocal.solo;
}

StudioMix StudioEngine::getMix() const
{
    StudioMix m;
    m.beat.gainDb = mixBeatDb; m.vocal.gainDb = mixVocalDb; m.masterDb = mixMasterDb;
    m.beat.mute = beatMute; m.beat.solo = beatSolo; m.vocal.mute = vocalMute; m.vocal.solo = vocalSolo;
    return m;
}

//==============================================================================
void StudioEngine::primeEngine (Engine& engine, const float* params, double tempo, const AudioData* take, int64_t takeStart, int64_t at)
{
    // Restart the chain and feed it the `latency` samples that lead up to `at`, so the first output
    // sample of playback is the processed take at `at` (no 30 ms gap, no tail of earlier audio).
    engine.reset();
    const auto& src = take->channels[0];
    for (int done = 0; done < latency;)
    {
        const int len = std::min (maxBlock, latency - done);
        for (int i = 0; i < len; ++i)
        {
            const int64_t idx = at - takeStart + done + i;
            const float v = idx >= 0 && idx < (int64_t) src.size() ? src[(size_t) idx] : 0.0f;
            scratchL[(size_t) i] = v; scratchR[(size_t) i] = v;
        }
        float* ch[2] = { scratchL.data(), scratchR.data() };
        engine.process (ch, 2, len, params, tempo);
        done += len;
    }
}

void StudioEngine::process (float* const* io, int numIn, int numOut, int n, Engine& engine, const float* params, double tempo, RecordSink* sink)
{
    const int64_t s = seekTo.exchange (-1);
    if (s >= 0) { pos.store (s); wasPlaying = false; }

    std::unique_lock<std::mutex> lk (contentLock, std::try_to_lock);
    const AudioData* beat = lk.owns_lock() ? beatData.get() : nullptr;
    const AudioData* take = lk.owns_lock() ? takeData.get() : nullptr;
    const int64_t takeStart = lk.owns_lock() ? takeStartSample : 0;

    for (int off = 0; off < n; off += maxBlock)
        processChunk (io, numIn, numOut, off, std::min (maxBlock, n - off), engine, params, tempo, sink, beat, take, takeStart);
}

void StudioEngine::processChunk (float* const* io, int numIn, int numOut, int off, int n, Engine& engine, const float* params, double tempo,
                                 RecordSink* sink, const AudioData* beat, const AudioData* take, int64_t takeStart)
{
    const bool isRec = recording.load();
    const bool isPlay = playing.load() || isRec;
    const int64_t p0 = pos.load();
    if (isRec && ! recStarted) { recStart.store (p0); recStarted = true; }
    if (! isRec) recStarted = false;

    // ---- input (mono) ----
    const int inCh = std::min (numIn, 2);
    for (int i = 0; i < n; ++i)
    {
        float v = 0;
        for (int c = 0; c < inCh; ++c) v += io[c][off + i];
        mic[(size_t) i] = inCh > 0 ? v / (float) inCh : 0.0f;
    }
    const float inPk = peakOf (mic.data(), n);
    meterMax (inPeakDb, inPk);
    if (inPk >= 0.999f) inClip = true;
    if (isRec && sink != nullptr) sink->write (mic.data(), n);

    // ---- vocal: the active take (playback) or the input (monitoring) ----
    const bool takeAudible = isPlay && ! isRec && take != nullptr && ! take->channels.empty();
    const auto mon = (Monitor) monitor.load();
    float* ch[2] = { vl.data(), vr.data() };
    if (takeAudible)
    {
        if (! wasTakeAudible || ! wasPlaying) primeEngine (engine, params, tempo, take, takeStart, p0);
        const auto& src = take->channels[0];
        for (int i = 0; i < n; ++i)
        {
            const int64_t idx = p0 + i + latency - takeStart; // read ahead by the chain's latency
            const float v = idx >= 0 && idx < (int64_t) src.size() ? src[(size_t) idx] : 0.0f;
            vl[(size_t) i] = v; vr[(size_t) i] = v;
        }
        engine.process (ch, 2, n, params, tempo);
    }
    else if (mon == Monitor::processed)
    {
        std::copy (mic.begin(), mic.begin() + n, vl.begin());
        std::copy (mic.begin(), mic.begin() + n, vr.begin());
        engine.process (ch, 2, n, params, tempo);
    }
    else if (mon == Monitor::dry)
    {
        std::copy (mic.begin(), mic.begin() + n, vl.begin());
        std::copy (mic.begin(), mic.begin() + n, vr.begin());
    }
    else
    {
        std::fill (vl.begin(), vl.begin() + n, 0.0f);
        std::fill (vr.begin(), vr.begin() + n, 0.0f);
    }

    // ---- gains (linear ramps over the chunk) ----
    const StudioMix m = getMix();
    const float tB = m.beatGain(), tV = m.vocalGain(), tM = m.masterGain();
    if (isPlay && ! wasPlaying) { gB = tB; gV = tV; gM = tM; } // starting from silence: no ramp needed
    const float dB = (tB - gB) / (float) n, dV = (tV - gV) / (float) n, dM = (tM - gM) / (float) n;

    // ---- mix ----
    const int nb = beat != nullptr ? (int) beat->channels.size() : 0;
    float pkB = 0, pkV = 0, pkM = 0;
    for (int i = 0; i < n; ++i)
    {
        const float gb = gB + dB * (float) (i + 1), gv = gV + dV * (float) (i + 1), gm = gM + dM * (float) (i + 1);
        float bl = 0, br = 0;
        if (isPlay && nb > 0)
        {
            const int64_t idx = p0 + i;
            if (idx >= 0 && idx < (int64_t) beat->length())
            {
                bl = beat->channels[0][(size_t) idx];
                br = beat->channels[(size_t) std::min (1, nb - 1)][(size_t) idx];
            }
        }
        const float vL = vl[(size_t) i] * gv, vR = vr[(size_t) i] * gv;
        pkB = std::max (pkB, std::max (std::abs (bl), std::abs (br)) * gb);
        pkV = std::max (pkV, std::max (std::abs (vL), std::abs (vR)));
        const float L = (vL + bl * gb) * gm, R = (vR + br * gb) * gm;
        pkM = std::max (pkM, std::max (std::abs (L), std::abs (R)));
        if (numOut >= 2) { io[0][off + i] = L; io[1][off + i] = R; }
        else if (numOut == 1) io[0][off + i] = 0.5f * (L + R);
    }
    for (int c = 2; c < numOut; ++c) std::fill (io[c] + off, io[c] + off + n, 0.0f);
    gB = tB; gV = tV; gM = tM;
    meterMax (beatPeakDb, pkB);
    meterMax (vocalPeakDb, pkV);
    meterMax (masterPeakDb, pkM);
    if (pkM >= 0.999f) masterClip = true;

    // ---- transport ----
    if (isPlay)
    {
        int64_t np = p0 + n;
        const int64_t end = contentEnd.load();
        if (! isRec && np >= end)
        {
            playing.store (false);
            np = playStart.load();
        }
        if (seekTo.load() < 0) pos.store (np);
    }
    wasPlaying = isPlay;
    wasTakeAudible = takeAudible;
}

//==============================================================================
StudioRender renderStudio (const AudioData* take, int64_t takeStart, const AudioData* beat, const ParamSet& params, const StudioMix& mix,
                           double sampleRate, double tailSeconds)
{
    StudioRender r;
    int64_t end = 0;
    if (beat != nullptr) end = std::max (end, (int64_t) beat->length());
    if (take != nullptr) end = std::max (end, takeStart + (int64_t) take->length());
    const size_t L = (size_t) std::max<int64_t> (0, end + (int64_t) std::llround (tailSeconds * sampleRate));
    r.mix.sampleRate = r.vocal.sampleRate = sampleRate;
    r.vocal.channels.assign (2, std::vector<float> (L, 0.0f));
    if (take != nullptr && ! take->channels.empty() && L > 0)
    {
        AudioData tl;
        tl.sampleRate = sampleRate;
        tl.channels.assign (1, std::vector<float> (L, 0.0f));
        const auto& src = take->channels[0];
        for (size_t t = 0; t < L; ++t)
        {
            const int64_t idx = (int64_t) t - takeStart;
            if (idx >= 0 && idx < (int64_t) src.size()) tl.channels[0][t] = src[(size_t) idx];
        }
        r.vocal = renderOffline (tl, params);
    }
    const float gb = mix.beatGain(), gv = mix.vocalGain(), gm = mix.masterGain();
    r.mix.channels.assign (2, std::vector<float> (L, 0.0f));
    const int nb = beat != nullptr ? (int) beat->channels.size() : 0;
    double pkM = 0, pkV = 0;
    for (size_t t = 0; t < L; ++t)
    {
        float bl = 0, br = 0;
        if (nb > 0 && t < beat->length()) { bl = beat->channels[0][t]; br = beat->channels[(size_t) std::min (1, nb - 1)][t]; }
        const float vL = r.vocal.channels[0][t], vR = r.vocal.channels[1][t];
        pkV = std::max (pkV, (double) std::max (std::abs (vL), std::abs (vR)));
        const float Lm = (vL * gv + bl * gb) * gm, Rm = (vR * gv + br * gb) * gm;
        r.mix.channels[0][t] = Lm; r.mix.channels[1][t] = Rm;
        pkM = std::max (pkM, (double) std::max (std::abs (Lm), std::abs (Rm)));
    }
    r.mixPeakDb = linToDb (pkM);
    r.vocalPeakDb = linToDb (pkV);
    return r;
}
} // namespace vm
