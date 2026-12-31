// Oscillators. Steps are rounded off by a polyBLEP that also serves sync; every table is band-limited per octave.
#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <complex>
#include <cstdint>
#include <memory>
namespace mfs {
constexpr float PI = 3.14159265358979f, TAU = 2 * PI;
inline float clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
struct Rng { uint32_t s = 0x9e3779b9u; float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) * (1.f / 16777216.f); } float bi() { return uni() * 2 - 1; } };

// one wave at every octave, each level with only the partials that fit
struct Wave {
    static constexpr int TOP = 1024, LEVELS = 10;                     // level k: up to TOP/2 >> k partials
    std::vector<float> d; std::array<int, LEVELS> off{}, len{};
    static int size(int k) { int n = 2048 >> k; return n < 256 ? 256 : n; }
    // harm: complex amplitude of partial 1..N
    void build(const std::vector<std::complex<float>>& harm) {
        int tot = 0; for (int k = 0; k < LEVELS; ++k) { off[(size_t) k] = tot; len[(size_t) k] = size(k); tot += size(k) + 1; }
        d.assign((size_t) tot, 0.f);
        for (int k = 0; k < LEVELS; ++k) {
            const int n = len[(size_t) k], most = std::min<int>((int) harm.size(), TOP / 2 >> k); float* o = &d[(size_t) off[(size_t) k]];
            for (int h = 1; h <= most; ++h) {
                const auto a = harm[(size_t) h - 1]; if (std::norm(a) < 1e-12f) continue;
                const double w = 2 * 3.14159265358979 * h / n; double c = 1, s = 0; const double cw = std::cos(w), sw = std::sin(w);
                for (int i = 0; i < n; ++i) { o[i] += (float) (a.real() * s + a.imag() * c); const double c2 = c * cw - s * sw; s = s * cw + c * sw; c = c2; }
            }
            o[n] = o[0];
        }
    }
    float at(int k, float ph) const { const int n = len[(size_t) k]; const float x = ph * (float) n; int i = (int) x; if (i >= n) i = n - 1; const float* o = &d[(size_t) (off[(size_t) k] + i)]; return o[0] + (o[1] - o[0]) * (x - (float) i); }
};
inline int levelFor(float inc) { const float top = inc * (float) (Wave::TOP / 2) / .42f; if (top <= 1) return 0; const int k = (int) std::ceil(std::log2(top)); return k > Wave::LEVELS - 1 ? Wave::LEVELS - 1 : k; }

