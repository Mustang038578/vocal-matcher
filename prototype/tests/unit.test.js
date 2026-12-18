/* Unit tests: node --test tests/   (Node 18+; no dependencies)
 * Audio-based tests need WAV fixtures: set VM_FIXTURES=/dir/ containing my_vocal.wav, reference.wav,
 * reference_samevoice.wav (convert test-audio/*.flac with ffmpeg). They are skipped if missing.
 */
'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const path = require('path');

const R = path.resolve(__dirname, '..');
const P = require(R + '/js/params.js');
const S = require(R + '/js/scales.js');
const D = require(R + '/js/dsp.js');
const A = require(R + '/js/analysis.js');
const M = require(R + '/js/match.js');
const PR = require(R + '/js/presets.js');
const ST = require(R + '/js/store.js');

const FX = process.env.VM_FIXTURES || path.join(__dirname, 'fixtures') + '/';
const haveFx = fs.existsSync(FX + 'my_vocal.wav');
const wav = haveFx ? require('./wav.js') : null;

function memStorage() { const m = new Map(); return { getItem: (k) => (m.has(k) ? m.get(k) : null), setItem: (k, v) => m.set(k, String(v)), removeItem: (k) => m.delete(k), _m: m }; }
function sine(fs, f, sec, amp) { const n = Math.round(fs * sec); const x = new Float32Array(n); for (let i = 0; i < n; i++) x[i] = amp * Math.sin(2 * Math.PI * f * i / fs); return { sampleRate: fs, channels: [x] }; }

/* ---------------- params ---------------- */
test('params: unique ids, defaults valid, sanitize clamps & snaps', () => {
  const ids = P.ids();
  assert.equal(new Set(ids).size, ids.length);
  ids.forEach((id) => assert.equal(P.sanitize(id, P.def(id).default), P.def(id).default, id));
  assert.equal(P.sanitize('eq.midGain', 99), 12);
  assert.equal(P.sanitize('eq.midGain', 'abc'), 0);
  assert.equal(P.sanitize('shifter.bitDepth', 6), 8);
  assert.equal(P.sanitize('shifter.srReduce', 3.6), 4);
  assert.equal(P.sanitize('autotune.scale', 'Minor'), 'minor');
  assert.equal(P.sanitize('autotune.customScale', 0), P.def('autotune.customScale').default);
});
test('params: every UI mapping points at a real param', () => {
  const all = [].concat(Object.values(P.UI_MAP.card), Object.values(P.UI_MAP.toggle), ...Object.values(P.UI_MAP.drawer), [P.UI_MAP.key, P.UI_MAP.scale, P.UI_MAP.bit, P.UI_MAP.intensity]);
  all.forEach((id) => assert.ok(P.has(id), id));
  Object.values(P.LEGACY_DRAWER_IDS).forEach((id) => assert.ok(P.has(id), id));
});

