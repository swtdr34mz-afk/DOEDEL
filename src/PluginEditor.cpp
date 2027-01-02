/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (DOEDEL) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Keys.h"
using namespace dd_ui; using namespace ddp; using juce::Colour;

/* the layout is that of tools/design/scene.py and assets.py */
namespace {
const Colour AMBER(0xffff8f1c), HOT(0xfffcd98a), NIGHT(0xff080605);      /* one light for everything that shines: amber. What is written is silver on the Scot, gold on the German */
constexpr int rowK[13] = { REED, WOOD, WARM, JUICE, GRACE, LIFE, BEAT, VIB, BAG, ROOM, SIZE, VOL, DRONES };
const juce::Rectangle<int> DISPLAY(1160, 36, 296, 42), PREV(1160, 36, 48, 42), NEXT(1364, 36, 38, 42), SAVE(1400, 36, 56, 42), NAME(1208, 36, 164, 42);
constexpr float RFACE = 60, RDISC = 122;
const juce::Rectangle<float> DISC = juce::Rectangle<float>(250, 250).withCentre({ DISC_X, DISC_Y });
inline float sm(float a, float b, float x) { x = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return x * x * (3 - 2 * x); }
/* a picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, juce::Point<float> at, float size, float opacity)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); g.setOpacity(opacity);
    if (std::abs((float)im.getWidth() - size * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(at));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(size / (float)im.getWidth()).translated(at));
}
inline void tap(const pics::Rgb &im, float x, float y, float *o) { x = juce::jlimit(0.0f, (float)im.w - 1.01f, x); y = juce::jlimit(0.0f, (float)im.h - 1.01f, y); const int i = (int)x, j = (int)y; const float p = x - (float)i, q = y - (float)j; const uint8_t *a = &im.p[(size_t)((j * im.w + i) * 3)], *c = a + im.w * 3; for (int z = 0; z < 3; z++) o[z] = ((float)a[z] * (1 - p) + (float)a[z + 3] * p) * (1 - q) + ((float)c[z] * (1 - p) + (float)c[z + 3] * p) * q; }
/* cuts one light out: `weight` says where it is its own (panel units) */
template <class F> juce::Image cut(const pics::Rgb &a, const pics::Rgb &b, float s, juce::Rectangle<float> r, juce::Rectangle<float> &box, F weight)
{
    const auto q = r.transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, 0, a.w, a.h }); auto im = pics::blank(juce::jmax(1, q.getWidth()), juce::jmax(1, q.getHeight())); box = q.toFloat() / s; const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < q.getHeight(); y++) for (int x = 0; x < q.getWidth(); x++) {
        const size_t i = (size_t)(((y + q.getY()) * a.w + x + q.getX()) * 3); const uint8_t *A = &a.p[i], *B = &b.p[i]; const int most = juce::jmax(B[0] - A[0], B[1] - A[1], B[2] - A[2]); if (most < 3) continue;
        const float on = sm(2, 22, (float)most) * weight(((float)(x + q.getX()) + .5f) / s, ((float)(y + q.getY()) + .5f) / s); const int A8 = juce::jlimit(0, 255, juce::roundToInt(255 * on)); if (A8 < 1) continue;
        ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)A8, (uint8_t)juce::jmin(A8, (int)((float)B[0] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[1] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[2] * on))); }
    return im;
}
/* smooth noise for the grain of the caps */
inline float hash(int x, int y) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float)((h ^ (h >> 16)) & 0xffff) / 32767.5f - 1; }
inline float noise(float, float); inline float hashed(float x, float y) { return noise(x + 200, y + 200); }
inline float noise(float x, float y) { const float fx = std::floor(x), fy = std::floor(y), p = x - fx, q = y - fy, u = p * p * (3 - 2 * p), v = q * q * (3 - 2 * q); const int i = (int)fx, j = (int)fy; return (hash(i, j) * (1 - u) + hash(i + 1, j) * u) * (1 - v) + (hash(i, j + 1) * (1 - u) + hash(i + 1, j + 1) * u) * v; }
/* the light around a word: round at its ends and thinning out, never a box */
float shine(float x, float y, float hw, float hh, float soft) { const float d = std::hypot(juce::jmax(0.0f, std::abs(x) - hw), juce::jmax(0.0f, std::abs(y) - hh)), q = 1 - sm(1.5f, soft, d); return q * std::sqrt(q); }
}
void Lamp::draw(juce::Graphics &g, float l, float mix) const { for (int w = 0; w < 2; w++) if (const float q = l * (w ? mix : 1 - mix); q >= .004f && light[w].isValid()) exact(g, light[w], box[w].getPosition(), box[w].getWidth(), juce::jmin(1.0f, q)); }
void Lamp::touch(juce::Component &c) const { for (auto &b : box) c.repaint(b.getSmallestIntegerContainer().expanded(1)); }
bool Lamp::towards(float to, float dt, float up, float down)
{
    v += (to - v) * juce::jmin(1.0f, dt * (to > v ? up : down)); if (std::abs(v - to) < 0.004f) v = to;
    if (std::abs(v - shown) > 0.008f || (v == to && shown != to)) { shown = v; return true; } return false;
}

