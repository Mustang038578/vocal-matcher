# Vocal Matcher — Browser Prototype V2

Open `index.html` in Chrome/Edge (works from `file://`, no build step, no dependencies).

1. **Load** a reference vocal and your vocal (WAV/MP3/FLAC…). The spectra and RMS / Crest / LUFS stats are real measurements.
2. Pick a **preset** (26 presets: 6 Factory + 14 Underground + 6 **Westwood**) and set **Key/Scale** for your song.
3. Press **MATCH**. Match renders your vocal through the real JS chain, refines EQ / de-esser / compressor / reverb / output, and reports
   a measured **Match Quality %** (hover the MATCH button, or read the screen-reader announcement).
4. **Ctrl/Cmd+Z** undo, **Ctrl/Cmd+Shift+Z** redo. Everything is saved in the browser and restored on refresh.

The UI is unchanged from the prototype you supplied; all new systems live underneath it.

## What's real and what isn't
Analysis, spectrum, stats, Match, Match Quality and the EQ/de-ess/comp/sat/8-bit/double/chorus/delay/reverb DSP are **real**.
There is **no audio playback** in the browser prototype, and **Auto-Tune, pitch and formant are logic/parameters only** (not rendered).
Full list: [`docs/LIMITATIONS.md`](docs/LIMITATIONS.md).

## Documentation
| Doc | Contents |
|---|---|
| [`docs/V2-PLAN.md`](docs/V2-PLAN.md) | Audit of the received prototype + development plan |
| [`docs/RESEARCH-NOTES.md`](docs/RESEARCH-NOTES.md) | Artist/genre research with confidence labels and sources |
| [`docs/WESTWOOD-RESEARCH.md`](docs/WESTWOOD-RESEARCH.md) | Westwood collection: measured analysis of 8 reference songs (official previews), per-song findings, preset mapping, validation |
| [`docs/PRESETS.md`](docs/PRESETS.md) | Every preset: identity, references, use, chain, all values (3 variants), input/mix notes, limitations |
| [`docs/PARAMETERS.md`](docs/PARAMETERS.md) | All 75 parameters (range, default, UI binding, rendered or not) |
| [`docs/STATE-ARCHITECTURE.md`](docs/STATE-ARCHITECTURE.md) | Store, presets, locks, undo, snapshots, persistence, public `VM.app` API |
| [`docs/TESTING-REPORT.md`](docs/TESTING-REPORT.md) | What was tested and the results |
| [`docs/LIMITATIONS.md`](docs/LIMITATIONS.md) | What is simulated, missing or unverified |

## Layout
```
index.html, styles.css      unchanged UI (index.html only gained <script> tags)
app.js                      UI layer (renders from the store)
js/params.js                central parameter definitions
js/scales.js                keys, scales, pitch-correction logic, key estimate
js/dsp.js                   offline DSP chain
js/analysis.js              measurements + file decoding
js/match.js                 match engine + Match Quality
js/presets.js               preset database
js/store.js                 state, undo, locks, snapshots, persistence
tests/                      unit tests, E2E, calibration, doc generator, layout baseline
docs/                       documentation (see above)
```
