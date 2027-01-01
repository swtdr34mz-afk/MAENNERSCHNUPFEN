// Distortion at twice the rate, and the curves it uses (per voice between the filters, and once more in the effects).
#pragma once
#include "Osc.h"
namespace mfs {
// The delay is the same whether it is in or out, so that turning it up never clicks. f may keep a state: it sees every half sample once, in order.
struct Drive { float x[32]{}, s[64]{}; int w = 0, v = 0; template <class F> float run(float in, float mix, F f) { static const float Q[4] = {0.617131f, -0.159080f, 0.052582f, -0.010634f}; w = (w + 1) & 31; x[w] = in; auto X = [&](int i) { return x[(w - i) & 31]; }; if (mix <= 0) return X(8);
        const float mid = Q[0] * (X(3) + X(4)) + Q[1] * (X(2) + X(5)) + Q[2] * (X(1) + X(6)) + Q[3] * (X(0) + X(7)); s[v = (v + 1) & 63] = f(X(4)); s[v = (v + 1) & 63] = f(mid); auto Y = [&](int i) { return s[(v - i) & 63]; };
        const float y = .5f * (Y(9) + Q[0] * (Y(8) + Y(10)) + Q[1] * (Y(6) + Y(12)) + Q[2] * (Y(4) + Y(14)) + Q[3] * (Y(2) + Y(16))); return lerp(X(8), y, mix); } };
// the oscillators run at twice the rate; this brings them back, with the original's soft top octave built in
struct Down { static constexpr int N = 31; float z[N * 2]{}; int w = 0; void push(float x) { w = w ? w - 1 : N - 1; z[w] = z[w + N] = x; }
    float out() const { static const float H[16] = {0.417922f, 0.299911f, 0.070517f, -0.058979f, -0.040909f, 0.010541f, 0.012040f, -0.008451f, -0.006209f, 0.007287f, 0.005829f, -0.003980f, -0.004429f, 0.002074f, 0.004206f, 0.001590f}; const float* q = z + w; float y = H[0] * q[15]; for (int i = 1; i < 16; ++i) y += H[i] * (q[15 - i] + q[15 + i]); return y; } };
// x comes in already driven
inline float curve(int type, float x) {
    switch (type) {
        case 1: return x / (1 + .45f * std::fabs(x));                                                // light: round, never flat
        case 2: { const float a = std::fabs(x); return x * (1 + .15f * a) / (1 + a * (.4f + .28f * a)) * 1.02f; }   // soft: gives way early, then folds in a little
        case 3: return std::tanh(x) * 1.12f;                                                         // medium
        case 4: { const float a = std::fabs(x); return a < .7f ? x : std::copysign(.7f + .35f * std::tanh((a - .7f) * 2.9f), x); }   // hard: straight, then a wall with a rounded foot
        case 5: return clamp(x, -1, 1);                                                               // digital
        case 6: return std::sin(x * 1.5708f);                                                        // wave shaper
        case 7: return std::fabs(x) * 1.25f;                                                          // rectifier (its DC goes behind it)
        default: return x; } }
}
