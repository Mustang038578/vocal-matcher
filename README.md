# Vocal Matcher 2

A complete vocal chain as a VST3 / AU / Standalone plug-in for macOS (Apple Silicon + Intel). Load a vocal you want to sound like, give it your vocal, press **MATCH**, and it sets every unlocked module so your vocal moves toward the reference. Or start from one of 26 presets (78 variants).

![Vocal Matcher after a match](docs/screenshot.png)

## Features

- **Chain:** Auto-Tune and Shifter, then EQ, De-ess, Comp, Sat, 8-bit, Doubler, Chorus, Delay, Reverb, Width and Output, then a safety limiter. 75 automatable parameters.
- **Real-time Auto-Tune:**
  - key and scale, including a 12-note custom scale
  - amount, retune, humanize, note transition, vibrato and vibrato rate
  - formant preserve
- **Shifter:** real-time pitch (±12 st) and formant (±12 st) shift (TD-PSOLA), glide, auto-wobble, and 8-bit mode (bit depth, sample-rate reduction, character, mix).
- **MATCH:**
  - Analyses both vocals: tone, brightness, sibilance, crest factor, dynamics, loudness and key.
  - Proposes settings, renders your vocal through the real chain, measures the result and refines it (4 passes).
  - Shows a **Match Quality** score (0–100) with six part scores.
  - **Intensity** re-blends the last match live, from 0 % (your settings before matching) to 100 %.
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

**Latency:** 25 ms, reported to the host so it is compensated. That is 20 ms of pitch look-ahead plus 5 ms of limiter look-ahead (1200 samples at 48 kHz). It stays constant, including when bypassed.

## Measured results

All numbers come from this repository's test tools. The same tests run on every CI build.

| Test | Result |
|---|---|
| Parity with the browser prototype (78 preset renders + 9 module cases) | worst difference −70.5 dB relative to peak |
| Auto-Tune, synthetic voice, 44.1 / 48 / 96 kHz | +40 ct input lands on the note within 0.5 ct; scale-aware; 50 % amount ≈ half correction |
| Shifter, synthetic voice | +7 st and −12 st within 1 ct; formant +5 st moves the spectral centroid ×1.36 with < 0.3 ct pitch change |
| Shifter, real vocal (`test-audio/my_vocal.flac`) | +7 st → 702 ct, +3 st → 303 ct, −5 st → −488 ct (median over voiced segments) |
| Auto-Tune, real vocal (hard, chromatic) | median distance from the note grid 25.8 ct → 10.4 ct |
| Match, `reference.flac` vs `my_vocal.flac`, 100 % intensity | quality 13 → 42 in about 1.6 s |
| Match, `reference_samevoice.flac` vs `my_vocal.flac`, 100 % | quality 23 → 56 |
| Real-time safety | identical output at block sizes 1–2048; random automation of all parameters stays finite and under the ceiling; bypass = dry signal delayed by the latency |
| CPU (every module on, stereo 48 kHz) | about 2.5 % of one core |
| Plug-in self-test (`VocalMatcherAppTests --selftest`) | 64 checks: presets, locks, undo, slots, user presets, state restore, bus layouts, bypass, Match through the processor |
| pluginval (Linux VST3) | strictness 10: passed |

**Limits:**
- A match moves your vocal toward the reference's tone and dynamics. It cannot turn one voice into another, and the quality score reflects that: on the bundled test vocals, a different voice reaches 42 and the same voice reaches 56.
- Use an isolated vocal as the reference, not a full mix. A full mix carries the instruments' tone into the match.
- The key estimate is a guess from the pitch histogram. Match only sets Key/Scale when the estimate is reliable and confident (and Auto-Tune is not locked); otherwise set them yourself.
- The test vocals in `test-audio/` are synthetic. Results on your own recordings will differ.
- Artist presets reflect described or measured traits, not the artists' real chains (see each preset's notes).
- The Mac build is ad-hoc signed, not notarized, so you must clear the quarantine flag once (see install).

## Get the Mac plug-ins

### Option A: download from GitHub Actions
1. Open the repository's **Actions** tab, then the latest **Build plugins** run on `main`.
2. Download the **VocalMatcher-macOS** artifact. A **VocalMatcher-screenshots** artifact shows the editor rendered on the Mac runner.
3. Follow `INSTALL-mac.txt` inside the zip.

Each run does the following:
- Builds a universal binary (arm64 + x86_64) for macOS 11 or newer and ad-hoc signs it.
- Runs every test above.
- Validates the AU with Apple's `auval` and the VST3 with `pluginval`.

Push a `v*` tag to get a GitHub Release with the zip attached:

```bash
git tag v2.0.0
```

```bash
git push origin v2.0.0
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
- On macOS the app-test binary is inside `VocalMatcherAppTests.app/Contents/MacOS/`.
- On a headless Linux machine, run it under `xvfb-run -a`.
- The self-test writes user presets under your user application-data folder, so point `HOME` at a scratch folder.

## Project layout
| Path | What it is |
|---|---|
| `prototype/js/params.js`, `presets.js` | Single source of truth for the 75 parameters and 26 presets |
| `tools/gen-cpp-tables.js` | Generates `Source/generated/*.h` from them (`--check` is run on CI) |
| `Source/dsp/` | Real-time engine (`Engine`) and pitch engine (YIN detection + TD-PSOLA). Plain C++17, no JUCE |
| `Source/core/` | Parameters, analysis and Match: ports of the prototype's `analysis.js` and `match.js` |
| `Source/PluginProcessor.*` | Host parameters, undo, presets, slots, locks, sources, background match, state |
| `Source/PluginEditor.*`, `Source/ui/` | Editor: theme and fonts, knobs and controls, panels |
| `Tests/VocalMatcherTests.cpp` | DSP, parity, pitch, real-time, preset and CPU tests; `--match` on two files |
| `Tests/AppTests.cpp` | Plug-in self-test and editor snapshots |
| `Resources/fonts/` | Inter and JetBrains Mono (SIL Open Font License, see `OFL-*.txt`) |
| `test-audio/` | Synthetic test vocals |

## Licence note
This project uses JUCE, which is free under the AGPLv3 or with a JUCE licence. Selling a closed-source version needs a JUCE licence. The embedded fonts are under the SIL Open Font License 1.1.

## Browser prototype V2

`prototype/` holds the browser prototype that the plug-in was ported from. It covers the same parameters, presets, analysis and Match, and includes the Westwood research ([`prototype/docs/WESTWOOD-RESEARCH.md`](prototype/docs/WESTWOOD-RESEARCH.md)). Start with [`prototype/README.md`](prototype/README.md).