/* ---- the knobs */
Control::Shape Control::shape(int i)
{
    if (i == 12) return { BIG_X, BIG_Y, RING_X[12], RING_Y[12], AXIS_X[12], AXIS_Y[12], 153, 124.0f, 71.2f, 31, 344 };
    return { KNOB_X[i % 6], KNOB_Y[i / 6], RING_X[i], RING_Y[i], AXIS_X[i], AXIS_Y[i], 73, 52.2f, 33.9f, 19, 158 };
}
Control::Control(Panel &p, int i, int pr) : is(shape(i)), param(pr), panel(p), index(i) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ (float)is.side * .5f, (float)is.side * .5f }) < is.plate - 2; }
/* The plate and the cap stand still in their light, as rendered. What turns with the cap is what belongs to it: the grain of wood or ivory, the wear, the pointer. The stones burn up to the value. */
void Control::make(float v, int look)
{
    drawn[look] = v; madeFor[look] = panel.px; const auto &S = panel.dark[look], &B = panel.lit[look]; const int n = juce::roundToInt(is.side * panel.px); if (n < 4 || S.w < 4 || B.w < 4) return;
    constexpr float FLAT = .974f;      /* the camera looks down a little from the front: circles are that much lower than wide */
    const bool ger = look == 1, large = index == 12; const float half = (float)is.side * .5f, u = (float)is.side / (float)n, sx = (float)S.w / 1500, sy = (float)S.h / 960, turn = juce::degreesToRadians(v * 270.0f - 135.0f), cs = std::cos(turn), sn = std::sin(turn), ax = is.ax - is.x, ay = is.ay - is.y, big = is.cap / 33.9f, rim_ = is.cap * 1.045f;
    const float from = is.cap * (ger ? .47f : .735f), to = is.cap * (ger ? .965f : 1.0f), wide = large ? (ger ? 4.6f : 5.6f) : (ger ? 2.7f : 3.1f), top = (to + from) * .5f, len = (to - from) * .5f, amount = ger ? .20f : .055f;
    struct Hair { float x, y, c, s, l, a; } hair[9]; juce::Random r(param * 7919 + 13 + 101 * look); for (auto &h : hair) { const float q = is.cap * .96f * std::sqrt(r.nextFloat()), a = r.nextFloat() * 6.28f, w = r.nextFloat() * 6.28f; h = { q * std::cos(a), q * std::sin(a), std::cos(w), std::sin(w), (4 + 9 * r.nextFloat()) * big, (.4f + .6f * r.nextFloat()) * (ger ? 1.f : .5f) }; }
    struct Crack { float a, bend, from, to, w; } crack[3]; for (auto &c : crack) c = { r.nextFloat() * 6.28f, (r.nextFloat() - .5f) * 2.4f, .76f + .08f * r.nextFloat(), .88f + .10f * r.nextFloat(), r.nextFloat() < .62f ? .5f + .5f * r.nextFloat() : 0.0f };      /* old ivory cracks along its grain */
    const float s1 = r.nextFloat() * 90, s2 = r.nextFloat() * 90, shade = .90f + .17f * r.nextFloat(), yellow = r.nextFloat(), dirt = .35f + .65f * r.nextFloat(), film = .5f + .5f * r.nextFloat(), k1 = 1 / std::pow(big, .55f), last = (float)(is.stones - 1), any = sm(0, .02f, v); auto b = pics::blank(n, n);
    auto lit = [&](int i) { return i < 0 || i >= is.stones ? 0.0f : any * juce::jlimit(0.0f, 1.0f, v * last - (float)i + 1); };      /* one stone after the other */
    {
        const juce::Image::BitmapData bd(b, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            const float dx = ((float)x + .5f) * u - half, dy = ((float)y + .5f) * u - half, d = std::sqrt(dx * dx + dy * dy); if (d > half) continue;
            float k[3], q0[3], l[3]; const float X = (is.x + dx) * sx - .5f, Y = (is.y + dy) * sy - .5f; tap(S, X, Y, q0); tap(B, X, Y, l); for (int z = 0; z < 3; z++) k[z] = q0[z];
            const float cx = dx - ax, cy = (dy - ay) / FLAT, cd = std::sqrt(cx * cx + cy * cy); float mark = 0;
            if (cd < rim_ + 1) {
                const float qx = cx * cs + cy * sn, qy = cy * cs - cx * sn, on = (1 - sm(rim_ - 2.2f, rim_, cd)) * sm(is.cap * .30f, is.cap * .36f, cd);      /* (the bore in the middle stays as it is) */
                const float g = .62f * noise(qx * .050f * k1 + s1 + .5f * noise(qy * .10f, s2), qy * .42f * k1 + s2) + .38f * noise(qx * .11f + s2, qy * 1.1f * k1 + s1); float m = shade * (1 + amount * g), worn = (ger ? 6 : 2) * juce::jmax(0.0f, g + .15f);
                for (auto &h : hair) { const float zx = qx - h.x, zy = qy - h.y, w = zx * h.c + zy * h.s, e = zy * h.c - zx * h.s; if (w > 0 && w < h.l) worn += 22 * h.a * std::exp(-e * e * 9) * (1 - w / h.l); }
                const float grease = noise(qx * .09f / big + s2, qy * .09f / big + s1); worn += 5 * film * grease * grease; const float tint[3] = { 1, .80f, .62f }; for (int z = 0; z < 3; z++) k[z] += (k[z] * m + worn * tint[z] - k[z]) * on;
                { const float rr = cd / is.cap, ring = ger ? 1.0f : sm(.70f, .75f, rr), blot = juce::jlimit(0.0f, 1.0f, .5f + .9f * noise(qx * .075f / big + s2 * 3, qy * .075f / big + s1 * 3)), edge = sm(.84f, 1.02f, rr), old = on * ring * (dirt * (.10f + .30f * blot * blot + .22f * edge * (1 - blot)) + (ger ? 0 : .13f * yellow)); const float stain[3] = { ger ? .75f : .55f, ger ? .95f : 1.0f, ger ? 1.0f : 1.75f }; for (int z = 0; z < 3; z++) k[z] *= 1 - old * stain[z] * .62f;      /* hands, years, smoke: darker and yellower, no two alike */
                  if (!ger) { const float a = std::atan2(qx, -qy); for (auto &c : crack) if (c.w > 0 && rr > c.from && rr < c.to) { float q = a - c.a - c.bend * (rr - c.from); while (q > 3.14159f) q -= 6.28318f; while (q < -3.14159f) q += 6.28318f; const float e = q * cd; const float h = c.w * std::exp(-e * e / (.22f * big)) * sm(c.from, c.from + .04f, rr) * (1 - sm(c.to - .05f, c.to, rr)) * on; for (int z = 0; z < 3; z++) k[z] *= 1 - .34f * h; } } }
                /* the pointer: a bar of amber let into the cap, bright in its middle */
                const float along = juce::jmax(0.0f, std::abs(-qy - top) - (len - wide)), sd = std::sqrt(qx * qx + along * along) - wide; mark = 1 - sm(-.45f, .45f, sd); const float rim = (1 - sm(.3f, 1.9f, sd)) * (1 - mark), core = sm(0, wide * 1.05f, -sd), cap = 1 - sm(rim_ - 1, rim_ + 1, cd); for (int z = 0; z < 3; z++) k[z] *= 1 - .72f * rim * cap;
                const float deep[3] = { 214, 86, 6 }, hot[3] = { 255, 206, 104 }, halo = .34f * std::exp(-juce::jmax(0.0f, sd) / (2.6f * std::sqrt(big))) * cap; const float throwOn[3] = { 190, 66, 4 }; for (int z = 0; z < 3; z++) { k[z] += throwOn[z] * halo * (1 - mark); k[z] += (deep[z] + (hot[z] - deep[z]) * core - k[z]) * mark; } }
            /* the stones: each its own light; what falls between two of them belongs to both */
            const float rx = is.x + dx - is.rx, ry = (is.y + dy - is.ry) / FLAT, at = (std::atan2(rx, -ry) * 57.29578f + 135) / 270 * last, fl = std::floor(at), mid = sm(.30f, .70f, at - fl); float on = lit((int)fl) * (1 - mid) + lit((int)fl + 1) * mid; if (at > last) on = lit(is.stones - 1) * (1 - sm(.4f, 1.6f, at - last)); else if (at < 0) on = lit(0) * (1 - sm(.4f, 1.6f, -at));
            on *= (1 - sm(half - 7, half - 1, d)) * (1 - mark); float most = 0; for (int z = 0; z < 3; z++) { const float e = juce::jmax(0.0f, l[z] - q0[z]) * on; most = juce::jmax(most, e); k[z] += e; }
            const float A = juce::jmax(1 - sm(is.cap * 1.35f, is.cap * 1.35f + 2, d), juce::jmin(1.0f, most / 14)); if (A < .004f) continue; const int a8 = juce::roundToInt(255 * A); int o[3]; for (int z = 0; z < 3; z++) o[z] = juce::jlimit(0, a8, juce::roundToInt(k[z] * A)); ((juce::PixelARGB *)bd.getPixelPointer(x, y))->setARGB((uint8_t)a8, (uint8_t)o[0], (uint8_t)o[1], (uint8_t)o[2]); }
    }
    body[look] = pics::finished(b);
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue(), w = panel.mix; bool first = true;
    for (int k = 0; k < 2; k++) { if (k ? w < .002f : w > .998f) continue; if (std::abs(n - drawn[k]) > 1e-5f || madeFor[k] != panel.px) make(n, k); if (body[k].isValid()) exact(g, body[k], {}, (float)is.side, first ? 1 : w); first = false; }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(HOT); g.drawEllipse(getLocalBounds().toFloat().withSizeKeepingCentre(is.plate * 2, is.plate * 2), 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; grip.take(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; grip.letGo(); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

Bead::Bead(Panel &p, int i, int pr, int w) : index(i), param(pr), panel(p) { setBounds((int)BEAD_X[i] - 20, (int)BEAD_Y[i] - 20, w, 40); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
void Bead::step(float dt) { if (lamp.towards(on() ? .95f : 0.0f, dt, 16, 16)) repaint(); }
bool Bead::on() const { return panel.proc.value(param) > .5f; }
void Bead::paint(juce::Graphics &g)
{
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown, panel.mix); }
    const auto c = juce::Point<float>(BEAD_X[index] - (float)getX(), BEAD_Y[index] - (float)getY()); if (isMouseOver()) { g.setColour(panel.foil().withAlpha(.60f)); g.drawEllipse(c.x - 13, c.y - 13, 26, 26, 1.2f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 2); }
}
void Bead::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(on() ? 0.0f : 1.0f); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

Word::Word(Panel &p, int i, int pr, int v) : index(i), param(pr), value(v), panel(p)
{
    static const int w[13] = { 60, 82, 106, 88, 60, 82, 80, 76, 114, 98, 38, 40, 44 }; setBounds(juce::Rectangle<int>(w[i], 44).withCentre({ (int)WORD_X[i], (int)WORD_Y[i] })); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(juce::String(DEF[pr].name) + " " + shownAs(pr, (float)v)); }
int Word::says() const { return param == OCT ? octaveWord(panel.proc.whole(INST), value) : value; }
bool Word::on() const { const int v = panel.proc.whole(param); if (param != OCT) return v == value; const int k = panel.proc.whole(INST); return octaveOf(k, v) == octaveOf(k, says()); }
void Word::step(float dt) { if (lamp.towards(on() ? 1.0f : 0.0f, dt, 16, 9)) repaint(); }
void Word::paint(juce::Graphics &g)
{
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown, panel.mix); }
    if (isMouseOver() && !on()) { g.setColour(AMBER.withAlpha(.55f)); g.fillRoundedRectangle(getLocalBounds().toFloat().withSizeKeepingCentre((float)getWidth() - 26, 1.6f).translated(0, 14), .8f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(4), 6, 2); }
}
void Word::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; } if (param == INST) { swtd::gestureTouch(this, panel.proc.param(INST)); panel.proc.take(value); panel.say(pipeName(value)); } else panel.choose(param, says()); if (param == SAG) winsize::keep("sag", value); }