/* ---------------- scales ---------------- */
test('scales: note sets', () => {
  assert.deepEqual(S.noteNames('A', 'minor'), ['C', 'D', 'E', 'F', 'G', 'A', 'B']);
  assert.deepEqual(S.noteNames('D', 'dorian'), ['C', 'D', 'E', 'F', 'G', 'A', 'B']);
  assert.deepEqual(S.noteNames('E', 'phrygian'), ['C', 'D', 'E', 'F', 'G', 'A', 'B']);
  assert.deepEqual(S.noteNames('C', 'majorPentatonic'), ['C', 'D', 'E', 'G', 'A']);
  assert.deepEqual(S.noteNames('A', 'minorPentatonic'), ['C', 'D', 'E', 'G', 'A']);
  assert.deepEqual(S.noteNames('C', 'blues'), ['C', 'D#', 'F', 'F#', 'G', 'A#']);
  assert.deepEqual(S.noteNames('C', 'arabic'), ['C', 'C#', 'E', 'F', 'G', 'G#', 'B']);
  assert.equal(S.noteNames('C', 'chromatic').length, 12);
  assert.deepEqual(S.noteNames('C', 'custom', S.intervalsToMask([0, 4, 7])), ['C', 'E', 'G']);
});
test('scales: quantize, hard tune, retune speed, humanize, transition', () => {
  const cMaj = S.absoluteMask('C', 'major');
  assert.equal(S.nearestAllowed(60.6, cMaj), 60); // C+60 ct -> C (D is 1.4 st away)
  assert.equal(S.nearestAllowed(61.2, cMaj), 62); // C#+20 ct -> D (0.8 st) rather than C (1.2 st)
  assert.equal(S.nearestAllowed(66, cMaj), 65);   // F# exactly between F and G: ties go down
  const track = []; for (let i = 0; i < 100; i++) track.push({ t: i * 0.01, midi: 60.4 });
  const hard = S.correctPitchTrack(track, { retune: 0, humanize: 0, transition: 0 });
  assert.ok(Math.abs(hard[10].out - 60) < 1e-9);
  const slow = S.correctPitchTrack(track, { retune: 200, humanize: 0, transition: 0 });
  assert.ok(Math.abs(slow[5].out - 60.4) < 0.2 && Math.abs(slow[5].out - 60) > 0.2); // still drifting at 50 ms
  const half = S.correctPitchTrack(track, { retune: 0, humanize: 0, transition: 0, amount: 50 });
  assert.ok(Math.abs(half[50].out - 60.2) < 1e-9);
  const hum = S.correctPitchTrack(track, { retune: 20, humanize: 100, transition: 0 });
  const noHum = S.correctPitchTrack(track, { retune: 20, humanize: 0, transition: 0 });
  assert.ok(Math.abs(hum[60].out - 60) > Math.abs(noHum[60].out - 60)); // humanize keeps more drift on held notes
  const vib = S.correctPitchTrack(track, { retune: 0, humanize: 0, transition: 0, vibrato: 100, vibratoRate: 5 });
  assert.ok(Math.max(...vib.map((f) => f.out)) > 60.3); // vibrato adds movement
  const jump = []; for (let i = 0; i < 50; i++) jump.push({ t: i * 0.01, midi: i < 20 ? 60 : 64 });
  const smooth = S.correctPitchTrack(jump, { retune: 0, humanize: 0, transition: 100 });
  assert.ok(smooth[21].out > 60 && smooth[21].out < 64); // transition glides between notes
});
test('scales: key estimate from a G-major histogram, flagged as estimate', () => {
  const h = new Array(12).fill(0); [7, 9, 11, 0, 2, 4, 6].forEach((pc, i) => { h[pc] = i === 0 ? 4 : i === 4 ? 3 : 1.5; });
  const k = S.estimateKey(h);
  assert.equal(k.key, 'G'); assert.equal(k.scale, 'major');
  assert.ok(k.confidence > 0.6);
  assert.equal(S.estimateKey(new Array(12).fill(0)).confidence, 0);
});

/* ---------------- dsp ---------------- */
test('dsp: neutral chain is transparent; limiter holds the ceiling', () => {
  const x = sine(48000, 1000, 0.5, 0.25);
  const neutral = Object.assign(P.defaults(), { 'eq.hpf': 20, 'deess.on': false, 'comp.on': false, 'sat.on': false });
  const y = D.render(x, neutral);
  let err = 0; for (let i = 0; i < x.channels[0].length; i++) err = Math.max(err, Math.abs(y.channels[0][i] - x.channels[0][i]));
  assert.ok(err < 1e-6, 'max error ' + err);
  const loud = D.render(sine(48000, 200, 0.5, 0.9), Object.assign({}, neutral, { 'global.output': 12 }));
  assert.ok(loud.info.peakDb <= -1 + 1e-6, 'peak ' + loud.info.peakDb);
});
test('dsp: EQ curve matches the filter response; compressor reduces gain; bitcrusher quantises', () => {
  const p = Object.assign(P.defaults(), { 'eq.hpf': 20, 'eq.midGain': 6, 'eq.midFreq': 1000, 'eq.midQ': 1 });
  const c = D.eqCurveDb(p, 48000, [1000, 10000]);
  assert.ok(Math.abs(c[0] - 6) < 0.05 && Math.abs(c[1]) < 0.5);
  const base = Object.assign(P.defaults(), { 'eq.hpf': 20, 'deess.on': false, 'sat.on': false, 'comp.makeup': 0 });
  const r = D.render(sine(48000, 500, 1, 0.5), Object.assign({}, base, { 'comp.threshold': -30, 'comp.ratio': 4 }));
  assert.ok(r.info.avgGainReductionDb > 5, 'GR ' + r.info.avgGainReductionDb);
  const bc = D.render(sine(48000, 300, 0.2, 0.5), Object.assign({}, base, { 'comp.on': false, 'shifter.on': true, 'shifter.bitMode': true, 'shifter.bitDepth': 4, 'shifter.srReduce': 1, 'shifter.character': 'digital', 'shifter.bitMix': 100, 'global.ceiling': 0 }));
  const levels = new Set(Array.from(bc.channels[0].slice(1000, 3000)).map((v) => v.toFixed(4)));
  assert.ok(levels.size <= 17, 'distinct levels ' + levels.size);
});
test('analysis: LUFS of a full-scale-ish 1 kHz sine follows BS.1770 (-3.01 dB for 0 dBFS sine)', () => {
  const r = A.analyze(sine(48000, 1000, 3, 1), { pitch: false });
  assert.ok(Math.abs(r.lufs - -3.01) < 0.1, 'LUFS ' + r.lufs);
  assert.ok(Math.abs(r.centroidHz - 1000) < 30, 'centroid ' + r.centroidHz);
});
test('analysis: pitch of a 220 Hz tone', () => {
  const r = A.analyze(sine(48000, 220, 2, 0.3));
  assert.ok(Math.abs(r.pitch.medianHz - 220) < 2, 'f0 ' + r.pitch.medianHz);
});

