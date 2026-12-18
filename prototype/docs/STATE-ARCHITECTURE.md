# Vocal Matcher V2 — State Architecture

## Files and responsibilities

| File | Role | DOM? |
|---|---|---|
| `js/params.js` | **Central parameter definitions** (id, module, label, type, range, default, unit, format, UI binding, preset/song flags) + `sanitize()` + the UI map (which control edits which param) + legacy id map. | no |
| `js/scales.js` | Keys, scales (Major, Minor, Chromatic, Dorian, Phrygian, Major/Minor Pentatonic, Blues, Arabic/double-harmonic, Custom 12-note mask), pitch quantisation, pitch-correction curve (retune, humanize, vibrato, transition), key estimation. | no |
| `js/dsp.js` | Offline audio chain (EQ, de-esser, compressor, saturator, 8-bit, doubler, chorus, delay, reverb, width, output, safety limiter). | no |
| `js/analysis.js` | Real measurements: spectrum, RMS, crest, BS.1770 LUFS, centroid, sibilance, dynamics, ambience estimate, pitch track + key estimate; browser file decoding. | no (uses `OfflineAudioContext` only to decode) |
| `js/match.js` | Closed-loop match engine and the Match Quality score. | no |
| `js/presets.js` | **Central preset database** (26 presets × 3 variants, documentation fields, calibrated output trims). | no |
| `js/store.js` | **Single source of truth** for state + undo/redo + locks + snapshots + persistence. | no |
| `app.js` | UI only: builds the original markup, renders from the store, forwards input to the store. | yes |

All modules are classic scripts that attach to `window.VM` (works from `file://`, no build step, no dependencies) and also export via
CommonJS so the same code runs in Node for tests.

## Data flow

```
 user input (knob / switch / select / slider / A-B / menu / Load / Match / keys)
        │
        ▼
   app.js handlers ──► store.set / setMany / loadPreset / switchSlot / undo ...
                              │  (sanitize via params.js, push undo, mark dirty)
                              ▼
                         store state ──► emit('change') ──► app.js queueSync() ──► render (1× per frame)
                              │
                              └──► debounced save (250 ms) ──► localStorage["vocalmatcher.v2"]
```

The UI never keeps its own copy of a value. The card knob and the drawer knob that show the same parameter (e.g. EQ card = drawer
"Mid" = `eq.midGain`) are both views of one store entry — the old prototype kept them as two separate numbers.

## Parameter state

`store.getAll()` returns every parameter (`params.ids()`; currently 75). Categories:

- **Preset parameters** (`preset: true`) — saved in presets, restored by preset loads.
- **Song-dependent** (`autotune.key`, `autotune.scale`, `autotune.customScale`, `global.tempo`) — never changed by a preset load
  (`loadPreset(p, { applyKey: true })` can opt in). Match may set key/scale from the reference (only at ≥ 60 % confidence and if not locked).
- **Session** (`global.intensity`, `global.bypass`) — not part of presets; bypass is not part of undo.

Every write goes through `params.sanitize()` (clamp, round integers, snap choices such as bit depth 6 → 8, reject unknown values),
so no `NaN`, out-of-range or unknown values can enter the state, a preset or storage.

## Presets

- `loadPreset(idOrObject)`: starts from the preset's **complete** parameter set (missing values fall back to defaults — nothing is
  left over from the previous preset), skips **locked** params, skips song-dependent params, is **one undo step**, updates recents.
- Variants: `VM.presets.get(id, 'natural' | 'medium' | 'aggressive')` or id `"trap-sing:aggressive"`. The menu lists base presets;
  variants are reachable via `VM.app.loadVariant(id, variant)` until a variant control exists in the UI.
- **Versioning**: each preset has `version`; the store records `{ id, name, version }` of the loaded preset;
  `store.presetOutdated()` tells whether the library now has a newer version. User presets get `version += 1` on each save with the same name.
- **User presets**: `saveUserPreset(name)`, `deleteUserPreset(id)`, `importPreset(obj)` (accepts v2 objects or legacy v1 objects),
  `exportPreset()`. They appear in the menu under "User".
