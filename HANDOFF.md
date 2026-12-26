# HANDOFF - DÖDEL (two bagpipes in one: SCOTTISH and GERMAN; in the DAW and in files: DOEDEL)

## State (26.12.2026)
- The plugin is built around the accepted sound and the accepted panel (draft 1). First pull request with the labels `test` and `hold`. Test version 1 was liked; "too low" at GERMAN OCT -2 -> he has +1, 0, -1 now. Test version 2: the bag wails and dies (BAG), real figures in the upper half of GRACE, the reed rattles (LIFE, Scot only).
- Next: his word on the test version. Then take off both labels (all systems build, it merges, 1.0 comes out by itself), before that: the website's card, the manual, the Discord text (the skill for the workflow says where).

## Decisions
- One plugin with both pipes. SCOTTISH = the normal, higher one. GERMAN = a baritone / bass, an octave below the real one. Both sounds are accepted and must stay: `GER` in `tools/demo2.py`, `NEW` in `tools/demo3.py` = the start values in `src/PluginProcessor.h` (`DEF`).
- Scottish: root B flat (70), three drones (root -24, -12, -12). German: root A (57), two drones a fifth apart (root -24, -17). Pure intervals with 7/8 and 7/4; EQUAL is a choice.
- The owner's photos and recordings were yardsticks only, never put them here. Not shrill: 2.5 to 4 kHz is held down on purpose (WARM).
- Each pipe keeps its own knobs, scale, root and sound name (`take`, `swap`; `settle` when the host moves PIPE). With SPLIT both share scale and root, and the names only say whose knobs are on the panel.

## Code
- `dsp/pipes.h`: `Bag` one pressure for all reeds (`pc` = the chanter's own, quick, so a key speaks at once), `Reed` a drone, `Chanter` the melody pipe, `Bank` the overtones in blocks of 16, `Pipes::play` with GRACE (ornaments from how long the last tone stood and where the line goes). JUICE draws from its own dice, so 0 is bare fingers. Early reflections above .4 on the chanter make single tones 5 dB louder.
- `soft` (= BAG) and `rough` (= LIFE, 0 for the German) are 0 in the demos, so those still give the accepted examples. `yowl` = the start from below, `moan` = the tune's end, `wail` = the drones'. HOLD ends the tune cleanly.
- `src/PluginProcessor`: the knobs glide every 64 samples, colours are only worked out again while something moves; `phrase` = the last tone rings on for 80 ms, the drones wait 300 ms.
- `src/PluginEditor`: four pictures (dark and lit, for each pipe), every light is cut out of the lit one; `mix` 0 to 1 = the Scot becomes the German. Knobs: caps stand in their light, only grain and pointer turn, 19 or 31 stones.
- Pictures: `tools/design/jobs.txt` (48 shares), a push to `art/...` renders them, `join.py DIR a.exr a` (b, c, d), then `assets.py DIR ../../res/gui` writes the pictures and `src/Keys.h`.
- GPL for `src/`, MPL for `dsp/`.

## Test
- `cmake -B build -G Ninja -DDD_TOOLS=ON -DSWTD_STANDARD=ON`, targets `dd_test` (`xvfb-run dd_test shots`), `StandardTest`, `paint_bench`.
- To listen: `python3 tools/keys.py scottish|german|split keys.txt`, `dd_test OUT.wav play 0|1 keys.txt`.

## Measured
- The plugin playing plain keys against the accepted examples: within 0.4 dB in every band. A held tone within 1 cent. Noise between the overtones 800 Hz to 4 kHz: a real chanter -49 / -44 dB, ours at LIFE 55 -49 / -47. Both pipes together 6 % of one core (Linux), silent 0.2 %. A picture takes 3.5 ms at 100 %.
