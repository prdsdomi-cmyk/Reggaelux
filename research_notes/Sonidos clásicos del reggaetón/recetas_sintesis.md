# Recetas de síntesis para sonidos de reggaetón (parameter-level, for Reggaelux presets)

How to read these notes:
- **Cited Findings** are numbers or claims that came from a named source. Every one has a link.
- **Inferences** turn those findings into Reggaelux preset recipes. Values marked **[SP]** ("starting point") are standard sound-design defaults that I did not find in a cited source. They are engineering judgment, so tune them by ear. Reggaelux names are used throughout: tables BÁSICO / PULSO PWM / VOCAL CHOP / MARIMBA BELL / PLUCK GLASS / SUB 808 / FM ORGÁNICO / FM METAL / HARD SYNC / WAVEFOLD / DIGITAL / FLAUTA; ENV1 = amp, ENV2/ENV3 = mod; LFO1-3; Macros M1-M4.
- Overall caveat: published tutorials mostly describe sounds qualitatively. Many key numbers live only in screenshots or videos I could not read (Ableton 808 videos, Attack strings, MusicRadar drums). Reggaetón-specific tutorials with exact numbers were not found in text form (see Gaps).

---

## 1. Genre context and tempo/rhythm defaults (needed for tempo-synced presets)

### Takeaway
Reggaetón sits around 90 BPM with the dembow kick/snare pattern. Commercial reggaetón sound sets are mostly sine sub basses, synth pads with very low cutoff, pluck/rhythm synths that double the snare, and leads. That suggests the "dembow duck" and tempo-synced LFO/delay defaults should assume about 90 BPM.