/* ---------------- presets ---------------- */
test('presets: 26 presets (6 factory + 14 underground + 6 Westwood), every one complete', () => {
  const list = PR.list();
  assert.equal(list.length, 26);
  assert.equal(PR.list('Factory').length, 6);
  assert.equal(PR.list('Underground').length, 14);
  assert.equal(PR.list('Westwood').length, 6);
  const required = P.requiredPresetParamIds();
  const names = ['Default Match', 'Bright Pop Vocal', 'Warm Ballad', 'Rap / Hip-Hop', 'Broadcast Polish', 'Lo-Fi Texture',
    'SL4YER Rage', 'Prettifun Plugg', 'Chipmunk Lead', 'Drill Rage', 'Plugg Bells', 'Gritty 808 Rage', 'Opium Dark',
    'Plugg Ambient', 'Hyperpop Bright', 'Jersey Club Cut', 'Phonk Grit', 'Reggaeton Auto', 'Drill Dark', 'Trap Sing',
    'Westwood Core', 'Westwood Rhythmic Dark', 'Westwood Polished Melody', 'Westwood Wide Ambient', 'Westwood Emotional', 'Westwood Punch'];
  assert.deepEqual(list.map((p) => p.name).sort(), names.slice().sort());
  list.forEach((p) => {
    PR.VARIANTS.forEach((v) => {
      const pv = PR.get(p.id, v);
      required.forEach((id) => assert.ok(id in pv.params, `${p.id}:${v} missing ${id}`));
      Object.entries(pv.params).forEach(([id, val]) => {
        assert.ok(P.has(id), `${p.id}: unknown ${id}`);
        assert.equal(P.sanitize(id, val), val, `${p.id}:${v} ${id}=${val} out of range`);
        assert.ok(!P.def(id).songDependent, `${p.id} sets song-dependent ${id}`);
      });
      // no extreme EQ
      ['eq.lowGain', 'eq.midGain', 'eq.highGain'].forEach((id) => assert.ok(Math.abs(pv.params[id]) <= 6, `${p.id}:${v} ${id}=${pv.params[id]}`));
    });
    ['identity', 'useCase', 'description', 'recommendedInput', 'mixNotes', 'limitations'].forEach((k) => assert.ok(p[k] && p[k].length > 10, `${p.id} lacks ${k}`));
    assert.ok(p.references.length >= 1 && p.references.every((r) => ['D', 'W', 'I', 'M'].includes(r.label)));
    // measured (M) references are only used by presets built from audio measurements
    if (p.references.some((r) => r.label === 'M')) assert.equal(p.category, 'Westwood', p.id);
    assert.ok(p.variants.natural && p.variants.aggressive, p.id + ' variants');
  });
  // old name still resolves (saved favourites / recents use the id, imports may use the name)
  assert.equal(PR.getByName('westwood emo').id, 'westwood-emo');
  assert.equal(PR.getByName('Westwood Emo').name, 'Westwood Core');
  // Westwood collection: every preset tunes, cuts lows at >= 130 Hz and adds air (measured traits)
  PR.list('Westwood').forEach((p) => {
    assert.ok(p.params['autotune.on'] && p.params['eq.hpf'] >= 130 && p.params['eq.highGain'] >= 2.5, p.id);
    assert.ok(/Westwood/.test(p.artist) && !p.identification, p.id);
  });
  assert.deepEqual(PR.search('drill').map((p) => p.id), ['drill-rage', 'drill-dark']);
});

