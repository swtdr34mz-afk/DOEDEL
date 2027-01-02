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
struct Knobs { int kind = SCOTTISH; int root = 62; float drones = .5f, reed = .5f, warm = .5f, life = .5f, beat = .4f, wood = .5f, room = .3f, size = .5f, volume = .6f, sloppy = .5f, juice = 0;      /* juice: how fat a change of tone is. 0 = bare fingers (the German one, approved so) */
    float rough = 0, soft = 0;      /* rough: the rattle of a real reed (theirs: 30 dB under the tone, ours without it 41). soft: how much the bag wails when it is struck in and when it dies */
    float vib = -1, grace = 0, up = .24f, bag = 1; int oct = 0; bool pureOn = true, on[3] = {true, true, true}; const float *semis = nullptr; float shift = 0;      /* shift: the concert pitch in semitones, without another tuning. vib < 0: as deep as juice. up: how long the bag takes to fill. semis: another tuning (MTS-ESP), 128 keys */
    float depth() const { return vib < 0 ? juice : vib; }
    float hz(int st) const { const int k = root - 12 * oct; if (semis) return mtof((float)(k + st) + semis[std::max(0, std::min(127, k + st))]); return mtof((float)k + shift) * (pureOn ? pure(st) : std::exp2((float)st / 12)); } };
/* N overtones of one phase, a block at a time: what a compiler can do four or eight at once. Within a block (a third of a millisecond) the pitch stands */
template <int N> struct Bank { float ar[N]{}, ai[N]{}, dr[N]{}, di[N]{}, pr[N]{}, pi[N]{}, rr[N]{}, ri[N]{};
    void run(double from, double to, int n, float *out) {
        const float c = std::cos(TAU * (float)from), q = std::sin(TAU * (float)from), e = (float)(to - from) / CB * TAU, u = std::cos(e), v = std::sin(e); float x = c, y = q, z = u, w = v;
        for (int k = 0; k < n; ++k) { pr[k] = x; pi[k] = y; rr[k] = z; ri[k] = w; const float a = x * c - y * q, b = z * u - w * v; y = x * q + y * c; x = a; w = z * v + w * u; z = b; }
        for (int i = 0; i < CB; ++i) { float o = 0; for (int k = 0; k < n; ++k) { const float a = pr[k] * rr[k] - pi[k] * ri[k], b = pr[k] * ri[k] + pi[k] * rr[k]; pr[k] = a; pi[k] = b; ar[k] += dr[k]; ai[k] += di[k]; o += ar[k] * a - ai[k] * b; } out[i] = o; } } };
struct Colour { float re[K], im[K]; };
/* the bag: the arm presses, the lungs refill. 1 = the pressure he wants */
struct Bag { float down = .085f, wail = 0, age = 9, pc = 0, quick = 0, drop = 0, p = 0, want = 0, slow = 0, to = 0, breath = 0, at = 2.5f, len = 1, t = 0, fast = 0, y = 0; Rng r;
    float un(float a, float b) { return a + (b - a) * (.5f + .5f * r.bi()); }
    float up = .24f;
    void step(float dt, float life) { p += (want - p) * (1 - std::exp(-dt / (want > p ? up : want <= 0 && p > .2f ? down : .085f))); age += dt; wail += ((want <= 0 || age < 1.4f ? 1.f : 0.f) - wail) * (1 - std::exp(-dt / .05f)); { const float d = drop * (1 - std::exp(-dt / .012f)); drop -= d; p = std::max(0.f, p - d); pc -= d; }      /* SAG: the arm gives way, then presses again */
        if (quick <= 0) pc = p; else { const float w = std::min(1.f, want); pc += (w - pc) * (1 - std::exp(-dt / (w > pc ? quick : .085f))); }      /* played live, the chanter speaks at once; the drones take their time */ if (r.bi() > 1 - 2 * dt * 1.3f) to = r.bi(); slow += (to - slow) * (1 - std::exp(-dt / .45f)); fast += r.bi() * .9f * std::sqrt(dt) * 6 - fast * dt * 22; y += .02f * (fast - y);
        t += dt; if (t > at) { t = 0; len = un(.7f, 1.2f); at = len + un(2.0f, 4.0f); } breath = t < len ? -std::sin(PI * t / len) * std::sin(PI * t / len) : 0; lean = life * (.8f * slow + .9f * breath + .35f * y); }
    float lean = 0; };      /* about -1..1: how far beside its place the pressure is right now */
