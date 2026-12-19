# Vocal Matcher — audit, architecture and roadmap

This file is the running status of the project. It is updated at the end of every phase.
"Real" means real audio processing in the plug-in's C++ engine, covered by automated tests.

## 1. Audit (December 2026, v2.1.0)

### What exists and is real
| Area | Status |
|---|---|
| Plug-in | JUCE 9, VST3 / AU / Standalone on macOS (universal), VST3 / Standalone on Windows x64, VST3 on Linux. CI builds and tests all three; auval and pluginval (strictness 10) pass. |
| Chain | Auto-Tune, Shifter (pitch / formant / glide / wobble / 8-bit), EQ (low cut, low shelf, one bell, high shelf, high cut), De-esser, Compressor, Saturator, Doubler, Chorus, Delay (tempo-synced), Reverb, Width, Output, look-ahead limiter. Every module is real DSP. |
| Pitch engine | YIN detection + pitch-synchronous TD-PSOLA. Per-grain correction, transparent when not shifting, measured accuracy in the README. |
| Match | Analyses a reference and your vocal, renders your vocal through the real chain 4 times, refines EQ / de-ess / comp / reverb / level. Match Quality (0–100) from six measured distances. |
| Presets | 26 presets x 3 variants, notes per preset, user presets (.vmpreset JSON), favourites, prev / next. |
| Session | Undo / redo, A–D slots, locks, copy / paste / reset module, global bypass with constant latency, full state save / restore. |
| Analysis | LUFS (BS.1770 gating), RMS, peak, crest, dynamics, spectral centroid, sibilance, 24-band shape, RT60 estimate, f0 range, key estimate. |

### Gaps against the master brief
| Requested | Today |
|---|---|
| AUTO MIX (vocal alone, no reference) | Done (Phase 3), see section 5 |
| Vocal-to-beat matching | Done (Phase 4), see section 6. Beat playback and mixing are Phase 5. |
| Live recording studio, takes, WAV export, built-in mixer, instrumental playback | Missing. Standalone uses JUCE's stock wrapper (device settings and mic only). |
| Noise gate / expander | Done (Phase 2): side-chain high-passed, hysteresis, hold, range 0-40 dB, tested for clicks |
| Detailed EQ for automatic mud / harshness cuts | Done (Phase 2): Low-Mid and Harsh bells added (5 bands + 2 filters) |
| Saturator quality | Done (Phase 2): 4x oversampled. Measured aliasing on a 7 kHz sine at full drive: tape -13 -> -82 dB, hard clip -10 -> -42 dB. Bitcrusher aliasing stays (intentional) |
| Harmony generator, octave layers | Missing (Doubler is a short modulated delay, not a pitch-shifted layer) |
| Cleanup (noise reduction, hum, clicks, plosives, breaths) | Missing |
| Graphical / note-by-note pitch editing, MIDI pitch control | Missing (real-time correction only) |
| Prompt-based preset generator | Missing |
| Arrangement suggestions, mix report | Missing (Match shows six part scores only) |
| True peak, stereo correlation | Missing (sample peak only) |
| Preset search, recently used | Missing (categories, favourites, user presets exist) |
| Prettifun-inspired preset | Missing. Needs the artist confirmed and listenable material (see rule below). |

### Things that are simulated or limited (stated honestly)
- Artist presets reflect described or measured traits, not the artists' chains.
- The key estimate is a pitch-histogram guess; it is only applied when reliable.
- The bundled test vocals are synthetic. Tests on real singers are still needed (see section 4).

## 2. Architecture decisions

1. **The C++ engine is now the reference.** The browser prototype stays as a design / research tool.
   `prototype/js/params.js` remains the single parameter table (generated into C++), but new or
   upgraded DSP lives only in C++. The parity test keeps checking the unchanged modules against the
   prototype by running the engine in a prototype-compatible mode.
2. **One engine, three hosts.** `Source/dsp` and `Source/core` stay plain C++17 (no JUCE) so the
   plug-in, the standalone studio and the offline tests run identical code.
3. **Plug-in vs standalone.** Inside a DAW the plug-in only processes the audio the host gives it.
   Recording, takes, instrumental playback and the mixer are standalone-only features (the plug-in
   never opens audio devices itself).
4. **Automatic features are parameter generators.** Auto Mix, beat matching and the prompt
   generator only produce normal parameter values (undoable, editable, lockable, blendable with
   Intensity). Nothing is hidden processing.

## 3. Phases and status

