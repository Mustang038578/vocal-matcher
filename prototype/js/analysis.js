/* ============================================================
   VOCAL MATCHER v2 — Audio analysis (real measurements)
   ------------------------------------------------------------
   Every number produced here is measured from the decoded
   audio file. Estimates (key, ambience) carry a confidence and
   are labelled as estimates in the UI/report.
   ============================================================ */
(function (root) {
  'use strict';
  const VM = root.VM = root.VM || {};
  const S = VM.scales || (typeof require !== 'undefined' ? require('./scales.js') : null);
  const D = VM.dsp || (typeof require !== 'undefined' ? require('./dsp.js') : null);

  const MAX_SECONDS = 60;          // analyse at most the first minute (keeps match fast)
  const FFT_SIZE = 4096;
  const HOP = 2048;
  const DISPLAY_BARS = 56;
  /** 24 log-spaced analysis bands, 60 Hz .. 16 kHz (band centres). */
  const BAND_FREQS = (() => { const out = []; for (let i = 0; i < 24; i++) out.push(60 * Math.pow(16000 / 60, i / 23)); return out; })();

  /* ---------- FFT (radix-2, in place) ---------- */
  function fft(re, im) {
    const n = re.length;
    for (let i = 1, j = 0; i < n; i++) {
      let bit = n >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) { [re[i], re[j]] = [re[j], re[i]]; [im[i], im[j]] = [im[j], im[i]]; }
    }
    for (let len = 2; len <= n; len <<= 1) {
      const ang = -2 * Math.PI / len, wr = Math.cos(ang), wi = Math.sin(ang);
      for (let i = 0; i < n; i += len) {
        let cr = 1, ci = 0;
        for (let k = 0; k < len / 2; k++) {
          const a = i + k, b = a + len / 2;
          const tr = re[b] * cr - im[b] * ci, ti = re[b] * ci + im[b] * cr;
          re[b] = re[a] - tr; im[b] = im[a] - ti; re[a] += tr; im[a] += ti;
          const ncr = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = ncr;
        }
      }
    }
  }

  function toMono(input) {
    const n = Math.min(input.channels[0].length, Math.round(MAX_SECONDS * input.sampleRate));
    const m = new Float32Array(n);
    input.channels.forEach((c) => { for (let i = 0; i < n; i++) m[i] += c[i] / input.channels.length; });
    return m;
  }

  /* ---------- BS.1770-4 integrated loudness ---------- */
  function kWeightFilters(fs) {
    // Stage 1: high shelf (+4 dB @ ~1.68 kHz), Stage 2: RLB high-pass (~38 Hz). Re-derived per sample rate.
    const shelf = (() => {
      const f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
      const K = Math.tan(Math.PI * f0 / fs), Vh = Math.pow(10, G / 20), Vb = Math.pow(Vh, 0.4996667741545416);
      const a0 = 1 + K / Q + K * K;
      return { b0: (Vh + Vb * K / Q + K * K) / a0, b1: 2 * (K * K - Vh) / a0, b2: (Vh - Vb * K / Q + K * K) / a0,
        a1: 2 * (K * K - 1) / a0, a2: (1 - K / Q + K * K) / a0, z1: 0, z2: 0 };
    })();
    const hp = (() => {
      const f0 = 38.13547087602444, Q = 0.5003270373238773, K = Math.tan(Math.PI * f0 / fs);
      const a0 = 1 + K / Q + K * K;
      return { b0: 1, b1: -2, b2: 1, a1: 2 * (K * K - 1) / a0, a2: (1 - K / Q + K * K) / a0, z1: 0, z2: 0 };
    })();
    return [shelf, hp];
  }
  /** Integrated loudness (LUFS) of one or more channels (gated, 400 ms blocks, 75 % overlap). */
  function integratedLufs(channels, fs) {
    const n = channels[0].length;
    const blk = Math.round(0.4 * fs), step = Math.round(0.1 * fs);
    if (n < blk) return { lufs: -Infinity, shortTerm: [] };
    const sq = channels.map((c) => {
      const [a, b] = kWeightFilters(fs);
      const out = new Float64Array(n);
      for (let i = 0; i < n; i++) { const y = D.bqTick(b, D.bqTick(a, c[i])); out[i] = y * y; }
      return out;
    });
    // cumulative sums for fast block means
    const cum = sq.map((s) => { const c = new Float64Array(n + 1); for (let i = 0; i < n; i++) c[i + 1] = c[i] + s[i]; return c; });
    const blocks = [];
    for (let st = 0; st + blk <= n; st += step) {
      let z = 0; cum.forEach((c) => { z += (c[st + blk] - c[st]) / blk; });
      blocks.push(z);
    }
    const L = (z) => -0.691 + 10 * Math.log10(z + 1e-20);
    const abs = blocks.filter((z) => L(z) > -70);
    if (!abs.length) return { lufs: -Infinity, shortTerm: blocks.map(L) };
    const meanAbs = abs.reduce((s, z) => s + z, 0) / abs.length;
    const relGate = L(meanAbs) - 10;
    const rel = abs.filter((z) => L(z) > relGate);
    const mean = rel.reduce((s, z) => s + z, 0) / rel.length;
    return { lufs: L(mean), shortTerm: blocks.map(L) };
  }

  /* ---------- pitch (YIN, simplified) ---------- */
  function yinPitch(frame, fs, fmin, fmax) {
    const W = frame.length >> 1;
    const tMin = Math.floor(fs / fmax), tMax = Math.min(W - 1, Math.ceil(fs / fmin));
    const d = new Float32Array(tMax + 1);
    for (let t = 1; t <= tMax; t++) {
      let s = 0;
      for (let i = 0; i < W; i++) { const df = frame[i] - frame[i + t]; s += df * df; }
      d[t] = s;
    }
    let run = 0, best = -1;
    const cmnd = new Float32Array(tMax + 1); cmnd[0] = 1;
    for (let t = 1; t <= tMax; t++) { run += d[t]; cmnd[t] = run > 0 ? d[t] * t / run : 1; }
    for (let t = tMin; t <= tMax; t++) {
      if (cmnd[t] < 0.15) { while (t + 1 <= tMax && cmnd[t + 1] < cmnd[t]) t++; best = t; break; }
    }
    if (best < 0) return { hz: null, clarity: 0 };
    const a = cmnd[best - 1] || cmnd[best], b = cmnd[best], c = cmnd[best + 1] || cmnd[best];
    const den = a + c - 2 * b;
    const shift = den !== 0 ? 0.5 * (a - c) / den : 0;
    return { hz: fs / (best + shift), clarity: 1 - b };
  }

  function percentile(arr, q) {
    if (!arr.length) return NaN;
    const s = Float64Array.from(arr).sort();
    const i = Math.min(s.length - 1, Math.max(0, Math.round(q * (s.length - 1))));
    return s[i];
  }

  /**
   * Analyse an audio buffer. input: { sampleRate, channels: [Float32Array,...] }.
   * Returns a feature object (all dB values are dBFS unless noted).
   */
  function analyze(input, opts) {
    const o = Object.assign({ pitch: true }, opts || {});
    const fs = input.sampleRate;
    const x = toMono(input);
    const n = x.length;
    const dur = n / fs;

    // peak / RMS (gated: frames within 40 dB of the loudest 50 ms frame count as "active")
    let peak = 0; for (let i = 0; i < n; i++) { const a = Math.abs(x[i]); if (a > peak) peak = a; }
    const fr = Math.round(0.05 * fs);
    const frameDb = [];
    for (let st = 0; st + fr <= n; st += fr) {
      let s = 0; for (let i = st; i < st + fr; i++) s += x[i] * x[i];
      frameDb.push(10 * Math.log10(s / fr + 1e-20));
    }
    const maxFrame = frameDb.length ? Math.max.apply(null, frameDb) : -200;
    const gate = Math.max(maxFrame - 40, -70);
    const active = frameDb.filter((v) => v > gate);
    const rmsDb = active.length ? 10 * Math.log10(active.reduce((s, v) => s + Math.pow(10, v / 10), 0) / active.length) : -Infinity;
    const peakDb = D.linToDb(peak);
    const crestDb = peakDb - rmsDb;
    // dynamics: spread of active 50 ms frame levels (95th - 10th percentile), an LRA-like figure in dB
    const dynamicsDb = active.length ? percentile(active, 0.95) - percentile(active, 0.10) : 0;

    // spectrum: average power over active FFT frames
    const win = new Float32Array(FFT_SIZE);
    for (let i = 0; i < FFT_SIZE; i++) win[i] = 0.5 - 0.5 * Math.cos(2 * Math.PI * i / (FFT_SIZE - 1));
    const nb = FFT_SIZE / 2;
    const psd = new Float64Array(nb);
    const re = new Float64Array(FFT_SIZE), im = new Float64Array(FFT_SIZE);
    let frames = 0, centroidSum = 0, centroidW = 0;
    const sibFrames = [];
    const binHz = fs / FFT_SIZE;
    const pcHist = new Array(12).fill(0);
    const f0s = [];
    for (let st = 0; st + FFT_SIZE <= n; st += HOP) {
      let e = 0;
      for (let i = 0; i < FFT_SIZE; i++) { const v = x[st + i]; re[i] = v * win[i]; im[i] = 0; e += v * v; }
      const lvl = 10 * Math.log10(e / FFT_SIZE + 1e-20);
      if (lvl <= gate) continue;
      fft(re, im);
      let num = 0, den = 0, sib = 0, body = 0;
      for (let k = 1; k < nb; k++) {
        const pw = re[k] * re[k] + im[k] * im[k];
        psd[k] += pw;
        const f = k * binHz;
        if (f >= 80 && f <= 16000) { num += f * pw; den += pw; }
        if (f >= 5000 && f <= 10000) sib += pw; else if (f >= 200 && f < 5000) body += pw;
      }
      if (den > 0) { centroidSum += num; centroidW += den; }
      sibFrames.push(10 * Math.log10((sib + 1e-20) / (body + 1e-20)));
      frames++;
    }
    for (let k = 0; k < nb; k++) psd[k] /= Math.max(1, frames);

    // band levels (dB), each band = average of bins within +-1/2 band spacing
    const ratio = Math.pow(16000 / 60, 1 / 23);
    const bandsDb = BAND_FREQS.map((fc) => {
      const lo = fc / Math.sqrt(ratio), hi = fc * Math.sqrt(ratio);
      let s = 0, c = 0;
      for (let k = Math.max(1, Math.floor(lo / binHz)); k <= Math.min(nb - 1, Math.ceil(hi / binHz)); k++) { s += psd[k]; c++; }
      return 10 * Math.log10(s / Math.max(1, c) + 1e-20);
    });
    // tonal shape: bands relative to their power mean (loudness-independent)
    const meanPow = bandsDb.reduce((s, v) => s + Math.pow(10, v / 10), 0) / bandsDb.length;
    const shapeDb = bandsDb.map((v) => v - 10 * Math.log10(meanPow + 1e-20));
    // 56-bar display spectrum (20 Hz - 20 kHz, log-spaced) for the spectrum renderer
    const displayDb = [];
    for (let b = 0; b < DISPLAY_BARS; b++) {
      const lo = 20 * Math.pow(1000, b / DISPLAY_BARS), hi = 20 * Math.pow(1000, (b + 1) / DISPLAY_BARS);
      let s = 0, c = 0;
      for (let k = Math.max(1, Math.floor(lo / binHz)); k <= Math.min(nb - 1, Math.ceil(hi / binHz)); k++) { s += psd[k]; c++; }
      displayDb.push(10 * Math.log10(s / Math.max(1, c) + 1e-20));
    }
    const centroidHz = centroidW > 0 ? centroidSum / centroidW : 0;
    const sibilanceDb = sibFrames.length ? percentile(sibFrames, 0.5) : -60;
    const sibilancePeakDb = sibFrames.length ? percentile(sibFrames, 0.95) : -60;
    // tonal balance summary: low (<250), mid (250-4k), high (>4k) share in dB re total
    const bandSum = (a, b) => { let s = 0; for (let k = 1; k < nb; k++) { const f = k * binHz; if (f >= a && f < b) s += psd[k]; } return s; };
    const tot = bandSum(40, 16000) + 1e-20;
    const balance = { lowDb: 10 * Math.log10(bandSum(40, 250) / tot + 1e-20), midDb: 10 * Math.log10(bandSum(250, 4000) / tot + 1e-20), highDb: 10 * Math.log10(bandSum(4000, 16000) / tot + 1e-20) };

    const loud = integratedLufs([x], fs);

    // ambience estimate: median decay rate after level drops (dB/s) -> pseudo RT60 seconds
    const decays = [];
    for (let i = 2; i < frameDb.length - 6; i++) {
      if (frameDb[i] > gate + 15 && frameDb[i] >= frameDb[i - 1] && frameDb[i] >= frameDb[i + 1]) {
        const a = frameDb[i + 2], b = frameDb[i + 6];
        if (a > b && a - b > 3) decays.push((a - b) / (4 * 0.05));
      }
    }
    const decayRate = decays.length ? percentile(decays, 0.5) : null;
    const ambience = { rt60Estimate: decayRate ? Math.min(8, 60 / decayRate) : null, samples: decays.length };

    // pitch track & key estimate
    let pitch = null;
    if (o.pitch) {
      const pf = Math.round(0.04 * fs), ph = Math.round(0.01 * fs);
      const step = Math.max(1, Math.round(fs / 16000)); // decimate for speed
      const track = [];
      for (let st = 0; st + pf * 2 <= n && track.length < 6000; st += ph) {
        let e = 0; for (let i = st; i < st + pf; i++) e += x[i] * x[i];
        const lvl = 10 * Math.log10(e / pf + 1e-20);
        if (lvl <= gate + 6) { track.push({ t: st / fs, midi: null }); continue; }
        const frame = new Float32Array(Math.floor(pf * 2 / step));
        for (let i = 0; i < frame.length; i++) frame[i] = x[st + i * step];
        const r = yinPitch(frame, fs / step, 70, 1000);
        if (r.hz && r.clarity > 0.8) {
          const m = S.hzToMidi(r.hz);
          track.push({ t: st / fs, midi: m });
          f0s.push(r.hz);
          pcHist[((Math.round(m) % 12) + 12) % 12] += Math.pow(10, lvl / 20);
        } else track.push({ t: st / fs, midi: null });
      }
      const key = S.estimateKey(pcHist);
      const voiced = f0s.length / Math.max(1, track.length);
      pitch = {
        medianHz: f0s.length ? percentile(f0s, 0.5) : null,
        lowHz: f0s.length ? percentile(f0s, 0.05) : null,
        highHz: f0s.length ? percentile(f0s, 0.95) : null,
        voicedRatio: voiced, pcHist, key, track,
      };
      // too few voiced frames -> key estimate is not trustworthy
      if (f0s.length < 100) { pitch.key = Object.assign({}, key, { confidence: Math.min(key.confidence, 0.3), reliable: false }); }
    }

    return {
      sampleRate: fs, duration: dur, analysedSeconds: Math.min(dur, MAX_SECONDS),
      peakDb, rmsDb, crestDb, lufs: loud.lufs, dynamicsDb,
      centroidHz, sibilanceDb, sibilancePeakDb, balance,
      bandFreqs: BAND_FREQS.slice(), bandsDb, shapeDb, displayDb, ambience, pitch,
    };
  }

  /** Decode an audio file (browser only). Returns { sampleRate, channels }. */
  async function decodeFile(file) {
    const AC = root.OfflineAudioContext || root.webkitOfflineAudioContext;
    if (!AC) throw new Error('Audio decoding is not supported in this browser');
    const buf = await file.arrayBuffer();
    const ctx = new AC(1, 1, 44100);
    const ab = await new Promise((res, rej) => {
      const pr = ctx.decodeAudioData(buf, res, rej);
      if (pr && pr.then) pr.then(res, rej);
    });
    const channels = [];
    for (let c = 0; c < Math.min(2, ab.numberOfChannels); c++) channels.push(ab.getChannelData(c));
    return { sampleRate: ab.sampleRate, channels, duration: ab.duration };
  }

  VM.analysis = { analyze, decodeFile, integratedLufs, yinPitch, fft, BAND_FREQS, MAX_SECONDS, percentile };
  if (typeof module !== 'undefined' && module.exports) module.exports = VM.analysis;
})(typeof window !== 'undefined' ? window : globalThis);