/* ---- the cord */
juce::Rectangle<int> Cord::area() { return { CORD[0], CORD[1] - 4, CORD[2], CORD[3] + 8 }; }
Cord::Cord(Panel &p) : panel(p) { setBounds(384, 446, 90, 440); setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[MIST].name); }
bool Cord::hitTest(int x, int y)
{
    const float X = (float)(x + getX()), Y = (float)(y + getY()), up = THROW * (1 - juce::jlimit(0.0f, 1.0f, pull)); if (std::abs(X - WORD_X[13]) < 34 && std::abs(Y - WORD_Y[13]) < 15) return true;
    return Y < 838 - up && (Y > 625 - up ? X > 388 && X < 468 : X > 396 && X < 464);      /* the tassels, and the cord above them */
}
void Cord::paint(juce::Graphics &g)
{
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown, panel.mix); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(MIST)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(juce::Rectangle<float>(72, 32).withCentre({ WORD_X[13] - (float)getX(), WORD_Y[13] - (float)getY() }), 6, 2); }
}
/* one place of the cord at the screen's pixels; the last few are kept */
const juce::Image &Cord::picture(int look, int at)
{
    auto *q = &kept[0]; for (auto &k : kept) { if (k.look == look && k.at == at && k.im.isValid()) { k.used = ++clock; return k.im; } if (k.used < q->used) q = &k; }
    const auto a = pics::unpack(pics::load("mist_" + juce::String(look ? "g" : "s") + juce::String(at).paddedLeft('0', 2) + "_jpg")); const int w = a.w / 2, h = a.h; std::vector<uint8_t> z((size_t)(w * h * 4));      /* the colour, beside it how much of it there is */
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const uint8_t *c = &a.p[(size_t)((y * a.w + x) * 3)]; const int m = c[w * 3 + 1] < 4 ? 0 : c[w * 3 + 1] > 251 ? 255 : c[w * 3 + 1]; uint8_t *o = &z[(size_t)((y * w + x) * 4)]; for (int i = 0; i < 3; i++) o[i] = (uint8_t)((c[i] * m + 127) / 255); o[3] = (uint8_t)m; }
    const int W = juce::jmax(1, juce::roundToInt(CORD[2] * panel.px)), H = juce::jmax(1, juce::roundToInt(CORD[3] * panel.px)); std::vector<uint8_t> d((size_t)(W * H * 4)); pics::scale(z.data(), w, h, w * 4, d.data(), W, H, 4);
    auto im = pics::blank(W, H); { const juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const uint8_t *c = &d[(size_t)((y * W + x) * 4)]; ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB(c[3], juce::jmin(c[0], c[3]), juce::jmin(c[1], c[3]), juce::jmin(c[2], c[3])); } }
    *q = { look, at, ++clock, pics::finished(im) }; return q->im;
}
void Cord::hang(juce::Graphics &g, float m)
{
    const float v = juce::jlimit(0.0f, 1.0f, pull) * (CORDS - 1), s = (float)juce::jmax(.1, panel.px); const int at = juce::jlimit(0, CORDS - 1, juce::roundToInt(v)); const float dy = std::round((v - (float)at) * THROW / (CORDS - 1) * s) / s;
    for (int k = 0; k < 2; k++) if (const float o = k ? m : 1 - m; o > .002f) exact(g, picture(k, at), { (float)CORD[0], (float)CORD[1] + dy }, (float)CORD[2], o > .998f ? 1 : o);
}
void Cord::step(float dt)
{
    const float to = panel.proc.value(MIST), was = pull; if (pull < 0) pull = to; else { pull += (to - pull) * juce::jmin(1.0f, dt * 24); if (std::abs(pull - to) < .0015f) pull = to; }
    if (pull != was) { panel.repaint(area()); if (panel.shownNow() == MIST) panel.show(MIST); }
    if (lamp.towards(to < .004f ? 0.0f : .45f + .55f * to, dt, 16, 9)) repaint();
}
void Cord::mouseEnter(const juce::MouseEvent &) { panel.show(MIST); }
void Cord::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Cord::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(MIST); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; } if (e.mods.isCommandDown()) return;
    start = p->getValue(); open = true; grip.take(p); panel.show(MIST);
}
/* it is a cord: it comes along with the hand, downwards */
void Cord::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(MIST); const float v = juce::jlimit(0.0f, 1.0f, start + (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 700.0f : THROW)); if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Cord::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; grip.letGo(); if (!isMouseOver()) panel.show(-1); }
void Cord::mouseDoubleClick(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) return; auto *p = panel.proc.param(MIST); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue(); }
void Cord::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(MIST); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return; swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

