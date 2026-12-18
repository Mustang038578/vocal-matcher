# Vocal Matcher V2 (browser prototype) — Limitations

Honest list of what is **not** real, not finished or not verified. "Real" below means: computed from the actual audio, and covered by tests.

## Real vs. simulated — summary

| Feature | Status |
|---|---|
| File loading (Load buttons) | **Real** — decodes the file in the browser (`decodeAudioData`; WAV/MP3/FLAC/OGG/M4A depending on the browser). |
| RMS, crest, LUFS, spectrum, centroid, sibilance, dynamics | **Real measurements**. LUFS is BS.1770-4 gated loudness (matches ffmpeg `ebur128` on the test file: −18.8 LUFS). Only the first 60 s of a file is analysed. |
| Spectrum display | **Real** once a file is loaded (56 log bands, 20 Hz–20 kHz, 60 dB range). **Before a file is loaded the original idle animation is shown — it is decorative, not a measurement.** |
| Key detection | **Estimate** (Krumhansl–Kessler correlation on a YIN pitch track) with a confidence %. On the test vocals confidence was 42–45 %, i.e. *not reliable*, so Match did not change the key. Relative major/minor are often confused. |
| Ambience/reverb estimate | **Rough estimate** from level-decay rates; used only to add reverb, never to remove room sound. |
| Match | **Real closed loop**: proposes EQ/de-ess/comp/reverb/output, renders your vocal through the JS chain, re-measures, refines (4 passes). |
| Match Quality % | **Measured** distance between the reference and *your vocal rendered through the matched chain* (tonal balance, centroid, sibilance, crest, dynamics, loudness). It does not include pitch/formant/auto-tune (not rendered) and is not a perceptual/listening score. |
| EQ, de-esser, compressor, saturator, 8-bit, doubler, chorus, delay, reverb, width, output, safety limiter | **Real DSP** in `js/dsp.js` (used by Match and tests). |
| **Live playback / monitoring** | **Not implemented.** There is no audio output in the browser prototype; the DSP renders offline for analysis only. |
| **Auto-Tune (pitch correction)** | **Logic only.** `scales.js` computes the corrected pitch curve (key/scale, retune, humanize, vibrato, transition, custom scale) and is unit-tested, but no audio is re-pitched. |
| **Pitch shift, formant shift, glide, wobble** | **Parameters only**, not rendered (needs a PSOLA/phase-vocoder engine — the JUCE plugin is the place for it). |
| Formant preservation | Parameter only (same reason). |

## Other limitations

- **Artist presets are not the artists' chains.** Factory/Underground presets are interpretations of traits described in written sources; no audio was
  used, and every source was read through search-result summaries (full pages were blocked in the research environment).
  Quotes should be checked against the original pages before being shown to users (see `RESEARCH-NOTES.md` → Open items).
- **Westwood collection — measured, but from 30-second previews.** The artist is confirmed (Spotify `3ROUUVgC0l5pYp3wLQQ05v`), and the six
  presets are built from measurements of separated vocals in the official previews, compared with a 7-song genre baseline. Limits:
  only the preview section of each song; separated (not isolated) vocals that include doubles / harmonies / features; no listening, lyrics
  or credits; not the artist's real chain. Details: `WESTWOOD-RESEARCH.md` §9.
- **No reference-pitch (A = 440 Hz) control for Auto-Tune.** All 8 Westwood references sit ~48 cents off the A = 440 grid. To tune along
  with a beat tuned that way, the plugin would need a calibration parameter (not added: it needs a UI control).
- **Output calibration uses two test vocals** (one voice) normalised to −20 LUFS. Other voices/levels will land within a few LU,
  not exactly at unity. A very peaky vocal will make the safety limiter work harder (up to ~5 dB on single transients in tests).
- **Match EQ is 3 bands + HPF**, limited to ±9 dB: very different voices (e.g. a dark male vocal vs. a bright female reference) cannot
  be matched closely — on the test pair Match Quality went 13 % → 43 %. Same-voice match: 24 % → 59 %.
- **No look-ahead de-essing, no multiband compression, no true-peak (inter-sample) limiting** — sample-peak ceiling only.
- **Tempo** (`global.tempo`, used for delay sync) has no visible control yet; default 140 BPM. Set it via `VM.app.store.set('global.tempo', 95)`.
- **Features without visible controls** (by the "do not change the UI" rule): locks, C/D slots, named snapshots, variants,
  favorites, user-preset save, copy/paste, global bypass, custom scale, match history, tempo — available through `VM.app` and documented
  in `STATE-ARCHITECTURE.md`. The Settings and Info buttons still have no function (as in the original).
- **Existing visual issues kept** (UI frozen): the knob arc (radius 36 inside a 48-unit viewBox) overlaps the value labels;
  the Auto-Tune knob overlaps the Scale selector.
- Scale option labels are shortened ("Maj Pent", "Min Pent", "Arabic") because the select has a fixed width.
- Audio is not persisted across refresh (only the analysis summary); re-load the files before pressing Match.
- Analysis runs on the main thread: a 60 s file takes ~0.4 s, a Match ~3–4 s on the test machine; the UI animation can stutter briefly.
- Not tested in Safari/Firefox (Chromium only), not tested on mobile/touch devices.