struct Reed {   /* one drone */
    float own = 1, gone = 0; double ph = 0; int n = 0; Bank<KB> bk; float hz = 73, hzNow = 0, open = 1, lv[KB]{}, re[KB]{}, im[KB]{}, wr[KB]{}, wi[KB]{}, inc = 0, dinc = 0, starts = .5f, drift = 0, driftTo = 0, off = 0, amp = 0; Rng r;
    void step(float sr, const Bag &b, const Knobs &s, float level, bool on_ = true) {
        const float dt = CB / sr; if (r.bi() > 1 - 2 * dt * .5f) driftTo = r.bi(); drift += (driftTo - drift) * (1 - std::exp(-dt / 1.2f));
        open += ((on_ ? 1.f : 0.f) - open) * (1 - std::exp(-dt / (on_ ? .09f : .06f))); if (std::fabs(open - (on_ ? 1.f : 0.f)) < 1e-3f) open = on_ ? 1.f : 0.f;      /* its own stone switches it: it wakes and falls asleep like the rest */
        const float on = smooth((b.p - starts) / .22f) * open, wake = std::min(1.f, clampf((1 - b.p) / (1 - starts), 0, 1) + .6f * (1 - open)); gone = clampf((1 - b.p) / (1 - starts), 0, 1); amp = on; if (hzNow <= 0) hzNow = hz; hzNow += (hz - hzNow) * (1 - std::exp(-dt / .012f)); if (std::fabs(hzNow - hz) < 1e-4f * hz) hzNow = hz; const float cents = off + 1.1f * s.life * drift + .9f * b.lean - 95 * wake * wake - s.soft * b.wail * own * (b.want > 0 ? 210.f : 330.f) * gone * gone + 110 * std::max(0.f, b.p - 1);
        const float to = hzNow * std::exp2(cents / 1200) / sr; dinc = (to - (inc > 0 ? inc : to)) / CB; if (inc <= 0) inc = to;
        for (int k = 0; k < n; ++k) { const float a = lv[k] * on * level * (k ? 1 + .05f * b.lean * std::min(6, k) : 1) * dB(-wake * 1.1f * std::min(k, 14)), rate = std::min(1.f, dt * (2.2f + .3f * k)), kick = std::sqrt(rate) * 1.2f;      /* waking up: dull and low, then it locks */
            wr[k] += r.bi() * kick - wr[k] * rate; wi[k] += r.bi() * kick - wi[k] * rate; const float w = .030f * s.life * on * level * std::min(1.f, .5f + 2 * lv[k]);
            bk.dr[k] = (a * re[k] + w * wr[k] - bk.ar[k]) / CB; bk.di[k] = (a * im[k] + w * wi[k] - bk.ai[k]) / CB; } }
    void run(float *out) { if (n < 1 || (amp <= 0 && bk.ar[0] == 0 && bk.dr[0] == 0)) { std::fill(out, out + CB, 0.f); return; } const double to = ph + CB * (double)inc + dinc * (CB * (CB + 1) / 2.); bk.run(ph, to, n, out); inc += CB * dinc; ph = to - std::floor(to); }
};
/* a tone that was just left: the wood keeps its low overtones for a moment, so it melts into the next one */
struct Tail { static constexpr int T = 12; Bank<T> bk; double ph = 0; float inc = 0, t = 9, tau = .1f, g = 0, env = 0, denv = 0;
    void step(float dt) { t += dt; const float to = t > 1.2f ? 0 : g * (1 - std::exp(-t / .007f)) * std::exp(-t / tau); denv = (to - env) / CB; }
    void add(float *out) { if (t > 1.3f) return; float x[CB]; const double to = ph + CB * (double)inc; bk.run(ph, to, T, x); ph = to - std::floor(to); for (int i = 0; i < CB; ++i) { env += denv; out[i] += x[i] * env; } } };
