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
| AUTO MIX (vocal alone, no reference) | Missing |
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
| 1 Foundation | Audit, prototype-compatible test mode, parameter additions, preset search / recent | in progress |
| 2 Processing | Oversampled saturator, two extra EQ bells (low-mid, harsh), noise gate / expander | done (tests: `VocalMatcherTests --modules`) |
| 3 Auto Mix | Measured analysis -> full editable chain, style / character / effects controls, explanations, intensity, closed-loop gain staging | in progress |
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
