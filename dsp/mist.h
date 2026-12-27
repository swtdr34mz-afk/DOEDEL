/* SPDX-License-Identifier: MPL-2.0
 * MIST: how far away the piper stands. At zero he stands beside you and the sound passes untouched; at the top he plays on the other side of the water.
 * Far away is not the same as much reverberation: the air takes the treble, little of the pipe itself arrives, the rest comes back from the hills and wraps
 * itself around it, and the wind carries it here and away again. Nothing is added that the pipe did not play: no wind noise. */
#pragma once
#include "room.h"
#include <algorithm>
namespace dp {
struct Mist {
    float amt = 0, to = 0, sr = 48000; pk::Reverb valley; pk::Delay air[2]; pk::Rng r; bool awake = false;
    float at_ = 0, fc = 1, kh = .1f, kl = .01f, ks = .001f, z1[2]{}, z2[2]{}, lo[2]{}, e1[2]{}, e2[2]{}, low = 0, kv = .02f;
    struct Slow { float t = 0, a = 0, b = 0, left = 0; float step(float dt, float every, pk::Rng &q) { if ((left -= dt) <= 0) { t = q.bi(); left = every * (1 + .5f * q.bi()); } const float k = 1 - std::exp(-dt * 3.2f / every); a += k * (t - a); b += k * (a - b); return b; } } wind, drift[2];
    float gust = 1, gustTo = 1, off[2]{}, offTo[2]{}, fcTo = 1; int count = 0, hush = 0;
    void prepare(float x) { *this = Mist(); sr = x; r.s = 20261227u; valley.init(x); for (auto &a : air) a.init((int)(.62f * x)); valley.set(x, .41f, .30f, .55f, .16f); kh = 1 - std::exp(-pk::TAU * 950 / x); kl = 1 - std::exp(-pk::TAU * 75 / x); ks = 1 - std::exp(-1 / (.02f * x)); kv = 1 - std::exp(-pk::TAU * 190 / x); }
    void clear() { valley.clear(); for (auto &a : air) a.clear(); amt = at_ = 0; off[0] = 0; awake = false; }      /* (no memory is asked for: this may happen while it plays) */
    void set(float a) { to = std::clamp(a, 0.f, 1.f); }
    void run(float &L, float &R) {
        if (!awake) { if (to <= 0 && amt <= 0) return; awake = true; valley.clear(); for (int c = 0; c < 2; ++c) { air[c].clear(); z1[c] = z2[c] = c ? R : L; lo[c] = e1[c] = e2[c] = 0; } at_ = 0; fc = fcTo = 1; count = 0; }
        if (std::fabs(L) + std::fabs(R) < 1e-7f) { if (++hush > (int)(1.5f * sr) && valley.energy < 1e-11f) { hush = (int)(1.5f * sr) + 1; L = R = 0; return; } } else hush = 0;      /* nobody plays and the hills are silent: nothing to work out */
        if (--count < 0) { count = 31; const float dt = 32 / sr;
            amt += (to - amt) * (1 - std::exp(-dt / .09f)); if (std::fabs(to - amt) < 1e-4f) amt = to;
            const float w = std::tanh(1.9f * wind.step(dt, 2.6f, r)), m = amt; gustTo = std::exp2(m * .5f * w);      /* the wind: here and away again, up to about 3 dB either way, and what it carries away loses its treble first */
            fcTo = 1 - std::exp(-pk::TAU * std::min(.4f * sr, 15000 * std::pow(.105f, std::pow(m, .62f)) * std::exp2(.45f * m * w)) / sr);
            for (int c = 0; c < 2; ++c) offTo[c] = (c ? .0131f : .0083f) * sr * (1 + .055f * drift[c].step(dt, 2.1f, r)); if (off[0] == 0) { off[0] = offTo[0]; off[1] = offTo[1]; } }
        at_ += ks * (amt - at_); const float m = at_, on = std::min(1.f, m * 5);
        gust += ks * (gustTo - gust); fc += ks * (fcTo - fc); float in[2] = {L, R}, d[2], echo[2]; const float mid = .5f * (L + R);
        /* the direct way: duller, narrower (a point far away), broken up a little by the moving air */
        const float narrow = .75f * m, direct = std::exp(-.95f * m) * gust, swim = .42f * m;
        for (int c = 0; c < 2; ++c) { off[c] += ks * (offTo[c] - off[c]); float x = in[c] + narrow * (mid - in[c]); z1[c] += fc * (x - z1[c]); z2[c] += fc * (z1[c] - z2[c]); x += on * (z2[c] - x); lo[c] += kl * (x - lo[c]); x -= .35f * m * lo[c];
            air[c].push(x); d[c] = x + swim * air[c].read(off[c]); }
        /* the hills: two far walls, each heard on its own side and once more on the other */
        const float h = m * m; { static const float A[2] = {.187f, .241f}; for (int c = 0; c < 2; ++c) { const float x = air[c].read(A[c] * sr) + .62f * air[1 - c].read((A[c] + .218f) * sr); e1[c] += kh * (x - e1[c]); e2[c] += kh * (e1[c] - e2[c]); echo[c] = e2[c]; } }
        /* the valley: what comes back from everywhere */
        float wl, wr; { const float x = .5f * (z2[0] + z2[1]) + .25f * (echo[0] + echo[1]); low += kv * (x - low); valley.run(x - .7f * low, x - .7f * low, wl, wr, .8f); } const float v = .37f * std::pow(m, 1.1f) * (1 + .35f * (gust - 1));
        const float up = std::exp2(.42f * std::sqrt(m));      /* a little less quiet than it would really be */
        L = up * (direct * d[0] + .30f * h * echo[0] + v * wl); R = up * (direct * d[1] + .30f * h * echo[1] + v * wr);
        if (amt <= 0 && to <= 0 && at_ < 1e-5f) { awake = false; off[0] = 0; }
    }
};
}
