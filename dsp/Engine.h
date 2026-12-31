// MÄNNERSCHNUPFEN: the voices. No JUCE in here.
#pragma once
#include "Params.h"
#include "Fx.h"
namespace mfs {
struct Env { int st = 0; float v = 0; void on() { st = 1; } void off() { if (st) st = 4; }
    float run(float a, float dc, float s, float sl, float rc) { switch (st) { case 1: v += a * (1.25f - .45f * v); if (v >= 1) { v = 1; st = 2; } break; case 2: v += (s - v) * dc; if (std::fabs(v - s) < .0015f) st = 3; break; case 3: if (sl) v = clamp(v + sl, 0, 1); else v += (s - v) * .002f; break; case 4: v += (-.0006f - v) * rc; if (v <= 0) { v = 0; st = 0; } break; default: break; } return v; } };
// two-pole state variable filter; two of them in a row are, to 0.02 dB, what a real one measures
struct Svf { float a = 0, b = 0; float run(float x, float g, float k, int mode, float soft) { const float d = 1 / (1 + g * (g + k)), hp = (x - (g + k) * a - b) * d, bp = g * hp + a, lo = g * bp + b; a = 2 * bp - a; b = 2 * lo - b; if (soft > 0) a /= 1 + soft * a * a; return mode == 0 ? lo : mode == 1 ? hp : mode == 2 ? bp * k : lo + hp; } };
// the oscillators run at twice the rate; this brings them back, with the original's soft top octave built in
struct Down { static constexpr int N = 31; float z[N * 2]{}; int w = 0; void push(float x) { w = w ? w - 1 : N - 1; z[w] = z[w + N] = x; }
    float out() const { static const float H[16] = {0.417922f, 0.299911f, 0.070517f, -0.058979f, -0.040909f, 0.010541f, 0.012040f, -0.008451f, -0.006209f, 0.007287f, 0.005829f, -0.003980f, -0.004429f, 0.002074f, 0.004206f, 0.001590f}; const float* q = z + w; float y = H[0] * q[15]; for (int i = 1; i < 16; ++i) y += H[i] * (q[15 - i] + q[15 + i]); return y; } };
// distortion at twice the rate. The delay is the same whether it is in or out, so that turning it up never clicks.
struct Drive { float x[32]{}, s[64]{}; int w = 0, v = 0; template <class F> float run(float in, float mix, F f) { static const float Q[4] = {0.617131f, -0.159080f, 0.052582f, -0.010634f}; w = (w + 1) & 31; x[w] = in; auto X = [&](int i) { return x[(w - i) & 31]; }; if (mix <= 0) return X(8);
        const float mid = Q[0] * (X(3) + X(4)) + Q[1] * (X(2) + X(5)) + Q[2] * (X(1) + X(6)) + Q[3] * (X(0) + X(7)); s[v = (v + 1) & 63] = f(X(4)); s[v = (v + 1) & 63] = f(mid); auto Y = [&](int i) { return s[(v - i) & 63]; };
        const float y = .5f * (Y(9) + Q[0] * (Y(8) + Y(10)) + Q[1] * (Y(6) + Y(12)) + Q[2] * (Y(4) + Y(14)) + Q[3] * (Y(2) + Y(16))); return lerp(X(8), y, mix); } };
struct Ladder { float s[4]{}, y = 0; float run(float x, float g, float k, int poles) { const float G = g / (1 + g), i = 1 / (1 + g); float S = 0, m = 1; for (int n = 3; n >= 0; --n) { S += s[n] * i * m; m *= G; } const float u = std::tanh(((x * (1 + .5f * k)) - k * S) / (1 + k * m)); float v = u, o = 0; for (int n = 0; n < 4; ++n) { const float d = (v - s[n]) * G; v = d + s[n]; s[n] = v + d; if (n == poles - 1) o = v; } return o; } };
struct Lfo { float ph = 0, a = 0, b = 0, out = 0; bool done = false; float run(float inc, int shape, bool env, Rng& r); void start(Rng& r, bool env) { ph = env ? 0 : ph; a = r.bi(); b = r.bi(); done = false; } };
struct Voice { int note = -1, born = 0; bool gate = false, sustained = false; float vel = 0, cur = 60, glide = 60, rnd = 0, pan = 0, det = 0, uph = 0, bend = 0, press = 0, slide = 0; int chan = 0; Osc o1, o2, o3; float subp = 0; Smooth subs; Blep subb; Svf f[2][3]; Ladder lad; Down da, db; Drive drv; Env fe, ae; Lfo l1, l2; float pk = 0, fade = 0, nz = 0, gL = 0, gR = 0, c1 = 60, c2 = 60; bool fresh = true; };
class Engine {
public:
    static constexpr int VOICES = 32;
    Engine(); void prepare(double sr, int block); void reset();
    void set(int id, float v) { target[id] = clamp(v, INFO[id].lo, INFO[id].hi); } float get(int id) const { return target[id]; } void init() { for (int i = 0; i < NPARAM; ++i) target[i] = p[i] = INFO[i].def; }
    void noteOn(int note, float vel, int chan = 0); void noteOff(int note, int chan = 0); void allOff(); void bend(float x, int chan = 0); void pressure(float x, int chan = 0); void wheel(float x) { mw = x; } void pedal(bool on);
    void process(float* L, float* R, int n, double bpm = 120); int active() const; float p[NPARAM]{}; float lfoOut[3]{};
private:
    std::shared_ptr<const Bank> bank; float target[NPARAM]{}; Voice v[VOICES]; Fx fx; double sr = 48000; int count = 0; float mw = 0, tune = 0; bool ped = false; Rng rng; Lfo l3, g1, g2; int idle = 0;
    std::vector<int> held; std::vector<float> heldV; int arpPos = 0, arpDir = 1, arpNote = -1; double arpClock = 0; bool arpWas = false; float last = 60;
    void start(int note, float vel, int chan, bool legato); void stop(int note, int chan); void arpTick(int n, double bpm); void render(Voice& q, float* L, float* R, int n);
};
}
