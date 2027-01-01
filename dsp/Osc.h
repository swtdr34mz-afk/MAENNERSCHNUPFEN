// Oscillators. Steps are rounded off by a polyBLEP that also serves sync; every table is band-limited per octave.
#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <complex>
#include <cstdint>
#include <memory>
#include <mutex>
#include <algorithm>
namespace mfs {
constexpr float PI = 3.14159265358979f, TAU = 2 * PI;
inline float clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
struct Rng { uint32_t s = 0x9e3779b9u; float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.f / 16777216.f); } float bi() { return uni() * 2 - 1; } };

// a small FFT, e^(+i): n a power of two
inline void fft(std::vector<std::complex<float>>& a) {
    const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) { const double w = 2 * 3.14159265358979 / (double) len; std::vector<std::complex<float>> tw(len / 2); for (size_t k = 0; k < len / 2; ++k) tw[k] = {(float) std::cos(w * (double) k), (float) std::sin(w * (double) k)};
        for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < len / 2; ++k) { const auto u = a[i + k], v = a[i + k + len / 2] * tw[k]; a[i + k] = u + v; a[i + k + len / 2] = u - v; } } }

// one wave at every octave, each level with only the partials that fit
struct Wave {
    static constexpr int TOP = 1024, LEVELS = 10;                     // level k: up to TOP/2 >> k partials
    std::vector<float> d; std::array<int, LEVELS> off{}, len{};
    static int size(int k) { const int n = 2048 >> k; return n < 256 ? 256 : n; }
    void build(const std::vector<std::complex<float>>& harm) {        // harm: partial 1..N, real part = sine, imaginary part = cosine
        int tot = 0; for (int k = 0; k < LEVELS; ++k) { off[(size_t) k] = tot; len[(size_t) k] = size(k); tot += size(k) + 1; }
        d.assign((size_t) tot, 0.f); std::vector<std::complex<float>> b;
        for (int k = 0; k < LEVELS; ++k) { const int n = len[(size_t) k], most = std::min<int>((int) harm.size(), std::max(1, TOP / 2 >> k)); b.assign((size_t) n, {}); for (int h = 1; h <= most; ++h) b[(size_t) h] = {harm[(size_t) h - 1].imag(), -harm[(size_t) h - 1].real()}; fft(b); float* o = &d[(size_t) off[(size_t) k]]; for (int i = 0; i < n; ++i) o[i] = b[(size_t) i].real(); o[n] = o[0]; } }
    float at(int k, float ph) const { const int n = len[(size_t) k]; const float x = ph * (float) n; int i = (int) x; if (i >= n) i = n - 1; const float* o = &d[(size_t) (off[(size_t) k] + i)]; return o[0] + (o[1] - o[0]) * (x - (float) i); }
};
inline int levelFor(float inc) { const float top = inc * (float) (Wave::TOP / 2) / .42f; if (top <= 1) return 0; const int k = (int) std::ceil(std::log2(top)); return k > Wave::LEVELS - 1 ? Wave::LEVELS - 1 : k; }

