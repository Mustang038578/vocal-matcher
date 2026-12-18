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
| Vocal-to-beat matching | Missing (Match only compares two vocals) |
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
| 4 Beat matching | Instrumental import, tempo / key, masking analysis, vocal-to-beat balance, recommendations | planned |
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
- Auto Mix does not know the instrumental yet; vocal-to-beat balance is Phase 4.

## 6. Status for a commercial release

**Real and tested:** everything in the chain, Match, Auto Mix, presets, session tools, state, CI builds for macOS / Windows / Linux with pluginval (strictness 10) and auval.

**Simulated / approximate (stated in the UI and docs):** artist presets describe traits, not the artists' chains; the key estimate; style targets in Auto Mix are conventions; true peak is a 4x interpolation estimate.

**Not built yet:** beat matching (4), standalone recording studio and mixer (5), AI production tools — prompt generator, cleanup, harmony / layers, suggestions (6), mix report and finishing work (7), preset search / recently used, graphical pitch editing, low-latency live monitoring mode.

**Before a commercial release:** listening tests and measurements on real vocals (several singers, mics, rooms), code signing and notarisation (macOS) and signing (Windows), installer, host compatibility pass (Logic, Ableton, FL Studio, Pro Tools needs AAX + PACE signing, Reaper, Studio One, Cubase), a user manual, and a crash-reporting / support plan.
