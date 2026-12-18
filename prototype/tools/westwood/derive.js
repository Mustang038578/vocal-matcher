/* Derive preset parameters from the separated Westwood preview vocals.
 * For each song: Match engine (EQ bands locked at 250 Hz / 1.4 kHz / 10 kHz, de-ess, comp, reverb) run with the Westwood vocal
 * as reference against each of the 7 genre-baseline vocals (same preview + separation pipeline, so artefacts cancel); medians kept.
 * Auto-Tune retune/humanize/transition fitted with scales.correctPitchTrack on the two dry test vocals (+4 cents measurement noise);
 * doubler mix / output width fitted to the measured side/mid ratio.  Needs WW_DIR/metrics.json (measure.js). Writes WW_DIR/derived.json */
'use strict';
const path = require('path');
const P0 = path.resolve(__dirname, '../..') + '/';
const W = (process.env.WW_DIR || path.resolve(__dirname, '../../.westwood-work')) + '/';
global.VM = {};
const PA = require(P0 + 'js/params.js');
const S = require(P0 + 'js/scales.js');
const D = require(P0 + 'js/dsp.js');
const A = require(P0 + 'js/analysis.js');
const M = require(P0 + 'js/match.js');
const PR = require(P0 + 'js/presets.js');
const { readWav } = require(P0 + 'tests/wav.js');
const metrics = require(W + 'metrics.json');

const SONGS = ['legroom', 'ur-all-mine', 'separation', 'crying-alive', 'right-now', 'just-touched-down', 'the-man', 'something-2-prove'];
const FIX = process.env.VM_FIXTURES || (process.env.VM_FIXTURES || P0 + 'tests/fixtures/');
const norm = (b) => { const l = A.integratedLufs(b.channels, b.sampleRate).lufs, g = Math.pow(10, (-20 - l) / 20); return { sampleRate: b.sampleRate, channels: b.channels.map((c) => c.map((v) => v * g)) }; };
const targets = ['my_vocal', 'reference'].map((f) => norm(readWav(FIX + f + '.wav')));
const BASE = ['bl-toliver','bl-laroi','bl-juice','bl-tecca','bl-lonely','bl-uzi','bl-trippie'].map((f) => norm(readWav(W + 'base/' + f + '.vocal.wav')));
const tracks = targets.map((t) => A.analyze(t).pitch.track);

// --- pitch stats on a midi array (same definitions as measure.js), with optional measurement noise
function stats(m) {
  let cx = 0, cy = 0;
  for (const v of m) if (v != null) { const a = 2 * Math.PI * (v - Math.round(v)); cx += Math.cos(a); cy += Math.sin(a); }
  const off = Math.atan2(cy, cx) / (2 * Math.PI);
  const dev = []; for (const v of m) if (v != null) { const w = v - off; dev.push(Math.abs(w - Math.round(w)) * 100); }
  const segs = []; let cur = [];
  for (const v of m) { if (v != null && (!cur.length || Math.abs(v - cur[cur.length - 1]) < 0.5)) cur.push(v); else { if (cur.length >= 8) segs.push(cur); cur = v != null ? [v] : []; } }
  if (cur.length >= 8) segs.push(cur);
  const sd = segs.map((s) => { const mu = s.reduce((a, b) => a + b, 0) / s.length; return 100 * Math.sqrt(s.reduce((a, b) => a + (b - mu) ** 2, 0) / s.length); }).sort((a, b) => a - b);
  dev.sort((a, b) => a - b);
  return { w15: dev.filter((d) => d <= 15).length / dev.length, dev: dev[Math.floor(dev.length / 2)], sd: sd[Math.floor(sd.length / 2)] };
}
let seed = 1; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; };
const gauss = () => Math.sqrt(-2 * Math.log(rnd() + 1e-12)) * Math.cos(2 * Math.PI * rnd());
const NOISE_CENTS = 4; // YIN measurement jitter assumed on real (tuned) audio
function fitTune(target) {
  let best = null;
  for (const retune of [0, 2, 4, 6, 8, 10, 12, 15, 18, 22, 27, 33, 40, 50, 65, 80])
    for (const humanize of [0, 10, 20, 30, 40, 55, 70]) for (const transition of [0, 5, 10, 20, 40]) {
      let e = 0, agg = { w15: 0, dev: 0, sd: 0 };
      tracks.forEach((tr) => {
        seed = 7;
        const c = S.correctPitchTrack(tr, { key: 'C', scale: 'chromatic', retune, humanize, transition });
        const st = stats(c.map((f) => (f.out == null ? null : f.out + gauss() * NOISE_CENTS / 100)));
        agg.w15 += st.w15 / 2; agg.dev += st.dev / 2; agg.sd += st.sd / 2;
      });
      e = ((agg.w15 - target.within15c) / 0.05) ** 2 + ((agg.dev - target.medianDevCents) / 1.5) ** 2 + ((agg.sd - target.medianInNoteStdCents) / 2) ** 2;
      if (!best || e < best.e) best = { e, retune, humanize, transition, sim: agg };
    }
  return best;
}
const dryPitch = tracks.map((tr) => stats(tr.map((f) => f.midi)));