- **Favorites / recents**: `toggleFavorite(id)`, `isFavorite(id)`, `store.favorites`, `store.recents` (10 most recent).
- **Search**: `VM.presets.search(text)` (name, category, identity, use case, description, artist).
- **Legacy compatibility**: `VM.store.migrateLegacyPreset(v1)` converts the original prototype's format
  (`{modules:{id:{value,bypassed}}, drawers:{eqLow…}, key, scale, bitMode}`). The v1 `autoRetune` value was used as a "speed %"
  (95 = hard) although its knob said "ms"; migration converts it to real milliseconds (`100 − v`). `applyPreset()` accepts v1 objects directly.

## Locks

`lock(id)` / `unlock(id)`; `lock('eq')` locks every parameter of a module. Locks protect against **preset loads, Match, module paste
and match-history restore**. They do not block the user's own direct edits, and A/B/C/D and named snapshots restore everything
(a snapshot is an exact recall). Locks persist.

## Undo / redo

- Every undoable change pushes a full "sound state" (params + loaded-preset identity) onto a 100-entry stack; redo is cleared on new edits.
- Knob drags are one step (`beginGesture`/`endGesture`); wheel/arrow-key edits to the same parameter within 600 ms coalesce.
- Preset loads, Match, paste and snapshot recalls are single steps. Global bypass and intensity are not undoable.
- Keyboard: **Ctrl/Cmd+Z** undo, **Ctrl/Cmd+Shift+Z** or **Ctrl+Y** redo (ignored while a form field has focus).

## Snapshots

- **A/B/C/D slots**: the existing A/B buttons keep the original semantics (store current into the active slot, recall the target).
  C and D via `store.switchSlot('C')`, `storeSlot`, `recallSlot`.
- **Named snapshots**: `saveNamed(name)`, `recallNamed(name)`, `deleteNamed(name)`, `store.named`.
- Snapshot recall keeps the current bypass and intensity.

## Module copy / paste

`copyModule('eq')` copies the module's preset parameters; `pasteModule('eq')` pastes into the same module (respects locks, one undo step).

## Match history

Each Match stores `{ at, ref, target, before, after, parts, intensity, keyApplied, keyEstimate, prevParams, params, skippedLocked }`
(20 most recent, persisted). `restoreMatch(i, 'before' | 'after')` returns to either side.

## Persistence

- Key `vocalmatcher.v2` (state schema 1, parameter schema 2): params, locks, loaded preset, A–D slots, active slot, named snapshots,
  favorites, recents, user presets, match history. Saved 250 ms after the last change and on `pagehide`/`beforeunload`.
- Key `vocalmatcher.v2.analysis`: summary of the last analysed reference/target (stats, display spectrum, key estimate) so the cards
  survive a refresh. **Audio is not stored**; Match asks for the files again after a refresh.
- Loading validates everything: corrupt JSON or data written by a newer schema is ignored (the app starts clean instead of crashing);
  unknown parameters are dropped; missing ones take defaults; values are sanitised.
- If `localStorage` is unavailable (some private modes / `file://` policies) the app runs without persistence.

## Public API (features without visible controls)

`window.VM.app`:

```js
VM.app.store                 // full store API (see js/store.js)
VM.app.applyPreset(idOrObj)  // v2 id/object or legacy v1 object
VM.app.loadVariant('trap-sing', 'aggressive')
VM.app.lock('comp.ratio'); VM.app.unlock('comp.ratio'); VM.app.lock('eq')
VM.app.undo(); VM.app.redo()
VM.app.snapshot('C'); VM.app.recall('C')
VM.app.store.saveNamed('verse'); VM.app.store.recallNamed('verse')
VM.app.store.copyModule('eq'); VM.app.store.pasteModule('eq')
VM.app.bypass(true)
VM.app.store.saveUserPreset('My Verse'); VM.app.store.toggleFavorite('trap-sing')
VM.app.store.matchHistory; VM.app.store.restoreMatch(0, 'before')
VM.app.session.features      // last analysis results (reference / target)
```

`window.__VOCAL_MATCHER__` (the original prototype's handle) still exists with `applyPreset`, `presets`, `spectra` and a read-only
`AppState` view, so existing scripts that used it keep working.
