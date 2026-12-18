# Westwood analysis tools

These scripts reproduce the measurements behind the Westwood preset collection. Method and results are in [`../../docs/WESTWOOD-RESEARCH.md`](../../docs/WESTWOOD-RESEARCH.md).

| Script | Does |
|---|---|
| `fetch-and-separate.sh` | Fetches the official 30-s previews (8 Westwood songs and 7 genre-baseline songs) through the public iTunes API. Separates the vocals, builds the separation controls and runs `measure.js`. |
| `measure.js` | The prototype's analyser (`js/analysis.js`) plus tuning, stereo, grit, echo and vocal-vs-beat measurements. Outputs JSON. |
| `derive.js` | Match engine (Westwood vs baseline), Auto-Tune fit and width fit. Writes `derived.json`. |
| `final-check.js` | Scores the stored presets against their songs and checks their Auto-Tune settings. Writes `final-check.json`. |

```bash
cd prototype
bash tests/make-fixtures.sh              # dry test vocals (needed for the controls and fits)
./tools/westwood/fetch-and-separate.sh   # about 10 min on 4 CPU cores; downloads a 64 MB separation model and a Python environment on first run
node tools/westwood/derive.js            # about 4 min
node tools/westwood/final-check.js       # about 1 min
```

The audio files are written to `prototype/.westwood-work/` (change this with `WW_DIR`). That folder is git-ignored. **Do not commit or redistribute the previews.** Network access needed: `itunes.apple.com`, `audio-ssl.itunes.apple.com`, GitHub (model download) and PyPI.
