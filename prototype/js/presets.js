/* ============================================================
   VOCAL MATCHER v2 — Preset database
   ------------------------------------------------------------
   26 presets (6 Factory + 14 Underground + 6 Westwood), each a COMPLETE
   configuration of every preset parameter (see params.js).
   Each base preset is the "Medium" variant; "Natural" and
   "Aggressive" variants are stored as overrides.

   Research basis: docs/RESEARCH-NOTES.md. Artist presets are
   "inspired by described traits" — NOT the artists' real
   chains (which are not published). No audio was listened to.
   Labels: D = documented in a cited source, W = widely
   described, I = inference (engineering interpretation),
   M = measured from audio (Westwood collection: 30-s official previews,
   see docs/WESTWOOD-RESEARCH.md).

   Key/Scale are song-dependent: presets never change them.
   Set Key/Scale for your song (or let Match estimate it).
   ============================================================ */
(function (root) {
  'use strict';
  const VM = root.VM = root.VM || {};
  const P = VM.params || (typeof require !== 'undefined' ? require('./params.js') : null);

  const DB_VERSION = 2;

  /**
   * Neutral baseline: every preset parameter with an explicit value.
   * Presets override from here, so no value is ever "left over" from a previous preset.
   */
  const NEUTRAL = {
    'autotune.on': false, 'autotune.amount': 100, 'autotune.retune': 25, 'autotune.humanize': 20,
    'autotune.vibrato': 0, 'autotune.vibratoRate': 5.5, 'autotune.formantPreserve': true, 'autotune.transition': 30,
    'shifter.on': false, 'shifter.pitch': 0, 'shifter.formant': 0, 'shifter.bitMode': false, 'shifter.bitDepth': 16,
    'shifter.srReduce': 1, 'shifter.character': 'warm', 'shifter.bitMix': 100, 'shifter.glide': 0,
    'shifter.wobble': false, 'shifter.wobbleRate': 4, 'shifter.wobbleDepth': 0,
    'eq.on': true, 'eq.hpf': 80, 'eq.lowGain': 0, 'eq.lowFreq': 180, 'eq.midGain': 0, 'eq.midFreq': 2500, 'eq.midQ': 0.8,
    'eq.highGain': 0, 'eq.highFreq': 10000, 'eq.lpf': 20000,
    'eq.lmGain': 0, 'eq.lmFreq': 300, 'eq.lmQ': 1.2, 'eq.hmGain': 0, 'eq.hmFreq': 3500, 'eq.hmQ': 2,
    'gate.on': false, 'gate.threshold': -55, 'gate.range': 12, 'gate.release': 150,
    'deess.on': true, 'deess.freq': 6500, 'deess.amount': 25, 'deess.width': 1.0,
    'comp.on': true, 'comp.threshold': -20, 'comp.ratio': 3, 'comp.attack': 10, 'comp.release': 120,
    'comp.makeup': 2, 'comp.knee': 6, 'comp.mix': 100,
    'sat.on': false, 'sat.drive': 0, 'sat.mix': 50, 'sat.tone': 0, 'sat.character': 'tape',
    'double.on': false, 'double.mix': 0, 'double.detune': 8, 'double.delay': 18, 'double.width': 80,
    'chorus.on': false, 'chorus.mix': 0, 'chorus.rate': 0.8, 'chorus.depth': 30,
    'delay.on': false, 'delay.mix': 0, 'delay.division': '1/4', 'delay.feedback': 25, 'delay.tone': 5000,
    'reverb.on': false, 'reverb.mix': 0, 'reverb.decay': 1.2, 'reverb.predelay': 20, 'reverb.tone': 7000,
    'global.output': 0, 'global.ceiling': -1, 'global.width': 100,
  };

  const LIST = [];
  function add(meta, params, variants) {
    const full = Object.assign({}, NEUTRAL, params);
    LIST.push(Object.assign({ version: 1, schema: P.PARAM_SCHEMA_VERSION, variants: variants || {} }, meta, { params: full }));
  }

  /* ======================= FACTORY ======================= */

  add({
    id: 'default-match', name: 'Default Match', category: 'Factory', version: 2,
    identity: 'Neutral, clean starting point that lets the Match engine do the work.',
    useCase: 'Any vocal before pressing Match; a transparent "just make it sit" chain.',
    description: 'Gentle low cut, light de-essing and 3:1 levelling. Tuning, pitch and effects off. A small room is available but off.',
    references: [{ text: 'General mixing convention (no artist claims).', label: 'I' }],
    recommendedInput: 'Dry, unprocessed vocal recorded to peak around -10 to -6 dBFS.',
    mixNotes: 'Press Match with a reference loaded. Raise Intensity for a closer match.',
    limitations: 'Adds no character of its own by design.',
    suggestedScale: null,
  }, {
    'eq.hpf': 80, 'deess.amount': 25, 'comp.threshold': -22, 'comp.ratio': 3, 'comp.attack': 12, 'comp.release': 140,
    'comp.makeup': 2,
  }, {
    natural: { 'comp.ratio': 2, 'comp.threshold': -20, 'comp.makeup': 1, 'deess.amount': 15 },
    aggressive: { 'comp.ratio': 4, 'comp.threshold': -26, 'comp.makeup': 3.5, 'deess.amount': 35, 'eq.hpf': 100 },
  });

  add({
    id: 'bright-pop', name: 'Bright Pop Vocal', category: 'Factory', version: 2,
    identity: 'Clean, polished and forward with an airy top.',
    useCase: 'Modern pop leads and hooks that must cut through a dense mix.',
    description: 'Tidied low-mids, +2 dB presence, +3 dB air shelf, firm de-essing, 4:1 compression, natural tuning, 1/8 delay and a short plate.',
    references: [{ text: 'Common pop vocal practice: HPF ~100 Hz, -2 dB at 250-400 Hz, presence +2 dB, air +3 dB, 4:1 compression, plate + 1/8 delay.', label: 'I' }],
    recommendedInput: 'Close-mic, dry vocal; not already bright (de-ess is tuned for a +3 dB air lift).',
    mixNotes: 'Turn on Doubler for choruses. Set Key/Scale if Auto-Tune is used.',
    limitations: 'Air boost can expose a noisy or cheap mic; reduce High if hiss rises.',
    suggestedScale: 'Song key (major keys are common in pop, but set it to your song).',
  }, {
    'autotune.on': true, 'autotune.retune': 35, 'autotune.humanize': 50, 'autotune.transition': 40,
    'eq.hpf': 100, 'eq.lowGain': -1.5, 'eq.lowFreq': 300, 'eq.midGain': 2, 'eq.midFreq': 4000, 'eq.midQ': 0.9,
    'eq.highGain': 3, 'eq.highFreq': 11000,
    'deess.amount': 40, 'deess.freq': 7000,
    'comp.threshold': -24, 'comp.ratio': 4, 'comp.attack': 8, 'comp.release': 100, 'comp.makeup': 3,
    'sat.on': true, 'sat.drive': 10, 'sat.mix': 40, 'sat.character': 'tape',
    'delay.on': true, 'delay.mix': 10, 'delay.division': '1/8', 'delay.feedback': 25, 'delay.tone': 4500,
    'reverb.on': true, 'reverb.mix': 14, 'reverb.decay': 1.5, 'reverb.predelay': 25, 'reverb.tone': 8000,
  }, {
    natural: { 'autotune.retune': 50, 'autotune.humanize': 70, 'eq.highGain': 2, 'comp.ratio': 3, 'comp.threshold': -22, 'reverb.mix': 10, 'delay.mix': 6 },
    aggressive: { 'autotune.retune': 15, 'autotune.humanize': 25, 'eq.highGain': 4, 'eq.midGain': 2.5, 'deess.amount': 50, 'comp.ratio': 5, 'comp.threshold': -27, 'double.on': true, 'double.mix': 25 },
  });

  add({
    id: 'warm-ballad', name: 'Warm Ballad', category: 'Factory', version: 2,
    identity: 'Intimate, dynamic and smooth with a long, soft hall.',
    useCase: 'Ballads, acoustic and R&B slow songs where dynamics matter.',
    description: 'Low-mid warmth, soft presence, no air boost, gentle 2.5:1 compression, light tape saturation, very natural tuning and a long hall.',
    references: [{ text: 'Common ballad practice: gentle optical-style compression 2-3:1, slight 150-250 Hz lift, long hall 2-3 s.', label: 'I' }],
    recommendedInput: 'Expressive dry vocal with good mic technique; works best with a warm or neutral mic.',
    mixNotes: 'Keep Intensity moderate when matching to preserve dynamics.',
    limitations: 'Long reverb can blur fast phrases; shorten Decay for up-tempo songs.',
    suggestedScale: 'Song key.',
  }, {
    'autotune.on': true, 'autotune.amount': 70, 'autotune.retune': 60, 'autotune.humanize': 75, 'autotune.transition': 70,
    'eq.hpf': 70, 'eq.lowGain': 1.5, 'eq.lowFreq': 200, 'eq.midGain': 1, 'eq.midFreq': 3000, 'eq.midQ': 0.7,
    'eq.highGain': -0.5, 'eq.highFreq': 10000,
    'deess.amount': 25,
    'comp.threshold': -22, 'comp.ratio': 2.5, 'comp.attack': 20, 'comp.release': 250, 'comp.makeup': 2,
    'sat.on': true, 'sat.drive': 18, 'sat.mix': 40, 'sat.tone': -1, 'sat.character': 'tape',
    'reverb.on': true, 'reverb.mix': 20, 'reverb.decay': 2.6, 'reverb.predelay': 40, 'reverb.tone': 6000,
  }, {
    natural: { 'autotune.on': false, 'comp.ratio': 2, 'sat.drive': 10, 'reverb.mix': 15 },
    aggressive: { 'autotune.retune': 40, 'comp.ratio': 3.5, 'comp.threshold': -25, 'sat.drive': 28, 'reverb.mix': 26, 'reverb.decay': 3.2, 'delay.on': true, 'delay.mix': 8, 'delay.division': '1/4' },
  });

  add({
    id: 'rap-hiphop', name: 'Rap / Hip-Hop', category: 'Factory', version: 2,
    identity: 'Upfront, consistent and punchy, mostly dry.',
    useCase: 'Rap verses and spoken-word over beats.',
    description: 'HPF 95 Hz, +2.5 dB presence, modest air, 4:1 compression with fast-ish attack, a short 1/16 slapback, tuning off.',
    references: [{ text: 'Common rap practice: presence +2-3 dB at 2-5 kHz, 4:1 compression 6-8 dB GR, short room or slapback.', label: 'I' }],
    recommendedInput: 'Dry, close-mic rap vocal.',
    mixNotes: 'Turn on Auto-Tune (with your song key) for melodic hooks.',
    limitations: 'No limiter stage in this chain; keep the vocal bus peak-safe in your DAW.',
    suggestedScale: null,
  }, {
    'eq.hpf': 95, 'eq.lowGain': -1, 'eq.lowFreq': 250, 'eq.midGain': 2.5, 'eq.midFreq': 3200, 'eq.midQ': 0.9,
    'eq.highGain': 1, 'eq.highFreq': 11000,
    'deess.amount': 35,
    'comp.threshold': -25, 'comp.ratio': 4, 'comp.attack': 6, 'comp.release': 90, 'comp.makeup': 3,
    'sat.on': true, 'sat.drive': 15, 'sat.mix': 40, 'sat.character': 'tube',
    'delay.on': true, 'delay.mix': 6, 'delay.division': '1/16', 'delay.feedback': 10, 'delay.tone': 4000,
  }, {
    natural: { 'comp.ratio': 3, 'comp.threshold': -22, 'eq.midGain': 1.5, 'sat.drive': 8, 'delay.on': false },
    aggressive: { 'comp.ratio': 6, 'comp.threshold': -28, 'comp.attack': 3, 'eq.midGain': 3, 'sat.drive': 28, 'deess.amount': 45 },
  });

  add({
    id: 'broadcast-polish', name: 'Broadcast Polish', category: 'Factory', version: 2,
    identity: 'Clear, even, radio/podcast-ready speech.',
    useCase: 'Podcasts, voice-over, streaming and announcements.',
    description: 'De-mud at 300 Hz, +2 dB presence, de-essing, 3.5:1 levelling compression. No reverb, no tuning, no effects.',
    references: [{ text: 'Common broadcast practice: HPF 80-100 Hz, de-mud 200-400 Hz, presence +2 dB, ~-16 LUFS for podcasts.', label: 'I' }],
    recommendedInput: 'Spoken voice, close mic, quiet room.',
    mixNotes: 'Use Match with a reference episode to align loudness and tone.',
    limitations: 'Not a loudness normaliser; final -16 LUFS (or platform target) must be set at mastering/export.',
    suggestedScale: null,
  }, {
    'eq.hpf': 90, 'eq.lowGain': -2, 'eq.lowFreq': 300, 'eq.midGain': 2, 'eq.midFreq': 3500, 'eq.midQ': 0.8,
    'eq.highGain': 1, 'eq.highFreq': 10000,
    'deess.amount': 35, 'deess.freq': 6000,
    'comp.threshold': -24, 'comp.ratio': 3.5, 'comp.attack': 10, 'comp.release': 160, 'comp.makeup': 3.5, 'comp.knee': 8,
  }, {
    natural: { 'comp.ratio': 2.5, 'comp.threshold': -22, 'comp.makeup': 2.5, 'eq.lowGain': -1 },
    aggressive: { 'comp.ratio': 5, 'comp.threshold': -28, 'comp.makeup': 5, 'eq.midGain': 3, 'deess.amount': 45 },
  });

  add({
    id: 'lofi-texture', name: 'Lo-Fi Texture', category: 'Factory', version: 2,
    identity: 'Band-limited, characterful, cassette-like.',
    useCase: 'Lo-fi hip-hop, bedroom pop, intros and textural layers.',
    description: 'HPF 220 Hz, LPF 7 kHz, tape saturation, subtle 12-bit / 2x sample-rate texture, heavier slow compression and a dark slap delay.',
    references: [{ text: 'Common lo-fi practice: HPF 200-300 Hz, LPF 5-8 kHz, tape/bit saturation, slower compression, dark short ambience.', label: 'I' }],
    recommendedInput: 'Any vocal; especially effective on soft, close performances.',
    mixNotes: 'Pull 8-bit Mix down if consonants get crunchy.',
    limitations: 'Deliberately removes lows and highs; not for a full-range lead.',
    suggestedScale: null,
  }, {
    'shifter.on': true, 'shifter.bitMode': true, 'shifter.bitDepth': 12, 'shifter.srReduce': 2, 'shifter.character': 'warm', 'shifter.bitMix': 40,
    'eq.hpf': 220, 'eq.lowGain': 0, 'eq.midGain': 2, 'eq.midFreq': 1400, 'eq.midQ': 0.7, 'eq.highGain': -2, 'eq.highFreq': 6000, 'eq.lpf': 7000,
    'deess.amount': 15,
    'comp.threshold': -26, 'comp.ratio': 4.5, 'comp.attack': 20, 'comp.release': 300, 'comp.makeup': 3,
    'sat.on': true, 'sat.drive': 40, 'sat.mix': 60, 'sat.tone': -2, 'sat.character': 'tape',
    'delay.on': true, 'delay.mix': 10, 'delay.division': '1/8', 'delay.feedback': 20, 'delay.tone': 2500,
    'reverb.on': true, 'reverb.mix': 8, 'reverb.decay': 0.8, 'reverb.predelay': 10, 'reverb.tone': 3500, 'global.width': 80,
  }, {
    natural: { 'shifter.bitMix': 20, 'eq.lpf': 9000, 'eq.hpf': 160, 'sat.drive': 25 },
    aggressive: { 'shifter.bitDepth': 8, 'shifter.srReduce': 4, 'shifter.bitMix': 60, 'eq.lpf': 5000, 'eq.hpf': 280, 'sat.drive': 60 },
  });

  /* ======================= UNDERGROUND ======================= */

  add({
    id: 'slayr-rage', name: 'SL4YER Rage', category: 'Underground', version: 2,
    artist: 'slayr (Philadelphia; Half Blood, Half Blood (BloodLuxe))',
    identity: 'Audible hard-ish Auto-Tune drenched in bright reverb, firm and forward against loud 808s.',
    useCase: 'Rage / digicore leads and hooks over distorted trap beats.',
    description: 'Retune 8 ms, low humanize; presence and air lift; firm 4:1 compression; light drive (distortion is mostly in the beat); bright 1.6 s reverb plus a low 1/8 delay; extra de-essing for the bright tail.',
    references: [
      { text: 'Heavy Auto-Tune is central (user reviews; Needle Drop on AVANT NOVA).', label: 'W' },
      { text: 'Prominent reverb ("heavily auto-tuned and reverbed").', label: 'W' },
      { text: 'Distortion is mostly in the beats, not the voice.', label: 'W' },
      { text: 'Pitch character varies by song (high register on some tracks, deep voice on "Nova").', label: 'D' },
      { text: 'Retune, EQ, compression and reverb values are engineering interpretation.', label: 'I' },
    ],
    recommendedInput: 'Dry, energetic, close-mic vocal; set Key/Scale to the beat first.',
    mixNotes: 'Use Pitch/Formant ±3 st per song for a higher or deeper character (off by default).',
    limitations: 'Inspired by described traits; not slayr\'s actual chain (unpublished). Auto-Tune is not rendered as audio in the browser prototype.',
    suggestedScale: 'Song key — not documented; minor keys are common in rage but set it to your beat.',
  }, {
    'autotune.on': true, 'autotune.retune': 8, 'autotune.humanize': 10, 'autotune.transition': 15,
    'eq.hpf': 100, 'eq.lowGain': -1.5, 'eq.lowFreq': 300, 'eq.midGain': 2.5, 'eq.midFreq': 4000, 'eq.midQ': 0.9,
    'eq.highGain': 2, 'eq.highFreq': 10000,
    'deess.amount': 55, 'deess.freq': 7000,
    'comp.threshold': -26, 'comp.ratio': 4, 'comp.attack': 5, 'comp.release': 80, 'comp.makeup': 3.5,
    'sat.on': true, 'sat.drive': 20, 'sat.mix': 35, 'sat.character': 'tube',
    'delay.on': true, 'delay.mix': 8, 'delay.division': '1/8', 'delay.feedback': 25, 'delay.tone': 5000,
    'reverb.on': true, 'reverb.mix': 24, 'reverb.decay': 1.6, 'reverb.predelay': 30, 'reverb.tone': 9000,
  }, {
    natural: { 'autotune.retune': 15, 'autotune.humanize': 20, 'reverb.mix': 16, 'sat.drive': 10, 'comp.ratio': 3.5 },
    aggressive: { 'autotune.retune': 2, 'autotune.humanize': 0, 'reverb.mix': 30, 'reverb.decay': 2.0, 'sat.drive': 32, 'comp.ratio': 5.5, 'comp.threshold': -29, 'deess.amount': 68 },
  });

  add({
    id: 'prettifun-plugg', name: 'Prettifun Plugg', category: 'Underground', version: 2,
    artist: 'Prettifun (Charlotte, NC; FunHouse, FunHouse Deluxe)',
    identity: 'Playful, bright, airy pluggnB with a subtle formant lift — the high voice itself is performed.',
    useCase: 'Playful pluggnB / rage melodies with a high, "cute" delivery.',
    description: 'Retune 18 ms with medium humanize; +1.5 st formant only (no pitch shift); air shelf, box cut; light tape grit; short bright reverb and a wide 1/8 ping-pong delay.',
    references: [
      { text: '"Baby-voiced delivery" over "euphoric, chiptune-inspired production" (Wikipedia).', label: 'D' },
      { text: 'Playful, maximalist, exuberant (PAPER / Wikipedia).', label: 'D' },
      { text: 'The high voice is performed, not a preset — single anonymous user claim, unverified.', label: 'I' },
      { text: 'All processing values are engineering interpretation.', label: 'I' },
    ],
    recommendedInput: 'Perform the high register yourself; the formant lift only brightens it.',
    mixNotes: 'Set Key/Scale to the beat. Keep the lead centred; width comes from the delay.',
    limitations: 'Formant shift is a parameter only in the browser prototype (not rendered). Not Prettifun\'s actual chain.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.retune': 18, 'autotune.humanize': 40, 'autotune.transition': 35,
    'shifter.on': true, 'shifter.pitch': 0, 'shifter.formant': 1.5, 'shifter.glide': 20,
    'eq.hpf': 110, 'eq.lowGain': -2, 'eq.lowFreq': 350, 'eq.midGain': 1, 'eq.midFreq': 3500, 'eq.midQ': 0.8,
    'eq.highGain': 3, 'eq.highFreq': 11000,
    'deess.amount': 42, 'deess.freq': 7500,
    'comp.threshold': -24, 'comp.ratio': 3, 'comp.attack': 8, 'comp.release': 110, 'comp.makeup': 2.5,
    'sat.on': true, 'sat.drive': 15, 'sat.mix': 35, 'sat.character': 'tape',
    'delay.on': true, 'delay.mix': 12, 'delay.division': '1/8', 'delay.feedback': 30, 'delay.tone': 6000,
    'reverb.on': true, 'reverb.mix': 15, 'reverb.decay': 1.1, 'reverb.predelay': 20, 'reverb.tone': 9000, 'global.width': 110,
  }, {
    natural: { 'shifter.on': false, 'shifter.formant': 0, 'autotune.retune': 28, 'eq.highGain': 2, 'delay.mix': 8 },
    aggressive: { 'shifter.formant': 3, 'autotune.retune': 8, 'autotune.humanize': 20, 'sat.drive': 25, 'delay.mix': 16, 'eq.highGain': 3.5, 'deess.amount': 50 },
  });

  add({
    id: 'chipmunk-lead', name: 'Chipmunk Lead', category: 'Underground', version: 2,
    identity: 'Pitched-up character voice: +5 st with partial formant follow, hard-tuned.',
    useCase: 'Nightcore / digicore / hyperpop pitched leads and hooks.',
    description: '+5 st pitch, +2 st formant (synthetic, not full tape-speed), retune 3 ms, HPF 150 Hz, low-mid cut, modest air, strong de-essing, short bright reverb and a quiet double.',
    references: [
      { text: 'Digicore: "high-pitched, breathy vocals", nightcore among its origins (Wikipedia).', label: 'D' },
      { text: 'Hyperpop lists pitch shifter and autotune as typical instruments (Wikipedia).', label: 'D' },
      { text: 'Formant shifting makes a pitched voice sound synthetic rather than sped-up (production guides).', label: 'W' },
      { text: 'Heavy pitching is a style choice, not a genre requirement (Laura Les / 100 gecs, FADER).', label: 'D' },
      { text: 'Specific values are engineering interpretation.', label: 'I' },
    ],
    recommendedInput: 'Clean, dry vocal sung an octave-neutral range; avoid already-bright, sibilant takes.',
    mixNotes: 'Formant 0 = classic sped-up tape; formant = pitch is the most natural; +2 is in between.',
    limitations: 'Pitch and formant shift are parameters only in the browser prototype (not rendered). The octave-down support layer described in the notes is not a module here.',
    suggestedScale: 'Song key — set before tuning (the shift happens first, then tuning).',
  }, {
    'autotune.on': true, 'autotune.retune': 3, 'autotune.humanize': 5, 'autotune.transition': 10,
    'shifter.on': true, 'shifter.pitch': 5, 'shifter.formant': 2, 'shifter.glide': 10,
    'eq.hpf': 150, 'eq.lowGain': -2.5, 'eq.lowFreq': 280, 'eq.midGain': 1, 'eq.midFreq': 2500, 'eq.midQ': 0.8,
    'eq.highGain': 1.5, 'eq.highFreq': 11000,
    'deess.amount': 50, 'deess.freq': 8000,
    'comp.threshold': -24, 'comp.ratio': 4, 'comp.attack': 6, 'comp.release': 90, 'comp.makeup': 3,
    'double.on': true, 'double.mix': 12, 'double.detune': 6, 'double.delay': 15, 'double.width': 60,
    'reverb.on': true, 'reverb.mix': 10, 'reverb.decay': 0.9, 'reverb.predelay': 15, 'reverb.tone': 9000,
  }, {
    natural: { 'shifter.pitch': 3, 'shifter.formant': 3, 'autotune.retune': 10, 'double.on': false },
    aggressive: { 'shifter.pitch': 7, 'shifter.formant': 0, 'autotune.retune': 0, 'autotune.humanize': 0, 'deess.amount': 60, 'reverb.mix': 14 },
  });

  add({
    id: 'drill-rage', name: 'Drill Rage', category: 'Underground', version: 2,
    identity: 'Drill punch with a light rage sheen: tuning only on held notes, gritty and upfront.',
    useCase: 'Hybrid drill / rage verses and hooks over sliding 808s.',
    description: 'Retune 30 ms with high humanize, moderate tube drive (parallel), 4:1 fast-attack compression, presence lift, HPF 100 Hz, 1/16 slapback and a dark 1/8 throw.',
    references: [
      { text: 'No established "rage drill" subgenre found; artists at the overlap exist (Complex).', label: 'D' },
      { text: 'Drill rarely tunes rapped vocals (Sean Donoghue, Sound On Sound).', label: 'D' },
      { text: 'Rage: "screamed autotune vocals" (Wikipedia).', label: 'D' },
      { text: 'This preset is a deliberate hybrid; values are interpretation.', label: 'I' },
    ],
    recommendedInput: 'Aggressive, dry rap vocal; set Key/Scale if held notes are sung.',
    mixNotes: 'Lower Auto-Tune Amount to 0 for a pure drill verse, keep it on for hooks.',
    limitations: 'Hybrid by design — mostly inference.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.amount': 80, 'autotune.retune': 30, 'autotune.humanize': 60, 'autotune.transition': 25,
    'eq.hpf': 100, 'eq.lowGain': 0.5, 'eq.lowFreq': 200, 'eq.midGain': 2.5, 'eq.midFreq': 3000, 'eq.midQ': 0.9,
    'eq.highGain': 0.5, 'eq.highFreq': 10000,
    'deess.amount': 40,
    'comp.threshold': -26, 'comp.ratio': 4, 'comp.attack': 4, 'comp.release': 80, 'comp.makeup': 3.5,
    'sat.on': true, 'sat.drive': 30, 'sat.mix': 40, 'sat.character': 'tube',
    'delay.on': true, 'delay.mix': 8, 'delay.division': '1/16', 'delay.feedback': 15, 'delay.tone': 3000,
    'reverb.on': true, 'reverb.mix': 6, 'reverb.decay': 0.6, 'reverb.predelay': 5, 'reverb.tone': 5000,
  }, {
    natural: { 'autotune.amount': 50, 'autotune.retune': 45, 'sat.drive': 18, 'comp.ratio': 3.5 },
    aggressive: { 'autotune.amount': 100, 'autotune.retune': 12, 'autotune.humanize': 30, 'sat.drive': 45, 'sat.mix': 50, 'deess.amount': 50, 'comp.ratio': 5.5, 'comp.threshold': -29 },
  });

  add({
    id: 'plugg-bells', name: 'Plugg Bells', category: 'Underground', version: 2,
    identity: 'Soft, smooth, clearly tuned pluggnB with a dreamy plate and filtered delay.',
    useCase: 'Plugg / pluggnB melodic vocals over sparkly bell melodies.',
    description: 'Retune 14 ms, low-medium humanize; gentle air, harshness dip at 3 kHz, HPF 100 Hz; 3:1 compression; no saturation; 1.8 s plate and a filtered 1/4 delay; light doubles.',
    references: [
      { text: 'PluggnB: "soft melodic vocals" with "dreamy R&B synths" (Wikipedia).', label: 'D' },
      { text: 'Slayworld described as "a crew of Auto-Tune obsessed rappers" (blog).', label: 'D' },
      { text: 'No source found on reverb, width or keys; values are interpretation.', label: 'I' },
    ],
    recommendedInput: 'Soft, close sung vocal; set Key/Scale to the beat.',
    mixNotes: 'Doubles are subtle by default; raise Doubler mix on hooks only.',
    limitations: 'Not tied to any one artist\'s chain.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.retune': 14, 'autotune.humanize': 30, 'autotune.transition': 45,
    'eq.hpf': 100, 'eq.lowGain': -1, 'eq.lowFreq': 300, 'eq.midGain': -1.5, 'eq.midFreq': 3000, 'eq.midQ': 1.0,
    'eq.highGain': 2.5, 'eq.highFreq': 11000,
    'deess.amount': 32,
    'comp.threshold': -23, 'comp.ratio': 3, 'comp.attack': 12, 'comp.release': 150, 'comp.makeup': 2.5,
    'double.on': true, 'double.mix': 14, 'double.detune': 7, 'double.delay': 22, 'double.width': 85,
    'delay.on': true, 'delay.mix': 12, 'delay.division': '1/4', 'delay.feedback': 30, 'delay.tone': 3500,
    'reverb.on': true, 'reverb.mix': 20, 'reverb.decay': 1.8, 'reverb.predelay': 30, 'reverb.tone': 7000,
  }, {
    natural: { 'autotune.retune': 22, 'autotune.humanize': 45, 'double.on': false, 'reverb.mix': 15 },
    aggressive: { 'autotune.retune': 5, 'autotune.humanize': 15, 'double.mix': 22, 'reverb.mix': 26, 'delay.mix': 16, 'eq.highGain': 3 },
  });

  add({
    id: 'gritty-808-rage', name: 'Gritty 808 Rage', category: 'Underground', version: 2,
    identity: 'Hard-tuned, wall-like and distorted — but parallel so words survive.',
    useCase: 'Rage leads in the Yeat / Ken Carson lane over loud, distorted 808s.',
    description: 'Retune 2 ms; de-esser before a hard/tube drive at ~45 % wet; 6:1 heavy compression; HPF 120 Hz, mid bite at 1.5 kHz, controlled top; subtle 12-bit grit; dark plate.',
    references: [
      { text: 'Rage: distorted 808s, "screamed autotune vocals" (Wikipedia; NPR).', label: 'D' },
      { text: 'Yeat, 2093: vocals heavily Auto-Tuned (many user reviews).', label: 'W' },
      { text: 'Ken Carson, A Great Chaos: distortion described mostly at mix/beat level (user reviews).', label: 'W' },
      { text: 'Chain values are interpretation; no engineer statements found.', label: 'I' },
    ],
    recommendedInput: 'Loud, aggressive dry vocal; set Key/Scale to the beat.',
    mixNotes: 'If words blur, lower Saturator Mix before Drive.',
    limitations: 'The chain order in this app is fixed (de-ess before saturation already). Not the artists\' actual chains.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.retune': 2, 'autotune.humanize': 5, 'autotune.transition': 10,
    'shifter.on': true, 'shifter.bitMode': true, 'shifter.bitDepth': 12, 'shifter.srReduce': 1, 'shifter.character': 'gritty', 'shifter.bitMix': 20,
    'eq.hpf': 120, 'eq.lowGain': -1.5, 'eq.lowFreq': 300, 'eq.midGain': 3, 'eq.midFreq': 1500, 'eq.midQ': 0.9,
    'eq.highGain': -1, 'eq.highFreq': 9000,
    'deess.amount': 55, 'deess.freq': 6500,
    'comp.threshold': -28, 'comp.ratio': 6, 'comp.attack': 3, 'comp.release': 70, 'comp.makeup': 4,
    'sat.on': true, 'sat.drive': 45, 'sat.mix': 45, 'sat.tone': -1, 'sat.character': 'hard',
    'reverb.on': true, 'reverb.mix': 12, 'reverb.decay': 1.2, 'reverb.predelay': 15, 'reverb.tone': 4500,
  }, {
    natural: { 'sat.drive': 30, 'sat.mix': 30, 'shifter.bitMix': 0, 'shifter.bitMode': false, 'comp.ratio': 4.5, 'autotune.retune': 6 },
    aggressive: { 'sat.drive': 65, 'sat.mix': 55, 'shifter.bitDepth': 8, 'shifter.bitMix': 30, 'comp.ratio': 8, 'comp.threshold': -31, 'deess.amount': 65 },
  });

  add({
    id: 'opium-dark', name: 'Opium Dark', category: 'Underground', version: 1,
    identity: 'Dark, saturated, heavily compressed lead with a long, damped "vampire" space.',
    useCase: 'Opium-label-style dark rage (WLR-era Carti, Ken Carson, Destroy Lonely, HXG lanes).',
    description: 'Gentle air cut, presence at 2.5 kHz for words, low-mid weight; tube drive; retune 8 ms; 5:1 compression; long dark hall (2.6 s, damped) and a dark 1/4 delay. Formant macro off by default.',
    references: [
      { text: 'Whole Lotta Red helped define rage (Wikipedia).', label: 'D' },
      { text: 'Carti\'s "baby voice" is a performance register; no source says how/if it is processed (FADER, Rolling Stone).', label: 'D' },
      { text: 'Destroy Lonely: "spacey melodic flows", "vampire" aesthetic.', label: 'W' },
      { text: '"Heavy reverb" for this sound is not documented — the long dark space is interpretation.', label: 'I' },
    ],
    recommendedInput: 'Dry vocal, any register; perform the voice character rather than relying on shifting.',
    mixNotes: 'Keep the dry lead upfront; reduce Reverb Mix if words wash out.',
    limitations: 'Inspired by described traits only; no published chain.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.retune': 8, 'autotune.humanize': 15, 'autotune.transition': 20,
    'eq.hpf': 90, 'eq.lowGain': 1, 'eq.lowFreq': 220, 'eq.midGain': 2, 'eq.midFreq': 2500, 'eq.midQ': 0.9,
    'eq.highGain': -1.5, 'eq.highFreq': 10000,
    'deess.amount': 40,
    'comp.threshold': -27, 'comp.ratio': 5, 'comp.attack': 5, 'comp.release': 100, 'comp.makeup': 4,
    'sat.on': true, 'sat.drive': 32, 'sat.mix': 45, 'sat.tone': -1.5, 'sat.character': 'tube',
    'delay.on': true, 'delay.mix': 10, 'delay.division': '1/4', 'delay.feedback': 35, 'delay.tone': 2500,
    'reverb.on': true, 'reverb.mix': 20, 'reverb.decay': 2.6, 'reverb.predelay': 35, 'reverb.tone': 3500,
  }, {
    natural: { 'sat.drive': 20, 'reverb.mix': 14, 'comp.ratio': 4, 'autotune.retune': 15 },
    aggressive: { 'sat.drive': 48, 'sat.mix': 55, 'reverb.mix': 26, 'reverb.decay': 3.2, 'comp.ratio': 6.5, 'comp.threshold': -30, 'autotune.retune': 3 },
  });

  add({
    id: 'plugg-ambient', name: 'Plugg Ambient', category: 'Underground', version: 1,
    identity: 'Floating, understated vocal inside generous reverb and delay; soft top, no distortion.',
    useCase: 'Ambient / dream plugg and cloud-rap vocals.',
    description: 'Soft tuning (retune 22 ms, medium humanize), gentle 2.5:1 compression, +1.5 dB air, long dark hall (3.2 s, 50 ms pre-delay) and a filtered 1/4-dotted ping-pong; width on the effects.',
    references: [
      { text: 'Ambient plugg: "generous reverb and delay for a floating feel" (wiki-style sources).', label: 'W' },
      { text: 'Dream plugg vocals: "melodic and reverb-kissed, often autotuned and understated".', label: 'W' },
      { text: '"Pitched-up vocals" mentioned — optional, off by default here.', label: 'W' },
      { text: 'Values are interpretation.', label: 'I' },
    ],
    recommendedInput: 'Soft, breathy sung or murmured vocal; set Key/Scale to the beat.',
    mixNotes: 'Pre-delay keeps words ahead of the wash. Shifter +2 st (formant 0) for a pitched-up variant.',
    limitations: 'No effects ducking in this chain; lower Reverb Mix if lyrics must be clear.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.retune': 22, 'autotune.humanize': 45, 'autotune.transition': 60,
    'eq.hpf': 100, 'eq.lowGain': -1, 'eq.lowFreq': 250, 'eq.midGain': -1, 'eq.midFreq': 3000, 'eq.midQ': 0.8,
    'eq.highGain': 1.5, 'eq.highFreq': 11000,
    'deess.amount': 30,
    'comp.threshold': -22, 'comp.ratio': 2.5, 'comp.attack': 15, 'comp.release': 200, 'comp.makeup': 2,
    'chorus.on': true, 'chorus.mix': 12, 'chorus.rate': 0.4, 'chorus.depth': 25,
    'delay.on': true, 'delay.mix': 16, 'delay.division': '1/4d', 'delay.feedback': 40, 'delay.tone': 3000,
    'reverb.on': true, 'reverb.mix': 32, 'reverb.decay': 3.2, 'reverb.predelay': 50, 'reverb.tone': 4500, 'global.width': 120,
  }, {
    natural: { 'reverb.mix': 22, 'reverb.decay': 2.4, 'delay.mix': 10, 'chorus.on': false },
    aggressive: { 'reverb.mix': 40, 'reverb.decay': 4.0, 'delay.mix': 22, 'delay.feedback': 50, 'shifter.on': true, 'shifter.pitch': 2, 'shifter.formant': 0 },
  });

  add({
    id: 'hyperpop-bright', name: 'Hyperpop Bright', category: 'Underground', version: 1,
    identity: 'Obvious-effect hard Auto-Tune, very bright, crushed edges and wide doubles.',
    useCase: 'Hyperpop / digicore leads (100 gecs-style processing; glaive-style takes are less processed).',
    description: 'Retune 0 ms / humanize 0, +2 st pitch with formant preserved, +3.5 dB air and presence, strong de-essing, 4:1 compression, hard-clip saturation ~25 % wet, light 12-bit crunch, short bright plate, 1/8 delay, doubles.',
    references: [
      { text: 'Hyperpop: "heavily processed" vocals; autotune and pitch shifter are typical (Wikipedia).', label: 'D' },
      { text: 'Autotune used "as an obvious effect" (secondary guides).', label: 'W' },
      { text: '100 gecs still heavily Auto-Tuned, later not pitched up (FADER).', label: 'D' },
      { text: 'glaive\'s vocals reportedly not heavily processed (AltPress via Wikipedia).', label: 'D' },
      { text: 'Values are interpretation.', label: 'I' },
    ],
    recommendedInput: 'Dry, in-tune-ish vocal; set Key/Scale to the song (hard tuning to the wrong key sounds broken).',
    mixNotes: 'Use the Natural variant for glaive-style, lighter processing.',
    limitations: 'Pitch shift not rendered in the browser prototype.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.retune': 0, 'autotune.humanize': 0, 'autotune.transition': 5,
    'shifter.on': true, 'shifter.pitch': 2, 'shifter.formant': 0, 'shifter.bitMode': true, 'shifter.bitDepth': 12, 'shifter.srReduce': 1, 'shifter.character': 'digital', 'shifter.bitMix': 15,
    'eq.hpf': 120, 'eq.lowGain': -1.5, 'eq.lowFreq': 300, 'eq.midGain': 2, 'eq.midFreq': 4500, 'eq.midQ': 0.9,
    'eq.highGain': 3.5, 'eq.highFreq': 10000,
    'deess.amount': 60, 'deess.freq': 7500,
    'comp.threshold': -26, 'comp.ratio': 4, 'comp.attack': 4, 'comp.release': 80, 'comp.makeup': 3.5,
    'sat.on': true, 'sat.drive': 30, 'sat.mix': 25, 'sat.character': 'hard',
    'double.on': true, 'double.mix': 22, 'double.detune': 10, 'double.delay': 14, 'double.width': 100,
    'delay.on': true, 'delay.mix': 10, 'delay.division': '1/8', 'delay.feedback': 25, 'delay.tone': 7000,
    'reverb.on': true, 'reverb.mix': 12, 'reverb.decay': 1.0, 'reverb.predelay': 15, 'reverb.tone': 10000, 'global.width': 115,
  }, {
    natural: { 'autotune.retune': 12, 'autotune.humanize': 20, 'shifter.on': false, 'shifter.pitch': 0, 'shifter.bitMode': false, 'sat.drive': 12, 'eq.highGain': 2.5, 'double.mix': 12 },
    aggressive: { 'shifter.pitch': 4, 'shifter.bitDepth': 8, 'shifter.bitMix': 30, 'sat.drive': 50, 'sat.mix': 35, 'eq.highGain': 4.5, 'deess.amount': 72 },
  });

  add({
    id: 'jersey-club-cut', name: 'Jersey Club Cut', category: 'Underground', version: 1,
    identity: 'Dry, tight, transient-forward vocal for chops and stabs.',
    useCase: 'Vocals and vocal chops over 130-140 BPM Jersey club.',
    description: 'Fast 4:1 compression with short release, presence +2.5 dB, HPF 150 Hz, light-medium tuning (retune 15 ms), almost no reverb, optional 1/16 throws at low mix.',
    references: [
      { text: 'Jersey club: ~130-140 BPM; vocal chops are very short stabs repeated in rapid runs (genre guides; sources conflict on kick pattern).', label: 'W' },
      { text: 'Values are interpretation; no engineer-level source found.', label: 'I' },
    ],
    recommendedInput: 'Short, rhythmic vocal phrases; set Tempo to the track for the 1/16 delay.',
    mixNotes: 'Real chopping/stutter is an editing task (no chop module in this app).',
    limitations: 'Static preset — it cannot create chops by itself.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.retune': 15, 'autotune.humanize': 20, 'autotune.transition': 15,
    'eq.hpf': 150, 'eq.lowGain': -1, 'eq.lowFreq': 300, 'eq.midGain': 2.5, 'eq.midFreq': 3000, 'eq.midQ': 0.9,
    'eq.highGain': 1.5, 'eq.highFreq': 10000,
    'deess.amount': 38,
    'comp.threshold': -25, 'comp.ratio': 4, 'comp.attack': 2, 'comp.release': 50, 'comp.makeup': 3,
    'sat.on': true, 'sat.drive': 12, 'sat.mix': 35, 'sat.character': 'tape',
    'delay.on': true, 'delay.mix': 7, 'delay.division': '1/16', 'delay.feedback': 20, 'delay.tone': 5000,
    'reverb.on': true, 'reverb.mix': 5, 'reverb.decay': 0.5, 'reverb.predelay': 0, 'reverb.tone': 7000,
  }, {
    natural: { 'autotune.retune': 25, 'comp.ratio': 3, 'delay.on': false },
    aggressive: { 'autotune.retune': 5, 'comp.ratio': 6, 'comp.threshold': -28, 'comp.attack': 1, 'sat.drive': 25, 'delay.mix': 12 },
  });

  add({
    id: 'phonk-grit', name: 'Phonk Grit', category: 'Underground', version: 1,
    identity: 'Band-limited, distorted, Memphis-tape vocal texture — a sound, not a lead.',
    useCase: 'Phonk / drift phonk vocal samples and textures.',
    description: 'HPF 230 Hz, LPF 7 kHz, heavy tape drive ~50 % wet, 8-bit warm crunch at 35 %, 6:1 slow-release compression, dark short reverb and a dark 1/8 echo, near-mono.',
    references: [
      { text: 'Phonk: Memphis rap-inspired vocals, chopped and screwed production (Wikipedia).', label: 'D' },
      { text: 'Drift phonk: distorted sounds that often make sampled lyrics unrecognisable (Wikipedia).', label: 'D' },
      { text: 'Values are interpretation.', label: 'I' },
    ],
    recommendedInput: 'Short vocal phrases or samples; lyrics intelligibility is not the goal.',
    mixNotes: 'Aggressive variant adds a "screwed" -3 st pitch (formant follows).',
    limitations: 'Pitch shift not rendered in the browser prototype.',
    suggestedScale: 'Song key — not documented (phonk often uses minor/phrygian-flavoured loops, unverified).',
  }, {
    'shifter.on': true, 'shifter.bitMode': true, 'shifter.bitDepth': 8, 'shifter.srReduce': 3, 'shifter.character': 'warm', 'shifter.bitMix': 35,
    'eq.hpf': 230, 'eq.lowGain': 0, 'eq.midGain': 3, 'eq.midFreq': 1200, 'eq.midQ': 0.8, 'eq.highGain': -2, 'eq.highFreq': 6000, 'eq.lpf': 7000,
    'deess.amount': 30,
    'comp.threshold': -28, 'comp.ratio': 6, 'comp.attack': 10, 'comp.release': 350, 'comp.makeup': 3.5,
    'sat.on': true, 'sat.drive': 55, 'sat.mix': 50, 'sat.tone': -1, 'sat.character': 'tape',
    'delay.on': true, 'delay.mix': 10, 'delay.division': '1/8', 'delay.feedback': 30, 'delay.tone': 2000,
    'reverb.on': true, 'reverb.mix': 8, 'reverb.decay': 0.9, 'reverb.predelay': 5, 'reverb.tone': 3000, 'global.width': 60,
  }, {
    natural: { 'shifter.bitMix': 15, 'sat.drive': 35, 'eq.lpf': 9000, 'eq.hpf': 180, 'comp.ratio': 4.5 },
    aggressive: { 'shifter.pitch': -3, 'shifter.formant': -3, 'shifter.bitDepth': 8, 'shifter.srReduce': 4, 'shifter.bitMix': 45, 'sat.drive': 75, 'sat.mix': 60, 'eq.lpf': 5500 },
  });

  add({
    id: 'reggaeton-auto', name: 'Reggaeton Auto', category: 'Underground', version: 1,
    identity: 'Polished, bright, audibly tuned lead with loosely-aligned stacked doubles.',
    useCase: 'Reggaeton / Latin trap leads and hooks.',
    description: 'Retune 8 ms, low humanize; +2.5 dB air, presence, tidy 300 Hz, HPF 100 Hz; clean 3.5:1 compression; no audible distortion; doubles ±9 ct / 20 ms panned wide; medium plate and 1/8 delay.',
    references: [
      { text: 'Reggaeton technique: stacked doubles and harmonies aligned in pairs, not all tightly (Jose "Hyde" Cotto, Mix).', label: 'D' },
      { text: 'La Paciencia (Bad Bunny\'s engineer) mixes the voice "to make sure everything sounds perfect" (Billboard).', label: 'D' },
      { text: 'Auto-Tune as an audible effect; many stacked voices (hobbyist forum claims).', label: 'I' },
      { text: 'No tuning-speed source for Bad Bunny / J Balvin / Ozuna — values are interpretation.', label: 'I' },
    ],
    recommendedInput: 'Clean dry lead; record real doubles where possible and use the Doubler as support.',
    mixNotes: 'Set Key/Scale to the song. Tempo matters for the 1/8 delay (reggaeton ~90-100 BPM).',
    limitations: 'Doubler is a simulated double, not a real second take.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.retune': 8, 'autotune.humanize': 15, 'autotune.transition': 20,
    'eq.hpf': 100, 'eq.lowGain': -1.5, 'eq.lowFreq': 300, 'eq.midGain': 1.5, 'eq.midFreq': 4000, 'eq.midQ': 0.8,
    'eq.highGain': 2.5, 'eq.highFreq': 11000,
    'deess.amount': 40, 'deess.freq': 7000,
    'comp.threshold': -24, 'comp.ratio': 3.5, 'comp.attack': 8, 'comp.release': 110, 'comp.makeup': 3,
    'double.on': true, 'double.mix': 24, 'double.detune': 9, 'double.delay': 20, 'double.width': 95,
    'delay.on': true, 'delay.mix': 9, 'delay.division': '1/8', 'delay.feedback': 25, 'delay.tone': 5000,
    'reverb.on': true, 'reverb.mix': 14, 'reverb.decay': 1.4, 'reverb.predelay': 25, 'reverb.tone': 8000,
  }, {
    natural: { 'autotune.retune': 20, 'autotune.humanize': 30, 'double.mix': 14, 'eq.highGain': 2 },
    aggressive: { 'autotune.retune': 2, 'autotune.humanize': 5, 'double.mix': 32, 'eq.highGain': 3.5, 'comp.ratio': 4.5, 'comp.threshold': -27, 'deess.amount': 48 },
  });

  add({
    id: 'drill-dark', name: 'Drill Dark', category: 'Underground', version: 1,
    identity: 'Dry, dark-but-intelligible, upfront drill vocal — tuning off.',
    useCase: 'UK / Brooklyn drill verses (Pop Smoke, Central Cee, Fivio Foreign lanes).',
    description: 'Tuning off; 4:1 medium-attack compression; presence +2 dB at 2.5 kHz, low-mid body, ≤ +0.5 dB air, HPF 90 Hz; light tube rasp; 1/16 slapback and a small dark room (≤ 8 %).',
    references: [
      { text: 'Central Cee\'s vocals delivered dry; tuning in drill is rare unless sung (Sean Donoghue, Sound On Sound).', label: 'D' },
      { text: 'Drill avoids Auto-Tune in favour of expressive delivery (production guides).', label: 'W' },
      { text: 'Pop Smoke: "I need to fight the beat"; careful his vocals weren\'t too loud (Complex).', label: 'D' },
      { text: 'Values are interpretation.', label: 'I' },
    ],
    recommendedInput: 'Dry rap vocal with strong delivery.',
    mixNotes: 'Sit the vocal into the beat rather than far on top (per the Pop Smoke anecdote).',
    limitations: 'Raspy/dark timbre is mostly the performer\'s voice; processing cannot create it.',
    suggestedScale: null,
  }, {
    'eq.hpf': 90, 'eq.lowGain': 1, 'eq.lowFreq': 200, 'eq.midGain': 2, 'eq.midFreq': 2500, 'eq.midQ': 0.9,
    'eq.highGain': 0.5, 'eq.highFreq': 10000,
    'deess.amount': 32,
    'comp.threshold': -25, 'comp.ratio': 4, 'comp.attack': 12, 'comp.release': 100, 'comp.makeup': 3,
    'sat.on': true, 'sat.drive': 18, 'sat.mix': 35, 'sat.tone': -1, 'sat.character': 'tube',
    'delay.on': true, 'delay.mix': 6, 'delay.division': '1/16', 'delay.feedback': 10, 'delay.tone': 3000,
    'reverb.on': true, 'reverb.mix': 7, 'reverb.decay': 0.6, 'reverb.predelay': 5, 'reverb.tone': 4500,
  }, {
    natural: { 'comp.ratio': 3, 'comp.threshold': -22, 'sat.drive': 8, 'delay.on': false },
    aggressive: { 'comp.ratio': 5.5, 'comp.threshold': -28, 'comp.attack': 8, 'sat.drive': 30, 'eq.midGain': 3 },
  });

  add({
    id: 'trap-sing', name: 'Trap Sing', category: 'Underground', version: 1,
    identity: 'Always-on, melodic tuning into a warm tube front end with a quarter-note delay and plate.',
    useCase: 'Melodic trap singing (Future / Young Thug / Gunna / Lil Baby lanes).',
    description: 'Retune 18 ms, low-medium humanize; tube saturation (low drive); 3.5:1 optical-style compression (slower attack/release); HPF 90 Hz, -1.5 dB at 300 Hz, presence and air +2 dB; 1/4 delay 12 % and medium plate.',
    references: [
      { text: 'Future monitors with Auto-Tune, a quarter-note delay and reverb while tracking; Auto-Tune always on (Seth Firkins, RBMA/Paste).', label: 'D' },
      { text: 'U 87 Ai -> Neve 1073 -> Tube-Tech CL1B on one session (Seth Firkins).', label: 'D' },
      { text: 'Firkins: settings below ~15 (Antares scale) start to sound robotic — not necessarily ms.', label: 'D' },
      { text: 'Young Thug: one chain, settings per artist (Alex Tumay). Thug retune numbers online are unverified.', label: 'D' },
      { text: 'Tube/optical front end is a loose model of the documented 1073 -> CL1B; values are interpretation.', label: 'I' },
    ],
    recommendedInput: 'Melodic sung/rapped vocal; set Key/Scale to the beat.',
    mixNotes: 'Set Tempo so the 1/4 delay locks to the beat.',
    limitations: 'Not the engineers\' exact settings; hardware is only loosely approximated.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.retune': 18, 'autotune.humanize': 25, 'autotune.transition': 30,
    'eq.hpf': 90, 'eq.lowGain': -1.5, 'eq.lowFreq': 300, 'eq.midGain': 2, 'eq.midFreq': 3500, 'eq.midQ': 0.8,
    'eq.highGain': 2, 'eq.highFreq': 11000,
    'deess.amount': 36,
    'comp.threshold': -24, 'comp.ratio': 3.5, 'comp.attack': 15, 'comp.release': 200, 'comp.makeup': 3,
    'sat.on': true, 'sat.drive': 15, 'sat.mix': 45, 'sat.character': 'tube',
    'delay.on': true, 'delay.mix': 12, 'delay.division': '1/4', 'delay.feedback': 30, 'delay.tone': 4000,
    'reverb.on': true, 'reverb.mix': 15, 'reverb.decay': 1.5, 'reverb.predelay': 25, 'reverb.tone': 7000,
  }, {
    natural: { 'autotune.retune': 28, 'autotune.humanize': 40, 'delay.mix': 8, 'reverb.mix': 11 },
    aggressive: { 'autotune.retune': 6, 'autotune.humanize': 10, 'sat.drive': 25, 'comp.ratio': 4.5, 'comp.threshold': -27, 'delay.mix': 16 },
  });

  /* ======================= WESTWOOD COLLECTION =======================
     Built from MEASUREMENTS of the official 30-second Apple Music previews of 8 Westwood songs
     (vocals separated with an open-source MDX-Net model), compared with 7 genre songs run through the
     identical pipeline. Full method, per-song data, controls and limitations: docs/WESTWOOD-RESEARCH.md.
     Label M = measured from those previews. These are NOT the artist's real chain (unpublished). */

  const WESTWOOD_ARTIST = 'Westwood (Spotify artist 3ROUUVgC0l5pYp3wLQQ05v · Apple Music artist 1719387562)';
  const WESTWOOD_COMMON_REFS = [
    { text: 'All 8 reference previews show pitch correction: 72–91 % of voiced 10 ms frames lie within ±15 cents of a semitone grid (genre baseline median 80 %; dry untuned test vocals 33–36 %, unchanged by the separation step).', label: 'M' },
    { text: 'Versus the genre baseline (median of 8 vs 7 songs): -7 dB at 98 Hz and -10 dB at 124 Hz (tight low end), +2 to +3 dB at 200–260 Hz (body), +3 dB at 9.8 kHz and +6 dB at 12.5 kHz (air); centroid 1527 vs 1355 Hz.', label: 'M' },
    { text: 'Wider vocal image than the baseline: side/mid -10.3 dB vs -15.7 dB (stacked doubles / stereo layers; the analysis cannot tell doubles from harmonies or stereo FX).', label: 'M' },
    { text: 'Every song\'s pitch grid sits about 48 cents (≈ a quarter-tone) off A = 440 Hz; baseline songs measure 0–1 cents. Cause unknown (beat tuning or whole-mix pitch change).', label: 'M' },
    { text: 'Listing sites tag "Glamour" as Pop Rap / Contemporary R&B / Electronic / Rage (Rate Your Music); Apple Music files Westwood under Pop.', label: 'D' },
    { text: 'Parameter values translate the measurements into this plugin\'s modules (EQ bands locked at 250 Hz / 1.4 kHz / 10 kHz, Auto-Tune fitted with the plugin\'s own correction model).', label: 'I' },
  ];
  const WESTWOOD_LIMITS = 'Derived from 30-second previews (which section of each song is unknown), separated from full mixes. Auto-Tune is not rendered as audio in the browser prototype. The plugin tunes to A = 440 Hz; Westwood\'s released vocals sit ~48 cents off that grid, so on a standard-tuned beat leave Key/Scale to your beat.';

  add({
    id: 'westwood-emo', name: 'Westwood Core', aliases: ['Westwood Emo'], category: 'Westwood', version: 3,
    artist: WESTWOOD_ARTIST,
    identity: 'The shared Westwood signature: melodic, clearly tuned, tight low end with body, extra air, wide doubles, mostly dry.',
    useCase: 'Starting point for any Westwood-style melodic rap / pop-rap vocal.',
    description: 'Medians across all 8 reference songs: Auto-Tune 12 ms with 60 % humanize and instant note changes; HPF 140 Hz, +1 dB body at 250 Hz, -1 dB at 1.4 kHz, +4.5 dB air at 10 kHz; light de-essing; 4:1 compression; light tape; 30 % doubler with 120 % width; short, low reverb.',
    references: WESTWOOD_COMMON_REFS.concat([
      { text: 'Auto-Tune fit, median of the 8 per-song fits: retune 12 ms, humanize 60 %, transition 0 ms (per-song fits reproduce each song\'s measured in-tune ratio and in-note steadiness).', label: 'M' },
      { text: 'Match engine vs the baseline: 0 % reverb proposed for 6 of 8 songs, compression ratio 1.5–3.8:1 (median 2.6:1) on top of already-finished vocals.', label: 'M' },
    ]),
    recommendedInput: 'Dry, close-mic melodic vocal; mid-to-high register suits it best (measured median F0 of the reference vocals: 255 Hz).',
    mixNotes: 'Pick a song-specific Westwood preset for a closer reading. Press Match with a Westwood song loaded as the reference to fit EQ and dynamics to your voice.',
    limitations: WESTWOOD_LIMITS,
    suggestedScale: 'Your beat\'s key (the reference songs\' keys could not be determined reliably).',
  }, {
    'autotune.on': true, 'autotune.retune': 12, 'autotune.humanize': 60, 'autotune.transition': 0,
    'eq.hpf': 140, 'eq.lowGain': 1, 'eq.lowFreq': 250, 'eq.midGain': -1, 'eq.midFreq': 1400, 'eq.midQ': 1.0,
    'eq.highGain': 4.5, 'eq.highFreq': 10000,
    'deess.amount': 25, 'deess.freq': 7000,
    'comp.threshold': -25, 'comp.ratio': 4, 'comp.attack': 8, 'comp.release': 120, 'comp.makeup': 3,
    'sat.on': true, 'sat.drive': 12, 'sat.mix': 35, 'sat.character': 'tape',
    'double.on': true, 'double.mix': 30, 'double.detune': 8, 'double.delay': 20, 'double.width': 100,
    'reverb.on': true, 'reverb.mix': 5, 'reverb.decay': 1.4, 'reverb.predelay': 25, 'reverb.tone': 9000,
    'global.width': 120,
  }, {
    natural: { 'autotune.retune': 22, 'autotune.humanize': 65, 'eq.highGain': 3, 'comp.ratio': 3, 'comp.threshold': -22, 'double.mix': 18, 'global.width': 110, 'sat.drive': 8 },
    aggressive: { 'autotune.retune': 4, 'autotune.humanize': 25, 'autotune.transition': 0, 'eq.highGain': 6, 'deess.amount': 32, 'comp.ratio': 5, 'comp.threshold': -28, 'double.mix': 40, 'global.width': 130, 'sat.drive': 18 },
  });

  add({
    id: 'westwood-rhythmic-dark', name: 'Westwood Rhythmic Dark', category: 'Westwood', version: 1,
    artist: WESTWOOD_ARTIST,
    identity: 'The darker, rhythm-first reading of "Legroom" and "The Man": forward and dry, looser tuning, less air.',
    useCase: 'Rhythmic melodic verses that should sit forward without sparkle.',
    description: 'Auto-Tune 14 ms, 60 % humanize, instant note changes; HPF 140 Hz, -2 dB below 250 Hz, +1 dB at 1.4 kHz, only +2.5 dB air; 3.5:1 compression with a fast release; tape; 30 % doubler; no reverb.',
    references: WESTWOOD_COMMON_REFS.concat([
      { text: 'Legroom and The Man are the darkest references: centroid 1030 / 1111 Hz (others 1480–1779 Hz), high band -14.0 / -14.3 dB re total (others -9.2 to -11.0).', label: 'M' },
      { text: 'Loosest tuning of the set: 72 % / 73 % of frames within ±15 cents, median 8.2 cents off-grid; fitted retune 12–15 ms with high humanize.', label: 'M' },
      { text: 'Vocal sits forward: vocal stem -2.1 LU (Legroom) and -0.1 LU (The Man) relative to the separated instrumental (set median -3.0 LU).', label: 'M' },
      { text: 'Legroom has the most pitch movement between notes (4.1 jumps per voiced second; set median 2.5) — consistent with busy, rhythmic melodic phrasing.', label: 'M' },
      { text: 'Match engine proposed 0 % (Legroom) and 1.8 % (The Man) reverb relative to the baseline; a constrained search on a test vocal also chose no reverb.', label: 'M' },
    ]),
    recommendedInput: 'Rhythmic, close-mic melodic rap.',
    mixNotes: 'If the beat is bright, keep the air low; if your mic is dull, raise High by 1–2 dB.',
    limitations: WESTWOOD_LIMITS,
    suggestedScale: 'Your beat\'s key.',
  }, {
    'autotune.on': true, 'autotune.retune': 14, 'autotune.humanize': 60, 'autotune.transition': 0,
    'eq.hpf': 140, 'eq.lowGain': -2, 'eq.lowFreq': 250, 'eq.midGain': 1, 'eq.midFreq': 1400, 'eq.midQ': 1.0,
    'eq.highGain': 2.5, 'eq.highFreq': 10000,
    'deess.amount': 25, 'deess.freq': 6500,
    'comp.threshold': -24, 'comp.ratio': 3.5, 'comp.attack': 8, 'comp.release': 110, 'comp.makeup': 3,
    'sat.on': true, 'sat.drive': 14, 'sat.mix': 35, 'sat.character': 'tape',
    'double.on': true, 'double.mix': 30, 'double.detune': 8, 'double.delay': 20, 'double.width': 100,
    'reverb.on': false, 'reverb.mix': 0, 'reverb.decay': 1.2, 'reverb.predelay': 20, 'reverb.tone': 8000,
    'global.width': 120,
  }, {
    natural: { 'autotune.retune': 24, 'autotune.humanize': 70, 'comp.ratio': 2.5, 'comp.threshold': -21, 'double.mix': 18, 'global.width': 110, 'sat.drive': 8 },
    aggressive: { 'autotune.retune': 6, 'autotune.humanize': 35, 'comp.ratio': 5, 'comp.threshold': -28, 'comp.release': 80, 'sat.drive': 22, 'double.mix': 38 },
  });

  add({
    id: 'westwood-polished-melody', name: 'Westwood Polished Melody', category: 'Westwood', version: 1,
    artist: WESTWOOD_ARTIST,
    identity: 'The tight, glossy melodic reading of "Ur All Mine" and "Separation": the hardest tuning of the set, bright and wide.',
    useCase: 'Sung hooks and melodic verses that should sound polished and fully in tune.',
    description: 'Auto-Tune 5 ms, 40 % humanize, 10 ms transitions; HPF 140 Hz, flat body, -0.5 dB at 1.4 kHz, +5 dB air; 4:1 compression; light tape; 35 % doubler with 125 % width; very little reverb.',
    references: WESTWOOD_COMMON_REFS.concat([
      { text: 'Tightest tuning of the set: 91 % (Ur All Mine) and 87 % (Separation) of frames within ±15 cents, median 3.3 / 3.9 cents off-grid, in-note steadiness 5.3 / 6.6 cents.', label: 'M' },
      { text: 'Auto-Tune fit: Ur All Mine retune 4 ms / humanize 70 % / transition 10 ms; Separation 6 ms / 20 % / 10 ms (simulated stats match within 0.03 and 0.5 cents).', label: 'M' },
      { text: 'Brighter than the dark pair: centroid 1553 / 1480 Hz; match vs baseline proposed +8.5 / +7.8 dB at 10 kHz (median over 7 baseline vocals).', label: 'M' },
      { text: '"Separation" features onlywoke; which voice(s) the 30-second preview contains is not known.', label: 'D' },
    ]),
    recommendedInput: 'Sung, sustained melodic vocal with a clean top end; set Key/Scale to the beat before tuning.',
    mixNotes: 'Natural keeps a little drift; Aggressive is a near-instant, hard-tuned reading.',
    limitations: WESTWOOD_LIMITS,
    suggestedScale: 'Your beat\'s key.',
  }, {
    'autotune.on': true, 'autotune.retune': 5, 'autotune.humanize': 40, 'autotune.transition': 10,
    'eq.hpf': 140, 'eq.lowGain': 0, 'eq.lowFreq': 250, 'eq.midGain': -0.5, 'eq.midFreq': 1400, 'eq.midQ': 1.0,
    'eq.highGain': 5, 'eq.highFreq': 10000,
    'deess.amount': 30, 'deess.freq': 7000,
    'comp.threshold': -24, 'comp.ratio': 4, 'comp.attack': 8, 'comp.release': 120, 'comp.makeup': 3,
    'sat.on': true, 'sat.drive': 10, 'sat.mix': 30, 'sat.character': 'tape',
    'double.on': true, 'double.mix': 35, 'double.detune': 7, 'double.delay': 18, 'double.width': 100,
    'reverb.on': true, 'reverb.mix': 4, 'reverb.decay': 1.4, 'reverb.predelay': 25, 'reverb.tone': 9500,
    'global.width': 125,
  }, {
    natural: { 'autotune.retune': 14, 'autotune.humanize': 55, 'eq.highGain': 3.5, 'comp.ratio': 3, 'comp.threshold': -21, 'double.mix': 22, 'global.width': 112 },
    aggressive: { 'autotune.retune': 2, 'autotune.humanize': 15, 'autotune.transition': 5, 'eq.highGain': 6, 'deess.amount': 38, 'comp.ratio': 5, 'comp.threshold': -28, 'double.mix': 45, 'global.width': 130 },
  });

  add({
    id: 'westwood-wide-ambient', name: 'Westwood Wide Ambient', category: 'Westwood', version: 1,
    artist: WESTWOOD_ARTIST,
    identity: 'The spacious reading of "Right Now" and "Something 2 Prove": widest image, longest ambience, scooped mids, most air.',
    useCase: 'Big melodic hooks and atmospheric verses.',
    description: 'Auto-Tune 11 ms, 15 % humanize; HPF 140 Hz, -2 dB below 250 Hz, -3 dB at 1.4 kHz, +5 dB air; 4.5:1 compression; more tape drive; 40 % doubler with 130 % width; 2.7 s reverb at 14 %.',
    references: WESTWOOD_COMMON_REFS.concat([
      { text: 'Right Now has the widest vocal image of the set (side/mid -5.4 dB, L/R correlation 0.56; set median -10.3 dB) and the brightest tone (centroid 1779 Hz).', label: 'M' },
      { text: 'Longest ambience: decay estimates 2.5 s (Right Now) and 2.0 s (Something 2 Prove), set median 1.7 s; match vs baseline proposed reverb 18 % / 3.0 s and 7 % / 2.4 s — the only two songs with clear extra reverb.', label: 'M' },
      { text: 'Match vs baseline proposed -3.9 dB (Right Now) and -1.8 dB (Something 2 Prove) at 1.4 kHz, and the strongest compression (3.8 / 3.4:1).', label: 'M' },
      { text: 'Right Now has the highest noise/grit proxy of the set (spectral flatness 0.14 vs set median 0.05) — breath, distortion or reverb noise; the analysis cannot separate these.', label: 'M' },
      { text: 'Auto-Tune fit: Right Now retune 12 ms / humanize 30 %; Something 2 Prove 10 ms / 0 %.', label: 'M' },
      { text: 'The doubler cannot reach the full width measured on Right Now (it tops out around -10 dB side/mid on the test vocal).', label: 'I' },
    ]),
    recommendedInput: 'Melodic hook or verse with space around it in the beat.',
    mixNotes: 'Set the tempo if you add delay. Lower Reverb Mix on dense beats.',
    limitations: WESTWOOD_LIMITS,
    suggestedScale: 'Your beat\'s key.',
  }, {
    'autotune.on': true, 'autotune.retune': 11, 'autotune.humanize': 15, 'autotune.transition': 5,
    'eq.hpf': 140, 'eq.lowGain': -2, 'eq.lowFreq': 250, 'eq.midGain': -3, 'eq.midFreq': 1400, 'eq.midQ': 1.0,
    'eq.highGain': 5, 'eq.highFreq': 10000,
    'deess.amount': 30, 'deess.freq': 7000,
    'comp.threshold': -25, 'comp.ratio': 4.5, 'comp.attack': 6, 'comp.release': 120, 'comp.makeup': 3.5,
    'sat.on': true, 'sat.drive': 18, 'sat.mix': 40, 'sat.character': 'tape',
    'double.on': true, 'double.mix': 40, 'double.detune': 9, 'double.delay': 22, 'double.width': 100,
    'reverb.on': true, 'reverb.mix': 14, 'reverb.decay': 2.7, 'reverb.predelay': 30, 'reverb.tone': 9000,
    'global.width': 130,
  }, {
    natural: { 'autotune.retune': 20, 'autotune.humanize': 35, 'eq.midGain': -1.5, 'comp.ratio': 3.5, 'comp.threshold': -22, 'double.mix': 28, 'reverb.mix': 10, 'reverb.decay': 2.2, 'global.width': 118, 'sat.drive': 12 },
    aggressive: { 'autotune.retune': 4, 'autotune.humanize': 5, 'eq.highGain': 6, 'deess.amount': 38, 'comp.ratio': 5.5, 'comp.threshold': -28, 'double.mix': 50, 'reverb.mix': 18, 'reverb.decay': 3.0, 'sat.drive': 25 },
  });

  add({
    id: 'westwood-emotional', name: 'Westwood Emotional', category: 'Westwood', version: 1,
    artist: WESTWOOD_ARTIST,
    identity: 'The dynamic reading of "Crying Alive": light compression that keeps the performance\'s swings, warm body, natural-sounding tuning.',
    useCase: 'Emotional melodic vocals with quiet and loud passages.',
    description: 'Auto-Tune 12 ms, 70 % humanize; HPF 130 Hz, +2.5 dB body at 250 Hz, -1.5 dB at 1.4 kHz, +5 dB air; firmer de-essing; gentle 2:1 compression; tape; 35 % doubler; short reverb.',
    references: WESTWOOD_COMMON_REFS.concat([
      { text: 'Crying Alive has by far the widest level spread of the set: 28.1 dB (others 10.8–13.4 dB) and the widest pitch range (5th–95th percentile 100–498 Hz).', label: 'M' },
      { text: 'Match vs baseline chose the lightest compression of the set on all 7 baseline vocals (1.5:1, threshold -14 dB) and +3.3 dB below 250 Hz.', label: 'M' },
      { text: 'Only song where Match proposed real de-essing (10.7 % median) and a -1.6 dB dip at 1.4 kHz.', label: 'M' },
      { text: 'Auto-Tune fit: retune 12 ms, humanize 70 % (74 % of frames within ±15 cents, in-note steadiness 5.8 cents).', label: 'M' },
      { text: 'Vocal sits further back than most of the set: -4.65 LU relative to the separated instrumental.', label: 'M' },
    ]),
    recommendedInput: 'Expressive sung vocal with real dynamics; do not pre-compress it.',
    mixNotes: 'Ride the fader for loud sections, or use Aggressive for more control.',
    limitations: WESTWOOD_LIMITS,
    suggestedScale: 'Your beat\'s key.',
  }, {
    'autotune.on': true, 'autotune.retune': 12, 'autotune.humanize': 70, 'autotune.transition': 0,
    'eq.hpf': 130, 'eq.lowGain': 2.5, 'eq.lowFreq': 250, 'eq.midGain': -1.5, 'eq.midFreq': 1400, 'eq.midQ': 1.0,
    'eq.highGain': 5, 'eq.highFreq': 10000,
    'deess.amount': 40, 'deess.freq': 6500,
    'comp.threshold': -18, 'comp.ratio': 2, 'comp.attack': 15, 'comp.release': 160, 'comp.makeup': 2,
    'sat.on': true, 'sat.drive': 12, 'sat.mix': 35, 'sat.character': 'tape',
    'double.on': true, 'double.mix': 35, 'double.detune': 8, 'double.delay': 20, 'double.width': 100,
    'reverb.on': true, 'reverb.mix': 6, 'reverb.decay': 1.6, 'reverb.predelay': 25, 'reverb.tone': 8500,
    'global.width': 125,
  }, {
    natural: { 'autotune.retune': 24, 'autotune.humanize': 80, 'comp.ratio': 1.5, 'comp.threshold': -16, 'double.mix': 22, 'global.width': 112 },
    aggressive: { 'autotune.retune': 5, 'autotune.humanize': 45, 'comp.ratio': 3, 'comp.threshold': -22, 'double.mix': 45, 'reverb.mix': 10, 'sat.drive': 18 },
  });

  add({
    id: 'westwood-punch', name: 'Westwood Punch', category: 'Westwood', version: 1,
    artist: WESTWOOD_ARTIST,
    identity: 'The focused reading of "JUST TOUCHED DOWN": narrow and centred, lean low end, firm fast compression, dry.',
    useCase: 'Energetic, up-front melodic rap that has to hit through a loud beat.',
    description: 'Auto-Tune 12 ms, 60 % humanize; HPF 150 Hz, -4 dB below 250 Hz, +4 dB air; fast 3.5:1 compression; tape; only a 10 % narrow double at 100 % width; minimal reverb.',
    references: WESTWOOD_COMMON_REFS.concat([
      { text: 'JUST TOUCHED DOWN is the narrowest vocal of the set: side/mid -14.5 dB (set median -10.3), L/R correlation 0.93; width fit = 10 % doubler at normal width.', label: 'M' },
      { text: 'Match vs baseline proposed the strongest low cut of the set (-9 dB shelf at 250 Hz on 4 of 7 baseline vocals) and 3.3:1 compression.', label: 'M' },
      { text: 'Highest sibilance peaks of the set (95th percentile +6.8 dB) with a quiet vocal-to-beat balance (-5.6 LU).', label: 'M' },
      { text: 'Most reliable key estimate of the set (B minor, 71 % confidence) — but with the ~48-cent grid offset the semitone name is ambiguous.', label: 'M' },
      { text: 'Released as a single in July 2024 (Apple Music), earlier than the Glamour/Luxury songs.', label: 'D' },
    ]),
    recommendedInput: 'Loud, energetic delivery; keep the mic close.',
    mixNotes: 'Pair with the Core preset on ad-libs for contrast.',
    limitations: WESTWOOD_LIMITS,
    suggestedScale: 'Your beat\'s key.',
  }, {
    'autotune.on': true, 'autotune.retune': 12, 'autotune.humanize': 60, 'autotune.transition': 0,
    'eq.hpf': 150, 'eq.lowGain': -4, 'eq.lowFreq': 250, 'eq.midGain': 0, 'eq.midFreq': 1400, 'eq.midQ': 1.0,
    'eq.highGain': 4, 'eq.highFreq': 10000,
    'deess.amount': 35, 'deess.freq': 7000,
    'comp.threshold': -26, 'comp.ratio': 3.5, 'comp.attack': 5, 'comp.release': 100, 'comp.makeup': 3.5,
    'sat.on': true, 'sat.drive': 14, 'sat.mix': 35, 'sat.character': 'tape',
    'double.on': true, 'double.mix': 10, 'double.detune': 6, 'double.delay': 16, 'double.width': 60,
    'reverb.on': true, 'reverb.mix': 3, 'reverb.decay': 1.2, 'reverb.predelay': 20, 'reverb.tone': 8000,
    'global.width': 100,
  }, {
    natural: { 'autotune.retune': 22, 'autotune.humanize': 70, 'comp.ratio': 2.5, 'comp.threshold': -22, 'comp.attack': 10, 'sat.drive': 8 },
    aggressive: { 'autotune.retune': 5, 'autotune.humanize': 35, 'comp.ratio': 5, 'comp.threshold': -29, 'comp.attack': 3, 'sat.drive': 22, 'eq.lowGain': -5 },
  });

  /**
   * Output trim (dB) per preset and variant — CALIBRATED, not hand-guessed.
   * Generated by rendering two test vocals, normalised to -20 LUFS, through the JS chain:
   * trim = loudness lost by the chain, but limited so peaks stay <= -1 dBFS (whichever is lower),
   * rounded to 0.5 dB. Re-run tests/calibrate-output.js after changing any preset.
   */
  const OUTPUT_TRIM = {
    'default-match': { natural: 2.5, medium: 3.5, aggressive: 5 },
    'bright-pop': { natural: 2.5, medium: 4, aggressive: 6.5 },
    'warm-ballad': { natural: 2, medium: 2.5, aggressive: 5 },
    'rap-hiphop': { natural: 2.5, medium: 5, aggressive: 8.5 },
    'broadcast-polish': { natural: 2.5, medium: 3.5, aggressive: 5.5 },
    'lofi-texture': { natural: 6, medium: 6.5, aggressive: 7.5 },
    'slayr-rage': { natural: 4.5, medium: 5, aggressive: 7.5 },
    'prettifun-plugg': { natural: 4, medium: 4, aggressive: 4 },
    'westwood-emo': { natural: 2.5, medium: 5, aggressive: 7.5 },
    'westwood-rhythmic-dark': { natural: 1.5, medium: 4, aggressive: 7.5 },
    'westwood-polished-melody': { natural: 2, medium: 4.5, aggressive: 7.5 },
    'westwood-wide-ambient': { natural: 3, medium: 5.5, aggressive: 7.5 },
    'westwood-emotional': { natural: -0.5, medium: 0.5, aggressive: 3.5 },
    'westwood-punch': { natural: 1.5, medium: 5.5, aggressive: 8.5 },
    'chipmunk-lead': { natural: 4.5, medium: 4.5, aggressive: 4.5 },
    'drill-rage': { natural: 5, medium: 5, aggressive: 8 },
    'plugg-bells': { natural: 4, medium: 3.5, aggressive: 3.5 },
    'gritty-808-rage': { natural: 6.5, medium: 5, aggressive: 7.5 },
    'opium-dark': { natural: 5.5, medium: 6, aggressive: 8.5 },
    'plugg-ambient': { natural: 3, medium: 3.5, aggressive: 3 },
    'hyperpop-bright': { natural: 5, medium: 5, aggressive: 5 },
    'jersey-club-cut': { natural: 4, medium: 5, aggressive: 8.5 },
    'phonk-grit': { natural: 8, medium: 9, aggressive: 9.5 },
    'reggaeton-auto': { natural: 4, medium: 4, aggressive: 6.5 },
    'drill-dark': { natural: 2, medium: 4.5, aggressive: 7.5 },
    'trap-sing': { natural: 4, medium: 4, aggressive: 6.5 }
  };

  /* ---------------- API ---------------- */
  const VARIANTS = ['natural', 'medium', 'aggressive'];
  const BY_ID = Object.create(null);
  LIST.forEach((p) => { BY_ID[p.id] = p; });

  /** Get a preset (deep copy). id may be "preset-id" or "preset-id:variant". */
  function get(id, variant) {
    let v = variant;
    let base = id;
    if (typeof id === 'string' && id.includes(':') && !id.startsWith('user:') && !id.startsWith('legacy:')) {
      [base, v] = id.split(':');
    }
    const p = BY_ID[base];
    if (!p) return null;
    const out = JSON.parse(JSON.stringify(p));
    const vv = v || 'medium';
    if (OUTPUT_TRIM[base]) out.params['global.output'] = OUTPUT_TRIM[base][vv] !== undefined ? OUTPUT_TRIM[base][vv] : 0;
    if (v && v !== 'medium') {
      const ov = p.variants[v];
      if (!ov) return null;
      Object.assign(out.params, ov);
      out.id = base + ':' + v;
      out.name = p.name + ' (' + v[0].toUpperCase() + v.slice(1) + ')';
      out.variant = v;
    } else out.variant = 'medium';
    return out;
  }
  const getByName = (name) => {
    const n = String(name).toLowerCase();
    const p = LIST.find((x) => x.name.toLowerCase() === n) || LIST.find((x) => (x.aliases || []).some((a) => a.toLowerCase() === n));
    return p ? get(p.id) : null;
  };
  const list = (category) => LIST.filter((p) => !category || p.category === category).map((p) => get(p.id));
  const categories = () => Array.from(new Set(LIST.map((p) => p.category)));
  /** Search name, category, identity, use case, description and artist. */
  function search(q) {
    const s = String(q || '').toLowerCase().trim();
    if (!s) return list();
    return LIST.filter((p) => [p.name, p.category, p.identity, p.useCase, p.description, p.artist || ''].join(' ').toLowerCase().includes(s)).map((p) => get(p.id));
  }
  /** Human-readable processing chain for docs / UI tooltips. */
  function chain(p) {
    const x = p.params, out = [];
    if (x['autotune.on']) out.push('Auto-Tune (retune ' + x['autotune.retune'] + ' ms, humanize ' + x['autotune.humanize'] + ' %, amount ' + x['autotune.amount'] + ' %)');
    if (x['shifter.on']) {
      const bits = x['shifter.bitMode'] ? ', 8-bit ' + x['shifter.bitDepth'] + '-bit / ' + x['shifter.srReduce'] + 'x ' + x['shifter.character'] + ' ' + x['shifter.bitMix'] + ' %' : '';
      out.push('Pitch/Formant (' + (x['shifter.pitch'] >= 0 ? '+' : '') + x['shifter.pitch'] + ' st, formant ' + (x['shifter.formant'] >= 0 ? '+' : '') + x['shifter.formant'] + ' st' + bits + ')');
    }
    if (x['eq.on']) out.push('EQ (HPF ' + x['eq.hpf'] + ' Hz' + (x['eq.lpf'] < 20000 ? ', LPF ' + x['eq.lpf'] + ' Hz' : '') + ', low ' + x['eq.lowGain'] + ' dB @ ' + x['eq.lowFreq'] + ' Hz, mid ' + x['eq.midGain'] + ' dB @ ' + x['eq.midFreq'] + ' Hz, high ' + x['eq.highGain'] + ' dB @ ' + x['eq.highFreq'] + ' Hz)');
    if (x['deess.on'] && x['deess.amount'] > 0) out.push('De-esser (' + x['deess.freq'] + ' Hz, ' + x['deess.amount'] + ' %)');
    if (x['comp.on']) out.push('Compressor (' + x['comp.threshold'] + ' dB, ' + x['comp.ratio'] + ':1, ' + x['comp.attack'] + '/' + x['comp.release'] + ' ms, +' + x['comp.makeup'] + ' dB)');
    if (x['sat.on'] && x['sat.drive'] > 0) out.push('Saturation (' + x['sat.character'] + ', drive ' + x['sat.drive'] + ' %, mix ' + x['sat.mix'] + ' %)');
    if (x['double.on']) out.push('Doubler (' + x['double.mix'] + ' %, ±' + x['double.detune'] + ' ct)');
    if (x['chorus.on']) out.push('Chorus (' + x['chorus.mix'] + ' %)');
    if (x['delay.on']) out.push('Delay (' + x['delay.division'] + ', ' + x['delay.mix'] + ' %, fb ' + x['delay.feedback'] + ' %)');
    if (x['reverb.on']) out.push('Reverb (' + x['reverb.decay'] + ' s, ' + x['reverb.mix'] + ' %, pre ' + x['reverb.predelay'] + ' ms)');
    out.push('Output ' + x['global.output'] + ' dB');
    return out;
  }

  VM.presets = { DB_VERSION, OUTPUT_TRIM, NEUTRAL, VARIANTS, get, getByName, list, categories, search, chain, ids: () => LIST.map((p) => p.id) };
  if (typeof module !== 'undefined' && module.exports) module.exports = VM.presets;
})(typeof window !== 'undefined' ? window : globalThis);