/* ---- the mist. Two soft patterns that pass each other, so it never repeats itself; small and stretched, it has no edges */
Fog::Fog()
{
    for (int l = 0; l < 2; l++) { noise[l].resize((size_t)(CELLS * ROWS)); double sum = 0, sq = 0;
        for (int y = 0; y < ROWS; y++) for (int x = 0; x < CELLS; x++) { float v = 0; const float a = juce::MathConstants<float>::twoPi * (float)x / CELLS; static const float S[4] = { 1.1f, 2.3f, 4.6f, 9.0f }, A[4] = { 1, .62f, .34f, .16f };      /* round a cylinder: it closes */
            for (int o = 0; o < 4; o++) { const float r = S[o] * 1.35f, u = std::cos(a) * r + 31.7f * (float)(o + 5 * l), w = std::sin(a) * r + 17.3f * (float)(o + 1), h = (float)y / ROWS * S[o] * 2.1f; v += A[o] * (.5f * hashed(u + h * .7f, w + h) + .5f * hashed(u - h, w + h * .8f + 9.1f)); }
            noise[l][(size_t)(y * CELLS + x)] = v; sum += v; sq += v * v; }
        const double n = CELLS * ROWS, m = sum / n, d = std::sqrt(juce::jmax(1e-9, sq / n - m * m)); for (auto &v : noise[l]) v = (float)((v - m) / d); }
}
void Fog::fit(const pics::Rgb (&dark)[2])
{
    const int w = dark[0].w, h = dark[0].h; if (w < 4) return; const int y0 = juce::roundToInt((double)Y * h / Panel::H), n = juce::jmin(h - y0, juce::roundToInt((double)H * h / Panel::H)); const auto free = pics::sized("free_jpg", w, 2 * n);
    pics::each(2, [&](int l) { auto im = pics::blank(w, n); { const juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly); for (int y = 0; y < n; y++) for (int x = 0; x < w; x++) { const int a = 255 - free.p[(size_t)(((l * n + y) * w + x) * 3 + 1)]; const uint8_t *c = &dark[l].p[(size_t)(((y0 + y) * w + x) * 3)]; ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)a, (uint8_t)(c[0] * a / 255), (uint8_t)(c[1] * a / 255), (uint8_t)(c[2] * a / 255)); } } front[l] = im; });
    for (auto &f : front) f = pics::finished(f);
}
bool Fog::step(float dt, float to, bool blows)
{
    const float was = amount; amount += (to - amount) * juce::jmin(1.0f, dt * 3.2f); if (std::abs(amount - to) < .003f) amount = to; wind += ((blows ? 1.0f : 0.0f) - wind) * juce::jmin(1.0f, dt * .8f); if (wind < .02f && !blows) wind = 0;
    if (amount <= 0 && was <= 0) return false; waits += dt; const bool turning = amount != was; if (!turning && wind <= 0) return false; if (waits < (turning ? .030f : .080f)) return false;      /* it drifts slowly: twelve pictures a second are plenty */
    at[0] += waits * wind * 2.1f; at[1] += waits * wind * .85f; for (auto &a : at) a = std::fmod(a, (float)CELLS); waits = 0; moved = true; return true;
}
void Fog::lay(float mix)
{
    auto im = pics::blank(CELLS, ROWS); const juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly); const float k = .92f * std::pow(amount, .75f), c[3] = { 150 + 14 * mix, 161 - 15 * mix, 165 - 45 * mix };      /* the Scot's mist is cold, the German's stands in candle light */
    for (int y = 0; y < ROWS; y++) { const float v = sm(0, .55f, (float)y / ROWS) * .78f + .22f; uint32_t dither = (uint32_t)(y * 7919 + 1); for (int x = 0; x < CELLS; x++) { float f = 0; for (int l = 0; l < 2; l++) { const float q = (float)x + (float)CELLS - at[l]; const int i = (int)q; const float p = q - (float)i; const float *r = &noise[l][(size_t)(y * CELLS)]; f += r[i % CELLS] * (1 - p) + r[(i + 1) % CELLS] * p; }
        dither = dither * 1664525u + 1013904223u; const float a = juce::jlimit(0.0f, 1.0f, .50f + .165f * f) * v * k; const int A = juce::jlimit(0, 255, (int)(255 * a + (float)(dither >> 24) / 256)); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)A, (uint8_t)(c[0] * (float)A / 255), (uint8_t)(c[1] * (float)A / 255), (uint8_t)(c[2] * (float)A / 255)); } }
    sheet = im; moved = false; laid = mix;
}
void Fog::draw(juce::Graphics &g, float m)
{
    if (amount <= .002f || !front[0].isValid() || !g.getClipBounds().intersects(juce::Rectangle<int>(0, Y, Panel::W, H))) return;
    if (moved || laid != m) lay(m);
    { juce::Graphics::ScopedSaveState k(g); g.reduceClipRegion(0, Y, Panel::W, H); g.setOpacity(1); g.drawImage(sheet, juce::Rectangle<float>(-6, Y - 6, Panel::W + 12, H + 12)); }
    for (int k = 0; k < 2; k++) if (const float o = k ? m : 1 - m; o > .002f) exact(g, front[k], { 0, (float)Y }, Panel::W, o > .998f ? 1 : o);
}

