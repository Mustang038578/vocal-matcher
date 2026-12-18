# Vocal Matcher V2 — Preset Library

_Generated from `js/presets.js` by `tests/gen-docs.js` — do not edit by hand._

26 presets: 6 Factory + 14 Underground + 6 Westwood. Each preset is a **complete** configuration
(every preset parameter has an explicit value) and has three variants: **Natural**, **Medium** (the base preset) and **Aggressive**.

**How to read this**
- Factory and Underground artist/genre presets are *inspired by traits described in written sources* (see `docs/RESEARCH-NOTES.md`). The artists' real vocal chains are
  not published (partial exceptions: Future / Seth Firkins and Central Cee / Sean Donoghue). **No audio was used** when designing them.
- The **Westwood** collection is different: it was built from **measurements** of the official 30-second previews of 8 Westwood songs (vocals separated
  from the mix, compared with 7 genre songs run through the same pipeline). Nobody listened to them; the numbers come from analysis. See `docs/WESTWOOD-RESEARCH.md`.
- Reference labels: **Documented** = a cited source says it · **Widely described** = several secondary sources / reviews · **Inference** = engineering interpretation · **Measured** = measured from audio (Westwood collection only).
- **Key / Scale are never set by a preset** (they depend on your song). Set them on the Auto-Tune card, or let Match estimate them (applied only at ≥ 60 % confidence).
- **Output trim is calibrated**: every preset/variant was rendered on two test vocals normalised to -20 LUFS; the trim brings the result back to the input
  loudness (unity), and the end-of-chain safety limiter keeps peaks ≤ -1 dBFS. Re-run `tests/calibrate-output.js` after editing presets.
- In this browser prototype, Auto-Tune, pitch and formant are parameter/logic only (not rendered as audio) — see `docs/LIMITATIONS.md`.

