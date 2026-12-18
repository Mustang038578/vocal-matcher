# Vocal Matcher

A VST3 / AU plugin that makes your vocal sound like a reference vocal. Load a vocal you like, give it your vocal, press **MATCH**, and it sets its own matched EQ, de-esser, compressor and reverb.

![Vocal Matcher after matching](docs/screenshot.png)

## What MATCH does

1. **Analyses both vocals**, measuring the following on the parts where someone is singing (silence and breaths are skipped):
   - **Tone:** tonal balance in 1/6-octave bands from 31 Hz to 16 kHz.
   - **Dynamics:** the loudness range, from the 10th to the 90th percentile of 50 ms levels.
   - **Sibilance:** how far the "s" and "t" sounds stick out above the rest.
   - **Ambience:** how fast and how loud phrase endings ring out.
2. **Calculates a first set of settings** from the differences:
   - **EQ:** 18 half-octave peaking bands fitted to the tone difference, using a smooth least-squares fit.
   - **De-esser:** a split-band compressor above 5 kHz.
   - **Compressor:** a ratio that brings your loudness range down to the reference's.
   - **Reverb:** size and mix set from the reference's ambience.
3. **Refines it in a closed loop.** It renders your vocal through the chain, measures the result, corrects all four processors and repeats (6 passes). This matters because the processors affect each other: reverb fills quiet gaps, and EQ changes how much the "s" sounds stick out. The output gain keeps your loudness the same, with peaks under −1 dBFS.
4. **Explains the result in plain words** in the panel, for example "+9 dB presence, 1.5:1 compression".

Every value stays an ordinary plugin parameter, so you can adjust it, automate it and save it as a DAW preset. **Amount** blends the whole match from 0 to 100%. The analysis is saved with your project.

Your vocal can come from a file (**Load My Vocal**) or from your track (**Learn From Playback**: press it, play 20 seconds or more, press Stop).

## Measured results (bundled test vocals, `Tests/VocalMatchTest`)

| Test | Tone distance (before → after) | Loudness range (ref / before / after) | "S" prominence (ref / before / after) |
|---|---|---|---|
| Same voice, known processing | 7.2 → **2.5 dB** | 18.4 / 21.6 / **17.9** | 25.0 / 33.0 / 18.7 |
| Different voice and gender | 9.0 → **6.3 dB** | 16.5 / 21.6 / **16.5** | 16.2 / 33.0 / **16.8** |

In the same-voice test the known processing was −3 dB around 1 kHz and +6 dB above 5 kHz. The EQ recovered it as about −2.9 dB near 1 kHz and +7 to +8 dB above 5 kHz.

**Limits:**
- An EQ can't turn one singer's voice into another's.
- The reverb is a simple Freeverb-style unit, so it can't match decay time and tail level exactly at the same time. It picks a compromise.
- Use an isolated vocal as the reference, not a full mix.
- The test vocals were made with a speech synthesizer, so results on real singing will differ somewhat.

## Get the Mac plugins (VST3 + AU, Apple Silicon + Intel)

### Option A: GitHub Actions (no Mac tools needed)
1. Push this folder to a GitHub repository.
2. The **Build plugins** workflow (`.github/workflows/build.yml`) runs on its own. You can also start it from the **Actions** tab, then **Build plugins**, then **Run workflow**.
3. Open the finished run and download the **VocalMatcher-macOS** artifact.
4. Follow `INSTALL-mac.txt` inside the zip.

The workflow does the following:
- Builds a universal binary (arm64 + x86_64) for macOS 11 or newer, and ad-hoc signs it.
- Runs the matching test.
- Validates the AU with Apple's `auval` and the VST3 with `pluginval`.

To get a downloadable GitHub Release instead of an artifact, push a tag:

```bash
git tag v1.0.0
```

```bash
git push origin v1.0.0
```

### Option B: build on your own Mac
You need Xcode or the Command Line Tools (`xcode-select --install`) and CMake (`brew install cmake`). Run these from the project folder:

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

JUCE 9.0.7 is downloaded automatically during the first configure. A plugin built on your own Mac isn't quarantined, so you don't need the `xattr` step.

## Install (from the downloaded zip)
See [INSTALL-mac.txt](INSTALL-mac.txt). In short:
1. Copy `Vocal Matcher.vst3` to `~/Library/Audio/Plug-Ins/VST3/` and `Vocal Matcher.component` to `~/Library/Audio/Plug-Ins/Components/`.
2. Run these so macOS doesn't block the plugins:

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Vocal Matcher.vst3"
```

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Vocal Matcher.component"
```

3. Restart your DAW and rescan plugins.

## Project layout
| Path | What it is |
|---|---|
| `Source/VocalAnalyzer.*` | Measures tone, dynamics, sibilance and ambience (streaming, so it also works from playback) |
| `Source/VocalMatch.*` | Turns the measurements into settings, with the EQ fit and the closed-loop refinement |
| `Source/VocalChain.*` | The audio chain: EQ → de-esser → compressor → reverb → output |
| `Source/PluginProcessor.*`, `Source/PluginEditor.*` | The JUCE plugin and its window |
| `Tests/VocalMatchTest.cpp` | Offline test: `VocalMatchTest match <reference> <my-vocal> <out.wav>` (exit code 0 = pass) |
| `test-audio/` | Test vocals made with a speech synthesizer |

## Licence note
This project uses JUCE, which is free under the AGPLv3 or with a JUCE licence. Selling a closed-source version of the plugin needs a JUCE licence.

## Browser prototype V2

The `prototype/` folder holds the browser UI prototype (V2): real audio analysis and matching in JavaScript, a 26-preset database (including a 6-preset Westwood collection built from measured audio — see [`prototype/docs/WESTWOOD-RESEARCH.md`](prototype/docs/WESTWOOD-RESEARCH.md)), and state management (undo, locks, snapshots, persistence). Start with [`prototype/README.md`](prototype/README.md).
