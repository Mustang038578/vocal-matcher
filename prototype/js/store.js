/* ============================================================
   VOCAL MATCHER v2 — State store
   ------------------------------------------------------------
   Single source of truth for every parameter, plus:
   locks, undo/redo (with gesture coalescing), A/B/C/D slots,
   named snapshots, favorites, recents, user presets, module
   copy/paste, global bypass, match history, preset versioning,
   localStorage persistence and legacy-preset migration.
   No DOM access in this file.
   ============================================================ */
(function (root) {
  'use strict';
  const VM = root.VM = root.VM || {};
  const P = VM.params || (typeof require !== 'undefined' ? require('./params.js') : null);

  const STORAGE_KEY = 'vocalmatcher.v2';
  const STATE_SCHEMA = 1;
  const UNDO_LIMIT = 100;
  const COALESCE_MS = 600;
  const RECENTS_LIMIT = 10;
  const HISTORY_LIMIT = 20;
  const SLOTS = ['A', 'B', 'C', 'D'];
  /** Params that are never written by undo snapshots of "sound" (session-level controls). */
  const NON_UNDO = new Set(['global.bypass']);

  const clone = (o) => JSON.parse(JSON.stringify(o));
  const sameParams = (a, b) => Object.keys(a).every((k) => a[k] === b[k]);

  /* ---------------- legacy preset migration ---------------- */
  /** Card knob of each legacy module -> v2 param (see params.UI_MAP.card). */
  function migrateLegacyPreset(lp) {
    const params = {};
    const card = P.UI_MAP.card;
    Object.entries(lp.drawers || {}).forEach(([legacyId, v]) => {
      const id = P.LEGACY_DRAWER_IDS[legacyId];
      if (!id) return;
      // v1 presets used autoRetune as a "speed %" (95 = hard tune) although the knob said ms.
      // Convert to real retune time in ms (0 = instant).
      params[id] = legacyId === 'autoRetune' ? 100 - v : v;
    });
    Object.entries(lp.modules || {}).forEach(([mod, m]) => {
      if (card[mod] && typeof m.value === 'number') params[card[mod]] = m.value; // card value wins over drawer duplicate
      if (P.has(mod + '.on')) params[mod + '.on'] = !m.bypassed;
    });
    if (typeof lp.bitMode === 'boolean') params['shifter.bitMode'] = lp.bitMode;
    if (lp.key) params['autotune.key'] = lp.key;
    if (lp.scale) params['autotune.scale'] = P.sanitize('autotune.scale', lp.scale);
    Object.keys(params).forEach((id) => { params[id] = P.sanitize(id, params[id]); });
    return {
      id: 'legacy:' + String(lp.name || 'preset').toLowerCase().replace(/[^a-z0-9]+/g, '-'),
      name: lp.name || 'Imported Preset', category: lp.category || 'User', version: 1,
      schema: P.PARAM_SCHEMA_VERSION, params, migratedFrom: 'v1',
    };
  }

  /* ---------------- store ---------------- */
  function createStore(opts) {
    const o = Object.assign({ storage: null, presets: null, now: () => Date.now(), saveDelay: 250 }, opts || {});
    const listeners = new Set();

    const st = {
      params: P.defaults(),
      locks: new Set(),
      preset: { id: null, name: 'Default Match', version: null, dirty: false },
      slots: { A: null, B: null, C: null, D: null },
      activeSlot: 'A',
      named: [],          // [{ name, params, at }]
      favorites: [],      // preset ids
      recents: [],        // preset ids, newest first
      userPresets: [],    // [{ id, name, category, version, schema, params, createdAt, updatedAt, description }]
      matchHistory: [],   // [{ at, ref, target, before, after, quality, applied, prevParams }]
      clipboard: null,    // { module, params }
    };
    const undoStack = [];
    const redoStack = [];
    let gesture = null;            // { before }
    let lastCoalesce = null;       // { id, at }
    let saveTimer = null;

    /* ---- events ---- */
    function emit(type, detail) { listeners.forEach((fn) => { try { fn(type, detail || {}); } catch (e) { if (root.console) console.error(e); } }); }
    function subscribe(fn) { listeners.add(fn); return () => listeners.delete(fn); }

    /* ---- undo ---- */
    function soundState() {
      const p = {};
      Object.keys(st.params).forEach((k) => { if (!NON_UNDO.has(k)) p[k] = st.params[k]; });
      return { params: p, preset: Object.assign({}, st.preset) };
    }
    function pushUndo(before) {
      undoStack.push(before);
      if (undoStack.length > UNDO_LIMIT) undoStack.shift();
      redoStack.length = 0;
    }
    function restoreSound(s) {
      Object.assign(st.params, s.params);
      st.preset = Object.assign({}, s.preset);
    }
    function undo() {
      endGesture();
      if (!undoStack.length) return false;
      redoStack.push(soundState());
      restoreSound(undoStack.pop());
      lastCoalesce = null;
      changed('undo', { all: true });
      return true;
    }
    function redo() {
      endGesture();
      if (!redoStack.length) return false;
      undoStack.push(soundState());
      restoreSound(redoStack.pop());
      lastCoalesce = null;
      changed('redo', { all: true });
      return true;
    }
    /** Start a continuous edit (knob drag); all sets until endGesture() become one undo step. */
    function beginGesture() { if (!gesture) gesture = { before: soundState() }; }
    function endGesture() {
      if (!gesture) return;
      const g = gesture; gesture = null;
      if (!sameParams(g.before.params, soundState().params)) pushUndo(g.before);
    }

    /* ---- core set ---- */
    function changed(source, detail) {
      emit('change', Object.assign({ source }, detail));
      scheduleSave();
    }

    /**
     * Set one parameter. opts: { undo: true, coalesce: false, markDirty: true, source }
     * Locks do NOT block direct user edits (a lock protects against presets / match, not the user's hand).
     */
    function set(id, value, opts) {
      const so = Object.assign({ undo: true, coalesce: false, markDirty: true, source: 'user' }, opts || {});
      if (!P.has(id)) throw new Error('Unknown parameter: ' + id);
      const v = P.sanitize(id, value);
      if (st.params[id] === v) return v;
      if (so.undo && !gesture && !NON_UNDO.has(id)) {
        const t = o.now();
        const merge = so.coalesce && lastCoalesce && lastCoalesce.id === id && t - lastCoalesce.at < COALESCE_MS;
        if (!merge) pushUndo(soundState());
        lastCoalesce = so.coalesce ? { id, at: t } : null;
      }
      st.params[id] = v;
      if (so.markDirty && P.def(id).preset) st.preset.dirty = true;
      changed(so.source, { ids: [id] });
      return v;
    }

    /**
     * Set many parameters at once as ONE undo step.
     * opts: { respectLocks: false, skipNonPreset: false, skipSongDependent: false, markDirty, source }
     * Returns { applied: [ids], skippedLocked: [ids] }.
     */
    function setMany(values, opts) {
      const so = Object.assign({ respectLocks: false, skipNonPreset: false, skipSongDependent: false, markDirty: true, source: 'bulk', undo: true }, opts || {});
      endGesture();
      const before = soundState();
      const applied = [], skippedLocked = [];
      Object.entries(values || {}).forEach(([id, value]) => {
        if (!P.has(id)) return;
        const d = P.def(id);
        if (so.skipNonPreset && !d.preset) return;
        if (so.skipSongDependent && d.songDependent) return;
        if (so.respectLocks && st.locks.has(id)) { skippedLocked.push(id); return; }
        const v = P.sanitize(id, value);
        if (st.params[id] !== v) { st.params[id] = v; applied.push(id); }
      });
      if (applied.length && so.undo) pushUndo(before);
      lastCoalesce = null;
      if (so.markDirty && applied.some((id) => P.def(id).preset)) st.preset.dirty = true;
      if (applied.length || so.forceEmit) changed(so.source, { ids: applied });
      return { applied, skippedLocked };
    }

    const get = (id) => st.params[id];
    const getAll = () => Object.assign({}, st.params);

    /* ---- locks ---- */
    function lock(id, on) {
      const ids = P.has(id) ? [id] : P.moduleParams(id); // lock('eq') locks the whole module
      if (!ids.length) throw new Error('Unknown parameter or module: ' + id);
      ids.forEach((i) => { if (on === false) st.locks.delete(i); else st.locks.add(i); });
      emit('locks', { ids }); scheduleSave();
    }
    const unlock = (id) => lock(id, false);
    const isLocked = (id) => st.locks.has(id);
    const lockedIds = () => Array.from(st.locks);
    function clearLocks() { st.locks.clear(); emit('locks', {}); scheduleSave(); }

    /* ---- presets ---- */
    function findPreset(id) {
      const u = st.userPresets.find((p) => p.id === id);
      if (u) return u;
      return o.presets && o.presets.get ? o.presets.get(id) : null;
    }
    /**
     * Load a preset (object or id). Locked params, non-preset params (intensity, bypass, tempo)
     * and song-dependent params (key/scale/custom scale) are left alone unless opts.applyKey.
     * Params a preset does not list fall back to their DEFAULT (no leftovers from the previous preset).
     */
    function loadPreset(presetOrId, opts) {
      const so = Object.assign({ applyKey: false }, opts || {});
      const p = typeof presetOrId === 'string' ? findPreset(presetOrId) : presetOrId;
      if (!p) throw new Error('Preset not found: ' + presetOrId);
      const full = Object.assign(P.defaults((d) => d.preset && !d.songDependent), p.params || {});
      if (so.applyKey && p.params) {
        ['autotune.key', 'autotune.scale', 'autotune.customScale'].forEach((k) => { if (k in p.params) full[k] = p.params[k]; });
      }
      const res = setMany(full, { respectLocks: true, skipNonPreset: true, skipSongDependent: !so.applyKey, markDirty: false, source: 'preset', forceEmit: true });
      // A preset load is one undo step even if nothing changed numerically except the preset identity.
      st.preset = { id: p.id || null, name: p.name, version: p.version || 1, dirty: false };
      if (p.id) {
        st.recents = [p.id].concat(st.recents.filter((r) => r !== p.id)).slice(0, RECENTS_LIMIT);
      }
      changed('preset', { preset: p.id, skippedLocked: res.skippedLocked });
      return res;
    }
    /** Is the loaded preset older than the library's current version of it? */
    function presetOutdated() {
      if (!st.preset.id) return false;
      const lib = findPreset(st.preset.id);
      return !!(lib && lib.version && st.preset.version && lib.version > st.preset.version);
    }

    function toggleFavorite(id) {
      const i = st.favorites.indexOf(id);
      if (i >= 0) st.favorites.splice(i, 1); else st.favorites.push(id);
      emit('favorites', { id }); scheduleSave();
      return i < 0;
    }
    const isFavorite = (id) => st.favorites.includes(id);

    /** Save the current params as a user preset. Same name -> new version of that preset. */
    function saveUserPreset(name, extra) {
      const nm = String(name || '').trim();
      if (!nm) throw new Error('Preset name required');
      const params = {};
      P.presetParamIds().forEach((id) => { params[id] = st.params[id]; });
      const t = o.now();
      let up = st.userPresets.find((p) => p.name.toLowerCase() === nm.toLowerCase());
      if (up) {
        up.params = params; up.version += 1; up.updatedAt = t; up.schema = P.PARAM_SCHEMA_VERSION;
        if (extra) Object.assign(up, extra, { id: up.id, version: up.version });
      } else {
        up = Object.assign({ id: 'user:' + t.toString(36) + ':' + nm.toLowerCase().replace(/[^a-z0-9]+/g, '-'),
          name: nm, category: 'User', version: 1, schema: P.PARAM_SCHEMA_VERSION, params, createdAt: t, updatedAt: t,
          description: '' }, extra || {});
        st.userPresets.push(up);
      }
      st.preset = { id: up.id, name: up.name, version: up.version, dirty: false };
      emit('userPresets', { id: up.id }); changed('savePreset', {});
      return clone(up);
    }
    function deleteUserPreset(id) {
      const n = st.userPresets.length;
      st.userPresets = st.userPresets.filter((p) => p.id !== id);
      st.favorites = st.favorites.filter((f) => f !== id);
      st.recents = st.recents.filter((f) => f !== id);
      if (st.userPresets.length !== n) { emit('userPresets', { id }); scheduleSave(); return true; }
      return false;
    }
    /** Import a preset object (v2 or legacy v1 format) as a user preset. */
    function importPreset(obj) {
      const p = obj && obj.modules ? migrateLegacyPreset(obj) : obj;
      if (!p || !p.params) throw new Error('Not a preset');
      const params = {};
      Object.entries(p.params).forEach(([k, v]) => { if (P.has(k)) params[k] = P.sanitize(k, v); });
      const t = o.now();
      const up = { id: 'user:' + t.toString(36) + ':' + String(p.name || 'import').toLowerCase().replace(/[^a-z0-9]+/g, '-'),
        name: p.name || 'Imported', category: 'User', version: 1, schema: P.PARAM_SCHEMA_VERSION, params,
        createdAt: t, updatedAt: t, description: p.description || '' };
      st.userPresets.push(up);
      emit('userPresets', { id: up.id }); scheduleSave();
      return clone(up);
    }
    function exportPreset() {
      const params = {};
      P.presetParamIds().forEach((id) => { params[id] = st.params[id]; });
      return { name: st.preset.name, schema: P.PARAM_SCHEMA_VERSION, version: st.preset.version || 1, params };
    }

    /* ---- slots (A/B/C/D) & named snapshots — these restore EVERYTHING and ignore locks ---- */
    function snapshotParams() { return Object.assign({}, st.params); }
    function snapshotFull() { return { params: snapshotParams(), preset: Object.assign({}, st.preset) }; }
    function storeSlot(slot) {
      if (!SLOTS.includes(slot)) throw new Error('Bad slot ' + slot);
      st.slots[slot] = snapshotFull(); emit('slots', { slot }); scheduleSave();
    }
    function recallSlot(slot) {
      if (!SLOTS.includes(slot)) throw new Error('Bad slot ' + slot);
      const s = st.slots[slot];
      if (!s) return false;
      const keep = { 'global.bypass': st.params['global.bypass'], 'global.intensity': st.params['global.intensity'] };
      setMany(Object.assign({}, s.params, keep), { respectLocks: false, markDirty: false, source: 'slot', forceEmit: true });
      st.preset = Object.assign({}, s.preset);
      changed('slot', { slot });
      return true;
    }
    /** A/B toggle semantics of the original prototype: save current into the active slot, then load the target. */
    function switchSlot(slot) {
      if (!SLOTS.includes(slot)) throw new Error('Bad slot ' + slot);
      if (slot === st.activeSlot) return false;
      storeSlot(st.activeSlot);
      st.activeSlot = slot;
      if (!st.slots[slot]) storeSlot(slot); else recallSlot(slot);
      emit('activeSlot', { slot }); scheduleSave();
      return true;
    }
    function saveNamed(name) {
      const nm = String(name || '').trim();
      if (!nm) throw new Error('Snapshot name required');
      const s = Object.assign({ name: nm, at: o.now() }, snapshotFull());
      const i = st.named.findIndex((n) => n.name === nm);
      if (i >= 0) st.named[i] = s; else st.named.push(s);
      emit('named', { name: nm }); scheduleSave();
    }
    function recallNamed(name) {
      const s = st.named.find((n) => n.name === name);
      if (!s) return false;
      const keep = { 'global.bypass': st.params['global.bypass'], 'global.intensity': st.params['global.intensity'] };
      setMany(Object.assign({}, s.params, keep), { markDirty: false, source: 'named', forceEmit: true });
      st.preset = Object.assign({}, s.preset);
      changed('named', { name });
      return true;
    }
    function deleteNamed(name) {
      const n = st.named.length;
      st.named = st.named.filter((s) => s.name !== name);
      if (n !== st.named.length) { emit('named', { name }); scheduleSave(); return true; }
      return false;
    }

    /* ---- module copy / paste ---- */
    function copyModule(mod) {
      const ids = P.moduleParams(mod).filter((id) => P.def(id).preset);
      if (!ids.length) throw new Error('Unknown module ' + mod);
      const params = {};
      ids.forEach((id) => { params[id.slice(mod.length + 1)] = st.params[id]; });
      st.clipboard = { module: mod, params };
      emit('clipboard', { module: mod });
      return clone(st.clipboard);
    }
    /** Paste into the same module (or a module with the same param names). Respects locks. */
    function pasteModule(mod) {
      if (!st.clipboard) return null;
      const target = mod || st.clipboard.module;
      const vals = {};
      Object.entries(st.clipboard.params).forEach(([k, v]) => {
        const id = target + '.' + k;
        if (P.has(id) && !P.def(id).songDependent) vals[id] = v;
      });
      return setMany(vals, { respectLocks: true, source: 'paste' });
    }

    /* ---- global bypass ---- */
    function setBypass(on) { return set('global.bypass', !!on, { undo: false, markDirty: false, source: 'bypass' }); }

    /* ---- match history ---- */
    function addMatch(entry) {
      const e = Object.assign({ at: o.now() }, entry);
      st.matchHistory.unshift(e);
      st.matchHistory = st.matchHistory.slice(0, HISTORY_LIMIT);
      emit('matchHistory', {}); scheduleSave();
      return e;
    }
    function restoreMatch(index, which) {
      const e = st.matchHistory[index];
      if (!e) return false;
      const params = which === 'before' ? e.prevParams : e.params;
      if (!params) return false;
      setMany(params, { respectLocks: true, skipNonPreset: true, source: 'matchRestore' });
      return true;
    }

    /* ---- persistence ---- */
    function serialize() {
      return {
        schema: STATE_SCHEMA, paramSchema: P.PARAM_SCHEMA_VERSION, savedAt: o.now(),
        params: st.params, locks: Array.from(st.locks), preset: st.preset,
        slots: st.slots, activeSlot: st.activeSlot, named: st.named,
        favorites: st.favorites, recents: st.recents, userPresets: st.userPresets,
        matchHistory: st.matchHistory,
      };
    }
    function cleanParams(src) {
      const out = {};
      Object.entries(src || {}).forEach(([k, v]) => { if (P.has(k)) out[k] = P.sanitize(k, v); });
      return out;
    }
    /** Restore from a serialized object. Unknown params are dropped, missing ones take defaults. */
    function hydrate(data) {
      if (!data || typeof data !== 'object' || typeof data.schema !== 'number') return false;
      if (data.schema > STATE_SCHEMA) return false; // written by a newer version; do not clobber
      st.params = Object.assign(P.defaults(), cleanParams(data.params));
      st.locks = new Set((data.locks || []).filter((id) => P.has(id)));
      st.preset = Object.assign({ id: null, name: 'Default Match', version: null, dirty: false }, data.preset || {});
      SLOTS.forEach((s) => {
        const v = data.slots && data.slots[s];
        st.slots[s] = v && v.params ? { params: Object.assign(P.defaults(), cleanParams(v.params)), preset: v.preset || {} } : null;
      });
      st.activeSlot = SLOTS.includes(data.activeSlot) ? data.activeSlot : 'A';
      st.named = (data.named || []).filter((n) => n && n.name && n.params)
        .map((n) => ({ name: n.name, at: n.at, preset: n.preset || {}, params: Object.assign(P.defaults(), cleanParams(n.params)) }));
      st.favorites = (data.favorites || []).filter((x) => typeof x === 'string');
      st.recents = (data.recents || []).filter((x) => typeof x === 'string').slice(0, RECENTS_LIMIT);
      st.userPresets = (data.userPresets || []).filter((p) => p && p.id && p.params)
        .map((p) => Object.assign({}, p, { params: cleanParams(p.params), schema: P.PARAM_SCHEMA_VERSION }));
      st.matchHistory = (data.matchHistory || []).slice(0, HISTORY_LIMIT);
      undoStack.length = 0; redoStack.length = 0;
      emit('change', { source: 'hydrate', all: true });
      return true;
    }
    function scheduleSave() {
      if (!o.storage) return;
      if (saveTimer) clearTimeout(saveTimer);
      saveTimer = setTimeout(flush, o.saveDelay);
    }
    function flush() {
      if (saveTimer) { clearTimeout(saveTimer); saveTimer = null; }
      if (!o.storage) return false;
      try { o.storage.setItem(STORAGE_KEY, JSON.stringify(serialize())); return true; }
      catch (e) { emit('saveError', { error: String(e) }); return false; }
    }
    function loadFromStorage() {
      if (!o.storage) return false;
      let raw = null;
      try { raw = o.storage.getItem(STORAGE_KEY); } catch (e) { return false; }
      if (!raw) return false;
      try { return hydrate(JSON.parse(raw)); } catch (e) { emit('loadError', { error: String(e) }); return false; }
    }
    function resetAll() {
      st.params = P.defaults(); st.locks.clear();
      st.preset = { id: null, name: 'Default Match', version: null, dirty: false };
      SLOTS.forEach((s) => { st.slots[s] = null; });
      st.activeSlot = 'A'; st.named = []; st.matchHistory = []; st.clipboard = null;
      undoStack.length = 0; redoStack.length = 0;
      changed('reset', { all: true });
    }

    return {
      STORAGE_KEY, SLOTS,
      subscribe, get, getAll, set, setMany, beginGesture, endGesture,
      undo, redo, canUndo: () => undoStack.length > 0, canRedo: () => redoStack.length > 0,
      lock, unlock, isLocked, lockedIds, clearLocks,
      loadPreset, presetOutdated, findPreset, toggleFavorite, isFavorite,
      saveUserPreset, deleteUserPreset, importPreset, exportPreset,
      storeSlot, recallSlot, switchSlot, saveNamed, recallNamed, deleteNamed,
      copyModule, pasteModule, setBypass, addMatch, restoreMatch,
      serialize, hydrate, flush, loadFromStorage, resetAll,
      get preset() { return Object.assign({}, st.preset); },
      get activeSlot() { return st.activeSlot; },
      get slots() { return clone(st.slots); },
      get named() { return st.named.map((n) => ({ name: n.name, at: n.at })); },
      get favorites() { return st.favorites.slice(); },
      get recents() { return st.recents.slice(); },
      get userPresets() { return clone(st.userPresets); },
      get matchHistory() { return clone(st.matchHistory); },
      get clipboard() { return st.clipboard ? clone(st.clipboard) : null; },
    };
  }

  VM.store = { createStore, migrateLegacyPreset, STORAGE_KEY, STATE_SCHEMA };
  if (typeof module !== 'undefined' && module.exports) module.exports = VM.store;
})(typeof window !== 'undefined' ? window : globalThis);