/* ---- the pipes and the brooch */
void Bagpipe::fit()
{
    const float s = (float)panel.dark[0].w / 1500.0f; struct Made { juce::Image im; juce::Rectangle<float> box; }; const int nb = panel.beads.size(), nw = panel.words.size(), all = LAMPS + nb + nw + 1; std::vector<Made> made((size_t)(2 * all));
    pics::each(2 * all, [&](int job) {
        const int l = job / 2, w = job % 2; auto &m = made[(size_t)job]; const auto &a = panel.dark[w], &b = panel.lit[w];
        auto round = [&](float x, float y, float r0, float r1) { m.im = cut(a, b, s, juce::Rectangle<float>(2 * r1, 2 * r1).withCentre({ x, y }), m.box, [=](float X, float Y) { return 1 - sm(r0, r1, std::hypot(X - x, Y - y)); }); };
        if (l < HOLES) round(TONE_X[l], TONE_Y[l], 7, 16);
        else if (l < DRONE) round(HOLE_X[l - HOLES], HOLE_Y[l - HOLES], 20, 38);
        else if (l < LAMPS) round(DRONE_X[w][l - DRONE], DRONE_Y[w][l - DRONE], 13, 27);
        else if (l < LAMPS + nb) round(BEAD_X[l - LAMPS], BEAD_Y[l - LAMPS], 10.5f, 19.5f);
        else if (l == all - 1) m.im = cut(a, b, s, juce::Rectangle<float>(80, 44).withCentre({ WORD_X[13], WORD_Y[13] }), m.box, [](float X, float Y) { return shine(X - WORD_X[13], Y - WORD_Y[13], 26, 7, 13); });
        else { const auto *q = panel.words[l - LAMPS - nb]; const float x = WORD_X[q->index], y = WORD_Y[q->index], hw = (float)q->getWidth() * .5f; m.im = cut(a, b, s, q->getBounds().toFloat(), m.box, [=](float X, float Y) { return shine(X - x, Y - y, hw - 14, 6, 13); }); } });
    for (int i = 0; i < all; i++) { auto &l = i < LAMPS ? lamp[i] : i == all - 1 ? panel.cord.lamp : i < LAMPS + nb ? panel.beads[i - LAMPS]->lamp : panel.words[i - LAMPS - nb]->lamp; for (int w = 0; w < 2; w++) if (auto &m = made[(size_t)(2 * i + w)]; m.im.isValid()) { l.light[w] = pics::finished(m.im); l.box[w] = m.box; } }
}
int Bagpipe::drone(juce::Point<int> p) const
{
    const int look = panel.look(), n = look ? 2 : 3; for (int i = 0; i < n; i++) { const float dx = (float)p.x - DRONE_X[look][i], dy = (float)p.y - DRONE_Y[look][i]; if (std::hypot(dx, dy) < 24 || (std::abs(dy - 12) < 22 && (look ? dx > -92 && dx < 24 : dx > -24 && dx < 122))) return i; } return -1;      /* (its stone, and the name beside it) */
}
/* Seven holes, opened from the open end up: the root lifts one finger, every tone of the scale one more; the low seventh has them all closed. What lies between is a hole covered by half */
float Bagpipe::open(int semi, int hole, const int *scale)
{
    static const int ALL[7] = { 0, 2, 4, 5, 7, 9, 10 }; if (scale == nullptr) scale = ALL; float n = 0; if (semi > 12) semi = (semi - 1) % 12 + 1; if (semi < 0) semi = semi % 12 < -3 ? semi % 12 + 12 : -1;
    if (semi >= 0) { if (semi == 12) n = 7; else for (int i = 0; i < 7; i++) if (scale[i] <= semi) n = (float)(i + 1) + (scale[i] < semi ? .5f : 0.0f); } return juce::jlimit(0.0f, 1.0f, n - (float)(6 - hole));
}
Bagpipe::Place Bagpipe::onDisc(juce::Point<int> p, int *root)
{
    const float x = (float)p.x - DISC_X, y = ((float)p.y - DISC_Y) / .974f, r = std::hypot(x, y); if (r < RFACE) return FACE; if (r > RDISC) return NOWHERE;
    if (root != nullptr) *root = (juce::roundToInt(std::atan2(x, -y) / juce::MathConstants<float>::twoPi * 12) + 12) % 12;
    return RING;
}
void Bagpipe::mouseMove(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root); const int d = drone(e.getPosition()), h = at == NOWHERE ? d : at == FACE ? 100 : 200 + root; if (h == hover) return;
    hover = h; setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (h >= 200) panel.say(juce::String("ROOT   ") + noteName(root), 900); else if (h == 100) panel.say(shownAs(KIND, panel.proc.value(KIND)), 900); else if (h >= 0) panel.say(juce::String(h == 0 ? "BASS" : panel.look() ? "FIFTH" : "TENOR") + "   " + shownAs(D1 + h, panel.proc.value(D1 + h)), 900);
}
void Bagpipe::mouseExit(const juce::MouseEvent &) { hover = -1; }
void Bagpipe::menu()
{
    juce::PopupMenu m; const int now = panel.proc.whole(KIND); for (int i = 0; i < scales::NSCALES; i++) { juce::String t; for (int c : scales::SCALES[i].st) t << noteName(panel.proc.whole(ROOT) + c) << " "; juce::PopupMenu::Item it(shownAs(KIND, (float)i)); it.itemID = 1 + i; it.isTicked = i == now; it.shortcutKeyDescription = t.trim(); m.addItem(it); }
    m.addSectionHeader("TUNING"); const bool eq = panel.proc.whole(TUNE) == EQUAL; m.addItem(101, "PURE: locked to the drones", true, !eq); m.addItem(102, "EQUAL: like a piano", true, eq);
    juce::Component::SafePointer<Bagpipe> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(120, 60).withCentre({ (int)DISC_X, (int)DISC_Y }))), [me](int r) { if (me == nullptr || r <= 0) return; if (r > 100) me->panel.choose(TUNE, r - 101); else me->panel.choose(KIND, r - 1); });
}
void Bagpipe::mouseDown(const juce::MouseEvent &e)
{
    int root = 0; const auto at = onDisc(e.getPosition(), &root); const int d = at == NOWHERE ? drone(e.getPosition()) : -1;
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(at == FACE ? KIND : at == RING ? ROOT : D1 + juce::jmax(0, d))); return; }
    if (at == FACE) menu(); else if (at == RING) panel.choose(ROOT, root); else if (d >= 0) { const bool on = panel.proc.value(D1 + d) < .5f; panel.choose(D1 + d, on); panel.say(juce::String(d == 0 ? "BASS" : panel.look() ? "FIFTH" : "TENOR") + "   " + (on ? "ON" : "OFF")); }
}
void Bagpipe::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    const auto at = onDisc(e.getPosition()); if (at == NOWHERE) return; const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    const int pr = at == FACE ? KIND : ROOT, n = pr == KIND ? scales::NSCALES : 12; panel.choose(pr, ((panel.proc.whole(pr) + (s > 0 ? 1 : -1)) % n + n) % n);
}
void Bagpipe::light(int i, float to, float dt, float up, float down) { if (lamp[i].towards(to, dt, up, down)) lamp[i].touch(*this); }
void Bagpipe::step(float dt)
{
    const bool alive = panel.quiet < .6f; const int inst = panel.proc.whole(INST), f = alive ? panel.proc.fingered(inst) : DoedelProcessor::SILENT, root = panel.proc.whole(ROOT), kind = panel.proc.whole(KIND); const bool on = panel.proc.value(SCALE) > .5f; const uint32_t now = alive ? panel.proc.sounding() : 0; uint32_t in = 0;
    for (int c : scales::SCALES[kind].st) in |= 1u << ((root + c) % 12);
    for (int i = 0; i < 12; i++) light(TONES + i, (now >> i & 1) ? 1.0f : (in >> i & 1) ? (i == root ? .72f : .50f) * (on ? 1.0f : .5f) : 0.0f, dt, 26, 8);
    const float sway = alive ? panel.proc.pressing() : 0.0f; for (int i = 0; i < 7; i++) light(HOLES + i, f == DoedelProcessor::SILENT ? 0.0f : open(f, i, scales::SCALES[kind].st) * (.90f + .10f * sway), dt, 34, 16);
    for (int i = 0; i < 3; i++) { const bool there = i < 2 || inst == SCOTTISH, lit = there && panel.proc.value(D1 + i) > .5f; light(DRONE + i, lit ? .55f + (alive ? panel.proc.drone(inst, i) * (.36f + .09f * sway) : 0.0f) : 0.0f, dt, 14, 6); }
    const int d = root + 16 * kind + (on ? 4096 : 0) + 8192 * panel.proc.whole(TUNE); if (d != seenDisc) { seenDisc = d; repaint(DISC.getSmallestIntegerContainer()); }
}
void Bagpipe::paint(juce::Graphics &g)
{
    const auto clip = g.getClipBounds().toFloat(); for (auto &l : lamp) if (l.shown >= .004f && (clip.intersects(l.box[0]) || clip.intersects(l.box[1]))) l.draw(g, l.shown, panel.mix);
    if (!clip.intersects(DISC)) return;
    /* on the brooch: the scale's tones bright, the others pale, a ring around the root */
    const auto &sc = scales::SCALES[panel.proc.whole(KIND)]; const int root = panel.proc.whole(ROOT); const bool on = panel.proc.value(SCALE) > .5f; uint32_t in = 0; for (int c : sc.st) in |= 1u << ((root + c) % 12); const auto foil = panel.foil();
    auto inlay = [&](const juce::String &t, juce::Point<float> c, float h, float kern, float level, bool bright) { g.setColour(juce::Colours::black.withAlpha(.6f * level)); panel.tone(g, t, c.translated(-.7f, -.8f), h, kern); g.setColour((bright ? foil.brighter(.18f) : foil).withAlpha(level)); panel.tone(g, t, c, h, kern); };      /* let into the wood: its upper edge lies in the shade */
    for (int i = 0; i < 12; i++) { const bool yes = !on || (in >> i & 1); inlay(noteName(i), { NOTE_X[i], NOTE_Y[i] }, yes ? 18.5f : 16.0f, 0, yes ? (on ? 1.0f : .85f) : .42f, yes); }
    { const float r = juce::String(noteName(root)).length() > 1 ? 14.5f : 13.0f; g.setColour(foil.brighter(.15f)); g.drawEllipse(NOTE_X[root] - r, NOTE_Y[root] - r, 2 * r, 2 * r, 1.6f); }
    panel.hotText(g, on ? sc.name : "ALL", { DISC_X, DISC_Y - 13 }, on ? 27 : 31, .03f, 1, 100); inlay(shownAs(TUNE, panel.proc.value(TUNE)), { DISC_X, DISC_Y + 12 }, 18, .075f, 1, true); inlay("ON " + juce::String(noteName(root)), { DISC_X, DISC_Y + 32 }, 16, .05f, 1, true);
}

