// Plays the three SIGNATURE sounds into one WAV:  demo out.wav
#include "../../dsp/Engine.h"
#include <cstdio>
#include <algorithm>
#include "../../dsp/Presets.h"
using namespace mfs;
struct Ev { double t; int n; float v; }; using L = std::vector<Ev>;
static void n(L& e, double t, double d, int k, float v) { e.push_back({t, k, v}); e.push_back({t + d, k, 0}); }
static void play(int f, L e, double len, double bpm, std::vector<float>& o) {
    Engine g; g.init(); for (auto& x : factory()[(size_t) f].set) g.set(x.id, x.v); g.reset(); std::stable_sort(e.begin(), e.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; }); size_t k = 0; float l[32], r[32]; const double b = 60 / bpm;
    for (long i = 0; i < (long) (len * 48000); i += 32) { while (k < e.size() && e[k].t * b * 48000 <= (double) i) { if (e[k].v > 0) g.noteOn(e[k].n, e[k].v); else g.noteOff(e[k].n); ++k; } g.process(l, r, 32, bpm); for (int j = 0; j < 32; ++j) { o.push_back(l[j]); o.push_back(r[j]); } } }
int main(int c, char** a) {
    auto keep = Bank::get(); std::vector<float> o; L e;
    // 1 bass: single notes first, then bound ones that slide
    for (int i = 0; i < 2; ++i) { const double t = i * 4; const int R = i ? 29 : 33; n(e, t, .4, R, .95f); n(e, t + .75, .2, R, .6f); n(e, t + 1.5, .4, R + 12, .8f); n(e, t + 2, .4, R, .9f); n(e, t + 2.75, .2, R + 7, .7f); n(e, t + 3.25, .5, R + 10, .85f); }
    { const int s[8] = {33, 45, 43, 40, 36, 48, 47, 40}; for (int i = 0; i < 8; ++i) n(e, 8 + i, i == 7 ? 1.4 : 1.12, s[i], .85f); } play(1, e, 10.5, 104, o); e.clear();
    // 2 poly: single notes, then chords
    { const int s[6] = {69, 72, 76, 79, 76, 72}; for (int i = 0; i < 6; ++i) n(e, i * .5, .35, s[i], .55f + .07f * (float) i); const int ch[4][4] = {{57, 64, 67, 72}, {53, 60, 64, 69}, {48, 60, 64, 67}, {55, 59, 62, 69}}; for (int k = 0; k < 4; ++k) for (double h : {0., 1.5, 2.5}) for (int q = 0; q < 4; ++q) n(e, 4 + k * 4 + h, h > 0 ? .4 : 1.2, ch[k][q], h > 0 ? .6f : .9f); } play(2, e, 14, 104, o); e.clear();
    // 3 pad: chords bound to each other
    { const int ch[4][5] = {{45, 57, 64, 67, 71}, {41, 57, 60, 64, 69}, {36, 55, 60, 64, 71}, {43, 55, 59, 62, 69}}; for (int k = 0; k < 4; ++k) for (int q = 0; q < 5; ++q) n(e, k * 6 + q * .08, k == 3 ? 7 : 6.15, ch[k][q], .72f); } play(3, e, 21, 80, o);
    FILE* f = fopen(c > 1 ? a[1] : "demo.wav", "wb"); const uint32_t bytes = (uint32_t) o.size() * 3, rate = 48000, by = rate * 6, fl = 16, tot = 36 + bytes; const uint16_t pcm = 1, chn = 2, al = 6, bits = 24; fwrite("RIFF", 1, 4, f); fwrite(&tot, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fl, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&chn, 2, 1, f); fwrite(&rate, 4, 1, f); fwrite(&by, 4, 1, f); fwrite(&al, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
    for (float x : o) { const int v = (int) (clamp(x, -1, 1) * 8388607.f); const unsigned char q[3] = {(unsigned char) v, (unsigned char) (v >> 8), (unsigned char) (v >> 16)}; fwrite(q, 1, 3, f); } fclose(f); }
