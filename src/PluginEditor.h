/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (DOEDEL) */
/* A bagpipe from very near: on a tartan with silver and ivory, or on suede in turned plum wood. PIPE changes the whole surface. Below it thirteen knobs on leather, each the end of a drone
 * in a ring of amber stones. Everything is rendered (tools/design/scene.py), twice for each pipe: dark, and with everything alight. Light from inside shows what sounds and what is set:
 * the stones up to a knob's value, the holes that are open for the tone, the drones that hum, the tones on the brooch. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdGrip.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace dd_ui {
class Panel;
/* one light: cut out of the lit picture, laid over the dark one, as strong as it shines; one for each pipe */
struct Lamp { juce::Image light[2]; juce::Rectangle<float> box[2]; float v = 0, shown = 0; void draw(juce::Graphics &, float level, float mix) const; void touch(juce::Component &) const; bool towards(float to, float dt, float up, float down); };
class Control : public juce::Component      /* a knob, and the stones around it, alight as far as it is turned */
{
public:
    Control(Panel &p, int index, int param);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    struct Shape { float x, y, rx, ry, ax, ay, plate, ring, cap; int stones, side; };      /* the knob's place, the middles of the stones' ring and of the cap, their radii; panel units */
    static Shape shape(int index); const Shape is; const int param; float drawn[2] { -1, -1 };
private:
    void make(float value, int look);
    Panel &panel; const int index; float start = 0; bool open = false; swtd::Grip grip; juce::Image body[2]; double madeFor[2] {};
};
class Bead : public juce::Component         /* a switch: a stone, alight when it is on */
{
public:
    Bead(Panel &p, int index, int param, int width);
    void paint(juce::Graphics &) override; void step(float dt);
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    bool on() const;
    const int index, param; Lamp lamp;
private:
    Panel &panel;
};
class Word : public juce::Component         /* which pipe, OCT, SAG, TAPE: one of the words glows */
{
public:
    Word(Panel &p, int index, int param, int value);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void step(float dt);
    bool on() const; int says() const; const int index, param, value; Lamp lamp;      /* says: the value it stands for (OCT: the German has other octaves) */
private:
    Panel &panel;
};
/* MIST: the cord with its tassels. Pull it down and the piper goes away over the water. Every place of the cord is a picture (tools/design/scene.py, PULL), between two of them it glides */
class Cord : public juce::Component
{
public:
    explicit Cord(Panel &p);
    void paint(juce::Graphics &) override;      /* only the word; the cord itself hangs over the panel's edge: Panel::paint */
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    void step(float dt);
    void hang(juce::Graphics &, float mix);
    void forget() { for (auto &q : kept) q = {}; }
    static juce::Rectangle<int> area();
    static constexpr float THROW = 138; Lamp lamp; float pull = -1;      /* how far it hangs out right now */
private:
    const juce::Image &picture(int look, int at);
    struct Kept { int look = -1, at = 0; uint32_t used = 0; juce::Image im; } kept[8]; uint32_t clock = 0;
    Panel &panel; float start = 0; bool open = false; swtd::Grip grip;
};
/* the mist itself: it lies on the cloth, behind the pipes, and drifts while something sounds */
struct Fog {
    static constexpr int Y = 90, H = 350, CELLS = 300, ROWS = 70; Fog();
    void fit(const pics::Rgb (&dark)[2]);
    bool step(float dt, float to, bool blows);      /* true: it looks different now */
    void draw(juce::Graphics &, float mix);
    float amount = 0;
private:
    void lay(float mix); std::vector<float> noise[2]; float at[2] { 0, 40 }, wind = 0, waits = 0, laid = -1; bool moved = true; juce::Image sheet, front[2];
};
class Bagpipe : public juce::Component      /* the pipes and the brooch: what is clicked, what is lit */
{
public:
    explicit Bagpipe(Panel &p) : panel(p) {}
    void paint(juce::Graphics &) override;
    bool hitTest(int x, int y) override { return drone({ x, y }) >= 0 || onDisc({ x, y }) != NOWHERE; }
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void step(float dt);
    void fit();                              /* cuts out every light, at the screen's pixels */
    int drone(juce::Point<int>) const;       /* the drone whose stone or name lies there, -1: beside them */
    enum Place { NOWHERE, FACE, RING }; static Place onDisc(juce::Point<int>, int *root = nullptr);
    enum { TONES = 0, HOLES = 12, DRONE = 19, LAMPS = 22 };
    float lampAt(int i) const { return lamp[i].v; }
    static float open(int semitone, int hole, const int *scale);      /* how far a finger hole is open for this tone, 0 to 1; hole 0 is the one next to the bag */
private:
    void menu(); void light(int i, float to, float dt, float up, float down);
    Panel &panel; Lamp lamp[LAMPS]; int hover = -1, seenDisc = -1;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Cup : public swtd::KofiButton { public: void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960;
    explicit Panel(DoedelProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale);
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    int shownNow() const { return shown; }
    void choose(int param, int v);
    void tick(float dt);
    juce::Font font(float h, float kern = 0) const { return juce::Font(juce::FontOptions(face)).withPointHeight(h).withExtraKerningFactor(kern); }
    void hotText(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float level, float most = 1e6f) const;      /* writing that glows */
    void write(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float most = 1e6f) const;      /* centred on its capitals */
    DoedelProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Bead> beads; juce::OwnedArray<Word> words;
    Bagpipe pipe; Cord cord; Fog fog;
    float mix = -1;                                                     /* 0: the Scot, 1: the German */
    int look() const { return mix > .5f ? 1 : 0; }
    juce::Colour foil() const;                                          /* what is stamped into the leather: silver or gold */
    void tone(juce::Graphics &, const juce::String &name, juce::Point<float> middle, float height, float kern = 0) const;      /* a tone's name, with a proper flat sign */
    float quiet = 0;                                                    /* seconds since the host last asked for sound */
    Cup kofi; Help help { "doedel" };
    juce::Image back[2]; pics::Rgb dark[2], lit[2]; double px = 0; juce::Typeface::Ptr face;
private:
    void timerCallback() override;
    void menu(); void done(bool keep);
    struct Glow { juce::String key; juce::Image im; uint32_t used = 0; }; mutable Glow glows[14]; mutable uint32_t glowClock = 0;
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0; int beatSeen = -1;
};
}
class DoedelEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DoedelEditor(DoedelProcessor &);
    ~DoedelEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff05090a)); }
    void resized() override;
    void sharp() { stopTimer(); nearBefore = 0; timerCallback(); }
    dd_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card; double nearBefore = 0;
    double wanted() const;
    DoedelProcessor &proc; bool ready = false;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DoedelEditor)
};
