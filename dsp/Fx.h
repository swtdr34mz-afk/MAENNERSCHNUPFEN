// The effects, in the order of the signal: distortion, character, phaser, chorus, EQ, atomizer, delay, reverb, ear protection.
#pragma once
#include "Osc.h"
#include <algorithm>
namespace mfs {
struct Line { std::vector<float> b; int w = 0, m = 0; void size(int n) { int s = 1; while (s < n + 8) s <<= 1; b.assign((size_t) s, 0.f); m = s - 1; w = 0; } void push(float x) { b[(size_t) w] = x; w = (w + 1) & m; }
    float at(float d) const { const int i = (int) d; const float f = d - (float) i; const int r = w - 1 - i; const float a = b[(size_t) ((r + 1) & m)], c = b[(size_t) (r & m)], e = b[(size_t) ((r - 1) & m)], g = b[(size_t) ((r - 2) & m)];
        const float c1 = .5f * (e - a), c2 = a - 2.5f * c + 2 * e - .5f * g, c3 = .5f * (g - a) + 1.5f * (c - e); return ((c3 * f + c2) * f + c1) * f + c; } };
struct Biq { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2]{}; float run(int c, float x) { const float y = b0 * x + z[c][0]; z[c][0] = b1 * x - a1 * y + z[c][1]; z[c][1] = b2 * x - a2 * y; return y; }
    void set(int type, float f, float q, float db, float sr) { const float A = std::pow(10.f, db / 40), w = TAU * clamp(f / sr, .0005f, .45f), c = std::cos(w), al = std::sin(w) / (2 * q); float a0;
        if (type == 0) { b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A; }
        else { const float s = type == 1 ? 1.f : -1.f, r = 2 * std::sqrt(A) * al; b0 = A * ((A + 1) - s * (A - 1) * c + r); b1 = s * 2 * A * ((A - 1) - s * (A + 1) * c); b2 = A * ((A + 1) - s * (A - 1) * c - r); a0 = (A + 1) + s * (A - 1) * c + r; a1 = -s * 2 * ((A - 1) + s * (A + 1) * c); a2 = (A + 1) + s * (A - 1) * c - r; }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0; } };
inline float shaper(int type, float x) {
    switch (type) { case 1: return x / (1 + .35f * std::fabs(x)); case 2: return std::tanh(x); case 3: { const float y = clamp(x * .8f, -1.5f, 1.5f); return y - y * y * y * .148148f; }
        case 4: return clamp(x, -.8f, .8f) * 1.1f; case 5: { const float y = x * .5f + .5f; const float t = y - 2 * std::floor(y * .5f); return (t < 1 ? t : 2 - t) * 2 - 1; } case 6: return std::sin(x * 1.5f); case 7: return std::fabs(x) * 1.2f - .4f * std::min(1.f, std::fabs(x)); default: return x; } }
