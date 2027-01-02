/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (DOEDEL) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "WindowSize.h"
using namespace ddp;

static float tapeOf(float v) { const float a[] = { 0, .22f, .42f, .80f }; return a[juce::jlimit(0, 3, juce::roundToInt(v))]; }
juce::String ddp::shownAs(int p, float v)
{
    if (p == INST) return pipeName(juce::roundToInt(v));
    if (p == SAG) { const char *n[] = { "OFF", "LIGHT", "MEDIUM", "HEAVY" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    if (p == TAPE) { const char *n[] = { "OFF", "LIGHT", "WARM", "DARK" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    if (p == OCT) { const char *n[] = { "0", "-1", "-2", "+1" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    if (p == TUNE) return v > .5f ? "EQUAL" : "PURE";
    if (isSwitch(p)) return v > .5f ? "ON" : "OFF";
    if (p == KIND) return scales::SCALES[juce::jlimit(0, scales::NSCALES - 1, juce::roundToInt(v))].name;
    if (p == ROOT) return noteName(juce::roundToInt(v));
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    return juce::String(juce::roundToInt(v * 100));
}
juce::AudioProcessorValueTreeState::ParameterLayout DoedelProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (isChoice(p)) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL ? 1.f : .01f); })));
    }
    return l;
}
DoedelProcessor::DoedelProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "DOEDEL", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); other[SCOTTISH][p] = DEF[p].def; other[GERMAN][p] = DEF[p].german; }
    for (auto &f : fingers) f = SILENT;
    if (const int k = juce::jlimit(0, 3, winsize::kept("sag", 0)); k != 0) params[SAG]->setValueNotifyingHost((float)k / 3.f);      /* it belongs to the way one plays: a new window starts with the one last chosen */
}
bool DoedelProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void DoedelProcessor::prepareToPlay(double sr, int block)
{
    for (int k = 0; k < NPIPES; k++) { auto &q = pipe[k]; q = dp::Pipes(); q.s.kind = k; q.s.sloppy = k == GERMAN ? .5f : .4f; q.bag.quick = .028f; }
    instNow = whole(INST); splitNow = value(SPLIT) > .5f; for (auto &h : hand) h = {}; for (auto &t : tone) t = { false, 0 }; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false);
    pedal = halted = rolls = false; cc2 = cc11 = exprNow = 1; wheel = bendAll = pressAll = 0; std::fill(std::begin(bend), std::end(bend), 0.f); std::fill(std::begin(press), std::end(press), 0.f);
    brake.prepare((float)sr, .80f); untilControls = 0; vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f); retune = true; controls(true); for (auto &q : pipe) q.prepare((float)sr);
    mist.prepare((float)sr); mist.set(value(MIST)); tape.prepare((float)sr); tape.set(tapeOf(value(TAPE))); tape.amt = tape.to; tape.tune();
    L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples(brake.look() + dp::Tape::LAG);
}
/* every 64 samples: the knobs glide. The colours are only worked out again while something moves */
void DoedelProcessor::controls(bool atOnce)
{
    exprNow += (juce::jlimit(0.f, 1.f, cc2 * cc11) - exprNow) * (atOnce ? 1.f : .2f); tape.set(tapeOf(value(TAPE))); mist.set(value(MIST));
    const float sag = value(SAG) / 3.f;
    for (int k = 0; k < NPIPES; k++) {
        auto &q = pipe[k]; auto &s = q.s; bool moved = retune; const bool now = atOnce || q.asleep(); auto g = [&](float &a, float b) { if (a == b) return; moved = true; a = now || std::abs(b - a) < 2e-4f ? b : a + (b - a) * .16f; }; auto h = [&](auto &a, auto b) { if (a != b) { a = b; moved = true; } };
        const float bag = of(k, BAG); g(s.drones, of(k, DRONES)); g(s.reed, of(k, REED)); g(s.wood, of(k, WOOD)); g(s.warm, of(k, WARM)); g(s.life, of(k, LIFE)); g(s.beat, 2 * of(k, BEAT)); g(s.size, of(k, SIZE)); h(s.root, rootKey(k, keyOf(k, ROOT))); h(s.oct, octaveOf(k, juce::roundToInt(of(k, OCT)))); h(s.pureOn, value(TUNE) < .5f); h(s.semis, tuning.connected() ? tuning.semis : (const float *)nullptr); h(s.shift, tuning.connected() ? 0.f : tuning.semis[69]);
        s.room += (of(k, ROOM) - s.room) * (now ? 1.f : .16f); s.juice = of(k, JUICE); s.grace = of(k, GRACE); s.vib = of(k, VIB) * (.95f / .55f); s.soft = bag; s.rough = k == SCOTTISH ? s.life : 0.f; s.bag = 2 * bag; s.up = .24f * std::exp2(2.4f * (bag - .5f)) * (1 + .8f * sag); q.bag.quick = .028f * (1 + 2.f * sag); q.sag = sag;
        for (int i = 0; i < 3; i++) s.on[i] = of(k, D1 + i) > .5f;
        q.mask = scales::mask(juce::jlimit(0, scales::NSCALES - 1, keyOf(k, KIND))); s.volume = .32f;
        const int c = hand[k].ch; const bool own = value(MPE) > .5f && c > 1; q.ch.bend = bendAll + (own ? bend[c] : 0.f); q.ch.push += (juce::jmax(pressAll, own ? press[c] : 0.f) - q.ch.push) * .16f; q.ch.wheel += (wheel - q.ch.wheel) * .16f;
        if (moved && !atOnce) { q.setup(); q.repaint(); } }
    retune = false;
}
/* the other pipe, or both at once: before the block's notes, so that the first one already belongs to it */
void DoedelProcessor::choose()
{
    const bool s = value(SPLIT) > .5f; const int in = whole(INST); if (s != splitNow) { silence(); splitNow = s; instNow = in; } else if (in != instNow) { if (!splitNow) silence(); instNow = in; }      /* (with SPLIT the names only say whose knobs these are) */
}
void DoedelProcessor::silence() { for (auto &q : pipe) q.bagOff(); for (auto &h : hand) h = {}; for (auto &t : tone) t.on = false; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); }
/* The end of a phrase. A piper cannot lift all his fingers and have silence: the last tone rings on for a moment, so small gaps between the keys are none; then the chanter
 * sinks and breaks off, then the drones (BAG: how long that takes). HOLD: the drones go on until HOLD is off or the DAW stops (`halted`: not every DAW sends "all notes off" then). */
