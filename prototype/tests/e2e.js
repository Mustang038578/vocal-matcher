/* End-to-end browser test (Playwright + the preinstalled Chromium).
 * Usage: node tests/e2e.js [baselineGeometry.json]
 * Loads index.html from file://, drives the real UI and checks store state, persistence,
 * undo/redo, locks, A/B, presets (all 21 + variants via API), real audio load + match,
 * console errors, and (if a baseline is given) layout geometry against the original prototype.
 */
'use strict';
const path = require('path');
const fs = require('fs');
const { chromium } = require('playwright');

const ROOT = path.resolve(__dirname, '..');
const URL = 'file://' + ROOT + '/index.html';
const AUDIO = path.resolve(ROOT, '..', 'test-audio');
const baselinePath = process.argv[2];

const results = [];
function check(name, ok, detail) {
  results.push({ name, ok: !!ok, detail: detail === undefined ? '' : detail });
  console.log((ok ? 'PASS ' : 'FAIL ') + name + (detail !== undefined ? '  — ' + (typeof detail === 'string' ? detail : JSON.stringify(detail)) : ''));
}

const geomFn = () => Array.from(document.querySelectorAll('#app *')).filter((e) => !e.closest('svg') || e.tagName === 'svg').map((e) => {
  const r = e.getBoundingClientRect();
  return { tag: e.tagName, cls: e.getAttribute('class') || '', id: e.id, x: Math.round(r.x), y: Math.round(r.y), w: Math.round(r.width), h: Math.round(r.height) };
});
// Elements whose size depends on their text (values change with state) — position is still compared.
const TEXTY = /(stat-value|module-value|unit|drawer-knob-value|vmknob-tooltip|preset-name|preset-key|intensity-value)/;
// The preset list (more presets now) and <option>s (7 more scales) are content, not layout: compared separately.
// glyph-bar = CSS-animated logo bars (size depends on animation time).
const CONTENT = (e) => e.tag === 'OPTION' || /preset-(menu-item|name|key|category)|glyph-bar/.test(e.cls);
function compareGeom(base, now, label, opts) {
  const o = Object.assign({ skip: CONTENT }, opts || {});
  const b = base.filter((e) => !(o.skip && o.skip(e)));
  const n = now.filter((e) => !(o.skip && o.skip(e)));
  if (b.length !== n.length) return { ok: false, detail: `${label}: element count ${n.length} vs baseline ${b.length}` };
  const diffs = [];
  for (let i = 0; i < b.length; i++) {
    const x = b[i], y = n[i];
    if (x.tag !== y.tag) { diffs.push(`#${i} tag ${y.tag} vs ${x.tag}`); continue; }
    const texty = TEXTY.test(x.cls) || x.id === 'presetLabel' || x.id === 'intensityValue';
    const dx = Math.abs(x.x - y.x), dy = Math.abs(x.y - y.y), dw = Math.abs(x.w - y.w), dh = Math.abs(x.h - y.h);
    // the preset menu's height follows its content (more presets) up to its CSS max-height; x/y/width must match
    if (/^preset-menu( |$)/.test(x.cls)) { if (dx > 1 || dy > 1 || dw > 1) diffs.push('preset-menu position/width'); continue; }
    if (texty ? (dy > 1 || dh > 1) : (dx > 1 || dy > 1 || dw > 1 || dh > 1)) diffs.push(`#${i} ${x.tag}.${x.cls} ${JSON.stringify([y.x, y.y, y.w, y.h])} vs ${JSON.stringify([x.x, x.y, x.w, x.h])}`);
  }
  return { ok: diffs.length === 0, detail: diffs.length ? `${label}: ${diffs.length} differences: ${diffs.slice(0, 6).join('; ')}` : `${label}: ${b.length} elements identical (text-width-only elements compared by row)` };
}

