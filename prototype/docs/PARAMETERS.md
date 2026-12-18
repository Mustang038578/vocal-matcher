# Vocal Matcher V2 — Parameter Definitions

_Generated from `js/params.js` by `tests/gen-docs.js` — do not edit by hand._ Schema version 2, 75 parameters.

- **UI**: `card` = main module knob · `drawer` = knob in the module's detail drawer · `toggle`/`key`/`scale`/`bit`/`intensity` = existing controls ·
  `—` = no visible control yet (reachable through presets, Match and the `VM.app` API).
- **Preset**: stored in presets. **Song**: song-dependent — presets never change it.
- **Rendered**: whether the browser DSP actually processes audio with it (`logic` = computed but not rendered as audio).

| ID | Label | Type | Range / choices | Default | Unit | UI | Preset | Song | Rendered |
|---|---|---|---|---|---|---|---|---|---|
| `autotune.on` | Auto-Tune On | bool | on/off | false |  | toggle | yes |  | logic |
| `autotune.amount` | Amount | float | 0 … 100 | 100 | % | card | yes |  | logic |
| `autotune.key` | Key | choice | C, C#, D, D#, E, F, F#, G, G#, A, A#, B | C |  | key | yes | yes | logic |
| `autotune.scale` | Scale | choice | major, minor, chromatic, dorian, phrygian, majorPentatonic, minorPentatonic, blues, arabic, custom | major |  | scale | yes | yes | logic |
| `autotune.customScale` | Custom Scale | mask | 12-bit mask | 0b101010110101 |  | — | yes | yes | logic |
| `autotune.retune` | Retune | float | 0 … 100 | 25 | ms | drawer | yes |  | logic |
| `autotune.humanize` | Humanize | float | 0 … 100 | 20 | % | drawer | yes |  | logic |
| `autotune.vibrato` | Vibrato | float | 0 … 100 | 0 | % | drawer | yes |  | logic |
| `autotune.vibratoRate` | Vibrato Rate | float | 1 … 10 | 5.5 | Hz | — | yes |  | logic |
| `autotune.formantPreserve` | Formant Preserve | bool | on/off | true |  | — | yes |  | logic |
| `autotune.transition` | Note Transition | float | 0 … 200 | 30 | ms | — | yes |  | logic |
| `shifter.on` | Shifter On | bool | on/off | false |  | toggle | yes |  | yes |
| `shifter.pitch` | Pitch | float | -12 … 12 | 0 | st | card | yes |  | logic |
| `shifter.formant` | Formant | float | -12 … 12 | 0 | st | drawer | yes |  | logic |
| `shifter.bitMode` | 8-Bit Mode | bool | on/off | false |  | bit | yes |  | yes |
| `shifter.bitDepth` | Bit Depth | choice | 4, 8, 12, 16 | 8 | bit | drawer | yes |  | yes |
| `shifter.srReduce` | SR Reduce | int | 1 … 32 | 4 | x | drawer | yes |  | yes |
| `shifter.character` | Character | choice | warm, digital, gritty | digital |  | — | yes |  | yes |
| `shifter.bitMix` | 8-Bit Mix | float | 0 … 100 | 100 | % | — | yes |  | yes |
| `shifter.glide` | Glide | float | 0 … 500 | 0 | ms | — | yes |  | logic |
| `shifter.wobble` | Auto-Wobble | bool | on/off | false |  | — | yes |  | logic |
| `shifter.wobbleRate` | Wobble Rate | float | 0.1 … 10 | 4 | Hz | — | yes |  | logic |
| `shifter.wobbleDepth` | Wobble Depth | float | 0 … 100 | 20 | ct | — | yes |  | logic |
| `eq.on` | EQ On | bool | on/off | true |  | toggle | yes |  | yes |
| `eq.hpf` | Low Cut | float | 20 … 300 | 80 | Hz | — | yes |  | yes |
| `eq.lowGain` | Low | float | -12 … 12 | 0 | dB | drawer | yes |  | yes |
| `eq.lowFreq` | Low Freq | float | 60 … 400 | 180 | Hz | — | yes |  | yes |
| `eq.midGain` | Mid | float | -12 … 12 | 0 | dB | card + drawer | yes |  | yes |
| `eq.midFreq` | Mid Freq | float | 250 … 6000 | 2500 | Hz | — | yes |  | yes |
| `eq.midQ` | Mid Q | float | 0.3 … 3 | 0.8 |  | — | yes |  | yes |
| `eq.highGain` | High | float | -12 … 12 | 0 | dB | drawer | yes |  | yes |
| `eq.highFreq` | High Freq | float | 3000 … 16000 | 9000 | Hz | — | yes |  | yes |
| `eq.lpf` | High Cut | float | 2000 … 20000 | 20000 | Hz | — | yes |  | yes |
| `deess.on` | De-ess On | bool | on/off | true |  | toggle | yes |  | yes |
| `deess.freq` | Frequency | float | 4000 … 12000 | 6500 | Hz | drawer | yes |  | yes |
| `deess.amount` | Amount | float | 0 … 100 | 30 | % | card + drawer | yes |  | yes |
| `deess.width` | Width | float | 0.1 … 2 | 1 | oct | drawer | yes |  | yes |
| `comp.on` | Comp On | bool | on/off | true |  | toggle | yes |  | yes |
| `comp.threshold` | Threshold | float | -40 … 0 | -18 | dB | drawer | yes |  | yes |
| `comp.ratio` | Ratio | float | 1 … 8 | 3 | :1 | drawer | yes |  | yes |
| `comp.attack` | Attack | float | 0.1 … 100 | 10 | ms | drawer | yes |  | yes |
| `comp.release` | Release | float | 10 … 1000 | 120 | ms | — | yes |  | yes |
| `comp.makeup` | Makeup | float | 0 … 10 | 3 | dB | card | yes |  | yes |
| `comp.knee` | Knee | float | 0 … 12 | 6 | dB | — | yes |  | yes |
| `comp.mix` | Amount | float | 0 … 100 | 100 | % | — | yes |  | yes |
| `sat.on` | Sat On | bool | on/off | true |  | toggle | yes |  | yes |
| `sat.drive` | Drive | float | 0 … 100 | 15 | % | card + drawer | yes |  | yes |
| `sat.mix` | Mix | float | 0 … 100 | 50 | % | drawer | yes |  | yes |
| `sat.tone` | Tone | float | -6 … 6 | 0 | dB | drawer | yes |  | yes |
| `sat.character` | Character | choice | tape, tube, hard | tape |  | — | yes |  | yes |
| `double.on` | Doubler On | bool | on/off | false |  | — | yes |  | yes |
| `double.mix` | Doubler Mix | float | 0 … 100 | 30 | % | — | yes |  | yes |
| `double.detune` | Detune | float | 0 … 30 | 8 | ct | — | yes |  | yes |
| `double.delay` | Delay | float | 5 … 40 | 18 | ms | — | yes |  | yes |
| `double.width` | Width | float | 0 … 100 | 80 | % | — | yes |  | yes |
| `chorus.on` | Chorus On | bool | on/off | false |  | — | yes |  | yes |
| `chorus.mix` | Chorus Mix | float | 0 … 100 | 25 | % | — | yes |  | yes |
| `chorus.rate` | Chorus Rate | float | 0.1 … 5 | 0.8 | Hz | — | yes |  | yes |
| `chorus.depth` | Chorus Depth | float | 0 … 100 | 30 | % | — | yes |  | yes |
| `delay.on` | Delay On | bool | on/off | false |  | — | yes |  | yes |
| `delay.mix` | Delay Mix | float | 0 … 100 | 15 | % | — | yes |  | yes |
| `delay.division` | Time | choice | 1/16, 1/8, 1/8d, 1/4, 1/4d, 1/2 | 1/4 |  | — | yes |  | yes |
| `delay.feedback` | Feedback | float | 0 … 85 | 30 | % | — | yes |  | yes |
| `delay.tone` | Delay Tone | float | 1000 … 12000 | 5000 | Hz | — | yes |  | yes |
| `reverb.on` | Reverb On | bool | on/off | false |  | — | yes |  | yes |
| `reverb.mix` | Reverb Mix | float | 0 … 100 | 15 | % | — | yes |  | yes |
| `reverb.decay` | Decay | float | 0.2 … 8 | 1.6 | s | — | yes |  | yes |
| `reverb.predelay` | Pre-delay | float | 0 … 150 | 20 | ms | — | yes |  | yes |
| `reverb.tone` | Reverb Tone | float | 1000 … 16000 | 7000 | Hz | — | yes |  | yes |
| `global.output` | Output | float | -24 … 12 | 0 | dB | — | yes |  | yes |
| `global.ceiling` | Ceiling | float | -12 … 0 | -1 | dBFS | — | yes |  | yes |
| `global.width` | Stereo Width | float | 0 … 150 | 100 | % | — | yes |  | yes |
| `global.bypass` | Global Bypass | bool | on/off | false |  | — | no |  | yes |
| `global.intensity` | Match Intensity | float | 0 … 100 | 60 | % | intensity | no |  | match only |
| `global.tempo` | Tempo | float | 60 … 200 | 140 | BPM | — | no | yes | yes (delay sync) |

