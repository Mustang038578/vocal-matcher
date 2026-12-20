# Vocal Matcher 2

A complete vocal chain as a VST3 / AU / Standalone plug-in for macOS (Apple Silicon + Intel) and a VST3 / Standalone plug-in for Windows (x64). Load a vocal you want to sound like, give it your vocal, press **MATCH**, and it sets every unlocked module so your vocal moves toward the reference. Or press **AUTO MIX** to mix your vocal on its own, without a reference. Or start from one of 26 presets (78 variants).

![Vocal Matcher after a match](docs/screenshot.png)

![Auto Mix panel with its explanation list](docs/screenshot-automix.png)

![Studio panel in the standalone app](docs/screenshot-studio.png)

## Features

- **Chain:** Auto-Tune and Shifter, then Noise Gate, EQ, De-ess, Comp, Sat, 8-bit, Doubler, Chorus, Delay, Reverb, Width and Output, then a safety limiter. 85 automatable parameters.
- **EQ:** low cut, low shelf, Low-Mid bell (mud / boxiness), Mid bell, Harsh bell (resonances), high shelf, high cut.
- **Noise gate / expander** (in the Comp drawer): side-chain high-passed at 100 Hz, 4 dB hysteresis, 30 ms hold, 1 ms open, adjustable threshold, range (0–40 dB) and release.
- **Saturator** runs 4x oversampled. Measured on a 7 kHz sine at full drive, aliasing drops from -13 to -82 dB (tape) and from -10 to -42 dB (hard clip).
- **Real-time Auto-Tune:**
  - key and scale, including a 12-note custom scale
  - amount, retune, humanize, note transition, vibrato and vibrato rate
  - formant preserve
  - Correction is computed for each pulse of the voice as it is output, not from a detector reading taken earlier. At 0 ms retune, vibrato and drift are flattened onto the note.
  - Note changes have a small hysteresis, so a voice sitting between two notes doesn't flutter between them.
  - Note starts are re-detected inside the look-ahead, so the first syllable of a phrase is tuned too.
- **Shifter:**
  - Real-time pitch (±12 st) and formant (±12 st) shift (pitch-synchronous TD-PSOLA). Formants stay natural unless you move them.
  - Level stays within about 1 dB over the whole range.
  - With the engine on and nothing shifted, the output is identical to the input.
  - Glide, auto-wobble, and 8-bit mode (bit depth, sample-rate reduction, character, mix).
- **MATCH:**
  - Analyses both vocals: tone, brightness, sibilance, crest factor, dynamics, loudness and key.
  - Proposes settings, renders your vocal through the real chain, measures the result and refines it (4 passes).
  - Shows a **Match Quality** score (0–100) with six part scores.
  - **Intensity** re-blends the last match live, from 0 % (your settings before matching) to 100 %.
- **Preset from a reference alone** (load only a REFERENCE VOCAL and press MATCH):
  - A modelled untreated vocal stands in for yours. It is synthesised (source-filter model, textbook vowel formants), sings the reference's own pitch range and sits at -20 LUFS. Match then moves that model toward the reference.
  - EQ: compared in broad 1-octave bands, one broad bell, limited to ±6 dB. From one recording the singer's natural tone and the applied EQ cannot be separated, so this EQ is "the reference minus an average voice". Over several synthetic voices it centres on flat, but a single voice can pull it up to the limit.
  - Reverb: measured in the 200 Hz–2 kHz band from what is left 100–300 ms after phrases end (noise floor subtracted; only ends that fade steadily count, so a quieter last note or a consonant after silence is not mistaken for reverb). Decay and mix are found by rendering the model until its tail falls as fast and sits as high. The amount is rough (see the test numbers below); reverb hidden under continuous singing cannot be measured.
  - Hard Auto-Tune: detected when at least 72 % of sung frames sit within 12 cents of a semitone, then Auto-Tune is set to 100 %, 0 ms. It can miss: two of our own hard-tuned synthetic test vocals scored 63 % and 39 %. Light correction cannot be told from accurate singing.
  - Also set: compressor, de-esser, output level (for a -20 LUFS input), key / scale. Not estimated: saturation, doubler, chorus, delay, width and pitch shift (left as they were).
  - A dialog lists each decision with its measurement and offers Save As. It is one undo step, blends with Intensity, and respects locks. Load your vocal later and press MATCH for a real match to your voice.
  - Tested on synthetic voices only (`VocalMatcherTests --refpreset`), same results on every platform. A known chain (+6 dB shelf at 9 kHz, compression, 25 % / 1.8 s reverb, +3 dB) on two different singers: treble found (10k-vs-1k tilt +5.7 / +5.5 dB more than for the dry take), reverb found (49 % / 1.6 s and 54 % / 0.9 s: present, but the amount is overestimated and the decay can be off), no reverb for either dry take or for 4 other dry voices; a dry take through the preset lands within 0.4 dB LUFS of the processed reference. Not yet checked on real commercial vocals.