// All waves are computed here, from formulas of our own: the first twelve as partials, the others as drawings.
struct Bank {
    static constexpr int TABLES = 20, FRAMES = 32, SPECTRAL = 64;
    std::vector<Wave> t, sp;
    const Wave& frame(int table, int f) const { return t[(size_t) (table * FRAMES + f)]; }
    using H = std::vector<std::complex<float>>;
    static void level(H& h) { float e = 0; for (auto& a : h) e += std::norm(a); const float g = .82f / std::sqrt(e + 1e-9f); for (auto& a : h) a *= g; }   // equal loudness for every wave
    template <class F> static H drawn(F f) { H b(2048); for (int i = 0; i < 2048; ++i) b[(size_t) i] = {(float) f((double) i / 2048), 0}; fft(b); H h(512); for (int k = 1; k <= 512; ++k) h[(size_t) k - 1] = {b[(size_t) k].imag(), b[(size_t) k].real()}; level(h); return h; }
    static H partials(int tab, float x) {
        const double y = x, T2 = 2 * 3.14159265358979; auto sn = [&](double p) { return std::sin(T2 * p); };
        switch (tab) {
            case 12: return drawn([&](double p) { const double r = 1 + 7 * y * y, q = p * r; return (1 - 2 * (q - std::floor(q))) * (1 - .35 * p); });                                             // SNEEZE: a sync sweep
            case 13: return drawn([&](double p) { const double r = 1 + 15 * y; return (1 - p) * (1 - std::cos(T2 * r * p)) - .5; });                                                          // PILLS: a resonance without a filter
            case 14: return drawn([&](double p) { return sn(p + (.02 + .95 * y) * sn(p) / 1.0 * .6 + .12 * y * sn(3 * p)); });                                                                   // COUGH: FM 1:1
            case 15: return drawn([&](double p) { return sn(p + (.03 + .55 * y) * sn(2 * p)) + .35 * y * sn(2 * p + .4 * sn(7 * p)); });                                                      // WHEEZE: FM 2 and 7
            case 17: return drawn([&](double p) { static const double k[9] = {1, 2, 3, 4, 6, 8, 10, 12, 16}; double s = 0; for (int i = 0; i < 9; ++i) { const double c = std::fmin(1, std::fmax(0, y * 9 - i + 1)); s += c * sn(k[i] * p) / (1 + .25 * i); } return s; });   // MENTHOL: drawbars pulled out one by one
            case 18: return drawn([&](double p) { const double n = 64 * std::pow(.05, y), q = std::floor(p * n) / n; const double s = sn(q) + .4 * sn(2 * q); const double l = 32 * std::pow(.08, y); return std::round(s * l) / l; });     // PIXEL: ever fewer steps
            case 19: return drawn([&](double p) { const double s = sn(p) * (1 + 5 * y) + .3 * y; return std::sin(s * 1.5708); });                                                                  // TISSUE: folded
            default: break;
        }
        const int n = 512; H h((size_t) n); Rng r; r.s = 77u + (uint32_t) tab * 911u; auto bump = [](float k, float c, float w) { const float z = (k - c) / w; return std::exp(-z * z); };
        for (int i = 1; i <= n; ++i) {
            const float k = (float) i; float a = 0, b = 0; const float rnd = r.uni(), rn2 = r.uni();
            switch (tab) {
                case 0: a = i == 1 ? 1.f : std::pow(x, 1.6f) * .55f * std::pow(.62f, k - 2); break;                                         // SINE: a breath of partials
                case 1: a = bump(k, 1 + 26 * x * x, 1.2f + 5 * x) / std::sqrt(k) + (i == 1 ? .5f : 0); break;                               // FEVER: one hot band climbs
                case 2: a = (bump(k, 3 + 6 * x, 1.6f) + .8f * bump(k, 10 + 13 * std::sin(x * PI), 2.6f) + .45f * bump(k, 27 - 6 * x, 3)) + 1.1f / (k * k); break; // THROAT
                case 3: a = 1.f / k * (.5f + .5f * std::cos(TAU * k * (.04f + .46f * x))); break;                                          // COMB
                case 4: a = (i & 1) ? 1.f / k : x / k; break;                                                                               // SQUARE to SAW
                case 5: a = std::pow(rnd, 5.f) * std::exp(-k * (.16f - .13f * x)) * 3 + (i == 1 ? 1.f : 0); break;                         // GLASS
                case 6: { const float m = 9 * x; a = std::fabs(std::sin(m * k * .31f + .4f)) / std::pow(k, 1.05f); break; }                  // PHLEGM
                case 7: a = std::exp(-k * .05f) * bump(std::fmod(k + 40 * x, 9.f), 4.5f, 1.4f) + (i == 1 ? .7f : 0); break;               // BELLS
                case 8: a = 1.f / std::pow(k, 1.9f - 1.35f * x) * clamp((.12f + .8f * x - rnd) * 6 + (i < 3 ? 6.f : 0.f), 0, 1); break;     // DUST: partials wake up
                case 9: { const float w = .5f - .47f * x; a = std::sin(PI * k * w) / k; break; }                                             // NEEDLE: a pulse, thinner and thinner
                case 10: a = bump(k, 2 + 5 * x, 1.f) + bump(k, 4 + 10 * x, 1.4f) * .7f + bump(k, 8 + 20 * x, 2.f) * .5f + (i == 1 ? .4f : 0); break; // CHOIR: octaves apart
                case 16: { static const float V[5][3] = {{7, 11, 26}, {4, 17, 25}, {2.5f, 22, 30}, {4.5f, 8, 24}, {3, 6.5f, 23}}; const float q = x * 3.999f; const int j = (int) q; const float f = q - (float) j; a = .9f / std::pow(k, 1.6f); for (int m = 0; m < 3; ++m) a += bump(k, lerp(V[j][m], V[j + 1][m], f), 1.3f + .7f * (float) m) * (1.f - .28f * (float) m); break; } // GARGLE: A E I O U
                default: a = std::exp(-k * .03f) * std::pow(std::fabs(std::cos(k * 1.7f * (1 + x))), 3.f) / std::sqrt(k); break;          // SPIKES
            }
            if (tab == 8 || tab == 5 || tab == 10) { b = a * std::sin(TAU * rn2) * .6f; a *= std::cos(TAU * rn2); }
            h[(size_t) i - 1] = {a, b};
        }
        level(h); return h;
    }
    Bank() {
        t.resize(TABLES * FRAMES); for (int k = 0; k < TABLES; ++k) for (int f = 0; f < FRAMES; ++f) t[(size_t) (k * FRAMES + f)].build(partials(k, (float) f / (FRAMES - 1)));
        sp.resize(SPECTRAL);
        for (int w = 0; w < SPECTRAL; ++w) {
            H h(64); Rng r; r.s = 4001u + (uint32_t) w * 7919u; r.uni();
            if (w == 0) h[0] = {1, 0}; else if (w == 1) for (int i = 1; i <= 64; i += 2) h[(size_t) i - 1] = {((i / 2) & 1 ? -1.f : 1.f) / (float) (i * i), 0};
            else { const float tilt = .5f + 1.3f * r.uni(); const int rows = 1 + (int) (r.uni() * 4); for (int i = 1; i <= 8 + w / 2; ++i) h[(size_t) i - 1] = {(i % rows == 0 || i == 1 ? 1.f : r.uni() * .35f) / std::pow((float) i, tilt), 0}; }
            level(h); sp[(size_t) w].build(h);
        }
    }
    static std::shared_ptr<const Bank> get() { static std::mutex m; static std::weak_ptr<const Bank> w; const std::lock_guard<std::mutex> l(m); auto p = w.lock(); if (!p) { p = std::make_shared<const Bank>(); w = p; } return p; }
    float table(int tab, float x, int lev, float ph) const { const float f = clamp(x, 0, 1) * (FRAMES - 1); int i = (int) f; if (i > FRAMES - 2) i = FRAMES - 2; return lerp(frame(tab, i).at(lev, ph), frame(tab, i + 1).at(lev, ph), f - (float) i); }
};

