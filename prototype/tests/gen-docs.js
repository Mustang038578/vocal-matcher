/* Generates docs/PRESETS.md and docs/PARAMETERS.md from the live databases (js/presets.js, js/params.js),
 * so the documentation can never drift from the code.  Usage: node tests/gen-docs.js
 */
'use strict';
const fs = require('fs');
const path = require('path');
const R = path.resolve(__dirname, '..');
const P = require(R + '/js/params.js');
const PR = require(R + '/js/presets.js');

const LABEL = { D: 'Documented', W: 'Widely described', I: 'Inference', M: 'Measured' };
const fmtV = (id, v) => (P.def(id).type === 'bool' ? (v ? 'On' : 'Off') : P.format(id, v));

/* ---------------- PRESETS.md ---------------- */
let md = `# Vocal Matcher V2 — Preset Library

_Generated from \`js/presets.js\` by \`tests/gen-docs.js\` — do not edit by hand._

${PR.list().length} presets: ${PR.list('Factory').length} Factory + ${PR.list('Underground').length} Underground + ${PR.list('Westwood').length} Westwood. Each preset is a **complete** configuration
(every preset parameter has an explicit value) and has three variants: **Natural**, **Medium** (the base preset) and **Aggressive**.

**How to read this**
- Factory and Underground artist/genre presets are *inspired by traits described in written sources* (see \`docs/RESEARCH-NOTES.md\`). The artists' real vocal chains are
  not published (partial exceptions: Future / Seth Firkins and Central Cee / Sean Donoghue). **No audio was used** when designing them.
- The **Westwood** collection is different: it was built from **measurements** of the official 30-second previews of 8 Westwood songs (vocals separated
  from the mix, compared with 7 genre songs run through the same pipeline). Nobody listened to them; the numbers come from analysis. See \`docs/WESTWOOD-RESEARCH.md\`.
- Reference labels: **Documented** = a cited source says it · **Widely described** = several secondary sources / reviews · **Inference** = engineering interpretation · **Measured** = measured from audio (Westwood collection only).
- **Key / Scale are never set by a preset** (they depend on your song). Set them on the Auto-Tune card, or let Match estimate them (applied only at ≥ 60 % confidence).
- **Output trim is calibrated**: every preset/variant was rendered on two test vocals normalised to -20 LUFS; the trim brings the result back to the input
  loudness (unity), and the end-of-chain safety limiter keeps peaks ≤ -1 dBFS. Re-run \`tests/calibrate-output.js\` after editing presets.
- In this browser prototype, Auto-Tune, pitch and formant are parameter/logic only (not rendered as audio) — see \`docs/LIMITATIONS.md\`.

| Preset | Category | Identity |
|---|---|---|
${PR.list().map((p) => `| [${p.name}](#${p.id}) | ${p.category} | ${p.identity} |`).join('\n')}

`;
PR.list().forEach((p) => {
  md += `\n---\n\n<a id="${p.id}"></a>\n## ${p.name}\n\n`;
  md += `- **ID:** \`${p.id}\` · **Category:** ${p.category} · **Preset version:** ${p.version}\n`;
  if (p.artist) md += `- **Artist reference:** ${p.artist}\n`;
  if (p.identification === 'uncertain') md += `- **⚠ Identification uncertain** — see RESEARCH-NOTES §3. Kept as a generic emo-rap preset under its original name for compatibility.\n`;
  md += `- **Sonic identity:** ${p.identity}\n- **Intended use:** ${p.useCase}\n- **Description:** ${p.description}\n`;
  md += `- **Recommended input:** ${p.recommendedInput}\n- **Mix recommendations:** ${p.mixNotes}\n- **Limitations:** ${p.limitations}\n`;
  md += `- **Key / scale:** ${p.suggestedScale || 'Not relevant (tuning off).'}\n\n`;
  md += `**Reference characteristics**\n\n${p.references.map((r) => `- _${LABEL[r.label]}_ — ${r.text}`).join('\n')}\n\n`;
  md += `**Processing chain (Medium)**\n\n${PR.chain(PR.get(p.id)).map((c, i) => `${i + 1}. ${c}`).join('\n')}\n\n`;
  // full parameter table with the three variants
  const N = PR.get(p.id, 'natural').params, M = PR.get(p.id).params, A = PR.get(p.id, 'aggressive').params;
  md += `<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>\n\n| Parameter | Natural | Medium | Aggressive |\n|---|---|---|---|\n`;
  P.PARAMS.filter((d) => d.preset && !d.songDependent).forEach((d) => {
    const n = fmtV(d.id, N[d.id]), m = fmtV(d.id, M[d.id]), a = fmtV(d.id, A[d.id]);
    const mark = n !== m || a !== m ? ' ◆' : '';
    md += `| \`${d.id}\`${mark} | ${n} | ${m} | ${a} |\n`;
  });
  md += `\n◆ = differs between variants.\n</details>\n`;
});
fs.writeFileSync(R + '/docs/PRESETS.md', md);

