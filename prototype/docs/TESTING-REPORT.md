# Vocal Matcher V2 — Testing Report

Run on 2026-12-18 in a Linux container (re-run after the Westwood collection was added, same day): Node 22.23, Chromium (Playwright build), headless.
**Only Chromium was tested**; Safari/Firefox and touch devices were not.

## How to run

```bash
cd prototype
bash tests/make-fixtures.sh                 # FLAC test vocals -> WAV fixtures (needs ffmpeg)
node --test tests/unit.test.js              # 17 unit/integration tests
./tools/westwood/fetch-and-separate.sh      # Westwood analysis inputs (previews + separation + metrics; see docs/WESTWOOD-RESEARCH.md)
node tools/westwood/final-check.js          # Westwood presets vs their reference songs
node tests/e2e.js tests/baseline-geometry.json   # 45 browser checks (needs Playwright + Chromium)
node tests/calibrate-output.js              # re-derive preset output trims after editing presets
node tests/gen-docs.js                      # regenerate docs/PRESETS.md and docs/PARAMETERS.md
```

## Results summary

| Suite | Result |
|---|---|
| Node unit/integration (`tests/unit.test.js`) | **17 / 17 pass** (includes real-audio match and gain staging of all 78 preset variants) |
| Browser E2E (`tests/e2e.js`) | **45 / 45 pass**, **0 console errors** |
| Layout vs. original prototype | **Identical** in default, drawer-open and menu-open states (all non-text elements within 1 px) — see notes |

## Unit / integration tests (Node)

