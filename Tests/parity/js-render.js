#!/usr/bin/env node
/* Parity reference: renders a deterministic test vocal through the PROTOTYPE's JS chain
   (prototype/js/dsp.js) for every preset/variant and writes raw float32 files that the C++
   test (VocalMatcherTests --parity DIR) compares against the plugin engine.
   Pitch modules are disabled on both sides (the JS prototype cannot render them). */
'use strict';
const fs = require('fs');
const path = require('path');
const ROOT = path.resolve(__dirname, '../..');
const D = require(path.join(ROOT, 'prototype/js/dsp.js'));
const PR = require(path.join(ROOT, 'prototype/js/presets.js'));
const P = require(path.join(ROOT, 'prototype/js/params.js'));
const A = require(path.join(ROOT, 'prototype/js/analysis.js'));
const out = process.argv[2] || path.join(ROOT, 'build/parity');
fs.mkdirSync(out, { recursive: true });

const fsr = 44100, n = fsr * 3;
let seed = 12345;
const rnd = () => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed / 0x7fffffff * 2 - 1; };
const x = new Float32Array(n);
let ph = 0, lp = 0;
for (let i = 0; i < n; i++) {
  const t = i / fsr;
  const f0 = 196 * Math.pow(2, (Math.floor(t * 2) % 3) / 12) * (1 + 0.01 * Math.sin(2 * Math.PI * 5.5 * t));
  ph += 2 * Math.PI * f0 / fsr;
  let v = 0;
  for (let h = 1; h <= 12; h++) v += Math.sin(h * ph) / h * (h < 4 ? 1 : 0.6);
  const env = 0.5 * (1 - Math.cos(2 * Math.PI * Math.min(1, (t % 0.5) / 0.5)));
  const noise = rnd(); lp = 0.3 * lp + 0.7 * noise;
  const sib = (t % 0.75) > 0.62 ? (noise - lp) * 0.5 : 0; // high-passed noise bursts (sibilance)
  x[i] = 0.25 * v * env + sib * 0.4;
}
fs.writeFileSync(path.join(out, 'input.f32'), Buffer.from(x.buffer));
const cases = [];
// extra cases isolating single modules (overrides are applied on both sides)
const EXTRA = [
  ['bright-pop', 2, { 'double.on': false }],
  ['bright-pop', 1, { 'double.on': true, 'double.mix': 40 }],
  ['default-match', 1, { 'chorus.on': true, 'chorus.mix': 50 }],
  ['default-match', 1, { 'delay.on': true, 'delay.mix': 40, 'delay.division': '1/8d' }],
  ['default-match', 1, { 'reverb.on': true, 'reverb.mix': 40, 'reverb.predelay': 33 }],
  ['default-match', 1, { 'global.width': 150, 'double.on': true, 'double.mix': 60 }],
  ['default-match', 1, { 'shifter.on': true, 'shifter.bitMode': true, 'shifter.character': 'gritty', 'shifter.srReduce': 5 }],
  ['default-match', 1, { 'sat.on': true, 'sat.drive': 70, 'sat.character': 'tube', 'sat.tone': 3 }],
  ['default-match', 1, { 'global.output': 12 }],
];
const noPitch = (p) => Object.assign(p, { 'autotune.on': false, 'shifter.pitch': 0, 'shifter.formant': 0, 'shifter.wobble': false, 'shifter.glide': 0 });
for (const id of PR.ids()) {
  ['natural', 'medium', 'aggressive'].forEach((v, vi) => {
    const pr = PR.get(id, v);
    const params = noPitch(Object.assign(P.defaults(), pr.params, { 'global.tempo': 140 }));
    const r = D.render({ sampleRate: fsr, channels: [x] }, params);
    const inter = new Float32Array(n * 2);
    for (let i = 0; i < n; i++) { inter[2 * i] = r.channels[0][i]; inter[2 * i + 1] = r.channels[1][i]; }
    const file = `${id}.${vi}.f32`;
    fs.writeFileSync(path.join(out, file), Buffer.from(inter.buffer));
    const feat = A.analyze(r, { pitch: false });
    cases.push({ id, variant: vi, file, lufs: feat.lufs, crestDb: feat.crestDb, centroidHz: feat.centroidHz });
  });
}
EXTRA.forEach(([id, vi, ov], k) => {
  const pr = PR.get(id, ['natural', 'medium', 'aggressive'][vi]);
  const params = noPitch(Object.assign(P.defaults(), pr.params, { 'global.tempo': 140 }, ov));
  const r = D.render({ sampleRate: fsr, channels: [x] }, params);
  const inter = new Float32Array(n * 2);
  for (let i = 0; i < n; i++) { inter[2 * i] = r.channels[0][i]; inter[2 * i + 1] = r.channels[1][i]; }
  const file = `extra${k}.f32`;
  fs.writeFileSync(path.join(out, file), Buffer.from(inter.buffer));
  const enc = Object.entries(ov).map(([key, v]) => {
    const d = P.def(key);
    const val = d.type === 'bool' ? (v ? 1 : 0) : d.type === 'choice' ? d.choices.indexOf(v) : v;
    return key + '=' + val;
  }).join(' ');
  cases.push({ id, variant: vi, file, overrides: enc });
});
// features of the input, for the analysis parity check
const fin = A.analyze({ sampleRate: fsr, channels: [x] });
fs.writeFileSync(path.join(out, 'cases.json'), JSON.stringify({ sampleRate: fsr, length: n, cases,
  inputFeatures: { lufs: fin.lufs, rmsDb: fin.rmsDb, peakDb: fin.peakDb, crestDb: fin.crestDb, dynamicsDb: fin.dynamicsDb,
    centroidHz: fin.centroidHz, sibilanceDb: fin.sibilanceDb, sibilancePeakDb: fin.sibilancePeakDb, shapeDb: fin.shapeDb,
    medianHz: fin.pitch.medianHz, voicedRatio: fin.pitch.voicedRatio, rt60: fin.ambience.rt60Estimate } }, null, 1));
// simple text manifest for the C++ side
fs.writeFileSync(path.join(out, 'cases.txt'), cases.map((c) => `${c.id} ${c.variant} ${c.file}${c.overrides ? ' ' + c.overrides : ''}`).join('\n') + '\n');
const f = fin;
fs.writeFileSync(path.join(out, 'input-features.txt'), [f.lufs, f.rmsDb, f.peakDb, f.crestDb, f.dynamicsDb, f.centroidHz, f.sibilanceDb,
  f.sibilancePeakDb, f.pitch.medianHz, f.pitch.voicedRatio, f.ambience.rt60Estimate === null ? -1 : f.ambience.rt60Estimate].concat(f.shapeDb).join('\n') + '\n');
console.log(`wrote ${cases.length} JS renders to ${out}`);
