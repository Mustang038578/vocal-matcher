/* ============================================================
   VOCAL MATCHER v2 — Offline DSP chain (pure JS, no Web Audio)
   ------------------------------------------------------------
   Renders a buffer through the processing chain so the match
   engine can measure the RESULT instead of guessing.
   Implemented as real DSP:
     HPF, 3-band EQ, de-esser, compressor, saturator,
     8-bit (bit depth + sample-rate reduction + character),
     doubler, chorus, tempo delay, reverb, width, output gain.
   NOT implemented as audio DSP (logic/parameters only):
     auto-tune pitch correction, pitch shift, formant shift,
     glide and wobble. See docs/LIMITATIONS.md.
   ============================================================ */
(function (root) {
  'use strict';
  const VM = root.VM = root.VM || {};

  const dbToLin = (db) => Math.pow(10, db / 20);
  const linToDb = (x) => 20 * Math.log10(Math.max(1e-12, x));

  /* ---------- RBJ biquads ---------- */
  function biquad(type, fs, f0, gainDb, q) {
    const A = Math.pow(10, gainDb / 40);
    const w0 = 2 * Math.PI * Math.min(f0, fs * 0.45) / fs;
    const cs = Math.cos(w0), sn = Math.sin(w0);
    const alpha = sn / (2 * q);
    let b0, b1, b2, a0, a1, a2;
    switch (type) {
      case 'hp':
        b0 = (1 + cs) / 2; b1 = -(1 + cs); b2 = (1 + cs) / 2; a0 = 1 + alpha; a1 = -2 * cs; a2 = 1 - alpha; break;
      case 'lp':
        b0 = (1 - cs) / 2; b1 = 1 - cs; b2 = (1 - cs) / 2; a0 = 1 + alpha; a1 = -2 * cs; a2 = 1 - alpha; break;
      case 'bp':
        b0 = alpha; b1 = 0; b2 = -alpha; a0 = 1 + alpha; a1 = -2 * cs; a2 = 1 - alpha; break;
      case 'peak':
        b0 = 1 + alpha * A; b1 = -2 * cs; b2 = 1 - alpha * A; a0 = 1 + alpha / A; a1 = -2 * cs; a2 = 1 - alpha / A; break;
      case 'lowshelf': {
        const s2 = 2 * Math.sqrt(A) * alpha;
        b0 = A * ((A + 1) - (A - 1) * cs + s2); b1 = 2 * A * ((A - 1) - (A + 1) * cs); b2 = A * ((A + 1) - (A - 1) * cs - s2);
        a0 = (A + 1) + (A - 1) * cs + s2; a1 = -2 * ((A - 1) + (A + 1) * cs); a2 = (A + 1) + (A - 1) * cs - s2; break;
      }
      case 'highshelf': {
        const s2 = 2 * Math.sqrt(A) * alpha;
        b0 = A * ((A + 1) + (A - 1) * cs + s2); b1 = -2 * A * ((A - 1) + (A + 1) * cs); b2 = A * ((A + 1) + (A - 1) * cs - s2);
        a0 = (A + 1) - (A - 1) * cs + s2; a1 = 2 * ((A - 1) - (A + 1) * cs); a2 = (A + 1) - (A - 1) * cs - s2; break;
      }
      default: throw new Error('biquad type ' + type);
    }
    return { b0: b0 / a0, b1: b1 / a0, b2: b2 / a0, a1: a1 / a0, a2: a2 / a0, z1: 0, z2: 0 };
  }
  function bqTick(f, x) {
    const y = f.b0 * x + f.z1;
    f.z1 = f.b1 * x - f.a1 * y + f.z2;
    f.z2 = f.b2 * x - f.a2 * y;
    return y;
  }
  function filterInPlace(buf, f) { for (let i = 0; i < buf.length; i++) buf[i] = bqTick(f, buf[i]); }
  /** Magnitude (dB) of a biquad at frequency f. */
  function bqMagDb(c, fs, f) {
    const w = 2 * Math.PI * f / fs;
    const re = (a, b, c2) => a + b * Math.cos(w) + c2 * Math.cos(2 * w);
    const im = (b, c2) => -(b * Math.sin(w) + c2 * Math.sin(2 * w));
    const nr = re(c.b0, c.b1, c.b2), ni = im(c.b1, c.b2);
    const dr = re(1, c.a1, c.a2), di = im(c.a1, c.a2);
    return 10 * Math.log10((nr * nr + ni * ni) / (dr * dr + di * di) + 1e-30);
  }

  /** Static EQ curve (dB) of the EQ module at the given frequencies — used by the match fitter. */
  function eqCurveDb(p, fs, freqs) {
    const fl = eqFilters(p, fs);
    return freqs.map((f) => fl.reduce((s, c) => s + bqMagDb(c, fs, f), 0));
  }
  function eqFilters(p, fs) {
    const fl = [];
    if (p['eq.hpf'] > 20) fl.push(biquad('hp', fs, p['eq.hpf'], 0, 0.707));
    if (p['eq.lowGain']) fl.push(biquad('lowshelf', fs, p['eq.lowFreq'], p['eq.lowGain'], 0.707));
    if (p['eq.midGain']) fl.push(biquad('peak', fs, p['eq.midFreq'], p['eq.midGain'], p['eq.midQ']));
    if (p['eq.highGain']) fl.push(biquad('highshelf', fs, p['eq.highFreq'], p['eq.highGain'], 0.707));
    if (p['eq.lpf'] < 19999) fl.push(biquad('lp', fs, p['eq.lpf'], 0, 0.707));
    return fl;
  }

  /* ---------- modules (mono, in place) ---------- */
  function runEq(x, p, fs) { eqFilters(p, fs).forEach((f) => filterInPlace(x, f)); }

  /**
   * Split-band de-esser: a band-pass sidechain (centre = freq, Q from width) drives gain reduction applied
   * only to the high band (high-pass at freq * 0.7). amount 100 % -> up to 12 dB reduction.
   */
  function runDeess(x, p, fs) {
    const amt = p['deess.amount'] / 100;
    if (amt <= 0) return;
    const f0 = p['deess.freq'];
    const q = 1 / Math.max(0.1, p['deess.width']);
    const sc = biquad('bp', fs, f0, 0, q);
    const hpA = biquad('hp', fs, f0 * 0.7, 0, 0.707);
    const maxRed = 12 * amt;
    // threshold relative to programme: a running full-band level
    const atk = Math.exp(-1 / (0.001 * fs)), rel = Math.exp(-1 / (0.06 * fs));
    const slow = Math.exp(-1 / (0.3 * fs));
    let env = 0, full = 0, g = 1;
    for (let i = 0; i < x.length; i++) {
      const s = x[i];
      const b = bqTick(sc, s);
      const e = b * b; env = e > env ? atk * env + (1 - atk) * e : rel * env + (1 - rel) * e;
      full = slow * full + (1 - slow) * s * s;
      // over: how much the sibilant band exceeds (full level - 6 dB)
      const over = 10 * Math.log10((env + 1e-12) / (full * 0.25 + 1e-12));
      const red = Math.min(maxRed, Math.max(0, over) * amt * 1.2);
      const target = dbToLin(-red);
      g = target < g ? 0.6 * g + 0.4 * target : 0.995 * g + 0.005 * target;
      // high band = HP(s); output = s - hi + hi*g  (identical to s when g = 1, so no phase colouring at rest)
      const hi = bqTick(hpA, s);
      x[i] = s - hi + hi * g;
    }
  }

  /** Feed-forward RMS-ish compressor with soft knee, attack/release, makeup and parallel mix. */
  function runComp(x, p, fs) {
    const thr = p['comp.threshold'], ratio = p['comp.ratio'], knee = p['comp.knee'];
    const atk = Math.exp(-1 / (Math.max(0.1, p['comp.attack']) * 0.001 * fs));
    const rel = Math.exp(-1 / (Math.max(10, p['comp.release']) * 0.001 * fs));
    const makeup = dbToLin(p['comp.makeup']);
    const mix = p['comp.mix'] / 100;
    const det = Math.exp(-1 / (0.005 * fs));
    let lvl = 0, grDb = 0, maxGr = 0, grSum = 0, grN = 0;
    for (let i = 0; i < x.length; i++) {
      const s = x[i];
      lvl = det * lvl + (1 - det) * s * s;
      const inDb = 10 * Math.log10(lvl + 1e-12) + 3; // RMS -> approx. peak-ish
      const over = inDb - thr;
      let want;
      if (2 * over < -knee) want = 0;
      else if (2 * Math.abs(over) <= knee && knee > 0) want = (1 / ratio - 1) * Math.pow(over + knee / 2, 2) / (2 * knee);
      else want = (1 / ratio - 1) * over;
      want = -want; // positive dB of reduction
      grDb = want > grDb ? atk * grDb + (1 - atk) * want : rel * grDb + (1 - rel) * want;
      if (grDb > maxGr) maxGr = grDb;
      if (lvl > 1e-5) { grSum += grDb; grN++; } // average over non-silent samples (> -50 dBFS)
      const wet = s * dbToLin(-grDb) * makeup;
      x[i] = s * (1 - mix) + wet * mix;
    }
    return { max: maxGr, avg: grN ? grSum / grN : 0 };
  }

  /**
   * Saturator: tape (tanh), tube (asymmetric -> even harmonics), hard (clip).
   * Small-signal gain is unity (output is divided by the pre-gain), so drive adds harmonics and
   * peak compression without a level jump. tone = tilt EQ (dB, + = brighter) on the wet path.
   */
  function runSat(x, p, fs) {
    const drive = p['sat.drive'] / 100, mix = p['sat.mix'] / 100;
    if (drive <= 0 || mix <= 0) return;
    const pre = dbToLin(drive * 18);
    const ch = p['sat.character'];
    const tone = p['sat.tone'];
    const tilt = tone ? [biquad('lowshelf', fs, 800, -tone / 2, 0.707), biquad('highshelf', fs, 2500, tone / 2, 0.707)] : [];
    const dcBlock = biquad('hp', fs, 15, 0, 0.707);
    for (let i = 0; i < x.length; i++) {
      const s = x[i];
      const u = s * pre;
      let y;
      if (ch === 'tube') y = Math.tanh(u + 0.15 * u * u);
      else if (ch === 'hard') y = Math.max(-1, Math.min(1, u));
      else y = Math.tanh(u);
      y = bqTick(dcBlock, y / pre);
      for (const f of tilt) y = bqTick(f, y);
      x[i] = s * (1 - mix) + y * mix;
    }
  }

  /** 8-bit / bitcrusher: sample-rate reduction (hold), bit-depth quantisation, character, wet mix. */
  function runBitcrush(x, p, fs) {
    const bits = p['shifter.bitDepth'], hold = Math.max(1, p['shifter.srReduce']);
    const mix = p['shifter.bitMix'] / 100, ch = p['shifter.character'];
    const levels = Math.pow(2, bits - 1);
    const post = ch === 'warm' ? biquad('lp', fs, Math.min(fs * 0.45, (fs / hold) * 0.45), 0, 0.707) : null;
    const grit = ch === 'gritty' ? 2.2 : 1;
    let held = 0;
    for (let i = 0; i < x.length; i++) {
      const s = x[i];
      if (i % hold === 0) {
        let v = s * grit;
        if (ch === 'gritty') v = Math.tanh(v) / Math.tanh(grit);
        held = Math.round(v * levels) / levels;
      }
      let y = held;
      if (post) y = bqTick(post, y);
      x[i] = s * (1 - mix) + y * mix;
    }
  }

  /* ---------- stereo-creating effects ---------- */
  function modDelayRead(buf, idx, delaySamples) {
    const pos = idx - delaySamples;
    if (pos < 0) return 0;
    const i0 = Math.floor(pos), fr = pos - i0;
    return buf[i0] * (1 - fr) + (i0 + 1 < buf.length ? buf[i0 + 1] : 0) * fr;
  }
  /** Doubler: two short delayed, slowly detuned copies panned L/R. */
  function runDouble(L, R, src, p, fs) {
    const mix = p['double.mix'] / 100;
    if (mix <= 0) return;
    const base = p['double.delay'] * 0.001 * fs;
    const depth = (Math.pow(2, p['double.detune'] / 1200) - 1) * fs * 0.25; // samples of modulation
    const width = p['double.width'] / 100;
    const g = mix * 0.7;
    for (let i = 0; i < src.length; i++) {
      const t = i / fs;
      const a = modDelayRead(src, i, base + depth * (1 + Math.sin(2 * Math.PI * 0.31 * t)));
      const b = modDelayRead(src, i, base * 1.37 + depth * (1 + Math.sin(2 * Math.PI * 0.23 * t + 1.7)));
      L[i] += g * (a * (0.5 + 0.5 * width) + b * (0.5 - 0.5 * width));
      R[i] += g * (b * (0.5 + 0.5 * width) + a * (0.5 - 0.5 * width));
    }
  }
  function runChorus(L, R, p, fs) {
    const mix = p['chorus.mix'] / 100;
    if (mix <= 0) return;
    const rate = p['chorus.rate'], depth = p['chorus.depth'] / 100 * 0.004 * fs, base = 0.012 * fs;
    const l0 = Float32Array.from(L), r0 = Float32Array.from(R);
    for (let i = 0; i < L.length; i++) {
      const ph = 2 * Math.PI * rate * i / fs;
      L[i] = l0[i] * (1 - mix * 0.5) + mix * 0.5 * modDelayRead(l0, i, base + depth * (1 + Math.sin(ph)));
      R[i] = r0[i] * (1 - mix * 0.5) + mix * 0.5 * modDelayRead(r0, i, base + depth * (1 + Math.cos(ph)));
    }
  }
  const DIV_BEATS = { '1/16': 0.25, '1/8': 0.5, '1/8d': 0.75, '1/4': 1, '1/4d': 1.5, '1/2': 2 };
  function runDelay(L, R, p, fs) {
    const mix = p['delay.mix'] / 100;
    if (mix <= 0) return;
    const d = Math.max(1, Math.round((60 / p['global.tempo']) * DIV_BEATS[p['delay.division']] * fs));
    const fb = p['delay.feedback'] / 100;
    const lpL = biquad('lp', fs, p['delay.tone'], 0, 0.707), lpR = biquad('lp', fs, p['delay.tone'], 0, 0.707);
    const bl = new Float32Array(d), br = new Float32Array(d);
    let w = 0;
    for (let i = 0; i < L.length; i++) {
      const yl = bl[w], yr = br[w];
      // ping-pong: left feeds right
      bl[w] = bqTick(lpL, L[i] + yr * fb);
      br[w] = bqTick(lpR, yl * fb);
      L[i] += mix * yl; R[i] += mix * yr;
      w = (w + 1) % d;
    }
  }
  /** Freeverb-style reverb: 8 parallel damped combs + 4 allpasses per channel, pre-delay, tone. */
  function runReverb(L, R, p, fs) {
    const mix = p['reverb.mix'] / 100;
    if (mix <= 0) return;
    const scale = fs / 44100;
    const combT = [1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617];
    const apT = [556, 441, 341, 225];
    const decay = p['reverb.decay'];
    const pre = Math.round(p['reverb.predelay'] * 0.001 * fs);
    const damp = Math.max(0, Math.min(0.9, 1 - p['reverb.tone'] / 12000));
    const mk = (spread) => ({
      combs: combT.map((t) => {
        const len = Math.round((t + spread) * scale);
        // feedback for RT60 = decay: g = 10^(-3 * len / (fs * decay))
        return { buf: new Float32Array(len), i: 0, fb: Math.pow(10, -3 * len / (fs * decay)), lp: 0 };
      }),
      aps: apT.map((t) => ({ buf: new Float32Array(Math.round((t + spread) * scale)), i: 0 })),
    });
    const chL = mk(0), chR = mk(23);
    const preL = new Float32Array(pre + 1), preR = new Float32Array(pre + 1);
    let pw = 0;
    const tick = (ch, input) => {
      let out = 0;
      for (const c of ch.combs) {
        const y = c.buf[c.i];
        c.lp = y * (1 - damp) + c.lp * damp;
        c.buf[c.i] = input + c.lp * c.fb;
        c.i = (c.i + 1) % c.buf.length;
        out += y;
      }
      for (const a of ch.aps) {
        const b = a.buf[a.i];
        const y = -out + b;
        a.buf[a.i] = out + b * 0.5;
        a.i = (a.i + 1) % a.buf.length;
        out = y;
      }
      return out;
    };
    const gIn = 0.015;
    for (let i = 0; i < L.length; i++) {
      const inMono = (L[i] + R[i]) * 0.5 * gIn;
      preL[pw] = inMono; preR[pw] = inMono;
      const rd = (pw + 1) % preL.length;
      const xl = pre ? preL[rd] : inMono, xr = pre ? preR[rd] : inMono;
      pw = rd;
      const wl = tick(chL, xl), wr = tick(chR, xr);
      L[i] += mix * wl * 3; R[i] += mix * wr * 3;
    }
  }

  /**
   * Safety limiter (stereo-linked, 5 ms look-ahead, 80 ms release). Output peaks never exceed the ceiling.
   * Returns { max, avg } gain reduction in dB (avg over samples where it is active).
   */
  function runLimiter(L, R, ceilingDb, fs) {
    const ceil = dbToLin(ceilingDb === undefined ? -1 : ceilingDb);
    const n = L.length, la = Math.max(1, Math.round(0.005 * fs));
    const rel = Math.exp(-1 / (0.08 * fs));
    // required gain per sample, then min over the look-ahead window (sliding minimum via deque)
    const need = new Float32Array(n);
    for (let i = 0; i < n; i++) { const a = Math.max(Math.abs(L[i]), Math.abs(R[i])); need[i] = a > ceil ? ceil / a : 1; }
    const minWin = new Float32Array(n); const dq = []; let head = 0;
    for (let i = 0; i < n + la; i++) {
      if (i < n) { while (dq.length > head && need[dq[dq.length - 1]] >= need[i]) dq.pop(); dq.push(i); }
      const out = i - la;
      if (out >= 0) { while (dq[head] < out - la) head++; minWin[out] = need[dq[head]]; }
    }
    let g = 1, maxR = 0, sum = 0, cnt = 0;
    for (let i = 0; i < n; i++) {
      const t = minWin[i];
      g = t < g ? t : rel * g + (1 - rel) * t;
      if (g > t) g = t;
      L[i] *= g; R[i] *= g;
      const db = -linToDb(g);
      if (db > 0.01) { sum += db; cnt++; if (db > maxR) maxR = db; }
    }
    return { max: maxR, avg: cnt ? sum / cnt : 0, activeRatio: cnt / Math.max(1, n) };
  }

  /**
   * Render a mono or stereo buffer through the chain.
   * input: { sampleRate, channels: [Float32Array, ...] }
   * Returns { sampleRate, channels: [L, R], info: { maxGainReductionDb, peakDb, clipped } }.
   * Module order: EQ -> De-ess -> Comp -> Sat -> 8-bit -> Double -> Chorus -> Delay -> Reverb -> Width -> Output -> Safety limiter.
   * (Auto-tune and pitch/formant would sit first; they are not rendered — see header.)
   */
  function render(input, params, opts) {
    const fs = input.sampleRate;
    const p = params;
    const n = input.channels[0].length;
    const mono = new Float32Array(n);
    input.channels.forEach((c) => { for (let i = 0; i < n; i++) mono[i] += c[i] / input.channels.length; });
    if (p['global.bypass']) {
      return { sampleRate: fs, channels: [mono, Float32Array.from(mono)], info: { bypassed: true, maxGainReductionDb: 0, peakDb: peakDb([mono]) } };
    }
    let gr = { max: 0, avg: 0 };
    if (p['eq.on']) runEq(mono, p, fs);
    if (p['deess.on']) runDeess(mono, p, fs);
    if (p['comp.on']) gr = runComp(mono, p, fs);
    if (p['sat.on']) runSat(mono, p, fs);
    if (p['shifter.on'] && p['shifter.bitMode']) runBitcrush(mono, p, fs);
    const L = Float32Array.from(mono), R = Float32Array.from(mono);
    if (!(opts && opts.dryOnlyTime)) {
      if (p['double.on']) runDouble(L, R, mono, p, fs);
      if (p['chorus.on']) runChorus(L, R, p, fs);
      if (p['delay.on']) runDelay(L, R, p, fs);
      if (p['reverb.on']) runReverb(L, R, p, fs);
    }
    const w = p['global.width'] / 100, out = dbToLin(p['global.output']);
    for (let i = 0; i < n; i++) {
      const m = (L[i] + R[i]) * 0.5, s = (L[i] - R[i]) * 0.5 * w;
      L[i] = (m + s) * out; R[i] = (m - s) * out;
    }
    const lim = runLimiter(L, R, p['global.ceiling'], fs);
    const pk = peakDb([L, R]);
    return { sampleRate: fs, channels: [L, R], info: { maxGainReductionDb: gr.max, avgGainReductionDb: gr.avg,
      limiterMaxDb: lim.max, limiterAvgDb: lim.avg, peakDb: pk, clipped: pk > 0 } };
  }
  function peakDb(chs) {
    let m = 0;
    chs.forEach((c) => { for (let i = 0; i < c.length; i++) { const a = Math.abs(c[i]); if (a > m) m = a; } });
    return linToDb(m);
  }

  VM.dsp = { biquad, bqTick, bqMagDb, eqCurveDb, render, dbToLin, linToDb, peakDb };
  if (typeof module !== 'undefined' && module.exports) module.exports = VM.dsp;
})(typeof window !== 'undefined' ? window : globalThis);