// What a perfectly sharp step has too much of, compared with one that holds nothing above the audible band: ten samples
// (at the doubled rate) of a windowed sinc, summed up. Everything that would fold back stays more than 80 dB down.
struct StepTable {
    static constexpr int HALF = 5, TAPS = 2 * HALF, PHASES = 128; float r[PHASES + 1][TAPS];
    StepTable() {
        const int F = 64, N = TAPS * PHASES; std::vector<double> S((size_t) N + 1); double sum = 0; auto i0 = [](double x) { double a = 1, t = 1; for (int k = 1; k < 24; ++k) { t *= x / (2 * k); a += t * t; } return a; };
        auto ker = [&](double t) { const double u = t / HALF, sn = std::fabs(t) < 1e-9 ? 1 : std::sin(3.14159265358979 * t) / (3.14159265358979 * t); return std::fabs(u) >= 1 ? 0. : sn * i0(7.6 * std::sqrt(1 - u * u)) / i0(7.6); };
        for (int i = 0; i < N; ++i) { S[(size_t) i] = sum; for (int j = 0; j < F; ++j) sum += ker(-HALF + (i + (j + .5) / F) / PHASES); } S[(size_t) N] = sum;
        for (int p = 0; p <= PHASES; ++p) for (int k = 0; k < TAPS; ++k) { const int i = k * PHASES + p; r[p][k] = (float) (S[(size_t) std::min(i, N)] / sum - (k >= HALF ? 1. : 0.)); }      // from the step on, the naive one has it in full
    }
};
inline const StepTable STEPS;
// a step of height h, a fraction d (0..1] of a sample ago
struct Blep { float q[StepTable::TAPS]{}; int at = 0; void step(float h, float d) { const float f = d * StepTable::PHASES; int p = (int) f; if (p >= StepTable::PHASES) p = StepTable::PHASES - 1; const float m = f - (float) p; const float *a = STEPS.r[p], *b = STEPS.r[p + 1]; for (int k = 0; k < StepTable::TAPS; ++k) { int i = at + k; if (i >= StepTable::TAPS) i -= StepTable::TAPS; q[i] += h * (a[k] + (b[k] - a[k]) * m); } } float take() { const float o = q[at]; q[at] = 0; if (++at == StepTable::TAPS) at = 0; return o; } };
// returns the signal five samples late, so that the correction can reach back
struct Smooth { float z[StepTable::HALF]{}; int at = 0; float run(float naive, Blep& b) { const float o = z[at] + b.take(); z[at] = naive; if (++at == StepTable::HALF) at = 0; return o; } };