/* ---------------- PARAMETERS.md ---------------- */
let pm = `# Vocal Matcher V2 — Parameter Definitions

_Generated from \`js/params.js\` by \`tests/gen-docs.js\` — do not edit by hand._ Schema version ${P.PARAM_SCHEMA_VERSION}, ${P.PARAMS.length} parameters.

- **UI**: \`card\` = main module knob · \`drawer\` = knob in the module's detail drawer · \`toggle\`/\`key\`/\`scale\`/\`bit\`/\`intensity\` = existing controls ·
  \`—\` = no visible control yet (reachable through presets, Match and the \`VM.app\` API).
- **Preset**: stored in presets. **Song**: song-dependent — presets never change it.
- **Rendered**: whether the browser DSP actually processes audio with it (\`logic\` = computed but not rendered as audio).

| ID | Label | Type | Range / choices | Default | Unit | UI | Preset | Song | Rendered |
|---|---|---|---|---|---|---|---|---|---|
`;
const uiOf = (id) => {
  const u = P.UI_MAP;
  if (Object.values(u.card).includes(id) && Object.values(u.drawer).some((a) => a.includes(id))) return 'card + drawer';
  if (Object.values(u.card).includes(id)) return 'card';
  if (Object.values(u.drawer).some((a) => a.includes(id))) return 'drawer';
  if (Object.values(u.toggle).includes(id)) return 'toggle';
  for (const k of ['key', 'scale', 'bit', 'intensity']) if (u[k] === id) return k;
  return '—';
};
const NOT_RENDERED = /^(autotune\.|shifter\.(pitch|formant|glide|wobble))/;
P.PARAMS.forEach((d) => {
  const range = d.choices ? d.choices.join(', ') : d.type === 'bool' ? 'on/off' : d.type === 'mask' ? '12-bit mask' : `${d.min} … ${d.max}`;
  const rendered = d.module === 'global' && /intensity|tempo/.test(d.id) ? (d.id.endsWith('tempo') ? 'yes (delay sync)' : 'match only')
    : NOT_RENDERED.test(d.id) ? 'logic' : 'yes';
  pm += `| \`${d.id}\` | ${d.label} | ${d.type} | ${range} | ${d.type === 'mask' ? '0b' + d.default.toString(2) : d.default} | ${d.unit || ''} | ${uiOf(d.id)} | ${d.preset ? 'yes' : 'no'} | ${d.songDependent ? 'yes' : ''} | ${rendered} |\n`;
});
pm += `\n## Help text\n\n${P.PARAMS.filter((d) => d.help).map((d) => `- \`${d.id}\` — ${d.help}`).join('\n')}\n`;
fs.writeFileSync(R + '/docs/PARAMETERS.md', pm);
console.log('wrote docs/PRESETS.md and docs/PARAMETERS.md');
