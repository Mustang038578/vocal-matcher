/* ============================================================
   VOCAL MATCHER v2 — Music theory: keys, scales, pitch
   correction logic and key estimation.
   ------------------------------------------------------------
   The pitch-correction functions here compute the corrected
   pitch CURVE (what note the voice is pulled to, how fast, with
   humanize/vibrato/transition smoothing). Re-synthesising audio
   at that pitch is NOT implemented in the browser prototype;
   see docs/LIMITATIONS.md.
   ============================================================ */
(function (root) {
  'use strict';
  const VM = root.VM = root.VM || {};

  const KEYS = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'];

  /** Intervals (semitones above the key) for each named scale. */
  const SCALES = {
    major:           { label: 'Major',            intervals: [0, 2, 4, 5, 7, 9, 11] },
    minor:           { label: 'Minor',            intervals: [0, 2, 3, 5, 7, 8, 10] },
    chromatic:       { label: 'Chromatic',        intervals: [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11] },
    dorian:          { label: 'Dorian',           intervals: [0, 2, 3, 5, 7, 9, 10] },
    phrygian:        { label: 'Phrygian',         intervals: [0, 1, 3, 5, 7, 8, 10] },
    majorPentatonic: { label: 'Major Pentatonic', intervals: [0, 2, 4, 7, 9] },
    minorPentatonic: { label: 'Minor Pentatonic', intervals: [0, 3, 5, 7, 10] },
    blues:           { label: 'Blues',            intervals: [0, 3, 5, 6, 7, 10] },
    arabic:          { label: 'Arabic (Double Harmonic)', intervals: [0, 1, 4, 5, 7, 8, 11] },
    custom:          { label: 'Custom',           intervals: null },
  };

  /** Legacy prototype scale names -> ids. */
  const SCALE_ALIASES = { Major: 'major', Minor: 'minor', Chromatic: 'chromatic' };

  function intervalsToMask(intervals) {
    let m = 0;
    intervals.forEach((i) => { m |= 1 << (((i % 12) + 12) % 12); });
    return m;
  }

  function maskToIntervals(mask) {
    const out = [];
    for (let i = 0; i < 12; i++) if (mask & (1 << i)) out.push(i);
    return out;
  }

  /** Relative mask (bit 0 = the key) for a scale id. */
  function relativeMask(scale, customMask) {
    const s = SCALES[scale] || SCALES.major;
    if (scale === 'custom') {
      const m = (customMask >>> 0) & 0xfff;
      return m || intervalsToMask(SCALES.major.intervals);
    }
    return intervalsToMask(s.intervals);
  }

  /** Absolute pitch-class mask (bit n = pitch class n, C = 0) for key + scale. */
  function absoluteMask(key, scale, customMask) {
    const k = typeof key === 'number' ? key : Math.max(0, KEYS.indexOf(key));
    const rel = relativeMask(scale, customMask);
    let abs = 0;
    for (let i = 0; i < 12; i++) if (rel & (1 << i)) abs |= 1 << ((i + k) % 12);
    return abs;
  }

  function noteNames(key, scale, customMask) {
    const abs = absoluteMask(key, scale, customMask);
    return KEYS.filter((_, pc) => abs & (1 << pc));
  }

  /** Nearest allowed MIDI note for a (fractional) MIDI pitch. Ties go downward (avoids sharp "jumps"). */
  function nearestAllowed(midi, absMask) {
    if (!absMask) return midi;
    const base = Math.round(midi);
    let best = null;
    for (let d = 0; d <= 12; d++) {
      for (const cand of d === 0 ? [base] : [base - d, base + d]) {
        const pc = ((cand % 12) + 12) % 12;
        if (absMask & (1 << pc)) {
          if (best === null || Math.abs(cand - midi) < Math.abs(best - midi) - 1e-9) best = cand;
        }
      }
      if (best !== null && d >= 1) break;
    }
    return best === null ? base : best;
  }

  const hzToMidi = (hz) => 69 + 12 * Math.log2(hz / 440);
  const midiToHz = (m) => 440 * Math.pow(2, (m - 69) / 12);

  /**
   * Compute the corrected pitch curve for a detected pitch track.
   * track: array of { t: seconds, midi: number|null } at a fixed frame rate (null = unvoiced)
   * opts: { key, scale, customMask, amount 0..100, retune ms, humanize 0..100,
   *         transition ms, vibrato 0..100, vibratoRate Hz }
   * Returns array of { t, midi, target, out, shift } where shift = out - midi (semitones).
   */
  function correctPitchTrack(track, opts) {
    const o = Object.assign({ key: 'C', scale: 'major', customMask: 0, amount: 100, retune: 25, humanize: 20,
      transition: 30, vibrato: 0, vibratoRate: 5.5 }, opts || {});
    const abs = absoluteMask(o.key, o.scale, o.customMask);
    const out = [];
    if (!track.length) return out;
    const dt = track.length > 1 ? Math.max(1e-4, track[1].t - track[0].t) : 0.01;

    let smoothTarget = null;  // target after note-transition smoothing
    let corr = 0;             // current correction (semitones), follows retune speed
    let heldFor = 0;          // seconds the same target note has been held
    let lastNote = null;
    let vibPhase = 0;

    for (const f of track) {
      if (f.midi === null || !Number.isFinite(f.midi)) {
        out.push({ t: f.t, midi: null, target: null, out: null, shift: 0 });
        smoothTarget = null; lastNote = null; heldFor = 0; corr = 0;
        continue;
      }
      const note = nearestAllowed(f.midi, abs);
      if (note === lastNote) heldFor += dt; else { heldFor = 0; lastNote = note; }

      // Note-transition smoothing: glide the target between notes.
      if (smoothTarget === null || o.transition <= 0) smoothTarget = note;
      else smoothTarget += (note - smoothTarget) * (1 - Math.exp(-dt / (o.transition / 1000)));

      // Retune speed (+ humanize: sustained notes get a slower retune so natural drift survives).
      const humanFactor = 1 + (o.humanize / 100) * Math.min(1, heldFor / 0.3) * 4;
      const tau = (o.retune / 1000) * humanFactor;
      const wanted = (smoothTarget - f.midi) * (o.amount / 100);
      corr = tau <= 0 ? wanted : corr + (wanted - corr) * (1 - Math.exp(-dt / tau));

      // Synthetic vibrato (fades in over the first 250 ms of a held note).
      vibPhase += 2 * Math.PI * o.vibratoRate * dt;
      const vib = (o.vibrato / 100) * 0.5 * Math.sin(vibPhase) * Math.min(1, heldFor / 0.25);

      const res = f.midi + corr + vib;
      out.push({ t: f.t, midi: f.midi, target: note, out: res, shift: res - f.midi });
    }
    return out;
  }

  /* ---------- key estimation (Krumhansl-Kessler profiles) ---------- */
  const KK_MAJOR = [6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88];
  const KK_MINOR = [6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17];

  function corr(a, b) {
    const n = a.length;
    const ma = a.reduce((s, v) => s + v, 0) / n, mb = b.reduce((s, v) => s + v, 0) / n;
    let num = 0, da = 0, db = 0;
    for (let i = 0; i < n; i++) { num += (a[i] - ma) * (b[i] - mb); da += (a[i] - ma) ** 2; db += (b[i] - mb) ** 2; }
    return da > 0 && db > 0 ? num / Math.sqrt(da * db) : 0;
  }

  /**
   * Estimate key from a 12-bin pitch-class histogram (C = 0).
   * Returns { key, scale, confidence 0..1, candidates: [{key, scale, r}] (best first), reliable }.
   * Confidence combines how strong the best correlation is and how far ahead of the runner-up it is.
   * It is an ESTIMATE: relative major/minor (e.g. C major vs A minor) share the same notes and are often confused.
   */
  function estimateKey(pcHist) {
    const total = pcHist.reduce((s, v) => s + v, 0);
    if (!(total > 0)) return { key: null, scale: null, confidence: 0, candidates: [], reliable: false };
    const cands = [];
    for (let k = 0; k < 12; k++) {
      const rot = (prof) => prof.map((_, i) => prof[(i - k + 12) % 12]);
      cands.push({ key: KEYS[k], scale: 'major', r: corr(pcHist, rot(KK_MAJOR)) });
      cands.push({ key: KEYS[k], scale: 'minor', r: corr(pcHist, rot(KK_MINOR)) });
    }
    cands.sort((a, b) => b.r - a.r);
    const best = cands[0], second = cands[1];
    const margin = Math.max(0, best.r - second.r);
    const confidence = Math.max(0, Math.min(1, best.r)) * Math.min(1, margin / 0.15) * 0.6 + Math.max(0, Math.min(1, best.r)) * 0.4;
    return { key: best.key, scale: best.scale, confidence, candidates: cands.slice(0, 5), reliable: confidence >= 0.6 && best.r >= 0.7 };
  }

  VM.scales = {
    KEYS, SCALES, SCALE_ALIASES, intervalsToMask, maskToIntervals, relativeMask, absoluteMask, noteNames,
    nearestAllowed, hzToMidi, midiToHz, correctPitchTrack, estimateKey,
  };
  if (typeof module !== 'undefined' && module.exports) module.exports = VM.scales;
})(typeof window !== 'undefined' ? window : globalThis);
