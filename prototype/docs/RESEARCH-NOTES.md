# Vocal Matcher V2 — Preset Research Notes

_Compiled 2026-12-18. Working notes for designing artist/genre presets. Not marketing copy._

## Methodology (read this first)

- **No audio was listened to.** Everything here comes from written sources. Nothing in this file claims what a track "sounds like" from first-hand listening.
- **How the sources were read (important limit):** In this research session, direct page fetching was blocked by the network sandbox for every site tried (genius.com, thefader.com, theneedledrop.com, complex.com, en.wikipedia.org, wikiwand.com, soundcloud.com). All evidence was gathered through a **web search tool that returns result titles, URLs and short extracted passages/summaries** of the pages. So a "Documented" claim means "a passage from that URL, as returned by search, says this". The full articles were **not** read end to end. Before shipping anything that names an artist, someone should open the cited pages and confirm the wording.
- The three brief-supplied articles on slayr (FADER, The Needle Drop, Complex) and the PAPER piece on Prettifun could **not** be opened; only search-returned summaries of them were available. That's noted wherever it matters.
- **Confidence labels** (applied per characteristic):
  - **Documented** — a cited source (critic, interview, engineer, encyclopedia) explicitly says it.
  - **Widely described** — several secondary sources (genre guides, wikis, multiple user reviews) say it; no single authoritative statement.
  - **Inference** — my engineering interpretation: how a described or audible trait is typically achieved, or a sensible default. **Every "Engineering translation" bullet is Inference** unless marked otherwise.
- **User reviews** (Album of the Year, Rate Your Music) are listener opinion. They are labelled "user review" and count toward "Widely described" at most.
- **Audible trait vs. actual chain:** A source saying "heavily auto-tuned" tells us what listeners hear. It does not tell us the plugin, settings or order. Real-world chains are almost never published. Where an engineer *did* describe a chain (Seth Firkins / Future, Sean Donoghue / Central Cee), that's called out.
- **Keys/scales:** No source found documents typical keys or scales for any of these artists or genres. Treat any key setting in a preset as a user parameter, not research.
- **Pronouns:** Where a source didn't state an artist's pronouns, these notes use the artist's name or "they".

---

## 1. "SL4YER Rage" — slayr

**Identification: CONFIDENT.** slayr is a Philadelphia rapper/singer/producer, born 2007. Genres are listed as rage, trap, digicore and hyperpop. The mixtape _Half Blood_ came out 5 Nov 2025 (Columbia), followed by the reissue _Half Blood (BloodLuxe)_ in 2026. slayr was a 2026 XXL Freshman. (Wikipedia: Slayr and Half Blood (mixtape), via search; XXL)

**What sources say**
- **Heavy Auto-Tune is central to the sound.** _Widely described._ Several user reviews call the BloodLuxe vocals "heavily auto-tuned and reverbed", and others praise the Auto-Tune use. The Needle Drop's review of the _AVANT NOVA_ EP mentions "heavy Auto-Tune use" over "distorted trap beats". (AOTY user reviews; theneedledrop.com AVANT NOVA)
- **Reverb is prominent.** _Widely described (user reviews only)._
- **Moves into a high-pitched register on some tracks.** _Widely described (user review)._ There's also a deep, "Cookie Monster-like" voice on "Nova" (AVANT NOVA). _Documented (Wikipedia: Avant Nova, via search)._ So the pitch character changes from song to song.
- **Vocals sit inside the production.** One user review says the vocals "sound like part of the production itself". The digicore elements are described as softening the aggression. _User reviews._
- **Pitchfork (Mano Sundaresan, 6.7):** a "more accessible take on rage rap". Per a fan wiki, the review praises "tight song structure, soaring hooks, and expertly rapped verses" and mentions "heavily processed vocals". _Documented second-hand. The Pitchfork text itself was not read._
- **Self-description (FADER, March 2026):** the music blends "trap, EDM, and metal". Video-game soundtracks shape how intensity changes within songs. _Documented via search summary._
- **Distortion:** user reviews put the distortion mainly in the **beats**, not on the voice. _Widely described._
- **Not found:** the actual vocal chain, recording setup, stereo/double treatment, keys.

**Engineering translation (Inference)**
- Hard-ish tuning: retune about 5–15 ms, humanize low. It should read as audible Auto-Tune without glitching on fast rap lines.
- Medium-long bright plate or hall (about 1.2–2 s, pre-delay 20–40 ms), plus an optional 1/8-note delay at low mix. This covers the "reverbed" descriptions while keeping words intelligible.
- Keep drive on the voice light to moderate, because distortion is attributed mostly to the beat. Firm compression (about 4:1, 6–8 dB GR) so the vocal holds up against loud 808s.
- Presence/air: +2–3 dB around 3–5 kHz and a gentle high shelf of +2 dB at 10 kHz. De-ess a bit more than usual, since the bright reverb exaggerates "s".
- Offer an optional formant/pitch macro (−3 to +3 semitones) instead of baking in one direction, because sources describe both high-pitched and deep passes.

---

## 2. "Prettifun Plugg" — Prettifun

**Identification: CONFIDENT.** Prettifun is a Charlotte, NC rapper/producer. Genres are listed as rage, pluggnB and hyperpop. The album is _FunHouse_ (2024); _FunHouse Deluxe_ came out 1 Aug 2025 on Victor Victor, and _Pretti Loves U 2_ in 2026. (Wikipedia; PAPER; FADER, via search)

