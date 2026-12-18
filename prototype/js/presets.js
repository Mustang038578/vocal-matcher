/* ============================================================
   VOCAL MATCHER v2 — Preset database
   ------------------------------------------------------------
   21 presets (6 Factory + 15 Underground), each a COMPLETE
   configuration of every preset parameter (see params.js).
   Each base preset is the "Medium" variant; "Natural" and
   "Aggressive" variants are stored as overrides.

   Research basis: docs/RESEARCH-NOTES.md. Artist presets are
   "inspired by described traits" — NOT the artists' real
   chains (which are not published). No audio was listened to.
   Labels: D = documented in a cited source, W = widely
   described, I = inference (engineering interpretation).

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
    id: 'westwood-emo', name: 'Westwood Emo', category: 'Underground', version: 2,
    artist: 'IDENTIFICATION UNCERTAIN — generic emo-rap preset (see notes)',
    identification: 'uncertain',
    identity: 'Sung, emotional melodic rap: clearly tuned but keeping the cracks, lush ambience.',
    useCase: 'Melodic emo-rap / sung trap hooks.',
    description: 'Generic emo-rap reading (artist not confirmed): retune 15 ms, medium humanize; warm-but-present EQ; 3:1 compression; light tape; lush 2.2 s hall and 1/4 delay; light doubles.',
    references: [
      { text: 'Artist behind the supplied Genius link could not be confirmed; sources found do not describe the likely candidate as emo.', label: 'D' },
      { text: 'Emo rap: trap beats with vocals that are "usually sung" (Wikipedia: Emo rap).', label: 'D' },
      { text: 'Processing values are generic emo-rap interpretation, not artist-specific.', label: 'I' },
    ],
    recommendedInput: 'Sung melodic vocal; set Key/Scale to the beat.',
    mixNotes: 'For a cleaner, brighter (hyperpop-leaning) reading, use the Natural variant and raise High.',
    limitations: 'Not tied to a confirmed artist. Name kept for compatibility with the original preset list.',
    suggestedScale: 'Song key — not documented.',
  }, {
    'autotune.on': true, 'autotune.retune': 15, 'autotune.humanize': 40, 'autotune.transition': 40,
    'eq.hpf': 85, 'eq.lowGain': 1, 'eq.lowFreq': 200, 'eq.midGain': 2, 'eq.midFreq': 3500, 'eq.midQ': 0.8,
    'eq.highGain': 2, 'eq.highFreq': 12000,
    'deess.amount': 35,
    'comp.threshold': -24, 'comp.ratio': 3, 'comp.attack': 10, 'comp.release': 150, 'comp.makeup': 2.5,
    'sat.on': true, 'sat.drive': 12, 'sat.mix': 35, 'sat.character': 'tape',
    'double.on': true, 'double.mix': 18, 'double.detune': 8, 'double.delay': 20, 'double.width': 80,
    'delay.on': true, 'delay.mix': 10, 'delay.division': '1/4', 'delay.feedback': 30, 'delay.tone': 4500,
    'reverb.on': true, 'reverb.mix': 22, 'reverb.decay': 2.2, 'reverb.predelay': 30, 'reverb.tone': 6500,
  }, {
    natural: { 'autotune.retune': 25, 'autotune.humanize': 55, 'double.on': false, 'reverb.mix': 16, 'eq.highGain': 2.5, 'reverb.tone': 8500 },
    aggressive: { 'autotune.retune': 6, 'autotune.humanize': 20, 'double.mix': 28, 'reverb.mix': 28, 'sat.drive': 22, 'comp.ratio': 4, 'comp.threshold': -27 },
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
    'westwood-emo': { natural: 4, medium: 3.5, aggressive: 6.5 },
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
  const getByName = (name) => { const p = LIST.find((x) => x.name.toLowerCase() === String(name).toLowerCase()); return p ? get(p.id) : null; };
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