Panel::Panel(DoedelProcessor &p) : proc(p), pipe(*this), cord(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("AlegreyaDoedel_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    pipe.setBounds(0, 0, W, 440); addAndMakeVisible(pipe);
    auto bead = [&](int pr, int w) { addAndMakeVisible(beads.add(new Bead(*this, beads.size(), pr, w))); }; bead(SCALE, 88); bead(BLACK, 136); bead(MPE, 76); bead(HOLD, 78); bead(SPLIT, 82);
    for (int i = 0; i < 13; i++) { auto *c = controls.add(new Control(*this, i, rowK[i])); const auto s = Control::shape(i); c->setBounds(juce::roundToInt(s.x) - s.side / 2, juce::roundToInt(s.y) - s.side / 2, s.side, s.side); addAndMakeVisible(c); }
    for (int i = 0; i < 13; i++) addAndMakeVisible(words.add(new Word(*this, i, i < 4 ? SAG : i < 8 ? TAPE : i < 10 ? INST : OCT, i < 8 ? i % 4 : i < 10 ? i - 8 : i - 10)));
    addAndMakeVisible(cord);
    help.withTuning(proc.tuning).withZoom().withManual(kManual, juce::String::fromUTF8("D\xc3\x96" "DEL")); help.setBounds(329, 43, 28, 28); addAndMakeVisible(help); kofi.setBounds(365, 43, 28, 28); addAndMakeVisible(kofi);
    entry.setBounds(NAME.reduced(2, 5)); entry.setFont(font(21)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", AMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff120a04)); entry.setColour(juce::TextEditor::outlineColourId, AMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, AMBER); entry.setColour(juce::TextEditor::textColourId, HOT); entry.setColour(juce::TextEditor::highlightColourId, AMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry); entry.toFront(false);
    startTimerHz(60);
}
Colour Panel::foil() const { return Colour(0xffe2ded4).interpolatedWith(Colour(0xffe8d19c), juce::jlimit(0.0f, 1.0f, mix)); }
void Panel::tone(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern) const
{
    if (!t.endsWithChar('b')) { write(g, t, c, h, kern); return; }
    const auto name = t.dropLastCharacters(1); const float w = juce::GlyphArrangement::getStringWidth(font(h, kern), name) - kern * h, u = h, x = c.x + w * .5f - .11f * h + .03f * h, y = c.y - .02f * h; write(g, name, { c.x - .11f * h, c.y }, h, kern);
    juce::Path p; p.startNewSubPath(x + .03f * u, y - .42f * u); p.lineTo(x + .03f * u, y + .28f * u); p.cubicTo(x + .20f * u, y + .16f * u, x + .27f * u, y + .06f * u, x + .24f * u, y - .01f * u); p.cubicTo(x + .20f * u, y - .09f * u, x + .10f * u, y - .06f * u, x + .03f * u, y + .02f * u); g.strokePath(p, juce::PathStrokeType(juce::jmax(1.1f, .085f * h), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
/* the drone, and the knobs in four groups: a click on their names brings them near */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v { { { 24, 442, 374, 490 }, { 148, 454, 124, 32 } } }; for (int row = 0; row < 2; row++) for (int q = 0; q < 6; q += 3) { const float x = KNOB_X[q] - 79, w = KNOB_X[q + 2] - KNOB_X[q] + 158, y = KNOB_Y[row]; v.push_back({ { x, y - 114, w, 196 }, { x + 4, y - 110, w - 8, 25 } }); }
    return v;
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; auto at = [s](double v) { return juce::jmax(1, juce::roundToInt(v * s)); }; const int w = at(W), h = at(H);
    pics::each(4, [&](int i) { static const char *const N[4] = { "panel_jpg", "lit_jpg", "german_jpg", "germanlit_jpg" }; (i & 1 ? lit : dark)[i / 2] = pics::sized(N[i], w, h); });
    pipe.fit(); fog.fit(dark); cord.forget(); for (int i = 0; i < 2; i++) back[i] = pics::finished(pics::image(dark[i])); for (auto *k : controls) k->drawn[0] = k->drawn[1] = -1; repaint();
}
void Panel::write(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float most) const
{
    auto f = font(h, kern); float w = juce::GlyphArrangement::getStringWidth(f, t) - kern * h; if (w > most) { f = f.withHeight(f.getHeight() * most / w); h *= most / w; w = most; }
    juce::GlyphArrangement a; a.addLineOfText(f, t, c.x - w * .5f, c.y + .318f * h); a.draw(g);
}
void Panel::hotText(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float level, float most) const
{
    const float w0 = juce::GlyphArrangement::getStringWidth(font(h, kern), t) - kern * h; if (w0 > most) h *= most / w0; const float w = juce::jmin(w0, most);
    /* its glow: the writing twice out of focus, kept until it says something else */
    const float k = juce::jlimit(.5f, 1.5f, (float)px * .5f), rim = 18; const juce::String key = t + "/" + juce::String(h, 1) + "/" + juce::String(k, 2); auto *at = &glows[0]; for (auto &q : glows) { if (q.key == key) { at = &q; break; } if (q.used < at->used) at = &q; }
    if (at->key != key) {
        const int gw = juce::roundToInt((w + 2 * rim) * k), gh = juce::roundToInt((h + 2 * rim) * k); auto soft = pics::blank(gw, gh); { juce::Graphics q(soft); q.addTransform(juce::AffineTransform::scale(k)); q.setColour(juce::Colours::white); write(q, t, { (float)gw / k * .5f, (float)gh / k * .5f }, h, kern); }
        const size_t n = (size_t)(gw * gh); std::vector<float> a(n), sum(n); juce::Image::BitmapData b(soft, juce::Image::BitmapData::readWrite); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) a[(size_t)(y * gw + x)] = (float)b.getPixelPointer(x, y)[juce::PixelARGB::indexA];
        auto blur = [&](float sigma) { std::vector<float> o((size_t)(2 * (int)(3 * sigma) + 1)), z(n); const int R = (int)o.size() / 2; float all = 0; for (int i = -R; i <= R; i++) all += o[(size_t)(i + R)] = std::exp(-.5f * (float)(i * i) / (sigma * sigma)); for (auto &v : o) v /= all;
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -x); i <= juce::jmin(R, gw - 1 - x); i++) v += o[(size_t)(i + R)] * a[(size_t)(y * gw + x + i)]; z[(size_t)(y * gw + x)] = v; }
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -y); i <= juce::jmin(R, gh - 1 - y); i++) v += o[(size_t)(i + R)] * z[(size_t)((y + i) * gw + x)]; sum[(size_t)(y * gw + x)] += v * (sigma < 3 * k ? .60f : .85f); } }; blur(1.8f * k); blur(5.2f * k);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { const int v = (int)juce::jmin(255.0f, sum[(size_t)(y * gw + x)]); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)v, (uint8_t)(v * 226 / 255), (uint8_t)(v * 78 / 255), (uint8_t)(v * 5 / 255)); }
        at->key = key; at->im = pics::finished(soft); }
    at->used = ++glowClock; g.setOpacity(level); g.drawImage(at->im, juce::Rectangle<float>((float)at->im.getWidth() / k, (float)at->im.getHeight() / k).withCentre(c));
    g.setColour(HOT.withAlpha(level)); write(g, t, c, h, kern, w + 1);
}
void Panel::paint(juce::Graphics &g)
{
    if (!back[0].isValid()) { g.fillAll(NIGHT); return; }
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); const float m = juce::jlimit(0.0f, 1.0f, mix); if (m < .998f) exact(g, back[0], {}, W, 1); if (m > .002f) exact(g, back[1], {}, W, m > .998f ? 1 : m);
    fog.draw(g, m); if (g.getClipBounds().intersects(Cord::area())) cord.hang(g, m);
    if (!g.getClipBounds().intersects(DISPLAY)) return;
    hotText(g, shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName(), NAME.toFloat().getCentre(), 24, 0.06f, 1, (float)NAME.getWidth() - 4);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 5, c.y - 7, c.x - d * 5, c.y + 7, c.x + d * 6, c.y); g.setColour(AMBER.withAlpha(.040f)); for (float w = 1.5f; w < 17; w += 1.5f) g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved)); g.setColour(HOT); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1); hotText(g, entry.isVisible() ? "OK" : "SAVE", SAVE.toFloat().getCentre().translated(-3, 0), 17, 0.03f, .95f);
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::choose(int pr, int v)
{
    auto *p = proc.param(pr); const float to = p->convertTo0to1((float)v); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); }
    say(pr == KIND ? shownAs(pr, (float)v) : juce::String(DEF[pr].name) + "   " + shownAs(pr, (float)v));
}
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
/* the two helpers are stamped like the writing */
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(AMBER.withAlpha(.30f)); g.fillEllipse(c); }
    auto *p = dynamic_cast<Panel *>(getParentComponent()); g.setColour((p ? p->foil() : HOT).withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.8f); if (p) p->write(g, "?", c.getCentre(), 18, 0);
}
void Cup::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(AMBER.withAlpha(.30f)); g.fillEllipse(c); } auto *p = dynamic_cast<Panel *>(getParentComponent()); g.setColour((p ? p->foil() : HOT).withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.9f);
    const float w = c.getWidth() * .54f, h = w * 14 / 16; const auto b = c.withSizeKeepingCentre(w, h).translated(.6f, .6f); const auto tf = juce::AffineTransform::scale(w / 16, h / 14).translated(b.getX(), b.getY()); juce::Path cup, handle;
    cup.startNewSubPath(1.2f, 3.6f); cup.lineTo(11.8f, 3.6f); cup.lineTo(11.8f, 8.0f); cup.quadraticTo(11.8f, 12.2f, 8.0f, 12.2f); cup.lineTo(5.0f, 12.2f); cup.quadraticTo(1.2f, 12.2f, 1.2f, 8.0f); cup.closeSubPath(); cup.addRoundedRectangle(0.4f, 2.4f, 12.2f, 1.5f, 0.75f);
    handle.startNewSubPath(12, 4.8f); handle.lineTo(13.2f, 4.8f); handle.quadraticTo(15.0f, 4.8f, 15.0f, 6.4f); handle.quadraticTo(15.0f, 8.1f, 13.2f, 8.1f); handle.lineTo(12, 8.1f); g.fillPath(cup, tf); g.strokePath(handle, juce::PathStrokeType(1.7f * w / 16), tf);
}
void Panel::tick(float dt)
{
    if (const int b = proc.beat(); b != beatSeen) { beatSeen = b; quiet = 0; } else quiet += dt;      /* the host stopped asking for sound in the middle of a tone: nobody plays */
    const float to = (float)proc.whole(INST); if (mix < 0) { mix = to; repaint(); } else if (std::abs(mix - to) > 1e-4f) { mix = to > mix ? juce::jmin(to, mix + dt * 4.5f) : juce::jmax(to, mix - dt * 4.5f); repaint(); }      /* one pipe becomes the other */
    proc.settle(); pipe.step(dt); for (auto *w : words) w->step(dt); for (auto *b : beads) b->step(dt); cord.step(dt); if (fog.step(dt, proc.value(MIST), proc.droning() && quiet < .3f)) repaint(0, Fog::Y, W, Fog::H);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn[look()]) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