**What sources say**
- **"Baby-voiced delivery similar to Lil Uzi Vert or Playboi Carti"** over "euphoric, chiptune-inspired production". "Pissy Pamper" is cited as an example. _Documented (Wikipedia: Prettifun, via search)._
- _FunHouse_ is described as "playful", with "maximalist production and exuberant energy". _Documented (PAPER / Wikipedia, via search)._
- **Self-produced:** Prettifun started as a producer and raps over their own beats. _Documented (PAPER, FADER)._
- **The high voice is a performance, not a preset.** One user review says the voice is done "manually" and "not a preset". _Anonymous user claim, NOT verified._ Treat as Inference at best. Listeners describe it as both high-pitched and raspy, and opinions are split. _User reviews._
- **Not found:** tuning settings, chain, reverb/width details, keys.

**Engineering translation (Inference)**
- Since the high register is reportedly performed, avoid heavy pitch shifting. At most add a subtle formant lift (+1 to +2 semitones of formant only) to push "cute/bright" without a chipmunk effect.
- Moderate tuning: retune 10–25 ms, humanize medium. PluggnB is melodic, but a performed baby-voice has expressive slides worth keeping.
- Bright, airy top (+3 dB shelf around 10–12 kHz) with a small cut near 250–400 Hz to reduce boxiness. De-ess carefully, because a raspy top gets harsh fast.
- Short-to-medium bright reverb plus a 1/8 or 1/4 stereo delay at low mix for a playful, wide sound. Keep the lead itself centred.
- Light saturation (tape/soft clip, low drive) for rasp and density. Medium compression (3:1, 4–6 dB GR).

---

## 3. "Westwood Emo" — Westwood

> **Update (2026-12-18): resolved.** The user confirmed the artist (Spotify `3ROUUVgC0l5pYp3wLQQ05v` = Apple Music artist `1719387562`, the Dallas
> artist behind _Glamour_ and _Luxury_). The generic preset was replaced by a six-preset **Westwood** collection built from measured audio:
> see [`WESTWOOD-RESEARCH.md`](WESTWOOD-RESEARCH.md). The notes below are kept as the original research record.

**⚠ (Original note) IDENTIFICATION UNCERTAIN — and the "emo" label is not supported.**

