/* ============================================================
   VOCAL MATCHER v2 — Match engine
   ------------------------------------------------------------
   Closed loop: propose parameters from measured differences,
   render the user's vocal through the real JS chain (dsp.js),
   re-measure, refine. Match Quality % is computed from the
   measured distance between reference and processed result.
   Modules the engine sets: EQ (HPF/low/mid/high), De-esser,
   Compressor, Reverb (mix/decay), Output gain, and Auto-Tune
   key/scale (only if the key estimate is reliable).
   Creative modules (saturation, 8-bit, pitch/formant, doubler,
   chorus, delay) are left as the user/preset set them.
   ============================================================ */
(function (root) {
  'use strict';
  const VM = root.VM = root.VM || {};
  const P = VM.params || (typeof require !== 'undefined' ? require('./params.js') : null);
  const D = VM.dsp || (typeof require !== 'undefined' ? require('./dsp.js') : null);
  const A = VM.analysis || (typeof require !== 'undefined' ? require('./analysis.js') : null);

  const EQ_LIMIT = 9;          // no extreme boosts/cuts from Match
  const ITERATIONS = 4;
  const KEY_CONFIDENCE_MIN = 0.6;

  const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v));
  const tick = () => new Promise((r) => setTimeout(r, 0));

  /* ---------- quality ---------- */
  const METRICS = [
    // id, weight, scale (distance at which the per-metric score drops to 37 %), label
    ['tonal', 0.35, 4, 'Tonal balance (dB RMS)'],
    ['centroid', 0.15, 0.35, 'Spectral centroid (octaves)'],
    ['sibilance', 0.15, 5, 'Sibilance (dB)'],
    ['crest', 0.15, 4, 'Crest factor (dB)'],
    ['dynamics', 0.10, 6, 'Dynamics (dB)'],
    ['loudness', 0.10, 4, 'Loudness (LU)'],
  ];
  function distances(ref, out) {
    let s = 0, c = 0;
    ref.bandFreqs.forEach((f, i) => {
      if (f < 100 || f > 12000) return;
      const d = ref.shapeDb[i] - out.shapeDb[i]; s += d * d; c++;
    });
    return {
      tonal: Math.sqrt(s / Math.max(1, c)),
      centroid: Math.abs(Math.log2(Math.max(1, ref.centroidHz) / Math.max(1, out.centroidHz))),
      sibilance: Math.abs(ref.sibilanceDb - out.sibilanceDb),
      crest: Math.abs(ref.crestDb - out.crestDb),
      dynamics: Math.abs(ref.dynamicsDb - out.dynamicsDb),
      loudness: Number.isFinite(ref.lufs) && Number.isFinite(out.lufs) ? Math.abs(ref.lufs - out.lufs) : 20,
    };
  }
  /** Match Quality 0..100 from measured feature distances (100 = identical on every metric). */
  function quality(ref, out) {
    const d = distances(ref, out);
    let sum = 0;
    const parts = {};
    METRICS.forEach(([id, w, sc]) => { const m = d[id] / sc; sum += w * m; parts[id] = Math.round(100 * Math.exp(-m)); });
    return { score: Math.round(100 * Math.exp(-sum)), parts, distances: d };
  }

  /* ---------- parameter proposal ---------- */
  function bandMean(feat, resid, lo, hi) {
    let s = 0, c = 0;
    feat.bandFreqs.forEach((f, i) => { if (f >= lo && f < hi) { s += resid[i]; c++; } });
    return c ? s / c : 0;
  }
  function setIfFree(p, locks, id, v) { if (!locks.has(id)) p[id] = P.sanitize(id, v); }

  /* ---------- least-squares EQ fit ---------- */
  function solve(Am, b) { // Gaussian elimination, small dense systems
    const n = b.length, M = Am.map((r, i) => r.concat([b[i]]));
    for (let c = 0; c < n; c++) {
      let piv = c; for (let r = c + 1; r < n; r++) if (Math.abs(M[r][c]) > Math.abs(M[piv][c])) piv = r;
      [M[c], M[piv]] = [M[piv], M[c]];
      if (Math.abs(M[c][c]) < 1e-12) return null;
      for (let r = 0; r < n; r++) if (r !== c) { const k = M[r][c] / M[c][c]; for (let j = c; j <= n; j++) M[r][j] -= k * M[c][j]; }
    }
    return M.map((r, i) => r[n] / r[i]);
  }
  const EQ_GAINS = ['eq.lowGain', 'eq.midGain', 'eq.highGain'];
  /** Unit (1 dB) response of each EQ band at the analysis band centres, for given freqs/Q. */
  function eqBasis(fs, freqs, cfg) {
    const one = (o) => D.eqCurveDb(Object.assign({ 'eq.hpf': 0, 'eq.lowGain': 0, 'eq.midGain': 0, 'eq.highGain': 0,
      'eq.lowFreq': cfg.lowFreq, 'eq.midFreq': cfg.midFreq, 'eq.midQ': cfg.midQ, 'eq.highFreq': cfg.highFreq }, o), fs, freqs).map((v) => v / 6);
    return [one({ 'eq.lowGain': 6 }), one({ 'eq.midGain': 6 }), one({ 'eq.highGain': 6 })];
  }
  const bandWeight = (f) => (f >= 100 && f <= 12000 ? 1 : 0.3);
  /**
   * Fit increments of the free EQ gains (+ a free level offset, since shapes are level-normalised)
   * to the residual curve. Ridge penalty keeps gains small when the data does not demand them.
   */
  function fitGains(resid, freqs, basis, free, lambda) {
    const cols = free.map((i) => basis[i]).concat([freqs.map(() => 1)]);
    const n = cols.length;
    const AtA = Array.from({ length: n }, () => new Array(n).fill(0)), Atb = new Array(n).fill(0);
    freqs.forEach((f, k) => {
      const w = bandWeight(f);
      for (let i = 0; i < n; i++) {
        Atb[i] += w * cols[i][k] * resid[k];
        for (let j = 0; j < n; j++) AtA[i][j] += w * cols[i][k] * cols[j][k];
      }
    });
    for (let i = 0; i < n - 1; i++) AtA[i][i] += lambda;
    const x = solve(AtA, Atb) || new Array(n).fill(0);
    return x.slice(0, free.length);
  }
  function weightedErr(resid, freqs, basis, gains) {
    // error after applying gains, with best constant offset removed
    const r = resid.map((v, k) => v - gains.reduce((s, g, i) => s + g * basis[i][k], 0));
    let sw = 0, so = 0; freqs.forEach((f, k) => { const w = bandWeight(f); sw += w; so += w * r[k]; });
    const off = so / sw;
    let e = 0; freqs.forEach((f, k) => { e += bandWeight(f) * (r[k] - off) ** 2; });
    return e / sw;
  }

  /** One refinement step: adjust p (in place) from reference features vs. measured output features. */
  function refine(p, ref, out, locks, iter) {
    const fs = ref.sampleRate, freqs = ref.bandFreqs;
    const resid = ref.shapeDb.map((v, i) => v - out.shapeDb[i]);
    const free = [0, 1, 2].filter((i) => !locks.has(EQ_GAINS[i]));
    const cur = EQ_GAINS.map((id) => p[id]);
    const applyFit = (cfg, inc, damp) => {
      const g = cur.slice();
      free.forEach((bi, j) => { g[bi] = clamp(cur[bi] + damp * inc[j], -EQ_LIMIT, EQ_LIMIT); });
      return g;
    };
    if (free.length) {
      if (iter === 0) {
        // search centre frequencies / Q / shelf corner, least-squares gains for each candidate
        const mids = locks.has('eq.midFreq') ? [p['eq.midFreq']] : [400, 600, 900, 1400, 2000, 2800, 3800, 5000];
        const qs = locks.has('eq.midQ') ? [p['eq.midQ']] : [0.7, 1.2];
        const highs = locks.has('eq.highFreq') ? [p['eq.highFreq']] : [5000, 7000, 9000, 12000];
        const lows = locks.has('eq.lowFreq') ? [p['eq.lowFreq']] : [150, 250];
        let best = null;
        lows.forEach((lowFreq) => mids.forEach((midFreq) => qs.forEach((midQ) => highs.forEach((highFreq) => {
          const cfg = { lowFreq, midFreq, midQ, highFreq };
          const basis = eqBasis(fs, freqs, cfg);
          const inc = fitGains(resid, freqs, basis, free, 0.05);
          const g = applyFit(cfg, inc, 1);
          const delta = g.map((v, i) => v - cur[i]);
          const e = weightedErr(resid, freqs, basis, delta) + 0.002 * delta.reduce((s, v) => s + v * v, 0);
          if (!best || e < best.e) best = { e, cfg, g };
        }))));
        p['eq.lowFreq'] = best.cfg.lowFreq; p['eq.midFreq'] = best.cfg.midFreq; p['eq.midQ'] = best.cfg.midQ; p['eq.highFreq'] = best.cfg.highFreq;
        EQ_GAINS.forEach((id, i) => setIfFree(p, locks, id, best.g[i]));
      } else {
        const cfg = { lowFreq: p['eq.lowFreq'], midFreq: p['eq.midFreq'], midQ: p['eq.midQ'], highFreq: p['eq.highFreq'] };
        const basis = eqBasis(fs, freqs, cfg);
        const inc = fitGains(resid, freqs, basis, free, 0.1);
        const g = applyFit(cfg, inc, 0.7);
        EQ_GAINS.forEach((id, i) => setIfFree(p, locks, id, g[i]));
      }
    }
    // HPF: if the reference has much less sub-bass than our output, raise the HPF
    const sub = bandMean(ref, resid, 55, 95) - bandMean(ref, resid, 150, 400);
    if (iter === 0) setIfFree(p, locks, 'eq.hpf', sub < -8 ? 120 : sub < -4 ? 100 : 80);
    setIfFree(p, locks, 'eq.on', true);

    // de-esser: reduce sibilance only when ours is above the reference
    const sibOver = out.sibilancePeakDb - ref.sibilancePeakDb;
    if (sibOver > 1) {
      setIfFree(p, locks, 'deess.on', true);
      setIfFree(p, locks, 'deess.amount', clamp(p['deess.amount'] + sibOver * 6, 0, 85));
    } else if (sibOver < -2 && p['deess.amount'] > 0) {
      setIfFree(p, locks, 'deess.amount', clamp(p['deess.amount'] + sibOver * 4, 0, 85));
    }

    // compressor: crest & dynamics towards the reference
    const crestOver = out.crestDb - ref.crestDb;
    const dynOver = out.dynamicsDb - ref.dynamicsDb;
    const want = 0.6 * crestOver + 0.4 * dynOver;
    if (Math.abs(want) > 0.5) {
      setIfFree(p, locks, 'comp.on', true);
      if (iter === 0) setIfFree(p, locks, 'comp.threshold', clamp(out.rmsDb + 4, -40, -6));
      setIfFree(p, locks, 'comp.threshold', clamp(p['comp.threshold'] - want * 0.8, -40, -6));
      setIfFree(p, locks, 'comp.ratio', clamp(p['comp.ratio'] + want * 0.25, 1.5, 6));
    }

    // reverb (ambience estimate): only add, never claim to remove baked-in room
    const rr = ref.ambience.rt60Estimate, ro = out.ambience.rt60Estimate;
    if (rr && ro !== null) {
      const diff = rr - ro;
      if (diff > 0.25) {
        setIfFree(p, locks, 'reverb.on', true);
        setIfFree(p, locks, 'reverb.decay', clamp(rr * 1.2, 0.4, 4));
        setIfFree(p, locks, 'reverb.mix', clamp(p['reverb.mix'] + diff * 10, 0, 35));
      } else if (diff < -0.25 && p['reverb.mix'] > 0) {
        setIfFree(p, locks, 'reverb.mix', clamp(p['reverb.mix'] + diff * 10, 0, 35));
      }
    }

    // loudness: output gain to the reference's integrated loudness (the end-of-chain safety limiter keeps peaks
    // under the ceiling, so no separate peak cap is needed here)
    if (Number.isFinite(ref.lufs) && Number.isFinite(out.lufs)) {
      setIfFree(p, locks, 'global.output', clamp(p['global.output'] + (ref.lufs - out.lufs), -24, 12));
    }
  }

  /**
   * Run a match.
   * refBuf/tgtBuf: { sampleRate, channels }; current: full param object; opts: { locks:Set|Array, intensity 0..100, onProgress(fraction, label) }
   * Returns { params, proposed, before, after, refFeatures, tgtFeatures, outFeatures, keyApplied, keyEstimate, info }.
   */
  async function runMatch(refBuf, tgtBuf, current, opts) {
    const o = Object.assign({ intensity: 100, onProgress: null, iterations: ITERATIONS }, opts || {});
    const locks = new Set(o.locks || []);
    const prog = async (f, l) => { if (o.onProgress) o.onProgress(f, l); await tick(); };

    await prog(0.02, 'Analysing reference');
    const ref = A.analyze(refBuf);
    await prog(0.15, 'Analysing your vocal');
    const tgt = A.analyze(tgtBuf);

    // "before": your vocal through the current settings
    await prog(0.25, 'Measuring current settings');
    const beforeOut = A.analyze(D.render(tgtBuf, current), { pitch: false });
    const before = quality(ref, beforeOut);

    // start from neutral matched modules (locked params keep their current values)
    const p = Object.assign({}, current);
    [['eq.lowGain', 0], ['eq.midGain', 0], ['eq.highGain', 0], ['eq.midQ', 0.9], ['eq.lowFreq', 180], ['eq.highFreq', 9000],
      ['deess.amount', 0], ['deess.freq', 6500], ['deess.width', 1],
      ['comp.ratio', 2.5], ['comp.attack', 10], ['comp.release', 120], ['comp.makeup', 0], ['comp.knee', 6], ['comp.mix', 100],
      ['reverb.mix', 0], ['global.output', 0]].forEach(([id, v]) => setIfFree(p, locks, id, v));
    let out = A.analyze(D.render(tgtBuf, p), { pitch: false });
    let bestP = Object.assign({}, p), bestQ = quality(ref, out).score;
    for (let it = 0; it < o.iterations; it++) {
      await prog(0.3 + 0.6 * it / o.iterations, 'Matching (pass ' + (it + 1) + ' of ' + o.iterations + ')');
      refine(p, ref, out, locks, it);
      const r = D.render(tgtBuf, p);
      out = A.analyze(r, { pitch: false });
      const q = quality(ref, out).score;
      if (q >= bestQ) { bestQ = q; bestP = Object.assign({}, p); }
    }
    const proposed = bestP;

    // key / scale from the REFERENCE (estimate; applied only when reliable and unlocked)
    const keyEst = ref.pitch ? ref.pitch.key : null;
    let keyApplied = false;
    if (keyEst && keyEst.key && keyEst.reliable && keyEst.confidence >= KEY_CONFIDENCE_MIN) {
      if (!locks.has('autotune.key') && !locks.has('autotune.scale')) {
        proposed['autotune.key'] = keyEst.key; proposed['autotune.scale'] = keyEst.scale; keyApplied = true;
      }
    }

    // intensity: blend from the current settings towards the proposal
    const k = clamp(o.intensity, 0, 100) / 100;
    const final = Object.assign({}, current);
    Object.keys(proposed).forEach((id) => {
      if (locks.has(id) || !P.has(id)) return;
      const d = P.def(id);
      if (!d.preset && id !== 'global.output') return;
      const a = current[id], b = proposed[id];
      if (a === b) return;
      if (typeof a === 'number' && typeof b === 'number' && d.type !== 'choice' && d.type !== 'mask') final[id] = P.sanitize(id, a + (b - a) * k);
      else if (k > 0) final[id] = b;
    });

    await prog(0.95, 'Verifying result');
    const finalRender = D.render(tgtBuf, final);
    const outF = A.analyze(finalRender, { pitch: false });
    const after = quality(ref, outF);
    await prog(1, 'Done');
    return {
      params: final, proposed, before, after, keyApplied, keyEstimate: keyEst,
      refFeatures: ref, tgtFeatures: tgt, outFeatures: outF,
      info: { peakDb: finalRender.info.peakDb, maxGainReductionDb: finalRender.info.maxGainReductionDb, intensity: o.intensity },
    };
  }

  VM.match = { runMatch, quality, distances, METRICS, EQ_LIMIT, KEY_CONFIDENCE_MIN };
  if (typeof module !== 'undefined' && module.exports) module.exports = VM.match;
})(typeof window !== 'undefined' ? window : globalThis);
