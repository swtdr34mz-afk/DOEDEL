/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (DOEDEL) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "pipes.h"
#include "scales.h"
#include "tape.h"
#include "mist.h"
#include "SwtdMidiLearn.h"
#include "SwtdTuning.h"

namespace ddp {
enum Param { INST, DRONES, REED, WOOD, WARM, JUICE, GRACE, LIFE, BEAT, VIB, BAG, ROOM, SIZE, OCT, D1, D2, D3, TAPE, MIST, VOL, HOLD, SPLIT, SAG, MPE, SCALE, BLACK, KIND, ROOT, TUNE, NPARAM };
enum { SCOTTISH = dp::SCOTTISH, GERMAN = dp::GERMAN, NPIPES }; enum { PURE, EQUAL };
inline bool isSwitch(int p) { return (p >= D1 && p <= D3) || p == HOLD || p == SPLIT || p == MPE || p == SCALE || p == BLACK; }
inline bool isChoice(int p) { return p == INST || p == TAPE || p == OCT || (p >= D1 && p <= D3) || p >= HOLD; }
inline const char *pipeName(int i) { return i == GERMAN ? "GERMAN" : "SCOTTISH"; }
/* flats, as pipers write them; b is shown as a flat sign on the panel */
inline const char *noteName(int pc) { static const char *const N[12] = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" }; return N[((pc % 12) + 12) % 12]; }
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p < VOL; }            /* HOLD, SPLIT, SAG, the scale and its root belong to the piece and the way one plays, not to the sound */
inline bool ofThePipe(int p) { return p > INST && p < TAPE; }   /* each pipe keeps these for itself: the other one comes back as it was left */
struct Def { const char *id, *name; float lo, hi, def, german; const char *unit; };
/* the start values: both pipes exactly as in their approved examples (26.12.2026) */
inline const Def DEF[NPARAM] = {
    { "inst", "PIPE", 0, NPIPES - 1, SCOTTISH, GERMAN, "" }, { "drones", "DRONES", 0, 1, .60f, .60f, "" }, { "reed", "REED", 0, 1, .46f, .50f, "" }, { "wood", "WOOD", 0, 1, .70f, .55f, "" }, { "warm", "WARM", 0, 1, .80f, .35f, "" },
    { "juice", "JUICE", 0, 1, .95f, 0, "" }, { "grace", "GRACE", 0, 1, .60f, .60f, "" }, { "life", "LIFE", 0, 1, .55f, .65f, "" }, { "beat", "BEAT", 0, 1, .40f, .50f, "" }, { "vib", "VIBRATO", 0, 1, .55f, 0, "" }, { "bag", "BAG", 0, 1, .50f, .50f, "" },
    { "room", "ROOM", 0, 1, .40f, .36f, "" }, { "size", "SIZE", 0, 1, .52f, .46f, "" }, { "oct", "OCT", 0, 3, 0, 0, "" }, { "d1", "BASS DRONE", 0, 1, 1, 1, "" }, { "d2", "DRONE 2", 0, 1, 1, 1, "" }, { "d3", "DRONE 3", 0, 1, 1, 1, "" },
    { "tape", "TAPE", 0, 3, 0, 0, "" }, { "mist", "MIST", 0, 1, 0, 0, "" }, { "vol", "VOLUME", -30, 12, 0, 0, "dB" }, { "hold", "HOLD", 0, 1, 0, 0, "" }, { "split", "SPLIT", 0, 1, 0, 0, "" }, { "sag", "SAG", 0, 3, 0, 0, "" }, { "mpe", "MPE", 0, 1, 1, 1, "" }, { "scale", "SCALE", 0, 1, 1, 1, "" }, { "black", "BLACK KEYS", 0, 1, 0, 0, "" },
    { "kind", "SCALE KIND", 0, scales::NSCALES - 1, 0, 3, "" }, { "root", "ROOT", 0, 11, 10, 9, "" }, { "tune", "TUNING", 0, 1, PURE, PURE, "" } };
/* the key of a pipe's root: the Scot around the B flat above middle C, the German an octave lower around A */
inline int rootKey(int pipe, int root) { const int at = pipe == GERMAN ? 57 : 70; const int d = (((root - at) % 12) + 18) % 12 - 6; return at + d; }
constexpr int SPLITKEY = 60;      /* SPLIT: middle C and above is the Scot, below it the German */
/* OCT: octaves down. The German is a bass already: he has no -2 (his tune would lie on his own drones, 48 Hz), but +1, the pitch of a real medieval pipe; the Scot has no +1 */
inline int octaveOf(int pipe, int v) { static const int O[4] = { 0, 1, 2, -1 }; const int o = O[juce::jlimit(0, 3, v)]; return pipe == GERMAN ? juce::jmin(1, o) : juce::jmax(0, o); }
inline int octaveWord(int pipe, int i) { static const int V[2][3] = { { 0, 1, 2 }, { 3, 0, 1 } }; return V[pipe == GERMAN][i]; }      /* the three words on the panel, from the left */
struct Set { int p; float v; };
struct Preset { const char *name; int pipe; std::vector<Set> set; };      /* what is not named is the pipe's own start value */
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", SCOTTISH, {} },
        /* the bass pipe exactly as in its approved example */
        { "DARK AGES", GERMAN, {} },
        /* alone on a hill: a soft reed, fat slow leaps, deep vibrato, much air around it */
        { "HIGH MOOR", SCOTTISH, { { DRONES, .52f }, { REED, .34f }, { WOOD, .82f }, { WARM, .88f }, { JUICE, 1.f }, { GRACE, .46f }, { LIFE, .68f }, { BEAT, .30f }, { VIB, .74f }, { BAG, .64f }, { ROOM, .54f }, { SIZE, .62f }, { TAPE, 2 } } },
        /* in the corner of the pub: near and dry, a hard reed, quick fingers, drones that quarrel */
        { "LAST ROUND", SCOTTISH, { { DRONES, .68f }, { REED, .62f }, { WOOD, .60f }, { WARM, .62f }, { JUICE, .55f }, { GRACE, .90f }, { LIFE, .82f }, { BEAT, .86f }, { VIB, .34f }, { BAG, .42f }, { ROOM, .22f }, { SIZE, .26f }, { TAPE, 1 } } } };
    return p;
}
}
class DoedelProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    DoedelProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DOEDEL"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int)ddp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? ddp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    int whole(int p) const { return juce::roundToInt(value(p)); }
    /* the other pipe, with its own knobs: they come back as they were left (message thread) */
    void take(int pipe);
    void settle();                              /* PIPE was moved from outside (automation, MIDI): the knobs follow (message thread) */
    void sound(const float *v);                  /* a whole sound: everything that is `ofTheSound` */
    float kept(int pipe, int p) const { return other[pipe][p].load(); }
    /* for the picture */
    uint32_t sounding() const { return tones.load(); }               /* the tones that sound right now, one bit each, C = 0 */
    int fingered(int pipe) const { return fingers[pipe].load(); }     /* semitones above the root, SILENT: nobody plays it */
    float drone(int pipe, int i) const { return droneShown[pipe][i].load(); }
    float pressing() const { return swayShown.load(); }               /* how far beside its place the pressure is, about -1..1 */
    int beat() const { return blocks.load(); }                         /* counts the blocks: a host that stops asking for sound leaves everything else as it was */
    bool droning() const { return anyDrone.load(); }
    static constexpr int SILENT = -999;
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    double uiScale = 0.0;
    std::atomic<int> program { 0 };             /* the sound's name goes with its pipe */
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void play(int note, int ch); void stop(int note);
    static bool ofTheKey(int p) { return p == ddp::KIND || p == ddp::ROOT; }      /* each pipe is built in its own key; side by side they share one */
    /* what a knob of this pipe says: the knobs on the panel belong to `knobs`, the other pipe's values lie in `other`. While they change hands (-1) both are read there */
    float of(int pipe, int p) const { return pipe == knobs.load() || !(ddp::ofThePipe(p) || (ofTheKey(p) && !splitNow)) ? value(p) : other[pipe][p].load(); }
    int keyOf(int pipe, int p) const { return juce::roundToInt(of(pipe, p)); }
    void swap(int from, int to);
    int engine(int note) const { return splitNow ? (note < ddp::SPLITKEY ? ddp::GERMAN : ddp::SCOTTISH) : instNow; }
    void silence(); void choose(); void controls(bool atOnce = false); void phrase(int samples); void render(float *, float *, int);