| Phase | Content | Status |
|---|---|---|
| 1 Foundation | Audit, prototype-compatible test mode, parameter additions, preset search / recent | done except preset search / recently used |
| 2 Processing | Oversampled saturator, two extra EQ bells (low-mid, harsh), noise gate / expander | done (tests: `VocalMatcherTests --modules`) |
| 3 Auto Mix | Measured analysis -> full editable chain, style / character / effects controls, explanations, intensity, closed-loop gain staging | done (tests: `VocalMatcherTests --automix`, app self-test) |
| 4 Beat matching | Instrumental import, tempo / key, masking analysis, vocal-to-beat balance, recommendations | done (tests: `VocalMatcherTests --beat`, `--automix`, app self-test). Beat playback is Phase 5 |
| 5 Recording studio | Standalone: device / input selection, monitoring (dry / processed, low latency), record / takes / WAV export, instrumental playback, mixer | planned |
| 6 AI production | Prompt -> chain, cleanup (gate / de-noise / plosive / breath), doubles / octave / harmony layers, suggestions | planned |
| 7 Finishing | Mix report (true peak, correlation), automation review, performance, full QA, docs | planned |

## 4. Rules kept throughout
- No control without real processing behind it.
- Automatic decisions come from measurements with documented rules; nothing random.
- Original recordings are never overwritten.
- Artist presets: no invented traits; if an artist is ambiguous or material cannot be accessed, ask.
- No claim of commercial readiness without tests on real recordings from several singers.

## 5. Auto Mix (Phase 3) — what it does and how it is checked

**Measurements** (`measureVocal`, `Source/core/AutoMix.cpp`), on the first 60 s:
- Frames of 85 ms. Sung frames vs pauses are split at a level between the pause floor and the singing.
- Noise floor = median level of the pauses; sung level = median level of the sung frames; LUFS (BS.1770 gating), crest, dynamics, f0 range.
- 1/12-octave long-term spectrum of the sung frames, its 1/3-octave smoothing, and a straight-line trend (dB vs octave, 150 Hz – 8 kHz).
- Boom (90–180 Hz vs trend), mud (largest bump from max(180 Hz, 1.3 × median f0) to 600 Hz), harshness (largest narrow peak 1.8–6.5 kHz above both flanks), presence (3–6 kHz vs trend), air (10–14 kHz vs 1–4 kHz), rumble (< 70 Hz).
- Sibilance = 95th percentile of the 5–10 kHz level per sung frame, relative to the sung level; its frequency = spectral peak of the most sibilant frames.

**Rules** (style table in the same file; common conventions, not artist data): gate only when a noise floor above -72 dBFS is measured at least 15 dB under the singing; low cut from the lowest sung notes; cuts only where a measured bump passes a limit; presence and air toward a style target, limited when hiss is measured; compressor ratio / attack / release from the style and Character; de-esser frequency from the measured sibilance; effects = style default × Effects.

**Closed loop:** up to 4 renders of the dry chain through the real engine. Each pass measures the average compressor gain reduction on the singing, the gate's gain reduction on singing and pauses, sibilance after processing and the bumps at the cut frequencies, and corrects the threshold, de-ess amount, gate threshold and cut depth. Then up to 3 renders of the full chain set the output for -18 LUFS (excess above the +12 dB output range goes to compressor makeup). The final render's true peak (4x interpolation) is reported.

**Tests with a known answer** (synthetic phrased vocals): a +9 dB bump at 350 Hz is found and cut near 350 Hz; a +9 dB resonance at 3.2 kHz is cut at 3.2 kHz; sibilant bursts at 7 kHz raise the de-esser and put it near 7 kHz; a -55 dBFS noise floor turns the gate on, it closes in pauses and stays open on singing; a clean file leaves the gate off. Also: gain reduction within 1.5 dB of target, output within 1 dB of -18 LUFS, true peak below 0 dBTP, deterministic, locks honoured, Intensity 0 % / 50 %, silent input refused, undo / before-after / revert / session save in the plug-in.

**Limits (honest):**
- The rules and targets are conventions chosen for this product, not learned from data. They have only been tested on synthetic vocals here; they need listening tests on real recordings from several singers and microphones before release.
- No input trim stage: a very quiet recording (sung level under about -40 dBFS) may not reach the compression target. Auto Mix says so in its notes.
- Spectral measurements use long-term averages; a vocal with very different sections (whisper + belt) gets one compromise setting.
- No noise reduction, de-click, de-plosive or breath control yet (Phase 6). The gate is not a substitute for noise reduction.
- Without a beat, Auto Mix targets -18 LUFS for the vocal on its own. With a beat, see section 6.

## 6. Beat matching (Phase 4) — what it does and how it is checked

Load the instrumental in the Auto Mix panel (Load Beat or drop the file on the panel). The beat is
analysed once; only the measurements are kept (not the audio). The beat is never processed or played
by Vocal Matcher yet (playback and the mixer are Phase 5).