| Preset | Category | Identity |
|---|---|---|
| [Default Match](#default-match) | Factory | Neutral, clean starting point that lets the Match engine do the work. |
| [Bright Pop Vocal](#bright-pop) | Factory | Clean, polished and forward with an airy top. |
| [Warm Ballad](#warm-ballad) | Factory | Intimate, dynamic and smooth with a long, soft hall. |
| [Rap / Hip-Hop](#rap-hiphop) | Factory | Upfront, consistent and punchy, mostly dry. |
| [Broadcast Polish](#broadcast-polish) | Factory | Clear, even, radio/podcast-ready speech. |
| [Lo-Fi Texture](#lofi-texture) | Factory | Band-limited, characterful, cassette-like. |
| [SL4YER Rage](#slayr-rage) | Underground | Audible hard-ish Auto-Tune drenched in bright reverb, firm and forward against loud 808s. |
| [Prettifun Plugg](#prettifun-plugg) | Underground | Playful, bright, airy pluggnB with a subtle formant lift — the high voice itself is performed. |
| [Chipmunk Lead](#chipmunk-lead) | Underground | Pitched-up character voice: +5 st with partial formant follow, hard-tuned. |
| [Drill Rage](#drill-rage) | Underground | Drill punch with a light rage sheen: tuning only on held notes, gritty and upfront. |
| [Plugg Bells](#plugg-bells) | Underground | Soft, smooth, clearly tuned pluggnB with a dreamy plate and filtered delay. |
| [Gritty 808 Rage](#gritty-808-rage) | Underground | Hard-tuned, wall-like and distorted — but parallel so words survive. |
| [Opium Dark](#opium-dark) | Underground | Dark, saturated, heavily compressed lead with a long, damped "vampire" space. |
| [Plugg Ambient](#plugg-ambient) | Underground | Floating, understated vocal inside generous reverb and delay; soft top, no distortion. |
| [Hyperpop Bright](#hyperpop-bright) | Underground | Obvious-effect hard Auto-Tune, very bright, crushed edges and wide doubles. |
| [Jersey Club Cut](#jersey-club-cut) | Underground | Dry, tight, transient-forward vocal for chops and stabs. |
| [Phonk Grit](#phonk-grit) | Underground | Band-limited, distorted, Memphis-tape vocal texture — a sound, not a lead. |
| [Reggaeton Auto](#reggaeton-auto) | Underground | Polished, bright, audibly tuned lead with loosely-aligned stacked doubles. |
| [Drill Dark](#drill-dark) | Underground | Dry, dark-but-intelligible, upfront drill vocal — tuning off. |
| [Trap Sing](#trap-sing) | Underground | Always-on, melodic tuning into a warm tube front end with a quarter-note delay and plate. |
| [Westwood Core](#westwood-emo) | Westwood | The shared Westwood signature: melodic, clearly tuned, tight low end with body, extra air, wide doubles, mostly dry. |
| [Westwood Rhythmic Dark](#westwood-rhythmic-dark) | Westwood | The darker, rhythm-first reading of "Legroom" and "The Man": forward and dry, looser tuning, less air. |
| [Westwood Polished Melody](#westwood-polished-melody) | Westwood | The tight, glossy melodic reading of "Ur All Mine" and "Separation": the hardest tuning of the set, bright and wide. |
| [Westwood Wide Ambient](#westwood-wide-ambient) | Westwood | The spacious reading of "Right Now" and "Something 2 Prove": widest image, longest ambience, scooped mids, most air. |
| [Westwood Emotional](#westwood-emotional) | Westwood | The dynamic reading of "Crying Alive": light compression that keeps the performance's swings, warm body, natural-sounding tuning. |
| [Westwood Punch](#westwood-punch) | Westwood | The focused reading of "JUST TOUCHED DOWN": narrow and centred, lean low end, firm fast compression, dry. |


---

<a id="default-match"></a>
## Default Match

- **ID:** `default-match` · **Category:** Factory · **Preset version:** 2
- **Sonic identity:** Neutral, clean starting point that lets the Match engine do the work.
- **Intended use:** Any vocal before pressing Match; a transparent "just make it sit" chain.
- **Description:** Gentle low cut, light de-essing and 3:1 levelling. Tuning, pitch and effects off. A small room is available but off.
- **Recommended input:** Dry, unprocessed vocal recorded to peak around -10 to -6 dBFS.
- **Mix recommendations:** Press Match with a reference loaded. Raise Intensity for a closer match.
- **Limitations:** Adds no character of its own by design.
- **Key / scale:** Not relevant (tuning off).

**Reference characteristics**

- _Inference_ — General mixing convention (no artist claims).

**Processing chain (Medium)**

1. EQ (HPF 80 Hz, low 0 dB @ 180 Hz, mid 0 dB @ 2500 Hz, high 0 dB @ 10000 Hz)
2. De-esser (6500 Hz, 25 %)
3. Compressor (-22 dB, 3:1, 12/140 ms, +2 dB)
4. Output 3.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | Off | Off | Off |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` | 25 ms | 25 ms | 25 ms |
| `autotune.humanize` | 20% | 20% | 20% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 30 ms | 30 ms | 30 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` ◆ | 80 Hz | 80 Hz | 100 Hz |
| `eq.lowGain` | +0.0 dB | +0.0 dB | +0.0 dB |
| `eq.lowFreq` | 180 Hz | 180 Hz | 180 Hz |
| `eq.midGain` | +0.0 dB | +0.0 dB | +0.0 dB |
| `eq.midFreq` | 2.5 kHz | 2.5 kHz | 2.5 kHz |
| `eq.midQ` | Q 0.80 | Q 0.80 | Q 0.80 |
| `eq.highGain` | +0.0 dB | +0.0 dB | +0.0 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` ◆ | 15% | 25% | 35% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -20 dB | -22 dB | -26 dB |
| `comp.ratio` ◆ | 2.0:1 | 3.0:1 | 4.0:1 |
| `comp.attack` | 12 ms | 12 ms | 12 ms |
| `comp.release` | 140 ms | 140 ms | 140 ms |
| `comp.makeup` ◆ | 1.0 dB | 2.0 dB | 3.5 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | Off | Off | Off |
| `sat.drive` | 0% | 0% | 0% |
| `sat.mix` | 50% | 50% | 50% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | Off | Off | Off |
| `delay.mix` | 0% | 0% | 0% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | Off | Off | Off |
| `reverb.mix` | 0% | 0% | 0% |
| `reverb.decay` | 1.2 s | 1.2 s | 1.2 s |
| `reverb.predelay` | 20 ms | 20 ms | 20 ms |
| `reverb.tone` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `global.output` ◆ | +2.5 dB | +3.5 dB | +5.0 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="bright-pop"></a>
## Bright Pop Vocal

- **ID:** `bright-pop` · **Category:** Factory · **Preset version:** 2
- **Sonic identity:** Clean, polished and forward with an airy top.
- **Intended use:** Modern pop leads and hooks that must cut through a dense mix.
- **Description:** Tidied low-mids, +2 dB presence, +3 dB air shelf, firm de-essing, 4:1 compression, natural tuning, 1/8 delay and a short plate.
- **Recommended input:** Close-mic, dry vocal; not already bright (de-ess is tuned for a +3 dB air lift).
- **Mix recommendations:** Turn on Doubler for choruses. Set Key/Scale if Auto-Tune is used.
- **Limitations:** Air boost can expose a noisy or cheap mic; reduce High if hiss rises.
- **Key / scale:** Song key (major keys are common in pop, but set it to your song).

**Reference characteristics**

- _Inference_ — Common pop vocal practice: HPF ~100 Hz, -2 dB at 250-400 Hz, presence +2 dB, air +3 dB, 4:1 compression, plate + 1/8 delay.

**Processing chain (Medium)**

1. Auto-Tune (retune 35 ms, humanize 50 %, amount 100 %)
2. EQ (HPF 100 Hz, low -1.5 dB @ 300 Hz, mid 2 dB @ 4000 Hz, high 3 dB @ 11000 Hz)
3. De-esser (7000 Hz, 40 %)
4. Compressor (-24 dB, 4:1, 8/100 ms, +3 dB)
5. Saturation (tape, drive 10 %, mix 40 %)
6. Delay (1/8, 10 %, fb 25 %)
7. Reverb (1.5 s, 14 %, pre 25 ms)
8. Output 4 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 50 ms | 35 ms | 15 ms |
| `autotune.humanize` ◆ | 70% | 50% | 25% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 40 ms | 40 ms | 40 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 100 Hz | 100 Hz | 100 Hz |
| `eq.lowGain` | -1.5 dB | -1.5 dB | -1.5 dB |
| `eq.lowFreq` | 300 Hz | 300 Hz | 300 Hz |
| `eq.midGain` ◆ | +2.0 dB | +2.0 dB | +2.5 dB |
| `eq.midFreq` | 4.0 kHz | 4.0 kHz | 4.0 kHz |
| `eq.midQ` | Q 0.90 | Q 0.90 | Q 0.90 |
| `eq.highGain` ◆ | +2.0 dB | +3.0 dB | +4.0 dB |
| `eq.highFreq` | 11.0 kHz | 11.0 kHz | 11.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `deess.amount` ◆ | 40% | 40% | 50% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -22 dB | -24 dB | -27 dB |
| `comp.ratio` ◆ | 3.0:1 | 4.0:1 | 5.0:1 |
| `comp.attack` | 8 ms | 8 ms | 8 ms |
| `comp.release` | 100 ms | 100 ms | 100 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` | 10% | 10% | 10% |
| `sat.mix` | 40% | 40% | 40% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` ◆ | Off | Off | On |
| `double.mix` ◆ | 0% | 0% | 25% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` ◆ | 6% | 10% | 10% |
| `delay.division` | 1/8 | 1/8 | 1/8 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 4.5 kHz | 4.5 kHz | 4.5 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` ◆ | 10% | 14% | 14% |
| `reverb.decay` | 1.5 s | 1.5 s | 1.5 s |
| `reverb.predelay` | 25 ms | 25 ms | 25 ms |
| `reverb.tone` | 8.0 kHz | 8.0 kHz | 8.0 kHz |
| `global.output` ◆ | +2.5 dB | +4.0 dB | +6.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="warm-ballad"></a>
## Warm Ballad

- **ID:** `warm-ballad` · **Category:** Factory · **Preset version:** 2
- **Sonic identity:** Intimate, dynamic and smooth with a long, soft hall.
- **Intended use:** Ballads, acoustic and R&B slow songs where dynamics matter.
- **Description:** Low-mid warmth, soft presence, no air boost, gentle 2.5:1 compression, light tape saturation, very natural tuning and a long hall.
- **Recommended input:** Expressive dry vocal with good mic technique; works best with a warm or neutral mic.
- **Mix recommendations:** Keep Intensity moderate when matching to preserve dynamics.
- **Limitations:** Long reverb can blur fast phrases; shorten Decay for up-tempo songs.
- **Key / scale:** Song key.

**Reference characteristics**

- _Inference_ — Common ballad practice: gentle optical-style compression 2-3:1, slight 150-250 Hz lift, long hall 2-3 s.

**Processing chain (Medium)**

1. Auto-Tune (retune 60 ms, humanize 75 %, amount 70 %)
2. EQ (HPF 70 Hz, low 1.5 dB @ 200 Hz, mid 1 dB @ 3000 Hz, high -0.5 dB @ 10000 Hz)
3. De-esser (6500 Hz, 25 %)
4. Compressor (-22 dB, 2.5:1, 20/250 ms, +2 dB)
5. Saturation (tape, drive 18 %, mix 40 %)
6. Reverb (2.6 s, 20 %, pre 40 ms)
7. Output 2.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` ◆ | Off | On | On |
| `autotune.amount` | 70% | 70% | 70% |
| `autotune.retune` ◆ | 60 ms | 60 ms | 40 ms |
| `autotune.humanize` | 75% | 75% | 75% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 70 ms | 70 ms | 70 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 70 Hz | 70 Hz | 70 Hz |
| `eq.lowGain` | +1.5 dB | +1.5 dB | +1.5 dB |
| `eq.lowFreq` | 200 Hz | 200 Hz | 200 Hz |
| `eq.midGain` | +1.0 dB | +1.0 dB | +1.0 dB |
| `eq.midFreq` | 3.0 kHz | 3.0 kHz | 3.0 kHz |
| `eq.midQ` | Q 0.70 | Q 0.70 | Q 0.70 |
| `eq.highGain` | -0.5 dB | -0.5 dB | -0.5 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 25% | 25% | 25% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -22 dB | -22 dB | -25 dB |
| `comp.ratio` ◆ | 2.0:1 | 2.5:1 | 3.5:1 |
| `comp.attack` | 20 ms | 20 ms | 20 ms |
| `comp.release` | 250 ms | 250 ms | 250 ms |
| `comp.makeup` | 2.0 dB | 2.0 dB | 2.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 10% | 18% | 28% |
| `sat.mix` | 40% | 40% | 40% |
| `sat.tone` | -1.0 dB | -1.0 dB | -1.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` ◆ | Off | Off | On |
| `delay.mix` ◆ | 0% | 0% | 8% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` ◆ | 15% | 20% | 26% |
| `reverb.decay` ◆ | 2.6 s | 2.6 s | 3.2 s |
| `reverb.predelay` | 40 ms | 40 ms | 40 ms |
| `reverb.tone` | 6.0 kHz | 6.0 kHz | 6.0 kHz |
| `global.output` ◆ | +2.0 dB | +2.5 dB | +5.0 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="rap-hiphop"></a>
## Rap / Hip-Hop

- **ID:** `rap-hiphop` · **Category:** Factory · **Preset version:** 2
- **Sonic identity:** Upfront, consistent and punchy, mostly dry.
- **Intended use:** Rap verses and spoken-word over beats.
- **Description:** HPF 95 Hz, +2.5 dB presence, modest air, 4:1 compression with fast-ish attack, a short 1/16 slapback, tuning off.
- **Recommended input:** Dry, close-mic rap vocal.
- **Mix recommendations:** Turn on Auto-Tune (with your song key) for melodic hooks.
- **Limitations:** No limiter stage in this chain; keep the vocal bus peak-safe in your DAW.
- **Key / scale:** Not relevant (tuning off).

**Reference characteristics**

- _Inference_ — Common rap practice: presence +2-3 dB at 2-5 kHz, 4:1 compression 6-8 dB GR, short room or slapback.

**Processing chain (Medium)**

1. EQ (HPF 95 Hz, low -1 dB @ 250 Hz, mid 2.5 dB @ 3200 Hz, high 1 dB @ 11000 Hz)
2. De-esser (6500 Hz, 35 %)
3. Compressor (-25 dB, 4:1, 6/90 ms, +3 dB)
4. Saturation (tube, drive 15 %, mix 40 %)
5. Delay (1/16, 6 %, fb 10 %)
6. Output 5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | Off | Off | Off |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` | 25 ms | 25 ms | 25 ms |
| `autotune.humanize` | 20% | 20% | 20% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 30 ms | 30 ms | 30 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 95 Hz | 95 Hz | 95 Hz |
| `eq.lowGain` | -1.0 dB | -1.0 dB | -1.0 dB |
| `eq.lowFreq` | 250 Hz | 250 Hz | 250 Hz |
| `eq.midGain` ◆ | +1.5 dB | +2.5 dB | +3.0 dB |
| `eq.midFreq` | 3.2 kHz | 3.2 kHz | 3.2 kHz |
| `eq.midQ` | Q 0.90 | Q 0.90 | Q 0.90 |
| `eq.highGain` | +1.0 dB | +1.0 dB | +1.0 dB |
| `eq.highFreq` | 11.0 kHz | 11.0 kHz | 11.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` ◆ | 35% | 35% | 45% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -22 dB | -25 dB | -28 dB |
| `comp.ratio` ◆ | 3.0:1 | 4.0:1 | 6.0:1 |
| `comp.attack` ◆ | 6 ms | 6 ms | 3 ms |
| `comp.release` | 90 ms | 90 ms | 90 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 8% | 15% | 28% |
| `sat.mix` | 40% | 40% | 40% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tube | tube | tube |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` ◆ | Off | On | On |
| `delay.mix` | 6% | 6% | 6% |
| `delay.division` | 1/16 | 1/16 | 1/16 |
| `delay.feedback` | 10% | 10% | 10% |
| `delay.tone` | 4.0 kHz | 4.0 kHz | 4.0 kHz |
| `reverb.on` | Off | Off | Off |
| `reverb.mix` | 0% | 0% | 0% |
| `reverb.decay` | 1.2 s | 1.2 s | 1.2 s |
| `reverb.predelay` | 20 ms | 20 ms | 20 ms |
| `reverb.tone` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `global.output` ◆ | +2.5 dB | +5.0 dB | +8.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="broadcast-polish"></a>
## Broadcast Polish

- **ID:** `broadcast-polish` · **Category:** Factory · **Preset version:** 2
- **Sonic identity:** Clear, even, radio/podcast-ready speech.
- **Intended use:** Podcasts, voice-over, streaming and announcements.
- **Description:** De-mud at 300 Hz, +2 dB presence, de-essing, 3.5:1 levelling compression. No reverb, no tuning, no effects.
- **Recommended input:** Spoken voice, close mic, quiet room.
- **Mix recommendations:** Use Match with a reference episode to align loudness and tone.
- **Limitations:** Not a loudness normaliser; final -16 LUFS (or platform target) must be set at mastering/export.
- **Key / scale:** Not relevant (tuning off).

**Reference characteristics**

- _Inference_ — Common broadcast practice: HPF 80-100 Hz, de-mud 200-400 Hz, presence +2 dB, ~-16 LUFS for podcasts.

**Processing chain (Medium)**

1. EQ (HPF 90 Hz, low -2 dB @ 300 Hz, mid 2 dB @ 3500 Hz, high 1 dB @ 10000 Hz)
2. De-esser (6000 Hz, 35 %)
3. Compressor (-24 dB, 3.5:1, 10/160 ms, +3.5 dB)
4. Output 3.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | Off | Off | Off |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` | 25 ms | 25 ms | 25 ms |
| `autotune.humanize` | 20% | 20% | 20% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 30 ms | 30 ms | 30 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 90 Hz | 90 Hz | 90 Hz |
| `eq.lowGain` ◆ | -1.0 dB | -2.0 dB | -2.0 dB |
| `eq.lowFreq` | 300 Hz | 300 Hz | 300 Hz |
| `eq.midGain` ◆ | +2.0 dB | +2.0 dB | +3.0 dB |
| `eq.midFreq` | 3.5 kHz | 3.5 kHz | 3.5 kHz |
| `eq.midQ` | Q 0.80 | Q 0.80 | Q 0.80 |
| `eq.highGain` | +1.0 dB | +1.0 dB | +1.0 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.0 kHz | 6.0 kHz | 6.0 kHz |
| `deess.amount` ◆ | 35% | 35% | 45% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -22 dB | -24 dB | -28 dB |
| `comp.ratio` ◆ | 2.5:1 | 3.5:1 | 5.0:1 |
| `comp.attack` | 10 ms | 10 ms | 10 ms |
| `comp.release` | 160 ms | 160 ms | 160 ms |
| `comp.makeup` ◆ | 2.5 dB | 3.5 dB | 5.0 dB |
| `comp.knee` | 8 dB | 8 dB | 8 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | Off | Off | Off |
| `sat.drive` | 0% | 0% | 0% |
| `sat.mix` | 50% | 50% | 50% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | Off | Off | Off |
| `delay.mix` | 0% | 0% | 0% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | Off | Off | Off |
| `reverb.mix` | 0% | 0% | 0% |
| `reverb.decay` | 1.2 s | 1.2 s | 1.2 s |
| `reverb.predelay` | 20 ms | 20 ms | 20 ms |
| `reverb.tone` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `global.output` ◆ | +2.5 dB | +3.5 dB | +5.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="lofi-texture"></a>
## Lo-Fi Texture

- **ID:** `lofi-texture` · **Category:** Factory · **Preset version:** 2
- **Sonic identity:** Band-limited, characterful, cassette-like.
- **Intended use:** Lo-fi hip-hop, bedroom pop, intros and textural layers.
- **Description:** HPF 220 Hz, LPF 7 kHz, tape saturation, subtle 12-bit / 2x sample-rate texture, heavier slow compression and a dark slap delay.
- **Recommended input:** Any vocal; especially effective on soft, close performances.
- **Mix recommendations:** Pull 8-bit Mix down if consonants get crunchy.
- **Limitations:** Deliberately removes lows and highs; not for a full-range lead.
- **Key / scale:** Not relevant (tuning off).

**Reference characteristics**

- _Inference_ — Common lo-fi practice: HPF 200-300 Hz, LPF 5-8 kHz, tape/bit saturation, slower compression, dark short ambience.

**Processing chain (Medium)**

1. Pitch/Formant (+0 st, formant +0 st, 8-bit 12-bit / 2x warm 40 %)
2. EQ (HPF 220 Hz, LPF 7000 Hz, low 0 dB @ 180 Hz, mid 2 dB @ 1400 Hz, high -2 dB @ 6000 Hz)
3. De-esser (6500 Hz, 15 %)
4. Compressor (-26 dB, 4.5:1, 20/300 ms, +3 dB)
5. Saturation (tape, drive 40 %, mix 60 %)
6. Delay (1/8, 10 %, fb 20 %)
7. Reverb (0.8 s, 8 %, pre 10 ms)
8. Output 6.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | Off | Off | Off |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` | 25 ms | 25 ms | 25 ms |
| `autotune.humanize` | 20% | 20% | 20% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 30 ms | 30 ms | 30 ms |
| `shifter.on` | On | On | On |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | On | On | On |
| `shifter.bitDepth` ◆ | 12 bit | 12 bit | 8 bit |
| `shifter.srReduce` ◆ | 2x | 2x | 4x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` ◆ | 20% | 40% | 60% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` ◆ | 160 Hz | 220 Hz | 280 Hz |
| `eq.lowGain` | +0.0 dB | +0.0 dB | +0.0 dB |
| `eq.lowFreq` | 180 Hz | 180 Hz | 180 Hz |
| `eq.midGain` | +2.0 dB | +2.0 dB | +2.0 dB |
| `eq.midFreq` | 1.4 kHz | 1.4 kHz | 1.4 kHz |
| `eq.midQ` | Q 0.70 | Q 0.70 | Q 0.70 |
| `eq.highGain` | -2.0 dB | -2.0 dB | -2.0 dB |
| `eq.highFreq` | 6.0 kHz | 6.0 kHz | 6.0 kHz |
| `eq.lpf` ◆ | 9.0 kHz | 7.0 kHz | 5.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 15% | 15% | 15% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` | -26 dB | -26 dB | -26 dB |
| `comp.ratio` | 4.5:1 | 4.5:1 | 4.5:1 |
| `comp.attack` | 20 ms | 20 ms | 20 ms |
| `comp.release` | 300 ms | 300 ms | 300 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 25% | 40% | 60% |
| `sat.mix` | 60% | 60% | 60% |
| `sat.tone` | -2.0 dB | -2.0 dB | -2.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` | 10% | 10% | 10% |
| `delay.division` | 1/8 | 1/8 | 1/8 |
| `delay.feedback` | 20% | 20% | 20% |
| `delay.tone` | 2.5 kHz | 2.5 kHz | 2.5 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 8% | 8% | 8% |
| `reverb.decay` | 0.8 s | 0.8 s | 0.8 s |
| `reverb.predelay` | 10 ms | 10 ms | 10 ms |
| `reverb.tone` | 3.5 kHz | 3.5 kHz | 3.5 kHz |
| `global.output` ◆ | +6.0 dB | +6.5 dB | +7.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 80% | 80% | 80% |

◆ = differs between variants.
</details>

---

<a id="slayr-rage"></a>
## SL4YER Rage

- **ID:** `slayr-rage` · **Category:** Underground · **Preset version:** 2
- **Artist reference:** slayr (Philadelphia; Half Blood, Half Blood (BloodLuxe))
- **Sonic identity:** Audible hard-ish Auto-Tune drenched in bright reverb, firm and forward against loud 808s.
- **Intended use:** Rage / digicore leads and hooks over distorted trap beats.
- **Description:** Retune 8 ms, low humanize; presence and air lift; firm 4:1 compression; light drive (distortion is mostly in the beat); bright 1.6 s reverb plus a low 1/8 delay; extra de-essing for the bright tail.
- **Recommended input:** Dry, energetic, close-mic vocal; set Key/Scale to the beat first.
- **Mix recommendations:** Use Pitch/Formant ±3 st per song for a higher or deeper character (off by default).
- **Limitations:** Inspired by described traits; not slayr's actual chain (unpublished). Auto-Tune is not rendered as audio in the browser prototype.
- **Key / scale:** Song key — not documented; minor keys are common in rage but set it to your beat.

**Reference characteristics**

- _Widely described_ — Heavy Auto-Tune is central (user reviews; Needle Drop on AVANT NOVA).
- _Widely described_ — Prominent reverb ("heavily auto-tuned and reverbed").
- _Widely described_ — Distortion is mostly in the beats, not the voice.
- _Documented_ — Pitch character varies by song (high register on some tracks, deep voice on "Nova").
- _Inference_ — Retune, EQ, compression and reverb values are engineering interpretation.

**Processing chain (Medium)**

1. Auto-Tune (retune 8 ms, humanize 10 %, amount 100 %)
2. EQ (HPF 100 Hz, low -1.5 dB @ 300 Hz, mid 2.5 dB @ 4000 Hz, high 2 dB @ 10000 Hz)
3. De-esser (7000 Hz, 55 %)
4. Compressor (-26 dB, 4:1, 5/80 ms, +3.5 dB)
5. Saturation (tube, drive 20 %, mix 35 %)
6. Delay (1/8, 8 %, fb 25 %)
7. Reverb (1.6 s, 24 %, pre 30 ms)
8. Output 5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 15 ms | 8 ms | 2 ms |
| `autotune.humanize` ◆ | 20% | 10% | 0% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 15 ms | 15 ms | 15 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 100 Hz | 100 Hz | 100 Hz |
| `eq.lowGain` | -1.5 dB | -1.5 dB | -1.5 dB |
| `eq.lowFreq` | 300 Hz | 300 Hz | 300 Hz |
| `eq.midGain` | +2.5 dB | +2.5 dB | +2.5 dB |
| `eq.midFreq` | 4.0 kHz | 4.0 kHz | 4.0 kHz |
| `eq.midQ` | Q 0.90 | Q 0.90 | Q 0.90 |
| `eq.highGain` | +2.0 dB | +2.0 dB | +2.0 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `deess.amount` ◆ | 55% | 55% | 68% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -26 dB | -26 dB | -29 dB |
| `comp.ratio` ◆ | 3.5:1 | 4.0:1 | 5.5:1 |
| `comp.attack` | 5 ms | 5 ms | 5 ms |
| `comp.release` | 80 ms | 80 ms | 80 ms |
| `comp.makeup` | 3.5 dB | 3.5 dB | 3.5 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 10% | 20% | 32% |
| `sat.mix` | 35% | 35% | 35% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tube | tube | tube |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` | 8% | 8% | 8% |
| `delay.division` | 1/8 | 1/8 | 1/8 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` ◆ | 16% | 24% | 30% |
| `reverb.decay` ◆ | 1.6 s | 1.6 s | 2.0 s |
| `reverb.predelay` | 30 ms | 30 ms | 30 ms |
| `reverb.tone` | 9.0 kHz | 9.0 kHz | 9.0 kHz |
| `global.output` ◆ | +4.5 dB | +5.0 dB | +7.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="prettifun-plugg"></a>
## Prettifun Plugg

- **ID:** `prettifun-plugg` · **Category:** Underground · **Preset version:** 2
- **Artist reference:** Prettifun (Charlotte, NC; FunHouse, FunHouse Deluxe)
- **Sonic identity:** Playful, bright, airy pluggnB with a subtle formant lift — the high voice itself is performed.
- **Intended use:** Playful pluggnB / rage melodies with a high, "cute" delivery.
- **Description:** Retune 18 ms with medium humanize; +1.5 st formant only (no pitch shift); air shelf, box cut; light tape grit; short bright reverb and a wide 1/8 ping-pong delay.
- **Recommended input:** Perform the high register yourself; the formant lift only brightens it.
- **Mix recommendations:** Set Key/Scale to the beat. Keep the lead centred; width comes from the delay.
- **Limitations:** Formant shift is a parameter only in the browser prototype (not rendered). Not Prettifun's actual chain.
- **Key / scale:** Song key — not documented.

**Reference characteristics**

- _Documented_ — "Baby-voiced delivery" over "euphoric, chiptune-inspired production" (Wikipedia).
- _Documented_ — Playful, maximalist, exuberant (PAPER / Wikipedia).
- _Inference_ — The high voice is performed, not a preset — single anonymous user claim, unverified.
- _Inference_ — All processing values are engineering interpretation.

**Processing chain (Medium)**

1. Auto-Tune (retune 18 ms, humanize 40 %, amount 100 %)
2. Pitch/Formant (+0 st, formant +1.5 st)
3. EQ (HPF 110 Hz, low -2 dB @ 350 Hz, mid 1 dB @ 3500 Hz, high 3 dB @ 11000 Hz)
4. De-esser (7500 Hz, 42 %)
5. Compressor (-24 dB, 3:1, 8/110 ms, +2.5 dB)
6. Saturation (tape, drive 15 %, mix 35 %)
7. Delay (1/8, 12 %, fb 30 %)
8. Reverb (1.1 s, 15 %, pre 20 ms)
9. Output 4 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 28 ms | 18 ms | 8 ms |
| `autotune.humanize` ◆ | 40% | 40% | 20% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 35 ms | 35 ms | 35 ms |
| `shifter.on` ◆ | Off | On | On |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` ◆ | +0.0 st | +1.5 st | +3.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 20 ms | 20 ms | 20 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 110 Hz | 110 Hz | 110 Hz |
| `eq.lowGain` | -2.0 dB | -2.0 dB | -2.0 dB |
| `eq.lowFreq` | 350 Hz | 350 Hz | 350 Hz |
| `eq.midGain` | +1.0 dB | +1.0 dB | +1.0 dB |
| `eq.midFreq` | 3.5 kHz | 3.5 kHz | 3.5 kHz |
| `eq.midQ` | Q 0.80 | Q 0.80 | Q 0.80 |
| `eq.highGain` ◆ | +2.0 dB | +3.0 dB | +3.5 dB |
| `eq.highFreq` | 11.0 kHz | 11.0 kHz | 11.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 7.5 kHz | 7.5 kHz | 7.5 kHz |
| `deess.amount` ◆ | 42% | 42% | 50% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` | -24 dB | -24 dB | -24 dB |
| `comp.ratio` | 3.0:1 | 3.0:1 | 3.0:1 |
| `comp.attack` | 8 ms | 8 ms | 8 ms |
| `comp.release` | 110 ms | 110 ms | 110 ms |
| `comp.makeup` | 2.5 dB | 2.5 dB | 2.5 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 15% | 15% | 25% |
| `sat.mix` | 35% | 35% | 35% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` ◆ | 8% | 12% | 16% |
| `delay.division` | 1/8 | 1/8 | 1/8 |
| `delay.feedback` | 30% | 30% | 30% |
| `delay.tone` | 6.0 kHz | 6.0 kHz | 6.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 15% | 15% | 15% |
| `reverb.decay` | 1.1 s | 1.1 s | 1.1 s |
| `reverb.predelay` | 20 ms | 20 ms | 20 ms |
| `reverb.tone` | 9.0 kHz | 9.0 kHz | 9.0 kHz |
| `global.output` | +4.0 dB | +4.0 dB | +4.0 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 110% | 110% | 110% |

◆ = differs between variants.
</details>

---

<a id="chipmunk-lead"></a>
## Chipmunk Lead

- **ID:** `chipmunk-lead` · **Category:** Underground · **Preset version:** 2
- **Sonic identity:** Pitched-up character voice: +5 st with partial formant follow, hard-tuned.
- **Intended use:** Nightcore / digicore / hyperpop pitched leads and hooks.
- **Description:** +5 st pitch, +2 st formant (synthetic, not full tape-speed), retune 3 ms, HPF 150 Hz, low-mid cut, modest air, strong de-essing, short bright reverb and a quiet double.
- **Recommended input:** Clean, dry vocal sung an octave-neutral range; avoid already-bright, sibilant takes.
- **Mix recommendations:** Formant 0 = classic sped-up tape; formant = pitch is the most natural; +2 is in between.
- **Limitations:** Pitch and formant shift are parameters only in the browser prototype (not rendered). The octave-down support layer described in the notes is not a module here.
- **Key / scale:** Song key — set before tuning (the shift happens first, then tuning).

**Reference characteristics**

- _Documented_ — Digicore: "high-pitched, breathy vocals", nightcore among its origins (Wikipedia).
- _Documented_ — Hyperpop lists pitch shifter and autotune as typical instruments (Wikipedia).
- _Widely described_ — Formant shifting makes a pitched voice sound synthetic rather than sped-up (production guides).
- _Documented_ — Heavy pitching is a style choice, not a genre requirement (Laura Les / 100 gecs, FADER).
- _Inference_ — Specific values are engineering interpretation.

**Processing chain (Medium)**

1. Auto-Tune (retune 3 ms, humanize 5 %, amount 100 %)
2. Pitch/Formant (+5 st, formant +2 st)
3. EQ (HPF 150 Hz, low -2.5 dB @ 280 Hz, mid 1 dB @ 2500 Hz, high 1.5 dB @ 11000 Hz)
4. De-esser (8000 Hz, 50 %)
5. Compressor (-24 dB, 4:1, 6/90 ms, +3 dB)
6. Doubler (12 %, ±6 ct)
7. Reverb (0.9 s, 10 %, pre 15 ms)
8. Output 4.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 10 ms | 3 ms | 0 ms |
| `autotune.humanize` ◆ | 5% | 5% | 0% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 10 ms | 10 ms | 10 ms |
| `shifter.on` | On | On | On |
| `shifter.pitch` ◆ | +3.0 st | +5.0 st | +7.0 st |
| `shifter.formant` ◆ | +3.0 st | +2.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 10 ms | 10 ms | 10 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 150 Hz | 150 Hz | 150 Hz |
| `eq.lowGain` | -2.5 dB | -2.5 dB | -2.5 dB |
| `eq.lowFreq` | 280 Hz | 280 Hz | 280 Hz |
| `eq.midGain` | +1.0 dB | +1.0 dB | +1.0 dB |
| `eq.midFreq` | 2.5 kHz | 2.5 kHz | 2.5 kHz |
| `eq.midQ` | Q 0.80 | Q 0.80 | Q 0.80 |
| `eq.highGain` | +1.5 dB | +1.5 dB | +1.5 dB |
| `eq.highFreq` | 11.0 kHz | 11.0 kHz | 11.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 8.0 kHz | 8.0 kHz | 8.0 kHz |
| `deess.amount` ◆ | 50% | 50% | 60% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` | -24 dB | -24 dB | -24 dB |
| `comp.ratio` | 4.0:1 | 4.0:1 | 4.0:1 |
| `comp.attack` | 6 ms | 6 ms | 6 ms |
| `comp.release` | 90 ms | 90 ms | 90 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | Off | Off | Off |
| `sat.drive` | 0% | 0% | 0% |
| `sat.mix` | 50% | 50% | 50% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` ◆ | Off | On | On |
| `double.mix` | 12% | 12% | 12% |
| `double.detune` | 6 ct | 6 ct | 6 ct |
| `double.delay` | 15 ms | 15 ms | 15 ms |
| `double.width` | 60% | 60% | 60% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | Off | Off | Off |
| `delay.mix` | 0% | 0% | 0% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` ◆ | 10% | 10% | 14% |
| `reverb.decay` | 0.9 s | 0.9 s | 0.9 s |
| `reverb.predelay` | 15 ms | 15 ms | 15 ms |
| `reverb.tone` | 9.0 kHz | 9.0 kHz | 9.0 kHz |
| `global.output` | +4.5 dB | +4.5 dB | +4.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="drill-rage"></a>
## Drill Rage

- **ID:** `drill-rage` · **Category:** Underground · **Preset version:** 2
- **Sonic identity:** Drill punch with a light rage sheen: tuning only on held notes, gritty and upfront.
- **Intended use:** Hybrid drill / rage verses and hooks over sliding 808s.
- **Description:** Retune 30 ms with high humanize, moderate tube drive (parallel), 4:1 fast-attack compression, presence lift, HPF 100 Hz, 1/16 slapback and a dark 1/8 throw.
- **Recommended input:** Aggressive, dry rap vocal; set Key/Scale if held notes are sung.
- **Mix recommendations:** Lower Auto-Tune Amount to 0 for a pure drill verse, keep it on for hooks.
- **Limitations:** Hybrid by design — mostly inference.
- **Key / scale:** Song key — not documented.

**Reference characteristics**

- _Documented_ — No established "rage drill" subgenre found; artists at the overlap exist (Complex).
- _Documented_ — Drill rarely tunes rapped vocals (Sean Donoghue, Sound On Sound).
- _Documented_ — Rage: "screamed autotune vocals" (Wikipedia).
- _Inference_ — This preset is a deliberate hybrid; values are interpretation.

**Processing chain (Medium)**

1. Auto-Tune (retune 30 ms, humanize 60 %, amount 80 %)
2. EQ (HPF 100 Hz, low 0.5 dB @ 200 Hz, mid 2.5 dB @ 3000 Hz, high 0.5 dB @ 10000 Hz)
3. De-esser (6500 Hz, 40 %)
4. Compressor (-26 dB, 4:1, 4/80 ms, +3.5 dB)
5. Saturation (tube, drive 30 %, mix 40 %)
6. Delay (1/16, 8 %, fb 15 %)
7. Reverb (0.6 s, 6 %, pre 5 ms)
8. Output 5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` ◆ | 50% | 80% | 100% |
| `autotune.retune` ◆ | 45 ms | 30 ms | 12 ms |
| `autotune.humanize` ◆ | 60% | 60% | 30% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 25 ms | 25 ms | 25 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 100 Hz | 100 Hz | 100 Hz |
| `eq.lowGain` | +0.5 dB | +0.5 dB | +0.5 dB |
| `eq.lowFreq` | 200 Hz | 200 Hz | 200 Hz |
| `eq.midGain` | +2.5 dB | +2.5 dB | +2.5 dB |
| `eq.midFreq` | 3.0 kHz | 3.0 kHz | 3.0 kHz |
| `eq.midQ` | Q 0.90 | Q 0.90 | Q 0.90 |
| `eq.highGain` | +0.5 dB | +0.5 dB | +0.5 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` ◆ | 40% | 40% | 50% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -26 dB | -26 dB | -29 dB |
| `comp.ratio` ◆ | 3.5:1 | 4.0:1 | 5.5:1 |
| `comp.attack` | 4 ms | 4 ms | 4 ms |
| `comp.release` | 80 ms | 80 ms | 80 ms |
| `comp.makeup` | 3.5 dB | 3.5 dB | 3.5 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 18% | 30% | 45% |
| `sat.mix` ◆ | 40% | 40% | 50% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tube | tube | tube |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` | 8% | 8% | 8% |
| `delay.division` | 1/16 | 1/16 | 1/16 |
| `delay.feedback` | 15% | 15% | 15% |
| `delay.tone` | 3.0 kHz | 3.0 kHz | 3.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 6% | 6% | 6% |
| `reverb.decay` | 0.6 s | 0.6 s | 0.6 s |
| `reverb.predelay` | 5 ms | 5 ms | 5 ms |
| `reverb.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `global.output` ◆ | +5.0 dB | +5.0 dB | +8.0 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="plugg-bells"></a>
## Plugg Bells

- **ID:** `plugg-bells` · **Category:** Underground · **Preset version:** 2
- **Sonic identity:** Soft, smooth, clearly tuned pluggnB with a dreamy plate and filtered delay.
- **Intended use:** Plugg / pluggnB melodic vocals over sparkly bell melodies.
- **Description:** Retune 14 ms, low-medium humanize; gentle air, harshness dip at 3 kHz, HPF 100 Hz; 3:1 compression; no saturation; 1.8 s plate and a filtered 1/4 delay; light doubles.
- **Recommended input:** Soft, close sung vocal; set Key/Scale to the beat.
- **Mix recommendations:** Doubles are subtle by default; raise Doubler mix on hooks only.
- **Limitations:** Not tied to any one artist's chain.
- **Key / scale:** Song key — not documented.

**Reference characteristics**

- _Documented_ — PluggnB: "soft melodic vocals" with "dreamy R&B synths" (Wikipedia).
- _Documented_ — Slayworld described as "a crew of Auto-Tune obsessed rappers" (blog).
- _Inference_ — No source found on reverb, width or keys; values are interpretation.

**Processing chain (Medium)**

1. Auto-Tune (retune 14 ms, humanize 30 %, amount 100 %)
2. EQ (HPF 100 Hz, low -1 dB @ 300 Hz, mid -1.5 dB @ 3000 Hz, high 2.5 dB @ 11000 Hz)
3. De-esser (6500 Hz, 32 %)
4. Compressor (-23 dB, 3:1, 12/150 ms, +2.5 dB)
5. Doubler (14 %, ±7 ct)
6. Delay (1/4, 12 %, fb 30 %)
7. Reverb (1.8 s, 20 %, pre 30 ms)
8. Output 3.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 22 ms | 14 ms | 5 ms |
| `autotune.humanize` ◆ | 45% | 30% | 15% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 45 ms | 45 ms | 45 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 100 Hz | 100 Hz | 100 Hz |
| `eq.lowGain` | -1.0 dB | -1.0 dB | -1.0 dB |
| `eq.lowFreq` | 300 Hz | 300 Hz | 300 Hz |
| `eq.midGain` | -1.5 dB | -1.5 dB | -1.5 dB |
| `eq.midFreq` | 3.0 kHz | 3.0 kHz | 3.0 kHz |
| `eq.midQ` | Q 1.00 | Q 1.00 | Q 1.00 |
| `eq.highGain` ◆ | +2.5 dB | +2.5 dB | +3.0 dB |
| `eq.highFreq` | 11.0 kHz | 11.0 kHz | 11.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 32% | 32% | 32% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` | -23 dB | -23 dB | -23 dB |
| `comp.ratio` | 3.0:1 | 3.0:1 | 3.0:1 |
| `comp.attack` | 12 ms | 12 ms | 12 ms |
| `comp.release` | 150 ms | 150 ms | 150 ms |
| `comp.makeup` | 2.5 dB | 2.5 dB | 2.5 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | Off | Off | Off |
| `sat.drive` | 0% | 0% | 0% |
| `sat.mix` | 50% | 50% | 50% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` ◆ | Off | On | On |
| `double.mix` ◆ | 14% | 14% | 22% |
| `double.detune` | 7 ct | 7 ct | 7 ct |
| `double.delay` | 22 ms | 22 ms | 22 ms |
| `double.width` | 85% | 85% | 85% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` ◆ | 12% | 12% | 16% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 30% | 30% | 30% |
| `delay.tone` | 3.5 kHz | 3.5 kHz | 3.5 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` ◆ | 15% | 20% | 26% |
| `reverb.decay` | 1.8 s | 1.8 s | 1.8 s |
| `reverb.predelay` | 30 ms | 30 ms | 30 ms |
| `reverb.tone` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `global.output` ◆ | +4.0 dB | +3.5 dB | +3.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="gritty-808-rage"></a>
## Gritty 808 Rage

- **ID:** `gritty-808-rage` · **Category:** Underground · **Preset version:** 2
- **Sonic identity:** Hard-tuned, wall-like and distorted — but parallel so words survive.
- **Intended use:** Rage leads in the Yeat / Ken Carson lane over loud, distorted 808s.
- **Description:** Retune 2 ms; de-esser before a hard/tube drive at ~45 % wet; 6:1 heavy compression; HPF 120 Hz, mid bite at 1.5 kHz, controlled top; subtle 12-bit grit; dark plate.
- **Recommended input:** Loud, aggressive dry vocal; set Key/Scale to the beat.
- **Mix recommendations:** If words blur, lower Saturator Mix before Drive.
- **Limitations:** The chain order in this app is fixed (de-ess before saturation already). Not the artists' actual chains.
- **Key / scale:** Song key — not documented.

**Reference characteristics**

- _Documented_ — Rage: distorted 808s, "screamed autotune vocals" (Wikipedia; NPR).
- _Widely described_ — Yeat, 2093: vocals heavily Auto-Tuned (many user reviews).
- _Widely described_ — Ken Carson, A Great Chaos: distortion described mostly at mix/beat level (user reviews).
- _Inference_ — Chain values are interpretation; no engineer statements found.

**Processing chain (Medium)**

1. Auto-Tune (retune 2 ms, humanize 5 %, amount 100 %)
2. Pitch/Formant (+0 st, formant +0 st, 8-bit 12-bit / 1x gritty 20 %)
3. EQ (HPF 120 Hz, low -1.5 dB @ 300 Hz, mid 3 dB @ 1500 Hz, high -1 dB @ 9000 Hz)
4. De-esser (6500 Hz, 55 %)
5. Compressor (-28 dB, 6:1, 3/70 ms, +4 dB)
6. Saturation (hard, drive 45 %, mix 45 %)
7. Reverb (1.2 s, 12 %, pre 15 ms)
8. Output 5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 6 ms | 2 ms | 2 ms |
| `autotune.humanize` | 5% | 5% | 5% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 10 ms | 10 ms | 10 ms |
| `shifter.on` | On | On | On |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` ◆ | Off | On | On |
| `shifter.bitDepth` ◆ | 12 bit | 12 bit | 8 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | gritty | gritty | gritty |
| `shifter.bitMix` ◆ | 0% | 20% | 30% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 120 Hz | 120 Hz | 120 Hz |
| `eq.lowGain` | -1.5 dB | -1.5 dB | -1.5 dB |
| `eq.lowFreq` | 300 Hz | 300 Hz | 300 Hz |
| `eq.midGain` | +3.0 dB | +3.0 dB | +3.0 dB |
| `eq.midFreq` | 1.5 kHz | 1.5 kHz | 1.5 kHz |
| `eq.midQ` | Q 0.90 | Q 0.90 | Q 0.90 |
| `eq.highGain` | -1.0 dB | -1.0 dB | -1.0 dB |
| `eq.highFreq` | 9.0 kHz | 9.0 kHz | 9.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` ◆ | 55% | 55% | 65% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -28 dB | -28 dB | -31 dB |
| `comp.ratio` ◆ | 4.5:1 | 6.0:1 | 8.0:1 |
| `comp.attack` | 3 ms | 3 ms | 3 ms |
| `comp.release` | 70 ms | 70 ms | 70 ms |
| `comp.makeup` | 4.0 dB | 4.0 dB | 4.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 30% | 45% | 65% |
| `sat.mix` ◆ | 30% | 45% | 55% |
| `sat.tone` | -1.0 dB | -1.0 dB | -1.0 dB |
| `sat.character` | hard | hard | hard |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | Off | Off | Off |
| `delay.mix` | 0% | 0% | 0% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 12% | 12% | 12% |
| `reverb.decay` | 1.2 s | 1.2 s | 1.2 s |
| `reverb.predelay` | 15 ms | 15 ms | 15 ms |
| `reverb.tone` | 4.5 kHz | 4.5 kHz | 4.5 kHz |
| `global.output` ◆ | +6.5 dB | +5.0 dB | +7.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="opium-dark"></a>
## Opium Dark

- **ID:** `opium-dark` · **Category:** Underground · **Preset version:** 1
- **Sonic identity:** Dark, saturated, heavily compressed lead with a long, damped "vampire" space.
- **Intended use:** Opium-label-style dark rage (WLR-era Carti, Ken Carson, Destroy Lonely, HXG lanes).
- **Description:** Gentle air cut, presence at 2.5 kHz for words, low-mid weight; tube drive; retune 8 ms; 5:1 compression; long dark hall (2.6 s, damped) and a dark 1/4 delay. Formant macro off by default.
- **Recommended input:** Dry vocal, any register; perform the voice character rather than relying on shifting.
- **Mix recommendations:** Keep the dry lead upfront; reduce Reverb Mix if words wash out.
- **Limitations:** Inspired by described traits only; no published chain.
- **Key / scale:** Song key — not documented.

**Reference characteristics**

- _Documented_ — Whole Lotta Red helped define rage (Wikipedia).
- _Documented_ — Carti's "baby voice" is a performance register; no source says how/if it is processed (FADER, Rolling Stone).
- _Widely described_ — Destroy Lonely: "spacey melodic flows", "vampire" aesthetic.
- _Inference_ — "Heavy reverb" for this sound is not documented — the long dark space is interpretation.

**Processing chain (Medium)**

1. Auto-Tune (retune 8 ms, humanize 15 %, amount 100 %)
2. EQ (HPF 90 Hz, low 1 dB @ 220 Hz, mid 2 dB @ 2500 Hz, high -1.5 dB @ 10000 Hz)
3. De-esser (6500 Hz, 40 %)
4. Compressor (-27 dB, 5:1, 5/100 ms, +4 dB)
5. Saturation (tube, drive 32 %, mix 45 %)
6. Delay (1/4, 10 %, fb 35 %)
7. Reverb (2.6 s, 20 %, pre 35 ms)
8. Output 6 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 15 ms | 8 ms | 3 ms |
| `autotune.humanize` | 15% | 15% | 15% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 20 ms | 20 ms | 20 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 90 Hz | 90 Hz | 90 Hz |
| `eq.lowGain` | +1.0 dB | +1.0 dB | +1.0 dB |
| `eq.lowFreq` | 220 Hz | 220 Hz | 220 Hz |
| `eq.midGain` | +2.0 dB | +2.0 dB | +2.0 dB |
| `eq.midFreq` | 2.5 kHz | 2.5 kHz | 2.5 kHz |
| `eq.midQ` | Q 0.90 | Q 0.90 | Q 0.90 |
| `eq.highGain` | -1.5 dB | -1.5 dB | -1.5 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 40% | 40% | 40% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -27 dB | -27 dB | -30 dB |
| `comp.ratio` ◆ | 4.0:1 | 5.0:1 | 6.5:1 |
| `comp.attack` | 5 ms | 5 ms | 5 ms |
| `comp.release` | 100 ms | 100 ms | 100 ms |
| `comp.makeup` | 4.0 dB | 4.0 dB | 4.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 20% | 32% | 48% |
| `sat.mix` ◆ | 45% | 45% | 55% |
| `sat.tone` | -1.5 dB | -1.5 dB | -1.5 dB |
| `sat.character` | tube | tube | tube |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` | 10% | 10% | 10% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 35% | 35% | 35% |
| `delay.tone` | 2.5 kHz | 2.5 kHz | 2.5 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` ◆ | 14% | 20% | 26% |
| `reverb.decay` ◆ | 2.6 s | 2.6 s | 3.2 s |
| `reverb.predelay` | 35 ms | 35 ms | 35 ms |
| `reverb.tone` | 3.5 kHz | 3.5 kHz | 3.5 kHz |
| `global.output` ◆ | +5.5 dB | +6.0 dB | +8.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="plugg-ambient"></a>
## Plugg Ambient

- **ID:** `plugg-ambient` · **Category:** Underground · **Preset version:** 1
- **Sonic identity:** Floating, understated vocal inside generous reverb and delay; soft top, no distortion.
- **Intended use:** Ambient / dream plugg and cloud-rap vocals.
- **Description:** Soft tuning (retune 22 ms, medium humanize), gentle 2.5:1 compression, +1.5 dB air, long dark hall (3.2 s, 50 ms pre-delay) and a filtered 1/4-dotted ping-pong; width on the effects.
- **Recommended input:** Soft, breathy sung or murmured vocal; set Key/Scale to the beat.
- **Mix recommendations:** Pre-delay keeps words ahead of the wash. Shifter +2 st (formant 0) for a pitched-up variant.
- **Limitations:** No effects ducking in this chain; lower Reverb Mix if lyrics must be clear.
- **Key / scale:** Song key — not documented.

**Reference characteristics**

- _Widely described_ — Ambient plugg: "generous reverb and delay for a floating feel" (wiki-style sources).
- _Widely described_ — Dream plugg vocals: "melodic and reverb-kissed, often autotuned and understated".
- _Widely described_ — "Pitched-up vocals" mentioned — optional, off by default here.
- _Inference_ — Values are interpretation.

**Processing chain (Medium)**

1. Auto-Tune (retune 22 ms, humanize 45 %, amount 100 %)
2. EQ (HPF 100 Hz, low -1 dB @ 250 Hz, mid -1 dB @ 3000 Hz, high 1.5 dB @ 11000 Hz)
3. De-esser (6500 Hz, 30 %)
4. Compressor (-22 dB, 2.5:1, 15/200 ms, +2 dB)
5. Chorus (12 %)
6. Delay (1/4d, 16 %, fb 40 %)
7. Reverb (3.2 s, 32 %, pre 50 ms)
8. Output 3.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` | 22 ms | 22 ms | 22 ms |
| `autotune.humanize` | 45% | 45% | 45% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 60 ms | 60 ms | 60 ms |
| `shifter.on` ◆ | Off | Off | On |
| `shifter.pitch` ◆ | +0.0 st | +0.0 st | +2.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 100 Hz | 100 Hz | 100 Hz |
| `eq.lowGain` | -1.0 dB | -1.0 dB | -1.0 dB |
| `eq.lowFreq` | 250 Hz | 250 Hz | 250 Hz |
| `eq.midGain` | -1.0 dB | -1.0 dB | -1.0 dB |
| `eq.midFreq` | 3.0 kHz | 3.0 kHz | 3.0 kHz |
| `eq.midQ` | Q 0.80 | Q 0.80 | Q 0.80 |
| `eq.highGain` | +1.5 dB | +1.5 dB | +1.5 dB |
| `eq.highFreq` | 11.0 kHz | 11.0 kHz | 11.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 30% | 30% | 30% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` | -22 dB | -22 dB | -22 dB |
| `comp.ratio` | 2.5:1 | 2.5:1 | 2.5:1 |
| `comp.attack` | 15 ms | 15 ms | 15 ms |
| `comp.release` | 200 ms | 200 ms | 200 ms |
| `comp.makeup` | 2.0 dB | 2.0 dB | 2.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | Off | Off | Off |
| `sat.drive` | 0% | 0% | 0% |
| `sat.mix` | 50% | 50% | 50% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` ◆ | Off | On | On |
| `chorus.mix` | 12% | 12% | 12% |
| `chorus.rate` | 0.4 Hz | 0.4 Hz | 0.4 Hz |
| `chorus.depth` | 25% | 25% | 25% |
| `delay.on` | On | On | On |
| `delay.mix` ◆ | 10% | 16% | 22% |
| `delay.division` | 1/4d | 1/4d | 1/4d |
| `delay.feedback` ◆ | 40% | 40% | 50% |
| `delay.tone` | 3.0 kHz | 3.0 kHz | 3.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` ◆ | 22% | 32% | 40% |
| `reverb.decay` ◆ | 2.4 s | 3.2 s | 4.0 s |
| `reverb.predelay` | 50 ms | 50 ms | 50 ms |
| `reverb.tone` | 4.5 kHz | 4.5 kHz | 4.5 kHz |
| `global.output` ◆ | +3.0 dB | +3.5 dB | +3.0 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 120% | 120% | 120% |

◆ = differs between variants.
</details>

---

<a id="hyperpop-bright"></a>
## Hyperpop Bright

- **ID:** `hyperpop-bright` · **Category:** Underground · **Preset version:** 1
- **Sonic identity:** Obvious-effect hard Auto-Tune, very bright, crushed edges and wide doubles.
- **Intended use:** Hyperpop / digicore leads (100 gecs-style processing; glaive-style takes are less processed).
- **Description:** Retune 0 ms / humanize 0, +2 st pitch with formant preserved, +3.5 dB air and presence, strong de-essing, 4:1 compression, hard-clip saturation ~25 % wet, light 12-bit crunch, short bright plate, 1/8 delay, doubles.
- **Recommended input:** Dry, in-tune-ish vocal; set Key/Scale to the song (hard tuning to the wrong key sounds broken).
- **Mix recommendations:** Use the Natural variant for glaive-style, lighter processing.
- **Limitations:** Pitch shift not rendered in the browser prototype.
- **Key / scale:** Song key — not documented.

**Reference characteristics**

- _Documented_ — Hyperpop: "heavily processed" vocals; autotune and pitch shifter are typical (Wikipedia).
- _Widely described_ — Autotune used "as an obvious effect" (secondary guides).
- _Documented_ — 100 gecs still heavily Auto-Tuned, later not pitched up (FADER).
- _Documented_ — glaive's vocals reportedly not heavily processed (AltPress via Wikipedia).
- _Inference_ — Values are interpretation.

**Processing chain (Medium)**

1. Auto-Tune (retune 0 ms, humanize 0 %, amount 100 %)
2. Pitch/Formant (+2 st, formant +0 st, 8-bit 12-bit / 1x digital 15 %)
3. EQ (HPF 120 Hz, low -1.5 dB @ 300 Hz, mid 2 dB @ 4500 Hz, high 3.5 dB @ 10000 Hz)
4. De-esser (7500 Hz, 60 %)
5. Compressor (-26 dB, 4:1, 4/80 ms, +3.5 dB)
6. Saturation (hard, drive 30 %, mix 25 %)
7. Doubler (22 %, ±10 ct)
8. Delay (1/8, 10 %, fb 25 %)
9. Reverb (1 s, 12 %, pre 15 ms)
10. Output 5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 12 ms | 0 ms | 0 ms |
| `autotune.humanize` ◆ | 20% | 0% | 0% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 5 ms | 5 ms | 5 ms |
| `shifter.on` ◆ | Off | On | On |
| `shifter.pitch` ◆ | +0.0 st | +2.0 st | +4.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` ◆ | Off | On | On |
| `shifter.bitDepth` ◆ | 12 bit | 12 bit | 8 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | digital | digital | digital |
| `shifter.bitMix` ◆ | 15% | 15% | 30% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 120 Hz | 120 Hz | 120 Hz |
| `eq.lowGain` | -1.5 dB | -1.5 dB | -1.5 dB |
| `eq.lowFreq` | 300 Hz | 300 Hz | 300 Hz |
| `eq.midGain` | +2.0 dB | +2.0 dB | +2.0 dB |
| `eq.midFreq` | 4.5 kHz | 4.5 kHz | 4.5 kHz |
| `eq.midQ` | Q 0.90 | Q 0.90 | Q 0.90 |
| `eq.highGain` ◆ | +2.5 dB | +3.5 dB | +4.5 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 7.5 kHz | 7.5 kHz | 7.5 kHz |
| `deess.amount` ◆ | 60% | 60% | 72% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` | -26 dB | -26 dB | -26 dB |
| `comp.ratio` | 4.0:1 | 4.0:1 | 4.0:1 |
| `comp.attack` | 4 ms | 4 ms | 4 ms |
| `comp.release` | 80 ms | 80 ms | 80 ms |
| `comp.makeup` | 3.5 dB | 3.5 dB | 3.5 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 12% | 30% | 50% |
| `sat.mix` ◆ | 25% | 25% | 35% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | hard | hard | hard |
| `double.on` | On | On | On |
| `double.mix` ◆ | 12% | 22% | 22% |
| `double.detune` | 10 ct | 10 ct | 10 ct |
| `double.delay` | 14 ms | 14 ms | 14 ms |
| `double.width` | 100% | 100% | 100% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` | 10% | 10% | 10% |
| `delay.division` | 1/8 | 1/8 | 1/8 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 12% | 12% | 12% |
| `reverb.decay` | 1.0 s | 1.0 s | 1.0 s |
| `reverb.predelay` | 15 ms | 15 ms | 15 ms |
| `reverb.tone` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `global.output` | +5.0 dB | +5.0 dB | +5.0 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 115% | 115% | 115% |

◆ = differs between variants.
</details>

---

<a id="jersey-club-cut"></a>
## Jersey Club Cut

- **ID:** `jersey-club-cut` · **Category:** Underground · **Preset version:** 1
- **Sonic identity:** Dry, tight, transient-forward vocal for chops and stabs.
- **Intended use:** Vocals and vocal chops over 130-140 BPM Jersey club.
- **Description:** Fast 4:1 compression with short release, presence +2.5 dB, HPF 150 Hz, light-medium tuning (retune 15 ms), almost no reverb, optional 1/16 throws at low mix.
- **Recommended input:** Short, rhythmic vocal phrases; set Tempo to the track for the 1/16 delay.
- **Mix recommendations:** Real chopping/stutter is an editing task (no chop module in this app).
- **Limitations:** Static preset — it cannot create chops by itself.
- **Key / scale:** Song key — not documented.

**Reference characteristics**

- _Widely described_ — Jersey club: ~130-140 BPM; vocal chops are very short stabs repeated in rapid runs (genre guides; sources conflict on kick pattern).
- _Inference_ — Values are interpretation; no engineer-level source found.

**Processing chain (Medium)**

1. Auto-Tune (retune 15 ms, humanize 20 %, amount 100 %)
2. EQ (HPF 150 Hz, low -1 dB @ 300 Hz, mid 2.5 dB @ 3000 Hz, high 1.5 dB @ 10000 Hz)
3. De-esser (6500 Hz, 38 %)
4. Compressor (-25 dB, 4:1, 2/50 ms, +3 dB)
5. Saturation (tape, drive 12 %, mix 35 %)
6. Delay (1/16, 7 %, fb 20 %)
7. Reverb (0.5 s, 5 %, pre 0 ms)
8. Output 5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 25 ms | 15 ms | 5 ms |
| `autotune.humanize` | 20% | 20% | 20% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 15 ms | 15 ms | 15 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 150 Hz | 150 Hz | 150 Hz |
| `eq.lowGain` | -1.0 dB | -1.0 dB | -1.0 dB |
| `eq.lowFreq` | 300 Hz | 300 Hz | 300 Hz |
| `eq.midGain` | +2.5 dB | +2.5 dB | +2.5 dB |
| `eq.midFreq` | 3.0 kHz | 3.0 kHz | 3.0 kHz |
| `eq.midQ` | Q 0.90 | Q 0.90 | Q 0.90 |
| `eq.highGain` | +1.5 dB | +1.5 dB | +1.5 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 38% | 38% | 38% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -25 dB | -25 dB | -28 dB |
| `comp.ratio` ◆ | 3.0:1 | 4.0:1 | 6.0:1 |
| `comp.attack` ◆ | 2 ms | 2 ms | 1 ms |
| `comp.release` | 50 ms | 50 ms | 50 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 12% | 12% | 25% |
| `sat.mix` | 35% | 35% | 35% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` ◆ | Off | On | On |
| `delay.mix` ◆ | 7% | 7% | 12% |
| `delay.division` | 1/16 | 1/16 | 1/16 |
| `delay.feedback` | 20% | 20% | 20% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 5% | 5% | 5% |
| `reverb.decay` | 0.5 s | 0.5 s | 0.5 s |
| `reverb.predelay` | 0 ms | 0 ms | 0 ms |
| `reverb.tone` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `global.output` ◆ | +4.0 dB | +5.0 dB | +8.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="phonk-grit"></a>
## Phonk Grit

- **ID:** `phonk-grit` · **Category:** Underground · **Preset version:** 1
- **Sonic identity:** Band-limited, distorted, Memphis-tape vocal texture — a sound, not a lead.
- **Intended use:** Phonk / drift phonk vocal samples and textures.
- **Description:** HPF 230 Hz, LPF 7 kHz, heavy tape drive ~50 % wet, 8-bit warm crunch at 35 %, 6:1 slow-release compression, dark short reverb and a dark 1/8 echo, near-mono.
- **Recommended input:** Short vocal phrases or samples; lyrics intelligibility is not the goal.
- **Mix recommendations:** Aggressive variant adds a "screwed" -3 st pitch (formant follows).
- **Limitations:** Pitch shift not rendered in the browser prototype.
- **Key / scale:** Song key — not documented (phonk often uses minor/phrygian-flavoured loops, unverified).

**Reference characteristics**

- _Documented_ — Phonk: Memphis rap-inspired vocals, chopped and screwed production (Wikipedia).
- _Documented_ — Drift phonk: distorted sounds that often make sampled lyrics unrecognisable (Wikipedia).
- _Inference_ — Values are interpretation.

**Processing chain (Medium)**

1. Pitch/Formant (+0 st, formant +0 st, 8-bit 8-bit / 3x warm 35 %)
2. EQ (HPF 230 Hz, LPF 7000 Hz, low 0 dB @ 180 Hz, mid 3 dB @ 1200 Hz, high -2 dB @ 6000 Hz)
3. De-esser (6500 Hz, 30 %)
4. Compressor (-28 dB, 6:1, 10/350 ms, +3.5 dB)
5. Saturation (tape, drive 55 %, mix 50 %)
6. Delay (1/8, 10 %, fb 30 %)
7. Reverb (0.9 s, 8 %, pre 5 ms)
8. Output 9 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | Off | Off | Off |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` | 25 ms | 25 ms | 25 ms |
| `autotune.humanize` | 20% | 20% | 20% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 30 ms | 30 ms | 30 ms |
| `shifter.on` | On | On | On |
| `shifter.pitch` ◆ | +0.0 st | +0.0 st | -3.0 st |
| `shifter.formant` ◆ | +0.0 st | +0.0 st | -3.0 st |
| `shifter.bitMode` | On | On | On |
| `shifter.bitDepth` | 8 bit | 8 bit | 8 bit |
| `shifter.srReduce` ◆ | 3x | 3x | 4x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` ◆ | 15% | 35% | 45% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` ◆ | 180 Hz | 230 Hz | 230 Hz |
| `eq.lowGain` | +0.0 dB | +0.0 dB | +0.0 dB |
| `eq.lowFreq` | 180 Hz | 180 Hz | 180 Hz |
| `eq.midGain` | +3.0 dB | +3.0 dB | +3.0 dB |
| `eq.midFreq` | 1.2 kHz | 1.2 kHz | 1.2 kHz |
| `eq.midQ` | Q 0.80 | Q 0.80 | Q 0.80 |
| `eq.highGain` | -2.0 dB | -2.0 dB | -2.0 dB |
| `eq.highFreq` | 6.0 kHz | 6.0 kHz | 6.0 kHz |
| `eq.lpf` ◆ | 9.0 kHz | 7.0 kHz | 5.5 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 30% | 30% | 30% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` | -28 dB | -28 dB | -28 dB |
| `comp.ratio` ◆ | 4.5:1 | 6.0:1 | 6.0:1 |
| `comp.attack` | 10 ms | 10 ms | 10 ms |
| `comp.release` | 350 ms | 350 ms | 350 ms |
| `comp.makeup` | 3.5 dB | 3.5 dB | 3.5 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 35% | 55% | 75% |
| `sat.mix` ◆ | 50% | 50% | 60% |
| `sat.tone` | -1.0 dB | -1.0 dB | -1.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` | 10% | 10% | 10% |
| `delay.division` | 1/8 | 1/8 | 1/8 |
| `delay.feedback` | 30% | 30% | 30% |
| `delay.tone` | 2.0 kHz | 2.0 kHz | 2.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 8% | 8% | 8% |
| `reverb.decay` | 0.9 s | 0.9 s | 0.9 s |
| `reverb.predelay` | 5 ms | 5 ms | 5 ms |
| `reverb.tone` | 3.0 kHz | 3.0 kHz | 3.0 kHz |
| `global.output` ◆ | +8.0 dB | +9.0 dB | +9.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 60% | 60% | 60% |

◆ = differs between variants.
</details>

---

<a id="reggaeton-auto"></a>
## Reggaeton Auto

- **ID:** `reggaeton-auto` · **Category:** Underground · **Preset version:** 1
- **Sonic identity:** Polished, bright, audibly tuned lead with loosely-aligned stacked doubles.
- **Intended use:** Reggaeton / Latin trap leads and hooks.
- **Description:** Retune 8 ms, low humanize; +2.5 dB air, presence, tidy 300 Hz, HPF 100 Hz; clean 3.5:1 compression; no audible distortion; doubles ±9 ct / 20 ms panned wide; medium plate and 1/8 delay.
- **Recommended input:** Clean dry lead; record real doubles where possible and use the Doubler as support.
- **Mix recommendations:** Set Key/Scale to the song. Tempo matters for the 1/8 delay (reggaeton ~90-100 BPM).
- **Limitations:** Doubler is a simulated double, not a real second take.
- **Key / scale:** Song key — not documented.

**Reference characteristics**

- _Documented_ — Reggaeton technique: stacked doubles and harmonies aligned in pairs, not all tightly (Jose "Hyde" Cotto, Mix).
- _Documented_ — La Paciencia (Bad Bunny's engineer) mixes the voice "to make sure everything sounds perfect" (Billboard).
- _Inference_ — Auto-Tune as an audible effect; many stacked voices (hobbyist forum claims).
- _Inference_ — No tuning-speed source for Bad Bunny / J Balvin / Ozuna — values are interpretation.

**Processing chain (Medium)**

1. Auto-Tune (retune 8 ms, humanize 15 %, amount 100 %)
2. EQ (HPF 100 Hz, low -1.5 dB @ 300 Hz, mid 1.5 dB @ 4000 Hz, high 2.5 dB @ 11000 Hz)
3. De-esser (7000 Hz, 40 %)
4. Compressor (-24 dB, 3.5:1, 8/110 ms, +3 dB)
5. Doubler (24 %, ±9 ct)
6. Delay (1/8, 9 %, fb 25 %)
7. Reverb (1.4 s, 14 %, pre 25 ms)
8. Output 4 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 20 ms | 8 ms | 2 ms |
| `autotune.humanize` ◆ | 30% | 15% | 5% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 20 ms | 20 ms | 20 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 100 Hz | 100 Hz | 100 Hz |
| `eq.lowGain` | -1.5 dB | -1.5 dB | -1.5 dB |
| `eq.lowFreq` | 300 Hz | 300 Hz | 300 Hz |
| `eq.midGain` | +1.5 dB | +1.5 dB | +1.5 dB |
| `eq.midFreq` | 4.0 kHz | 4.0 kHz | 4.0 kHz |
| `eq.midQ` | Q 0.80 | Q 0.80 | Q 0.80 |
| `eq.highGain` ◆ | +2.0 dB | +2.5 dB | +3.5 dB |
| `eq.highFreq` | 11.0 kHz | 11.0 kHz | 11.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `deess.amount` ◆ | 40% | 40% | 48% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -24 dB | -24 dB | -27 dB |
| `comp.ratio` ◆ | 3.5:1 | 3.5:1 | 4.5:1 |
| `comp.attack` | 8 ms | 8 ms | 8 ms |
| `comp.release` | 110 ms | 110 ms | 110 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | Off | Off | Off |
| `sat.drive` | 0% | 0% | 0% |
| `sat.mix` | 50% | 50% | 50% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | On | On | On |
| `double.mix` ◆ | 14% | 24% | 32% |
| `double.detune` | 9 ct | 9 ct | 9 ct |
| `double.delay` | 20 ms | 20 ms | 20 ms |
| `double.width` | 95% | 95% | 95% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` | 9% | 9% | 9% |
| `delay.division` | 1/8 | 1/8 | 1/8 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 14% | 14% | 14% |
| `reverb.decay` | 1.4 s | 1.4 s | 1.4 s |
| `reverb.predelay` | 25 ms | 25 ms | 25 ms |
| `reverb.tone` | 8.0 kHz | 8.0 kHz | 8.0 kHz |
| `global.output` ◆ | +4.0 dB | +4.0 dB | +6.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="drill-dark"></a>
## Drill Dark

- **ID:** `drill-dark` · **Category:** Underground · **Preset version:** 1
- **Sonic identity:** Dry, dark-but-intelligible, upfront drill vocal — tuning off.
- **Intended use:** UK / Brooklyn drill verses (Pop Smoke, Central Cee, Fivio Foreign lanes).
- **Description:** Tuning off; 4:1 medium-attack compression; presence +2 dB at 2.5 kHz, low-mid body, ≤ +0.5 dB air, HPF 90 Hz; light tube rasp; 1/16 slapback and a small dark room (≤ 8 %).
- **Recommended input:** Dry rap vocal with strong delivery.
- **Mix recommendations:** Sit the vocal into the beat rather than far on top (per the Pop Smoke anecdote).
- **Limitations:** Raspy/dark timbre is mostly the performer's voice; processing cannot create it.
- **Key / scale:** Not relevant (tuning off).

**Reference characteristics**

- _Documented_ — Central Cee's vocals delivered dry; tuning in drill is rare unless sung (Sean Donoghue, Sound On Sound).
- _Widely described_ — Drill avoids Auto-Tune in favour of expressive delivery (production guides).
- _Documented_ — Pop Smoke: "I need to fight the beat"; careful his vocals weren't too loud (Complex).
- _Inference_ — Values are interpretation.

**Processing chain (Medium)**

1. EQ (HPF 90 Hz, low 1 dB @ 200 Hz, mid 2 dB @ 2500 Hz, high 0.5 dB @ 10000 Hz)
2. De-esser (6500 Hz, 32 %)
3. Compressor (-25 dB, 4:1, 12/100 ms, +3 dB)
4. Saturation (tube, drive 18 %, mix 35 %)
5. Delay (1/16, 6 %, fb 10 %)
6. Reverb (0.6 s, 7 %, pre 5 ms)
7. Output 4.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | Off | Off | Off |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` | 25 ms | 25 ms | 25 ms |
| `autotune.humanize` | 20% | 20% | 20% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 30 ms | 30 ms | 30 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 90 Hz | 90 Hz | 90 Hz |
| `eq.lowGain` | +1.0 dB | +1.0 dB | +1.0 dB |
| `eq.lowFreq` | 200 Hz | 200 Hz | 200 Hz |
| `eq.midGain` ◆ | +2.0 dB | +2.0 dB | +3.0 dB |
| `eq.midFreq` | 2.5 kHz | 2.5 kHz | 2.5 kHz |
| `eq.midQ` | Q 0.90 | Q 0.90 | Q 0.90 |
| `eq.highGain` | +0.5 dB | +0.5 dB | +0.5 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 32% | 32% | 32% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -22 dB | -25 dB | -28 dB |
| `comp.ratio` ◆ | 3.0:1 | 4.0:1 | 5.5:1 |
| `comp.attack` ◆ | 12 ms | 12 ms | 8 ms |
| `comp.release` | 100 ms | 100 ms | 100 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 8% | 18% | 30% |
| `sat.mix` | 35% | 35% | 35% |
| `sat.tone` | -1.0 dB | -1.0 dB | -1.0 dB |
| `sat.character` | tube | tube | tube |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` ◆ | Off | On | On |
| `delay.mix` | 6% | 6% | 6% |
| `delay.division` | 1/16 | 1/16 | 1/16 |
| `delay.feedback` | 10% | 10% | 10% |
| `delay.tone` | 3.0 kHz | 3.0 kHz | 3.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 7% | 7% | 7% |
| `reverb.decay` | 0.6 s | 0.6 s | 0.6 s |
| `reverb.predelay` | 5 ms | 5 ms | 5 ms |
| `reverb.tone` | 4.5 kHz | 4.5 kHz | 4.5 kHz |
| `global.output` ◆ | +2.0 dB | +4.5 dB | +7.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="trap-sing"></a>
## Trap Sing

- **ID:** `trap-sing` · **Category:** Underground · **Preset version:** 1
- **Sonic identity:** Always-on, melodic tuning into a warm tube front end with a quarter-note delay and plate.
- **Intended use:** Melodic trap singing (Future / Young Thug / Gunna / Lil Baby lanes).
- **Description:** Retune 18 ms, low-medium humanize; tube saturation (low drive); 3.5:1 optical-style compression (slower attack/release); HPF 90 Hz, -1.5 dB at 300 Hz, presence and air +2 dB; 1/4 delay 12 % and medium plate.
- **Recommended input:** Melodic sung/rapped vocal; set Key/Scale to the beat.
- **Mix recommendations:** Set Tempo so the 1/4 delay locks to the beat.
- **Limitations:** Not the engineers' exact settings; hardware is only loosely approximated.
- **Key / scale:** Song key — not documented.

**Reference characteristics**

- _Documented_ — Future monitors with Auto-Tune, a quarter-note delay and reverb while tracking; Auto-Tune always on (Seth Firkins, RBMA/Paste).
- _Documented_ — U 87 Ai -> Neve 1073 -> Tube-Tech CL1B on one session (Seth Firkins).
- _Documented_ — Firkins: settings below ~15 (Antares scale) start to sound robotic — not necessarily ms.
- _Documented_ — Young Thug: one chain, settings per artist (Alex Tumay). Thug retune numbers online are unverified.
- _Inference_ — Tube/optical front end is a loose model of the documented 1073 -> CL1B; values are interpretation.

**Processing chain (Medium)**

1. Auto-Tune (retune 18 ms, humanize 25 %, amount 100 %)
2. EQ (HPF 90 Hz, low -1.5 dB @ 300 Hz, mid 2 dB @ 3500 Hz, high 2 dB @ 11000 Hz)
3. De-esser (6500 Hz, 36 %)
4. Compressor (-24 dB, 3.5:1, 15/200 ms, +3 dB)
5. Saturation (tube, drive 15 %, mix 45 %)
6. Delay (1/4, 12 %, fb 30 %)
7. Reverb (1.5 s, 15 %, pre 25 ms)
8. Output 4 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 28 ms | 18 ms | 6 ms |
| `autotune.humanize` ◆ | 40% | 25% | 10% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 30 ms | 30 ms | 30 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 90 Hz | 90 Hz | 90 Hz |
| `eq.lowGain` | -1.5 dB | -1.5 dB | -1.5 dB |
| `eq.lowFreq` | 300 Hz | 300 Hz | 300 Hz |
| `eq.midGain` | +2.0 dB | +2.0 dB | +2.0 dB |
| `eq.midFreq` | 3.5 kHz | 3.5 kHz | 3.5 kHz |
| `eq.midQ` | Q 0.80 | Q 0.80 | Q 0.80 |
| `eq.highGain` | +2.0 dB | +2.0 dB | +2.0 dB |
| `eq.highFreq` | 11.0 kHz | 11.0 kHz | 11.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 36% | 36% | 36% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -24 dB | -24 dB | -27 dB |
| `comp.ratio` ◆ | 3.5:1 | 3.5:1 | 4.5:1 |
| `comp.attack` | 15 ms | 15 ms | 15 ms |
| `comp.release` | 200 ms | 200 ms | 200 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 15% | 15% | 25% |
| `sat.mix` | 45% | 45% | 45% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tube | tube | tube |
| `double.on` | Off | Off | Off |
| `double.mix` | 0% | 0% | 0% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 80% | 80% | 80% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | On | On | On |
| `delay.mix` ◆ | 8% | 12% | 16% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 30% | 30% | 30% |
| `delay.tone` | 4.0 kHz | 4.0 kHz | 4.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` ◆ | 11% | 15% | 15% |
| `reverb.decay` | 1.5 s | 1.5 s | 1.5 s |
| `reverb.predelay` | 25 ms | 25 ms | 25 ms |
| `reverb.tone` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `global.output` ◆ | +4.0 dB | +4.0 dB | +6.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>

---

<a id="westwood-emo"></a>
## Westwood Core

- **ID:** `westwood-emo` · **Category:** Westwood · **Preset version:** 3
- **Artist reference:** Westwood (Spotify artist 3ROUUVgC0l5pYp3wLQQ05v · Apple Music artist 1719387562)
- **Sonic identity:** The shared Westwood signature: melodic, clearly tuned, tight low end with body, extra air, wide doubles, mostly dry.
- **Intended use:** Starting point for any Westwood-style melodic rap / pop-rap vocal.
- **Description:** Medians across all 8 reference songs: Auto-Tune 12 ms with 60 % humanize and instant note changes; HPF 140 Hz, +1 dB body at 250 Hz, -1 dB at 1.4 kHz, +4.5 dB air at 10 kHz; light de-essing; 4:1 compression; light tape; 30 % doubler with 120 % width; short, low reverb.
- **Recommended input:** Dry, close-mic melodic vocal; mid-to-high register suits it best (measured median F0 of the reference vocals: 255 Hz).
- **Mix recommendations:** Pick a song-specific Westwood preset for a closer reading. Press Match with a Westwood song loaded as the reference to fit EQ and dynamics to your voice.
- **Limitations:** Derived from 30-second previews (which section of each song is unknown), separated from full mixes. Auto-Tune is not rendered as audio in the browser prototype. The plugin tunes to A = 440 Hz; Westwood's released vocals sit ~48 cents off that grid, so on a standard-tuned beat leave Key/Scale to your beat.
- **Key / scale:** Your beat's key (the reference songs' keys could not be determined reliably).

**Reference characteristics**

- _Measured_ — All 8 reference previews show pitch correction: 72–91 % of voiced 10 ms frames lie within ±15 cents of a semitone grid (genre baseline median 80 %; dry untuned test vocals 33–36 %, unchanged by the separation step).
- _Measured_ — Versus the genre baseline (median of 8 vs 7 songs): -7 dB at 98 Hz and -10 dB at 124 Hz (tight low end), +2 to +3 dB at 200–260 Hz (body), +3 dB at 9.8 kHz and +6 dB at 12.5 kHz (air); centroid 1527 vs 1355 Hz.
- _Measured_ — Wider vocal image than the baseline: side/mid -10.3 dB vs -15.7 dB (stacked doubles / stereo layers; the analysis cannot tell doubles from harmonies or stereo FX).
- _Measured_ — Every song's pitch grid sits about 48 cents (≈ a quarter-tone) off A = 440 Hz; baseline songs measure 0–1 cents. Cause unknown (beat tuning or whole-mix pitch change).
- _Documented_ — Listing sites tag "Glamour" as Pop Rap / Contemporary R&B / Electronic / Rage (Rate Your Music); Apple Music files Westwood under Pop.
- _Inference_ — Parameter values translate the measurements into this plugin's modules (EQ bands locked at 250 Hz / 1.4 kHz / 10 kHz, Auto-Tune fitted with the plugin's own correction model).
- _Measured_ — Auto-Tune fit, median of the 8 per-song fits: retune 12 ms, humanize 60 %, transition 0 ms (per-song fits reproduce each song's measured in-tune ratio and in-note steadiness).
- _Measured_ — Match engine vs the baseline: 0 % reverb proposed for 6 of 8 songs, compression ratio 1.5–3.8:1 (median 2.6:1) on top of already-finished vocals.

**Processing chain (Medium)**

1. Auto-Tune (retune 12 ms, humanize 60 %, amount 100 %)
2. EQ (HPF 140 Hz, low 1 dB @ 250 Hz, mid -1 dB @ 1400 Hz, high 4.5 dB @ 10000 Hz)
3. De-esser (7000 Hz, 25 %)
4. Compressor (-25 dB, 4:1, 8/120 ms, +3 dB)
5. Saturation (tape, drive 12 %, mix 35 %)
6. Doubler (30 %, ±8 ct)
7. Reverb (1.4 s, 5 %, pre 25 ms)
8. Output 5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 22 ms | 12 ms | 4 ms |
| `autotune.humanize` ◆ | 65% | 60% | 25% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 0 ms | 0 ms | 0 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 140 Hz | 140 Hz | 140 Hz |
| `eq.lowGain` | +1.0 dB | +1.0 dB | +1.0 dB |
| `eq.lowFreq` | 250 Hz | 250 Hz | 250 Hz |
| `eq.midGain` | -1.0 dB | -1.0 dB | -1.0 dB |
| `eq.midFreq` | 1.4 kHz | 1.4 kHz | 1.4 kHz |
| `eq.midQ` | Q 1.00 | Q 1.00 | Q 1.00 |
| `eq.highGain` ◆ | +3.0 dB | +4.5 dB | +6.0 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `deess.amount` ◆ | 25% | 25% | 32% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -22 dB | -25 dB | -28 dB |
| `comp.ratio` ◆ | 3.0:1 | 4.0:1 | 5.0:1 |
| `comp.attack` | 8 ms | 8 ms | 8 ms |
| `comp.release` | 120 ms | 120 ms | 120 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 8% | 12% | 18% |
| `sat.mix` | 35% | 35% | 35% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | On | On | On |
| `double.mix` ◆ | 18% | 30% | 40% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 20 ms | 20 ms | 20 ms |
| `double.width` | 100% | 100% | 100% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | Off | Off | Off |
| `delay.mix` | 0% | 0% | 0% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 5% | 5% | 5% |
| `reverb.decay` | 1.4 s | 1.4 s | 1.4 s |
| `reverb.predelay` | 25 ms | 25 ms | 25 ms |
| `reverb.tone` | 9.0 kHz | 9.0 kHz | 9.0 kHz |
| `global.output` ◆ | +2.5 dB | +5.0 dB | +7.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` ◆ | 110% | 120% | 130% |

◆ = differs between variants.
</details>

---

<a id="westwood-rhythmic-dark"></a>
## Westwood Rhythmic Dark

- **ID:** `westwood-rhythmic-dark` · **Category:** Westwood · **Preset version:** 1
- **Artist reference:** Westwood (Spotify artist 3ROUUVgC0l5pYp3wLQQ05v · Apple Music artist 1719387562)
- **Sonic identity:** The darker, rhythm-first reading of "Legroom" and "The Man": forward and dry, looser tuning, less air.
- **Intended use:** Rhythmic melodic verses that should sit forward without sparkle.
- **Description:** Auto-Tune 14 ms, 60 % humanize, instant note changes; HPF 140 Hz, -2 dB below 250 Hz, +1 dB at 1.4 kHz, only +2.5 dB air; 3.5:1 compression with a fast release; tape; 30 % doubler; no reverb.
- **Recommended input:** Rhythmic, close-mic melodic rap.
- **Mix recommendations:** If the beat is bright, keep the air low; if your mic is dull, raise High by 1–2 dB.
- **Limitations:** Derived from 30-second previews (which section of each song is unknown), separated from full mixes. Auto-Tune is not rendered as audio in the browser prototype. The plugin tunes to A = 440 Hz; Westwood's released vocals sit ~48 cents off that grid, so on a standard-tuned beat leave Key/Scale to your beat.
- **Key / scale:** Your beat's key.

**Reference characteristics**

- _Measured_ — All 8 reference previews show pitch correction: 72–91 % of voiced 10 ms frames lie within ±15 cents of a semitone grid (genre baseline median 80 %; dry untuned test vocals 33–36 %, unchanged by the separation step).
- _Measured_ — Versus the genre baseline (median of 8 vs 7 songs): -7 dB at 98 Hz and -10 dB at 124 Hz (tight low end), +2 to +3 dB at 200–260 Hz (body), +3 dB at 9.8 kHz and +6 dB at 12.5 kHz (air); centroid 1527 vs 1355 Hz.
- _Measured_ — Wider vocal image than the baseline: side/mid -10.3 dB vs -15.7 dB (stacked doubles / stereo layers; the analysis cannot tell doubles from harmonies or stereo FX).
- _Measured_ — Every song's pitch grid sits about 48 cents (≈ a quarter-tone) off A = 440 Hz; baseline songs measure 0–1 cents. Cause unknown (beat tuning or whole-mix pitch change).
- _Documented_ — Listing sites tag "Glamour" as Pop Rap / Contemporary R&B / Electronic / Rage (Rate Your Music); Apple Music files Westwood under Pop.
- _Inference_ — Parameter values translate the measurements into this plugin's modules (EQ bands locked at 250 Hz / 1.4 kHz / 10 kHz, Auto-Tune fitted with the plugin's own correction model).
- _Measured_ — Legroom and The Man are the darkest references: centroid 1030 / 1111 Hz (others 1480–1779 Hz), high band -14.0 / -14.3 dB re total (others -9.2 to -11.0).
- _Measured_ — Loosest tuning of the set: 72 % / 73 % of frames within ±15 cents, median 8.2 cents off-grid; fitted retune 12–15 ms with high humanize.
- _Measured_ — Vocal sits forward: vocal stem -2.1 LU (Legroom) and -0.1 LU (The Man) relative to the separated instrumental (set median -3.0 LU).
- _Measured_ — Legroom has the most pitch movement between notes (4.1 jumps per voiced second; set median 2.5) — consistent with busy, rhythmic melodic phrasing.
- _Measured_ — Match engine proposed 0 % (Legroom) and 1.8 % (The Man) reverb relative to the baseline; a constrained search on a test vocal also chose no reverb.

**Processing chain (Medium)**

1. Auto-Tune (retune 14 ms, humanize 60 %, amount 100 %)
2. EQ (HPF 140 Hz, low -2 dB @ 250 Hz, mid 1 dB @ 1400 Hz, high 2.5 dB @ 10000 Hz)
3. De-esser (6500 Hz, 25 %)
4. Compressor (-24 dB, 3.5:1, 8/110 ms, +3 dB)
5. Saturation (tape, drive 14 %, mix 35 %)
6. Doubler (30 %, ±8 ct)
7. Output 4 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 24 ms | 14 ms | 6 ms |
| `autotune.humanize` ◆ | 70% | 60% | 35% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 0 ms | 0 ms | 0 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 140 Hz | 140 Hz | 140 Hz |
| `eq.lowGain` | -2.0 dB | -2.0 dB | -2.0 dB |
| `eq.lowFreq` | 250 Hz | 250 Hz | 250 Hz |
| `eq.midGain` | +1.0 dB | +1.0 dB | +1.0 dB |
| `eq.midFreq` | 1.4 kHz | 1.4 kHz | 1.4 kHz |
| `eq.midQ` | Q 1.00 | Q 1.00 | Q 1.00 |
| `eq.highGain` | +2.5 dB | +2.5 dB | +2.5 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 25% | 25% | 25% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -21 dB | -24 dB | -28 dB |
| `comp.ratio` ◆ | 2.5:1 | 3.5:1 | 5.0:1 |
| `comp.attack` | 8 ms | 8 ms | 8 ms |
| `comp.release` ◆ | 110 ms | 110 ms | 80 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 8% | 14% | 22% |
| `sat.mix` | 35% | 35% | 35% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | On | On | On |
| `double.mix` ◆ | 18% | 30% | 38% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 20 ms | 20 ms | 20 ms |
| `double.width` | 100% | 100% | 100% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | Off | Off | Off |
| `delay.mix` | 0% | 0% | 0% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | Off | Off | Off |
| `reverb.mix` | 0% | 0% | 0% |
| `reverb.decay` | 1.2 s | 1.2 s | 1.2 s |
| `reverb.predelay` | 20 ms | 20 ms | 20 ms |
| `reverb.tone` | 8.0 kHz | 8.0 kHz | 8.0 kHz |
| `global.output` ◆ | +1.5 dB | +4.0 dB | +7.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` ◆ | 110% | 120% | 120% |

◆ = differs between variants.
</details>

---

<a id="westwood-polished-melody"></a>
## Westwood Polished Melody

- **ID:** `westwood-polished-melody` · **Category:** Westwood · **Preset version:** 1
- **Artist reference:** Westwood (Spotify artist 3ROUUVgC0l5pYp3wLQQ05v · Apple Music artist 1719387562)
- **Sonic identity:** The tight, glossy melodic reading of "Ur All Mine" and "Separation": the hardest tuning of the set, bright and wide.
- **Intended use:** Sung hooks and melodic verses that should sound polished and fully in tune.
- **Description:** Auto-Tune 5 ms, 40 % humanize, 10 ms transitions; HPF 140 Hz, flat body, -0.5 dB at 1.4 kHz, +5 dB air; 4:1 compression; light tape; 35 % doubler with 125 % width; very little reverb.
- **Recommended input:** Sung, sustained melodic vocal with a clean top end; set Key/Scale to the beat before tuning.
- **Mix recommendations:** Natural keeps a little drift; Aggressive is a near-instant, hard-tuned reading.
- **Limitations:** Derived from 30-second previews (which section of each song is unknown), separated from full mixes. Auto-Tune is not rendered as audio in the browser prototype. The plugin tunes to A = 440 Hz; Westwood's released vocals sit ~48 cents off that grid, so on a standard-tuned beat leave Key/Scale to your beat.
- **Key / scale:** Your beat's key.

**Reference characteristics**

- _Measured_ — All 8 reference previews show pitch correction: 72–91 % of voiced 10 ms frames lie within ±15 cents of a semitone grid (genre baseline median 80 %; dry untuned test vocals 33–36 %, unchanged by the separation step).
- _Measured_ — Versus the genre baseline (median of 8 vs 7 songs): -7 dB at 98 Hz and -10 dB at 124 Hz (tight low end), +2 to +3 dB at 200–260 Hz (body), +3 dB at 9.8 kHz and +6 dB at 12.5 kHz (air); centroid 1527 vs 1355 Hz.
- _Measured_ — Wider vocal image than the baseline: side/mid -10.3 dB vs -15.7 dB (stacked doubles / stereo layers; the analysis cannot tell doubles from harmonies or stereo FX).
- _Measured_ — Every song's pitch grid sits about 48 cents (≈ a quarter-tone) off A = 440 Hz; baseline songs measure 0–1 cents. Cause unknown (beat tuning or whole-mix pitch change).
- _Documented_ — Listing sites tag "Glamour" as Pop Rap / Contemporary R&B / Electronic / Rage (Rate Your Music); Apple Music files Westwood under Pop.
- _Inference_ — Parameter values translate the measurements into this plugin's modules (EQ bands locked at 250 Hz / 1.4 kHz / 10 kHz, Auto-Tune fitted with the plugin's own correction model).
- _Measured_ — Tightest tuning of the set: 91 % (Ur All Mine) and 87 % (Separation) of frames within ±15 cents, median 3.3 / 3.9 cents off-grid, in-note steadiness 5.3 / 6.6 cents.
- _Measured_ — Auto-Tune fit: Ur All Mine retune 4 ms / humanize 70 % / transition 10 ms; Separation 6 ms / 20 % / 10 ms (simulated stats match within 0.03 and 0.5 cents).
- _Measured_ — Brighter than the dark pair: centroid 1553 / 1480 Hz; match vs baseline proposed +8.5 / +7.8 dB at 10 kHz (median over 7 baseline vocals).
- _Documented_ — "Separation" features onlywoke; which voice(s) the 30-second preview contains is not known.

**Processing chain (Medium)**

1. Auto-Tune (retune 5 ms, humanize 40 %, amount 100 %)
2. EQ (HPF 140 Hz, low 0 dB @ 250 Hz, mid -0.5 dB @ 1400 Hz, high 5 dB @ 10000 Hz)
3. De-esser (7000 Hz, 30 %)
4. Compressor (-24 dB, 4:1, 8/120 ms, +3 dB)
5. Saturation (tape, drive 10 %, mix 30 %)
6. Doubler (35 %, ±7 ct)
7. Reverb (1.4 s, 4 %, pre 25 ms)
8. Output 4.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 14 ms | 5 ms | 2 ms |
| `autotune.humanize` ◆ | 55% | 40% | 15% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` ◆ | 10 ms | 10 ms | 5 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 140 Hz | 140 Hz | 140 Hz |
| `eq.lowGain` | +0.0 dB | +0.0 dB | +0.0 dB |
| `eq.lowFreq` | 250 Hz | 250 Hz | 250 Hz |
| `eq.midGain` | -0.5 dB | -0.5 dB | -0.5 dB |
| `eq.midFreq` | 1.4 kHz | 1.4 kHz | 1.4 kHz |
| `eq.midQ` | Q 1.00 | Q 1.00 | Q 1.00 |
| `eq.highGain` ◆ | +3.5 dB | +5.0 dB | +6.0 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `deess.amount` ◆ | 30% | 30% | 38% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -21 dB | -24 dB | -28 dB |
| `comp.ratio` ◆ | 3.0:1 | 4.0:1 | 5.0:1 |
| `comp.attack` | 8 ms | 8 ms | 8 ms |
| `comp.release` | 120 ms | 120 ms | 120 ms |
| `comp.makeup` | 3.0 dB | 3.0 dB | 3.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` | 10% | 10% | 10% |
| `sat.mix` | 30% | 30% | 30% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | On | On | On |
| `double.mix` ◆ | 22% | 35% | 45% |
| `double.detune` | 7 ct | 7 ct | 7 ct |
| `double.delay` | 18 ms | 18 ms | 18 ms |
| `double.width` | 100% | 100% | 100% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | Off | Off | Off |
| `delay.mix` | 0% | 0% | 0% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 4% | 4% | 4% |
| `reverb.decay` | 1.4 s | 1.4 s | 1.4 s |
| `reverb.predelay` | 25 ms | 25 ms | 25 ms |
| `reverb.tone` | 9.5 kHz | 9.5 kHz | 9.5 kHz |
| `global.output` ◆ | +2.0 dB | +4.5 dB | +7.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` ◆ | 112% | 125% | 130% |

◆ = differs between variants.
</details>

---

<a id="westwood-wide-ambient"></a>
## Westwood Wide Ambient

- **ID:** `westwood-wide-ambient` · **Category:** Westwood · **Preset version:** 1
- **Artist reference:** Westwood (Spotify artist 3ROUUVgC0l5pYp3wLQQ05v · Apple Music artist 1719387562)
- **Sonic identity:** The spacious reading of "Right Now" and "Something 2 Prove": widest image, longest ambience, scooped mids, most air.
- **Intended use:** Big melodic hooks and atmospheric verses.
- **Description:** Auto-Tune 11 ms, 15 % humanize; HPF 140 Hz, -2 dB below 250 Hz, -3 dB at 1.4 kHz, +5 dB air; 4.5:1 compression; more tape drive; 40 % doubler with 130 % width; 2.7 s reverb at 14 %.
- **Recommended input:** Melodic hook or verse with space around it in the beat.
- **Mix recommendations:** Set the tempo if you add delay. Lower Reverb Mix on dense beats.
- **Limitations:** Derived from 30-second previews (which section of each song is unknown), separated from full mixes. Auto-Tune is not rendered as audio in the browser prototype. The plugin tunes to A = 440 Hz; Westwood's released vocals sit ~48 cents off that grid, so on a standard-tuned beat leave Key/Scale to your beat.
- **Key / scale:** Your beat's key.

**Reference characteristics**

- _Measured_ — All 8 reference previews show pitch correction: 72–91 % of voiced 10 ms frames lie within ±15 cents of a semitone grid (genre baseline median 80 %; dry untuned test vocals 33–36 %, unchanged by the separation step).
- _Measured_ — Versus the genre baseline (median of 8 vs 7 songs): -7 dB at 98 Hz and -10 dB at 124 Hz (tight low end), +2 to +3 dB at 200–260 Hz (body), +3 dB at 9.8 kHz and +6 dB at 12.5 kHz (air); centroid 1527 vs 1355 Hz.
- _Measured_ — Wider vocal image than the baseline: side/mid -10.3 dB vs -15.7 dB (stacked doubles / stereo layers; the analysis cannot tell doubles from harmonies or stereo FX).
- _Measured_ — Every song's pitch grid sits about 48 cents (≈ a quarter-tone) off A = 440 Hz; baseline songs measure 0–1 cents. Cause unknown (beat tuning or whole-mix pitch change).
- _Documented_ — Listing sites tag "Glamour" as Pop Rap / Contemporary R&B / Electronic / Rage (Rate Your Music); Apple Music files Westwood under Pop.
- _Inference_ — Parameter values translate the measurements into this plugin's modules (EQ bands locked at 250 Hz / 1.4 kHz / 10 kHz, Auto-Tune fitted with the plugin's own correction model).
- _Measured_ — Right Now has the widest vocal image of the set (side/mid -5.4 dB, L/R correlation 0.56; set median -10.3 dB) and the brightest tone (centroid 1779 Hz).
- _Measured_ — Longest ambience: decay estimates 2.5 s (Right Now) and 2.0 s (Something 2 Prove), set median 1.7 s; match vs baseline proposed reverb 18 % / 3.0 s and 7 % / 2.4 s — the only two songs with clear extra reverb.
- _Measured_ — Match vs baseline proposed -3.9 dB (Right Now) and -1.8 dB (Something 2 Prove) at 1.4 kHz, and the strongest compression (3.8 / 3.4:1).
- _Measured_ — Right Now has the highest noise/grit proxy of the set (spectral flatness 0.14 vs set median 0.05) — breath, distortion or reverb noise; the analysis cannot separate these.
- _Measured_ — Auto-Tune fit: Right Now retune 12 ms / humanize 30 %; Something 2 Prove 10 ms / 0 %.
- _Inference_ — The doubler cannot reach the full width measured on Right Now (it tops out around -10 dB side/mid on the test vocal).

**Processing chain (Medium)**

1. Auto-Tune (retune 11 ms, humanize 15 %, amount 100 %)
2. EQ (HPF 140 Hz, low -2 dB @ 250 Hz, mid -3 dB @ 1400 Hz, high 5 dB @ 10000 Hz)
3. De-esser (7000 Hz, 30 %)
4. Compressor (-25 dB, 4.5:1, 6/120 ms, +3.5 dB)
5. Saturation (tape, drive 18 %, mix 40 %)
6. Doubler (40 %, ±9 ct)
7. Reverb (2.7 s, 14 %, pre 30 ms)
8. Output 5.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 20 ms | 11 ms | 4 ms |
| `autotune.humanize` ◆ | 35% | 15% | 5% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 5 ms | 5 ms | 5 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 140 Hz | 140 Hz | 140 Hz |
| `eq.lowGain` | -2.0 dB | -2.0 dB | -2.0 dB |
| `eq.lowFreq` | 250 Hz | 250 Hz | 250 Hz |
| `eq.midGain` ◆ | -1.5 dB | -3.0 dB | -3.0 dB |
| `eq.midFreq` | 1.4 kHz | 1.4 kHz | 1.4 kHz |
| `eq.midQ` | Q 1.00 | Q 1.00 | Q 1.00 |
| `eq.highGain` ◆ | +5.0 dB | +5.0 dB | +6.0 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `deess.amount` ◆ | 30% | 30% | 38% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -22 dB | -25 dB | -28 dB |
| `comp.ratio` ◆ | 3.5:1 | 4.5:1 | 5.5:1 |
| `comp.attack` | 6 ms | 6 ms | 6 ms |
| `comp.release` | 120 ms | 120 ms | 120 ms |
| `comp.makeup` | 3.5 dB | 3.5 dB | 3.5 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 12% | 18% | 25% |
| `sat.mix` | 40% | 40% | 40% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | On | On | On |
| `double.mix` ◆ | 28% | 40% | 50% |
| `double.detune` | 9 ct | 9 ct | 9 ct |
| `double.delay` | 22 ms | 22 ms | 22 ms |
| `double.width` | 100% | 100% | 100% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | Off | Off | Off |
| `delay.mix` | 0% | 0% | 0% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` ◆ | 10% | 14% | 18% |
| `reverb.decay` ◆ | 2.2 s | 2.7 s | 3.0 s |
| `reverb.predelay` | 30 ms | 30 ms | 30 ms |
| `reverb.tone` | 9.0 kHz | 9.0 kHz | 9.0 kHz |
| `global.output` ◆ | +3.0 dB | +5.5 dB | +7.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` ◆ | 118% | 130% | 130% |

◆ = differs between variants.
</details>

---

<a id="westwood-emotional"></a>
## Westwood Emotional

- **ID:** `westwood-emotional` · **Category:** Westwood · **Preset version:** 1
- **Artist reference:** Westwood (Spotify artist 3ROUUVgC0l5pYp3wLQQ05v · Apple Music artist 1719387562)
- **Sonic identity:** The dynamic reading of "Crying Alive": light compression that keeps the performance's swings, warm body, natural-sounding tuning.
- **Intended use:** Emotional melodic vocals with quiet and loud passages.
- **Description:** Auto-Tune 12 ms, 70 % humanize; HPF 130 Hz, +2.5 dB body at 250 Hz, -1.5 dB at 1.4 kHz, +5 dB air; firmer de-essing; gentle 2:1 compression; tape; 35 % doubler; short reverb.
- **Recommended input:** Expressive sung vocal with real dynamics; do not pre-compress it.
- **Mix recommendations:** Ride the fader for loud sections, or use Aggressive for more control.
- **Limitations:** Derived from 30-second previews (which section of each song is unknown), separated from full mixes. Auto-Tune is not rendered as audio in the browser prototype. The plugin tunes to A = 440 Hz; Westwood's released vocals sit ~48 cents off that grid, so on a standard-tuned beat leave Key/Scale to your beat.
- **Key / scale:** Your beat's key.

**Reference characteristics**

- _Measured_ — All 8 reference previews show pitch correction: 72–91 % of voiced 10 ms frames lie within ±15 cents of a semitone grid (genre baseline median 80 %; dry untuned test vocals 33–36 %, unchanged by the separation step).
- _Measured_ — Versus the genre baseline (median of 8 vs 7 songs): -7 dB at 98 Hz and -10 dB at 124 Hz (tight low end), +2 to +3 dB at 200–260 Hz (body), +3 dB at 9.8 kHz and +6 dB at 12.5 kHz (air); centroid 1527 vs 1355 Hz.
- _Measured_ — Wider vocal image than the baseline: side/mid -10.3 dB vs -15.7 dB (stacked doubles / stereo layers; the analysis cannot tell doubles from harmonies or stereo FX).
- _Measured_ — Every song's pitch grid sits about 48 cents (≈ a quarter-tone) off A = 440 Hz; baseline songs measure 0–1 cents. Cause unknown (beat tuning or whole-mix pitch change).
- _Documented_ — Listing sites tag "Glamour" as Pop Rap / Contemporary R&B / Electronic / Rage (Rate Your Music); Apple Music files Westwood under Pop.
- _Inference_ — Parameter values translate the measurements into this plugin's modules (EQ bands locked at 250 Hz / 1.4 kHz / 10 kHz, Auto-Tune fitted with the plugin's own correction model).
- _Measured_ — Crying Alive has by far the widest level spread of the set: 28.1 dB (others 10.8–13.4 dB) and the widest pitch range (5th–95th percentile 100–498 Hz).
- _Measured_ — Match vs baseline chose the lightest compression of the set on all 7 baseline vocals (1.5:1, threshold -14 dB) and +3.3 dB below 250 Hz.
- _Measured_ — Only song where Match proposed real de-essing (10.7 % median) and a -1.6 dB dip at 1.4 kHz.
- _Measured_ — Auto-Tune fit: retune 12 ms, humanize 70 % (74 % of frames within ±15 cents, in-note steadiness 5.8 cents).
- _Measured_ — Vocal sits further back than most of the set: -4.65 LU relative to the separated instrumental.

**Processing chain (Medium)**

1. Auto-Tune (retune 12 ms, humanize 70 %, amount 100 %)
2. EQ (HPF 130 Hz, low 2.5 dB @ 250 Hz, mid -1.5 dB @ 1400 Hz, high 5 dB @ 10000 Hz)
3. De-esser (6500 Hz, 40 %)
4. Compressor (-18 dB, 2:1, 15/160 ms, +2 dB)
5. Saturation (tape, drive 12 %, mix 35 %)
6. Doubler (35 %, ±8 ct)
7. Reverb (1.6 s, 6 %, pre 25 ms)
8. Output 0.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 24 ms | 12 ms | 5 ms |
| `autotune.humanize` ◆ | 80% | 70% | 45% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 0 ms | 0 ms | 0 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 130 Hz | 130 Hz | 130 Hz |
| `eq.lowGain` | +2.5 dB | +2.5 dB | +2.5 dB |
| `eq.lowFreq` | 250 Hz | 250 Hz | 250 Hz |
| `eq.midGain` | -1.5 dB | -1.5 dB | -1.5 dB |
| `eq.midFreq` | 1.4 kHz | 1.4 kHz | 1.4 kHz |
| `eq.midQ` | Q 1.00 | Q 1.00 | Q 1.00 |
| `eq.highGain` | +5.0 dB | +5.0 dB | +5.0 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 6.5 kHz | 6.5 kHz | 6.5 kHz |
| `deess.amount` | 40% | 40% | 40% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -16 dB | -18 dB | -22 dB |
| `comp.ratio` ◆ | 1.5:1 | 2.0:1 | 3.0:1 |
| `comp.attack` | 15 ms | 15 ms | 15 ms |
| `comp.release` | 160 ms | 160 ms | 160 ms |
| `comp.makeup` | 2.0 dB | 2.0 dB | 2.0 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 12% | 12% | 18% |
| `sat.mix` | 35% | 35% | 35% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | On | On | On |
| `double.mix` ◆ | 22% | 35% | 45% |
| `double.detune` | 8 ct | 8 ct | 8 ct |
| `double.delay` | 20 ms | 20 ms | 20 ms |
| `double.width` | 100% | 100% | 100% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | Off | Off | Off |
| `delay.mix` | 0% | 0% | 0% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` ◆ | 6% | 6% | 10% |
| `reverb.decay` | 1.6 s | 1.6 s | 1.6 s |
| `reverb.predelay` | 25 ms | 25 ms | 25 ms |
| `reverb.tone` | 8.5 kHz | 8.5 kHz | 8.5 kHz |
| `global.output` ◆ | -0.5 dB | +0.5 dB | +3.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` ◆ | 112% | 125% | 125% |

◆ = differs between variants.
</details>

---

<a id="westwood-punch"></a>
## Westwood Punch

- **ID:** `westwood-punch` · **Category:** Westwood · **Preset version:** 1
- **Artist reference:** Westwood (Spotify artist 3ROUUVgC0l5pYp3wLQQ05v · Apple Music artist 1719387562)
- **Sonic identity:** The focused reading of "JUST TOUCHED DOWN": narrow and centred, lean low end, firm fast compression, dry.
- **Intended use:** Energetic, up-front melodic rap that has to hit through a loud beat.
- **Description:** Auto-Tune 12 ms, 60 % humanize; HPF 150 Hz, -4 dB below 250 Hz, +4 dB air; fast 3.5:1 compression; tape; only a 10 % narrow double at 100 % width; minimal reverb.
- **Recommended input:** Loud, energetic delivery; keep the mic close.
- **Mix recommendations:** Pair with the Core preset on ad-libs for contrast.
- **Limitations:** Derived from 30-second previews (which section of each song is unknown), separated from full mixes. Auto-Tune is not rendered as audio in the browser prototype. The plugin tunes to A = 440 Hz; Westwood's released vocals sit ~48 cents off that grid, so on a standard-tuned beat leave Key/Scale to your beat.
- **Key / scale:** Your beat's key.

**Reference characteristics**

- _Measured_ — All 8 reference previews show pitch correction: 72–91 % of voiced 10 ms frames lie within ±15 cents of a semitone grid (genre baseline median 80 %; dry untuned test vocals 33–36 %, unchanged by the separation step).
- _Measured_ — Versus the genre baseline (median of 8 vs 7 songs): -7 dB at 98 Hz and -10 dB at 124 Hz (tight low end), +2 to +3 dB at 200–260 Hz (body), +3 dB at 9.8 kHz and +6 dB at 12.5 kHz (air); centroid 1527 vs 1355 Hz.
- _Measured_ — Wider vocal image than the baseline: side/mid -10.3 dB vs -15.7 dB (stacked doubles / stereo layers; the analysis cannot tell doubles from harmonies or stereo FX).
- _Measured_ — Every song's pitch grid sits about 48 cents (≈ a quarter-tone) off A = 440 Hz; baseline songs measure 0–1 cents. Cause unknown (beat tuning or whole-mix pitch change).
- _Documented_ — Listing sites tag "Glamour" as Pop Rap / Contemporary R&B / Electronic / Rage (Rate Your Music); Apple Music files Westwood under Pop.
- _Inference_ — Parameter values translate the measurements into this plugin's modules (EQ bands locked at 250 Hz / 1.4 kHz / 10 kHz, Auto-Tune fitted with the plugin's own correction model).
- _Measured_ — JUST TOUCHED DOWN is the narrowest vocal of the set: side/mid -14.5 dB (set median -10.3), L/R correlation 0.93; width fit = 10 % doubler at normal width.
- _Measured_ — Match vs baseline proposed the strongest low cut of the set (-9 dB shelf at 250 Hz on 4 of 7 baseline vocals) and 3.3:1 compression.
- _Measured_ — Highest sibilance peaks of the set (95th percentile +6.8 dB) with a quiet vocal-to-beat balance (-5.6 LU).
- _Measured_ — Most reliable key estimate of the set (B minor, 71 % confidence) — but with the ~48-cent grid offset the semitone name is ambiguous.
- _Documented_ — Released as a single in July 2024 (Apple Music), earlier than the Glamour/Luxury songs.

**Processing chain (Medium)**

1. Auto-Tune (retune 12 ms, humanize 60 %, amount 100 %)
2. EQ (HPF 150 Hz, low -4 dB @ 250 Hz, mid 0 dB @ 1400 Hz, high 4 dB @ 10000 Hz)
3. De-esser (7000 Hz, 35 %)
4. Compressor (-26 dB, 3.5:1, 5/100 ms, +3.5 dB)
5. Saturation (tape, drive 14 %, mix 35 %)
6. Doubler (10 %, ±6 ct)
7. Reverb (1.2 s, 3 %, pre 20 ms)
8. Output 5.5 dB

<details><summary>All parameter values (Natural / Medium / Aggressive)</summary>

| Parameter | Natural | Medium | Aggressive |
|---|---|---|---|
| `autotune.on` | On | On | On |
| `autotune.amount` | 100% | 100% | 100% |
| `autotune.retune` ◆ | 22 ms | 12 ms | 5 ms |
| `autotune.humanize` ◆ | 70% | 60% | 35% |
| `autotune.vibrato` | 0% | 0% | 0% |
| `autotune.vibratoRate` | 5.5 Hz | 5.5 Hz | 5.5 Hz |
| `autotune.formantPreserve` | On | On | On |
| `autotune.transition` | 0 ms | 0 ms | 0 ms |
| `shifter.on` | Off | Off | Off |
| `shifter.pitch` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.formant` | +0.0 st | +0.0 st | +0.0 st |
| `shifter.bitMode` | Off | Off | Off |
| `shifter.bitDepth` | 16 bit | 16 bit | 16 bit |
| `shifter.srReduce` | 1x | 1x | 1x |
| `shifter.character` | warm | warm | warm |
| `shifter.bitMix` | 100% | 100% | 100% |
| `shifter.glide` | 0 ms | 0 ms | 0 ms |
| `shifter.wobble` | Off | Off | Off |
| `shifter.wobbleRate` | 4.0 Hz | 4.0 Hz | 4.0 Hz |
| `shifter.wobbleDepth` | 0 ct | 0 ct | 0 ct |
| `eq.on` | On | On | On |
| `eq.hpf` | 150 Hz | 150 Hz | 150 Hz |
| `eq.lowGain` ◆ | -4.0 dB | -4.0 dB | -5.0 dB |
| `eq.lowFreq` | 250 Hz | 250 Hz | 250 Hz |
| `eq.midGain` | +0.0 dB | +0.0 dB | +0.0 dB |
| `eq.midFreq` | 1.4 kHz | 1.4 kHz | 1.4 kHz |
| `eq.midQ` | Q 1.00 | Q 1.00 | Q 1.00 |
| `eq.highGain` | +4.0 dB | +4.0 dB | +4.0 dB |
| `eq.highFreq` | 10.0 kHz | 10.0 kHz | 10.0 kHz |
| `eq.lpf` | 20.0 kHz | 20.0 kHz | 20.0 kHz |
| `deess.on` | On | On | On |
| `deess.freq` | 7.0 kHz | 7.0 kHz | 7.0 kHz |
| `deess.amount` | 35% | 35% | 35% |
| `deess.width` | 1.0 oct | 1.0 oct | 1.0 oct |
| `comp.on` | On | On | On |
| `comp.threshold` ◆ | -22 dB | -26 dB | -29 dB |
| `comp.ratio` ◆ | 2.5:1 | 3.5:1 | 5.0:1 |
| `comp.attack` ◆ | 10 ms | 5 ms | 3 ms |
| `comp.release` | 100 ms | 100 ms | 100 ms |
| `comp.makeup` | 3.5 dB | 3.5 dB | 3.5 dB |
| `comp.knee` | 6 dB | 6 dB | 6 dB |
| `comp.mix` | 100% | 100% | 100% |
| `sat.on` | On | On | On |
| `sat.drive` ◆ | 8% | 14% | 22% |
| `sat.mix` | 35% | 35% | 35% |
| `sat.tone` | +0.0 dB | +0.0 dB | +0.0 dB |
| `sat.character` | tape | tape | tape |
| `double.on` | On | On | On |
| `double.mix` | 10% | 10% | 10% |
| `double.detune` | 6 ct | 6 ct | 6 ct |
| `double.delay` | 16 ms | 16 ms | 16 ms |
| `double.width` | 60% | 60% | 60% |
| `chorus.on` | Off | Off | Off |
| `chorus.mix` | 0% | 0% | 0% |
| `chorus.rate` | 0.8 Hz | 0.8 Hz | 0.8 Hz |
| `chorus.depth` | 30% | 30% | 30% |
| `delay.on` | Off | Off | Off |
| `delay.mix` | 0% | 0% | 0% |
| `delay.division` | 1/4 | 1/4 | 1/4 |
| `delay.feedback` | 25% | 25% | 25% |
| `delay.tone` | 5.0 kHz | 5.0 kHz | 5.0 kHz |
| `reverb.on` | On | On | On |
| `reverb.mix` | 3% | 3% | 3% |
| `reverb.decay` | 1.2 s | 1.2 s | 1.2 s |
| `reverb.predelay` | 20 ms | 20 ms | 20 ms |
| `reverb.tone` | 8.0 kHz | 8.0 kHz | 8.0 kHz |
| `global.output` ◆ | +1.5 dB | +5.5 dB | +8.5 dB |
| `global.ceiling` | -1.0 dB | -1.0 dB | -1.0 dB |
| `global.width` | 100% | 100% | 100% |

◆ = differs between variants.
</details>
