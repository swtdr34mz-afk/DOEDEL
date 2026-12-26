# HANDOFF - DÖDEL (two bagpipes in one: SCOTTISH and GERMAN; in the DAW and in files: DOEDEL)

## State (26.12.2026)
- Only the sound engine and two listening examples (`tools/build.sh`, `tools/demo2.py OUT.wav`, `tools/demo3.py OUT.wav`). No plugin, no panel, no workflows.
- Example 1: GERMAN liked as it is, it must stay so (compare against the old engine: at most rounding, -130 dB). SCOTTISH liked, but its leaps from tone to tone had to become fat, juicy and melancholic: JUICE, example 2 (before / after). Not judged yet.
- Next: the word on example 2. Then the workflows on `main` first (standard, section 5), the plugin around the engine (template DROEHNT: one plugin, two instruments), the panel from the two photos.

## Decisions
- One plugin with both pipes, one engine. SCOTTISH = the normal, higher one. GERMAN = a baritone / bass, an octave below the real one.
- Scottish: chanter from B flat (root 70), three drones (root -24, -12, -12), scale of pure intervals with 7/8 and 7/4. German: root A (57), two drones a fifth apart (root -24, -17), minor.
- The owner's photos and recordings were yardsticks only, never put them here.
- Not shrill: 2.5 to 4 kHz is held down on purpose (WARM), a real pipe is loudest there.

## Engine (`dsp/pipes.h`)
- `Bag` one pressure for all reeds (arm, breath), `Reed` a drone, `Chanter` the melody pipe. No tongue, no loud and soft: tones are told apart by grace notes only, for now written in the demos. In the plugin they must come by themselves (GRACE).
- `measured.inc` from `tools/table.py` (needs the CC0 tones: `sf2.py` unpacks them from the SoundFont of github.com/brokosz/PipePlayer into `ref/ghb`). `german()` = one hill at 1.7 kHz, measured with `tools/env.py`, moved down by DEEPER.
- Early reflections comb a tone that stands this still: more than .4 on the chanter makes single tones 5 dB louder than others.

- JUICE (`Knobs::juice`, GERMAN 0, SCOTTISH .95): the finger rolls off the hole (15 to 35 ms instead of 3), the old tone keeps ringing in the wood (`Tail`), the new one is found from below (`sigh`), begins dark and thick and opens (`shade`, `wah`), with an octave below for a moment (`under`), late finger vibrato. All of it draws from its own dice `jr`, so 0 is the old engine.
- Scottish ornaments in `demo3.py` (`run`): slurs through the holes below instead of the thin high G. GRACE in the plugin has to do the same.

## Measured
- Pitch of a held tone within 1 cent, overtones 0.2 to 3 dB alive, like the real one. Every tone equally loud within 3 dB (A).