DoedelEditor::DoedelEditor(DoedelProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, HOT, NIGHT), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "doedel", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<dd_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<dd_ui::Bead *>(&c)) f.label = DEF[b->param].name;
        else if (auto *w = dynamic_cast<dd_ui::Word *>(&c)) f.label = DEF[w->param].name;
        else if (&c == &panel.cord) { f.param = proc.param(MIST); f.label = DEF[MIST].name; }
        else if (&c == &panel.pipe) f.label = Bagpipe::onDisc(at) != Bagpipe::NOWHERE ? "THE BROOCH" : panel.pipe.drone(at) >= 0 ? "A DRONE" : "";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("DOEDEL", false);
    if (welcome::pending("DOEDEL")) {
        welcome::Card::Info i; i.plugin = "DOEDEL"; i.title = juce::String::fromUTF8("D\xc3\x96" "DEL"); i.signature = { "DARK AGES", "HIGH MOOR", "LAST ROUND" }; i.glow = AMBER;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<DoedelEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
DoedelEditor::~DoedelEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double DoedelEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void DoedelEditor::timerCallback()      /* also when the window moves to a screen with other pixels; under a section zoom the pictures are made larger, once it has arrived */
{
    const double s = wanted(), at = zoom.zoomedSection() < 0 ? s : juce::jlimit(s, juce::jmax(s, 2.0), s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth()));
    if (std::abs(at - nearBefore) < 1e-4 || nearBefore <= 0) panel.fit(at);
    nearBefore = at; startTimer(150);
}
void DoedelEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
