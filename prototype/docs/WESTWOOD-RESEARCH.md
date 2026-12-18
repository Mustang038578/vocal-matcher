# Westwood — Vocal Research & Preset Engineering

_Vocal Matcher V2 · Westwood preset collection · research date 2026-12-18_

## 1. Summary

The six **Westwood** presets were built from **measurements of the real recordings**, not from written descriptions. The method:

1. Download the official 30-second previews of the 8 reference songs from Apple's public preview service.
2. Separate the vocal from the beat with an open-source separation model.
3. Measure the isolated vocals with the plugin's own analyser, plus measurements of tuning, stereo spread and texture.
4. Measure 7 well-known songs from the same genres through the identical pipeline. Separation and encoding artefacts then cancel out, and what remains is what sets Westwood apart.
5. Translate the differences into plugin settings. EQ, dynamics and reverb come from the Match engine. Auto-Tune settings are fitted with the plugin's own pitch-correction model, and width with its doubler.

**Nobody listened to the songs.** Everything below is either measured (**M**), documented in a cited source (**D**), or an engineering interpretation (**I**). Where a quality you asked about cannot be measured, this document says so.

### What makes a Westwood vocal recognisable — measured

Compared with the genre baseline (median of 8 Westwood songs vs median of 7 baseline songs, same pipeline):

| Trait | Westwood | Genre baseline | Reading |
|---|---|---|---|
| Low end below 125 Hz | -7 dB at 98 Hz, -10 dB at 124 Hz | — | A clearly tighter low cut than usual |
| Body at 200–260 Hz | +2 to +3 dB | — | Fuller low-mids above that cut: "tight but warm" |
| Air at 10–16 kHz | +3 dB at 9.8 kHz, +6 dB at 12.5 kHz, +9 dB at 16 kHz | — | Noticeably more top-end sheen |
| Spectral centroid | 1527 Hz | 1355 Hz | Brighter overall |
| Sibilance band (5–10 kHz vs body) | -16.4 dB | -19.4 dB | Crisper consonants / more air; de-essing is not heavy |
| Upper-mid "nasal" region (1.4 kHz) | -3 dB | — | Slightly *less* honk than the genre, not more |
| Stereo spread (side/mid) | -10.3 dB | -15.7 dB | About 5 dB wider: stacked doubles or stereo layers |
| Level spread (95th–10th percentile) | 12.4 dB | 14.0 dB | Somewhat more compressed |
| Pitch correction (frames within ±15 cents) | 82 % (72–91 %) | 80 % | Clearly tuned, about as tight as the genre. Two songs are noticeably tighter. |
| Pitch grid offset | about +48 cents in all 8 songs | 0 cents | Every song is tuned to a grid about a quarter-tone off A = 440 Hz (see §5.6) |
| Vocal level vs beat | -3.0 LU | -3.7 LU | Sits a little louder in the mix than the genre norm |
| Delivery | pitched (melodic) in every preview; notes 110–160 ms | similar | Melodic rap / sung delivery throughout the analysed sections |

## 2. Identification and sources

