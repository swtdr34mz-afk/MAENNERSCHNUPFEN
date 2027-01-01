// MÄNNERSCHNUPFEN: the voices. No JUCE in here.
#pragma once
#include "Params.h"
#include "Fx.h"
namespace mfs {
// straight attack, exponential fall; the sustain can lean up or down
struct Env { int st = 0; float v = 0; void on() { st = 1; } void off() { if (st) st = 4; }
    float run(float a, float dc, float s, float sl, float rc) { switch (st) { case 1: v += a; if (v >= 1) { v = 1; st = 2; } break; case 2: v += (s - v) * dc; if (std::fabs(v - s) < .006f) st = 3; break; case 3: if (sl != 0) v = clamp(v + sl, 0, 1); else v += (s - v) * .002f; break; case 4: v += (-.0006f - v) * rc; if (v <= 0) { v = 0; st = 0; } break; default: break; } return v; } };
// two-pole state variable filter; two of them in a row are, to 0.02 dB, what a real one measures
struct Svf { float a = 0, b = 0; float run(float x, float g, float k, int mode, float soft) { const float d = 1 / (1 + g * (g + k)), hp = (x - (g + k) * a - b) * d, bp = g * hp + a, lo = g * bp + b; a = 2 * bp - a; b = 2 * lo - b; if (soft > 0) a /= 1 + soft * a * a; return mode == 0 ? lo : mode == 1 ? hp : mode == 2 ? bp * std::sqrt(k) : lo + hp; } };
// the analog modes: a four-pole ladder without a delay in its loop, tapped at any pole; sings by itself at full resonance
struct Ladder { float s[4]{}; float run(float x, float g, float k, int poles) { const float G = g / (1 + g), i = 1 / (1 + g); float S = 0, m = 1; for (int n = 3; n >= 0; --n) { S += s[n] * i * m; m *= G; } const float u = std::tanh((x * (1 + .55f * k) - k * S) / (1 + k * m)); float v = u, o = 0; for (int n = 0; n < 4; ++n) { const float d = (v - s[n]) * G; v = d + s[n]; s[n] = v + d; if (n == poles - 1) o = v; } return o; } };
struct Lfo { float ph = 0, a = 0, b = 0, out = 0; bool done = false; float run(float inc, int shape, float cont, bool env, Rng& r); };
struct Voice { int note = -1, chan = 0, born = 0, part = 0; bool gate = false, sustained = false, dying = false, fresh = true, arp = false; float vel = 0, glide = 60, rnd = 0, pan = 0, uni = 0, off = 0, bend = 0, press = 0, slide = 0, age = 0, nz = 0, gL = 0, gR = 0, c1 = 60, c2 = 60, snap = 0, body = 0, sh = 0, shn = 0, fz = 0, dcx = 0, dcy = 0; int hold = 0; Osc o1, o2, o3; float subp = 0; Smooth subs; Blep subb; Down da, db; Svf f[2][2]; Ladder lad; Drive drv; Env fe, ae; Lfo l1, l2; };
class Engine {
public:
    static constexpr int VOICES = 32, POOL = 44;                       // a few more than can sound, so that a stolen voice can fade
    Engine(); void prepare(double sr, int block); void reset();
    void set(int id, float v) { target[id] = clamp(v, INFO[id].lo, INFO[id].hi); } float get(int id) const { return target[id]; } void init() { for (int i = 0; i < NPARAM; ++i) target[i] = aim[i] = p[i] = INFO[i].def; }
    void noteOn(int note, float vel, int chan = 0); void noteOff(int note, int chan = 0); void allOff(); void panic(); void pedal(bool on);
    void bend(float x, int chan = 0) { cb[chan & 15] = x; } void pressure(float x, int chan = 0) { cp[chan & 15] = x; } void slide(float x, int chan = 0) { cs[chan & 15] = x; } void wheel(float x) { mw = x; } void mpe(bool on) { mpe_ = on; }
    void process(float* L, float* R, int n, double bpm = 120, double ppq = -1);   // ppq < 0: nothing is running
    int active() const; float p[NPARAM]{}, lfoOut[3]{}; bool arpBeat = false;
private:
    std::shared_ptr<const Bank> bank; float target[NPARAM]{}, aim[NPARAM]{}; Voice v[POOL]; Fx fx; double sr = 48000; int count = 0, idle = 0; float mw = 0, mwS = 0, tune = 0, cb[16]{}, cp[16]{}, cs[16]{}; bool ped = false, mpe_ = false; Rng rng; Lfo l3, g1, g2; double tempo_ = 120;
    struct Key { int note, chan; float vel; long long first, again; bool latched; }; std::vector<Key> keys;      // what is held (latched: by HOLD), the last one played at the end
    long long clock = 0, emptySince = -(1LL << 40); int rampLeft = 0; float dip = 1, dipWas = 1; bool flip = false, wasEmpty = true; int arpPos = 0; std::vector<int> arpNow, chord; double arpClock = 0; long arpStep = -1; bool arpWas = false, arping = false; float last = 60;
    void start(int note, float vel, int chan, bool legato, bool back = false); void release(Voice& q); void reconcile(); bool switched() const; Key* find(int note, int chan); void stop(int note, int chan); void arpTick(int n, double bpm, double ppq); void render(Voice& q, float* L, float* R, int n);
};
}