**Beat analysis** (`analyzeBeat`, `Source/core/Beat.cpp`, first 3 minutes):
- Tempo: onset strength = positive change of level in about 40 log-spaced bands (30 Hz – 8 kHz, 5.8 ms hop), slow trend removed; its autocorrelation is scored at 4 (coarse) and 8 (fine) multiples of each candidate period, 60–200 BPM, with a mild preference around 120 BPM; folded into 70–180 BPM. The half / double tempo is reported as the alternative and can be chosen with the x2 / 1/2 button. Confidence = how far that periodicity stands above the rest of the autocorrelation (z-score, mapped 0–1).
- Key: spectral peaks 65 Hz – 4.2 kHz (FFT 16384) folded into 12 pitch classes (A = 440 Hz assumed), Krumhansl profiles (the same as the vocal key estimate); only used when reliable.
- Loudness (BS.1770 integrated), peak, 1/3-octave long-term spectrum (frames within 30 dB of the loudest), sub (40–100 Hz vs 200–1000 Hz) and air (10–14 kHz vs 1–4 kHz, per-Hz).

**What Auto Mix does with it** (all ordinary parameters, undoable, editable, lockable):
- Loudness target for the vocal = beat LUFS + Vocal vs Beat (-6…+6 dB, 0 = equal integrated loudness), limited to -24…-10 LUFS. This assumes the beat plays at unity gain in the session.
- Masking: renders the vocal at its final level, compares its 1/3-octave spectrum with the beat's in 1.6–5 kHz; if the beat is more than 3 dB above the vocal in a band, the presence bell moves there with +1…+3 dB (not next to a harshness cut; it keeps the style's lift when the band is close to it), and the level is set again.
- Strong beat sub (> 6 dB): vocal low cut raised to 100 Hz (or 0.85 × the lowest sung note if that is lower).
- Bright beat: the vocal's air target is raised toward the beat's air (+1 dB, at most +4 dB over the style; not for Lo-fi).
- Tempo (if confidence ≥ 0.3) → the Tempo parameter (used by the synced delay when the host sends no tempo; in a DAW the host tempo wins) and a tempo-synced reverb pre-delay (1/64 or 1/32 note, whichever is closer to the style value, 10–80 ms). Tempo is switched, not blended, by Intensity.
- Key (if reliable, Key / Scale not locked, current scale major or minor) → Auto-Tune Key / Scale.
- Suggestions for the beat (never applied): an EQ dip where it masks the vocal, and a warning when the beat peaks above -3 dBFS.

**Tests with a known answer** (synthetic beats: kick, snare on 2 / 4, 8th-note hats, chords + bass in A minor or C major):
- Tempo within 1 BPM at 90 / 128 / 140 / 100 / 95 / 120 BPM and 44.1 / 48 / 96 kHz, including drums only, kick + chords only, and a noise bed. At 75 and 174 BPM the test accepts the estimate or its alternative (half / double-time ambiguity): 75 BPM is found directly; 174 BPM comes out as 87 with 174 as the alternative.
- Key A minor / C major found on every case with chords; drums only and noise are marked unreliable.
- Sustained pad and plain noise get tempo confidence 0 (Auto Mix then leaves the tempo alone).
- Beat LUFS follows gain exactly (6.02 dB for 6.02 dB).
- Auto Mix with a beat: vocal within 1 dB of beat LUFS + balance (0, -4, +3 dB); tempo, key and synced pre-delay set; Intensity 0 changes nothing; locked Key / Scale / Tempo untouched; a beat with a loud 3 kHz band moves the presence bell there and gives a beat suggestion; a dark beat gives no boost.
- Plug-in self-test: beat load in the background, x2 / 1/2 swap, session reload of the beat file and tempo choice, Auto Mix to the beat, undo restores tempo and key.

**Limits (honest):**
- Tested on synthetic beats only. Real productions (swing, half-time drums, tempo changes, sparse intros, live drums, out-of-tune samples) need testing; a tempo estimate can be an octave off (use x2 / 1/2) and a key estimate can be the relative major / minor.
- One tempo and one key for the whole file; tempo changes and modulations are not followed.
- Masking uses long-term averages over the whole beat and the whole vocal, not section by section, and only the 1.6–5 kHz presence region.
- "Equal integrated loudness" is a starting point, not a rule; set Vocal vs Beat by ear.
- The beat is not played back; to hear the result, play the beat in your DAW (or wait for the Phase 5 standalone studio).

## 7. Status for a commercial release

**Real and tested:** everything in the chain, Match, Auto Mix, beat analysis and beat-aware Auto Mix, presets, session tools, state, CI builds for macOS / Windows / Linux with pluginval (strictness 10) and auval.

**Simulated / approximate (stated in the UI and docs):** artist presets describe traits, not the artists' chains; the key estimates (vocal and beat); the beat tempo estimate; style targets in Auto Mix are conventions; true peak is a 4x interpolation estimate.

**Not built yet:** standalone recording studio, beat playback and mixer (5), AI production tools — prompt generator, cleanup, harmony / layers, suggestions (6), mix report and finishing work (7), preset search / recently used, graphical pitch editing, low-latency live monitoring mode.

**Before a commercial release:** listening tests and measurements on real vocals (several singers, mics, rooms), code signing and notarisation (macOS) and signing (Windows), installer, host compatibility pass (Logic, Ableton, FL Studio, Pro Tools needs AAX + PACE signing, Reaper, Studio One, Cubase), a user manual, and a crash-reporting / support plan.