// All waves are computed here, from formulas of our own.
struct Bank {
    static constexpr int TABLES = 12, FRAMES = 32, SPECTRAL = 64;
    std::vector<Wave> t, sp;
    const Wave& frame(int table, int f) const { return t[(size_t) (table * FRAMES + f)]; }
    using H = std::vector<std::complex<float>>;
    static void level(H& h) {                                         // equal loudness for every wave
        float e = 0; for (auto& a : h) e += std::norm(a); const float g = .82f / std::sqrt(e + 1e-9f); for (auto& a : h) a *= g; }
    static H partials(int tab, float x, int n = 512) {
        H h((size_t) n); Rng r; r.s = 77u + (uint32_t) tab * 911u;
        auto bump = [](float k, float c, float w) { const float z = (k - c) / w; return std::exp(-z * z); };
        for (int i = 1; i <= n; ++i) {
            const float k = (float) i; float a = 0, b = 0; const float rnd = r.uni(), rn2 = r.uni();
            switch (tab) {
                case 0: a = i == 1 ? 1.f : 0.f; if (i > 1) a = std::pow(x, 1.6f) * .55f * std::pow(.62f, k - 2); break;                    // SINE: a breath of partials
                case 1: a = bump(k, 1 + 26 * x * x, 1.2f + 5 * x) / std::sqrt(k) + (i == 1 ? .5f : 0); break;                               // FEVER: one hot band climbs
                case 2: a = (bump(k, 3 + 6 * x, 1.6f) + .8f * bump(k, 10 + 13 * std::sin(x * PI), 2.6f) + .45f * bump(k, 27 - 6 * x, 3)) + 1.1f / (k * k); break; // AAH: a throat
                case 3: a = 1.f / k * (.5f + .5f * std::cos(TAU * k * (.04f + .46f * x))); break;                                          // COMB
                case 4: a = (i & 1) ? 1.f / k : x / k; break;                                                                               // SQUARE to SAW
                case 5: a = std::pow(rnd, 5.f) * std::exp(-k * (.16f - .13f * x)) * 3 + (i == 1 ? 1.f : 0); break;                         // GLASS
                case 6: { const float m = 9 * x; a = std::fabs(std::sin(m * k * .31f + .4f)) / std::pow(k, 1.05f); break; }                  // PHLEGM: folds
                case 7: a = std::exp(-k * .05f) * bump(std::fmod(k + 40 * x, 9.f), 4.5f, 1.4f) + (i == 1 ? .7f : 0); break;               // BELL ROWS
                case 8: a = 1.f / std::pow(k, 1.9f - 1.35f * x) * (rnd < .12f + .8f * x || i < 3 ? 1.f : 0.f); break;                      // DUST: partials wake up
                case 9: { const float w = .5f - .47f * x; a = std::sin(PI * k * w) / k; break; }                                             // PULSE: to a needle
                case 10: a = bump(k, 2 + 5 * x, 1.f) + bump(k, 4 + 10 * x, 1.4f) * .7f + bump(k, 8 + 20 * x, 2.f) * .5f + (i == 1 ? .4f : 0); break; // CHOIR: octaves apart
                default: a = std::exp(-k * .03f) * std::pow(std::fabs(std::cos(k * 1.7f * (1 + x))), 3.f) / std::sqrt(k); break;          // NEEDLES
            }
            if (tab == 8 || tab == 5) { b = a * std::sin(TAU * rn2) * .6f; a *= std::cos(TAU * rn2); }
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
    static std::shared_ptr<const Bank> get() { static std::weak_ptr<const Bank> w; auto p = w.lock(); if (!p) { p = std::make_shared<const Bank>(); w = p; } return p; }
    float table(int tab, float x, int lev, float ph) const { const float f = clamp(x, 0, 1) * (FRAMES - 1); int i = (int) f; if (i > FRAMES - 2) i = FRAMES - 2; return lerp(frame(tab, i).at(lev, ph), frame(tab, i + 1).at(lev, ph), f - (float) i); }
};

// a step of height h, a fraction d (0..1] of a sample ago: spread over this sample and the one before
struct Blep { float cur = 0, nxt = 0; void step(float h, float d) { const float a = 1 - d; cur += h * .5f * d * d; nxt -= h * .5f * a * a; } };
// returns the signal one sample late, so that the correction can reach back
struct Smooth { float z = 0; float run(float naive, Blep& b) { const float o = z + b.cur; z = naive + b.nxt; b = {}; return o; } };

struct Osc {
    float ph = 0; Smooth sm; Blep bl; float sph[9]{}, subph[9]{}; float gph = 0, gread[2]{};
    void start(Rng& r) { ph = r.uni(); for (auto& p : sph) p = r.uni(); for (auto& p : subph) p = r.uni(); gph = r.uni(); gread[0] = gread[1] = 0; sm = {}; bl = {}; }
    float wrapped = -1;                                                // how long ago (in samples) this cycle began, or -1

    // shape below the middle: spectral wave into saw; above: saw into pulse
    static float saw(float p) { return 1 - 2 * p; }
    float classic(const Bank& b, float inc, float shape, float wave, float fm, float syncAgo) {
        const float toPulse = clamp(shape * 2 - 1, 0, 1), toSpec = clamp(1 - shape * 2, 0, 1), w = .5f + .49f * wave;
        const float gs = (1 - toPulse) * (1 - toSpec), gp = toPulse;
        float before = ph; ph += inc; wrapped = -1;
        auto val = [&](float p) { return gs * saw(p) + gp * (p < w ? 1.f : -1.f); };
        if (syncAgo >= 0) {                                            // the master restarts us part-way through this sample
            float p0 = before + inc * (1 - syncAgo); p0 -= std::floor(p0); const float to = syncAgo * inc; bl.step(val(0) - val(p0), std::max(syncAgo, 1e-4f)); ph = to; wrapped = syncAgo;
        } else {
            if (before < w && ph >= w) bl.step(-2 * gp, clamp((ph - w) / inc, 0, 1));
            if (ph >= 1) { ph -= 1; wrapped = clamp(ph / inc, 0, 1); bl.step(2 * gs + 2 * gp, wrapped); if (ph >= w) bl.step(-2 * gp, clamp((ph - w) / inc, 0, 1)); }
        }
        float x = val(ph);
        if (std::fabs(fm) > 1e-6f || toSpec > 0) {
            float q = ph + fm; q -= std::floor(q);
            if (std::fabs(fm) > 1e-6f) { x = val(q); bl = {}; }
            if (toSpec > 0) { const float f = wave * (Bank::SPECTRAL - 1); int i = (int) f; if (i > Bank::SPECTRAL - 2) i = Bank::SPECTRAL - 2; const int L = levelFor(inc); x += toSpec * lerp(b.sp[(size_t) i].at(L, q), b.sp[(size_t) i + 1].at(L, q), f - (float) i) * 1.25f; }
        }
        return sm.run(x, bl);
    }
    // 1 to 9 saws, all equally loud. Measured on a real one: the first pair sits 2, 6.3, 20 and 62 cents out at spread 32, 64, 96
    // and 127, an even exponential. Where the further pairs sit is still an estimate.
    float hyper(float inc, float density, float spread, float sub, float& width) {
        static const float fan[9] = {0, -1.f, 1.f, -.52f, .47f, -.77f, .81f, -.27f, .24f};
        const float n = 1 + 8 * density, det = .0365f * std::exp(-4.6f * (1 - spread)); float a = 0, s = 0, e = 0; width = 0; wrapped = -1;
        for (int i = 0; i < 9; ++i) {
            const float g = clamp(n - (float) i, 0, 1); if (g <= 0) break;
            const float d = inc * (1 + fan[i] * det); sph[i] += d; float x = 0;
            if (sph[i] >= 1) { sph[i] -= 1; bl.step(2 * g * (1 - sub), clamp(sph[i] / d, 0, 1)); if (!i) wrapped = clamp(sph[i] / d, 0, 1); }
            x = saw(sph[i]); const float v = x * g; a += v; width += v * fan[i];
            if (sub > 0) { subph[i] += d * .5f; if (subph[i] >= 1) { subph[i] -= 1; bl.step(1.6f * g * sub, clamp(subph[i] / (d * .5f), 0, 1)); } if (subph[i] >= .5f && subph[i] - d * .5f < .5f) bl.step(-1.6f * g * sub, clamp((subph[i] - .5f) / (d * .5f), 0, 1)); s += (subph[i] < .5f ? .8f : -.8f) * g; }
            e += g * g;
        }
        const float g = 1 / std::sqrt(e); lastG = g; ph = sph[0]; width *= g; return sm.run(a * (1 - sub) + s * sub, bl) * g;
    }
    float lastG = 1;
    float wave(const Bank& b, float inc, int tab, float idx, float fm) {
        ph += inc; wrapped = -1; if (ph >= 1) { ph -= 1; wrapped = clamp(ph / inc, 0, 1); } float q = ph + fm; q -= std::floor(q); return b.table(tab, idx, levelFor(inc * (1 + std::fabs(fm) * 4)), q) * 1.1f; }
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
