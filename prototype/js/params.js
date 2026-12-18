/* ============================================================
   VOCAL MATCHER v2 — Central parameter definitions
   ------------------------------------------------------------
   Single source of truth for every parameter: id, range, default,
   unit, display format and (optional) mapping to an existing UI
   control. Parameters with ui: null have no visible control yet
   (planned for the V2 interface) but are fully stored, saved in
   presets/snapshots and used by the engine.

   Loaded as a classic <script> (works from file://) and as a
   CommonJS module in Node tests. Everything hangs off window.VM.
   ============================================================ */
(function (root) {
  'use strict';
  const VM = root.VM = root.VM || {};

  const PARAM_SCHEMA_VERSION = 2;

  /* ---------- formatting helpers ---------- */
  const fmt = {
    db:      (v) => `${v >= 0 ? '+' : ''}${v.toFixed(1)} dB`,
    dbPlain: (v) => `${v.toFixed(1)} dB`,
    db0:     (v) => `${v.toFixed(0)} dB`,
    pct:     (v) => `${Math.round(v)}%`,
    ms:      (v) => `${Math.round(v)} ms`,
    hz:      (v) => (v >= 1000 ? `${(v / 1000).toFixed(1)} kHz` : `${Math.round(v)} Hz`),
    ratio:   (v) => `${v.toFixed(1)}:1`,
    st:      (v) => `${v >= 0 ? '+' : ''}${v.toFixed(1)} st`,
    oct:     (v) => `${v.toFixed(1)} oct`,
    rate:    (v) => `${v.toFixed(1)} Hz`,
    cents:   (v) => `${Math.round(v)} ct`,
    sec:     (v) => `${v.toFixed(1)} s`,
    x:       (v) => `${Math.round(v)}x`,
    bit:     (v) => `${Math.round(v)} bit`,
    q:       (v) => `Q ${v.toFixed(2)}`,
    onoff:   (v) => (v ? 'On' : 'Off'),
  };

  /* ---------- modules ----------
     order = processing order in the engine. `card` = existing UI card id. */
  const MODULES = [
    { id: 'autotune', title: 'Auto-Tune', card: 'autotune', group: 'pitch' },
    { id: 'shifter',  title: 'Shifter',   card: 'shifter',  group: 'pitch' },
    { id: 'eq',       title: 'EQ',        card: 'eq',       group: 'tone' },
    { id: 'deess',    title: 'De-ess',    card: 'deess',    group: 'tone' },
    { id: 'comp',     title: 'Comp',      card: 'comp',     group: 'dynamics' },
    { id: 'sat',      title: 'Sat',       card: 'sat',      group: 'tone' },
    { id: 'double',   title: 'Doubler',   card: null,       group: 'space' },
    { id: 'chorus',   title: 'Chorus',    card: null,       group: 'space' },
    { id: 'delay',    title: 'Delay',     card: null,       group: 'space' },
    { id: 'reverb',   title: 'Reverb',    card: null,       group: 'space' },
    { id: 'global',   title: 'Global',    card: null,       group: 'global' },
  ];

  const SHIFTER_CHARACTERS = ['warm', 'digital', 'gritty'];
  const SAT_CHARACTERS = ['tape', 'tube', 'hard'];
  const DELAY_DIVISIONS = ['1/16', '1/8', '1/8d', '1/4', '1/4d', '1/2'];
  const BIT_DEPTHS = [4, 8, 12, 16];

  /* ---------- parameter table ----------
     type: float | int | bool | choice | mask
     ui:   'card' (module's main knob) | 'drawer' (drawer knob) |
           'toggle' (module on/off switch) | 'bit' (8-bit switch) |
           'key' | 'scale' (Auto-Tune selects) | 'intensity' | null (no UI yet)
     preset: false => never stored in / loaded from presets (session-only) */
  const P = [];
  const add = (d) => { P.push(Object.assign({ preset: true, ui: null, step: 0 }, d)); };

  // ---- Auto-Tune ----
  add({ id: 'autotune.on',        module: 'autotune', label: 'Auto-Tune On',     type: 'bool', default: false, ui: 'toggle' });
  add({ id: 'autotune.amount',    module: 'autotune', label: 'Amount',           type: 'float', min: 0, max: 100, default: 100, unit: '%', format: fmt.pct, ui: 'card',
        help: 'How much of the correction is applied (100% = fully on the target note).' });
  add({ id: 'autotune.key',       module: 'autotune', label: 'Key',              type: 'choice', choices: ['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'], default: 'C', ui: 'key',
        songDependent: true, help: 'Tonic of the song. Presets never change this.' });
  add({ id: 'autotune.scale',     module: 'autotune', label: 'Scale',            type: 'choice', choices: ['major','minor','chromatic','dorian','phrygian','majorPentatonic','minorPentatonic','blues','arabic','custom'], default: 'major', ui: 'scale',
        songDependent: true, help: 'Scale of the song. Presets only suggest one.' });
  add({ id: 'autotune.customScale', module: 'autotune', label: 'Custom Scale',   type: 'mask', default: 0b101010110101, ui: null,
        songDependent: true, help: '12-bit mask, bit n = semitone n above the key is allowed (bit 0 = key). Used when scale = custom.' });
  add({ id: 'autotune.retune',    module: 'autotune', label: 'Retune',           type: 'float', min: 0, max: 100, default: 25, unit: 'ms', format: fmt.ms, ui: 'drawer',
        help: 'Time to reach the target note. 0 ms = hard/robotic, 20-40 ms = tight but natural, 60+ ms = gentle.' });
  add({ id: 'autotune.humanize',  module: 'autotune', label: 'Humanize',         type: 'float', min: 0, max: 100, default: 20, unit: '%', format: fmt.pct, ui: 'drawer',
        help: 'Slows correction on sustained notes so long notes keep natural movement.' });
  add({ id: 'autotune.vibrato',   module: 'autotune', label: 'Vibrato',          type: 'float', min: 0, max: 100, default: 0, unit: '%', format: fmt.pct, ui: 'drawer',
        help: 'Depth of synthetic vibrato added after correction (100% = ±50 cents).' });
  add({ id: 'autotune.vibratoRate', module: 'autotune', label: 'Vibrato Rate',   type: 'float', min: 1, max: 10, default: 5.5, unit: 'Hz', format: fmt.rate });
  add({ id: 'autotune.formantPreserve', module: 'autotune', label: 'Formant Preserve', type: 'bool', default: true, format: fmt.onoff });
  add({ id: 'autotune.transition', module: 'autotune', label: 'Note Transition', type: 'float', min: 0, max: 200, default: 30, unit: 'ms', format: fmt.ms,
        help: 'Smoothing applied when the target note changes (glide between notes).' });

  // ---- Pitch / Formant Shifter ----
  add({ id: 'shifter.on',         module: 'shifter', label: 'Shifter On',        type: 'bool', default: false, ui: 'toggle' });
  add({ id: 'shifter.pitch',      module: 'shifter', label: 'Pitch',             type: 'float', min: -12, max: 12, default: 0, unit: 'st', format: fmt.st, ui: 'card' });
  add({ id: 'shifter.formant',    module: 'shifter', label: 'Formant',           type: 'float', min: -12, max: 12, default: 0, unit: 'st', format: fmt.st, ui: 'drawer' });
  add({ id: 'shifter.bitMode',    module: 'shifter', label: '8-Bit Mode',        type: 'bool', default: false, ui: 'bit' });
  add({ id: 'shifter.bitDepth',   module: 'shifter', label: 'Bit Depth',         type: 'choice', choices: BIT_DEPTHS, default: 8, unit: 'bit', format: fmt.bit, ui: 'drawer',
        knobRange: [4, 16], help: 'Only 4 / 8 / 12 / 16 bit. The drawer knob snaps to the nearest.' });
  add({ id: 'shifter.srReduce',   module: 'shifter', label: 'SR Reduce',         type: 'int', min: 1, max: 32, default: 4, unit: 'x', format: fmt.x, ui: 'drawer' });
  add({ id: 'shifter.character',  module: 'shifter', label: 'Character',         type: 'choice', choices: SHIFTER_CHARACTERS, default: 'digital',
        help: 'warm = filtered + soft quantize, digital = clean steps, gritty = adds aliasing + drive.' });
  add({ id: 'shifter.bitMix',     module: 'shifter', label: '8-Bit Mix',         type: 'float', min: 0, max: 100, default: 100, unit: '%', format: fmt.pct });
  add({ id: 'shifter.glide',      module: 'shifter', label: 'Glide',             type: 'float', min: 0, max: 500, default: 0, unit: 'ms', format: fmt.ms });
  add({ id: 'shifter.wobble',     module: 'shifter', label: 'Auto-Wobble',       type: 'bool', default: false, format: fmt.onoff });
  add({ id: 'shifter.wobbleRate', module: 'shifter', label: 'Wobble Rate',       type: 'float', min: 0.1, max: 10, default: 4, unit: 'Hz', format: fmt.rate });
  add({ id: 'shifter.wobbleDepth', module: 'shifter', label: 'Wobble Depth',     type: 'float', min: 0, max: 100, default: 20, unit: 'ct', format: fmt.cents });

  // ---- EQ (3 bands + HPF) ----
  add({ id: 'eq.on',       module: 'eq', label: 'EQ On',      type: 'bool', default: true, ui: 'toggle' });
  add({ id: 'eq.hpf',      module: 'eq', label: 'Low Cut',    type: 'float', min: 20, max: 300, default: 80, unit: 'Hz', format: fmt.hz });
  add({ id: 'eq.lowGain',  module: 'eq', label: 'Low',        type: 'float', min: -12, max: 12, default: 0, unit: 'dB', format: fmt.db, ui: 'drawer' });
  add({ id: 'eq.lowFreq',  module: 'eq', label: 'Low Freq',   type: 'float', min: 60, max: 400, default: 180, unit: 'Hz', format: fmt.hz, help: 'Low shelf corner.' });
  add({ id: 'eq.midGain',  module: 'eq', label: 'Mid',        type: 'float', min: -12, max: 12, default: 0, unit: 'dB', format: fmt.db, ui: 'drawer', card: true,
        help: 'Shown on the EQ card knob and the drawer Mid knob (same parameter).' });
  add({ id: 'eq.midFreq',  module: 'eq', label: 'Mid Freq',   type: 'float', min: 250, max: 6000, default: 2500, unit: 'Hz', format: fmt.hz });
  add({ id: 'eq.midQ',     module: 'eq', label: 'Mid Q',      type: 'float', min: 0.3, max: 3, default: 0.8, format: fmt.q });
  add({ id: 'eq.highGain', module: 'eq', label: 'High',       type: 'float', min: -12, max: 12, default: 0, unit: 'dB', format: fmt.db, ui: 'drawer' });
  add({ id: 'eq.highFreq', module: 'eq', label: 'High Freq',  type: 'float', min: 3000, max: 16000, default: 9000, unit: 'Hz', format: fmt.hz, help: 'High shelf corner.' });
  add({ id: 'eq.lpf',      module: 'eq', label: 'High Cut',   type: 'float', min: 2000, max: 20000, default: 20000, unit: 'Hz', format: fmt.hz, help: 'Low-pass filter; 20 kHz = off. Used by lo-fi / phonk band-limiting.' });
  // Extra bells (C++ engine only; 0 dB = bypassed, so the prototype chain is unchanged).
  add({ id: 'eq.lmGain',   module: 'eq', label: 'Low-Mid',    type: 'float', min: -12, max: 12, default: 0, unit: 'dB', format: fmt.db,
        help: 'Bell for mud / boxiness (typically 200-500 Hz). Used by Auto Mix.' });
  add({ id: 'eq.lmFreq',   module: 'eq', label: 'LM Freq',    type: 'float', min: 120, max: 1000, default: 300, unit: 'Hz', format: fmt.hz });
  add({ id: 'eq.lmQ',      module: 'eq', label: 'LM Q',       type: 'float', min: 0.3, max: 6, default: 1.2, format: fmt.q });
  add({ id: 'eq.hmGain',   module: 'eq', label: 'Harsh',      type: 'float', min: -12, max: 12, default: 0, unit: 'dB', format: fmt.db,
        help: 'Narrow bell for harshness / resonances (typically 2-6 kHz). Used by Auto Mix.' });
  add({ id: 'eq.hmFreq',   module: 'eq', label: 'Harsh Freq', type: 'float', min: 1500, max: 10000, default: 3500, unit: 'Hz', format: fmt.hz });
  add({ id: 'eq.hmQ',      module: 'eq', label: 'Harsh Q',    type: 'float', min: 0.3, max: 6, default: 2, format: fmt.q });

  // ---- Noise gate / expander (C++ engine only; first in the chain after pitch). Shown in the Comp drawer. ----
  add({ id: 'gate.on',        module: 'comp', label: 'Gate On',      type: 'bool', default: false, format: fmt.onoff });
  add({ id: 'gate.threshold', module: 'comp', label: 'Gate Thresh',  type: 'float', min: -80, max: -20, default: -55, unit: 'dB', format: fmt.db0,
        help: 'The gate opens above this level and closes 4 dB below it (after a 30 ms hold).' });
  add({ id: 'gate.range',     module: 'comp', label: 'Gate Range',   type: 'float', min: 0, max: 40, default: 12, unit: 'dB', format: fmt.db0,
        help: 'How far a closed gate turns the signal down. Small values = gentle expander, 40 dB = hard gate.' });
  add({ id: 'gate.release',   module: 'comp', label: 'Gate Release', type: 'float', min: 20, max: 1000, default: 150, unit: 'ms', format: fmt.ms,
        help: 'Time the closing gate takes to fall by the full range.' });

  // ---- De-esser ----
  add({ id: 'deess.on',     module: 'deess', label: 'De-ess On', type: 'bool', default: true, ui: 'toggle' });
  add({ id: 'deess.freq',   module: 'deess', label: 'Frequency', type: 'float', min: 4000, max: 12000, default: 6500, unit: 'Hz', format: fmt.hz, ui: 'drawer' });
  add({ id: 'deess.amount', module: 'deess', label: 'Amount',    type: 'float', min: 0, max: 100, default: 30, unit: '%', format: fmt.pct, ui: 'drawer', card: true,
        help: '100% = up to 12 dB reduction of sibilant peaks.' });
  add({ id: 'deess.width',  module: 'deess', label: 'Width',     type: 'float', min: 0.1, max: 2, default: 1.0, unit: 'oct', format: fmt.oct, ui: 'drawer' });

  // ---- Compressor ----
  add({ id: 'comp.on',        module: 'comp', label: 'Comp On',    type: 'bool', default: true, ui: 'toggle' });
  add({ id: 'comp.threshold', module: 'comp', label: 'Threshold',  type: 'float', min: -40, max: 0, default: -18, unit: 'dB', format: fmt.db0, ui: 'drawer' });
  add({ id: 'comp.ratio',     module: 'comp', label: 'Ratio',      type: 'float', min: 1, max: 8, default: 3, unit: ':1', format: fmt.ratio, ui: 'drawer' });
  add({ id: 'comp.attack',    module: 'comp', label: 'Attack',     type: 'float', min: 0.1, max: 100, default: 10, unit: 'ms', format: fmt.ms, ui: 'drawer',
        knobRange: [0, 100] });
  add({ id: 'comp.release',   module: 'comp', label: 'Release',    type: 'float', min: 10, max: 1000, default: 120, unit: 'ms', format: fmt.ms });
  add({ id: 'comp.makeup',    module: 'comp', label: 'Makeup',     type: 'float', min: 0, max: 10, default: 3, unit: 'dB', format: fmt.dbPlain, ui: 'card' });
  add({ id: 'comp.knee',      module: 'comp', label: 'Knee',       type: 'float', min: 0, max: 12, default: 6, unit: 'dB', format: fmt.db0 });
  add({ id: 'comp.mix',       module: 'comp', label: 'Amount',     type: 'float', min: 0, max: 100, default: 100, unit: '%', format: fmt.pct,
        help: 'Parallel mix of the compressed signal (100% = fully compressed).' });

  // ---- Saturator ----
  add({ id: 'sat.on',        module: 'sat', label: 'Sat On',     type: 'bool', default: true, ui: 'toggle' });
  add({ id: 'sat.drive',     module: 'sat', label: 'Drive',      type: 'float', min: 0, max: 100, default: 15, unit: '%', format: fmt.pct, ui: 'drawer', card: true });
  add({ id: 'sat.mix',       module: 'sat', label: 'Mix',        type: 'float', min: 0, max: 100, default: 50, unit: '%', format: fmt.pct, ui: 'drawer' });
  add({ id: 'sat.tone',      module: 'sat', label: 'Tone',       type: 'float', min: -6, max: 6, default: 0, unit: 'dB', format: fmt.db, ui: 'drawer',
        help: 'Tilt after the saturator: + brighter, - darker (pivot 1 kHz).' });
  add({ id: 'sat.character', module: 'sat', label: 'Character',  type: 'choice', choices: SAT_CHARACTERS, default: 'tape',
        help: 'tape = smooth odd harmonics, tube = asymmetric/even, hard = clipped edge for rage/phonk.' });

  // ---- Doubler ----
  add({ id: 'double.on',     module: 'double', label: 'Doubler On', type: 'bool', default: false });
  add({ id: 'double.mix',    module: 'double', label: 'Doubler Mix', type: 'float', min: 0, max: 100, default: 30, unit: '%', format: fmt.pct });
  add({ id: 'double.detune', module: 'double', label: 'Detune',      type: 'float', min: 0, max: 30, default: 8, unit: 'ct', format: fmt.cents });
  add({ id: 'double.delay',  module: 'double', label: 'Delay',       type: 'float', min: 5, max: 40, default: 18, unit: 'ms', format: fmt.ms });
  add({ id: 'double.width',  module: 'double', label: 'Width',       type: 'float', min: 0, max: 100, default: 80, unit: '%', format: fmt.pct });

  // ---- Chorus ----
  add({ id: 'chorus.on',    module: 'chorus', label: 'Chorus On',   type: 'bool', default: false });
  add({ id: 'chorus.mix',   module: 'chorus', label: 'Chorus Mix',  type: 'float', min: 0, max: 100, default: 25, unit: '%', format: fmt.pct });
  add({ id: 'chorus.rate',  module: 'chorus', label: 'Chorus Rate', type: 'float', min: 0.1, max: 5, default: 0.8, unit: 'Hz', format: fmt.rate });
  add({ id: 'chorus.depth', module: 'chorus', label: 'Chorus Depth', type: 'float', min: 0, max: 100, default: 30, unit: '%', format: fmt.pct });

  // ---- Delay ----
  add({ id: 'delay.on',       module: 'delay', label: 'Delay On',   type: 'bool', default: false });
  add({ id: 'delay.mix',      module: 'delay', label: 'Delay Mix',  type: 'float', min: 0, max: 100, default: 15, unit: '%', format: fmt.pct });
  add({ id: 'delay.division', module: 'delay', label: 'Time',       type: 'choice', choices: DELAY_DIVISIONS, default: '1/4' });
  add({ id: 'delay.feedback', module: 'delay', label: 'Feedback',   type: 'float', min: 0, max: 85, default: 30, unit: '%', format: fmt.pct });
  add({ id: 'delay.tone',     module: 'delay', label: 'Delay Tone', type: 'float', min: 1000, max: 12000, default: 5000, unit: 'Hz', format: fmt.hz,
        help: 'Low-pass on the repeats.' });

  // ---- Reverb ----
  add({ id: 'reverb.on',       module: 'reverb', label: 'Reverb On', type: 'bool', default: false });
  add({ id: 'reverb.mix',      module: 'reverb', label: 'Reverb Mix', type: 'float', min: 0, max: 100, default: 15, unit: '%', format: fmt.pct });
  add({ id: 'reverb.decay',    module: 'reverb', label: 'Decay',      type: 'float', min: 0.2, max: 8, default: 1.6, unit: 's', format: fmt.sec });
  add({ id: 'reverb.predelay', module: 'reverb', label: 'Pre-delay',  type: 'float', min: 0, max: 150, default: 20, unit: 'ms', format: fmt.ms });
  add({ id: 'reverb.tone',     module: 'reverb', label: 'Reverb Tone', type: 'float', min: 1000, max: 16000, default: 7000, unit: 'Hz', format: fmt.hz });

  // ---- Global ----
  add({ id: 'global.output',    module: 'global', label: 'Output',          type: 'float', min: -24, max: 12, default: 0, unit: 'dB', format: fmt.db });
  add({ id: 'global.ceiling', module: 'global', label: 'Ceiling', type: 'float', min: -12, max: 0, default: -1, unit: 'dBFS', format: fmt.db, help: 'True-peak-style safety limiter ceiling at the very end of the chain (prevents clipping).' });
  add({ id: 'global.width',     module: 'global', label: 'Stereo Width',    type: 'float', min: 0, max: 150, default: 100, unit: '%', format: fmt.pct });
  add({ id: 'global.bypass',    module: 'global', label: 'Global Bypass',   type: 'bool', default: false, preset: false });
  add({ id: 'global.intensity', module: 'global', label: 'Match Intensity', type: 'float', min: 0, max: 100, default: 60, unit: '%', format: fmt.pct, ui: 'intensity', preset: false });
  add({ id: 'global.tempo',     module: 'global', label: 'Tempo',           type: 'float', min: 60, max: 200, default: 140, unit: 'BPM', format: (v) => `${Math.round(v)} BPM`,
        preset: false, songDependent: true, help: 'Song tempo used for tempo-synced delay.' });

  /* ---------- lookup & validation ---------- */
  const BY_ID = Object.create(null);
  P.forEach((d) => { if (BY_ID[d.id]) throw new Error('Duplicate param id ' + d.id); BY_ID[d.id] = d; });
  Object.freeze(P);

  function def(id) {
    const d = BY_ID[id];
    if (!d) throw new Error('Unknown parameter: ' + id);
    return d;
  }
  function has(id) { return !!BY_ID[id]; }

  /** Clamp / coerce a value to what the parameter allows. Returns the default for garbage. */
  function sanitize(id, v) {
    const d = def(id);
    switch (d.type) {
      case 'bool':
        if (typeof v === 'boolean') return v;
        if (v === 1 || v === 'true' || v === 'on') return true;
        if (v === 0 || v === 'false' || v === 'off') return false;
        return d.default;
      case 'choice': {
        if (d.choices.includes(v)) return v;
        if (typeof v === 'number' && typeof d.choices[0] === 'number') {
          // nearest numeric choice (e.g. bit depth 6 -> 8; ties go to the higher, gentler value)
          let best = d.choices[0];
          for (const c of d.choices) if (Math.abs(c - v) <= Math.abs(best - v)) best = c;
          return best;
        }
        if (typeof v === 'string') {
          const lower = v.toLowerCase();
          const hit = d.choices.find((c) => String(c).toLowerCase() === lower);
          if (hit !== undefined) return hit;
        }
        return d.default;
      }
      case 'mask': {
        const n = Number(v);
        if (!Number.isFinite(n)) return d.default;
        const m = (n >>> 0) & 0xfff;
        return m === 0 ? d.default : m;
      }
      case 'int': {
        const n = Number(v);
        if (!Number.isFinite(n)) return d.default;
        return Math.max(d.min, Math.min(d.max, Math.round(n)));
      }
      default: {
        const n = Number(v);
        if (!Number.isFinite(n)) return d.default;
        return Math.max(d.min, Math.min(d.max, n));
      }
    }
  }

  function defaults(filter) {
    const out = {};
    P.forEach((d) => { if (!filter || filter(d)) out[d.id] = d.default; });
    return out;
  }

  function format(id, v) {
    const d = def(id);
    if (d.format) return d.format(v);
    if (d.type === 'bool') return v ? 'On' : 'Off';
    return String(v);
  }

  const ids = () => P.map((d) => d.id);
  const moduleParams = (moduleId) => P.filter((d) => d.module === moduleId).map((d) => d.id);
  const presetParamIds = () => P.filter((d) => d.preset).map((d) => d.id);
  /** Params a preset must define (song-dependent ones like key/scale/tempo are excluded on purpose). */
  const requiredPresetParamIds = () => P.filter((d) => d.preset && !d.songDependent).map((d) => d.id);

  /** Knob range used by UI (some params have a UI range that differs slightly, e.g. bit depth 4..16). */
  function knobRange(id) {
    const d = def(id);
    if (d.knobRange) return d.knobRange;
    return [d.min, d.max];
  }

  /** Map existing UI controls -> parameter ids. */
  const UI_MAP = {
    card:   { eq: 'eq.midGain', comp: 'comp.makeup', deess: 'deess.amount', sat: 'sat.drive', autotune: 'autotune.amount', shifter: 'shifter.pitch' },
    toggle: { eq: 'eq.on', comp: 'comp.on', deess: 'deess.on', sat: 'sat.on', autotune: 'autotune.on', shifter: 'shifter.on' },
    drawer: {
      eq:       ['eq.lowGain', 'eq.midGain', 'eq.highGain'],
      comp:     ['comp.threshold', 'comp.ratio', 'comp.attack'],
      deess:    ['deess.freq', 'deess.amount', 'deess.width'],
      sat:      ['sat.drive', 'sat.mix', 'sat.tone'],
      autotune: ['autotune.retune', 'autotune.humanize', 'autotune.vibrato'],
      shifter:  ['shifter.formant', 'shifter.bitDepth', 'shifter.srReduce'],
    },
    key: 'autotune.key',
    scale: 'autotune.scale',
    bit: 'shifter.bitMode',
    intensity: 'global.intensity',
  };

  /** Legacy (prototype v1) ids -> v2 ids, used by preset/state migration. */
  const LEGACY_DRAWER_IDS = {
    eqLow: 'eq.lowGain', eqMid: 'eq.midGain', eqHigh: 'eq.highGain',
    compThreshold: 'comp.threshold', compRatio: 'comp.ratio', compAttack: 'comp.attack',
    deessFreq: 'deess.freq', deessAmount: 'deess.amount', deessWidth: 'deess.width',
    satDrive: 'sat.drive', satMix: 'sat.mix', satTone: 'sat.tone',
    autoRetune: 'autotune.retune', autoHuman: 'autotune.humanize', autoVibrato: 'autotune.vibrato',
    shiftFormant: 'shifter.formant', shiftBitDepth: 'shifter.bitDepth', shiftSR: 'shifter.srReduce',
  };

  VM.params = {
    PARAM_SCHEMA_VERSION, MODULES, PARAMS: P, UI_MAP, LEGACY_DRAWER_IDS,
    SHIFTER_CHARACTERS, SAT_CHARACTERS, DELAY_DIVISIONS, BIT_DEPTHS,
    def, has, sanitize, defaults, format, ids, moduleParams, presetParamIds, requiredPresetParamIds, knobRange, fmt,
  };
  if (typeof module !== 'undefined' && module.exports) module.exports = VM.params;
})(typeof window !== 'undefined' ? window : globalThis);
