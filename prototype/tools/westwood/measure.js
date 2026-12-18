/* Measures separated vocals with the prototype's analyzer (js/analysis.js) plus extra metrics:
 * stereo spread, pitch-grid statistics (tuning), a grit proxy, an echo proxy and vocal-vs-instrumental loudness.
 * usage: node measure.js name=vocal.wav[,instrumental.wav] ...   -> JSON on stdout */
'use strict';
const P = require('path').resolve(__dirname, '../..') + '/';
global.VM = {};
const D = require(P + 'js/dsp.js');
const S = require(P + 'js/scales.js');
const A = require(P + 'js/analysis.js');
const { readWav } = require(P + 'tests/wav.js');

function db(x) { return 10 * Math.log10(x + 1e-20); }
function pct(a, q) { const s = a.slice().sort((x, y) => x - y); return s.length ? s[Math.min(s.length - 1, Math.floor(q * (s.length - 1)))] : NaN; }

// stereo: side/mid energy ratio over active frames, L/R correlation
function stereo(buf) {
  const [L, R] = buf.channels; if (!R) return null;
  let mm = 0, ss = 0, lr = 0, ll = 0, rr = 0;
  for (let i = 0; i < L.length; i++) { const m = (L[i] + R[i]) / 2, s = (L[i] - R[i]) / 2; mm += m * m; ss += s * s; lr += L[i] * R[i]; ll += L[i] * L[i]; rr += R[i] * R[i]; }
  return { sideToMidDb: db(ss) - db(mm), corr: lr / Math.sqrt(ll * rr + 1e-20) };
}

// pitch behaviour from the analyzer's 10 ms YIN track
function pitchStats(track) {
  const m = track.map((t) => t.midi);
  // global tuning offset (cents) via circular mean of fractional part
  let cx = 0, cy = 0, n = 0;
  for (const v of m) if (v != null) { const a = 2 * Math.PI * (v - Math.round(v)); cx += Math.cos(a); cy += Math.sin(a); n++; }
  const off = Math.atan2(cy, cx) / (2 * Math.PI); // semitones
  const dev = []; // |cents from nearest (offset-corrected) semitone|
  for (const v of m) if (v != null) { const w = v - off; dev.push(Math.abs(w - Math.round(w)) * 100); }
  // notes = runs of voiced frames where successive frames stay within 0.5 semitone
  const segs = []; let cur = [];
  for (const v of m) {
    if (v != null && (!cur.length || Math.abs(v - cur[cur.length - 1]) < 0.5)) cur.push(v);
    else { if (cur.length >= 8) segs.push(cur); cur = v != null ? [v] : []; }
  }
  if (cur.length >= 8) segs.push(cur);
  const inNoteStd = segs.map((s) => { const mu = s.reduce((a, b) => a + b, 0) / s.length; return 100 * Math.sqrt(s.reduce((a, b) => a + (b - mu) * (b - mu), 0) / s.length); });
  // jumps between adjacent voiced frames > 0.5 semitone: how many frames the transition takes
  let jumps = 0, fastJumps = 0;
  for (let i = 1; i < m.length; i++) if (m[i] != null && m[i - 1] != null) {
    const d = Math.abs(m[i] - m[i - 1]);
    if (d > 0.8) { jumps++; if (d > 0.8) fastJumps++; }
  }
  const voiced = m.filter((v) => v != null).length;
  return {
    tuningOffsetCents: Math.round(off * 100),
    within15c: dev.length ? dev.filter((d) => d <= 15).length / dev.length : null,
    medianDevCents: pct(dev, 0.5),
    noteCount: segs.length,
    medianNoteLenMs: segs.length ? pct(segs.map((s) => s.length * 10), 0.5) : null,
    medianInNoteStdCents: inNoteStd.length ? pct(inNoteStd, 0.5) : null,
    stepJumpsPerVoicedSec: voiced ? fastJumps / (voiced / 100) : null,
  };
}