## Help text

- `autotune.amount` — How much of the correction is applied (100% = fully on the target note).
- `autotune.key` — Tonic of the song. Presets never change this.
- `autotune.scale` — Scale of the song. Presets only suggest one.
- `autotune.customScale` — 12-bit mask, bit n = semitone n above the key is allowed (bit 0 = key). Used when scale = custom.
- `autotune.retune` — Time to reach the target note. 0 ms = hard/robotic, 20-40 ms = tight but natural, 60+ ms = gentle.
- `autotune.humanize` — Slows correction on sustained notes so long notes keep natural movement.
- `autotune.vibrato` — Depth of synthetic vibrato added after correction (100% = ±50 cents).
- `autotune.transition` — Smoothing applied when the target note changes (glide between notes).
- `shifter.bitDepth` — Only 4 / 8 / 12 / 16 bit. The drawer knob snaps to the nearest.
- `shifter.character` — warm = filtered + soft quantize, digital = clean steps, gritty = adds aliasing + drive.
- `eq.lowFreq` — Low shelf corner.
- `eq.midGain` — Shown on the EQ card knob and the drawer Mid knob (same parameter).
- `eq.highFreq` — High shelf corner.
- `eq.lpf` — Low-pass filter; 20 kHz = off. Used by lo-fi / phonk band-limiting.
- `deess.amount` — 100% = up to 12 dB reduction of sibilant peaks.
- `comp.mix` — Parallel mix of the compressed signal (100% = fully compressed).
- `sat.tone` — Tilt after the saturator: + brighter, - darker (pivot 1 kHz).
- `sat.character` — tape = smooth odd harmonics, tube = asymmetric/even, hard = clipped edge for rage/phonk.
- `delay.tone` — Low-pass on the repeats.
- `global.ceiling` — True-peak-style safety limiter ceiling at the very end of the chain (prevents clipping).
- `global.tempo` — Song tempo used for tempo-synced delay.
