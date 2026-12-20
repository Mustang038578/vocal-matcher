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
| Vocal-to-beat matching | Done (Phase 4), see section 6. Beat playback and mixing: Phase 5, section 7. |
| Live recording studio, takes, WAV export, built-in mixer, instrumental playback | Done (Phase 5, standalone app only), see section 7. No low-latency monitoring mode, no punch-in / comping. |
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
| 4 Beat matching | Instrumental import, tempo / key, masking analysis, vocal-to-beat balance, recommendations | done (tests: `VocalMatcherTests --beat`, `--automix`, app self-test) |
| 5 Recording studio | Standalone: device / input selection, monitoring (off / dry / processed), record / takes / WAV export, instrumental playback, mixer | done (tests: `VocalMatcherTests --studio`, app self-test). Low-latency live monitoring mode not built (on hold by request) |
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
analysed once. In a DAW only the measurements are kept (not the audio); in the standalone app the audio
is also kept for playback in the studio (section 7). The beat is never processed.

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
- In a DAW the beat is not played back by the plug-in; play it on a track. The standalone app plays it in the studio (section 7).

## 7. Recording studio (Phase 5) — what it does and how it is checked

Standalone app only (STUDIO tab, next to VOICE / SPACE). In a DAW the tab is hidden and the plug-in only
processes the audio the host gives it; it never opens audio devices.

**What it does:**
- Devices: Audio Settings opens the app's device dialog (input / output device, channels, sample rate, buffer size). The panel shows the devices, rate, buffer and the latency the driver reports.
- Monitoring (what you hear from the microphone): Off (default; for speakers or interfaces with direct monitoring), Dry (unprocessed, only the device buffer latency), Processed (through the whole chain; adds the chain's 30.7 ms). Takes are always recorded dry.
- Record: records the input (channels averaged to mono) from the playhead while the beat plays, as a 24-bit mono WAV `Take N.wav` in a session folder (`Music/Vocal Matcher/Sessions/Session <date time>/`). Writing happens on a background thread with an 8 s buffer; if the disk cannot keep up, the lost sample count is reported. Files are never modified or deleted by the app; removing a take only removes it from the list.
- Latency compensation: a take is placed earlier by the round trip the driver reports (input + output latency) plus a manual Rec offset (-50…+50 ms), so it lines up with the beat it was sung to.
- Takes: list of the session's takes; clicking one makes it the active take and YOUR VOCAL (so Match / Auto Mix work on it).
- Playback: beat + active take, the take through the current Vocal Matcher settings, latency-compensated (the chain is pre-run so playback starts with no gap). Click the timeline to move the playhead; Space plays / stops; Stop returns to where playback started.
- Mixer: Beat / Vocal / Master faders (-60…+12 dB), mute and solo, peak meters, master clip mark.
- Export: renders the active take through the current settings (offline, same engine) and writes `<take> - Mix.wav` (beat + vocal with the mixer levels) and `<take> - Vocal.wav` (processed vocal alone), 24-bit stereo, to the session's `Exports` folder, from 0:00 to the end + 2 s. A warning is shown when the mix peaks above -0.1 dBFS (the export is not limited).
- The beat (up to 10 minutes) and the active take are resampled to the device rate (windowed sinc) when the rate differs; the session (folder, takes, positions, active take, mixer, monitor, offset) is saved with the app state.

**Tests with a known answer** (`VocalMatcherTests --studio`, app self-test):
- Monitor Off = beat only; Dry = mic + beat exactly; Processed = the same output as a separate engine fed the mic.
- Recording is sample-exact and starts at the playhead; the WAV read back equals the input to 24-bit precision.
- With a simulated 513-sample round trip, clicks in the take line up with the beat's clicks exactly, in playback and in the export.
- Playback equals the export render (difference below -200 dB); identical output for blocks of 64, 256 and 1000 samples; seek then play is primed.
- Transport stops at the end and returns to the start; solo, mute and gains measured; no memory allocation on the audio thread in any mode; content swapped while playing does not crash.
- App level: take files, 2 takes and selection, YOUR VOCAL, export files and lengths, silence before the take in the vocal stem, session save / reload, remove keeps the file, new session.

**Limits (honest):**
- Not tested with real audio interfaces yet (CI has no audio device). The latency compensation trusts what the driver reports; some drivers report it wrongly, which is what Rec offset is for. A loopback test (output into input) is the way to calibrate it.
- No low-latency "live" monitoring mode: Processed monitoring has the full 30.7 ms chain latency plus the device buffers.
- One active take plays at a time; no punch-in, loop recording, comping, take editing or fades. Mono recording only.
- The export is not loudness-normalised or limited; set the mixer by ear and watch the clip mark.

## 7b. Preset from a reference alone — what it does and how it is checked

MATCH with only a reference loaded (`Source/core/RefPreset.cpp`). A modelled untreated vocal is synthesised in the reference's measured pitch distribution (f0 deciles) at -20 LUFS and matched to the reference with broad-band settings (1-octave shape smoothing, one Q 0.7 bell, EQ limited to ±6 dB). Then reverb is set from the phrase tails (200 Hz–2 kHz, noise-floor-subtracted level 100–300 ms after phrase ends that fade steadily; decay found by rendering until the slope matches, then mix until the level matches), hard tuning is detected from the share of frames within 12 cents of a semitone (threshold 72 %), output is re-levelled, and everything is blended with Intensity. Notes explain each decision.

**Checked (synthetic only):** the model sings in the requested range at -20 LUFS; natural singing is not flagged as tuned; hard-tuned model voices are detected; processed vs dry reference of the same singer finds the added treble and reverb (reverb amount overestimated: 25 % added reads 49–54 %, decay 1.8 s reads 0.9–1.6 s) and adds no reverb for the dry takes; the singer's dry take through the preset lands near the processed reference's loudness and crest; across 4 other dry voices no reverb is invented and the EQ centres on flat (mean within 1.8 dB); locks, intensity 0 and undo work; app self-test runs it through the processor and editor.

**Limits (honest):** reverb amount and decay are rough; voice timbre and EQ cannot be separated from one recording (a single voice can move the EQ up to the ±6 dB limit); hard-tune detection misses some voices (63 % and 39 % on two of our own hard-tuned test vocals); saturation, doubler, chorus, delay, width and pitch shift are not estimated; levels assume about -20 LUFS input; not yet tried on real commercial vocals.

## 8. Status for a commercial release

**Real and tested:** everything in the chain, Match (also from a reference alone, synthetic tests), Auto Mix, beat analysis and beat-aware Auto Mix, the standalone studio (with synthetic signals), presets, session tools, state, CI builds for macOS / Windows / Linux with pluginval (strictness 10) and auval.

**Simulated / approximate (stated in the UI and docs):** artist presets describe traits, not the artists' chains; the key estimates (vocal and beat); the beat tempo estimate; style targets in Auto Mix are conventions; true peak is a 4x interpolation estimate.

**Not built yet:** AI production tools — prompt generator, cleanup, harmony / layers, suggestions (6), mix report and finishing work (7), preset search / recently used, graphical pitch editing, low-latency live monitoring mode, punch-in / comping.

**Before a commercial release:** listening tests and measurements on real vocals (several singers, mics, rooms), studio tests on real audio interfaces (Core Audio, ASIO / WASAPI) with a loopback latency check, code signing and notarisation (macOS) and signing (Windows), installer, host compatibility pass (Logic, Ableton, FL Studio, Pro Tools needs AAX + PACE signing, Reaper, Studio One, Cubase), a user manual, and a crash-reporting / support plan.
