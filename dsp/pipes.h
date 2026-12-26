/* SPDX-License-Identifier: MPL-2.0
 * The bagpipe: one bag, four reeds. All calculated.
 * What makes it a bagpipe and no wind instrument (measured on real pipes, tools/table.py):
 * - the pressure never stops: no tongue, no loud and soft. A tone ends only because another finger moves, so tones are told apart by grace notes
 * - every tone stands like a wall (pitch within a cent), but each has a colour of its own that has nothing to do with its neighbour's
 * - the scale is pure against the drones, so chanter and drones melt into one another
 * - what lives is the arm: the pressure wanders and sinks a little with every breath the player takes, and all four reeds feel it, each in its own way */
#pragma once
#include "room.h"
namespace dp
{
using namespace pk;
#include "measured.inc"
constexpr int K = 40, KB = 64, CB = 16;
inline float dB(float x) { return std::exp(x * .11512925f); }
inline float smooth(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }
/* pure against the drones, semitones from the root (low G 7/8, high G 7/4: they lock with the drones' seventh overtone) */
inline float pure(int st) { static const float R[12] = {1.f, 16 / 15.f, 9 / 8.f, 6 / 5.f, 5 / 4.f, 4 / 3.f, 7 / 5.f, 3 / 2.f, 8 / 5.f, 5 / 3.f, 7 / 4.f, 15 / 8.f}; const int o = (int)std::floor(st / 12.f); return R[st - 12 * o] * std::exp2((float)o); }
enum { SCOTTISH, GERMAN };
/* the German pipe (medieval, two drones a fifth apart): one thick hill at 1.7 kHz, a steep fall above 3 kHz, hardly any brilliance. Level over frequency at the
 * size of the real one; ours is a baritone, an octave lower and as much bigger (DEEPER) */
inline float german(float hz) { static const float L[18] = {-9, -9, -10, -12, -13, -13, -11, -8, -3.5f, -2.5f, -6, -8, -10, -15, -23, -27, -29, -30}; const float x = clampf(std::log2(hz / 220.f) * 3, 0, 27); const int i = std::min(16, (int)x); return x > 17 ? -30 - 2.2f * (x - 17) : L[i] + (L[i + 1] - L[i]) * (x - (float)i); }
constexpr float DEEPER = .72f;      /* octaves its hill lies lower */
struct Knobs { int kind = SCOTTISH; int root = 62; float drones = .5f, reed = .5f, warm = .5f, life = .5f, beat = .4f, wood = .5f, room = .3f, size = .5f, volume = .6f, sloppy = .5f, juice = 0; };      /* juice: how fat a change of tone is. 0 = bare fingers (the German one, approved so) */
struct Colour { float re[K], im[K]; };
/* the bag: the arm presses, the lungs refill. 1 = the pressure he wants */
struct Bag { float p = 0, want = 0, slow = 0, to = 0, breath = 0, at = 2.5f, len = 1, t = 0, fast = 0, y = 0; Rng r;
    float un(float a, float b) { return a + (b - a) * (.5f + .5f * r.bi()); }
    void step(float dt, float life) { p += (want - p) * (1 - std::exp(-dt / (want > p ? .24f : .085f))); if (r.bi() > 1 - 2 * dt * 1.3f) to = r.bi(); slow += (to - slow) * (1 - std::exp(-dt / .45f)); fast += r.bi() * .9f * std::sqrt(dt) * 6 - fast * dt * 22; y += .02f * (fast - y);
        t += dt; if (t > at) { t = 0; len = un(.7f, 1.2f); at = len + un(2.0f, 4.0f); } breath = t < len ? -std::sin(PI * t / len) * std::sin(PI * t / len) : 0; lean = life * (.8f * slow + .9f * breath + .35f * y); }
    float lean = 0; };      /* about -1..1: how far beside its place the pressure is right now */
struct Reed {   /* one drone */
    double ph = 0; int n = 0; float hz = 73, lv[KB]{}, re[KB]{}, im[KB]{}, wr[KB]{}, wi[KB]{}, ar[KB]{}, ai[KB]{}, dr[KB]{}, di[KB]{}, inc = 0, dinc = 0, starts = .5f, drift = 0, driftTo = 0, off = 0, amp = 0; Rng r;
    void step(float sr, const Bag &b, const Knobs &s, float level) {
        const float dt = CB / sr; if (r.bi() > 1 - 2 * dt * .5f) driftTo = r.bi(); drift += (driftTo - drift) * (1 - std::exp(-dt / 1.2f));
        const float on = smooth((b.p - starts) / .22f), wake = clampf((1 - b.p) / (1 - starts), 0, 1); amp = on; const float cents = off + 1.1f * s.life * drift + .9f * b.lean - 95 * wake * wake + 110 * std::max(0.f, b.p - 1);
        const float hzNow = hz * std::exp2(cents / 1200), to = hzNow / sr; dinc = (to - (inc > 0 ? inc : to)) / CB; if (inc <= 0) inc = to;
        for (int k = 0; k < n; ++k) { const float a = lv[k] * on * level * (k ? 1 + .05f * b.lean * std::min(6, k) : 1) * dB(-wake * 1.1f * std::min(k, 14)), rate = std::min(1.f, dt * (2.2f + .3f * k)), kick = std::sqrt(rate) * 1.2f;      /* waking up: dull and low, then it locks */
            wr[k] += r.bi() * kick - wr[k] * rate; wi[k] += r.bi() * kick - wi[k] * rate; const float w = .030f * s.life * on * level * std::min(1.f, .5f + 2 * lv[k]);
            dr[k] = (a * re[k] + w * wr[k] - ar[k]) / CB; di[k] = (a * im[k] + w * wi[k] - ai[k]) / CB; } }
    float run() { inc += dinc; ph += inc; if (ph >= 1) ph -= 1; const float c = std::cos(TAU * (float)ph), q = std::sin(TAU * (float)ph); float x = c, y = q, o = 0;
        for (int k = 0; k < n; ++k) { ar[k] += dr[k]; ai[k] += di[k]; o += ar[k] * x - ai[k] * y; const float z = x * c - y * q; y = x * q + y * c; x = z; } return o; }
};
/* a tone that was just left: the wood keeps its low overtones for a moment, so it melts into the next one */
struct Tail { static constexpr int T = 12; double ph = 0; float inc = 0, t = 9, tau = .1f, g = 0, re[T]{}, im[T]{}, env = 0, denv = 0;
    void step(float dt) { t += dt; const float to = t > 1.2f ? 0 : g * (1 - std::exp(-t / .007f)) * std::exp(-t / tau); denv = (to - env) / CB; }
    float run() { env += denv; if (t > 1.3f) return 0; ph += inc; if (ph >= 1) ph -= 1; const float c = std::cos(TAU * (float)ph), q = std::sin(TAU * (float)ph); float u = c, v = q, o = 0; for (int k = 0; k < T; ++k) { o += re[k] * u - im[k] * v; const float z = u * c - v * q; v = u * q + v * c; u = z; } return o * env; } };
struct Chanter {
    /* JUICE */
    Tail tail[4]; int tailAt = 0; float shade = 0, sigh = 0, sighT = .07f, tNote = 9, vph = 0, vin = 0, bent = 0, under = 0, wah[K]{}; double ph2 = 0; Rng jr;
    double ph = 0; float inc = 0, dinc = 0, hz = 0, hzTo = 294, hzFrom = 294, x = 1, xT = .004f, y = 1, yT = .006f, ar[K]{}, ai[K]{}, dr[K]{}, di[K]{}, wr[K]{}, wi[K]{}, tune = 0, puff = 0, nz = 0, n1 = 0, n2 = 0, amp = 0, last = 0; Colour from{}, to{}; int key = -999, via = -999; float viaT = 0; bool gate = false; Rng r;
    static void row(int st, float *lv, float *ph) {   /* a key between two holes is a hole half covered: between its neighbours, a little duller */
        const int N = (int)(sizeof ROWS / sizeof ROWS[0]); int i = 0; while (i < N - 2 && ROWS[i + 1].step <= st) ++i; const float f = clampf((float)(st - ROWS[i].step) / (float)(ROWS[i + 1].step - ROWS[i].step), 0, 1); const bool half = f > .01f && f < .99f;
        for (int k = 0; k < K; ++k) { lv[k] = ROWS[i].lv[k] * (1 - f) + ROWS[i + 1].lv[k] * f - (half ? .25f * std::min(k, 10) : 0); ph[k] = ROWS[f > .5f ? i + 1 : i].ph[k]; } }
    void colour(int st, const Knobs &s, Colour &o) {
        float lv[K], p[K]; row(st, lv, p); const float f0 = mtof((float)s.root) * pure(st);
        if (s.kind == GERMAN) { Rng q; q.s = 48611u * (uint32_t)(st + 40); for (int i = 0; i < 9; ++i) q.bi(); for (int k = 0; k < K; ++k) lv[k] = german(f0 * (float)(k + 1) * std::exp2(DEEPER)) + (k ? 3.4f : 1.5f) * (q.bi() + .5f * q.bi()); float t = 1e-9f; for (float x : lv) t += dB(2 * x); t = 10 * std::log10(t); for (float &x : lv) x -= t; }      /* every hole its own voice, always the same one */ float after = 1e-9f;
        for (int k = 0; k < K; ++k) { const float f = f0 * (float)(k + 1); 
            lv[k] += (s.reed - .5f) * 7.f * std::log2(f / 700.f);                                              /* REED: soft or hard */
            const float a = std::log2(f / (s.kind == GERMAN ? 330.f : 520.f)) / .5f; lv[k] += s.wood * 5.f * std::exp(-a * a);                  /* WOOD: the thick wall of the tube */
            lv[k] -= s.warm * 5.5f * std::log2(1 + (f / 1900.f) * (f / 1900.f)); { const float e = std::log2(f / 3200.f) / .45f; lv[k] -= s.warm * 9.f * std::exp(-e * e); }      /* where the ear hurts first: a real pipe is loudest there, ours is not */
            if (f > 9000) lv[k] -= (f - 9000) / 250; { const float h = f * f, w = h * h / ((h + 425) * std::sqrt((h + 11600) * (h + 544500)) * (1 + h / 148.7e6f)); after += dB(2 * lv[k]) * w * w; } }
        const float g = dB((s.kind == GERMAN ? -2.6f : -1.6f) - 8.5f * std::log10(after));      /* equally loud for the ear, nearly: a hole keeps a little of its own */ for (int k = 0; k < K; ++k) { const float a = g * dB(lv[k]) * (1 + .10f * s.life * r.bi()), q = p[k] + .12f * s.life * r.bi() * std::min(1.f, .2f * k); o.re[k] = a * std::cos(q); o.im[k] = a * std::sin(q); } }
    /* the fingers: quick, never two alike. A leap over several holes now and then touches a tone on the way */
    void finger(int st, const Knobs &s) { via = -999; const int leap = std::abs(st - key); if (key > -900 && leap > 3 && .5f + .5f * r.bi() < .55f * s.sloppy) { const int mid = st > key ? key + leap / 2 : st + (leap + 1) / 2; via = st; viaT = .004f + .006f * s.sloppy * (.5f + .5f * r.bi()); st = mid; } go(st, s); }
    void go(int st, const Knobs &s) {
        if (s.juice > 0 && key > -900 && st != key) { Tail &q = tail[tailAt = (tailAt + 1) & 3]; q.ph = ph; q.inc = inc; q.t = 0; q.env = 0; q.tau = .060f + .075f * std::min(1.f, tNote / .35f); q.g = s.juice * (.30f + .35f * std::min(1.f, tNote / .25f)); for (int k = 0; k < Tail::T; ++k) { const float a = dB(-1.6f * k); q.re[k] = ar[k] * a; q.im[k] = ai[k] * a; } }
        const float m = smooth(y); for (int k = 0; k < K; ++k) { from.re[k] += (to.re[k] - from.re[k]) * m; from.im[k] += (to.im[k] - from.im[k]) * m; } hzFrom = hz > 0 ? hz : mtof((float)s.root) * pure(st); hzTo = mtof((float)s.root) * pure(st); if (key < -900) hzFrom = hzTo; const float low = std::sqrt(clampf(440 / hzTo, .6f, 2.5f)); colour(st, s, to); if (key < -900) from = to; x = y = 0; xT = (.0022f + .0014f * (.5f + .5f * r.bi())) * low; yT = (.0050f + .0025f * (.5f + .5f * r.bi())) * low; puff = 1; tune = 1.2f * s.life * r.bi();
        if (s.juice > 0) { const float j = s.juice, leap = key < -900 ? 0 : (float)std::abs(st - key), u = .5f + .5f * jr.bi(); hzFrom *= std::exp2(bent / 1200); xT = j * (.011f + .0016f * std::min(9.f, leap)) * (.85f + .3f * u) + (1 - j) * xT; yT = j * (.018f + .0015f * std::min(9.f, leap)) + (1 - j) * yT;      /* the finger rolls off the hole */
            sigh = -j * (20 + 5 * std::min(8.f, leap)) * (.7f + .6f * u); sighT = .060f + .045f * u; shade = std::max(shade * .5f, std::min(1.f, .55f + .06f * leap)) ; puff *= 1 - .5f * j; tNote = 0; }
        key = st; }
    void step(float sr, const Bag &b, const Knobs &s) {
        const float dt = CB / sr; if (via > -900 && (viaT -= dt) <= 0) { const int st = via; via = -999; go(st, s); }
        x = std::min(1.f, x + dt / xT); y = std::min(1.f, y + dt / yT); puff *= std::exp(-dt / .006f);
        const float J = s.juice; if (J > 0) { tNote += dt; shade *= std::exp(-dt / .15f); sigh *= std::exp(-dt / sighT); vph += dt * (4.5f + .5f * b.lean); if (vph >= 1) vph -= 1; const float v = smooth((tNote - .38f) / .9f); vin += (v - vin) * (1 - std::exp(-dt / .03f)); for (auto &q : tail) q.step(dt); }
        const float on = gate ? smooth((b.p - .55f) / .25f) : 0; amp += (on - amp) * (1 - std::exp(-dt / (gate ? .010f : .018f))); const float wake = clampf(1 - b.p, 0, 1);
        bent = J > 0 ? sigh * smooth(x) - J * 7.f * vin * (1 - std::cos(TAU * vph)) : 0;      /* found from below; later the finger beats over the hole beneath, which only ever flattens */
        hz = hzFrom * std::pow(hzTo / hzFrom, smooth(x)); const float to_ = hz * std::exp2((tune + bent + 2.2f * b.lean - 130 * wake * wake + 150 * std::max(0.f, b.p - 1)) / 1200) / sr; if (inc <= 0) inc = to_; dinc = (to_ - inc) / CB;
        const float m = smooth(y), dip = 1 - (.38f - .34f * J) * std::sin(PI * y) * (y < 1), g = amp * dip; const float nyq = std::min(12000.f, .42f * sr);
        /* a tone begins dark and thick, like a mouth that opens: a hill climbs from 480 Hz upward while the top follows */
        if (J > 0) { const float z = J * shade, at = 480 * std::exp2(1.5f * (1 - shade)), pulse = J * vin * std::cos(TAU * vph); for (int k = 0; k < K; ++k) { const float f = hz * (float)(k + 1), a = std::log2(f / at) / .55f; wah[k] = dB(z * (7.f * std::exp(-a * a) + 1.5f - 6.5f * clampf(std::log2(f / 1100), 0, 2.6f)) + .5f * pulse * std::min(3, k)); } under += (.30f * z * amp - under) * (1 - std::exp(-dt / .012f)); }
        for (int k = 0; k < K; ++k) { const float rate = std::min(1.f, dt * (3.f + .5f * k)), kick = std::sqrt(rate) * 1.2f; wr[k] += r.bi() * kick - wr[k] * rate; wi[k] += r.bi() * kick - wi[k] * rate;
            const float open = hz * (float)(k + 1) < nyq ? 1.f : 0.f, w = .022f * s.life * dB(-.35f * k), lean = (1 + .045f * b.lean * std::min(7, k)) * (J > 0 ? wah[k] : 1.f);      /* more pressure: the overtones first */
            const float a = open * g * lean * (from.re[k] + (to.re[k] - from.re[k]) * m) + open * g * w * wr[k], c = open * g * lean * (from.im[k] + (to.im[k] - from.im[k]) * m) + open * g * w * wi[k]; dr[k] = (a - ar[k]) / CB; di[k] = (c - ai[k]) / CB; }
        nz = amp * (.010f + .10f * puff * (.6f + .4f * s.life)); }
    float run() { inc += dinc; ph += inc; if (ph >= 1) ph -= 1; const float c = std::cos(TAU * (float)ph), q = std::sin(TAU * (float)ph); float u = c, v = q, o = 0;
        for (int k = 0; k < K; ++k) { ar[k] += dr[k]; ai[k] += di[k]; o += ar[k] * u - ai[k] * v; const float z = u * c - v * q; v = u * q + v * c; u = z; }
        /* the reed's own rattle: air only while the reed is open, no hiss */
        n1 += .22f * (r.bi() - n1); n2 += .05f * (n1 - n2); const float open = std::max(0.f, last); last = o; if (under > 1e-5f) { ph2 += .5 * inc; if (ph2 >= 1) ph2 -= 1; const float h = TAU * (float)ph2; o += under * (std::cos(h) + .5f * std::cos(3 * h + .8f)); }      /* the reed half awake speaks an octave below itself for a moment: the weight in the leap */
        for (auto &t : tail) if (t.t < 1.3f) o += t.run();
        return o + nz * (n1 - n2) * (.3f + 1.4f * open); }
};
struct Near {   /* the player's own body, the ground, the walls: a few early reflections, each duller */
    Delay d; float z[2]{}; int n[2][7]; float g[2][7];
    void init(float s) { d.init((int)(s * .1f)); static const float ms[2][7] = {{4.3f, 9.1f, 14.7f, 22.3f, 31.1f, 43.9f, 61.3f}, {5.9f, 7.7f, 17.9f, 25.1f, 35.3f, 48.7f, 66.1f}}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 7; ++i) { n[c][i] = (int)(ms[c][i] * .001f * s); g[c][i] = .36f * std::exp(-ms[c][i] / 34.f) * ((i * 5 + c * 3) % 7 < 3 ? -1.f : 1.f); } }
    void run(float x, float &l, float &r) { d.push(x); float o[2]{}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 7; ++i) o[c] += g[c][i] * d.tap(n[c][i]); for (int c = 0; c < 2; ++c) z[c] += .30f * (o[c] - z[c]); l = z[0]; r = z[1]; }
};
struct Pipes {
    Knobs s; Bag bag; Reed drone[3]; Chanter ch; Near near[2]; Reverb rev; Brake brake; float sr = 48000, dl = 0, dr = 0, cl = 1, dg = 0, cg = 0; int at = 0; float hp[2]{};
    void prepare(float x) { sr = x; bag.r.s = 77771; ch.r.s = 1234577; for (auto &n : near) n.init(x); rev.init(x); brake.prepare(x, .8f); setup(); }
    void setup() {
        const float base = mtof((float)s.root); static const float START[3] = {.34f, .46f, .40f}; float sum = 1e-9f;
        for (int i = 0; i < 3; ++i) { Reed &d = drone[i]; d.r.s = 991u * (uint32_t)(i + 3); d.hz = base * (i == 0 ? .25f : s.kind == GERMAN ? .375f : .5f); d.starts = START[i]; d.off = i == 0 ? -.8f * s.beat : (i == 1 ? 1.6f : -2.1f) * s.beat; d.n = i ? KB / 2 : KB; while (d.n > 1 && d.hz * d.n > 9000) --d.n; if (s.kind == GERMAN && i == 2) d.n = 0;      /* two drones, a fifth */
            for (int k = 0; k < d.n; ++k) { const float f = d.hz * (float)(k + 1), a = std::log2(f / 330.f) / .6f; float lv = (i ? TENOR[k] - (s.kind == GERMAN ? 1 : 3) : BASS[k] + (s.kind == GERMAN && k ? 4.f : 0.f)) + s.wood * 3.f * std::exp(-a * a) - s.warm * 4.f * std::log2(1 + (f / 1700.f) * (f / 1700.f)) + (s.reed - .5f) * 5 * std::log2(f / 300.f); sum += dB(2 * lv); d.lv[k] = dB(lv); const float p = .06f * k * k + .9f * k * (float)i; d.re[k] = std::cos(p); d.im[k] = std::sin(p); } }
        dg = 1 / std::sqrt(sum); rev.set(sr, s.size, .22f, .75f, .42f); }
    void render(float *L, float *R, int n) {
        for (int i = 0; i < n; ++i) { if (at == 0) { bag.step(CB / sr, s.life); for (auto &d : drone) d.step(sr, bag, s, dg * dB(-24 + 30 * s.drones)); ch.step(sr, bag, s); } at = (at + 1) % CB;
            const float b = drone[0].run(), t1 = drone[1].run(), t2 = drone[2].run(), m = ch.run() * .72f; float l = b * .72f + t1 * .85f + t2 * .45f + m * .72f, r = b * .66f + t1 * .42f + t2 * .85f + m * .74f, l1, r1, l2, r2, wl, wr;
            near[0].run(b + t1 + t2, l1, r1); near[1].run(m, l2, r2); l += .7f * l1 + .4f * l2; r += .7f * r1 + .4f * r2;
            rev.run(.8f * (b * .5f + t1 + t2) + m, .8f * (b * .5f + t1 + t2) + m, wl, wr, 1.f); const float w = s.room * s.room * 1.5f; l = (l + w * wl) * s.volume; r = (r + w * wr) * s.volume; brake.run(l, r); L[i] = l; R[i] = r; } }
};
}