(async () => {
  const browser = await chromium.launch();
  const ctx = await browser.newContext({ viewport: { width: 1100, height: 760 } });
  const page = await ctx.newPage();
  const errors = [];
  page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });
  page.on('pageerror', (e) => errors.push(String(e)));
  const S = (fn, arg) => page.evaluate(fn, arg);

  await page.goto(URL);
  await page.evaluate(() => localStorage.clear());
  await page.reload();
  await page.waitForTimeout(700);

  /* ---------- initial state & geometry ---------- */
  check('six module cards render', (await page.$$('.module-card')).length === 6);
  check('stats show "—" before any file is loaded', (await page.$$eval('[data-stat]', (e) => e.every((x) => x.textContent === '—'))));
  check('preset label shows Default Match', (await page.textContent('#presetLabel')).trim() === 'Default Match');
  let base = null;
  if (baselinePath && fs.existsSync(baselinePath)) base = JSON.parse(fs.readFileSync(baselinePath, 'utf8'));
  if (base) {
    const g0 = await page.evaluate(geomFn);
    const c0 = compareGeom(base.default, g0, 'default view');
    check('layout identical to original (default view)', c0.ok, c0.detail);
    await page.click('.module-card[data-module="comp"] .module-expand');
    await page.waitForTimeout(400);
    const c1 = compareGeom(base.drawer, await page.evaluate(geomFn), 'comp drawer open');
    check('layout identical to original (drawer open)', c1.ok, c1.detail);
    await page.keyboard.press('Escape'); await page.waitForTimeout(300);
    await page.click('#presetBtn'); await page.waitForTimeout(300);
    const gm = await page.evaluate(geomFn);
    const c2 = compareGeom(base.menu, gm, 'preset menu open (list rows compared separately)');
    check('layout identical to original (menu open, outside the list)', c2.ok, c2.detail);
    const rows = (g) => g.filter((e) => /^preset-(menu-item|category)/.test(e.cls)).slice(0, 8).map((e) => [e.x, e.y, e.w, e.h]);
    check('preset menu: first category + rows keep original size and position', JSON.stringify(rows(base.menu)) === JSON.stringify(rows(gm)),
      { base: rows(base.menu).slice(0, 3), now: rows(gm).slice(0, 3) });
    await page.keyboard.press('Escape'); await page.mouse.click(5, 5); await page.waitForTimeout(200);
  }

  /* ---------- presets through the menu ---------- */
  const ids = await S(() => VM.presets.ids());
  check('preset database has 26 presets', ids.length === 26, ids.length);
  let menuOk = 0;
  const menuBad = [];
  for (let i = 0; i < ids.length; i++) {
    await page.click('#presetBtn'); await page.waitForTimeout(80);
    const items = await page.$$('.preset-menu-item');
    await items[i].click(); await page.waitForTimeout(120);
    const r = await S((id) => {
      const p = VM.presets.get(id), st = VM.app.store;
      const bad = Object.keys(p.params).filter((k) => !VM.params.def(k).songDependent && st.get(k) !== VM.params.sanitize(k, p.params[k]));
      const cardOk = ['eq', 'comp', 'deess', 'sat', 'autotune', 'shifter'].every((m) => {
        const card = document.querySelector(`.module-card[data-module="${m}"]`);
        const on = st.get(VM.params.UI_MAP.toggle[m]);
        return card.classList.contains('bypassed') === !on;
      });
      return { bad, cardOk, label: document.querySelector('#presetLabel').textContent, name: p.name };
    }, ids[i]);
    if (!r.bad.length && r.cardOk && r.label === r.name) menuOk++; else menuBad.push({ id: ids[i], r });
  }
  check('every preset loads completely from the menu (all params, bypass state, label)', menuOk === ids.length, menuBad.length ? menuBad.slice(0, 2) : `${menuOk}/${ids.length}`);
  const variantsOk = await S(() => VM.presets.ids().every((id) => ['natural', 'aggressive'].every((v) => {
    const p = VM.presets.get(id, v); VM.app.applyPreset(p);
    return VM.app.store.preset.name === p.name && Object.keys(p.params).every((k) => VM.params.def(k).songDependent || VM.app.store.get(k) === VM.params.sanitize(k, p.params[k]));
  })));
  check('all 42 Natural/Aggressive variants load via API', variantsOk);
  const keyKept = await S(() => { const st = VM.app.store; st.set('autotune.key', 'F#'); st.set('autotune.scale', 'dorian'); VM.app.applyPreset('trap-sing'); return [st.get('autotune.key'), st.get('autotune.scale')]; });
  check('presets do not overwrite song key/scale', keyKept[0] === 'F#' && keyKept[1] === 'dorian', keyKept);
  await page.waitForTimeout(100);
  check('scale select shows the store scale (Dorian)', (await page.$eval('.scale-selector', (e) => e.value)) === 'dorian');
  check('scale select offers 10 scales', (await page.$$eval('.scale-selector option', (o) => o.length)) === 10);

  /* ---------- card knob = drawer knob (single source of truth) ---------- */
  await S(() => VM.app.applyPreset('default-match'));
  await page.waitForTimeout(100);
  await page.focus('.module-card[data-module="eq"] .vmknob');
  for (let i = 0; i < 5; i++) await page.keyboard.press('ArrowUp');
  await page.waitForTimeout(100);
  const eqMid = await S(() => VM.app.store.get('eq.midGain'));
  check('card knob keyboard input changes eq.midGain', Math.abs(eqMid - 2.4) < 1e-6, eqMid);
  await page.click('.module-card[data-module="eq"] .module-expand'); await page.waitForTimeout(300);
  const drawerMid = await page.$$eval('.drawer-knob-value', (e) => e[1].textContent);
  check('drawer "Mid" shows the same value as the card', drawerMid === '+2.4 dB', drawerMid);
  check('label marks the preset as edited', (await page.textContent('#presetLabel')).includes('*'));

  /* ---------- undo / redo (keyboard) ---------- */
  await page.mouse.click(5, 5);
  await page.keyboard.press('Control+z'); await page.waitForTimeout(150);
  const afterUndo = await S(() => VM.app.store.get('eq.midGain'));
  check('Ctrl+Z undoes the knob change (5 key presses coalesced into one step)', Math.abs(afterUndo - 0) < 1e-6, afterUndo);
  await page.keyboard.press('Control+Shift+Z'); await page.waitForTimeout(150);
  check('Ctrl+Shift+Z redoes it', Math.abs((await S(() => VM.app.store.get('eq.midGain'))) - 2.4) < 1e-6);
  const drawerAfter = await page.$$eval('.drawer-knob-value', (e) => e[1] && e[1].textContent);
  check('open drawer follows undo/redo', drawerAfter === '+2.4 dB', drawerAfter);
  await page.keyboard.press('Escape');

  /* ---------- bypass + 8-bit toggles ---------- */
  await page.click('.module-card[data-module="sat"] .module-bypass'); await page.waitForTimeout(80);
  check('Sat bypass switch toggles sat.on', await S(() => VM.app.store.get('sat.on') === true));
  await page.click('.bit-toggle'); await page.waitForTimeout(80);
  check('8-Bit switch toggles shifter.bitMode', await S(() => VM.app.store.get('shifter.bitMode') === true));

  /* ---------- locks ---------- */
  const lockRes = await S(() => {
    const st = VM.app.store; st.set('comp.ratio', 7.5); VM.app.lock('comp.ratio');
    VM.app.applyPreset('bright-pop'); const kept = st.get('comp.ratio'); const other = st.get('eq.highGain');
    VM.app.unlock('comp.ratio'); VM.app.applyPreset('bright-pop');
    return { kept, other, after: st.get('comp.ratio') };
  });
  check('locked parameter survives preset load', lockRes.kept === 7.5 && lockRes.other === 3, lockRes);
  check('unlocked parameter is overwritten again', lockRes.after === 4, lockRes);

  /* ---------- A/B (UI) + C/D / named snapshots (API) ---------- */
  await S(() => { VM.app.applyPreset('warm-ballad'); });
  await page.click('.ab-btn[data-ab="b"]'); await page.waitForTimeout(100);
  await S(() => VM.app.applyPreset('phonk-grit'));
  await page.click('.ab-btn[data-ab="a"]'); await page.waitForTimeout(150);
  const abA = await S(() => [VM.app.store.preset.name, VM.app.store.get('eq.hpf')]);
  await page.click('.ab-btn[data-ab="b"]'); await page.waitForTimeout(150);
  const abB = await S(() => [VM.app.store.preset.name, VM.app.store.get('eq.hpf')]);
  check('A/B toggle swaps complete states', abA[0] === 'Warm Ballad' && abA[1] === 70 && abB[0] === 'Phonk Grit' && abB[1] === 230, { abA, abB });
  check('A/B buttons reflect the active slot', (await page.getAttribute('.ab-btn[data-ab="b"]', 'aria-pressed')) === 'true');
  const snap = await S(() => {
    const st = VM.app.store; VM.app.applyPreset('drill-dark'); st.storeSlot('C'); st.saveNamed('verse take');
    VM.app.applyPreset('hyperpop-bright'); st.recallSlot('C'); const c = st.preset.name;
    VM.app.applyPreset('opium-dark'); st.recallNamed('verse take'); return [c, st.preset.name, st.named.length];
  });
  check('slot C and named snapshot restore', snap[0] === 'Drill Dark' && snap[1] === 'Drill Dark' && snap[2] === 1, snap);

  /* ---------- copy/paste, bypass, favorites, user preset ---------- */
  const misc = await S(() => {
    const st = VM.app.store; VM.app.applyPreset('bright-pop'); st.copyModule('eq');
    VM.app.applyPreset('drill-dark'); st.pasteModule('eq'); const hg = st.get('eq.highGain');
    st.setBypass(true); const bp = st.get('global.bypass'); st.setBypass(false);
    st.toggleFavorite('trap-sing');
    const up = st.saveUserPreset('My Verse'); return { hg, bp, fav: st.favorites, up: up.id.startsWith('user:'), rec: st.recents.slice(0, 2) };
  });
  check('module copy/paste (EQ)', misc.hg === 3, misc);
  check('global bypass, favorites, recents, user preset', misc.bp === true && misc.fav.includes('trap-sing') && misc.up && misc.rec.length === 2, misc);

  /* ---------- persistence across reload ---------- */
  await S(() => { const st = VM.app.store; VM.app.applyPreset('reggaeton-auto'); st.set('eq.lowGain', -3.5); st.set('global.intensity', 80, { undo: false }); VM.app.lock('reverb.mix'); st.flush(); });
  await page.reload(); await page.waitForTimeout(700);
  const pers = await S(() => { const st = VM.app.store; return { name: st.preset.name, low: st.get('eq.lowGain'), int: st.get('global.intensity'), lock: st.isLocked('reverb.mix'), user: st.userPresets.length, fav: st.favorites, named: st.named.length, slot: st.activeSlot }; });
  check('state survives a page refresh (params, preset, intensity, locks, user presets, favorites, snapshots)',
    pers.name === 'Reggaeton Auto' && pers.low === -3.5 && pers.int === 80 && pers.lock && pers.user === 1 && pers.fav.includes('trap-sing') && pers.named === 1, pers);
  check('intensity slider shows restored value', (await page.textContent('#intensityValue')) === '80%');
  check('user preset appears in the menu', await (async () => { await page.click('#presetBtn'); await page.waitForTimeout(100); const t = await page.$$eval('.preset-category', (e) => e.map((x) => x.textContent)); await page.mouse.click(5, 5); return t.includes('User'); })());
  await S(() => { VM.app.unlock('reverb.mix'); });

  /* ---------- match without files ---------- */
  await page.click('#matchBtn'); await page.waitForTimeout(100);
  check('Match without audio asks to load vocals (no fake result)', (await page.textContent('#matchText')) === 'LOAD VOCALS');
  await page.waitForTimeout(1500);

  /* ---------- real audio load ---------- */
  const fileInput = await page.$('input[type=file]');
  await page.click('[data-load="reference"]');
  await fileInput.setInputFiles(path.join(AUDIO, 'reference.flac'));
  await page.waitForFunction(() => VM.app.session.features.reference && VM.app.session.audio.reference, null, { timeout: 30000 });
  await page.waitForTimeout(700);
  const refStats = await page.$$eval('[data-stat$="-ref"]', (e) => e.map((x) => x.textContent));
  check('reference stats are measured values', refStats.every((t) => /-?\d/.test(t)), refStats);
  check('reference LUFS matches ffmpeg ebur128 (-18.8 LUFS)', refStats[2] === '-18.8', refStats[2]);
  await page.click('[data-load="target"]');
  await fileInput.setInputFiles(path.join(AUDIO, 'my_vocal.flac'));
  await page.waitForFunction(() => VM.app.session.features.target && VM.app.session.audio.target, null, { timeout: 30000 });
  await page.waitForTimeout(700);
  const tgtStats = await page.$$eval('[data-stat$="-target"]', (e) => e.map((x) => x.textContent));
  check('target stats are measured values', tgtStats.every((t) => /-?\d/.test(t)), tgtStats);
  const live1 = await page.textContent('#liveRegion');
  check('load announces key as an estimate with confidence', /confidence/.test(live1), live1);

  /* ---------- real match ---------- */
  await S(() => { VM.app.applyPreset('default-match'); VM.app.store.set('global.intensity', 100, { undo: false }); });
  const before = await S(() => VM.app.store.getAll());
  const t0 = Date.now();
  await page.click('#matchBtn');
  await page.waitForFunction(() => VM.app.store.matchHistory.length > 0 && !VM.app.session.isAnalyzing, null, { timeout: 120000 });
  await page.waitForTimeout(400);
  const m = await S(() => ({ h: VM.app.store.matchHistory[0], title: document.querySelector('#matchBtn').title, live: document.querySelector('#liveRegion').textContent, p: VM.app.store.getAll() }));
  check('match runs on real audio', true, `${Date.now() - t0} ms`);
  check('Match Quality is measured and improves', m.h.after > m.h.before, `before ${m.h.before}% -> after ${m.h.after}%`);
  check('match changed EQ / compressor / output', ['eq.lowGain', 'eq.midGain', 'eq.highGain', 'comp.threshold', 'global.output'].some((k) => m.p[k] !== before[k]));
  check('match result announced with quality %', /Match Quality \d+%/.test(m.live), m.live);
  await page.mouse.click(5, 5);
  await page.keyboard.press('Control+z'); await page.waitForTimeout(150);
  const undone = await S((b) => ['eq.lowGain', 'eq.highGain', 'global.output'].every((k) => VM.app.store.get(k) === b[k]), before);
  check('a match is one undo step', undone);

  /* ---------- lock respected by match ---------- */
  await S(() => { VM.app.store.set('eq.highGain', -4); VM.app.lock('eq.highGain'); });
  await page.click('#matchBtn');
  await page.waitForFunction(() => VM.app.store.matchHistory.length > 1 && !VM.app.session.isAnalyzing, null, { timeout: 120000 });
  check('locked parameter untouched by match', await S(() => VM.app.store.get('eq.highGain') === -4));
  await S(() => VM.app.unlock('eq.highGain'));

  /* ---------- analysis summary persists ---------- */
  await page.reload(); await page.waitForTimeout(800);
  const statsAfterReload = await page.$$eval('[data-stat]', (e) => e.map((x) => x.textContent));
  check('analysed stats survive refresh (audio itself must be re-loaded)', statsAfterReload.every((t) => /-?\d/.test(t)), statsAfterReload);
  await page.click('#matchBtn'); await page.waitForTimeout(100);
  check('after refresh, Match asks for audio again instead of faking', (await page.textContent('#matchText')) === 'LOAD VOCALS');
  await page.waitForTimeout(1500);

  await page.screenshot({ path: path.join(process.env.VM_SHOTS || '/tmp', 'e2e-final.png') });
  check('no console errors during the whole run', errors.length === 0, errors);

  await browser.close();
  const failed = results.filter((r) => !r.ok);
  console.log(`\n${results.length - failed.length}/${results.length} checks passed`);
  if (process.env.VM_REPORT) fs.writeFileSync(process.env.VM_REPORT, JSON.stringify(results, null, 1));
  process.exit(failed.length ? 1 : 0);
})().catch((e) => { console.error(e); process.exit(2); });