struct Chanter {
    Bank<K> bk;
    /* JUICE */
    Tail tail[4]; int tailAt = 0; float shade = 0, sigh = 0, sighT = .07f, tNote = 9, vph = 0, vin = 0, bent = 0, under = 0, wah[K]{}; double ph2 = 0; Rng jr;
    double ph = 0; float inc = 0, dinc = 0, hz = 0, hzTo = 294, hzFrom = 294, x = 1, xT = .004f, y = 1, yT = .006f, wr[K]{}, wi[K]{}, tune = 0, yowl = 0, yowlT = .1f, moanT = 0, moanLen = .3f, moanTo = 0, moaned = 0, quick1 = 0, quick2 = 0, h1 = 0, h2 = 0, tint[2][K]{}, bend = 0, push = 0, wheel = 0, bendNow = 0, puff = 0, nz = 0, n1 = 0, n2 = 0, amp = 0, last = 0; Colour from{}, to{}; int key = -999, via = -999; float viaT = 0; bool gate = false, moans = false; Rng r, rr;
    static void row(int st, float *lv, float *ph) {   /* a key between two holes is a hole half covered: between its neighbours, a little duller */
        const int N = (int)(sizeof ROWS / sizeof ROWS[0]); int i = 0; while (i < N - 2 && ROWS[i + 1].step <= st) ++i; const float f = clampf((float)(st - ROWS[i].step) / (float)(ROWS[i + 1].step - ROWS[i].step), 0, 1); const bool half = f > .01f && f < .99f;
        for (int k = 0; k < K; ++k) { lv[k] = ROWS[i].lv[k] * (1 - f) + ROWS[i + 1].lv[k] * f - (half ? .25f * std::min(k, 10) : 0); ph[k] = ROWS[f > .5f ? i + 1 : i].ph[k]; } }
    void colour(int st, const Knobs &s, Colour &o, bool again = false) {      /* again: the same tone, a knob was turned */
        float lv[K], p[K]; row(st, lv, p); const float f0 = s.hz(st);
        if (s.kind == GERMAN) { Rng q; q.s = 48611u * (uint32_t)(st + 40); for (int i = 0; i < 9; ++i) q.bi(); for (int k = 0; k < K; ++k) lv[k] = german(f0 * (float)(k + 1) * std::exp2(DEEPER)) + (k ? 3.4f : 1.5f) * (q.bi() + .5f * q.bi()); float t = 1e-9f; for (float x : lv) t += dB(2 * x); t = 10 * std::log10(t); for (float &x : lv) x -= t; }      /* every hole its own voice, always the same one */ float after = 1e-9f;
        for (int k = 0; k < K; ++k) { const float f = f0 * (float)(k + 1); 
            lv[k] += (s.reed - .5f) * 7.f * std::log2(f / 700.f);                                              /* REED: soft or hard */
            const float a = std::log2(f / (s.kind == GERMAN ? 330.f : 520.f)) / .5f; lv[k] += s.wood * 5.f * std::exp(-a * a);                  /* WOOD: the thick wall of the tube */
            lv[k] -= s.warm * 5.5f * std::log2(1 + (f / 1900.f) * (f / 1900.f)); { const float e = std::log2(f / 3200.f) / .45f; lv[k] -= s.warm * 9.f * std::exp(-e * e); }      /* where the ear hurts first: a real pipe is loudest there, ours is not */
            if (f > 9000) lv[k] -= (f - 9000) / 250; { const float h = f * f, w = h * h / ((h + 425) * std::sqrt((h + 11600) * (h + 544500)) * (1 + h / 148.7e6f)); after += dB(2 * lv[k]) * w * w; } }
        const float g = dB((s.kind == GERMAN ? -2.6f : -1.6f) - 8.5f * std::log10(after));      /* equally loud for the ear, nearly: a hole keeps a little of its own */ for (int k = 0; k < K; ++k) { if (!again) { tint[0][k] = r.bi(); tint[1][k] = r.bi(); } const float a = g * dB(lv[k]) * (1 + .10f * s.life * tint[0][k]), q = p[k] + .12f * s.life * tint[1][k] * std::min(1.f, .2f * k); o.re[k] = a * std::cos(q); o.im[k] = a * std::sin(q); } }
    /* the fingers: quick, never two alike. A leap over several holes now and then touches a tone on the way */
    void finger(int st, const Knobs &s) { via = -999; const int leap = std::abs(st - key); if (key > -900 && leap > 3 && .5f + .5f * r.bi() < .55f * s.sloppy) { const int mid = st > key ? key + leap / 2 : st + (leap + 1) / 2; via = st; viaT = .004f + .006f * s.sloppy * (.5f + .5f * r.bi()); st = mid; } go(st, s); }
    void go(int st, const Knobs &s) {
        if (s.juice > 0 && key > -900 && st != key) { Tail &q = tail[tailAt = (tailAt + 1) & 3]; q.ph = ph; q.inc = inc; q.t = 0; q.env = 0; q.tau = .060f + .075f * std::min(1.f, tNote / .35f); q.g = s.juice * (.30f + .35f * std::min(1.f, tNote / .25f)); for (int k = 0; k < Tail::T; ++k) { const float a = dB(-1.6f * k); q.bk.ar[k] = bk.ar[k] * a; q.bk.ai[k] = bk.ai[k] * a; q.bk.dr[k] = q.bk.di[k] = 0; } }
        const float m = smooth(y); for (int k = 0; k < K; ++k) { from.re[k] += (to.re[k] - from.re[k]) * m; from.im[k] += (to.im[k] - from.im[k]) * m; } hzFrom = hz > 0 ? hz : s.hz(st); hzTo = s.hz(st); const bool fresh = key > -900 && amp < .02f; if (key < -900 || fresh) hzFrom = hzTo; const float low = std::sqrt(clampf(440 / hzTo, .6f, 2.5f)); colour(st, s, to); if (key < -900 || fresh) from = to; x = y = 0; xT = (.0022f + .0014f * (.5f + .5f * r.bi())) * low; yT = (.0050f + .0025f * (.5f + .5f * r.bi())) * low; puff = 1; tune = 1.2f * s.life * r.bi();
        if (s.juice > 0) { const float j = s.juice, leap = key < -900 ? 0 : (float)std::abs(st - key), u = .5f + .5f * jr.bi(); if (!fresh) hzFrom *= std::exp2(bent / 1200); xT = j * (.011f + .0016f * std::min(9.f, leap)) * (.85f + .3f * u) + (1 - j) * xT; yT = j * (.018f + .0015f * std::min(9.f, leap)) + (1 - j) * yT;      /* the finger rolls off the hole */
            sigh = -j * (20 + 5 * std::min(8.f, leap)) * (.7f + .6f * u); sighT = .060f + .045f * u; shade = std::max(shade * .5f, std::min(1.f, .55f + .06f * leap)) ; puff *= 1 - .5f * j; tNote = 0; }
        key = st; }
    void step(float sr, const Bag &b, const Knobs &s) {
        const float dt = CB / sr; if (via > -900 && (viaT -= dt) <= 0) { const int st = via; via = -999; go(st, s); }
        x = std::min(1.f, x + dt / xT); y = std::min(1.f, y + dt / yT); puff *= std::exp(-dt / .006f);
        const float J = s.juice, V = s.depth() + 1.5f * wheel + .8f * push; bendNow += (bend - bendNow) * (1 - std::exp(-dt / .004f)); if (std::fabs(bend - bendNow) < 1e-4f) bendNow = bend; if (J > 0 || V > 0) { tNote += dt; shade *= std::exp(-dt / .15f); sigh *= std::exp(-dt / sighT); vph += dt * (4.5f + .5f * b.lean); if (vph >= 1) vph -= 1; const float v = std::max(smooth((tNote - .38f) / .9f), std::min(1.f, 1.5f * std::max(wheel, push))); vin += (v - vin) * (1 - std::exp(-dt / .03f)); for (auto &q : tail) q.step(dt); }
        /* the end of a phrase: the bag gives up, the tone sinks, grows dull and breaks off. The beginning: from below, like an animal that is woken */
        float dying = 0; if (moans) { moanT += dt; dying = std::min(1.f, moanT / moanLen); if (dying >= 1) { moans = false; gate = false; } } moaned += ((moans || !gate ? moanTo * std::pow(dying > 0 ? dying : 1.f, 1.5f) : 0.f) - moaned) * (1 - std::exp(-dt / .006f)); if (gate && !moans && moaned > -.01f) moaned = 0; yowl *= std::exp(-dt / yowlT); if (yowl > -.05f) yowl = 0;
        if (s.rough > 0) { quick1 += rr.bi() * .55f - quick1 * dt * 380; quick2 += dt * 380 * (quick1 - quick2); } const float jit = s.rough * 1.1f * quick2;      /* no two strokes of the reed alike */
        const float on = gate ? smooth((b.pc - .55f) / .25f) * (1 - smooth((dying - .55f) / .45f)) : 0; amp += (on - amp) * (1 - std::exp(-dt / (gate ? .010f : .018f))); const float wake = clampf(1 - b.pc, 0, 1);
        bent = J > 0 || V > 0 ? sigh * smooth(x) - V * 7.f * vin * (1 - std::cos(TAU * vph)) : 0;      /* found from below; later the finger beats over the hole beneath, which only ever flattens */
        hz = hzFrom * std::pow(hzTo / hzFrom, smooth(x)); const float to_ = hz * std::exp2((tune + bent + yowl + moaned + jit + 100 * bendNow + 2.2f * (b.lean + push) - 130 * wake * wake + 150 * std::max(0.f, b.pc - 1)) / 1200) / sr; if (inc <= 0) inc = to_; dinc = (to_ - inc) / CB;
        const float m = smooth(y), dip = 1 - (.38f - .34f * J) * std::sin(PI * y) * (y < 1), g = amp * dip; const float nyq = std::min(12000.f, .42f * sr);
        /* a tone begins dark and thick, like a mouth that opens: a hill climbs from 480 Hz upward while the top follows */
        if (J > 0 || V > 0) { const float z = J * shade, at = 480 * std::exp2(1.5f * (1 - shade)), pulse = V * vin * std::cos(TAU * vph); for (int k = 0; k < K; ++k) { const float f = hz * (float)(k + 1), a = std::log2(f / at) / .55f; wah[k] = dB(z * (7.f * std::exp(-a * a) + 1.5f - 6.5f * clampf(std::log2(f / 1100), 0, 2.6f)) + .5f * pulse * std::min(3, k)); } under += (.30f * z * amp - under) * (1 - std::exp(-dt / .012f)); }
        for (int k = 0; k < K; ++k) { const float dull = (dying > 0 || yowl < 0) ? dB(-(1.0f * dying * dying - .0022f * yowl) * std::min(k, 14)) : 1.f, rate = std::min(1.f, dt * (3.f + .5f * k)), kick = std::sqrt(rate) * 1.2f; wr[k] += r.bi() * kick - wr[k] * rate; wi[k] += r.bi() * kick - wi[k] * rate;
            const float open = clampf((nyq - hz * (float)(k + 1)) * .01f, 0, 1), w = .022f * s.life * dB(-.35f * k), lean = dull * (1 + .045f * (b.lean + .8f * push) * std::min(7, k)) * (J > 0 || V > 0 ? wah[k] : 1.f);      /* more pressure: the overtones first */
            const float a = open * g * lean * (from.re[k] + (to.re[k] - from.re[k]) * m) + open * g * w * wr[k], c = open * g * lean * (from.im[k] + (to.im[k] - from.im[k]) * m) + open * g * w * wi[k]; bk.dr[k] = (a - bk.ar[k]) / CB; bk.di[k] = (c - bk.ai[k]) / CB; }
        nz = amp * (.010f + .10f * puff * (.6f + .4f * s.life)); rattle = amp * .040f * s.rough; } float rattle = 0;
    void run(float *out) {
        const float inc0 = inc; const double to_ = ph + CB * (double)inc + dinc * (CB * (CB + 1) / 2.); bk.run(ph, to_, K, out); inc += CB * dinc; ph = to_ - std::floor(to_);
        /* the reed's own rattle: air only while the reed is open, no hiss. Then the reed half awake, which speaks an octave below itself for a moment: the weight in the leap */
        for (int i = 0; i < CB; ++i) { n1 += .22f * (r.bi() - n1); n2 += .05f * (n1 - n2); const float open = std::max(0.f, last); float o = out[i]; last = o;
            if (under > 1e-5f) { ph2 += .5 * (inc0 + dinc * (float)(i + 1)); if (ph2 >= 1) ph2 -= 1; const float h = TAU * (float)ph2; o += under * (std::cos(h) + .5f * std::cos(3 * h + .8f)); }
            o += nz * (n1 - n2) * (.3f + 1.4f * open); if (rattle > 0) { const float z = rr.bi(); h1 += .42f * (z - h1); h2 += .10f * (h1 - h2); o += rattle * (h1 - h2) * (.25f + 1.9f * open); } out[i] = o; }
        for (auto &t : tail) t.add(out); }
};
struct Near {   /* the player's own body, the ground, the walls: a few early reflections, each duller */
    Delay d; float z[2]{}; int n[2][7]; float g[2][7];
    void init(float s) { d.init((int)(s * .1f)); static const float ms[2][7] = {{4.3f, 9.1f, 14.7f, 22.3f, 31.1f, 43.9f, 61.3f}, {5.9f, 7.7f, 17.9f, 25.1f, 35.3f, 48.7f, 66.1f}}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 7; ++i) { n[c][i] = (int)(ms[c][i] * .001f * s); g[c][i] = .36f * std::exp(-ms[c][i] / 34.f) * ((i * 5 + c * 3) % 7 < 3 ? -1.f : 1.f); } }
    void run(float x, float &l, float &r) { d.push(x); float o[2]{}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 7; ++i) o[c] += g[c][i] * d.tap(n[c][i]); for (int c = 0; c < 2; ++c) z[c] += .30f * (o[c] - z[c]); l = z[0]; r = z[1]; }
};
struct Pipes {
    Knobs s; Bag bag; Reed drone[3]; Chanter ch; Near near[2]; Reverb rev; Brake brake; float sr = 48000, dg = 0; int at = 0, hush = 0; float b1[CB]{}, b2[CB]{}, b3[CB]{}, bm[CB]{}; Rng dice;
    void prepare(float x) { sr = x; bag.r.s = 77771; ch.r.s = 1234577; ch.jr.s = 0x9e3779b9u; ch.rr.s = 0x51ed270bu; dice.s = 424243; drone[1].own = .72f; drone[2].own = 1.22f; for (auto &n : near) n.init(x); rev.init(x); brake.prepare(x, .8f); setup(); }
    void setup() {
        const float base = mtof((float)s.root + s.shift); int down = s.oct; while (down > 0 && base * .25f * std::exp2(-(float)down) < 27) --down;      /* OCT: the drones go along as far as there is something to hear */
        static const float START[3] = {.34f, .46f, .40f}; float sum = 1e-9f;
        for (int i = 0; i < 3; ++i) { Reed &d = drone[i]; if (d.r.s == Rng().s) d.r.s = 991u * (uint32_t)(i + 3); d.hz = base * std::exp2(-(float)down) * (i == 0 ? .25f : s.kind == GERMAN ? .375f : .5f); if (s.semis) { const int k = std::max(0, std::min(127, s.root - 12 * down - (i == 0 ? 24 : s.kind == GERMAN ? 17 : 12))); d.hz = mtof((float)k + s.semis[k]); } d.starts = START[i]; d.off = i == 0 ? -.8f * s.beat : (i == 1 ? 1.6f : -2.1f) * s.beat; int n = i ? KB / 2 : KB; while (n > 1 && d.hz * n > 9000) --n; if (s.kind == GERMAN && i == 2) n = 0;      /* two drones, a fifth */
            for (int k = n; k < d.n; ++k) d.bk.ar[k] = d.bk.ai[k] = 0;
            d.n = n;
            for (int k = 0; k < d.n; ++k) { const float f = d.hz * (float)(k + 1), a = std::log2(f / 330.f) / .6f; float lv = (i ? TENOR[k] - (s.kind == GERMAN ? 1 : 3) : BASS[k] + (s.kind == GERMAN && k ? 4.f : 0.f)) + s.wood * 3.f * std::exp(-a * a) - s.warm * 4.f * std::log2(1 + (f / 1700.f) * (f / 1700.f)) + (s.reed - .5f) * 5 * std::log2(f / 300.f); if (f < 45) lv -= 14 * std::log2(45 / f);      /* (nobody hears that, it would only eat the room of the rest) */
                sum += dB(2 * lv); d.lv[k] = dB(lv); const float p = .06f * k * k + .9f * k * (float)i; d.re[k] = std::cos(p); d.im[k] = std::sin(p); } }
        dg = 1 / std::sqrt(sum); rev.set(sr, s.size, .22f, .75f, .42f); }
    /* GRACE: a bagpipe cannot pause, tones are told apart by what the fingers do between them. The piper decides it here, from how long the last tone stood and where the line goes */
    struct Step { int st; float t; } seq[8]; int seqN = 0, seqAt = 0, now = -999; float seqT = 0, since = 9; uint32_t mask = 0xfff;      /* mask: the tones of the scale, from the root */
    bool in(int st) const { return mask >> (((st % 12) + 12) % 12) & 1; }
    int below(int st, int n = 1) const { for (int g = 0; n > 0 && g < 40; ++g) { --st; n -= in(st); } return st; } int above(int st) const { for (int g = 0; g < 13; ++g) if (in(++st)) return st; return st; }
    int steps(int a, int b) const { int n = 0; for (int k = a + 1; k <= b; ++k) n += in(k); return n; }
    float late = 0, sag = 0;      /* SAG 0..1 */
    void play(int st) {
        auto add = [&](int k, float t) { if (seqN < 7) seq[seqN++] = {k, t * (1 + .16f * dice.bi())}; }; const bool fresh = ch.amp < .02f || !ch.gate, same = st == now && !fresh; const float g = s.grace, u = .5f + .5f * dice.bi(), o = 12 * std::floor(st / 12.f); const bool lng = since > (s.kind == SCOTTISH ? .48f : .40f), mid = since > .19f; const float often = lng ? g / .55f : std::max(0.f, g - .34f) * 1.05f;      /* long tones are always led into; in a quick run he only now and then has the time */ const int p = now; seqN = seqAt = 0; seqT = 0;
        /* the upper half of GRACE: the figures pipers learn by name. Each begins at once on or beside its tone, so the beat stays where the key was */
        const float fig = clampf((g - .5f) * 2, 0, 1), L = .034f + .020f * s.juice; const int base = (int)o, low = below(base), rel = st - base; auto figure = [&] {
            if (s.kind == SCOTTISH) {
                if (rel == 0) { add(st, .060f); add(low, L); add(st, L + .004f); add(low, L); }                                                          /* birl: the lowest finger drums on the root */
                else if (rel >= 3 && rel <= 6) { add(low, L + .008f); add(st, L); add(below(st), L); }                                                   /* throw: up from the very bottom */
                else if (rel < 3) { add(low, L); add(above(above(st)), L - .006f); add(low, L); }                                                        /* grip: closed, a flash, closed */
                else { add(above(st), L - .008f); add(st, L + .016f); add(below(st), L); } }                                                             /* doubling: struck twice, once from above, once from below */
            else {
                if (rel == 0) { add(st, .062f); add(low, .046f); add(st, .050f); add(low, .046f); }                                                      /* the root, beaten twice */
                else if (dice.bi() > 0) { add(above(st), .044f); add(st, .050f); add(above(st), .044f); add(st, .050f); }                                 /* a short trill from above */
                else { add(st, .056f); add(below(st), .046f); } } };                                                                                     /* mordent */
        const bool big = lng && !fresh && fig > 0 && .5f + .5f * dice.bi() < fig * .85f + .08f;
        if (fresh) {} else if (big) figure();
        else if (same) add(s.kind == GERMAN ? low : below(st), s.kind == GERMAN ? .045f : lng ? .070f : .036f);      /* the same tone again: a low cut, always, or nobody would hear it */
        else if (mid && u < often) {
            if (s.kind == SCOTTISH) { const float len = lng ? 1.f : .62f; const int up = st > p ? steps(p, st) : 0;
                if (up > 1) { if (up > 2 && lng) add(below(st, 2), .062f); add(below(st), .062f * len); } else if (st < p) add(below(st), .066f * len); else add(below(st, 2), .060f * len); }
            else if (rel <= 2 || st < p - 4) { int c = base + 7, d = base + 10; if (!in(c)) c = below(c); if (!in(d)) d = below(d); if (c > st) add(c, .040f); if (d > c && d > st) add(d, .036f); } else add(above(base + 11), .040f); }
        add(st, 9);
        now = st; since = 0; ch.gate = true; ch.moans = false; ch.moanTo = 0; if (fresh) begin(); else bag.want = std::max(1.f, bag.want);
        if (sag > 0) { const float v = .65f + .35f * dice.bi(); seqT = sag * .060f * v; bag.drop += sag * .30f * (.75f + .35f * dice.bi()) * std::min(1.f, bag.p); }
        if (seqN && seqT <= 0) { ch.finger(seq[0].st, s); seqT = seq[0].t; seqAt = 1; } }
    /* the bag is struck in. The Scot starts too low and locks, the German too high and sinks into tune; the chanter waits for neither */
    float strike = 0; void begin() { if (bag.p < .5f) { ch.yowl = -250 * s.soft * (.85f + .15f * dice.bi()); ch.yowlT = .045f + .11f * s.soft; bag.age = 0; bag.want = s.kind == GERMAN ? 1.22f : .80f; strike = s.kind == GERMAN ? .55f : .50f; } else if (strike <= 0) bag.want = 1; }
    void chanterOff() { ch.gate = ch.moans = false; ch.moanTo = 0; seqN = seqAt = 0; }
    void moan() { if (s.soft < .02f) { chanterOff(); return; } if (ch.moans || !ch.gate) return; const float held = clampf(since / .6f, .30f, 1); seqN = seqAt = 0; ch.moans = true; ch.moanT = 0; ch.moanTo = -430 * s.soft * (.85f + .15f * dice.bi()) * (.4f + .6f * held); ch.moanLen = (.05f + .80f * std::pow(s.soft, 1.4f)) * held; }
    void bagOff(bool hard = true) { if (hard) chanterOff(); bag.want = 0; strike = 0; bag.down = hard ? .085f : .085f * std::exp2(4.2f * s.soft); }
    bool asleep() const { return hush > (int)(sr * .3f) / CB; }
    void repaint() { if (ch.key > -900) { ch.hzTo = s.hz(ch.key); ch.colour(ch.key, s, ch.to, true); } }      /* a knob was turned under a held tone */
    void step() {
        const float dt = CB / sr; since += dt; if (strike > 0 && (strike -= dt) <= 0 && bag.want > 0) bag.want = 1; if (seqAt < seqN && (seqT -= dt) <= 0) { ch.finger(seq[seqAt].st, s); seqT = seq[seqAt].t; ++seqAt; }
        bag.up = s.up; bag.step(dt, s.life * s.bag); for (int i = 0; i < 3; ++i) drone[i].step(sr, bag, s, dg * dB(-24 + 30 * s.drones) * std::min(1.f, s.drones * 16), s.on[i]); ch.step(sr, bag, s); drone[0].run(b1); drone[1].run(b2); drone[2].run(b3); ch.run(bm);
        const bool q = bag.want <= 0 && bag.p < 1e-3f && ch.amp < 1e-4f && rev.energy < 1e-9f; hush = q ? hush + 1 : 0; }
    void mix(float &l, float &r) {
        if (at == 0) step(); const float b = b1[at], t1 = b2[at], t2 = b3[at], m = bm[at] * .72f; at = (at + 1) % CB; l = b * .72f + t1 * .85f + t2 * .45f + m * .72f; r = b * .66f + t1 * .42f + t2 * .85f + m * .74f; float l1, r1, l2, r2, wl, wr;
        near[0].run(b + t1 + t2, l1, r1); near[1].run(m, l2, r2); l += .7f * l1 + .4f * l2; r += .7f * r1 + .4f * r2;
        rev.run(.8f * (b * .5f + t1 + t2) + m, .8f * (b * .5f + t1 + t2) + m, wl, wr, 1.f); const float w = s.room * s.room * 1.5f; l += w * wl; r += w * wr; }
    void render(float *L, float *R, int n) { for (int i = 0; i < n; ++i) { float l, r; mix(l, r); l *= s.volume; r *= s.volume; brake.run(l, r); L[i] = l; R[i] = r; } }      /* (the listening examples) */
};
}