| Fact | Source | Label |
|---|---|---|
| Spotify artist `3ROUUVgC0l5pYp3wLQQ05v` is Westwood; NamuWiki gives genres as hip hop, hyperpop and alternative R&B | Search-result summaries of [Spotify](https://open.spotify.com/artist/3ROUUVgC0l5pYp3wLQQ05v) and [NamuWiki](https://en.namu.wiki/w/Westwood). The pages themselves could not be opened from this environment. | D (summary only) |
| Apple Music artist `1719387562` "Westwood", primary genre Pop; full discography with release dates | iTunes Search/Lookup API (official, read directly) | D |
| "Glamour" (Dec 2025): Legroom, Ur All Mine, Separation (feat. onlywoke), The Man, Something 2 Prove (some only on "Glamour: Deluxe") | iTunes Lookup API | D |
| "Luxury" (Oct 2026): Right Now, Crying Alive. Crying Alive was also a single (Aug 2026). | iTunes Lookup API | D |
| JUST TOUCHED DOWN: single, July 2024 | iTunes Lookup API | D |
| "Glamour" tagged Pop Rap / Contemporary R&B / Electronic / Rage | Search-result summary of [Rate Your Music](https://rateyourmusic.com/release/album/westwood/glamour/) | D (summary only) |
| User reviews praise his "vocal flows and voice" and the "lavish production" | Search-result summary of [Album of the Year user reviews](https://www.albumoftheyear.org/album/1582446-westwood-glamour/user-reviews/) | W (summary only) |

No source found describes his recording chain, microphone, engineer or plugin settings. **Every processing value in the presets is therefore an estimate derived from measurements (M → I), not his real chain.** The Genius page refuses automated access, and Spotify and NamuWiki are outside this environment's network allowance, so no lyrics, credits or producer information were used.

## 3. What was analysed — and what was not

- **Audio:** the official 30-second Apple Music previews of the 8 songs (AAC, about 256 kb/s), decoded to 44.1 kHz WAV. Apple chooses which 30 seconds a preview contains, often a hook. **Each song was analysed only in that section.**
- **Vocal separation:** [audio-separator](https://pypi.org/project/audio-separator/) with the `UVR-MDX-NET-Voc_FT` model. The "vocal" stem contains every vocal in the preview: lead, doubles, harmonies and ad-libs, plus any featured artist (onlywoke on "Separation"). The analysis cannot tell these apart.
- **Genre baseline (same pipeline):** Don Toliver "No Idea", The Kid LAROI "WITHOUT YOU", Juice WRLD "Lucid Dreams", Lil Tecca "Ransom", Destroy Lonely "if looks could kill", Lil Uzi Vert "XO TOUR Llif3", Trippie Redd & Playboi Carti "Miss The Rage". A planned Ken Carson track was not found in the US store and was skipped. The choice of baseline shapes the "differences" in §1. A different set would shift them somewhat.
- **Controls:** two dry, untuned test vocals were mixed into a separated instrumental and run through the same separation step, to check which measurements the separator distorts.
- **The audio is not stored in the repository** and must not be redistributed. `tools/westwood/fetch-and-separate.sh` downloads it again for anyone reproducing the work.

## 4. Measurements and how far they can be trusted

| Measurement | How | Trust |
|---|---|---|
| Loudness, crest factor, level spread, centroid, 24-band tonal shape, sibilance ratio | `js/analysis.js` (the plugin's own analyser) | Good for comparisons: in the controls the separator changes the tone by < 0.5 dB from 200 Hz to 4.7 kHz, and by -2 to -3 dB at 6–8 kHz (the baseline songs get the same treatment, so comparisons are unaffected) |
| Tone above 10 kHz | Same | Only as a *comparison with the baseline*. The separator adds noise up there: +15 dB at 12.5 kHz on a dull dry vocal. |
| Pitch / tuning statistics | The analyser's YIN pitch track (10 ms): share of frames within ±15 cents of a semitone grid, median distance from the grid, steadiness within notes, grid offset | **Strong.** Dry untuned vocals measure 33–36 % in tune before *and* after separation, so the separator does not create a "tuned" signature. Baseline songs measure a 0-cent grid offset, so the method does not invent the +48-cent offset. |
| Stereo spread | Side/mid energy ratio, L/R correlation | Good. The separator adds only a little width to a mono vocal (to about -22 dB side/mid); the songs measure -5 to -14 dB. |
| Grit proxy | Spectral flatness at 1–6 kHz in the loudest frames | Weak. It rises with distortion, breath *and* reverb noise, and cannot tell them apart. |
| Ambience | The analyser's decay estimate, plus the Match engine's reverb proposal | Moderate. The decay estimate is noisy (the controls vary from 0.8 to 1.5 s); the Match proposal is more useful. |
| Echo / delay | Envelope autocorrelation | **Not usable.** The controls show the same peaks (syllable rhythm). No delay claims are made. |
| Key | Krumhansl–Kessler estimate | Weak (20–71 % confidence). With the +48-cent offset the semitone name is ambiguous. |
| Breathiness, nasality, resonances, articulation, lyrics, emotion | — | **Not measured.** Proxies are given where they exist; otherwise this document says so. |

## 5. Findings — the Westwood vocal

### 5.1 Tone, brightness and weight (M)
- **Brighter than the genre:** centroid 1527 Hz against 1355 Hz, and +3 to +9 dB more energy from 10 to 16 kHz relative to the rest of the vocal. The Match engine, run against all 7 baseline vocals, asked for a +2.5 to +9 dB shelf at 10 kHz on every song (Table D).
- **Brightness varies a lot between songs.** "Legroom" (1030 Hz) and "The Man" (1111 Hz) are clearly darker; "Right Now" (1779 Hz) is the brightest.
- **Weight and body:** the low end is cut harder than in the genre (-7 to -10 dB at 98–124 Hz), but 200–260 Hz is 2–3 dB fuller. In plugin terms that is a high-pass around 140 Hz with no low-mid scoop. The median pitch of the vocal stems is 255 Hz (genre 246 Hz): mostly a mid-to-high register.
- **Upper mids / nasality:** around 1.4 kHz the vocal is 3 dB *below* the genre; 2.3–3.7 kHz is within 1.6 dB. There is no measurable "nasal" emphasis. Nasality as heard cannot be measured reliably at this resolution.
- **Resonances:** the 24-band analysis is too coarse to identify narrow resonances. Not assessed.

### 5.2 Texture, breath and grit (M, weak)
- The grit proxy is 0.05 against 0.03 for the genre. Only "Right Now" stands out (0.14); "Separation", "The Man" and "JUST TOUCHED DOWN" are the cleanest (0.02). That fits light saturation at most. It cannot show whether the extra noise on "Right Now" is breath, distortion or reverb.
- Sibilance is *higher* than in the genre (-16.4 against -19.4 dB). The Match engine proposed no de-essing for 7 of 8 songs. The presets still de-ess moderately, because they also add air (see §7).

### 5.3 Delivery and phrasing (M, partial)
- **Melodic rather than spoken:** every preview has pitched, tunable voice for 28–50 % of all 10 ms frames (genre 50 %). Pitch is tracked throughout, and the tuning statistics show that pitch correction shapes it.
- **Phrasing:**
  - Median note lengths are 110–160 ms, similar to the genre (140 ms).
  - "Legroom" has the busiest pitch movement (4.1 jumps between notes per voiced second; set median 2.5), which fits rhythmic, melodic phrasing.
  - "Something 2 Prove" has the fewest jumps (0.4) and the longest notes (160 ms): more sustained singing.
- **Articulation, lyrics and emotional delivery are not measured.** Assessing them would mean listening to or transcribing the performance, which was not done.

### 5.4 Dynamics and how the vocal sits (M)
- **Slightly more compressed than the genre:** level spread 12.4 against 14.0 dB, crest factor 15.4 against 16.2 dB. Against already-finished genre vocals, the Match engine still proposed extra compression of 2.5–3.8:1 on 7 of 8 songs.
- **"Crying Alive" is the exception:** a 28 dB level spread and only 1.5:1 proposed. The analysed section contains large level changes.
- **Position in the mix:**
  - The vocal stem sits 3.0 LU below the separated instrumental (genre 3.7 LU).
  - "The Man" (-0.1 LU) and "Separation" (-1.0 LU) are the most vocal-forward.
  - "JUST TOUCHED DOWN" (-5.6 LU) and "Crying Alive" (-4.6 LU) sit furthest back.
  - Separator leakage affects these figures by an unknown amount.

### 5.5 Space and layering (M)
- **Wider than the genre in all 8 songs (JUST TOUCHED DOWN only marginally):** side/mid -10.3 dB against -15.7 dB. "Right Now" is the widest (-5.4 dB, L/R correlation 0.56) and "JUST TOUCHED DOWN" the narrowest (-14.5 dB, close to a centred mono lead). Whether the width comes from doubles, harmonies, panned ad-libs or stereo effects cannot be separated.
- **Mostly dry:**
  - The Match engine proposed **no** reverb, relative to the genre, for 6 of 8 songs.
  - "Right Now" (18 %, 3.0 s) and "Something 2 Prove" (7 %, 2.4 s) are the clear exceptions, and also have the longest decay estimates (2.5 and 2.0 s).
- **Delay:** could not be measured (see §4). The presets leave delay off.

### 5.6 Tuning (M — the strongest finding)
- **Pitch correction on every song:**
  - 72–91 % of voiced frames lie within ±15 cents of a semitone grid.
  - Dry untuned vocals measure 33–36 %, and the genre baseline 80 %.
  - "Ur All Mine" (91 %, median 3.3 cents off the grid) and "Separation" (87 %) are the most tightly tuned.
  - "Legroom" (72 %) and "The Man" (73 %) are the loosest.
- **Fitted Auto-Tune settings:** reproduced with the plugin's own correction model (`scales.correctPitchTrack` on two untuned test vocals, with 4 cents of measurement noise added). Retune came out at 4–15 ms. Humanize was mostly high (55–70 %) except "Separation" (20 %), "Right Now" (30 %) and "Something 2 Prove" (0 %). Note transitions were mostly instant (0–10 ms).
- **Grid offset:** all 8 songs sit **+46 to +51 cents** from the A = 440 Hz grid (one is measured as -49, which is the same grid). That is almost exactly halfway between standard semitones, equivalent to tuning to A ≈ 452 Hz. The genre baseline measures 0–1 cents, so this is not an artefact of the method. Possible causes are beats tuned that way or pitch-shifted masters; the data cannot tell which. **Practical consequence:** the plugin's Auto-Tune uses A = 440 Hz. That is right for a standard-tuned beat. To tune along with an instrumental tuned like these songs, the plugin would need a reference-pitch control, which it does not have (see `LIMITATIONS.md`).

## 6. Song by song

All figures come from that song's 30-second preview section only. "Set" means the 8 Westwood songs.

**Legroom** (Glamour). The darkest vocal of the set: centroid 1030 Hz, high band -14.0 dB. It sits forward (-2.1 LU against the beat) and has the busiest pitch movement of the set (4.1 jumps per voiced second), which fits rhythmic, melodic phrasing. Its tuning is the loosest (72 % in tune, 8.2 cents median off the grid; fit 12 ms retune, 70 % humanize). Compression is moderate (2.7:1 proposed on top of the genre), with no extra reverb. Presence: it cuts through with level and density rather than brightness. Saturation: the grit proxy is near the median (0.06), so no strong distortion is measurable. → *Westwood Rhythmic Dark*

**Ur All Mine** (Glamour: Deluxe). The most tightly tuned song: 91 % in tune, 3.3 cents median off the grid, very steady notes (5.3 cents; fit 4 ms retune, 70 % humanize, 10 ms transitions). The top is bright (+8.5 dB at 10 kHz proposed) and the body is the fullest of the set (low band -7.6 dB). It is wide (-10.0 dB side/mid) and essentially dry. This is the clearest "polished melodic" profile. → *Westwood Polished Melody*

**Separation** (feat. onlywoke, Glamour). Very tight tuning (87 %, fit 6 ms / 20 % / 10 ms) and very vocal-forward (-1.0 LU). It is clean (grit proxy 0.02) with a wide image (-10.4 dB). After Match it reaches the highest tonal similarity to the baseline vocals of the set (51 %). The preview may contain onlywoke's voice; the analysis cannot tell the voices apart. Emotional delivery and layering *as heard* were not assessed; only the width of the vocal stem was measured. → *Westwood Polished Melody*

**Crying Alive** (single 2026, Luxury). The most dynamic section of the set by far (28 dB level spread against 11–13 dB) with the widest pitch range (100–498 Hz). Match proposed the lightest compression (1.5:1), more body (+3.3 dB below 250 Hz), a 1.4 kHz dip and the only real de-essing. Tuning is medium (74 %, fit 12 ms / 70 % humanize), and the vocal sits further back in the mix (-4.6 LU). Vocal effects and the lead-versus-backing relationship: the stem is wider than the median (-8.8 dB). The delay-like echo reading on this song is not reliable (§4). → *Westwood Emotional*

**Right Now** (Luxury). The brightest (centroid 1779 Hz), widest (-5.4 dB, correlation 0.56) and most ambient vocal of the set: decay estimate 2.5 s, and Match proposed 18 % reverb at 3.0 s. It also has a 4 dB mid scoop at 1.4 kHz and the strongest compression (3.8:1). The grit proxy is the highest of the set (0.14). Tuning is 84 % in tune (fit 12 ms / 30 %). This is the most "modern, produced" profile of the set. → *Westwood Wide Ambient*

**JUST TOUCHED DOWN** (single, July 2024 — the oldest reference). Narrow and centred (-14.5 dB side/mid, correlation 0.93), with the leanest low end: Match cut -9 dB at 250 Hz against 4 of 7 baseline vocals. It has firm compression (3.3:1), the highest sibilance peaks of the set (+6.8 dB), and sits quietly in the beat (-5.6 LU). Tuning is 80 % (fit 12 ms / 70 %), and the key estimate is the most reliable of the set (B minor, 71 %, ambiguous because of the grid offset). "Energetic delivery" itself is not measurable; what *is* measurable is a focused, dense, unwidened lead. → *Westwood Punch*

**The Man** (single Sep 2025, Glamour). Paired with Legroom: dark (1111 Hz), the most vocal-forward of the set (-0.1 LU), loosely tuned (73 %, the least steady notes at 12.7 cents; fit 15 ms / 55 %), with no extra reverb. Unlike Legroom it gets a small mid lift (+1.9 dB at 1.4 kHz) and the least air (+2.5 dB). → *Westwood Rhythmic Dark*

**Something 2 Prove** (Glamour: Deluxe). The highest median pitch (319 Hz), the longest notes (160 ms) and the fewest jumps (0.4 per second): sustained singing. It is tightly tuned with no humanize (86 %, fit 10 ms / 0 % / 5 ms), bright (+8.5 dB at 10 kHz) and the second most ambient song (7 % at 2.4 s proposed, decay estimate 2.0 s). → *Westwood Wide Ambient*

**What stays consistent across all 8:**
- pitch correction everywhere, on the same +48-cent grid,
- a cut below about 125 Hz with body at 200–260 Hz,
- more air than the genre,
- a vocal at least as wide as the genre, and wider in most songs,
- light to moderate extra compression,
- little or no saturation.

**What changes:**
- brightness (dark: Legroom and The Man),
- tuning tightness (tight: Ur All Mine and Separation),
- space (ambient: Right Now and Something 2 Prove),
- dynamics (Crying Alive),
- width (narrow: JUST TOUCHED DOWN).

## 7. From measurements to presets

| Measured trait (M) | Plugin translation (I) | Where |
|---|---|---|
| -7 to -10 dB at 98–124 Hz vs genre | HPF 130–150 Hz (plugin HPF: -6.9 dB at 100 Hz when set to 140 Hz) | all |
| +2 to +3 dB at 200–260 Hz | Low shelf 250 Hz: +1 (Core), +2.5 (Emotional), 0 to -4 where Match asked for less (Rhythmic Dark, Wide Ambient, Punch) | all |
| -3 dB at 1.4 kHz; per-song Match bell values | Bell 1.4 kHz, Q 1.0: -3 to +1 dB | all |
| More air (+3 to +9 dB at 10–16 kHz); Match +2.5 to +9 dB at 10 kHz | High shelf 10 kHz: +2.5 (dark pair) to +5 dB. Capped below the raw Match values because those also correct the baseline singers' voices, and a preset cannot know your mic. | all |
| More sibilance than the genre; Match proposes ~no de-essing | De-esser 25–40 % at 6.5–7 kHz: only to keep the added air from making "s" sounds harsh. An inference against the measurement direction, stated openly. | all |
| Level spread 12.4 vs 14.0 dB; Match +2.5–3.8:1 | Compressor 3.5–4.5:1, threshold -24 to -26 dB on a -20 LUFS input; 2:1 for Emotional | all |
| Pitch statistics per song | Auto-Tune retune / humanize / transition from the per-song fits (Table B); Core = medians (12 ms / 60 % / 0 ms) | all |
| Side/mid -10.3 dB (vs -15.7 dB) | Doubler 30–40 % at full width plus output width 120–130 %, fitted on a test vocal to about -10 dB side/mid. Punch: 10 % doubler, 100 % width. | all |
| Grit proxy slightly above the genre (Right Now high) | Light tape saturation (drive 10–18 %) | all |
| Reverb proposed only for Right Now / Something 2 Prove | Reverb 14 % / 2.7 s (Wide Ambient); 0–6 % elsewhere; off for Rhythmic Dark | all |
| Delay: not measurable | Off | all |

**Variants:**
- **Natural:** slower retune (+10 ms), more humanize, gentler compression, fewer doubles and less air.
- **Aggressive:** retune 2–6 ms, harder compression, more doubles and drive.

Air is capped at +6 dB and every EQ gain stays within ±6 dB (unit-tested). Output trims are calibrated so every preset and variant lands within ±1.5 LU of the input with peaks ≤ -1 dBFS (unit-tested).

## 8. Validation — and how to read it

`tools/westwood/final-check.js` drives two dry, untuned test vocals through each final preset to -17 LUFS (the full chain including the output limiter). It scores the result with the plugin's Match Quality against that preset's own songs. Table E (appendix) has the numbers. In plain words:
- **Test voice B (median 249 Hz, close to Westwood's register):**
  - Every Westwood preset scores 3–11 points above the general *Trap Sing* preset and 1–8 points above the previous generic *Westwood Emo*.
  - Against no processing, the presets land between 2 points below and 3 points above. This voice is already tonally close to the reference stems, and Match Quality does not reward tuning, width or saturation, which are the main things these presets add.
- **Test voice A (median 106 Hz, a dark, low male voice):**
  - All six presets beat no processing by 1–7.5 points.
  - Against the previous *Westwood Emo* they range from 2 points lower (*Emotional*) to 6 points higher.
  - Against *Trap Sing*, *Westwood Emotional* is 6 points lower and Core 1.5 points lower. A fixed preset cannot turn this voice into a 255 Hz bright tenor.
- **Absolute scores stay modest (17–53 %).** A static preset cannot change a singer's own timbre. **For a close match to a specific song, load that song as the reference and press Match.** The presets set the character (tuning, width, dynamics, air) and Match fits the tone to your voice.
- **Auto-Tune:** the plugin's correction model with each preset's settings gives 78–91 % in-tune frames on untuned input, against 72–91 % measured on the songs (Table E). Auto-Tune itself is not rendered as audio in the browser prototype (see `LIMITATIONS.md`).

## 9. Limitations

- **30-second sections only.** Other parts of each song (verses, ad-lib sections, bridges) may be processed differently.
- **Separated, not isolated, vocals.** Leakage from the beat, separation artefacts above 10 kHz and merged voices (featured artists, backing vocals) affect the stems. Comparisons with the baseline cancel much, but not all, of this.
- **The baseline defines "distinctive".** It is seven popular melodic-rap / rage songs; another baseline would move the differences.
- **No listening, no lyrics, no credits.** Timbre words such as "warm", "airy" or "tight" are interpretations of measured spectra, not listening impressions. Articulation, emotion and breathiness were not assessed.
- **Not his real chain.** No public source documents it. The presets reproduce *measured outcomes* with this plugin's modules.
- **Grid offset vs A = 440 Hz.** See §5.6. The plugin has no reference-pitch control.
- **Auto-Tune, pitch and formant are not rendered** in the browser prototype; their settings are stored, simulated and exported.

## 10. Reproduce

```bash
cd prototype
./tools/westwood/fetch-and-separate.sh   # previews -> separation -> controls -> metrics (needs ffmpeg, python3, node)
node tools/westwood/derive.js            # Match vs baseline, Auto-Tune fit, width fit -> .westwood-work/derived.json
node tools/westwood/final-check.js       # validation of the stored presets -> .westwood-work/final-check.json
```

The measured numbers used here are in `docs/data/westwood-*.json`. The audio is not committed.

---

## Appendix — data tables

### Table A — Tone, dynamics, space (separated vocal stem of the official 30-s preview)

| Song | Vocal LUFS | Vocal vs beat (LU) | Crest dB | Level spread dB | Centroid Hz | Low / High band dB | Sibilance dB (median / p95) | Decay est. s | Side/Mid dB | L/R corr | Grit proxy |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Legroom | -16.0 | -2.1 | 13.7 | 12.3 | 1030 | -13.8 / -14.0 | -19.0 / -0.1 | 1.7 | -10.4 | 0.83 | 0.06 |
| Ur All Mine | -18.3 | -3.3 | 15.9 | 13.4 | 1553 | -7.6 / -10.4 | -15.2 / +1.3 | 1.8 | -10.0 | 0.82 | 0.07 |
| Separation (feat. onlywoke) | -16.9 | -1.0 | 15.4 | 11.0 | 1480 | -10.9 / -11.0 | -17.5 / +5.1 | 1.7 | -10.4 | 0.83 | 0.02 |
| Crying Alive | -17.2 | -4.6 | 15.7 | 28.1 | 1501 | -11.3 / -10.5 | -20.1 / -0.6 | 1.0 | -8.8 | 0.77 | 0.07 |
| Right Now | -17.3 | -2.6 | 15.4 | 10.8 | 1779 | -10.0 / -9.1 | -13.1 / +2.4 | 2.5 | -5.4 | 0.56 | 0.14 |
| JUST TOUCHED DOWN | -19.8 | -5.6 | 15.8 | 10.8 | 1593 | -15.9 / -10.3 | -15.3 / +6.8 | 1.5 | -14.5 | 0.93 | 0.02 |
| The Man | -16.8 | -0.1 | 14.7 | 12.4 | 1111 | -16.7 / -14.3 | -17.7 / +0.7 | 1.4 | -10.3 | 0.83 | 0.02 |
| Something 2 Prove | -17.0 | -3.4 | 15.2 | 12.5 | 1645 | -12.7 / -9.6 | -13.1 / +6.1 | 2.0 | -11.5 | 0.87 | 0.04 |
| **Westwood median** | -17.1 | -3.0 | 15.4 | 12.4 | 1527 | -12.0 / -10.4 | -16.4 / +1.8 | 1.7 | -10.3 | 0.83 | 0.05 |
| **Genre baseline median (7)** | -17.9 | -3.7 | 16.2 | 14.0 | 1355 | -14.0 / -12.5 | -19.4 / +0.3 | 1.5 | -15.7 | 0.95 | 0.03 |

### Table B — Pitch and tuning

| Song | Median F0 Hz (5–95 %) | Voiced share | Grid offset (cents vs A440) | Frames within ±15 c | Median off-grid c | In-note steadiness c | Median note ms | Pitch jumps / voiced s | Key estimate (confidence) | Auto-Tune fit (retune ms / humanize % / transition ms) |
|---|---|---|---|---|---|---|---|---|---|---|
| Legroom | 202 (162–383) | 0.40 | +47 | 72 % | 8.2 | 9.7 | 110 | 4.1 | G minor (21 %) | 12 / 70 / 0 |
| Ur All Mine | 239 (143–320) | 0.41 | -49 | 91 % | 3.3 | 5.3 | 130 | 3.3 | B minor (59 %) | 4 / 70 / 10 |
| Separation (feat. onlywoke) | 254 (188–340) | 0.50 | +49 | 87 % | 3.9 | 6.6 | 120 | 2.1 | E major (41 %) | 6 / 20 / 10 |
| Crying Alive | 170 (100–498) | 0.35 | +47 | 74 % | 6.1 | 5.8 | 140 | 2.8 | E minor (38 %) | 12 / 70 / 0 |
| Right Now | 268 (198–359) | 0.28 | +49 | 84 % | 5.9 | 9.1 | 120 | 1.9 | F major (23 %) | 12 / 30 / 0 |
| JUST TOUCHED DOWN | 257 (191–340) | 0.43 | +48 | 80 % | 6.6 | 8.3 | 130 | 2.9 | B minor (71 %) | 12 / 70 / 0 |
| The Man | 299 (201–359) | 0.49 | +46 | 73 % | 8.2 | 12.7 | 120 | 1.8 | D minor (20 %) | 15 / 55 / 0 |
| Something 2 Prove | 319 (161–478) | 0.42 | +49 | 86 % | 4.2 | 7.7 | 160 | 0.4 | D# minor (33 %) | 10 / 0 / 5 |
| **Genre baseline median (7)** | 246 | 0.50 | +0 | 80 % | 6.7 | 10.0 | 140 | 2.0 | — | — |
| Control: dry test vocal A (untuned) | 106 | 0.33 | +15 | 35 % | 22.1 | 21.4 | 120 | 0.0 | — | — |
| Control: A mixed into a beat, then separated | 110 | 0.19 | +16 | 36 % | 22.7 | 19.9 | 100 | 0.9 | — | — |
| Control: dry test vocal B (untuned) | 249 | 0.29 | +44 | 33 % | 22.2 | 20.8 | 140 | 0.2 | — | — |
| Control: B mixed, then separated | 248 | 0.25 | -45 | 36 % | 22.4 | 22.1 | 100 | 0.9 | — | — |

### Table C — Tonal shape vs genre baseline (dB, band level re mean; same pipeline)

| Band Hz | 60 | 76 | 98 | 124 | 159 | 202 | 258 | 328 | 419 | 534 | 681 | 868 | 1106 | 1410 | 1798 | 2292 | 2923 | 3726 | 4750 | 6056 | 7721 | 9844 | 12550 | 16000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Westwood median | -31.4 | -28.6 | -24.4 | -16.1 | -2.9 | 3.0 | 5.0 | 4.0 | 4.0 | 6.5 | 4.9 | 1.6 | -2.4 | -4.1 | -4.0 | -8.3 | -10.5 | -12.4 | -14.0 | -14.3 | -16.4 | -15.7 | -17.2 | -23.4 |
| Baseline median | -29.0 | -25.7 | -17.2 | -5.9 | -2.5 | 0.2 | 2.9 | 4.5 | 5.4 | 6.6 | 3.7 | 2.0 | -1.5 | -1.0 | -3.9 | -7.2 | -9.8 | -10.8 | -13.9 | -14.1 | -16.1 | -18.8 | -23.1 | -32.7 |
| **Difference** | **-2.4** | **-2.9** | **-7.2** | **-10.2** | **-0.4** | **+2.8** | **+2.1** | **-0.5** | **-1.4** | **-0.1** | **+1.2** | **-0.4** | **-0.9** | **-3.1** | **-0.1** | **-1.1** | **-0.6** | **-1.6** | **-0.1** | **-0.2** | **-0.3** | **+3.1** | **+6.0** | **+9.3** |

### Table D — Match engine: Westwood vocal (reference) vs each baseline vocal (target), medians of 7

| Song | Low shelf 250 Hz | Bell 1.4 kHz | High shelf 10 kHz | De-ess % | Comp ratio / threshold | Reverb mix / decay | Quality before → after (median) |
|---|---|---|---|---|---|---|---|
| Legroom | +0.2 | +0.0 | +5.1 | 0.0 | 2.7:1 / -21 dB | 0 % / 1.2 s | 40 → 43 % |
| Ur All Mine | -0.4 | +0.0 | +8.5 | 0.0 | 2.5:1 / -20 dB | 0 % / 1.2 s | 40 → 44 % |
| Separation (feat. onlywoke) | -1.4 | +0.0 | +7.8 | 0.0 | 2.5:1 / -20 dB | 0 % / 1.2 s | 44 → 51 % |
| Crying Alive | +3.3 | -1.6 | +8.7 | 10.7 | 1.5:1 / -14 dB | 0 % / 1.2 s | 35 → 45 % |
| Right Now | -4.1 | -3.9 | +9.0 | 0.0 | 3.8:1 / -25 dB | 18 % / 3.0 s | 34 → 46 % |
| JUST TOUCHED DOWN | -9.0 | -0.2 | +6.4 | 0.0 | 3.3:1 / -24 dB | 0 % / 1.2 s | 41 → 45 % |
| The Man | -4.3 | +1.9 | +2.5 | 0.0 | 2.5:1 / -21 dB | 0 % / 1.2 s | 37 → 38 % |
| Something 2 Prove | -0.1 | -1.8 | +8.5 | 0.0 | 3.4:1 / -24 dB | 7 % / 2.4 s | 38 → 43 % |

### Table E — Final presets: Match Quality on their own songs (two dry test voices driven to -17 LUFS through the full chain)

| Preset | Voice B (249 Hz): preset / neutral / Trap Sing / old Westwood Emo | Voice A (106 Hz): preset / neutral / Trap Sing / old Westwood Emo | Auto-Tune simulation: in-tune % / off-grid c (songs) |
|---|---|---|---|
| Westwood Core | **45.2** / 46.1 / 40.2 / 42.6 | **18.4** / 17.0 / 19.9 / 18.4 | 82 % / 6.4 (72 %/91 %/87 %/74 %/84 %/80 %/73 %/86 % / 8.2/3.3/3.9/6.1/5.9/6.6/8.2/4.2) |
| Westwood Rhythmic Dark | **34.0** / 36.0 / 31.0 / 33.0 | **29.0** / 21.5 / 24.5 / 23.0 | 78 % / 7.2 (72 %/73 % / 8.2/8.2) |
| Westwood Polished Melody | **52.5** / 53.0 / 46.5 / 48.5 | **18.5** / 16.5 / 18.5 / 17.5 | 91 % / 3.6 (91 %/87 % / 3.3/3.9) |
| Westwood Wide Ambient | **51.0** / 51.0 / 45.0 / 48.5 | **17.0** / 14.0 / 16.0 / 15.0 | 86 % / 5.6 (84 %/86 % / 5.9/4.2) |
| Westwood Emotional | **47.0** / 45.0 / 36.0 / 39.0 | **21.0** / 20.0 / 27.0 / 23.0 | 82 % / 6.6 (74 % / 6.1) |
| Westwood Punch | **47.0** / 44.0 / 41.0 / 42.0 | **18.0** / 12.0 / 14.0 / 13.0 | 82 % / 6.4 (80 % / 6.6) |

Baseline songs: bl-toliver, bl-laroi, bl-juice, bl-tecca, bl-lonely, bl-uzi, bl-trippie
