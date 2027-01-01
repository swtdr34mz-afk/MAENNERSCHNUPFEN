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
    // 1 poly: single notes, then chords
    { const int s[6] = {69, 72, 76, 79, 76, 72}; for (int i = 0; i < 6; ++i) n(e, i * .5, .35, s[i], .55f + .07f * (float) i); const int ch[4][4] = {{57, 64, 67, 72}, {53, 60, 64, 69}, {48, 60, 64, 67}, {55, 59, 62, 69}}; for (int k = 0; k < 4; ++k) for (double h : {0., 1.5, 2.5}) for (int q = 0; q < 4; ++q) n(e, 4 + k * 4 + h, h > 0 ? .4 : 1.2, ch[k][q], h > 0 ? .6f : .9f); } play(1, e, 14, 104, o); e.clear();
    // 2 pad: chords bound to each other
    { const int ch[4][5] = {{45, 57, 64, 67, 71}, {41, 57, 60, 64, 69}, {36, 55, 60, 64, 71}, {43, 55, 59, 62, 69}}; for (int k = 0; k < 4; ++k) for (int q = 0; q < 5; ++q) n(e, k * 6 + q * .08, k == 3 ? 7 : 6.15, ch[k][q], .72f); } play(2, e, 21, 80, o); e.clear();
    // 3 brass: a call, then the whole section
    { const int s[5] = {58, 65, 70, 69, 65}; for (int i = 0; i < 5; ++i) n(e, i, i == 4 ? 1.8 : .8, s[i], .9f); const int ch[3][4] = {{46, 58, 62, 65}, {51, 58, 63, 67}, {53, 60, 65, 69}}; for (int k = 0; k < 3; ++k) for (int q = 0; q < 4; ++q) n(e, 7 + k * 2.5, k == 2 ? 3 : 2.2, ch[k][q], .88f); } play(3, e, 17, 96, o);
    FILE* f = fopen(c > 1 ? a[1] : "demo.wav", "wb"); const uint32_t bytes = (uint32_t) o.size() * 3, rate = 48000, by = rate * 6, fl = 16, tot = 36 + bytes; const uint16_t pcm = 1, chn = 2, al = 6, bits = 24; fwrite("RIFF", 1, 4, f); fwrite(&tot, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fl, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&chn, 2, 1, f); fwrite(&rate, 4, 1, f); fwrite(&by, 4, 1, f); fwrite(&al, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
    for (float x : o) { const int v = (int) (clamp(x, -1, 1) * 8388607.f); const unsigned char q[3] = {(unsigned char) v, (unsigned char) (v >> 8), (unsigned char) (v >> 16)}; fwrite(q, 1, 3, f); } fclose(f); }