struct Osc {
    float ph = 0; Smooth sm; Blep bl; float sph[9]{}, subph[9]{}; float gph = 0, wWas = -1, fmWas = 0;
    // free-running like an analogue one, or (at >= 0) always from the same point, so that every note hits the same
    void start(Rng& r, float at = -1) { ph = at < 0 ? r.uni() : at; for (int i = 0; i < 9; ++i) { const float g = at + (float) i * .6180f * at; sph[i] = at < 0 ? r.uni() : g - std::floor(g); subph[i] = at < 0 ? r.uni() : sph[i]; } gph = at < 0 ? r.uni() : ph * .5f; sm = {}; bl = {}; wWas = -1; }
    float wrapped = -1;                                                // how long ago (in samples) this cycle began, or -1

    // shape below the middle: spectral wave into saw; above: saw into pulse
    static float saw(float p) { return 1 - 2 * p; }
    // FM bends the speed, not the phase: with osc 1's triangle as the source (fastest at osc 1's own edge) the pitch stays where it is
    float classic(const Bank& b, float inc, float shape, float wave, float fm, float syncAgo) {
        const float toPulse = clamp(shape * 2 - 1, 0, 1), toSpec = clamp(1 - shape * 2, 0, 1), wTo = std::max(.5f - .5f * wave, .0004f), gs = (1 - toPulse) * (1 - toSpec), gp = toPulse; if (wWas < 0) { wWas = wTo; fmWas = fm; } const float w = wWas + (wTo - wWas) * .08f;      // (half a cycle at 0, nothing left at 127; it moves smoothly, and the pulse stays centred however thin it is)
        auto fr = [](float x) { return x - std::floor(x); }; auto val = [&](float u, float pw) { const float p = fr(u); return gs * saw(p) + gp * ((p < pw ? 1.f : -1.f) + 1 - 2 * pw); };
        const float way = inc * (1 + .5f * (fm + fmWas)); auto spec = [&](float u) { const float q = fr(u), f = wave * (Bank::SPECTRAL - 1); int i = (int) f; if (i > Bank::SPECTRAL - 2) i = Bank::SPECTRAL - 2; const int l = levelFor(std::max(inc, std::fabs(way))); return toSpec * lerp(b.sp[(size_t) i].at(l, q), b.sp[(size_t) i + 1].at(l, q), f - (float) i) * 1.25f; };
        // the phase (it may run backwards) goes from u0 to u1 while the pulse's edge goes from w0 to w1:
        // every edge that is met on the way, in whichever direction, is rounded where it lies between two samples
        auto travel = [&](float u0, float w0, float u1, float w1, float len, float end) {
            auto cross = [&](float r0, float r1, float h) { const float a = std::floor(r0), z = std::floor(r1); if (a == z) return; const float dir = z > a ? 1.f : -1.f; int guard = 8; for (float c = dir > 0 ? a + 1 : a; (dir > 0 ? c <= z : c > z) && guard-- > 0; c += dir) bl.step(h * dir, clamp(end + (r1 - c) / (r1 - r0) * len, 1e-4f, 1)); };
            if (gs + gp > 0) cross(u0, u1, 2 * (gs + gp)); if (gp > 0) cross(u0 - w0, u1 - w1, -2 * gp); };
        const float before = ph; wrapped = -1;
        if (syncAgo >= 0) {                                            // the master restarts us part-way through this sample
            const float t = 1 - syncAgo, wT = lerp(wWas, w, t), uT = before + way * t; travel(before, wWas, uT, wT, t, syncAgo);
            bl.step(val(0, wT) - val(uT, wT) + (toSpec > 0 ? spec(0) - spec(uT) : 0), std::max(syncAgo, 1e-4f)); ph = syncAgo * inc * (1 + fm); travel(0, wT, ph, w, syncAgo, 0); wrapped = syncAgo;
        } else { travel(before, wWas, before + way, w, 1, 0); ph = before + way; if (ph >= 1 || ph < 0) { ph -= std::floor(ph); wrapped = clamp(ph / inc, 0, 1); } }
        wWas = w; fmWas = fm; float x = val(ph, w); if (toSpec > 0) x += spec(ph);
        return sm.run(x, bl);
    }
    // 1 to 9 saws, all equally loud. Measured on a real one: the first pair sits 2, 6.3, 20 and 62 cents out at spread 32, 64, 96
    // and 127, an even exponential. Where the further pairs sit is still an estimate.
    // sync > 1: every saw runs that much faster than its own silent master, which restarts it (HyperSync)
    float hyper(float inc, float density, float spread, float sub, float sync) {
        static const float fan[9] = {0, -1.f, 1.f, -.52f, .47f, -.77f, .81f, -.27f, .24f};
        const float n = 1 + 8 * density, det = .0365f * std::exp(-4.6f * (1 - spread)), S = 1 - sub; float a = 0, s = 0, e = 0; wrapped = -1; sync = std::min(sync, .45f / inc);
        for (int i = 0; i < 9; ++i) {
            const float g = clamp(n - (float) i, 0, 1); if (g <= 0) break;
            const float d = inc * (1 + fan[i] * det), old = sph[i]; sph[i] += d; const bool w = sph[i] >= 1; float ago = 0; if (w) { sph[i] -= 1; ago = clamp(sph[i] / d, 0, 1); if (!i) wrapped = ago; }
            if (sync <= 1.0005f) { if (w) bl.step(2 * g * S, ago); a += saw(sph[i]) * g; }
            else { const float r = sync, d2 = d * r; auto fr = [](float x) { return x - std::floor(x); };
                if (w) { const float end = fr(r - 1e-5f), pre = (1 - old) * r; if (end < pre) bl.step(2 * g * S, clamp(ago + end / d2, 0, 1)); bl.step(2 * end * g * S, ago); }
                else { const float now = fr(sph[i] * r); if (now < d2) bl.step(2 * g * S, clamp(now / d2, 0, 1)); }
                a += saw(fr(sph[i] * r)) * g; }
            if (sub > 0) { const float h = d * .5f; float& q = subph[i]; const float o = q; q += h; if (q >= 1) { q -= 1; bl.step(1.6f * g * sub, clamp(q / h, 0, 1)); } if (q >= .5f && o < .5f) bl.step(-1.6f * g * sub, clamp((q - .5f) / h, 0, 1)); s += (q < .5f ? .8f : -.8f) * g; }
            e += g * g;
        }
        ph = sph[0]; return sm.run(a * S + s * sub, bl) / std::sqrt(e); }
    // a wavetable; warp bends time inside the cycle, the wave's own pulse width
    float wave(const Bank& b, float inc, int tab, float idx, float warp, float fm) {
        ph += inc; wrapped = -1; if (ph >= 1) { ph -= 1; wrapped = clamp(ph / inc, 0, 1); } float q = ph + fm; q -= std::floor(q); const float w = .5f - .44f * warp; q = q < w ? q * .5f / w : .5f + (q - w) * .5f / (1 - w); return b.table(tab, idx, levelFor(inc * (1 + std::fabs(fm) * 4) * .5f / w), q) * 1.1f; }
    // two overlapping windows, each two cycles long: the wave inside runs at its own speed, the pitch stays
    float grain(const Bank& b, float inc, int tab, float idx, float ratio, float fm) {
        gph += inc * .5f; ph += inc; wrapped = -1; if (ph >= 1) { ph -= 1; wrapped = clamp(ph / inc, 0, 1); } if (gph >= 1) gph -= 1; const int L = levelFor(inc * std::max(1.f, ratio)); float y = 0;
        for (int k = 0; k < 2; ++k) { float g = gph + .5f * (float) k; if (g >= 1) g -= 1; float q = (g - .5f) * 2 * ratio + fm; q -= std::floor(q); const float c = std::sin(PI * g); y += c * c * b.table(tab, idx, L, q); }
        return y * 1.2f; }
    // one burst per cycle that rings out: the ring sits still while the pitch moves
    float formant(const Bank& b, float inc, int tab, float idx, float hz, float sr, float fm) {
        gph += inc * .5f; ph += inc; wrapped = -1; if (ph >= 1) { ph -= 1; wrapped = clamp(ph / inc, 0, 1); } if (gph >= 1) gph -= 1; const float f = hz / sr; const int L = levelFor(std::max(f, inc)); float y = 0;
        for (int k = 0; k < 2; ++k) { float g = gph + .5f * (float) k; if (g >= 1) g -= 1; const float t = g * 2 / inc; float q = t * f + fm; q -= std::floor(q); const float at = std::min(1.f, g * 14), rel = 1 - g; y += at * at * (3 - 2 * at) * rel * rel * b.table(tab, idx, L, q); }
        return y * 1.7f; }
};
}
