// MÄNNERSCHNUPFEN: the voices. No JUCE in here.
#pragma once
#include "Params.h"
#include "Fx.h"
namespace mfs {
struct Env { int st = 0; float v = 0; void on() { st = 1; } void off() { if (st) st = 4; }
    float run(float a, float dc, float s, float sl, float rc) { switch (st) { case 1: v += a * (1.25f - .45f * v); if (v >= 1) { v = 1; st = 2; } break; case 2: v += (s - v) * dc; if (std::fabs(v - s) < .0015f) st = 3; break; case 3: if (sl) v = clamp(v + sl, 0, 1); else v += (s - v) * .002f; break; case 4: v += (-.0006f - v) * rc; if (v <= 0) { v = 0; st = 0; } break; default: break; } return v; } };
struct Svf { float a = 0, b = 0; float run(float x, float g, float k, int mode) { const float d = 1 / (1 + g * (g + k)), hp = (x - (g + k) * a - b) * d, bp = g * hp + a, lo = g * bp + b; a = 2 * bp - a; b = 2 * lo - b; a = a / (1 + .012f * a * a); return mode == 0 ? lo : mode == 1 ? hp : mode == 2 ? bp * (.35f + k * .65f) : lo + hp; } };
struct Ladder { float s[4]{}, y = 0; float run(float x, float g, float k, int poles) { const float G = g / (1 + g), i = 1 / (1 + g); float S = 0, m = 1; for (int n = 3; n >= 0; --n) { S += s[n] * i * m; m *= G; } const float u = std::tanh(((x * (1 + .5f * k)) - k * S) / (1 + k * m)); float v = u, o = 0; for (int n = 0; n < 4; ++n) { const float d = (v - s[n]) * G; v = d + s[n]; s[n] = v + d; if (n == poles - 1) o = v; } return o; } };
struct Lfo { float ph = 0, a = 0, b = 0, out = 0; bool done = false; float run(float inc, int shape, bool env, Rng& r); void start(Rng& r, bool env) { ph = env ? 0 : ph; a = r.bi(); b = r.bi(); done = false; } };
struct Voice { int note = -1, born = 0; bool gate = false, sustained = false; float vel = 0, cur = 60, glide = 60, rnd = 0, pan = 0, det = 0, uph = 0, bend = 0, press = 0, slide = 0; int chan = 0; Osc o1, o2, o3; float subp = 0; Smooth subs; Blep subb; Svf f[2][3]; Ladder lad; Env fe, ae; Lfo l1, l2; float pk = 0, fade = 0, nz = 0, gL = 0, gR = 0, c1 = 60, c2 = 60; bool fresh = true; };
class Engine {
public:
    static constexpr int VOICES = 32;
    Engine(); void prepare(double sr, int block); void reset();
    void set(int id, float v) { target[id] = clamp(v, INFO[id].lo, INFO[id].hi); } float get(int id) const { return target[id]; } void init() { for (int i = 0; i < NPARAM; ++i) target[i] = p[i] = INFO[i].def; }
    void noteOn(int note, float vel, int chan = 0); void noteOff(int note, int chan = 0); void allOff(); void bend(float x, int chan = 0); void pressure(float x, int chan = 0); void wheel(float x) { mw = x; } void pedal(bool on);
    void process(float* L, float* R, int n, double bpm = 120); int active() const; float p[NPARAM]{}; float lfoOut[3]{};
private:
    std::shared_ptr<const Bank> bank; float target[NPARAM]{}; Voice v[VOICES]; Fx fx; double sr = 48000; int count = 0; float mw = 0; bool ped = false; Rng rng; Lfo l3, g1, g2; float dec[2][24]{}; int idle = 0; std::vector<float> hl, hr;
    std::vector<int> held; std::vector<float> heldV; int arpPos = 0, arpDir = 1, arpNote = -1; double arpClock = 0; bool arpWas = false; float last = 60;
    void start(int note, float vel, int chan, bool legato); void stop(int note, int chan); void arpTick(int n, double bpm); void render(Voice& q, float* L, float* R, int n);
};
}
