# HANDOFF - DÖDEL (two bagpipes in one: SCOTTISH and GERMAN; in the DAW and in files: DOEDEL)

## State (27.12.2026)
- 1.1: MIST (a user's wish, sound and look accepted on 27.12.2026): the tassels are the control.
- Released as 1.0 (freed on 27.12.2026 after test version 2). Card, manual and Discord text are in the website's repository.
- GERMAN has the octaves +1, 0, -1 on purpose: at -2 the tune lay on its own drones.
- Open: nothing. Not heard by anyone on a Mac or on Linux yet.

## Decisions
- One plugin with both pipes. SCOTTISH = the normal, higher one. GERMAN = a baritone / bass, an octave below the real one. Both sounds are accepted and must stay: `GER` in `tools/demo2.py`, `NEW` in `tools/demo3.py` = the start values in `src/PluginProcessor.h` (`DEF`).
- Scottish: root B flat (70), three drones (root -24, -12, -12). German: root A (57), two drones a fifth apart (root -24, -17). Pure intervals with 7/8 and 7/4; EQUAL is a choice.
- The owner's photos and recordings were yardsticks only, never put them here. Not shrill: 2.5 to 4 kHz is held down on purpose (WARM).
- Each pipe keeps its own knobs, scale, root and sound name (`take`, `swap`; `settle` when the host moves PIPE). With SPLIT both share scale and root, and the names only say whose knobs are on the panel.

## Code
- `dsp/pipes.h`: `Bag` one pressure for all reeds (`pc` = the chanter's own, quick, so a key speaks at once), `Reed` a drone, `Chanter` the melody pipe, `Bank` the overtones in blocks of 16, `Pipes::play` with GRACE (ornaments from how long the last tone stood and where the line goes). JUICE draws from its own dice, so 0 is bare fingers. Early reflections above .4 on the chanter make single tones 5 dB louder.
- `soft` (= BAG) and `rough` (= LIFE, 0 for the German) are 0 in the demos, so those still give the accepted examples. `yowl` = the start from below, `moan` = the tune's end, `wail` = the drones'. HOLD ends the tune cleanly.
- `dsp/mist.h`: MIST, one for both pipes, after the mix and before the tape: air (duller, narrower), two far walls, a valley (the same reverberator), wind up to 3 dB. At 0 bit for bit the old sound; asleep when it is silent.
- `src/PluginProcessor`: the knobs glide every 64 samples, colours are only worked out again while something moves; `phrase` = the last tone rings on for 80 ms, the drones wait 300 ms.
- `src/PluginEditor`: four pictures (dark and lit, for each pipe), every light is cut out of the lit one; `mix` 0 to 1 = the Scot becomes the German. Knobs: caps stand in their light, only grain and pointer turn, 19 or 31 stones.
- The cord (`Cord` in the editor) hangs in 29 pictures for each pipe (`mist_s00..28`, `mist_g00..28`: colour beside its mask), between two of them it shifts. `Fog` = the mist on the cloth, a small drifting pattern under a cut-out of the pipes (`free.jpg` = where the cloth lies free).
- Pictures: `tools/design/jobs.txt` (48 shares of the panel, then the cord `s..`, `g..` and the masks; `now.txt` = which of them a push renders; the cord's go into DIR/mist), a push to `art/...` renders them, `join.py DIR a.exr a` (b, c, d), then `assets.py DIR ../../res/gui` writes the pictures and `src/Keys.h`.
- GPL for `src/`, MPL for `dsp/`.

## Test
- `cmake -B build -G Ninja -DDD_TOOLS=ON -DSWTD_STANDARD=ON`, targets `dd_test` (`xvfb-run dd_test shots`), `StandardTest`, `paint_bench`.
- To listen: `python3 tools/keys.py scottish|german|split keys.txt`, `dd_test OUT.wav play 0|1 keys.txt`.

## Measured
- The plugin playing plain keys against the accepted examples: within 0.4 dB in every band. A held tone within 1 cent. Noise between the overtones 800 Hz to 4 kHz: a real chanter -49 / -44 dB, ours at LIFE 55 -49 / -47. Both pipes together 6 % of one core (Linux), silent 0.2 %. A picture takes 3.5 ms at 100 %.