public:
    dp::Pipes pipe[ddp::NPIPES]; dp::Tape tape; dp::Mist mist; pk::Brake brake; swtd::Tuning tuning; scales::Tone tone[128] {}; bool retune = false;
private:
    struct Down { int note = 0, ch = 1; };
    struct Hand { Down held[32]; int n = 0, solo = -1, ch = 1, left = 0; void press(Down); void lift(int note); } hand[ddp::NPIPES];      /* the keys that are down, the last one sounds; how long the last tone still rings on */
    bool splitNow = false, pedal = false, waits[128] {}, isDown[128] {}; int instNow = 0;
    float cc2 = 1, cc11 = 1, wheel = 0, bendAll = 0, pressAll = 0, bend[17] {}, press[17] {}, vol = 1, exprNow = 1; bool halted = false, rolls = false; int untilControls = 0;
    juce::RangedAudioParameter *params[ddp::NPARAM] {}; std::atomic<float> *raw[ddp::NPARAM] {}; std::atomic<float> other[ddp::NPIPES][ddp::NPARAM] {}; std::atomic<int> knobs { ddp::SCOTTISH };
    std::atomic<uint32_t> tones { 0 }; std::atomic<int> fingers[ddp::NPIPES] {}, blocks { 0 }; std::atomic<float> droneShown[ddp::NPIPES][3] {}, swayShown { 0 }; std::atomic<bool> anyDrone { false };
    juce::CriticalSection nameLock; juce::String user, otherUser; int otherProgram = 1; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DoedelProcessor)
};
