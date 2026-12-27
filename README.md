# DÖDEL

A bagpipe, twice: a bright Scottish one with three drones and a German medieval one, an octave lower, with a bass and a fifth.
VST3 for Windows, VST3 / AU / Standalone for the Mac, VST3 / LV2 / Standalone for Linux. No samples: the reeds and the bag are calculated while you play.

![the panel](docs/panel.png)

- **SCOTTISH / GERMAN**: the whole surface changes, each pipe keeps its own knobs, scale and root. **SPLIT**: both at once, one under each hand
- **JUICE**: how fat the step between two tones is. **GRACE**: the ornaments, played for you
- **DRONES**, **BEAT**, a stone on every drone to stop it, **HOLD**
- **MIST**: pull the tassels down and the piper walks away, over the water
- **SCALE** on the white or black keys, tuned pure or equal; **OCT**, **SAG**, **BAG**, **TAPE**, MPE, MTS-ESP

## Build
`cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release` (JUCE 8 comes from GitHub; `git submodule update --init` first).
Tests: `-DDD_TOOLS=ON`, target `dd_test`.

## Licence
`src/`: GPL-3.0-or-later (JUCE). Everything else: MPL-2.0 (LICENSE). The fonts: OFL (their texts lie beside them).
The overtones of the Scottish chanter were measured (`tools/table.py`) on public domain recordings of a Great Highland bagpipe by IowaSpaceWizard (freesound pack 29644, CC0). Only numbers are kept here, no sound.