/* ---------------- store ---------------- */
test('store: undo/redo, gestures, coalescing', () => {
  let t = 0; const st = ST.createStore({ presets: PR, now: () => t });
  st.set('eq.midGain', 1); st.set('eq.midGain', 2);
  assert.ok(st.undo()); assert.equal(st.get('eq.midGain'), 1);
  assert.ok(st.redo()); assert.equal(st.get('eq.midGain'), 2);
  st.beginGesture(); for (let i = 0; i < 10; i++) st.set('eq.lowGain', i * 0.5); st.endGesture();
  assert.ok(st.undo()); assert.equal(st.get('eq.lowGain'), 0);
  st.set('comp.ratio', 4, { coalesce: true }); t += 100; st.set('comp.ratio', 5, { coalesce: true }); t += 1000; st.set('comp.ratio', 6, { coalesce: true });
  st.undo(); assert.equal(st.get('comp.ratio'), 5); st.undo(); assert.equal(st.get('comp.ratio'), 3);
});
test('store: preset load resets unlisted params, respects locks, keeps key/scale, records recents', () => {
  const st = ST.createStore({ presets: PR });
  st.set('autotune.key', 'D'); st.set('delay.mix', 77); st.set('comp.ratio', 7); st.lock('comp.ratio');
  const r = st.loadPreset('drill-dark');
  assert.deepEqual(r.skippedLocked, ['comp.ratio']);
  assert.equal(st.get('comp.ratio'), 7);
  assert.equal(st.get('delay.mix'), PR.get('drill-dark').params['delay.mix']);
  assert.equal(st.get('autotune.key'), 'D');
  assert.equal(st.recents[0], 'drill-dark');
  st.undo(); assert.equal(st.get('delay.mix'), 77); // preset load is one undo step
  st.lock('eq'); assert.ok(st.isLocked('eq.hpf') && st.isLocked('eq.midGain'));
});
test('store: slots, named snapshots, copy/paste, bypass, user presets, favorites', () => {
  const st = ST.createStore({ presets: PR });
  st.loadPreset('warm-ballad'); st.switchSlot('B'); st.loadPreset('phonk-grit'); st.switchSlot('A');
  assert.equal(st.preset.name, 'Warm Ballad'); st.switchSlot('B'); assert.equal(st.preset.name, 'Phonk Grit');
  st.saveNamed('x'); st.loadPreset('trap-sing'); st.recallNamed('x'); assert.equal(st.preset.name, 'Phonk Grit');
  st.loadPreset('bright-pop'); st.copyModule('eq'); st.loadPreset('drill-dark'); st.pasteModule('eq'); assert.equal(st.get('eq.highGain'), 3);
  st.setBypass(true); assert.equal(st.get('global.bypass'), true); assert.ok(!st.canRedo());
  const u1 = st.saveUserPreset('Mine'); const u2 = st.saveUserPreset('mine'); assert.equal(u1.id, u2.id); assert.equal(u2.version, 2);
  assert.ok(st.toggleFavorite('trap-sing')); assert.ok(st.isFavorite('trap-sing'));
  assert.ok(st.deleteUserPreset(u1.id)); assert.equal(st.userPresets.length, 0);
});
test('store: persistence round-trip, corrupt and future data rejected safely', async () => {
  const mem = memStorage();
  const a = ST.createStore({ presets: PR, storage: mem, saveDelay: 1 });
  a.loadPreset('opium-dark'); a.set('eq.lowGain', -2.5); a.lock('reverb.mix'); a.saveUserPreset('U'); a.toggleFavorite('opium-dark'); a.storeSlot('C');
  a.addMatch({ before: 10, after: 50 });
  a.flush();
  const b = ST.createStore({ presets: PR, storage: mem });
  assert.ok(b.loadFromStorage());
  assert.equal(b.get('eq.lowGain'), -2.5); assert.ok(b.isLocked('reverb.mix')); assert.equal(b.preset.name, 'U'); // saving a user preset makes it current
  assert.equal(b.userPresets.length, 1); assert.deepEqual(b.favorites, ['opium-dark']); assert.ok(b.slots.C); assert.equal(b.matchHistory.length, 1);
  mem.setItem(ST.STORAGE_KEY, '{not json'); assert.equal(ST.createStore({ storage: mem }).loadFromStorage(), false);
  mem.setItem(ST.STORAGE_KEY, JSON.stringify({ schema: 99 })); assert.equal(ST.createStore({ storage: mem }).loadFromStorage(), false);
  mem.setItem(ST.STORAGE_KEY, JSON.stringify({ schema: 1, params: { 'eq.midGain': 50, 'bogus.param': 1 } }));
  const c = ST.createStore({ storage: mem }); assert.ok(c.loadFromStorage()); assert.equal(c.get('eq.midGain'), 12);
});
test('store: legacy v1 preset migration (backward compatibility)', () => {
  const legacy = { category: 'Underground 8-Bit', name: 'Gritty 808 Rage', key: 'G', scale: 'Minor',
    modules: { eq: { value: 0.5, bypassed: false }, comp: { value: 8, bypassed: false }, deess: { value: 20, bypassed: false }, sat: { value: 90, bypassed: false }, autotune: { value: 92, bypassed: false }, shifter: { value: -1, bypassed: false } },
    drawers: { eqLow: 4, compRatio: 7, compThreshold: -28, compAttack: 3, autoRetune: 92, autoHuman: 3, shiftBitDepth: 6, shiftSR: 12, shiftFormant: -1 }, bitMode: true };
  const m = ST.migrateLegacyPreset(legacy);
  assert.equal(m.params['eq.midGain'], 0.5);
  assert.equal(m.params['autotune.retune'], 8); // v1 "92 = fast" -> 8 ms
  assert.equal(m.params['shifter.bitDepth'], 8);
  assert.equal(m.params['autotune.scale'], 'minor');
  assert.equal(m.params['shifter.bitMode'], true);
  const st = ST.createStore({ presets: PR }); const up = st.importPreset(legacy);
  assert.ok(up.id.startsWith('user:'));
});