// grit proxy: spectral flatness 1-6 kHz over loud voiced FFT frames (higher = noisier/more distorted harmonics)
function grit(buf) {
  const fs = buf.sampleRate, x = buf.channels.length > 1 ? buf.channels[0].map((v, i) => (v + buf.channels[1][i]) / 2) : buf.channels[0];
  const N = 2048, H = 1024, out = [], lv = [];
  const re = new Float64Array(N), im = new Float64Array(N);
  for (let st = 0; st + N <= x.length; st += H) {
    let e = 0; for (let i = 0; i < N; i++) e += x[st + i] * x[st + i]; lv.push(db(e / N));
  }
  const thr = pct(lv, 0.6);
  let fi = 0;
  for (let st = 0; st + N <= x.length; st += H, fi++) {
    if (lv[fi] < thr) continue;
    for (let i = 0; i < N; i++) { re[i] = x[st + i] * (0.5 - 0.5 * Math.cos(2 * Math.PI * i / (N - 1))); im[i] = 0; }
    fftInPlace(re, im);
    let lg = 0, ar = 0, c = 0;
    for (let k = Math.floor(1000 / (fs / N)); k <= Math.ceil(6000 / (fs / N)); k++) { const p = re[k] * re[k] + im[k] * im[k] + 1e-20; lg += Math.log(p); ar += p; c++; }
    out.push(Math.exp(lg / c) / (ar / c));
  }
  return { flatness1to6k: pct(out, 0.5) };
}
function fftInPlace(re, im) {
  const n = re.length;
  for (let i = 1, j = 0; i < n; i++) { let bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) { [re[i], re[j]] = [re[j], re[i]]; [im[i], im[j]] = [im[j], im[i]]; } }
  for (let len = 2; len <= n; len <<= 1) {
    const ang = -2 * Math.PI / len, wr = Math.cos(ang), wi = Math.sin(ang);
    for (let i = 0; i < n; i += len) { let cr = 1, ci = 0;
      for (let k = 0; k < len / 2; k++) { const a = i + k, b = a + len / 2; const tr = re[b] * cr - im[b] * ci, ti = re[b] * ci + im[b] * cr; re[b] = re[a] - tr; im[b] = im[a] - ti; re[a] += tr; im[a] += ti; const t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t; } }
  }
}

// echo/delay proxy: autocorrelation of the 10 ms RMS envelope (dB, mean-removed) at lags 120-700 ms
function echo(buf) {
  const fs = buf.sampleRate, x = buf.channels[0], h = Math.round(fs * 0.01), env = [];
  for (let st = 0; st + h <= x.length; st += h) { let e = 0; for (let i = st; i < st + h; i++) e += x[i] * x[i]; env.push(Math.sqrt(e / h)); }
  const mu = env.reduce((a, b) => a + b, 0) / env.length, e2 = env.map((v) => v - mu);
  const r0 = e2.reduce((a, b) => a + b * b, 0);
  let best = 0, lag = 0;
  for (let L = 12; L <= 70; L++) { let s = 0; for (let i = L; i < e2.length; i++) s += e2[i] * e2[i - L]; if (s / r0 > best) { best = s / r0; lag = L * 10; } }
  return { envAutocorrPeak: best, lagMs: lag };
}

const out = {};
for (const arg of process.argv.slice(2)) {
  const [name, rest] = arg.split('='); const [vf, inf] = rest.split(',');
  const v = readWav(vf);
  const a = A.analyze(v, { pitch: true });
  const r = {
    lufs: a.lufs, peakDb: a.peakDb, crestDb: a.crestDb, dynamicsDb: a.dynamicsDb, centroidHz: a.centroidHz,
    sibilanceDb: a.sibilanceDb, sibilancePeakDb: a.sibilancePeakDb, balance: a.balance,
    shapeDb: a.shapeDb, bandFreqs: a.bandFreqs, rt60Estimate: a.ambience.rt60Estimate, ambienceSamples: a.ambience.samples,
    f0: a.pitch && { medianHz: a.pitch.medianHz, lowHz: a.pitch.lowHz, highHz: a.pitch.highHz, voicedRatio: a.pitch.voicedRatio },
    key: a.pitch && { key: a.pitch.key.key, scale: a.pitch.key.scale, confidence: a.pitch.key.confidence, reliable: a.pitch.key.reliable },
    pitch: a.pitch && pitchStats(a.pitch.track),
    stereo: stereo(v), grit: grit(v), echo: echo(v),
  };
  if (inf) { const i = readWav(inf); r.vocalMinusInstLU = a.lufs - A.analyze(i, { pitch: false }).lufs; }
  out[name] = r;
}
console.log(JSON.stringify(out, null, 1));