- **AUTO MIX** (needs only your vocal):
  - Measures the recording: noise floor, sung level, loudness, lowest notes, a 1/12-octave spectrum of the sung parts, mud / boom / harshness / presence / air against the vocal's own spectral trend, narrow resonances, sibilance level and frequency, dynamics.
  - Sets gate, low cut, EQ cuts and boosts, de-esser, compressor, saturation, effects and output level from those measurements with documented rules (`Source/core/AutoMix.cpp`).
  - Renders the vocal through the real chain and corrects compression, de-essing, gate and EQ cuts until the measured targets are met, then sets the output for -18 LUFS and reports the true peak.
  - Options (arrow on the button): style (Natural, Pop, R&B, Hip-Hop, Trap / Rage, Lo-fi), Character (Natural ↔ Aggressive), Effects (Dry ↔ Wet). Show Before / Show After, Undo Auto Mix.
  - Lists every decision with the measurement behind it. Every change is a normal setting: edit, lock, undo, or blend with Intensity. Pitch modules are not touched.
  - Style values are common mixing conventions, not any artist's chain.
- **Mix to a beat** (Auto Mix panel → Load Beat, or drop the instrumental on the panel):
  - Estimates the beat's tempo (with the half / double-time alternative, switchable), key, loudness, spectrum, sub and air.
  - Auto Mix then sets your vocal's loudness relative to the beat (**Vocal vs Beat**, -6…+6 dB), moves the presence bell to where the beat covers the vocal most, raises the low cut for heavy 808s, matches air to the beat, sets Tempo (delay sync, reverb pre-delay) and Key / Scale from it.
  - Suggestions for the beat (EQ dip, headroom) are listed but never applied. In a DAW the plug-in does not play the beat; the standalone app plays it in the Studio.
- **Studio** (standalone app only; STUDIO tab):
  - Audio Settings for input / output devices, rate and buffer; the panel shows the device and the latency it reports.
  - Monitoring: Off, Dry, or Processed (through the chain, +30.7 ms). Takes are always recorded dry.
  - Record over the beat from the playhead: each take is a new 24-bit mono WAV in `Music/Vocal Matcher/Sessions/Session <date time>/`. Recordings are never changed or deleted by the app.
  - Takes are placed using the driver's reported round-trip latency plus a Rec offset (-50…+50 ms) you can adjust.
  - Takes list (the selected take becomes YOUR VOCAL for Match / Auto Mix), timeline with the beat and the take, click to move the playhead, Space to play / stop.
  - Mixer: Beat / Vocal / Master faders, mute, solo, meters.
  - Export Mix + Vocal: two 24-bit WAV files (beat + processed vocal, and the processed vocal alone) in the session's `Exports` folder.
  - Not built: low-latency live monitoring, punch-in, comping, take editing. Tested with synthetic signals, not yet with real audio interfaces (see `docs/ROADMAP.md`, section 7).
- **Your vocal** can come from a file, by drag-and-drop, or from **Learn**, which records it from playback through the plug-in.
- **Presets:**
  - 26 factory presets in three variants each (Natural / Medium / Aggressive): Factory, Underground and Westwood.
  - Each preset has notes (open with the ⓘ button) covering sound, use, input, mix notes, limitations and labelled references.
  - Presets never change the song's key or scale.
- **User presets** are `.vmpreset` JSON files, the same format as the browser prototype. You can save, save as, delete, import, export, mark favourites and step through them with previous / next.
- **Session tools:**
  - Undo/redo: every knob drag, preset load and match is one step.
  - **A/B/C/D** slots.
  - Module **locks**, which protect a module from presets and Match but not from your own edits.
  - Per-module copy / paste / reset.
  - Global bypass with the same latency.
- **Editor:**
  - Resizable 75–200 % with a fixed aspect ratio.
  - VOICE / SPACE pages, with a detail drawer for every module.
  - Live gain-reduction, pitch and output meters.
  - Tooltips everywhere.
  - Knobs: Shift-drag for fine control, double-click to reset, right-click to type a value or lock a parameter.
- Everything, including the analysis, last match, slots, locks and window size, is saved with your DAW project.

**Latency:** 30.7 ms, reported to the host so it is compensated. That is 25 ms of pitch look-ahead, 5 ms of limiter look-ahead and 32 samples for the saturator's 4x oversampling filter (1472 samples at 48 kHz). It stays constant, including when bypassed.

## Measured results

All numbers come from this repository's test tools. The same tests run on every CI build.