### Cited Findings
- NI's beginner reggaetón tutorial uses **90 BPM**. Kick on beats 1 and 2. Snare on the last 16th of beat 1 and the 3rd 16th of beat 2, both at velocity 100, looped over 2 bars. NI calls this the classic "Dem Bow" rhythm. — [Native Instruments blog: Reggaeton](https://www.native-instruments.com/blogs/blog/reggaeton)
- In the same tutorial, the chord pad (Massive X "Vintage Pro", Synth Pad tag) has its **filter cutoff lowered to around 100 Hz**. The bass is described as a "big, sine-based sub bass" following the chord roots. A "rhythm synth" (Gemstar) plays on the snare hits at velocity 80, following the chords. — [Native Instruments blog: Reggaeton](https://www.native-instruments.com/blogs/blog/reggaeton)
- Level balance in that mix: pad −3 dB, sub bass −11.7 dB, rhythm synth −7.6 dB, lead −4 dB, FX −12 dB. — [Native Instruments blog: Reggaeton](https://www.native-instruments.com/blogs/blog/reggaeton)

### Inferences
- At 90 BPM: 1/16 = 167 ms, 1/8 = 333 ms, dotted 1/8 = 500 ms, 1/4 = 667 ms, 1 bar = 2.67 s (arithmetic). Default delay times: dotted-1/8 or 1/8 ping-pong. Default LFO wobble rates: 1/8 or 1/4 triplet.
- Default "dembow duck" pattern: duck on the dembow kick positions, with about 100–200 ms recovery so pads and basses pump with the groove **[SP]**.
- A "rhythm synth" preset category (short chordal pluck that doubles the snare rhythm) is genre-idiomatic, per NI.

### Gaps
- I found no written, number-level reggaetón-specific Serum/Vital tutorial. Those exist as YouTube videos ("como hacer un pluck de reggaeton", "808 reggaeton serum"), which I could not read as text.

---

## 2. 808 bass (clean, distorted, gliding, short punchy) and sub sine bass

### Takeaway
An 808 is a sine (optionally saturated) pitched 2–3 octaves down, with a fast downward pitch envelope for the "knock" (a few semitones over roughly 10–50 ms), an amp decay from short (punchy) to long (about 1 s or more, sustained), mono/legato glide for slides, and saturation for presence on small speakers.

### Cited Findings
- Base: one oscillator, pitched down 2–3 octaves, sine wave. — summarized from search results for [Ableton 808 tutorials](https://www.ableton.com/en/blog/808-bass-tutorials-creation-mix/) and related 808 guides ([Amped Studio](https://ampedstudio.com/blog/secrets-of-808-bass/), [Unison](https://unison.audio/808-drum/)). The exact attribution between these pages was not verified.
- Pitch envelope: start **2–4 semitones above target, drop to 0 within 20–50 ms**. Another guide: **1–2 semitones over 10–30 ms**, warning that too much makes it metallic. — search-result summaries of 808 guides ([Unison](https://unison.audio/808-drum/), [Amped Studio](https://ampedstudio.com/blog/secrets-of-808-bass/)). Sources disagree on depth and time.
- MusicRadar "punchy hip-hop 808" (Cubase Retrologue): Osc 1 sine, voicing **Mono**. The filter envelope is routed to pitch at **+34** (synth-specific units). Filter env **Decay 44 ms, Sustain 0** (described as the source of the mid-range "thump"). Amp env **Sustain 0, Decay 1 s**. Saturation: PSP MixSaturator "Valve2" with input "cranked to the max". — [MusicRadar](https://musicradar.com/tuition/tech/how-to-create-punchy-hip-hop-808-bass-570807)
- A long release or decay gives a sustained 808. A short one gives a punchy thud. Use a soft rather than very short attack if layering with a kick. — search summaries of [Amped Studio](https://ampedstudio.com/blog/secrets-of-808-bass/) / [Unison](https://unison.audio/?p=528538)
- Glide: mono mode plus portamento. It only glides when notes are played legato (overlapping). One guide suggests a glide value around "40" (synth-specific units). Lower is a faster slide, higher is a slower, dramatic bend. — search summaries of [Audeobox FL Studio 808](https://www.audeobox.com/learn/fl-studio/how-to-make-808s-in-fl-studio/) and related
- The 808 bass drum has an "unnaturally long decay". Ableton's 808 videos cover compression plus pitch envelope (Seri), slide/glide techniques (DECAP), and overtones for translation (Guido), but the text gives no numbers. — [Ableton blog](https://www.ableton.com/en/blog/808-bass-tutorials-creation-mix/)

### Inferences (Reggaelux recipes)
**A. 808 LIMPIO (clean, long)**
- OSC1: SUB 808, pos 0.0 (pure sine), semitone −24 (play C1–C2 region), level 100%, unison 1, route Direct (or Filter 1 fully open). OSC2/3 off.
- ENV1: A 1–3 ms, D 1.0–1.5 s, S 0, R 150–300 ms **[SP]** (decay matches MusicRadar's 1 s).
- Pitch knock: ENV2 → OSC1 pitch, +3 st (range 2–4), A 0, D 30 ms (20–50), S 0 (cited range).
- Mono + legato, glide 0 (variant C adds it). Keytrack irrelevant.
- FX: EQ low shelf flat, HPF ~25–30 Hz **[SP]**. Comp 3:1 light **[SP]**.

**B. 808 SUCIO (distorted)**
- Same as A, plus OSC1 pos 0.4–0.7 (saturated region of SUB 808) or Distortion soft, drive high. MusicRadar maxes a valve saturator.
- Add a parallel upper octave: OSC2 = SUB 808 pos 0.3 at +12 st, level 25–35%, so the harmonics read on phones **[SP]**, consistent with Ableton/Guido's overtone advice.
- Filter 1 LP24 at ~2–4 kHz, res 10%, so the distortion fizz is tamed **[SP]**.
- Comp after distortion. Dembow duck optional (depth 30–50%) **[SP]**.

**C. 808 GLIDE (slides)**
- As A or B, Mono + Legato ON, glide 60–150 ms (quick slide). Use 200–400 ms for dramatic bends **[SP]**. Glide only on overlapping notes (cited behavior).
- M1 = glide time, M2 = drive, M3 = decay.

**D. 808 CORTO / PUNCHY**
- ENV1: A 0–1 ms, D 250–450 ms, S 0, R 50 ms **[SP]**.
- Pitch env +4 st, D 40–50 ms (upper end of the cited range, for a "boom" knock). Add ENV3 → Filter 1 cutoff (LP24 start ~150 Hz, env +3–4 octaves, D 44 ms), copying MusicRadar's 44 ms "thump" envelope.
- Distortion soft, medium drive.

**E. SUB SENO (sub sine bass, NI-style "big sine-based sub")**
- OSC1: BÁSICO pos 0 (sine) or SUB 808 pos 0, semitone −12/−24. ENV1 A 5 ms, D 0, S 100%, R 80–150 ms **[SP]**. No pitch env. Mono, glide 0–30 ms. Very light soft saturation for audibility. Optional dembow duck 20–40%.

### Gaps
- Exact ms values for glide in reggaetón 808s, and preferred distortion types, came only from videos I could not read.
- Pitch-envelope depth and time conflict between sources (2–4 st / 20–50 ms vs 1–2 st / 10–30 ms). Both are given above.

---

## 3. Reese bass and wobble bass

### Takeaway
Reese = two (or more) saws detuned roughly 15–50 cents, into an LP24 around 1.5 kHz, with an LFO-swept notch for movement. Wobble = an LFO (tempo-synced) on LP filter cutoff, with resonance.

### Cited Findings
- Two saw (or square) oscillators, the second detuned with fine tune for a phasing effect. — [Avid: How to make a Reese bass](https://www.avid.com/resource-center/how-to-make-a-reese-bass)
- Detune amounts vary: about ±25 cents (Computer Music), about 50 cents (Sample Focus), and 15–30 cents (Venus Theory, who says more can sound unstable). LANDR's "0.25 to 0.5 cents" is likely a typo for 25–50. — search summaries of [Computer Music via PressReader](https://www.pressreader.com/australia/computer-music/20180124/282703342505568), [Sample Focus](https://samplefocus.com/blog/create-a-resse-bass-on-ableton-live/), [Venus Theory](https://rosetta.to/u/venustheory/reese-bass-tutorial-free-synth-burial-neuro-witch-house-wave-trap), [LANDR](https://blog.landr.com/reese-bass)
- Filter: 24 dB/oct LP, often around **1.5 kHz** (Venus Theory). MusicRadar Reese-style sub: LP24, cutoff ~30%, keytracking max. — [Venus Theory](https://rosetta.to/u/venustheory/reese-bass-tutorial-free-synth-burial-neuro-witch-house-wave-trap); [MusicRadar](https://musicradar.com/tuition/tech/how-to-create-a-throbbing-reese-style-sub-bass-569510)
- Movement: a second filter in notch mode with an LFO on cutoff. Notch resonance sets intensity. — [Native Instruments: Reese bass](https://www.native-instruments.com/blogs/blog/reese-bass); [Avid](https://www.avid.com/resource-center/how-to-make-a-reese-bass)
- Turn off phase randomization so the saws start aligned (Vital guide). — search summary, [Future Proof Music School](https://futureproofmusicschool.com/blog/reese-bass-sound-design-everything-you-need-to-know)

### Inferences (Reggaelux recipes)
**REESE**
- OSC1 BÁSICO pos ~0.67 (saw), −12 st, fine −12 ct. OSC2 same, fine +12 ct (total ~25 ct). Optional OSC3 = SUB 808 sine −24 st, level 60%, route Direct (keeps the sub clean).
- Unison 1–2 per osc, detune small. Mono.
- Filter 1 LP24, cutoff 1.5 kHz, res 15%, drive 20%, keytrack 50% **[SP]**. Filter 2 SVF notch, cutoff 800 Hz, res 50%, LFO1 → F2 cutoff, sine, 1/2 bar or 0.3–1 Hz, depth ±1.5 octaves **[SP]**.
- ENV1 A 5 ms, S 100%, R 100 ms. Distortion soft light, chorus off (keep mono), dembow duck 40%.
- For reggaetón (less aggressive than DnB), use about 15 ct total detune and lower the cutoff to ~600–900 Hz **[SP]**.

**WOBBLE**
- OSC1 BÁSICO saw −12, OSC2 PULSO PWM square −12 +7 ct, OSC3 sine −24 Direct.
- Filter 1 LP24 cutoff 300 Hz, res 40–55%, drive 30%. LFO1 → F1 cutoff, +3–4 octaves, sine or triangle, synced 1/8 (or 1/4T), retrigger ON. M1 = LFO rate (1/4 → 1/16) **[SP]**.
- Distortion soft medium, then EQ, then comp.

### Gaps
- No reggaetón-specific reese/wobble references found. These are mostly a moombahton/EDM crossover idiom.

---

## 4. Plucks (classic reggaetón pluck, bell pluck, marimba, kalimba, steel drum, pizzicato, nylon guitar) and arps

### Takeaway
Plucks = near-zero attack, fast decay, zero or low sustain on both the amp and the filter envelope. Brightness comes from a filter env on an LP. Width comes from unison or detune. Mallet/bell timbres come best from inharmonic (FM/metal/bell) tables with short decays. Realistic marimba, steel drum, guitar and pizzicato are better sampled.

### Cited Findings
- Plucks are built with a short attack and fast decay. Shape the envelope to the tempo. LFO delay can create a "double-pluck" hit. — [Cymatics: Creating plucks in Serum](https://cymatics.fm/blogs/production/creating-plucks-xfer-serum)
- Unison on both oscillators makes plucks bigger (Splice). MusicRadar melodic-techno pluck: unison 4 with some detune on Osc B. — search summaries of [Splice](https://splice.com/blog/?p=4651) and [MusicRadar](https://musicradar.com/how-to/how-to-program-a-melodic-techno-synth-sound)
- Macro morphing between focused mono and detuned stereo is a useful pluck macro design. — search summary, [ADSR Sounds progressive house pluck](https://www.adsrsounds.com/serum-tutorials/progressive-house-pluck-serum/)
- FM bells: a DX7-style tubular bell recreated with operator pairs at about **1:3.5** ratio (an accidental 1:4 in the top octave). — search summary, [Pianobook Modular FM Bell](https://www.pianobook.co.uk/packs/modular-fm-bell/)
- NI FM8 guide: modulator ratio **22** for a dissonant bell attack. — search summary, [NI: What is FM synthesis](https://www.native-instruments.com/blogs/blog/what-is-fm-synthesis)
- Higher carrier:modulator ratio means thinner and more "twangy". — search summary, [Muzines: Practically FM](https://www.muzines.co.uk/articles/practically-fm/3945)

### Inferences (Reggaelux recipes)
**PLUCK CLÁSICO REGGAETÓN (rhythm/chord pluck)**
- OSC1 BÁSICO pos 0.67 (saw), 0 st, unison 3–4, detune 15%, spread 50%. OSC2 PULSO PWM pos 0.3 (narrow pulse), +12 st, level 40%. Route both → F1.
- F1 LP24 (or LP12 for brighter) cutoff 400 Hz, res 20%, keytrack 50%. ENV2 → cutoff +4–5 octaves, A 0, D 180–300 ms, S 0, R 150 ms **[SP]**.
- ENV1 A 0–2 ms, D 350–500 ms, S 0–10%, R 200 ms **[SP]**. Velocity → cutoff 30%.
- FX: chorus light, ping-pong 1/8 dotted, mix 15–20%, reverb small-medium size 40%, mix 15%. Dembow duck 20%.
- Macros: M1 cutoff/env amount, M2 decay, M3 width (unison detune + spread), per ADSR's mono↔stereo morph idea.

**BELL PLUCK**
- OSC1 FM METAL or MARIMBA BELL pos 0.5. OSC2 BÁSICO sine +12 or +19 st (an octave plus a fifth), level 40% **[SP]**. ENV1 A 0, D 1.2–2 s, S 0, R 1 s. F1 LP12 4–6 kHz. Reverb 50% size, mix 25%. If FM METAL lets you set a ratio, ~1:3.5 is the classic DX bell (cited).

**MARIMBA / XILÓFONO**
- OSC1 MARIMBA BELL pos 0.2 (woodier). OSC2 BÁSICO sine +24 st (4th-harmonic "tick" partial approximation) level 15% with its own ENV3 D 30 ms **[SP]**. ENV1 A 0, D 400–700 ms (marimba) / 250 ms (xylophone, played +12), S 0, R D-length. F1 LP12 ~3 kHz, keytrack 100%, velocity → cutoff 40%. Real marimba: **better sampled**.

**KALIMBA**
- OSC1 PLUCK GLASS or MARIMBA BELL pos 0.6, OSC2 FM ORGÁNICO at +24 level 20% (metallic tine overtone) **[SP]**. ENV1 A 0, D 600 ms–1 s, S 0, R 400 ms. Short noise click (noise osc, ENV3 D 5–10 ms, HP 3 kHz, level 10%) **[SP]**. Light reverb.

**STEEL DRUM (pan)**
- OSC1 FM METAL pos 0.3. OSC2 BÁSICO sine +12 at 40%. ENV1 A 0, D 700 ms, S 0. A small upward pitch "bloom" (ENV3 → pitch −0.3 st to 0 over 40 ms) **[SP]**. F2 BP ~1.5 kHz mix 30% for nasal character **[SP]**. Better sampled for realism.

**PIZZICATO**
- OSC1 BÁSICO saw, unison 2, detune 8%. F1 LP24 cutoff 600 Hz, ENV2 +3 oct D 80 ms. ENV1 A 0, D 200–300 ms, S 0, R 150 ms. Reverb medium. Better sampled (ensemble pizz).

**NYLON / GUITARRA ACÚSTICA**
- Best: comb filter (Karplus-style). Noise osc burst (ENV3 A 0 D 10–15 ms) → F2 Comb with keytrack 100% (comb tuned to note), resonance/feedback 85–95% sets sustain, F1 LP12 2.5 kHz to soften **[SP]**. Alternative: PLUCK GLASS pos 0.2 with ENV2 → LP. Strongly **better sampled** for real reggaetón guitar riffs.

**ARP / SECUENCIA**
- Reuse the classic pluck with D 150–220 ms (fits 1/16 at 90 BPM = 167 ms) and ping-pong 1/8 dotted at 20–25% **[SP]**. LFO2 (S&H/random, synced 1/16) → F1 cutoff ±0.5 oct for animation. Arpeggiator: not in the spec, so sequence in the host.

### Gaps
- No text source gave numeric marimba/kalimba/steel-drum recipes. Recipes above are **[SP]**.

---

## 5. Synth flute / pan flute

### Takeaway
Gordon Reid's analogue flute: a sawtooth through an HP (a few hundred Hz) plus LP (~2 kHz, moderate resonance, a few percent keytrack), sustain at max, no noise, and a ~5–6 Hz brightness (filter) LFO instead of pitch vibrato, ideally delayed. Pan pipes add breath "chiff". Reverb is critical.

### Cited Findings
- Saw oscillator, LP and HP filters. HP cutoff "in the region of a few hundred Hertz". LP cutoff **2 kHz**, moderate resonance. LP keytrack "a few percent". — [SOS Synth Secrets: Practical Flute Synthesis](https://www.soundonsound.com/techniques/practical-flute-synthesis)
- Envelope: attack not instantaneous but not slow, no decay, sustain max, release quick then extended so notes overlap. Same contour on the VCA and the LP. — [SOS: Practical Flute Synthesis](https://www.soundonsound.com/techniques/practical-flute-synthesis)
- Modulation: brightness (LP cutoff) modulated at **~5–6 Hz**, blowing pressure varying about ±10%. Delayed modulation would be better. Aftertouch → LP cutoff. Reid advises against adding white noise. Good reverb is critical. — [SOS: Practical Flute Synthesis](https://www.soundonsound.com/techniques/practical-flute-synthesis)
- At low volume a flute is dominated by the fundamental. — [SOS: Practical Flute Synthesis](https://www.soundonsound.com/techniques/practical-flute-synthesis)
- A recorder approximates an open pipe (full harmonic series), so saw or triangle suits it. — [SOS: Synthesizing Wind Instruments](https://www.soundonsound.com/techniques/synthesizing-wind-instruments)
- SOS also has a dedicated pan-pipes article (not read in full). — [SOS: Synthesizing Pan Pipes](https://www.soundonsound.com/techniques/synthesizing-pan-pipes)

### Inferences (Reggaelux recipes)
**FLAUTA SINTÉTICA (Reid-style)**
- OSC1 BÁSICO saw (pos 0.67) or FLAUTA table. F2 SVF HP 300 Hz → F1 LP12 2 kHz, res 30%, keytrack 5–10% (route serial if possible, or use EQ low-cut ~300 Hz).
- ENV1 A 40–80 ms, D 0, S 100%, R 150–250 ms **[SP]** for times; shape cited. ENV2 = same → F1 cutoff, small amount.
- LFO1 sine 5.5 Hz → F1 cutoff ±10%, delay 300–500 ms (Reid wanted delay; value **[SP]**). Optional small LFO → pitch ±5–10 cents **[SP]**.
- Aftertouch → cutoff. Reverb size 60%, mix 25–30%.

**PAN FLUTE (pop/reggaetón "zampoña" lead)**
- OSC1 FLAUTA pos ~0.3 or BÁSICO sine/triangle. Noise osc white → F2 BP ~2–3 kHz res 30%, level 10–15%, own ENV3 A 0 D 60–100 ms for the "chiff", plus a low steady breath (10%) **[SP]**. Note: Reid avoids noise for orchestral flute, but pan pipe chiff is what makes the reggaetón/latin-pop pan flute read.
- ENV1 A 20–40 ms, S 100%, R 200 ms. Vibrato LFO 5 Hz, delay 400 ms, ±10 ct **[SP]**. Reverb large, mix 30%. Delay 1/8 dotted 15%.

### Gaps
- I did not read Reid's pan-pipe article, so the chiff numbers are **[SP]**.

---

## 6. Leads (square, saw, laser/zapp, supersaw) and vocal-chop formant leads

### Takeaway
Supersaw = 7 saws, modest detune (JP-8000 used narrow, uneven pair offsets), free/random phase, plus an HP to remove low-end mud. Square and saw leads are mono/legato with short glide and delayed vibrato. Zaps are fast, large downward pitch envelopes.

### Cited Findings
- Vital supersaw: Osc1 saw, **7 voices**, detune near default. Detune above ~**50%** becomes dissonant. Osc2: **3 voices, ~7% detune**. — search summary, [MusicRadar supersaw](https://www.musicradar.com/how-to/supersaw-synth-sound)
- Serum supersaw (forum): saw with random phase, **7–8 voices**, plus a second osc an octave up and a few cents sharp, with a touch of white noise. — search summary, [KVR forum](https://www.kvraudio.com/forum/viewtopic.php?p=7432823)
- JP-8000: a center saw plus 6 detuned saws in 3 pairs offset at roughly 0.2 / 0.6 / 1.0 detune units. A hidden highpass inside the supersaw oscillator. Free-running phase. — search summaries of [Music Production Wiki](https://musicproductionwiki.com/articles/how-to-recreate-the-supersaw), [Perfect Circuit](https://www.perfectcircuit.com/signal/super-saw-history)
- Brass/lead realism: vibrato around **5 Hz** at very low depth (Reid, for brass). — [SOS: Synthesizing Brass Instruments](https://www.soundonsound.com/techniques/synthesizing-brass-instruments)

### Inferences (Reggaelux recipes)
**SUPERSAW**
- OSC1 BÁSICO saw, unison 7, detune 25–35% (stay < 50%), spread 80%. OSC2 saw +12 st, unison 3, detune 7%, level 50%. Noise 5%. F1 SVF HP 150–200 Hz (JP-style hidden HP) → F2 LP24 8–12 kHz. ENV1 A 5 ms, S 100%, R 300 ms. Chorus off (unison does it), reverb 40% mix 20%, ping-pong 1/8 dotted 15%. Dembow duck 30–50%.

**SQUARE LEAD**
- OSC1 PULSO PWM pos 0.5 (50% square), OSC2 PULSO PWM −12 st or +7 ct, level 50%. LFO2 triangle 0.5 Hz → OSC1 position (PWM) ±0.15. F1 LP24 3 kHz res 15%, ENV2 +1 oct D 200 ms. Mono legato, glide 40–80 ms. Vibrato LFO1 5 Hz, ±15 ct, delay 300 ms. Delay 1/8 dotted 20% **[SP]** for all numbers.

**SAW LEAD**
- OSC1 saw, unison 2–3, detune 10%. OSC2 saw +12, +5 ct. F1 LP24 2.5 kHz res 25%, ENV2 +2 oct D 300 ms S 40%. Mono legato glide 50 ms. Distortion soft light. Vibrato as above **[SP]**.

**LÁSER / ZAPP LEAD**
- OSC1 BÁSICO square or HARD SYNC pos 0.6. ENV2 → OSC1 pitch **+24 to +36 st**, A 0, D 60–150 ms, S 0 (fast downward sweep). Optional ENV3 → HARD SYNC position for an extra "pew" **[SP]**. Mono, glide 30 ms. Ping-pong 1/16 30%.

**VOCAL CHOP / FORMANT LEAD**
- OSC1 VOCAL CHOP, LFO1 (synced 1/8 or 1/16, S&H or stepped random, retrigger) → position 0–1 (vowel hopping). Or ENV2 → position (A→I→O per note). Unison 2, detune 8%. F1 BP 1.2 kHz res 20%, mix 40%. ENV1 A 2 ms D 250 ms S 30% R 150 ms. Pitch: ENV3 → pitch +1 st to 0 over 40 ms (vocal "scoop"). Delay 1/8 25%, reverb 20% **[SP]**. Real vocal chops are **better done with the sampler osc** (user sample, chopped).

### Gaps
- No reggaetón-lead-specific numeric tutorials found.

---

## 7. Brass stabs / synth brass and orchestra hit

### Takeaway
Synth brass = saw(s) with a filter envelope opening from dark to bright (amount scaled by velocity), a brief pitch instability at the attack (about 50 ms), delayed ~5 Hz vibrato at low depth, and a very short release. An orchestra hit is a layered sample in practice.

### Cited Findings
- Brass attack pitch instability lasts **about 50 ms**. Velocity scales the filter-envelope amount. Resonance rises with loudness. Release "very short". Attack shorter at higher velocity. — [SOS: Synthesizing Brass Instruments](https://www.soundonsound.com/techniques/synthesizing-brass-instruments)
- Vibrato ~**5 Hz**, depth "very low, otherwise the timbre will sound electronic", delayed via a ramp. Growl: a triangle LFO at **~80 Hz** on the filter, gated by an AD envelope. — [SOS: Synthesizing Brass Instruments](https://www.soundonsound.com/techniques/synthesizing-brass-instruments)
- Minimoog brass starts from a single saw with a fast filter decay. Digital-synth brass adds a second detuned saw and pitch-envelope detuning on the attack. — search summaries of [SOS: Brass synthesis on the Minimoog](https://www.soundonsound.com/techniques/brass-synthesis-minimoog), [SOS: Creating analogue sounds on digital synths pt 3](https://www.soundonsound.com/techniques/creating-analogue-sounds-digital-synths-part-3)
- FM brass: the modulator envelope drives the brightening (vs the analogue VCF approach). — search summary, [Muzines: Practically FM](https://www.muzines.co.uk/articles/practically-fm/3961)

### Inferences (Reggaelux recipes)
**SYNTH BRASS STAB**
- OSC1 saw, OSC2 saw +7 ct (or unison 2, detune 10%), optional OSC3 saw −12 at 40%. F1 LP24 cutoff 500 Hz, res 15%, keytrack 50%. ENV2 → cutoff +3 oct, A 30–60 ms, D 300 ms, S 50%, R 150 ms. Velocity → ENV2 amount 50% (cited principle).
- ENV1 A 10–20 ms, D 200 ms, S 80%, R 80–120 ms (for stabs: S 0, D 250–350 ms). ENV3 → pitch −0.5 st to 0 over 50 ms (the 50 ms instability).
- LFO1 sine 5 Hz → pitch ±5 ct, delay 400 ms. Optional LFO3 80 Hz triangle → F1 cutoff, small, gated by ENV3 (growl).
- Chorus light, reverb hall 30%. Time numbers are **[SP]**. Shapes and 50 ms / 5 Hz / 80 Hz are cited.

**FM BRASS variant**
- OSC1 FM ORGÁNICO, ENV2 → position (brighter as the env rises) instead of the filter.

**ORCHESTRA HIT**
- **Better sampled** (it is a classic sample, e.g. Fairlight ORCH5). Synth approximation: OSC1 saw unison 5 detune 20% (string body) + OSC2 FM METAL +12 (brass bite) + OSC3 BÁSICO square −12 + noise burst (ENV3 D 80 ms). All with ENV1 A 0, D 400–600 ms, S 0, R 300 ms. F1 LP24 6 kHz. Reverb large, mix 30% **[SP]**.

### Gaps
- Reid gives few ms values. The ADSR numbers above are standard defaults, not cited.

---

## 8. Strings / string pads (Triton-style), choir "ahh", warm pads and atmospheres

### Takeaway
Strings = saws (or a pulse with LFO PWM) plus an octave-up second oscillator, slight detune (1–10%), medium-to-long attack and release, gentle LP with a little resonance, and generous chorus. Choir = formant/vocal tables or BP filtering on saws. Reggaetón pads are often filtered very dark (NI used ~100 Hz cutoff on its pad).

### Cited Findings
- Attack Magazine analogue strings: Osc 1 square/pulse with PWM from a sine LFO (speed "shouldn't be too fast", moderate depth). Osc 2 saw **one octave above**, slightly sharp via fine tune, mixed quieter. LP with a small amount of resonance. Filter env for slight timbral variation. Attack and release raised. — [Attack Magazine: Analogue-style string synthesis](https://www.attackmagazine.com/technique/tutorials/analogue-style-string-synthesis/)
- Ableton: detune of **1–10%** is usually enough. Too much dilutes pitch clarity. For strings, use a saw blended with a saw or square. Medium-to-long attack and release. — search summary, [Ableton: Pad It Out](https://www.ableton.com/blog/pad-it-out-10-ways-make-distinctive-pad-sounds/)
- ZebraCM tutorial: saw detuned −5 / +5. Chorus and reverb for shimmer. Apple ES2: higher chorus values broaden the sound. — search summaries ([MusicRadar Gorillaz strings](https://musicradar.com/how-to/gorillaz-synth-string), [Apple ES2 guide](https://support.apple.com/en-is/guide/logicpro/lgsia125dd1/mac))
- PWM can be emulated with two detuned waveforms. — [SOS: Synthesizing strings / PWM string sounds](https://www.soundonsound.com/techniques/synthesizing-strings-pwm-string-sounds)
- Solina-style patch (MusicRadar): 10 unison voices with default detune. — search summary, [MusicRadar Solina](https://www.musicradar.com/how-to/synth-string-synth-choir&quot)
- NI reggaetón pad: cutoff about 100 Hz. — [NI blog: Reggaeton](https://www.native-instruments.com/blogs/blog/reggaeton)

### Inferences (Reggaelux recipes)
**STRINGS TRITON-STYLE (bright synth strings)**
- OSC1 BÁSICO saw, unison 5, detune 12%, spread 70%. OSC2 PULSO PWM pos 0.4, +12 st, +6 ct, level 60%, LFO2 sine 0.4–0.8 Hz → OSC2 position ±0.2. F1 LP12 3.5–5 kHz, res 10%, keytrack 30%. ENV2 → cutoff +1 oct, A 300 ms, D 1 s, S 60%.
- ENV1 A 150–300 ms, D 0, S 100%, R 600 ms–1 s. Vibrato LFO1 5 Hz ±5 ct, delay 500 ms. Chorus depth 50% mix 40%. Reverb size 70%, mix 25%. EQ +2 dB at 3–5 kHz air **[SP]**.
- Note: the Korg Triton string sound is **sample-based**, so a synth recreation only approximates it. For authenticity use a sample in the sampler osc.

**STRING PAD (lush, slow)**
- As above, ENV1 A 600 ms–1.2 s, R 1.5–2.5 s. Cutoff 1.5–2.5 kHz. Dembow duck 30% **[SP]**.

**CORO "AHH"**
- OSC1 VOCAL CHOP pos 0.0 (A vowel), unison 4, detune 10%, spread 60%. OSC2 VOCAL CHOP pos 0.0 −12 st level 50%. Optional LFO3 very slow (0.1 Hz) → position 0–0.15 (A↔E drift). Noise 3–5% via HP 6 kHz for breath. F1 LP12 4 kHz. ENV1 A 300–500 ms, S 100%, R 1.2 s. Chorus 50%, reverb large 80% mix 35% **[SP]**. Classic choir pads are commonly sampled (M1 Choir/Triton-style), which is the better route for realism.

**WARM PAD**
- OSC1 saw unison 4 detune 10%, OSC2 PULSO PWM −12, OSC3 FM ORGÁNICO +12 level 20%. F1 LP24 600 Hz–1.2 kHz (go to ~100–300 Hz for the NI-style dark reggaetón pad), res 15%. LFO1 triangle 0.1–0.2 Hz → cutoff ±0.5 oct. ENV1 A 800 ms, R 2 s. Chorus, reverb 50% mix 30%, dembow duck 30–50%.

**ATMÓSFERA**
- OSC1 WAVEFOLD or DIGITAL, LFO2 0.05 Hz (free) → position 0.2–0.8. Noise 10% through F2 BP swept by LFO3 0.07 Hz. ENV1 A 2 s, R 4 s. Reverb size 95% damping 40% mix 50%. Ping-pong 1/4 30% **[SP]**.

### Gaps
- Attack's exact PWM and cutoff values are in screenshots only.

---

## 9. E-piano / Rhodes, piano-ish, organ, accordion, bells / music box

### Takeaway
FM e-piano: a high-ratio modulator (about 11–18) produces the tine "ding" on top of a soft, decaying, mostly sine body. Bells use inharmonic ratios (about 1:3.5) and long decays. Real piano is **better sampled**.

### Cited Findings
- Attack Magazine FM8 e-piano: modulator ratio **18.00** for the tine, mod amount up to **100**, carrier sustain lowered. — [Attack: FM electric piano](https://www.attackmagazine.com/technique/tutorials/fm-electric-piano/)
- A ratio of about **11 or 13** in a modulator for a Rhodes tine. — search summary, [Yamaha FM 101 part five](https://yamahasynth.com/learn/synth-programming/fm-101-part-five-expanding-your-sound/)
- NI FM8: lower modulator ratios of **2 and 3** to brighten an e-piano body. — search summary, [NI: What is FM synthesis](https://www.native-instruments.com/blogs/blog/what-is-fm-synthesis)
- DX7 tubular bells: about **1:3.5** ratios. — search summary, [Pianobook](https://www.pianobook.co.uk/packs/modular-fm-bell/)

### Inferences (Reggaelux recipes)
**E-PIANO / RHODES**
- OSC1 FM ORGÁNICO pos 0.1–0.2 (near sine, soft FM) = body. OSC2 FM METAL pos 0.5 +24 or +36 st, level 15–25%, with ENV3 A 0 D 150–300 ms S 0 (tine transient, the high-ratio component). Velocity → OSC2 level 60% (harder = more bark).
- ENV1 A 2 ms, D 2.5–4 s, S 0–20%, R 400 ms. Keytrack shorter decay up the keyboard via note → ENV1 decay −30%. LFO1 sine 4–5 Hz → pan (autopan/tremolo) or amp ±20%. Chorus 30%, phaser optional. Reverb 25% **[SP]** for envelope/FX values.

**PIANO-ISH**
- **Better sampled.** Synth approximation: OSC1 BÁSICO pos 0.4 (tri→saw), OSC2 FM ORGÁNICO +12 15%. F1 LP12 with ENV2 +3 oct D 600 ms, velocity → env 60%. ENV1 A 1 ms D 3 s S 0 R 300 ms. Hammer click: noise ENV3 D 8 ms HP 2 kHz 10% **[SP]**.

**ÓRGANO**
- OSC1 BÁSICO sine 0 st (8'), OSC2 sine +12 (4'), OSC3 sine +19 (2 2/3') or −12 (16'), levels about 100/70/50%. ENV1 A 3 ms, S 100%, R 30 ms (organ = gate). A key-click noise burst of 3–5 ms. Rotary emulation: chorus plus LFO 0.8 Hz (slow) / 6.5 Hz (fast) on pan and pitch ±3 ct, M1 = slow/fast. Distortion soft light **[SP]**. Drawbar footages follow standard Hammond practice (8'=fundamental, 4'=+12, 2 2/3'=+19).

**ACORDEÓN**
- OSC1 PULSO PWM pos 0.3 (narrow), OSC2 same +12 ct (musette beating, "wet" tuning), OSC3 same −12 level 40%. F2 BP ~1.5 kHz res 20% mix 40%. ENV1 A 30 ms S 100% R 80 ms. LFO1 6 Hz → amp ±8% (bellows tremolo) **[SP]**. **Better sampled** for realism.

**CAMPANAS / CAJA DE MÚSICA**
- Bells: OSC1 FM METAL pos 0.35 (≈1:3.5 if ratio-based), OSC2 sine +12. ENV1 A 0, D 3–5 s, S 0, R 3 s. Reverb 70% mix 35%.
- Music box: OSC1 MARIMBA BELL or PLUCK GLASS +24 st, OSC2 sine +36 10%. ENV1 A 0, D 800 ms–1.5 s, S 0. F1 HP 300 Hz. Small noise "pluck" tick 5 ms. Reverb 40%, ping-pong 1/8 20% **[SP]**.

### Gaps
- No numeric DX7 E.PIANO 1 patch dump was read. The "ratio 14" figure in folklore was not confirmed. Sources give 11, 13 or 18.

---

## 10. FX: risers, downlifters, sirens, laser zaps, air horn, noise sweeps, impacts

### Takeaway
Risers = noise (± a pitched synth) with LP/BP cutoff and pitch automated upward over 4–16 bars, resonance around 30–50%, and reverb/delay added after. Downlifters are the reverse. A siren is a triangle/sine LFO on pitch. The air horn is basically a **sample**.

### Cited Findings
- Noise → LP filter with a small resonance bump, cutoff automated upward (MusicRadar Pigments). Another MusicRadar piece: resonance to about halfway. — search summaries, [MusicRadar synth sweep FX](https://www.musicradar.com/how-to/synth-sweep-fx), [MusicRadar white noise sweeps](https://musicradar.com/tuition/tech/how-to-perfect-your-white-noise-sweeps-641615)
- Attack's Massive tutorial: a white-noise rise made with pitch-bend automation, then hall reverb with **~3 s** decay. — search summary, [Attack: Essential transition FX](https://www.attackmagazine.com/technique/tutorials/essential-transition-fx-technique-masterclass/)
- Print reverb/delay after the core rise works. Wet FX can mask a weak automation curve. — search summary, [MusicRadar dynamic FX riser](https://musicradar.com/how-to/how-to-create-dynamic-fx-riser)
- MusicRadar has a "10 classic synth FX" tutorial (not read in full). — [MusicRadar](https://www.musicradar.com/tuition/tech/10-classic-synth-fx-and-how-to-create-them-634904)

### Inferences (Reggaelux recipes)
Reggaelux has no host automation, so long sweeps use **slow ENV attack** or **one-shot LFO** (retrigger ON, 1 cycle, saw-up shape, tempo-synced 4–8 bars) as the "automation".
- **RISER / UPLIFTER (8 bars at 90 BPM ≈ 21 s)**: noise 100% → F1 SVF BP (or LP24) res 40%. ENV2 A = 8 bars (or LFO1 saw-up 8 bars, retrigger) → cutoff from 200 Hz → 12 kHz. Plus OSC1 saw unison 7, detune 30%, with ENV2 → pitch +12 to +24 st over the same time. ENV1 A 2 s S 100%. Flanger rate increasing (LFO → flanger mix if available). Reverb size 85% mix 40% (≈3 s decay cited). Ping-pong 1/8 30% **[SP]**.
- **DOWNLIFTER**: same, ENV2 inverted (A 0, D 2–4 bars, S 0) → cutoff 12 kHz → 200 Hz and pitch 0 → −24 st. Reverb 50% **[SP]**.
- **SIRENA** (dancehall/reggaetón siren): OSC1 BÁSICO triangle/square, +12 st. LFO1 triangle 0.5–2 Hz (or synced 1/4) → pitch ±7–12 st. Optional LFO2 6–8 Hz → pitch ±1 st for the "wee-oo" wobble. Delay ping-pong 1/8 dotted 35%, reverb 30% **[SP]**.
- **LÁSER ZAP**: OSC1 sine/square, ENV2 → pitch +36 → 0 st, A 0, D 50–200 ms. Short ENV1 D 250 ms. Ping-pong 1/16 40% for "pew-pew" trails **[SP]**.
- **AIR HORN**: **Use a sample** (the dancehall/reggaetón air horn is a specific recorded sound). Synth approximation: 3 saws/squares at a dissonant cluster (0, +1, +5 st or detuned ±30 ct), F1 BP 1–1.5 kHz res 30%, distortion hard, ENV1 A 5 ms S 100% R 200 ms, a small pitch scoop −2 st → 0 over 80 ms, plus ping-pong 1/8 + reverb **[SP]**.
- **NOISE SWEEP**: noise → F2 BP res 50%, LFO1 sine (synced 1 bar or 2 bars) → cutoff ±3 oct. Stereo via spread/ping-pong. Chorus.
- **IMPACTO (impact/boom)**: OSC1 SUB 808 sine −24, ENV2 → pitch +24 → 0 over 150–300 ms. Noise burst ENV3 D 300 ms → F1 LP sweep down. ENV1 A 0, D 2–3 s, S 0. Distortion soft. Reverb size 90% mix 45% **[SP]**.

### Gaps
- No text source gave a numeric air-horn recipe. It is effectively always sampled.

---

## 11. Percussive synth sounds: 808 kick boom, clap/snare from noise, hi-hats from noise, timbal/conga toms

### Takeaway
Kick = a sine with a fast pitch drop and an amp decay that sets "boom" length. Clap = bandpass noise around 1–2 kHz, re-triggered 3–4 times about 10 ms apart, then a longer tail. Snare = a tone plus noise. Hats = HP-filtered noise with very short (closed) or longer (open) decays. Cymbals and real hats are more convincing sampled, per Reid.

### Cited Findings
- 909-style clap: a VCA envelope triggered **4 times ~10 ms apart**, noise through a **bandpass**. Noise Engineering found ~50 Hz retrigger rate (≈20 ms) sounded best in their patch. KVR forum: 4 retriggers ~**11 ms** apart. Bandpass tuned **~1–2 kHz** with fairly high resonance. Sweetwater: an EQ bump around **1 kHz** after distortion. — [Noise Engineering: Percussion synthesis pt 3](https://noiseengineering.us/blogs/loquelic-literitas-the-blog/percussion-synthesis-part-3-the-sound-of-one-synth-clapping/); [KVR forum: 909/808 clap](https://www.kvraudio.com/forum/viewtopic.php?p=8606994); [Sweetwater](https://www.sweetwater.com/insync/synthesizing-and-creating-your-own-percussion-samples/)
- Closed hat: white noise, tight amp envelope plus LP with short envelope, velocity → decay. Open hat: HP filter with "plenty of resonance". Snare: a fast envelope modulating a comb filter in BP mode, then heavy tape-style drive. Separate shorter reverb for hats, longer for snare. — [MusicRadar: Synthesize drums using noise](https://musicradar.com/how-to/synthesize-drums-noise)
- Analogue synthesis struggles with cymbals. The TR-909 used sampled cymbals. Cymbal modes are discrete frequencies, unlike snare noise. — [SOS: Practical Cymbal Synthesis](https://www.soundonsound.com/techniques/practical-cymbal-synthesis); [SOS node](https://www.soundonsound.com/node/4918350)
- SOS Practical Snare Drum Synthesis models 808/909 snares (808 uses bridged-T resonators). — [SOS](https://www.soundonsound.com/techniques/practical-snare-drum-synthesis)
- Pitch envelope 2–4 st over 20–50 ms for 808 knock (see section 2). For a kick boom, a deeper sweep is standard.

### Inferences (Reggaelux recipes)
**KICK 808 BOOM**
- OSC1 SUB 808 sine, fixed pitch (play ~G0–C1, ≈49–33 Hz) **[SP]**. ENV2 → pitch +24 to +36 st, A 0, D 30–60 ms (exponential), S 0. ENV1 A 0, D 400 ms (tight) to 1.5 s (boom), S 0. Click: noise ENV3 D 3–5 ms → F2 HP 3 kHz, 15%. Distortion soft optional **[SP]**.

**CLAP**
- Noise → F1 SVF BP 1.2 kHz, res 50–60% (cited range 1–2 kHz). Retrigger: LFO1 square/saw-down, rate ~**90–100 Hz (≈10–11 ms)**, LFO delay 0, "fade-out after ~35 ms" (use ENV3 A 0 D 35 ms S 0 as a mod-matrix scaler on LFO1→amp depth) to get 3–4 spikes. Then ENV1 tail A 0, D 150–250 ms, S 0. Distortion soft, EQ +3 dB at 1 kHz, reverb small 25% **[SP]** except cited BP/10 ms.
- Simpler fallback if the scaling trick is not possible: one burst, ENV1 D 180 ms, plus ping-pong delay 10 ms feedback 30% (approximates retriggers; not cited).

**SNARE**
- Tone: OSC1 BÁSICO triangle at ~180–220 Hz, ENV2 → pitch +7 st D 20 ms, ENV1-style short decay (use a dedicated level: ENV3 → OSC1 level, D 80–120 ms). Noise: F1 SVF HP 1.5 kHz → or BP 3–5 kHz, ENV1 A 0 D 150–250 ms. Alternative: noise into F2 Comb (BP-ish) with ENV → comb pitch fast, then hard drive (MusicRadar method). Reverb 30% longer than hats **[SP]**.

**HI-HAT CERRADO / ABIERTO**
- Noise → F1 SVF HP 7–9 kHz res 20% (closed) / res 40% (open, per MusicRadar "plenty of resonance"). Optional OSC1 FM METAL +36 st at 15% for metallic tone. Closed: ENV1 A 0 D 30–60 ms S 0. Open: D 250–400 ms. Velocity → decay 40% (cited principle). Small room reverb. Real hats are **better sampled** (Reid on cymbals).

**TIMBAL / CONGA / TOM**
- OSC1 BÁSICO sine (or MARIMBA BELL pos 0.1 for a skin overtone), pitch C3–G3 (conga ~200–350 Hz; timbal higher and brighter) **[SP]**. ENV2 → pitch +5 to +12 st, D 25–40 ms. ENV1 A 0, D 120–250 ms (slap shorter, open tone longer), S 0. Noise slap: ENV3 D 10 ms → F2 BP 2–4 kHz 15%. Timbal: add F2 BP ~1 kHz res 40% for ring and shorter decay. Velocity → pitch env depth. Real congas/timbales: **better sampled** **[SP]**.

### Gaps
- Exact Reid snare/hat numbers were not extracted (I did not fetch the full articles). Tom and conga numbers are **[SP]**.

---

## 12. Cross-cutting: what to sample vs synthesize

### Takeaway
Synthesize the 808s, sub, reese/wobble, plucks, leads, supersaw, pads, flute-ish, FX sweeps, kick, clap and basic hats. Prefer samples (Reggaelux sampler osc) for Triton-style strings, choir, orchestra hit, air horn, real piano, nylon guitar, accordion, congas/timbales, cymbals, and true vocal chops.

### Cited Findings
- Analogue/synth cymbals are hard. The 909 used samples for cymbals. — [SOS: Practical Cymbal Synthesis](https://www.soundonsound.com/techniques/practical-cymbal-synthesis)
- Supersaw sources caution that settings come from forums and tutorials, not official docs. Adjust by ear. — search summary, [KVR forum](https://www.kvraudio.com/forum/viewtopic.php?p=7432823)
- Reid: brass vibrato depth must be very low "otherwise the timbre will sound electronic", so realism depends on subtle modulation. — [SOS: Synthesizing Brass](https://www.soundonsound.com/techniques/synthesizing-brass-instruments)

### Inferences
- Triton strings/choirs, the M1/Triton orchestra hit and the air horn are themselves sample-ROM sounds. Synthesized versions are approximations, so ship them as "-Synth" variants and offer sampler-based presets for authenticity.
- Suggested universal macro map for Reggaelux presets: M1 = Brillo (filter cutoff + env amount), M2 = Cuerpo/Decay (ENV1/ENV2 decay), M3 = Ancho (unison detune + spread + chorus mix), M4 = Espacio (reverb + delay mix) **[SP]**.

### Gaps
- No primary source covers Triton ROM sample content in detail. I did not research which specific factory presets reggaetón producers used.