- The Genius page (https://genius.com/artists/Westwood) **could not be opened** (fetching genius.com was blocked), and no search result returned that page's contents. I cannot confirm which artist it belongs to.
- "Westwood" is an ambiguous name: search results include UK DJ Tim Westwood, a Danish pop-rock band, a Canadian country act and others (last.fm, Bandcamp, AllMusic).
- **Most plausible candidate (unconfirmed):** an American underground **hyperpop** artist. They are described as **Dallas-based**, an artist/producer blending "hyperpop, electronic, R&B, and trap". The debut album is _Glamour_ (released 18/19 Dec 2025; tracks include "Crush Em Up" and "Ur All Mine"), with a follow-up, _Luxury_ (2026), featuring Tim Henson of Polyphia. They've toured with pryme!. (AOTY, NamuWiki, RYM, tour/ticket pages, via search). AOTY tags _Glamour_ as **pop rap / hyperpop**. A tour page says it draws on "Plugg", "Jersey Club", "EDM" and "Swag". A related single "2025" is tagged Hip-Hop/Rap on Shazam. **None of the sources describe this artist as emo or emo-rap.**
- Vocal descriptions for this candidate are fan-level only: "autotuned vocals over electronic beats" (fan event page), "addicting vocal flows". Several user reviewers compare the voice to Justin Bieber. _User/fan sources; low confidence._
- **Recommendation:** have the user confirm (a) that the Genius page is this Dallas hyperpop artist, and (b) whether "Emo" in the preset name is intended. If it is, consider renaming the preset (e.g. "Westwood Glam") or making it a generic emo-rap preset without the artist name.

**Fallback: generic emo-rap characteristics** (because the artist can't be confirmed as emo)
- Emo rap pairs trap-style beats with vocals that are "usually sung". It originated in the mid-2010s SoundCloud scene. _Documented (Wikipedia: Emo rap, via search)._ Reference artists: Lil Peep, Juice WRLD, XXXTentacion, Trippie Redd. _Widely described._
- Juice WRLD began by recording songs on a smartphone. _Documented (Wikipedia, via search)._ That's an origin-story detail, not a production standard.

**Engineering translation (Inference — generic emo-rap / melodic hyperpop-leaning)**
- Medium tuning (retune 10–20 ms, humanize medium). That's clearly tuned but keeps the emotional cracks.
- Warm-but-present EQ: slight low-mid body (+1 dB at 200 Hz), presence +2 dB at 3–4 kHz, air +2 dB at 12 kHz.
- Lush reverb (hall about 2 s, mix 20–25%) plus 1/4-note delay. For a hyperpop/Bieber-smooth reading, use slightly brighter reverb and a cleaner tone.
- Doubles/harmony on hooks (light stereo spread on doubles; lead stays mono-centred).
- Light saturation only. Compression 3:1, 4–6 dB GR.

---

## 4. Chipmunk Lead (pitched / sped-up / nightcore-style)

**What sources say**
- Digicore is characterised by "heavy autotune, layered pluggnb melodies, **high-pitched, breathy vocals**, sing-rapping", and nightcore is listed among its stylistic origins. _Documented (Wikipedia: Digicore, via search)._
- Hyperpop (Wikipedia) lists **pitch shifter** and autotune as typical instruments, and "heavily processed" vocals. _Documented._ Production guides say pitched vocals are pushed "to chipmunk-like highs or dropped to unnatural lows using **formant shifting**". _Widely described (secondary guides)._
- A guide says a sped-up, pitched-up voice "reads as a character instead of a person", and that producers often use a **formant shift so the voice sounds synthetic rather than sped-up**. _Widely described (single guide; orphiq.com)._
- Counterpoint: Laura Les (100 gecs) said "if you're pitching the vocal up, I can sing way higher". Later 100 gecs material is "still heavily Auto-Tuned, but it's not pitched up anymore". _Documented (Song Exploder transcript; FADER, via search)._ So heavy pitching is a style choice, not a requirement of the genre.
- glaive's vocals are reportedly not heavily processed (Alternative Press, quoted on Wikipedia). _Documented via search._ Not every digicore artist uses chipmunk vocals.

**Engineering translation (Inference)**
- Pitch +3 to +7 semitones, with **formant preserved or only partly raised** (formant +1 to +3). Full formant-follow gives the classic nightcore "sped-up tape" chipmunk; formant-preserved sounds more synthetic. Expose both.
- Hard tuning after the pitch shift (retune 0–10 ms). Pitch-shifted audio drifts, and hard tuning hides artefacts.
- Cut low-mids (−2 to −3 dB at 200–300 Hz) and high-pass at about 150 Hz, since pitched-up voices lose body anyway. Keep the air boost modest (+1–2 dB), because pitching up already pushes energy upward. De-ess more.
- Stack an unpitched or octave-down double quietly underneath (−12 to −15 dB) for intelligibility and weight.
- Short, bright reverb. Keep the mix low, because the pitched voice is already thin and smeary.

---

## 5. Drill Rage (rage-influenced drill vocals)

**What sources say**
- **No established "rage drill" subgenre was found.** Search turned up artists *at the overlap*: BabyChiefDoIt is described as combining Chicago drill roots (Chief Keef, Lil Reese) "with the distortion found across the underground". Nine has "rage-matic beats and warbly, Thug-esque cadences". Star Bandz delivers playful lyrics over "traditional drill elements". _Documented (Complex teen-rappers list, via search)._
- Drill side: UK/Brooklyn drill largely **avoid Auto-Tune** in favour of expressive delivery (production guide). Sean Donoghue (Central Cee's mixer) says tuning in drill is rare unless the artist sings. _Documented (Sound On Sound)._
- Rage side: "distorted 808s, **screamed autotune vocals** and aggressive production"; Wikipedia lists autotune and pitch shifter among instruments. _Documented (Wikipedia: Rage, via search)._
- So this preset is a **hybrid by design**, and its parameters are mostly Inference.

**Engineering translation (Inference)**
- Light-to-moderate tuning (retune 20–40 ms, humanize medium-high). It's audible only on held notes, which keeps drill's punch with a little rage sheen.
- Moderate drive/saturation (more than Drill Dark, less than Gritty 808 Rage). Raise the de-esser to match.
- Firm compression (4:1, 6–8 dB GR, medium-fast attack) for upfront energy.
- Mostly dry: short slapback (80–120 ms) or small room, low mix. Optional dark 1/8 delay throws on line ends.
- Presence +2–3 dB at 2–4 kHz. Keep the air shelf modest, and leave room for drill's sliding 808s by high-passing at around 100 Hz.

---

## 6. Plugg Bells (plugg / pluggnB melodic vocals)

**What sources say**
- Plugg: "deep 808 basslines, sparkly melodies, and melodic vocals". It was popularised by melodic Southern hip-hop artists. Vocal approaches range from aggressive and mellow rapping to "whispering flows" and melodic singing. _Documented (Wikipedia: Plugg, via search)._
- PluggnB fuses plugg with R&B: "soft melodic vocals, plugg-style instrumentation and dreamy R&B synths". It gained popularity on TikTok in the early 2020s. _Documented (Wikipedia, via search)._
- The Slayworld collective (Summrs, Autumn!, KanKan) popularised pluggnB. One blog calls them "a crew of **Auto-Tune obsessed** rappers". _Documented (Complex; Wikipedia: Autumn!; nobells.blog, via search)._ Plugg traces to Atlanta producer MexikoDro and BeatPluggz. _Documented._
- No source found on specific reverb, width or keys.

**Engineering translation (Inference)**
- Clearly tuned but smooth: retune 10–20 ms, humanize low-medium. That matches "Auto-Tune obsessed" while keeping the "soft" character.
- Soft, airy EQ: gentle air shelf (+2–3 dB at 10–12 kHz), a slight dip at 2.5–3.5 kHz to avoid harshness, and HPF about 100 Hz.
- Medium compression (3:1, 4–5 dB GR). These are soft, low-dynamic performances.
- Dreamy plate (1.5–2 s, mix about 20%) plus a filtered 1/4 delay. Light stereo doubles on hooks.
- Minimal or no saturation.

---

## 7. Gritty 808 Rage (Yeat / Ken Carson-style grit)

**What sources say**
- Rage: "bass heavy and distorted 808s, **screamed autotune vocals** and aggressive production". The NPR critic describes "dark, distorted synth loops and clattering, muddy 808 drums". _Documented (Wikipedia: Rage; NPR, via search)._
- **Yeat, _2093_:** many reviewers say the vocals are heavily Auto-Tuned ("absolutely washed by autotune", "dressed in autotune most of the time"). One disliked a "distorted effect on his voice" on the closer. Another preferred moments where the voice is "in front of the mix … without too much effects". _Widely described (RYM/AOTY user reviews)._
- **Ken Carson, _A Great Chaos_:** user reviews describe a mix "so distorted and crunchy" that it blurs into noise, and Carson "hums over a ridiculously distorted beat" ("Succubus"). _User reviews._ The distortion is described mostly at the **mix/beat** level.
- Not found: engineer statements or chains for Yeat or Ken Carson.

**Engineering translation (Inference)**
- Hard tuning (retune 0–10 ms, humanize low). Rage vocals are described as audibly Auto-Tuned.
- Drive moderate to high but parallel (about 30–50% wet), so words survive. **De-ess more and place the de-esser before the drive**, because distortion exaggerates sibilance.
- Heavy compression/limiting (6:1+, 8–10 dB GR) for a flat, wall-like level against loud 808s.
- EQ: HPF about 120 Hz to stay out of the 808, a mid push at 1–2 kHz for bite, and a controlled top (no big air boost on distorted vocals).
- Dark plate or short hall, low-moderate mix. Keep the lead centred. Optional wide, distorted ad-lib bus.

---

## 8. Opium Dark (Playboi Carti WLR, Ken Carson, Destroy Lonely, HXG)

**What sources say**
- _Whole Lotta Red_ (Dec 2020) is called an experimental hip-hop/rage/trap album with punk and electronic influences, credited with helping define rage. Critics praised Carti's vocals. _Documented (Wikipedia, via search)._
- **Baby voice:** FADER's 2019 cover story (as excerpted by Hypebeast) describes the baby voice "pushed into a higher pitch and stretched into stranger territory". Rolling Stone describes a "grizzly, almost squawking register". On "All Red", Carti uses "a notably deeper delivery compared to his signature 'baby voice'". _Documented (via search)._ It's a vocal **performance** register. **No source describes how (or whether) it is pitch-processed.**
- Recording: much of WLR was reportedly recorded on a microphone at a dining-room table in an Atlanta home. Engineers credited include Roark Bailey and Marcus Fitz. _Documented (Complex, FADER, Qobuz credits, via search)._ No chain details found.
- Destroy Lonely: "spacey melodic flows", a "vampire" aesthetic. HXG: "rock-inspired", "chaotic, grime-laced edge", "metal-infused". _Mix of Wikipedia/editorial and user reviews._
- "Heavy reverb on some" (from the brief): **not documented** in any source found. That's Inference only.

**Engineering translation (Inference)**
- Dark tonal balance: gentle high-shelf cut (−1 to −2 dB above 10 kHz), with presence kept at 2–3 kHz for intelligibility, plus a little low-mid weight.
- Moderate distortion (tape/tube saturation into soft clip). De-ess before the drive.
- Tuning medium-hard (retune 5–15 ms). Provide an optional formant macro, but don't fake the baby voice by default: sources describe it as performed.
- Dark, long reverb (hall 2–3 s, damped highs, mix 15–25%) and/or a dark 1/4 delay for the "spacey/vampire" side. Keep the dry lead upfront.
- Heavy compression (4–6:1, 6–9 dB GR).

---

## 9. Plugg Ambient (ambient / dream plugg)

**What sources say**
- Ambient plugg blends plugg percussion with "atmospheric textures, glitchy ad-libs, and meditative synths". It emphasises soft pads, delicate bell/synth motifs and minimal percussion, "with **generous reverb and delay** for a floating feel". _Widely described (Wikipedia mirror / Melodigging, via search)._
- Vocals: "layered and melodic production, **pitched-up vocals**, and sing-rapping". One RYM list describes a voice "shadowed by layers of phantasmic reverb". Dream plugg vocals are "melodic and reverb-kissed, often autotuned and understated". _Widely described (wiki-style/user sources)._
- Related: cloud rap's "hazy, dreamlike, atmospheric" style. _Documented (Wikipedia: Cloud rap)._
- Sources treat the boundaries between ambient plugg, dream plugg and pluggnB as loose.

**Engineering translation (Inference)**
- Long, dark-ish hall or shimmer-free plate (2.5–4 s, pre-delay 30–60 ms, mix 30–40%) plus a filtered ping-pong delay (1/4 dotted). Duck the reverb/delay off the dry vocal so lyrics stay legible.
- Soft tuning (retune 15–30 ms, humanize medium). "Understated", not robotic.
- Optional subtle pitch-up (+1 to +3 semitones, formant preserved) for the "pitched-up" descriptor. Off by default.
- Gentle compression (2.5:1, 3–5 dB GR). Soft top (+1–2 dB air, low-passed reverb returns). No distortion.
- Wide stereo on the effects returns only. Keep the lead mono.

---

## 10. Hyperpop Bright (100 gecs, Charli XCX-era, glaive, ericdoa)

**What sources say**
- Hyperpop: "vocals that are **heavily processed**", "pitch-shifted synths", "catchy choruses". Autotune and pitch shifter are listed as typical instruments. _Documented (Wikipedia: Hyperpop, via search; excerpt partial)._
- Autotune is used "as an obvious effect rather than a subtle correction". _Widely described (secondary guides)._
- 100 gecs: Laura Les's voice is "still heavily Auto-Tuned" but later not pitched up. Les recorded vocals in a closet for _1000 gecs_. _Documented (FADER; Wikipedia, via search)._
- glaive & ericdoa: "sweetly trembling vocals", a "wounded, existential tone" (Chicago Reader). glaive's beats reportedly "don't rely much on processing" of the vocals (AltPress via Wikipedia). _Documented via search._ So "bright & heavily processed" fits 100 gecs better than glaive.
- Charli XCX: no vocal-processing source was retrieved this session. _Not found._

**Engineering translation (Inference)**
- Hard tuning (retune 0–5 ms, humanize 0). Obvious-effect Auto-Tune.
- Bright: +3–4 dB high shelf at 10 kHz, presence +2 dB at 4–5 kHz, HPF at about 120 Hz. De-ess more to compensate.
- Optional pitch/formant macro (see Chipmunk Lead); default off or +2 semitones.
- Saturation moderate (bitcrush/clip flavour is genre-appropriate, around 20–30% wet). Compression firm (4:1, 6–8 dB GR).
- Short bright plate plus a tempo-synced 1/8 delay. Wide doubles/harmonies on choruses.

---

## 11. Jersey Club Cut

**What sources say**
- Jersey club comes from Newark and is rooted in Baltimore club. It runs at about 130–140 BPM, with a syncopated kick run (descriptions vary: "five kicks per bar", "triplet/tresillo", "three-kick") and the signature "bed squeak" sample. _Widely described (multiple guides; sources conflict on the kick pattern)._
- **Vocal chops are "very short vocal stabs, often just one or two syllables, repeated in rapid runs", and they often carry the hook instead of a sung melody.** _Widely described (genre guides)._
- The candidate Westwood's _Glamour_ reportedly draws on Jersey club. _Fan/tour page, low confidence._
- Not found: engineer-level documentation of rapping over Jersey club.

**Engineering translation (Inference)**
- Dry and tight: very short room or no reverb. Optional 1/16 delay throws at low mix. Chops need transient clarity.
- Fast compression (fast attack is OK, 4:1, 5–7 dB GR) plus a transient emphasis or gate to make cuts punchy.
- Presence +2–3 dB at 2–4 kHz, HPF about 150 Hz (the kick and bass are busy).
- Light-medium tuning (retune 10–20 ms). Chopped sung phrases benefit from pitch stability.
- A real "chop" effect would be an editing/gate/stutter feature, not a static preset. Flag it as a possible future module.

---

## 12. Phonk Grit (Memphis phonk / drift phonk)

**What sources say**
- Phonk uses "Memphis rap-inspired vocals, chopped and screwed production, and samples from early 1990s hip-hop". Drift phonk has "high bass, TR-808 cowbells, and **distorted sounds, which often make the sampled lyrics unrecognizable**". Drift phonk emerged in Russia and spread via TikTok. _Documented (Wikipedia: Phonk, via search)._
- In much drift phonk "the vocal is a texture, not a lyric", and vocals are often sparse or absent. _Widely described (genre guides)._
- Origin and pioneer details (SpaceGhostPurrp) and tempo ranges vary by source. _Widely described, sources conflict._

**Engineering translation (Inference)**
- Lo-fi band-limit: HPF about 200–250 Hz, LPF about 6–8 kHz (tape/cassette-sample feel).
- Strong saturation/distortion (40–60% wet), optional bit-depth reduction. De-ess before the drive.
- Optional "screwed" pitch: −2 to −5 semitones with formant following (slowed-tape feel). Off by default; make it a macro.
- Compression heavy and grainy (6:1, slower release). Short dark reverb or none, plus an optional dark 1/8 echo.
- Mono or near-mono vocal.

---

## 13. Reggaeton Auto (Bad Bunny, J Balvin, Ozuna)

**What sources say**
- La Paciencia (Bad Bunny's frequent recording/vocal engineer): "What I do in the studio is mix his voice to make sure everything sounds perfect". Billboard credits him with 18 Bad Bunny Hot Latin Songs entries in one year. _Documented (Billboard, via search)._ No plugin or Auto-Tune specifics were found.
- Josh Gudwin mixed _YHLQMDLG_, and La Paciencia engineered it. _Documented (Rolling Stone)._
- Reggaeton vocal technique (Jose "Hyde" Cotto, Mix magazine): **stacked doubles of the main vocal plus harmonies**, aligned in pairs rather than all tightly, so the doubles differ slightly. Over-aligning one singer "sounds overly compressed". _Documented (Mix Online; older article; reggaeton generally, not Ozuna/Balvin)._
- Forum posters say reggaeton Auto-Tune is used as an audible effect, and that 5–9 voices may be stacked. _Hobbyist claims (Gearspace); low confidence._
- "Hard, bright, polished" (from the brief): partly consistent with "everything sounds perfect", but no source quantifies the tuning speed for these artists.

**Engineering translation (Inference)**
- Tuning medium-hard (retune 5–15 ms, humanize low). Audible polish on sustained notes.
- Polished, bright EQ: +2–3 dB air shelf at 10–12 kHz, +1–2 dB at 3–5 kHz, HPF about 100 Hz, tidy 250–400 Hz.
- Doubles: 2 slightly detuned/delayed doubles (±5–10 cents, 10–25 ms), panned L/R at −8 to −12 dB. Lead stays centre. This follows Cotto's "not perfectly aligned" approach.
- Clean, firm compression (3–4:1, 5–7 dB GR) and a de-esser. No audible distortion.
- Medium plate plus 1/8 or 1/4 delay, moderate mix. Polished, not washy.

---

## 14. Drill Dark (Pop Smoke, Central Cee, Fivio Foreign)

**What sources say**
- **Central Cee / Sean Donoghue (Sound On Sound "Inside Track"):** vocals arrive as **dry** WAVs (comped lead plus separate ad-lib and backing files). Tuning in drill is "rare, unless they sing rather than rap", and Central's vocals were tuned on just two songs of _23_. Drill "is all about the energy, and the vibe". _Documented._
- Brooklyn and UK drill avoid Auto-Tune in favour of expressive delivery. UK drill flows are often double-time. Brooklyn drill has a "booming delivery". _Widely described (Wikipedia, production guides)._
- **Pop Smoke:** engineer Corey "Cutz" Nutile recalls him saying "I need to fight the beat". Jess Jackson said Pop was attentive to "making sure his vocals weren't too loud". _Documented (Complex, via search)._ That's a useful level hint: present, but not riding high above the beat.
- "Raspy/dark" timbre: performance/voice trait. No processing documentation was found.
- Fivio Foreign: no vocal-production source retrieved. _Not found._
- A preset-vendor blog suggests a "tight, dry, upfront" lead with a short slapback or light room. That's vendor marketing; treat it as _Inference-grade_.

**Engineering translation (Inference)**
- Tuning off or very light (retune 40+ ms, or bypass). Documented as rare in drill.
- Mostly dry: slapback 80–120 ms or small room, low mix (≤10%).
- Firm compression (4:1, 5–7 dB GR, medium attack) plus a light limiter for upfront consistency without over-flattening the "fight the beat" energy.
- Dark-but-intelligible EQ: no big air boost (≤ +1 dB), presence +2 dB at 2–3 kHz, slight low-mid body at 150–250 Hz, HPF about 90 Hz.
- Light saturation for rasp/density. Lead mono-centred. Ad-libs slightly wider and lower.

---

## 15. Trap Sing (Future, Young Thug, Gunna, Lil Baby)

**What sources say**
- **Future / Seth Firkins (engineer):** while tracking, Future hears himself with **Auto-Tune, a quarter-note delay, and reverb** in the headphones. Auto-Tune "is, in a sense, an instrument", and it's always on ("I just always do"). Settings below about 15 begin to sound unnatural/robotic. On "Fuck Up Some Commas": **Neumann U 87 Ai → Neve 1073 → Tube-Tech CL1B**, mono track in Pro Tools, then Auto-Tune plus stock plugins. _Documented (Red Bull Music Academy, Paste, Wikipedia, via search)._ The "15" refers to Antares' retune-speed scale, so it's not necessarily milliseconds.
- **Young Thug / Alex Tumay:** one main vocal chain, with different settings per artist (e.g. Thug vs. Quavo). Tumay defends Auto-Tune as letting artists hit the notes they hear. _Documented (RBMA lecture; HotNewHipHop)._ Specific retune numbers attributed to Thug online (5–15 ms) come from preset vendors citing no source. _Not verified._
- Gunna, Lil Baby: no engineer-level sources were retrieved this session. _Not found._

**Engineering translation (Inference)**
- Tuning always-on, medium-fast (retune about 10–25 ms, humanize low-medium). Melodic and clearly tuned but not glitchy. Firkins' remark suggests going faster reads as robotic.
- Warm, tube-ish front end: gentle tube saturation (low drive) plus optical-style compression (3–4:1, 5–7 dB GR). That's loosely modelled on the documented 1073 → CL1B approach.
- EQ: HPF about 90 Hz, slight cut at 300 Hz, presence +2 dB at 3–4 kHz, air +2 dB at 10–12 kHz. De-ess.
- Quarter-note delay (mix 10–15%, filtered) plus medium plate reverb. Documented as part of Future's *monitoring* sound, a reasonable starting point for the mix.
- Ad-lib/double layers wider and lower than the lead.

---

## Factory presets (general engineering conventions — no artist claims)

All of the following are **Inference / common professional practice**, not sourced claims about specific records.

- **Default Match** — neutral starting point: HPF about 80 Hz, de-ess light, compression 3:1 at 3–5 dB GR, EQ flat apart from what the match engine decides, tuning off, reverb small (≤10%). Its job is to let the reference-matching do the work without imposing character.
- **Bright Pop Vocal** — clean, polished, forward: HPF 100 Hz, tidy 250–400 Hz (−2 dB), presence +2 dB at 3–5 kHz, air shelf +3 dB at 10–12 kHz, firm de-ess. Compression 4:1, 6–8 dB GR (often serial: fast peak plus slower leveller). Natural tuning (retune 20–40 ms, humanize medium-high). Plate 1.2–1.8 s plus 1/8 delay, doubles on choruses.
- **Warm Ballad** — intimate, dynamic, smooth: HPF 70–80 Hz, slight lift at 150–250 Hz, gentle presence, soft or no air boost. Gentle optical compression (2–3:1, 3–5 dB GR) to keep dynamics. Very natural tuning (retune 40+ ms, humanize high) or off. Long hall (2–3 s) at moderate mix, tape-style saturation low.
- **Rap / Hip-Hop** — upfront and consistent: HPF 90–100 Hz, presence +2–3 dB at 2–5 kHz, modest air. Compression 4:1, 6–8 dB GR, plus a limiter. Tuning off or light. Short room/slapback at low mix. Ad-libs panned and lower.
- **Broadcast Polish** — speech/podcast/radio clarity: HPF 80–100 Hz, de-mud at 200–400 Hz, presence +2 dB at 3–4 kHz, de-ess. Compression 3:1 plus a limiter for steady loudness (roughly −16 LUFS for streaming podcasts, as a common target). No reverb, no tuning.
- **Lo-Fi Texture** — band-limited and characterful: HPF 200–300 Hz, LPF 5–8 kHz, tape/bit saturation moderate, optional mild wow/flutter, compression heavier with slower release. Short dark room or dark slap delay. Tuning off.

---

## Open items / caveats for the build

1. **Westwood**: ~~confirm the artist~~ — done; see `WESTWOOD-RESEARCH.md`. The preset is now "Westwood Core" (id unchanged) plus five song-based presets.
2. **Verify quotes**: every "Documented" item came from search-returned passages, not full-page reads. Open the FADER, Needle Drop, Complex, PAPER, Pitchfork, Sound On Sound and RBMA pages to confirm wording before quoting them in-app.
3. **Artist names in preset titles**: the presets approximate *described traits*, not the artists' actual chains (with the partial exceptions of Future/Firkins and Central Cee/Donoghue). Consider in-app copy such as "inspired by the style of…" rather than implying an official or exact chain.
4. **Keys/scales**: none documented for any preset.

---

## Sources

(All accessed 2026-12-18 via web-search results. Full pages were not opened because of network restrictions; see Methodology.)

**slayr**
- https://www.thefader.com/2026/03/12/slayr-half-blood-bloodluxe-digicore-rage-jim-legxacy (brief-supplied; search summary only)
- https://theneedledrop.com/album-reviews/slayr-half-blood-bloodluxe-mixtape-review/ (brief-supplied; could not be opened, no summary retrieved)
- https://www.complex.com/music/a/antonio-johri/slayr-teenage-philly-rapper (brief-supplied; could not be opened, no summary retrieved)
- https://theneedledrop.com/album-reviews/slayr-avant-nova-ep-review-qdksmqvci7s/
- https://en.wikipedia.org/wiki/Slayr
- https://en.wikipedia.org/wiki/Half_Blood_(mixtape)
- https://en.wikipedia.org/wiki/Avant_Nova
- https://hip-hop-music.fandom.com/wiki/Half_Blood
- https://www.xxlmag.com/slayr/
- https://soundcloud.com/stories/post/slayr-exclusive-interview-sound-advice
- https://www.albumoftheyear.org/user/crl457/album/1572710-half-blood-bloodluxe/ (user review)
- https://www.albumoftheyear.org/user/slimereaper/album/1572710-half-blood-bloodluxe/ (user review)
- https://www.albumoftheyear.org/user/hegemonyx9/album/1525650-half-blood/ (user review)
- https://www.albumoftheyear.org/user/clancy2009/album/1892884-avant-nova/ (user review)

**Prettifun**
- https://www.papermag.com/prettifun-funhouse
- https://en.wikipedia.org/wiki/Prettifun
- https://en.wikipedia.org/wiki/Funhouse_(Prettifun_album)
- https://www.thefader.com/2025/08/04/prettifun-funhouse-deluxe-interview
- https://www.thefader.com/2026/08/20/prettifun-interview-pretti-loves-u-2-ycdl-rage
- https://www.albumoftheyear.org/album/1081283-prettifun-funhouse/user-reviews/ (user reviews)
- https://rateyourmusic.com/release/album/prettifun/funhouse/ (user reviews)

**Westwood (identification uncertain)**
- https://genius.com/artists/Westwood (could not be opened)
- https://en.namu.wiki/w/Westwood
- https://www.albumoftheyear.org/album/1582446-westwood-glamour.php
- https://www.albumoftheyear.org/album/1582446-westwood-glamour/user-reviews/ (user reviews)
- https://www.albumoftheyear.org/artist/575727-westwood/
- https://rateyourmusic.com/artist/westwood-1
- https://music.apple.com/us/song/crush-em-up/1889369566
- https://www.shazam.com/song/1794882779/2025
- https://events.musicofourdesire.com/artist/westwood (fan-run)
- https://spaceport.kktix.cc/events/westwood
- https://www.unionstagepresents.com/shows/westwood-pryme-the-line-of-luxury-tour-04-mar
- https://www.last.fm/music/Westwood/Don%27t+Be+A+Hypocrite+-+Single (name ambiguity)

**Emo rap / digicore / hyperpop / nightcore**
- https://en.wikipedia.org/wiki/Emo_rap
- https://en.wikipedia.org/wiki/Juice_Wrld
- https://en.wikipedia.org/wiki/Digicore
- https://en.wikipedia.org/wiki/Hyperpop
- https://orphiq.com/resources/what-is-hyperpop
- https://blog.soundtrap.com/hyperpop-music/
- https://en.wikipedia.org/wiki/Glaive_(musician)
- https://en.wikipedia.org/wiki/Ericdoa
- https://chicagoreader.com/music/glaive-ericdoa-hyperpop/
- https://en.wikipedia.org/wiki/Laura_Les
- https://www.thefader.com/2023/03/17/100-gecs-seriously
- http://songexploder.net/transcripts/100-gecs-transcript.pdf
- https://www.kerrang.com/100-gecs-laura-les-dylan-brady-10000-gecs-album-hyperpop-mememe-interview-cover-story

**Rage / Opium / Yeat**
- https://en.wikipedia.org/wiki/Rage_(music_genre)
- https://www.knkx.org/2025-03-18/playboi-carti-a-rap-superstar-whos-never-acted-like-one (NPR)
- https://en.wikipedia.org/wiki/Whole_Lotta_Red
- https://en.wikipedia.org/wiki/All_Red
- https://en.wikipedia.org/wiki/Music_(Playboi_Carti_album)
- https://www.thefader.com/2019/06/12/playboi-carti-cover-story
- https://hypebeast.com/2019/6/playboi-carti-whole-lotta-red-fader-interview
- https://www.rollingstone.com/music/music-features/playboi-carti-profile-1142354/
- https://www.complex.com/music/a/tracewilliamcowen/playboi-carti-whole-lotta-red-update-hardest-song-ever
- https://www.qobuz.com/no-en/album/whole-lotta-red-playboi-carti/qlfxzpdb6sr0a
- https://en.wikipedia.org/wiki/Opium_(record_label)
- https://en.wikipedia.org/wiki/Destroy_Lonely
- https://en.wikipedia.org/wiki/No_Stylist_(mixtape)
- https://en.wikipedia.org/wiki/HXG
- https://www.albumoftheyear.org/album/495051-hxg-homixide-lifestyle/user-reviews/ (user reviews)
- https://www.albumoftheyear.org/user/szphi/album/677907-a-great-chaos/ (user review)
- https://www.albumoftheyear.org/user/gigangorius/album/677907-a-great-chaos/ (user review)
- https://en.wikipedia.org/wiki/2093_(album)
- https://rateyourmusic.com/release/album/yeat/2093/reviews/6/ (user reviews)
- https://www.albumoftheyear.org/user/jaythamusicguy/album/722840-2093/ (user review)

**Plugg / pluggnB / ambient plugg**
- https://en.wikipedia.org/wiki/Plugg
- https://en.wikipedia.org/wiki/Pluggnb
- https://en.wikipedia.org/wiki/Autumn_(rapper)
- https://www.xxlmag.com/soundcloud-scenes-plugg-rap/
- https://stories.complex.com/rap-new-underground/22/
- https://nobells.blog/eoy_2021-the-year-plugg-took-over/
- https://www.broadwayworld.com/bwwmusic/article/SoundCloud-Profiles-Underground-Rap-Scene-Plugg-Featuring-Mexikodro-Nebu-Kiniza-Bktherula-More-20220607
- https://www.melodigging.com/genre/dream-plugg
- https://rateyourmusic.com/list/LilJazy/ambient-plugg/3/ (user list)
- https://en.wikipedia.org/wiki/Cloud_rap

**Drill / rage-drill**
- https://www.soundonsound.com/techniques/inside-track-central-cee-straight-back-it
- https://en.wikipedia.org/wiki/Drill_music
- https://en.wikipedia.org/wiki/UK_drill
- https://en.wikipedia.org/wiki/Brooklyn_drill
- https://ampedstudio.com/blog/what-is-drill-music/
- https://www.cedarsoundstudios.com/blogs/news/how-to-mix-uk-drill-vocals-like-central-cee-tight-dry-and-up-front (vendor)
- https://www.complex.com/music/a/shawn-setaro/pop-smoke-songs-recording
- https://www.complex.com/music/pop-smoke-2020-cover-story/
- https://en.wikipedia.org/wiki/Tunnel_Vision_(Pop_Smoke_song)
- https://www.complex.com/music/a/dimassanfiorenzo/best-teenage-rappers-right-now-2025-rankings

**Jersey club / phonk**
- https://orphiq.com/resources/what-is-jersey-club
- https://djnajade.com/what-is-jersey-club/
- https://www.trackslab.com/jersey-club-bpm/
- https://en.wikipedia.org/wiki/Phonk
- https://en.wikipedia.org/wiki/List_of_Internet_music_genres
- https://futureproofmusicschool.com/blog/what-is-phonk

**Reggaeton**
- https://www.billboard.com/music/latin/la-paciencia-bad-bunny-no-1-latin-producer-2025-interview-1236147693/
- https://www.rollingstone.com/music/music-latin/tainy-bad-bunny-yhlqmdlg-960570/
- https://en.wikipedia.org/wiki/El_%C3%9Altimo_Tour_Del_Mundo
- https://www.mixonline.com/recording/follow-vocal-365667
- https://gearspace.com/threads/wisin-y-yandel-vocals.463259/ (forum)

**Melodic trap**
- https://daily.redbullmusicacademy.com/2017/08/seth-firkins-interview/
- https://daily.redbullmusicacademy.com/2017/09/instrumental-instruments-auto-tune/
- https://www.pastemagazine.com/music/scene-report/finding-your-voice-through-auto-tune
- https://en.wikipedia.org/wiki/Seth_Firkins
- https://en.wikipedia.org/wiki/Fuck_Up_Some_Commas
- https://www.redbullmusicacademy.com/lectures/alex-tumay-lecture/
- https://en.wikipedia.org/wiki/Alex_Tumay
- https://www.hotnewhiphop.com/86801-young-thug-engineer-alex-tumay-destroys-any-anti-auto-tune-argument-news
- https://tunedrip.com/blogs/news/create-young-thug-level-vocals-with-our-custom-preset (vendor; unverified numbers)