| Test | Result |
|---|---|
| Parity with the browser prototype (78 preset renders + 9 module cases) | worst difference −70.5 dB relative to peak |
| Auto-Tune, synthetic voice, 44.1 / 48 / 96 kHz | +40 ct input lands on the note within 0.5 ct; scale-aware; 50 % amount ≈ half correction; 60 ms retune audibly slower than 0 ms |
| Auto-Tune, vibrato (±30 ct at 5.5 Hz plus drift), 0 ms retune | 90 % of 5 ms frames within 0.5 ct of the note (input: median 18 ct off) |
| Auto-Tune, test vocal (`test-audio/my_vocal.flac`), hard, chromatic | median distance from the note 25 ct → 1.1 ct frame by frame (5 ms), 25.8 → 1.9 ct per 150 ms segment |
| Engine on, nothing shifted | output = input delayed, difference −97 dB |
| Shifter −12…+12 st, synthetic voice with vibrato | 90 % of frames within 2.1 ct; level within ±1.1 dB; formant +5 st moves the spectral centroid ×1.37 with < 0.3 ct pitch change |
| Shifter, test vocal | +7 / +3 / −5 st: median error 1.2 / 1.4 / 2.0 ct per frame; 0 / 0.1 / 1.1 % of voiced frames missed |
| Robustness | 22.05–192 kHz, silence / denormals / DC / full-scale square / noise, blocks of 0–4096 samples, re-prepare mid-stream, modules toggled every ~50 ms, pitch swept ±12 st: finite, under the ceiling, no truncated grains, no sample jumps beyond the input's |
| Memory / undefined behaviour | the whole engine test suite and Match run clean under AddressSanitizer + UBSan |
| Match, `reference.flac` vs `my_vocal.flac`, 100 % intensity | quality 13 → 42 in about 1.6 s |
| Match, `reference_samevoice.flac` vs `my_vocal.flac`, 100 % | quality 23 → 56 |
| Real-time safety | identical output at block sizes 1–2048; random automation of all parameters stays finite and under the ceiling; bypass = dry signal delayed by the latency |
| CPU (every module on, stereo 48 kHz) | about 2.5 % of one core; worst single block at 192 kHz about 25 % of real time |
| Beat analysis, synthetic beats 75–174 BPM, 44.1–96 kHz | tempo within 1 BPM (75 / 174 BPM: estimate or its half / double alternative); key found on every beat with chords; pads / noise get tempo confidence 0 |
| Auto Mix to a beat | vocal within 1 dB of beat LUFS + balance; masking band found and the presence bell moved there |
| Plug-in self-test (`VocalMatcherAppTests --selftest`) | 86 checks: presets, locks, undo, slots, user presets, state restore, bus layouts, bypass, Match, Auto Mix and beat loading through the processor |
| pluginval | strictness 10: passed (macOS, Windows and Linux VST3 on CI) |
| auval (macOS AU) | passed on CI |

**Limits:**
- A match moves your vocal toward the reference's tone and dynamics. It cannot turn one voice into another, and the quality score reflects that: on the bundled test vocals, a different voice reaches 42 and the same voice reaches 56.
- Use an isolated vocal as the reference, not a full mix. A full mix carries the instruments' tone into the match.
- The key estimate is a guess from the pitch histogram. Match only sets Key/Scale when the estimate is reliable and confident (and Auto-Tune is not locked); otherwise set them yourself.
- The test vocals in `test-audio/` and the test beats are synthetic. Results on your own recordings will differ.
- Beat tempo and key are estimates: tempo can be half / double (use the x2 / 1/2 button), key can be the relative major / minor. One tempo and key per file.
- Artist presets reflect described or measured traits, not the artists' real chains (see each preset's notes).
- The Mac build is ad-hoc signed, not notarized, so you must clear the quarantine flag once (see install). The Windows build is not code-signed, so SmartScreen may warn about the standalone app.
- The pitch engine follows one voice. Harmonies, chords or a reference track bleeding into the mic confuse it, as they do any monophonic tuner.
- Consonants and breaths are passed through unshifted (that keeps them natural); only pitched sound is shifted and tuned.

## Get the Windows plug-in