function sideToMid(o) {
  let mm = 0, ss = 0; const [L, R] = o.channels;
  for (let i = 0; i < L.length; i++) { const m = (L[i] + R[i]) / 2, s = (L[i] - R[i]) / 2; mm += m * m; ss += s * s; }
  return 10 * Math.log10(ss / mm + 1e-20);
}

(async () => {
  const out = { dryPitch, songs: {} };
  for (const k of SONGS) {
    const ref = readWav(W + 'sep/' + k + '.vocal.wav');
    const base = Object.assign(PA.defaults(), PR.NEUTRAL);
    const runs = [];
    const fixedEq = Object.assign({}, base, { 'eq.lowFreq': 250, 'eq.midFreq': 1400, 'eq.midQ': 1.0, 'eq.highFreq': 10000 });
    for (const t of BASE) {
      const r = await M.runMatch(ref, t, fixedEq, { intensity: 100, locks: ['eq.lowFreq', 'eq.midFreq', 'eq.midQ', 'eq.highFreq'] });
      runs.push({ p: r.params, before: r.before.score, after: r.after.score });
    }
    const avg = {};
    const NUM = ['eq.hpf', 'eq.lowGain', 'eq.lowFreq', 'eq.midGain', 'eq.midFreq', 'eq.midQ', 'eq.highGain', 'eq.highFreq',
      'deess.amount', 'deess.freq', 'comp.threshold', 'comp.ratio', 'comp.attack', 'comp.release', 'comp.makeup', 'reverb.mix', 'reverb.decay', 'global.output'];
    NUM.forEach((id) => { const v = runs.map((r) => r.p[id]).sort((a, b) => a - b); avg[id] = v[Math.floor(v.length / 2)]; });
    const per = runs.map((r) => Object.fromEntries(NUM.map((id) => [id, r.p[id]])));
    const tune = fitTune(metrics[k].pitch);
    // doubler fit to stereo spread, using the averaged matched params of target 0
    const sm = metrics[k].stereo.sideToMidDb;
    let wbest = null;
    const tgtSM = sm - (-15.72) ; // excess width vs genre baseline median (dB)
    for (const mix of [0, 10, 20, 30, 40]) for (const gw of [100, 115, 130]) {
      const p = Object.assign({}, PA.defaults(), PR.get('trap-sing').params, { 'double.on': mix > 0, 'double.mix': mix, 'double.detune': 8, 'double.delay': 20, 'double.width': 100, 'global.width': gw });
      const v = sideToMid(D.render(targets[1], p));
      if (!wbest || Math.abs(v - sm) < Math.abs(wbest.v - sm)) wbest = { mix, gw, v };
    }
    out.songs[k] = { quality: runs.map((r) => [Math.round(r.before), Math.round(r.after)]), avg, per, tune: { retune: tune.retune, humanize: tune.humanize, transition: tune.transition, sim: tune.sim, target: metrics[k].pitch }, width: { target: sm, doubleMix: wbest.mix, globalWidth: wbest.gw, got: wbest.v } };
    process.stderr.write(k + ' done\n');
  }
  require('fs').writeFileSync(W + 'derived.json', JSON.stringify(out, null, 1));
})();
