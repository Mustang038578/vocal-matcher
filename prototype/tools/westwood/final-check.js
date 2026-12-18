/* Final check of the Westwood presets as stored in js/presets.js:
 * (1) Match Quality of each preset vs its own songs on two dry test voices, driven to -17 LUFS through the full chain + limiter,
 *     compared with neutral, trap-sing and the previous (v2) generic "Westwood Emo" settings;
 * (2) Auto-Tune: simulated in-tune ratio / median off-grid cents of each preset's settings vs the songs' measured values.
 * Needs WW_DIR/metrics.json and WW_DIR/sep/<song>.vocal.wav. Writes WW_DIR/final-check.json */
'use strict';
const path = require('path');
const P0 = path.resolve(__dirname, '../..') + '/';
const W = (process.env.WW_DIR || path.resolve(__dirname, '../../.westwood-work')) + '/';
global.VM = {};
const PA = require(P0 + 'js/params.js'); const S = require(P0 + 'js/scales.js');
const D = require(P0 + 'js/dsp.js'); const A = require(P0 + 'js/analysis.js');
const M = require(P0 + 'js/match.js'); const PR = require(P0 + 'js/presets.js');
const { readWav } = require(P0 + 'tests/wav.js');
const MET = require(W + 'metrics.json');
const C = {
  'westwood-emo': { songs: ['legroom', 'ur-all-mine', 'separation', 'crying-alive', 'right-now', 'just-touched-down', 'the-man', 'something-2-prove'] },
  'westwood-rhythmic-dark': { songs: ['legroom', 'the-man'] },
  'westwood-polished-melody': { songs: ['ur-all-mine', 'separation'] },
  'westwood-wide-ambient': { songs: ['right-now', 'something-2-prove'] },
  'westwood-emotional': { songs: ['crying-alive'] },
  'westwood-punch': { songs: ['just-touched-down'] },
};
const norm = (b, to) => { const l = A.integratedLufs(b.channels, b.sampleRate).lufs, g = Math.pow(10, (to - l) / 20); return { sampleRate: b.sampleRate, channels: b.channels.map((c) => c.map((v) => v * g)) }; };
const voices = { v249: norm(readWav(P0 + 'tests/fixtures/reference.wav'), -20), v106: norm(readWav(P0 + 'tests/fixtures/my_vocal.wav'), -20) };
const refs = {}; const ref = (k) => refs[k] || (refs[k] = A.analyze(readWav(W + 'sep/' + k + '.vocal.wav'), { pitch: false }));
function drive(src, p) { const q = Object.assign({}, p); let trim = 0, a; for (let it = 0; it < 4; it++) { q['global.output'] = trim; a = A.analyze(D.render(src, q), { pitch: false }); if (Math.abs(a.lufs + 17) < 0.3) break; trim = Math.max(-24, Math.min(12, trim + (-17 - a.lufs))); } return a; }
const full = (id) => Object.assign(PA.defaults(), id === 'neutral' ? PR.NEUTRAL : PR.get(id).params);
const OLD = Object.assign(PA.defaults(), PR.NEUTRAL, { 'autotune.on': true, 'autotune.retune': 15, 'autotune.humanize': 40, 'autotune.transition': 40, 'eq.hpf': 85, 'eq.lowGain': 1, 'eq.lowFreq': 200, 'eq.midGain': 2, 'eq.midFreq': 3500, 'eq.midQ': 0.8, 'eq.highGain': 2, 'eq.highFreq': 12000, 'deess.amount': 35, 'comp.threshold': -24, 'comp.ratio': 3, 'comp.attack': 10, 'comp.release': 150, 'comp.makeup': 2.5, 'sat.on': true, 'sat.drive': 12, 'sat.mix': 35, 'double.on': true, 'double.mix': 18, 'double.detune': 8, 'double.delay': 20, 'double.width': 80, 'delay.on': true, 'delay.mix': 10, 'delay.division': '1/4', 'delay.feedback': 30, 'delay.tone': 4500, 'reverb.on': true, 'reverb.mix': 22, 'reverb.decay': 2.2, 'reverb.predelay': 30, 'reverb.tone': 6500 });
const out = { quality: {}, tune: {} };
const cands = Object.keys(C);
for (const [vn, v] of Object.entries(voices)) {
  const an = {}; for (const id of ['neutral', 'trap-sing', ...cands]) an[id] = drive(v, full(id)); an['old-westwood-emo'] = drive(v, OLD);
  for (const id of cands) {
    const sc = (x) => C[id].songs.map((k) => M.quality(ref(k), an[x]).score).reduce((a, b) => a + b) / C[id].songs.length;
    (out.quality[id] = out.quality[id] || {})[vn] = { preset: sc(id), neutral: sc('neutral'), trapSing: sc('trap-sing'), oldWestwoodEmo: sc('old-westwood-emo') };
  }
}
// Auto-Tune check: simulate each preset's medium settings on the dry voices; compare with the song stats
const tr = Object.values(voices).map((v) => A.analyze(v).pitch.track);
function stats(m) { let cx = 0, cy = 0; for (const x of m) if (x != null) { const a = 2 * Math.PI * (x - Math.round(x)); cx += Math.cos(a); cy += Math.sin(a); } const off = Math.atan2(cy, cx) / (2 * Math.PI); const dev = []; for (const x of m) if (x != null) { const w = x - off; dev.push(Math.abs(w - Math.round(w)) * 100); } dev.sort((a, b) => a - b); return { w15: dev.filter((d) => d <= 15).length / dev.length, dev: dev[dev.length >> 1] }; }
let seed = 7; const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; }; const g = () => Math.sqrt(-2 * Math.log(rnd() + 1e-12)) * Math.cos(2 * Math.PI * rnd());
for (const id of cands) {
  const p = PR.get(id).params; let w = 0, d = 0;
  tr.forEach((t) => { seed = 7; const c = S.correctPitchTrack(t, { key: 'C', scale: 'chromatic', retune: p['autotune.retune'], humanize: p['autotune.humanize'], transition: p['autotune.transition'] }); const s = stats(c.map((f) => (f.out == null ? null : f.out + g() * 0.04))); w += s.w15 / 2; d += s.dev / 2; });
  const songs = C[id].songs.map((k) => MET[k].pitch);
  out.tune[id] = { simW15: w, simDev: d, songW15: songs.map((s) => s.within15c), songDev: songs.map((s) => s.medianDevCents) };
}
require('fs').writeFileSync(W + 'final-check.json', JSON.stringify(out, null, 1));
for (const id of cands) { const q = out.quality[id]; console.log(id.padEnd(26), Object.entries(q).map(([v, r]) => v + ': preset ' + r.preset.toFixed(1) + ' | neutral ' + r.neutral.toFixed(1) + ' trap-sing ' + r.trapSing.toFixed(1) + ' old-emo ' + r.oldWestwoodEmo.toFixed(1)).join('   ')); }
for (const id of cands) { const t = out.tune[id]; console.log(id.padEnd(26), 'tune sim w15', t.simW15.toFixed(2), 'dev', t.simDev.toFixed(1), '| songs w15', t.songW15.map((x) => x.toFixed(2)).join('/'), 'dev', t.songDev.map((x) => x.toFixed(1)).join('/')); }