/* ---------------- match (real audio) ---------------- */
test('match: quality is 100 for identical features, and improves on real vocals', { skip: !haveFx && 'no WAV fixtures' }, async () => {
  const tgt = wav.readWav(FX + 'my_vocal.wav');
  const f = A.analyze(tgt, { pitch: false });
  assert.equal(M.quality(f, f).score, 100);
  const ref = wav.readWav(FX + 'reference_samevoice.wav');
  const res = await M.runMatch(ref, tgt, P.defaults(), { intensity: 100 });
  assert.ok(res.after.score > res.before.score + 20, `${res.before.score} -> ${res.after.score}`);
  assert.ok(res.info.peakDb <= -1 + 1e-6);
  const zero = await M.runMatch(ref, tgt, P.defaults(), { intensity: 0, iterations: 1 });
  Object.keys(P.defaults()).forEach((k) => assert.equal(zero.params[k], P.defaults()[k], k)); // 0 % intensity changes nothing
  const locked = await M.runMatch(ref, tgt, Object.assign(P.defaults(), { 'eq.highGain': -3 }), { intensity: 100, locks: ['eq.highGain'], iterations: 2 });
  assert.equal(locked.params['eq.highGain'], -3);
});
test('presets: gain staging of every preset and variant on a -20 LUFS vocal (within ±1.5 LU, peaks <= -1 dBFS)', { skip: !haveFx && 'no WAV fixtures' }, () => {
  const b = wav.readWav(FX + 'my_vocal.wav');
  const l = A.integratedLufs(b.channels, b.sampleRate).lufs; const g = Math.pow(10, (-20 - l) / 20);
  const src = { sampleRate: b.sampleRate, channels: b.channels.map((c) => c.map((v) => v * g)) };
  PR.ids().forEach((pid) => PR.VARIANTS.forEach((v) => {
    const id = pid + ':' + v;
    const o = D.render(src, Object.assign(P.defaults(), PR.get(pid, v).params));
    const m = new Float32Array(o.channels[0].length); for (let i = 0; i < m.length; i++) m[i] = 0.5 * (o.channels[0][i] + o.channels[1][i]);
    const dl = A.integratedLufs([m], o.sampleRate).lufs + 20;
    assert.ok(Math.abs(dl) <= 1.5, `${id}: loudness change ${dl.toFixed(2)} LU`);
    assert.ok(o.info.peakDb <= -1 + 1e-6, `${id}: peak ${o.info.peakDb}`);
  }));
});