struct Fx {
    float sr = 48000, lp[2]{}, dc[2]{}, dcx[2]{}, chp = 0, php = 0, ap[2][6]{}, apfb[2]{}, dlps[2]{}, dhps[2]{}, dt = 12000, rl[8]{}, rlfo = 0, env = 0, hz[2]{}, limg = 1, lpC[2]{}; Line cho[2], dl[2], rv[8], pre, dif[4], at[2]; Biq lo, mid, hi; float eq[4]{99, 99, 99, 99}; long clock = 0; double beat = 0; long slice0 = 0; int silent = 0;
    static constexpr int RL[8] = {1433, 1601, 1867, 2053, 2251, 2399, 2617, 2797}, DF[4] = {142, 379, 107, 277};
    void prepare(double s) { sr = (float) s; const float k = sr / 48000; for (auto& l : cho) l.size((int) (sr * .06f)); for (auto& l : dl) l.size((int) (sr * 2.2f)); for (int i = 0; i < 8; ++i) rv[i].size((int) (RL[i] * k * 1.5f) + 64); pre.size((int) (sr * .1f)); for (int i = 0; i < 4; ++i) dif[i].size((int) (DF[i] * k) + 8); for (auto& l : at) l.size((int) (sr * 4)); limg = 1; for (auto& e : eq) e = 99; clear(); }
    void clear() { for (auto* l : {&cho[0], &cho[1], &dl[0], &dl[1], &pre, &dif[0], &dif[1], &dif[2], &dif[3], &at[0], &at[1]}) std::fill(l->b.begin(), l->b.end(), 0.f); for (auto& l : rv) std::fill(l.b.begin(), l.b.end(), 0.f); for (auto& r : rl) r = 0; for (int c = 0; c < 2; ++c) { lp[c] = dc[c] = dcx[c] = apfb[c] = dlps[c] = dhps[c] = hz[c] = lpC[c] = 0; for (auto& a : ap[c]) a = 0; } for (auto* q : {&lo, &mid, &hi}) for (auto& z : q->z) z[0] = z[1] = 0; env = 0; }
    void block(float* L, float* R, int n, const float* p, double bpm) {
        const float k = sr / 48000; if (eq[0] != p[eqlo]) { lo.set(1, 160, .7f, eq[0] = p[eqlo], sr); } if (eq[1] != p[eqmid] || eq[2] != p[eqmidf]) { mid.set(0, 150 * std::pow(60.f, p[eqmidf]), .8f, eq[1] = p[eqmid], sr); eq[2] = p[eqmidf]; } if (eq[3] != p[eqhi]) hi.set(2, 5200, .7f, eq[3] = p[eqhi], sr);
        const int dty = (int) p[dist]; const float drv = 1 + 24 * p[distamt] * p[distamt], comp = dty == 1 || dty == 2 || dty == 3 ? 1 / std::pow(drv, .62f) : 1 / std::pow(drv, .8f);
        const float want = sr * .012f * std::pow(110.f, p[dltime]), fb = p[dlfb] * .93f, col = p[dlcol], dampLp = 1 - std::exp(-TAU * (col < 0 ? 14000 * std::pow(.05f, -col) : 14000.f) / sr), dampHp = 1 - std::exp(-TAU * (col > 0 ? 60 * std::pow(18.f, col) : 60.f) / sr);
        const float shelf = 1 - std::exp(-TAU * 261 / sr); const float t60 = .25f * std::pow(48.f, p[rvtime]), dmp = 1 - std::exp(-TAU * (15000 * std::pow(.10f, p[rvdamp])) / sr), chInc = .06f * std::pow(80.f, p[chorate]) / sr, phInc = .03f * std::pow(200.f, p[phrate]) / sr; float g[8]; for (int i = 0; i < 8; ++i) g[i] = std::pow(.001f, RL[i] * k / sr / t60);
        static const double DIV[6] = {1, .5, .25, .125, .0625, 1. / 3}; const double spb = sr * 60 / bpm; const bool atom_ = p[atom] > .5f; const int sl = std::max(64, (int) (DIV[(int) p[atomdiv]] * spb));
        for (int i = 0; i < n; ++i) {
            float x[2] = {L[i], R[i]};
            for (int c = 0; c < 2; ++c) {
                if (dty) { const float y = shaper(dty, x[c] * drv) * comp; lp[c] += (y - lp[c]) * .8f; x[c] = lp[c]; const float d = x[c] - dcx[c] + .9985f * dc[c]; dcx[c] = x[c]; dc[c] = d; x[c] = d; }
                if (p[character] > .001f) {                            // a first-order shelf at 260 Hz; .35 is the +2.7 dB of the real one's start patch
                    lpC[c] += (x[c] - lpC[c]) * shelf; const float a = p[character], low = lpC[c] * (1.03f * a), hot = clamp((a - .35f) * 1.54f, 0, 1); x[c] += lerp(low, std::tanh(low * 1.6f) * .75f, hot); }
            }
            if (p[phmix] > .001f) { php += phInc; if (php >= 1) php -= 1; for (int c = 0; c < 2; ++c) { const float m = .5f + .5f * std::sin(TAU * (php + .17f * (float) c)), f = 220 * std::pow(18.f, m), t = std::tan(PI * f / sr), a = (t - 1) / (t + 1); float y = x[c] - apfb[c] * p[phfb] * .85f; for (auto& z : ap[c]) { const float o = a * y + z; z = y - a * o; y = o; } apfb[c] = std::tanh(y); x[c] += (y - x[c] * .2f) * p[phmix] * .8f; } }
            if (p[chomix] > .001f || silent < 1) { cho[0].push(x[0]); cho[1].push(x[1]); chp += chInc; if (chp >= 1) chp -= 1; float w[2] = {0, 0}; for (int v = 0; v < 3; ++v) { const float a = std::sin(TAU * (chp + (float) v / 3)), b = std::sin(TAU * (chp * 1.0f + (float) v / 3 + .25f)); const float base = sr * (.0075f + .0031f * (float) v), dep = sr * .0034f * p[chodepth]; w[0] += cho[0].at(base + dep * a) * .62f + cho[1].at(base * 1.13f + dep * b) * .22f; w[1] += cho[1].at(base * 1.07f - dep * a) * .62f + cho[0].at(base * 1.19f - dep * b) * .22f; }
                const float m = p[chomix]; for (int c = 0; c < 2; ++c) x[c] = x[c] * (1 - .38f * m) + w[c] * .74f * m; }
            for (int c = 0; c < 2; ++c) { if (std::fabs(p[eqlo]) > .05f) x[c] = lo.run(c, x[c]); if (std::fabs(p[eqmid]) > .05f) x[c] = mid.run(c, x[c]); if (std::fabs(p[eqhi]) > .05f) x[c] = hi.run(c, x[c]); }
            at[0].push(x[0]); at[1].push(x[1]);
            if (atom_) {                                               // every beat: the first slice is played, then thrown back in pieces
                const long bl = (long) (beat * spb), in = bl % (long) (sl), nth = bl / sl; if (nth > 0) { const int pat = (int) (nth * 5 + nth / 3) % 4; const float f = (float) in, len = (float) sl; const float pos = pat == 3 ? len - f : f; const float back = (float) bl - pos; const float ed = clamp(std::min(f, len - f) / (sr * .0015f), 0, 1), dec = pat == 2 ? 1 - f / len : 1.f; const float m = p[atommix];
                    for (int c = 0; c < 2; ++c) x[c] = lerp(x[c], at[c].at(clamp(back, 0, sr * 3.9f)) * ed * dec, m); } }
            beat += 1 / spb; if (beat >= 1) beat -= 1;
            dt += (want - dt) * .00012f / k; float d0 = dl[0].at(dt), d1 = dl[1].at(dt * .9987f); float y[2] = {d0, d1};
            for (int c = 0; c < 2; ++c) { dlps[c] += (y[c] - dlps[c]) * dampLp; dhps[c] += (dlps[c] - dhps[c]) * dampHp; y[c] = dlps[c] - dhps[c]; }
            const float mono = (x[0] + x[1]) * .5f; dl[0].push(std::tanh(mono * 1.0f + y[1] * fb)); dl[1].push(std::tanh(y[0] * std::max(fb, .75f * std::min(1.f, p[dlmix] * 8)) + x[1] * .12f));
            const float ds = p[dlmix]; x[0] += y[0] * ds * .8f; x[1] += y[1] * ds * .8f;
            pre.push(mono + (y[0] + y[1]) * ds * .3f); float z = pre.at(sr * .017f); for (int q = 0; q < 4; ++q) { const float o = dif[q].at(DF[q] * k - 1); const float v = z - .62f * o; dif[q].push(v); z = o + .62f * v; }
            rlfo += .31f / sr; if (rlfo >= 1) rlfo -= 1; float o[8], sum = 0; for (int q = 0; q < 8; ++q) { const float m = std::sin(TAU * (rlfo + q * .125f)) * 7 * k; rl[q] += (rv[q].at(RL[q] * k * 1.25f - 10 * k + m) - rl[q]) * dmp; o[q] = rl[q]; sum += o[q]; } sum *= .25f; for (int q = 0; q < 8; ++q) rv[q].push(z * .42f + (o[q] - sum) * g[q]);
            const float rs = p[rvmix]; x[0] += (o[0] - o[2] + o[4] - o[6]) * rs * .62f; x[1] += (o[1] - o[3] + o[5] - o[7]) * rs * .62f;
            for (int c = 0; c < 2; ++c) { x[c] *= p[volume] * p[volume] * 1.25f; if (!std::isfinite(x[c])) { x[0] = x[1] = 0; clear(); break; } }
            const float pk = std::max(std::fabs(x[0]), std::fabs(x[1])), tg = pk > .68f ? .68f / pk : 1.f; limg += (tg - limg) * (tg < limg ? .35f : .00006f / k); for (int c = 0; c < 2; ++c) { float v = x[c] * limg; const float a = std::fabs(v); if (a > .6f) v = std::copysign(.6f + .107f * std::tanh((a - .6f) / .107f), v); (c ? R : L)[i] = v; }
        }
    }
};
}
