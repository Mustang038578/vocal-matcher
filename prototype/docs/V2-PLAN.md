# Vocal Matcher V2 — Audit and Development Plan

## 1. Audit of the received prototype (`index.html`, `styles.css`, `app.js` — 1,666 lines; kept unmodified in git commit `e38dee1`)

### Real vs. simulated (before V2)
| Area | Finding |
|---|---|
| Load buttons | Simulated — animation only, no file input. |
| Spectra | Simulated — random Gaussian bumps (`SimulatedAudio.generateSpectrum`). |
| RMS / Crest / LUFS | Simulated — random numbers; the HTML shipped fake initial values (−18.2 dB, 11.4, −14.1 …). |
| Match | Simulated — progress animation, then new random stats; no parameter changed. |
| Knobs, drawers, switches, A/B, intensity, preset menu | Real UI interactions, but no audio processing anywhere. |

### State and parameters
- State was a loose `AppState` object; module values lived both in the card knob (`modules[id].value`) and in a separate drawer map
  (`drawerValues`) — e.g. the EQ card knob and drawer "Mid" were two different numbers for the same thing; same for De-ess amount and Sat drive.
- Parameter definitions were embedded in `MODULE_SPECS` (UI) and repeated in each preset; no central definition, no validation.
- Drawer values were only kept while set; undefined values fell back to UI defaults.

### Presets
- 13 presets (6 factory + 7 underground) in a **partial** format: each set the 6 card values and only some drawer values, so loading a
  preset left other values from the previous preset → presets did not reproduce the same sound.
- Every preset changed the song key/scale (e.g. "SL4YER Rage" forced F minor) — wrong for a key-agnostic preset.
- Retune values were backwards: 95 was used for "hard tune" while the knob unit is ms (95 ms is slow).
- "Gritty 808 Rage" used bit depth 6 (not a valid 4/8/12/16 setting).

### Other issues
- No persistence; A/B snapshots in memory only; no undo.
- Drawer-refresh code was duplicated three times (A/B, preset apply, drawer open).
- Visual bugs (kept, UI is frozen): knob arc radius 36 inside a 48 viewBox overlaps labels; Auto-Tune knob overlaps the Scale select.
- No console errors in the original (checked with Playwright).

## 2. Plan (as executed)

1. **Freeze the UI**: record a geometry baseline of every element in three states (default, drawer open, menu open) + screenshots;
   all later work is checked against it.
2. **Central parameter definitions** (`js/params.js`) incl. every new control the brief asks for (Auto-Tune vibrato rate, formant
   preserve, transition, custom scale; shifter character, glide, wobble; EQ frequencies/Q/HPF/LPF; de-ess width; comp release/knee/mix;
   sat character; doubler, chorus, delay, reverb; output, ceiling, width, bypass, tempo).
3. **Music theory** (`js/scales.js`): scales incl. Dorian/Phrygian/Pentatonic/Blues/Arabic/custom; pitch-correction curve; key estimate.
4. **Store** (`js/store.js`): single source of truth + undo/redo + locks + A–D + named snapshots + favorites/recents/user presets +
   copy/paste + bypass + match history + versioning + localStorage + legacy migration.
5. **Real analysis, DSP and match** (`js/analysis.js`, `js/dsp.js`, `js/match.js`); Match Quality from measured distances.
6. **Research** (`docs/RESEARCH-NOTES.md`) → **preset database** (`js/presets.js`): 6 improved factory + 15 underground presets,
   complete configurations, Natural/Medium/Aggressive, documentation fields, calibrated output trims.
7. **Rewire `app.js`** to the store with identical markup/CSS; `index.html` only gains `<script>` tags.
8. **Tests**: Node unit tests, Playwright E2E incl. geometry comparison, gain-staging test over every preset/variant.
9. **Docs**: presets, parameters, state architecture, limitations, testing report.

## 3. Compatibility decisions
- Same DOM ids/classes, same CSS, same layout; preset names of the original 13 presets kept (the 8 new ones added).
- Legacy v1 preset objects still load (`applyPreset(v1)` / `migrateLegacyPreset`).
- `window.__VOCAL_MATCHER__` still exists (read-only `AppState` view, `applyPreset`, `presets`, `spectra`).
- Deliberate behaviour changes: presets no longer change Key/Scale; stats show "—" until a real file is analysed; card double-click
  resets to the parameter default; Match without files prompts "LOAD VOCALS" instead of faking a result.