1. params: unique ids, every default valid, `sanitize` clamps/rounds/snaps (bit depth 6 → 8), rejects junk.
2. params: every UI binding and legacy id points at a real parameter.
3. scales: note sets of all 9 named scales + custom mask (e.g. C blues = C D# F F# G A#; C arabic = C C# E F G G# B).
4. scales: nearest-note quantisation, hard tune (0 ms), slow retune still drifting at 50 ms, Amount 50 % = half correction,
   humanize keeps more drift on held notes, vibrato adds movement, transition glides between notes.
5. scales: key estimate on a G-major histogram = G major with confidence > 0.6; empty input → confidence 0.
6. dsp: neutral chain is bit-transparent (max error < 1e-6); safety limiter holds −1 dBFS with +12 dB output gain.
7. dsp: EQ curve = filter response (+6 dB at 1 kHz); compressor > 5 dB GR at −30 dB threshold; 4-bit crusher produces ≤ 17 levels.
8. analysis: LUFS of a 0 dBFS 1 kHz sine = −3.01 (BS.1770 reference); centroid ≈ 1 kHz.
9. analysis: YIN pitch of a 220 Hz tone within 2 Hz.
10. presets: 26 presets (6 Factory + 14 Underground + 6 Westwood), names as required; every variant has every preset parameter, all values
    in range, no song-dependent params, EQ gains within ±6 dB, all documentation fields present, measured (M) references only in the
    Westwood collection, old name "Westwood Emo" still resolves, every Westwood preset tunes / cuts lows ≥ 130 Hz / adds air, search works.
11. store: undo/redo, gesture = one step, wheel/key coalescing.
12. store: preset load resets unlisted params, respects locks, keeps key/scale, records recents, is one undo step; module locks.
13. store: A/B slots, named snapshots, module copy/paste, global bypass (not undoable), user preset versioning, favorites, delete.
14. store: persistence round-trip of everything; corrupt JSON and future-schema data rejected safely; unknown params dropped, values clamped.
15. store: legacy v1 preset migration (retune 92 → 8 ms, bit depth 6 → 8, "Minor" → minor) and import as user preset.
16. match (real audio): identical features → 100 %; same-voice match improves by > 20 points; peaks ≤ −1 dBFS; intensity 0 % changes
    nothing; a locked EQ band is not touched.
17. presets (real audio): **every preset and variant** on a −20 LUFS vocal stays within ±1.5 LU of the input and peaks ≤ −1 dBFS.

## Browser E2E checks

| Result | Check | Detail |
|---|---|---|
| PASS | six module cards render |  |
| PASS | stats show "—" before any file is loaded |  |
| PASS | preset label shows Default Match |  |
| PASS | layout identical to original (default view) | default view: 184 elements identical (text-width-only elements compared by row) |
| PASS | layout identical to original (drawer open) | comp drawer open: 208 elements identical (text-width-only elements compared by row) |
| PASS | layout identical to original (menu open, outside the list) | preset menu open (list rows compared separately): 184 elements identical (text-width-only elements compared by row) |
| PASS | preset menu: first category + rows keep original size and position | {"base":[[718,116,226,23],[718,139,226,29],[718,168,226,29]],"now":[[718,116,226,23],[718,139,226,29],[718,168,226,29]]} |
| PASS | preset database has 26 presets | 26 |
| PASS | every preset loads completely from the menu (all params, bypass state, label) | 26/26 |
| PASS | all 42 Natural/Aggressive variants load via API |  |
| PASS | presets do not overwrite song key/scale | ["F#","dorian"] |
| PASS | scale select shows the store scale (Dorian) |  |
| PASS | scale select offers 10 scales |  |
| PASS | card knob keyboard input changes eq.midGain | 2.4 |
| PASS | drawer "Mid" shows the same value as the card | +2.4 dB |
| PASS | label marks the preset as edited |  |
| PASS | Ctrl+Z undoes the knob change (5 key presses coalesced into one step) | 0 |
| PASS | Ctrl+Shift+Z redoes it |  |
| PASS | open drawer follows undo/redo | +2.4 dB |
| PASS | Sat bypass switch toggles sat.on |  |
| PASS | 8-Bit switch toggles shifter.bitMode |  |
| PASS | locked parameter survives preset load | {"kept":7.5,"other":3,"after":4} |
| PASS | unlocked parameter is overwritten again | {"kept":7.5,"other":3,"after":4} |
| PASS | A/B toggle swaps complete states | {"abA":["Warm Ballad",70],"abB":["Phonk Grit",230]} |
| PASS | A/B buttons reflect the active slot |  |
| PASS | slot C and named snapshot restore | ["Drill Dark","Drill Dark",1] |
| PASS | module copy/paste (EQ) | {"hg":3,"bp":true,"fav":["trap-sing"],"up":true,"rec":["drill-dark","bright-pop"]} |
| PASS | global bypass, favorites, recents, user preset | {"hg":3,"bp":true,"fav":["trap-sing"],"up":true,"rec":["drill-dark","bright-pop"]} |
| PASS | state survives a page refresh (params, preset, intensity, locks, user presets, favorites, snapshots) | {"name":"Reggaeton Auto","low":-3.5,"int":80,"lock":true,"user":1,"fav":["trap-sing"],"named":1,"slot":"B"} |
| PASS | intensity slider shows restored value |  |
| PASS | user preset appears in the menu |  |
| PASS | Match without audio asks to load vocals (no fake result) |  |
| PASS | reference stats are measured values | ["-20.0 dB","15.5","-18.8"] |
| PASS | reference LUFS matches ffmpeg ebur128 (-18.8 LUFS) | -18.8 |
| PASS | target stats are measured values | ["-21.3 dB","20.4","-21.4"] |
| PASS | load announces key as an estimate with confidence | Target loaded: my_vocal.flac. LUFS -21.4, RMS -21.3 dB, crest 20.4 dB. Estimated key G minor, confidence 44%. |
| PASS | match runs on real audio | 3648 ms |
| PASS | Match Quality is measured and improves | before 13% -> after 43% |
| PASS | match changed EQ / compressor / output |  |
| PASS | match result announced with quality % | Match complete. Match Quality 43% (before 13%). Key not changed (estimate A minor, confidence 42% — too low). |
| PASS | a match is one undo step |  |
| PASS | locked parameter untouched by match |  |
| PASS | analysed stats survive refresh (audio itself must be re-loaded) | ["-20.0 dB","15.5","-18.8","-21.3 dB","20.4","-21.4"] |
| PASS | after refresh, Match asks for audio again instead of faking |  |
| PASS | no console errors during the whole run | [] |

### Layout comparison notes
- Baseline: geometry of every element under `#app` recorded from the **unmodified** prototype (commit `e38dee1`) at 1100×760.
- Excluded from the position check, by design: the CSS-animated logo bars (size depends on animation time), `<option>` elements
  (the Scale select now has 10 options) and the preset list rows (there are 26 presets instead of 13). The first category header and
  rows of the preset list keep their exact original positions/sizes; the menu itself keeps x/y/width and grows to its existing CSS
  `max-height: 460px` (scrolls) because it has more rows.
- Text-only elements (stat values, knob value labels, preset label) are compared by row/height, not width, because their text changes with state.

## Westwood collection validation (measured)

Full method and tables: [`WESTWOOD-RESEARCH.md`](WESTWOOD-RESEARCH.md) §8 and Table E.

| Check | Result |
|---|---|
| Separation control: untuned dry vocals stay untuned after mix + separation | 33–36 % of frames within ±15 cents before and after (Westwood songs: 72–91 %) |
| Method control: genre baseline songs show no grid offset | 0–1 cents (Westwood: +46 to +51 cents on all 8 songs) |
| Presets vs own songs, test voice B (249 Hz): Westwood preset vs Trap Sing / old Westwood Emo / neutral | +3 to +11 / +1 to +8 / -2 to +3 points of Match Quality |
| Presets vs own songs, test voice A (106 Hz) | vs neutral +1 to +7.5; vs old Westwood Emo -2 to +6; vs Trap Sing -6 to +4.5 |
| Auto-Tune settings simulated on untuned input | 78–91 % in tune (songs: 72–91 %) |
| Gain staging (unit test 17) | every Westwood preset/variant within ±1.5 LU, peaks ≤ -1 dBFS |
| Full pipeline reproduced from scratch in a fresh folder (`fetch-and-separate.sh` → `derive.js` → `final-check.js`) | **Identical**: all 2,884 measured/derived values match the original run exactly (max difference 0); validation scores identical. One run hit a dropped download (curl error 18), so the script now retries downloads. |

## Match results on the bundled test vocals (measured)

| Reference → target | Match Quality before → after | Notes |
|---|---|---|
| `reference_samevoice` → `my_vocal` (same singer, processed) | 24 % → 59 % | Node, intensity 100 % |
| `reference` → `my_vocal` (different, much brighter voice) | 12–13 % → 42–43 % | Node and browser; EQ reached its ±9 dB match limit |

Key estimates on these files had 42–45 % confidence, so Match correctly **did not** change Key/Scale.

## Gain staging (Medium variants, `my_vocal` normalised to −20 LUFS)

`dL` = loudness change (LU), `peak` = output peak (dBFS), `avgGR` = average compressor gain reduction, `limAvg/limMax` = safety-limiter
gain reduction, `dSib` = sibilance change (dB, 5–10 kHz vs 0.2–5 kHz). The trims were calibrated on the average of two vocals, so a single
vocal lands within about ±1.3 LU.

```
my_vocal @-20 LUFS: peak 0.5 crest 20.4
default-match:medium         dL  -0.9 peak  -1.0 avgGR  3.4 limAvg 0.1 limMax 0.8 crest 19.4 dSib  -0.3
bright-pop:medium            dL  -1.3 peak  -1.0 avgGR  4.5 limAvg 0.1 limMax 0.2 crest 20.5 dSib   2.1
warm-ballad:medium           dL  -1.0 peak  -1.0 avgGR  3.5 limAvg 0.1 limMax 0.2 crest 20.2 dSib  -1.0
rap-hiphop:medium            dL  -1.0 peak  -1.5 avgGR  5.2 limAvg 0.0 limMax 0.0 crest 19.2 dSib  -0.1
broadcast-polish:medium      dL  -1.1 peak  -1.0 avgGR  4.8 limAvg 0.1 limMax 0.4 crest 19.8 dSib   0.5
lofi-texture:medium          dL  -0.4 peak  -1.0 avgGR  6.9 limAvg 0.1 limMax 0.3 crest 19.3 dSib  -7.0
slayr-rage:medium            dL  -1.0 peak  -1.7 avgGR  5.5 limAvg 0.0 limMax 0.0 crest 19.8 dSib   3.3
prettifun-plugg:medium       dL  -1.3 peak  -1.0 avgGR  4.0 limAvg 0.1 limMax 0.4 crest 20.5 dSib   2.1
chipmunk-lead:medium         dL  -1.0 peak  -1.0 avgGR  4.4 limAvg 0.2 limMax 0.8 crest 20.0 dSib   1.2
drill-rage:medium            dL  -1.3 peak  -1.9 avgGR  5.9 limAvg 0.0 limMax 0.0 crest 19.2 dSib  -0.2
plugg-bells:medium           dL  -1.1 peak  -1.0 avgGR  3.7 limAvg 0.1 limMax 0.5 crest 20.3 dSib   0.8
gritty-808-rage:medium       dL  -1.1 peak  -1.1 avgGR  7.7 limAvg 0.0 limMax 0.0 crest 20.3 dSib  -0.6
opium-dark:medium            dL  -0.8 peak  -1.0 avgGR  7.2 limAvg 0.0 limMax 0.1 crest 20.1 dSib  -1.0
plugg-ambient:medium         dL  -0.7 peak  -1.0 avgGR  3.2 limAvg 0.2 limMax 1.0 crest 19.8 dSib  -1.2
hyperpop-bright:medium       dL  -1.3 peak  -1.3 avgGR  5.5 limAvg 0.0 limMax 0.0 crest 20.1 dSib   3.0
jersey-club-cut:medium       dL  -1.2 peak  -1.9 avgGR  4.8 limAvg 0.0 limMax 0.0 crest 19.2 dSib   0.0
westwood-emo:medium          dL  -1.2 peak  -1.1 avgGR  5.2 limAvg 0.0 limMax 0.0 crest 19.8 dSib   1.2
westwood-rhythmic-dark:medium dL  -1.1 peak  -1.0 avgGR  4.4 limAvg 0.2 limMax 0.6 crest 19.6 dSib   0.5
westwood-polished-melody:medium dL  -1.1 peak  -1.0 avgGR  4.7 limAvg 0.2 limMax 0.6 crest 19.5 dSib   0.8
westwood-wide-ambient:medium dL  -0.9 peak  -1.0 avgGR  5.0 limAvg 0.0 limMax 0.0 crest 19.6 dSib   2.9
westwood-emotional:medium    dL  -0.9 peak  -1.0 avgGR  1.5 limAvg 0.2 limMax 0.8 crest 19.7 dSib   0.5
westwood-punch:medium        dL  -0.9 peak  -1.0 avgGR  5.2 limAvg 0.1 limMax 0.4 crest 19.6 dSib   1.1
phonk-grit:medium            dL  -0.6 peak  -1.0 avgGR  9.8 limAvg 0.2 limMax 0.8 crest 19.6 dSib  -2.0
reggaeton-auto:medium        dL  -0.9 peak  -1.0 avgGR  4.4 limAvg 0.3 limMax 1.1 crest 20.2 dSib   1.9
drill-dark:medium            dL  -0.9 peak  -1.1 avgGR  5.2 limAvg 0.0 limMax 0.0 crest 19.5 dSib  -0.9
trap-sing:medium             dL  -0.9 peak  -1.0 avgGR  4.8 limAvg 0.0 limMax 0.2 crest 20.3 dSib   1.1
```

Bright presets (SL4YER Rage, Hyperpop Bright, Prettifun, Bright Pop) raise sibilance by 2–3 dB on purpose (air boost); their de-essers
are set higher (40–60 %) to keep it controlled. Lo-Fi and Phonk lower it (band-limited by design).

## Not tested / not testable here
- Listening tests (no audio playback in this environment; no human listening).
- Pitch/formant/auto-tune audio (not rendered in the prototype).
- Browsers other than Chromium; touch input; screen readers (only `aria-*` attributes and the live region text were checked).
- Very long files (> 60 s are truncated for analysis) and unusual sample rates beyond what the decoder provides.