void DoedelProcessor::phrase(int samples)
{
    const float sr = (float)getSampleRate(); const bool holds = value(HOLD) > .5f && !halted;
    for (int k = 0; k < NPIPES; k++) { auto &h = hand[k]; auto &q = pipe[k]; if (h.n > 0) { h.left = (int)(.30f * sr); continue; } if (h.left > 0) h.left -= samples; if (q.ch.gate && !q.ch.moans && h.left < (int)(.22f * sr)) { if (holds) q.chanterOff(); else q.moan(); } if (h.left <= 0 && !holds && q.bag.want > 0) q.bagOff(false); }
}
/* one line for each pipe: the last key wins, letting it go returns to the one still held */
void DoedelProcessor::Hand::press(Down d) { lift(d.note); if (n == 32) { for (int i = 1; i < 32; i++) held[i - 1] = held[i]; n--; } held[n++] = d; solo = d.note; ch = d.ch; }
void DoedelProcessor::Hand::lift(int note) { int k = 0; for (int i = 0; i < n; i++) if (held[i].note != note) held[k++] = held[i]; n = k; }
void DoedelProcessor::play(int n, int ch)
{
    if (tuning.skips(n)) { stop(n); return; }
    halted = false; const int k = engine(n); const bool on = value(SCALE) > .5f;
    const auto t = scales::map(n, !on ? scales::OFF : value(BLACK) > .5f ? scales::BLACK : scales::WHITE, juce::jlimit(0, scales::NSCALES - 1, keyOf(k, KIND)), rootKey(k, keyOf(k, ROOT)), splitNow && k == GERMAN ? SPLITKEY - 12 : SPLITKEY); if (!t.on) { stop(n); return; }      /* (the pedal may still hold this key from before it fell silent) */
    tone[n] = t;
    hand[k].press({ n, ch }); hand[k].left = (int)(.30f * (float)getSampleRate()); pipe[k].play(t.st);
}
void DoedelProcessor::stop(int n)
{
    if (!tone[n].on) return;
    tone[n].on = false; const int k = engine(n); auto &h = hand[k]; h.lift(n); if (n != h.solo) return;
    if (h.n > 0) { const auto b = h.held[h.n - 1]; h.solo = b.note; h.ch = b.ch; if (tone[b.note].st != tone[n].st) pipe[k].play(tone[b.note].st); return; }
    h.solo = -1;
}
void DoedelProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); isDown[n] = true; waits[n] = false; if (own) press[ch] = 0; play(n, ch); }
    else if (m.isNoteOff()) { const int n = m.getNoteNumber(); isDown[n] = false; if (pedal) waits[n] = true; else stop(n); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) bend[ch] = 48 * x; else bendAll = 2 * x; untilControls = 0; }      /* the melody bends, the drones stand */
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) press[ch] = x; else pressAll = x; }
    else if (m.isAftertouch()) pressAll = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = .05f + 1.05f * x; break; case 11: cc11 = x; break;
        case 121:   /* all controllers back: the pedal is up */
        case 64: pedal = m.getControllerNumber() == 64 && x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (waits[n]) { waits[n] = false; if (!isDown[n]) stop(n); } break; default: break; } }
}
void DoedelProcessor::render(float *l, float *r, int n)
{
    while (n > 0) {
        if (untilControls <= 0) { controls(); untilControls = 64; }
        const int c = juce::jmin(n, untilControls); phrase(c); const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f); bool plays[NPIPES]; for (int k = 0; k < NPIPES; k++) plays[k] = !pipe[k].asleep() || pipe[k].bag.want > 0;
        for (int i = 0; i < c; i++) {
            float x = 0, y = 0; for (int k = 0; k < NPIPES; k++) if (plays[k]) { float a, b; pipe[k].mix(a, b); x += a * pipe[k].s.volume; y += b * pipe[k].s.volume; }
            vol += (to - vol) * .002f; const float v = vol * exprNow; mist.run(x, y); tape.run(x, y); x *= v; y *= v;
            /* two pipes and their room together may be loud: dsp/room.h, Brake. The bend at the top is only the last net */
            brake.run(x, y);
            auto safe = [](float q) { return q > .9f ? .9f + .07f * std::tanh((q - .9f) / .07f) : q < -.9f ? -.9f + .07f * std::tanh((q + .9f) / .07f) : q; };
            l[i] = safe(x); r[i] = safe(y); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; brake.clear(); mist.clear(); tape.prepare((float)getSampleRate()); } }
        l += c; r += c; n -= c; untilControls -= c; }
}
void DoedelProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (L.empty()) return; ++blocks;
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    if (auto *h = getPlayHead()) if (const auto at = h->getPosition()) { if (rolls && !at->getIsPlaying()) halted = true; rolls = at->getIsPlaying(); }
    if (tuning.update()) retune = true;
    choose(); int pos = 0;
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; /* (SysEx: nothing here, and copying it would need memory) */ const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1)) handle(m); }
    if (pos < n) out(pos, n);
    for (int c = 2; c < buf.getNumChannels(); c++) buf.clear(c, 0, n);
    /* what the picture shows */
    uint32_t t = 0; bool any = false; float sway = 0;
    for (int k = 0; k < NPIPES; k++) { auto &q = pipe[k]; const bool on = q.ch.gate && q.ch.key > -900; if (on) t |= 1u << ((((q.s.root + q.ch.key) % 12) + 12) % 12); fingers[k] = on ? q.ch.key : SILENT; for (int i = 0; i < 3; i++) { const float a = q.drone[i].n > 0 ? q.drone[i].amp : 0.f; droneShown[k][i] = a; any = any || a > .05f; } if (q.bag.p > .3f) sway = q.bag.lean; }
    tones = t; swayShown = sway; anyDrone = any;
}
/* The knobs on the panel go to the other pipe. In this order the audio thread never sees half of it: the old pipe's values are put away first, then nobody reads the knobs, then they move */
void DoedelProcessor::swap(int from, int to)
{
    const bool both = value(SPLIT) > .5f; auto mine = [both](int p) { return ofThePipe(p) || (!both && ofTheKey(p)); };
    for (int p = 0; p < NPARAM; p++) if (mine(p)) other[from][p] = value(p);
    if (both) for (int p : { KIND, ROOT }) other[to][p] = value(p);
    knobs = -1; if (whole(INST) != to) params[INST]->setValueNotifyingHost(params[INST]->convertTo0to1((float)to));
    for (int p = 0; p < NPARAM; p++) if (mine(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(other[to][p].load()));
    knobs = to; const juce::ScopedLock l(nameLock); std::swap(user, otherUser); otherProgram = program.exchange(otherProgram);
}
void DoedelProcessor::take(int to) { settle(); if (to != knobs.load() && to >= 0 && to < NPIPES) swap(knobs.load(), to); }
void DoedelProcessor::settle() { const int from = knobs.load(), to = whole(INST); if (from >= 0 && from != to) swap(from, to); }
void DoedelProcessor::sound(const float *v)
{
    take(juce::roundToInt(v[INST])); for (int p = 0; p < NPARAM; p++) if (p != INST && ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void DoedelProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    const auto &q = presets()[(size_t)i]; float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = q.pipe == GERMAN ? DEF[p].german : DEF[p].def; v[INST] = (float)q.pipe; for (auto &s : q.set) v[s.p] = s.v;
    sound(v); program = i; setUserName({}); if (i == 0) params[SCALE]->setValueNotifyingHost(1);
}
void DoedelProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); st.setProperty("knobs", juce::jmax(0, knobs.load()), nullptr); midiLearn.save(st, *this); tuning.save(st);
    for (auto c = st.getChildWithName("OTHER"); c.isValid(); c = st.getChildWithName("OTHER")) st.removeChild(c, nullptr);
    juce::ValueTree o("OTHER"); const int k = knobs.load() == GERMAN ? SCOTTISH : GERMAN; for (int p = 0; p < NPARAM; p++) if (ofThePipe(p) || ofTheKey(p)) o.setProperty(DEF[p].id, other[k][p].load(), nullptr); const juce::ScopedLock l(nameLock); o.setProperty("program", otherProgram, nullptr); o.setProperty("user", otherUser, nullptr); st.appendChild(o, nullptr);      /* the pipe that is not on the panel */
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void DoedelProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this); tuning.load(t);
        const auto o = t.getChildWithName("OTHER"); if (o.isValid()) t.removeChild(o, nullptr);
        const int now = juce::jlimit(0, NPIPES - 1, (int)t.getProperty("knobs", 0)), k = 1 - now; knobs = -1; for (int p = 0; p < NPARAM; p++) if (ofThePipe(p) || ofTheKey(p)) { const float def = k == GERMAN ? DEF[p].german : DEF[p].def; float v = o.isValid() ? (float)o.getProperty(DEF[p].id, def) : def; if (!std::isfinite(v)) v = def; other[k][p] = juce::jlimit(DEF[p].lo, DEF[p].hi, v); }
        apvts.replaceState(t); for (int p = 0; p < NPARAM; p++) if (ofThePipe(p) || ofTheKey(p)) other[now][p] = value(p);
        knobs = now; const juce::ScopedLock l(nameLock); otherProgram = juce::jlimit(0, getNumPrograms() - 1, (int)o.getProperty("program", k == GERMAN ? 1 : 0)); otherUser = o.getProperty("user", "").toString(); }
}
juce::AudioProcessorEditor *DoedelProcessor::createEditor() { return new DoedelEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new DoedelProcessor(); }