1. Open the repository's **Actions** tab, then the latest **Build plugins** run on `main`.
2. Download the **VocalMatcher-Windows** artifact.
3. Follow `INSTALL-windows.txt` inside the zip. In short, copy `Vocal Matcher.vst3` to `C:\Program Files\Common Files\VST3\` and rescan in your DAW.

The Windows job builds with Visual Studio 2022 and a static runtime, so no redistributable is needed. It then runs the same DSP tests, Match tests, plug-in self-test and pluginval as the Mac job.

To build it yourself, install Visual Studio 2022 (with the "Desktop development with C++" workload) and CMake, then:

```bash
cmake -B build -G "Visual Studio 17 2022" -A x64
```

```bash
cmake --build build --config Release --target VocalMatcher_VST3 VocalMatcher_Standalone
```

## Get the Mac plug-ins

### Option A: download from GitHub Actions
1. Open the repository's **Actions** tab, then the latest **Build plugins** run on `main`.
2. Download the **VocalMatcher-macOS** artifact. A **VocalMatcher-screenshots** artifact shows the editor rendered on the Mac runner.
3. Follow `INSTALL-mac.txt` inside the zip.

Each run does the following:
- Builds a universal binary (arm64 + x86_64) for macOS 11 or newer and ad-hoc signs it.
- Runs every test above.
- Validates the AU with Apple's `auval` and the VST3 with `pluginval`.

Push a `v*` tag to get a GitHub Release with the Mac and Windows zips attached:

```bash
git tag v2.1.0
```

```bash
git push origin v2.1.0
```

### Option B: build on your own Mac
You need Xcode or the Command Line Tools (`xcode-select --install`) and CMake (`brew install cmake`). JUCE 9.0.7 is downloaded on the first configure.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

```bash
cmake --build build --config Release --parallel --target VocalMatcher_VST3 VocalMatcher_AU VocalMatcher_Standalone
```

```bash
cp -R "build/VocalMatcher_artefacts/Release/VST3/Vocal Matcher.vst3" ~/Library/Audio/Plug-Ins/VST3/
```

```bash
cp -R "build/VocalMatcher_artefacts/Release/AU/Vocal Matcher.component" ~/Library/Audio/Plug-Ins/Components/
```

A plug-in you build yourself isn't quarantined, so you can skip the `xattr` step.

## Tests

```bash
node Tests/parity/js-render.js build/parity
```

```bash
build/VocalMatcherTests_artefacts/Release/VocalMatcherTests --all build/parity test-audio/my_vocal.flac
```

```bash
build/VocalMatcherAppTests_artefacts/Release/VocalMatcherAppTests --selftest test-audio/reference.flac test-audio/my_vocal.flac
```

```bash
build/VocalMatcherAppTests_artefacts/Release/VocalMatcherAppTests --snapshot shots test-audio/reference.flac test-audio/my_vocal.flac
```

Notes:
- On macOS the app-test binary is inside `VocalMatcherAppTests.app/Contents/MacOS/`. On Windows the binaries end in `.exe`.
- On a headless Linux machine, run it under `xvfb-run -a`.
- The self-test writes user presets under your user application-data folder, so point `HOME` at a scratch folder.

## Project layout
| Path | What it is |
|---|---|
| `prototype/js/params.js`, `presets.js` | Single source of truth for the 85 parameters and 26 presets (gate, extra EQ bells and saturator oversampling exist only in the C++ engine) |
| `tools/gen-cpp-tables.js` | Generates `Source/generated/*.h` from them (`--check` is run on CI) |
| `Source/dsp/` | Real-time engine (`Engine`) and pitch engine (YIN detection + TD-PSOLA). Plain C++17, no JUCE |
| `Source/core/` | Parameters, analysis and Match (ports of the prototype's `analysis.js` and `match.js`), Auto Mix (`AutoMix.*`), beat analysis (`Beat.*`) and the studio's real-time transport / mixer / offline render (`Studio.*`) |
| `Source/PluginProcessor.*` | Host parameters, undo, presets, slots, locks, sources, background match, state |
| `Source/PluginStudio.cpp` | Standalone studio: recording to WAV, takes, session folder, resampling, export |
| `Source/PluginEditor.*`, `Source/ui/` | Editor: theme and fonts, knobs and controls, panels, Studio panel; standalone device bridge |
| `Tests/VocalMatcherTests.cpp` | DSP, parity, pitch, real-time, robustness, preset and CPU tests; `--match` on two files; `--pitchreport [FILE]` prints detailed pitch-engine measurements; `--automix FILE [STYLE CHAR FX]` prints Auto Mix's decisions for a file; `--beat FILE` prints a beat's tempo / key / loudness; `--studio` runs the studio engine tests; `--refpreset [FILE]` tests the preset-from-reference (or prints its notes for a file) |
| `Tests/AppTests.cpp` | Plug-in self-test and editor snapshots |
| `Resources/fonts/` | Inter and JetBrains Mono (SIL Open Font License, see `OFL-*.txt`) |
| `test-audio/` | Synthetic test vocals |
| `docs/ROADMAP.md` | Audit, architecture decisions, phase status, what is real / limited / missing |

## Licence note
This project uses JUCE, which is free under the AGPLv3 or with a JUCE licence. Selling a closed-source version needs a JUCE licence. The embedded fonts are under the SIL Open Font License 1.1.

## Browser prototype V2

`prototype/` holds the browser prototype that the plug-in was ported from. It covers the same parameters, presets, analysis and Match, and includes the Westwood research ([`prototype/docs/WESTWOOD-RESEARCH.md`](prototype/docs/WESTWOOD-RESEARCH.md)). Start with [`prototype/README.md`](prototype/README.md).
