/* the offline manual of DOEDEL */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "A bagpipe, twice: the Scottish one everybody knows and a German medieval one that is really a bass. No samples, everything is calculated while you play.", "" },
    { 'H', "Your first tune in 10 seconds", "" },
    { 'R', "STEP 1 SCALE is on", "Middle C is the root. Every white key is one finger hole, so nothing you play is wrong. The B below middle C is the low seventh every pipe has. Switch SCALE off for all twelve tones." },
    { 'R', "STEP 2 Hold a key", "The tune speaks at once, the drones need a moment until the bag is full. Let go of everything and the bag gives up with a moan. BAG sets how long." },
    { 'R', "STEP 3 Play on without gaps", "A bagpipe cannot pause. Small gaps between your keys are closed for you." },
    { 'R', "STEP 4 Listen to GRACE", "Pipers put tiny notes between the tones. GRACE plays them for you. Repeat a tone and you always hear one, even at 0, otherwise nobody could tell. Above the middle it plays the figures pipers learn by name: the birl on the root, throws, grips, doublings." },
    { 'R', "STEP 5 Turn JUICE", "It makes the step between two tones fat: dark at first, from below, melting into the last one. The German starts with 0, it works there too." },
    { 'H', "How hard you play", "" },
    { 'P', "Velocity does nothing. A real bagpipe has no loud and soft either. Aftertouch presses the bag, the mod wheel is vibrato, CC 11 and a breath controller (CC 2) are the volume.", "" },
    { 'H', "Two pipes", "" },
    { 'R', "SCOTTISH GERMAN", "Each pipe keeps its own knobs, scale and root. Switch back and everything is where you left it." },
    { 'R', "SPLIT", "Both at once: the German below middle C, the Scot from middle C up. They share the scale and the root. SCOTTISH and GERMAN then say whose knobs you turn." },
    { 'R', "OCT", "The Scot goes down one or two octaves. The German is a bass already, so he has -1 and +1: up there a real medieval pipe sings. The drones go along as far as there is something to hear." },
    { 'H', "The drones", "" },
    { 'R', "The stones", "Click a drone and it stops, click again and it comes back. DRONES sets how loud they all are, BEAT how far apart they are tuned." },
    { 'R', "HOLD", "The drones go on without you. Switch it off, or stop your DAW, and they end." },
    { 'H', "Bag and tape", "" },
    { 'R', "BAG", "Small and firm: it starts and stops at once. Big and soft: it wails when you begin, sways, and when you let go of everything it sinks and moans until the last drone breaks off." },
    { 'R', "MIST", "Pull the tassels down (on the German the two wooden plugs) and the piper walks away, over the water: duller, softer, more of him comes back from the hills, and the wind carries him here and there while he plays. Double-click: he stands beside you again. It is part of a sound." },
    { 'R', "SAG", "The arm gives way at every new tone. It remembers your choice." },
    { 'R', "TAPE", "Recorded on tape: warmer, darker, loud moments bend softly. No hiss, no crackle." },
    { 'H', "The brooch", "" },
    { 'P', "Click its middle for the scale, a tone around it for the root. The drones follow.", "" },
    { 'R', "PURE EQUAL", "PURE is how pipes are tuned: every tone locks to the drones. Next to a piano that can sound a little off, then pick EQUAL in the same menu." },
    { 'H', "MPE keyboards", "" },
    { 'P', "Switch MPE on and set the keyboard's bend range to 48. The tune bends, the drones stand still.", "" },
    { 'H', "Another tuning", "" },
    { 'R', "TUNING (A4)", "440 Hz is the standard. Click ? and then Tuning for 432 Hz or any other concert pitch from 400 to 480 Hz. It's saved with your project. While M1CR0 or another MTS-ESP master runs, the master sets the tuning." },
    { 'P', "DOEDEL follows M1CR0 and every other MTS-ESP master.", "" },
    { 0, nullptr, nullptr },   /* the end: without it the manual reads on behind the list */
};
