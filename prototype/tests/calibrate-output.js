/* Calibrate preset output trims.
 * Test vocals are normalised to -20 LUFS and rendered through every preset/variant.
 * The trim is iterated until the output's integrated loudness equals the input's (unity loudness),
 * because the end-of-chain safety limiter (ceiling -1 dBFS) is non-linear.
 * Prints a JSON table { presetId: { natural, medium, aggressive } } (dB, 0.5 dB steps, clamped to -12..+12).
 * Usage: VM_FIXTURES=/path/to/wavs/ node tests/calibrate-output.js
 * Fixtures: my_vocal.wav and reference_samevoice.wav (made from test-audio/*.flac with ffmpeg).
 */
'use strict';
const path = require('path');
const R = path.resolve(__dirname, '..');
const P = require(R + '/js/params.js');
require(R + '/js/scales.js');
const D = require(R + '/js/dsp.js');
const A = require(R + '/js/analysis.js');
const PR = require(R + '/js/presets.js');
const { readWav } = require(R + '/tests/wav.js');

const fx = process.env.VM_FIXTURES || path.resolve(__dirname, 'fixtures') + '/';
const srcs = ['my_vocal', 'reference_samevoice'].map((f) => {
  const b = readWav(fx + f + '.wav');
  const l = A.integratedLufs(b.channels, b.sampleRate).lufs;
  const g = Math.pow(10, (-20 - l) / 20);
  return { sampleRate: b.sampleRate, channels: b.channels.map((c) => c.map((v) => v * g)) };
});

function loudnessChange(params) {
  let dl = 0;
  for (const s of srcs) {
    const o = D.render(s, params);
    // measure on the mono mix-down, exactly like analysis.analyze() does (input files are mono)
    const m = new Float32Array(o.channels[0].length);
    for (let i = 0; i < m.length; i++) m[i] = 0.5 * (o.channels[0][i] + o.channels[1][i]);
    dl += (A.integratedLufs([m], o.sampleRate).lufs + 20) / srcs.length;
  }
  return dl;
}

const table = {};
for (const id of PR.ids()) {
  table[id] = {};
  for (const v of PR.VARIANTS) {
    const p = Object.assign(P.defaults(), PR.get(id, v).params);
    let trim = 0;
    for (let it = 0; it < 4; it++) {
      p['global.output'] = trim;
      const dl = loudnessChange(p);
      if (Math.abs(dl) < 0.25) break;
      trim = Math.max(-12, Math.min(12, trim - dl));
    }
    table[id][v] = Math.round(trim * 2) / 2;
  }
}
console.log(JSON.stringify(table));
