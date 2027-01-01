// The effects, in the order of the signal: distortion, character, phaser, chorus, EQ, atomizer, delay, reverb, ear protection.
#pragma once
#include "Drive.h"
#include "swtd_hall.h"
namespace mfs {
struct Line { std::vector<float> b; int w = 0, m = 0; void size(int n) { int s = 1; while (s < n + 8) s <<= 1; b.assign((size_t) s, 0.f); m = s - 1; w = 0; } void push(float x) { b[(size_t) w] = x; w = (w + 1) & m; } void clear() { std::fill(b.begin(), b.end(), 0.f); }
    float at(float d) const { const int i = (int) d; const float f = d - (float) i; const int r = w - 1 - i; const float a = b[(size_t) ((r + 1) & m)], c = b[(size_t) (r & m)], e = b[(size_t) ((r - 1) & m)], g = b[(size_t) ((r - 2) & m)];
        const float c1 = .5f * (e - a), c2 = a - 2.5f * c + 2 * e - .5f * g, c3 = .5f * (g - a) + 1.5f * (c - e); return ((c3 * f + c2) * f + c1) * f + c; } };
struct Biq { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2]{}; float run(int c, float x) { const float y = b0 * x + z[c][0]; z[c][0] = b1 * x - a1 * y + z[c][1]; z[c][1] = b2 * x - a2 * y; return y; }
    void set(int type, float f, float q, float db, float sr) { const float A = std::pow(10.f, db / 40), w = TAU * clamp(f / sr, .0005f, .45f), c = std::cos(w), al = std::sin(w) / (2 * q); float a0;
        if (type == 0) { b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A; }
        else { const float s = type == 1 ? 1.f : -1.f, r = 2 * std::sqrt(A) * al; b0 = A * ((A + 1) - s * (A - 1) * c + r); b1 = s * 2 * A * ((A - 1) - s * (A + 1) * c); b2 = A * ((A + 1) - s * (A - 1) * c - r); a0 = (A + 1) + s * (A - 1) * c + r; a1 = -s * 2 * ((A - 1) + s * (A + 1) * c); a2 = (A + 1) + s * (A - 1) * c - r; }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0; } };
struct Fx {
    float sr = 48000; Drive drv[2]; float dcx[2]{}, dcy[2]{}, lpC[2]{}, chp = 0, chf[2]{}, php = 0, ap[2][6]{}, apfb[2]{}, dlps[2]{}, dhps[2]{}, dt = 12000, dlr = .5f, dlr2 = .5f, size = -1, szDip = 1, limg = 1, bitz[2]{}; Line cho[2], dl[2], at[2]; swtd::Hall hall; Biq lo, mid, hi; float eq[7]{99, 99, 99, 99, 99, 99, 99}; float hpx[2]{}, hpy[2]{}; double beat = 0; int ty = 0, tyOld = 0; bool szUp = false; float tyX = 1, aX = 0, dt2 = 0, dtX = 0, was[6]{-1, 0, 0, 0, 0, 0};      // (crossfades: another distortion, the atomizer on and off, another delay time)
    void prepare(double s) { sr = (float) s; for (auto& l : cho) l.size((int) (sr * .06f)); for (auto& l : dl) l.size((int) (sr * 4.2f)); for (auto& l : at) l.size((int) (sr * 4.2f)); hall.prepare(sr, 1.6f); limg = 1; was[0] = -1; for (auto& e : eq) e = 99; clear(); }
    void clear() { for (int c = 0; c < 2; ++c) { drv[c] = {}; cho[c].clear(); dl[c].clear(); at[c].clear(); hpx[c] = hpy[c] = dcx[c] = dcy[c] = lpC[c] = chf[c] = apfb[c] = dlps[c] = dhps[c] = 0; for (auto& a : ap[c]) a = 0; } hall.clear(); for (auto* q : {&lo, &mid, &hi}) for (auto& z : q->z) z[0] = z[1] = 0; }
    // ppq >= 0: the host is running and tells where
    void block(float* L, float* R, int n, const float* p, double bpm, double ppq) {
        const float k = sr / 48000, hpa = 1 - TAU * 10 / sr; auto hz = [&](float x, float a, float r) { return a * std::pow(r, x); };
        if (eq[0] != p[eqlo] || eq[1] != p[eqlof]) lo.set(1, hz(p[eqlof], 32, 14.3f), .7f, eq[0] = p[eqlo], sr); eq[1] = p[eqlof];
        if (eq[2] != p[eqmid] || eq[3] != p[eqmidf] || eq[4] != p[eqmidq]) mid.set(0, hz(p[eqmidf], 19, 1263), .28f * std::exp(4.007f * std::pow(p[eqmidq], 1.2f)), eq[2] = p[eqmid], sr); eq[3] = p[eqmidf]; eq[4] = p[eqmidq];
        if (eq[5] != p[eqhi] || eq[6] != p[eqhif]) hi.set(2, hz(p[eqhif], 1831, 13.1f), .7f, eq[5] = p[eqhi], sr); eq[6] = p[eqhif];
        if (const int t = (int) p[dist]; t != ty && tyX >= 1) { tyOld = ty; ty = t; tyX = 0; }
        static const int MIX[6] = {volume, dlmix, rvmix, chomix, phmix, character}; float mx[6], ms[6]; for (int i = 0; i < 6; ++i) { const float t = p[MIX[i]]; mx[i] = was[0] < 0 ? t : was[i]; ms[i] = (t - mx[i]) / (float) n; } for (int i = 0; i < 6; ++i) was[i] = p[MIX[i]];      // (the levels move sample by sample)
        const float da = p[distamt], dmix = clamp(da * 12, 0, 1), g = 1 + 30 * da * da, comp = 1 / std::pow(g, .60f), bits = std::exp2(10 - 8 * da);
        const float shelf = 1 - std::exp(-TAU * hz(p[charfreq], 40, 42.25f) / sr), tyS = 1 / (.010f * sr), aS = 1 / (.006f * sr), dS = 1 / (.030f * sr);
        const float want = clamp(p[dlclk] > .5f ? (float) (CLK[(int) p[dlclk]] * 60 / bpm) * sr : sr * (.0006f + .693f * p[dltime]), 32, sr * 4), ratio = DLRATIO[(int) p[dlmode]], fb = std::min(p[dlfb], .97f), col = p[dlcol], dLp = 1 - std::exp(-TAU * (col < 0 ? hz(-col, 15000, .045f) : 15000.f) / sr), dHp = 1 - std::exp(-TAU * (col > 0 ? hz(col, 40, 25) : 40.f) / sr);
        const float t60 = hz(p[rvtime], .3f, 38) * (.48f + .52f * p[rvsize]), damp = hz(p[rvdamp], 15000, .09f), sizeTo = .55f + p[rvsize] * 1.0f, cInc = hz(p[chorate], .06f, 80) / sr, pInc = hz(p[phrate], .03f, 200) / sr, pc = hz(p[phfreq], 160, 22);
        const double spb = sr * 60 / bpm; static const double DIV[6] = {4, 2, 1, .5, .25, 4. / 3}; const float aT = p[atom] > .5f ? 1.f : 0.f; const double sl = std::max(64., DIV[(int) p[atomdiv]] * .5 * spb); if (ppq >= 0) beat = std::fmod(ppq, 4.0);
        for (int i = 0; i < n; ++i) {
            float x[2] = {L[i], R[i]}; for (int j = 0; j < 6; ++j) mx[j] += ms[j]; const float vol = mx[0], dlm = mx[1], rvm = mx[2], chm = mx[3], phm = mx[4], ch = mx[5], hot = clamp((ch - .35f) * 1.54f, 0, 1);
            if (tyX < 1) tyX = std::min(1.f, tyX + tyS); aX += clamp(aT - aX, -aS, aS); const float w7 = (ty == 7 ? tyX : 0) + (tyOld == 7 && ty != 7 ? 1 - tyX : 0);
            auto shape = [&](int t, float v) { return t == 8 ? std::round(v * bits) / bits : curve(t, v * g * 1.8f) * comp * .62f; }; const float dw = (tyOld ? 1 - tyX : 0) + (ty ? tyX : 0);
            for (int c = 0; c < 2; ++c) {
                float y = drv[c].run(x[c], dmix * dw, [&](float v) { return tyX >= 1 || !tyOld || !ty ? shape(ty ? ty : tyOld, v) : lerp(shape(tyOld, v), shape(ty, v), tyX); });
                dcy[c] = y - dcx[c] + .9985f * dcy[c]; dcx[c] = y; if (w7 > 0) y = lerp(y, dcy[c], dmix * w7);
                if (ch > .001f) { lpC[c] += (y - lpC[c]) * shelf; const float low = lpC[c] * (1.03f * ch); y += lerp(low, std::tanh(low * 1.6f) * .75f, hot); }   // a first-order shelf: 260 Hz and .35 are the +2.7 dB of the real one's start patch
                x[c] = y; }
            if (phm > .001f) { php += pInc; if (php >= 1) php -= 1; for (int c = 0; c < 2; ++c) { float q = php + .22f * (float) c; q -= std::floor(q); const float m = 1 - 4 * std::fabs(q - .5f), f = clamp(pc * std::exp2(m * 1.9f * p[phdepth]), 30, sr * .42f), t = std::tan(PI * f / sr), a = (t - 1) / (t + 1); float y = x[c] + apfb[c] * p[phfb] * .88f; for (auto& z : ap[c]) { const float o = a * y + z; z = y - a * o; y = o; } apfb[c] = std::tanh(y); const float m2 = phm * .5f; x[c] = x[c] * (1 - m2) + y * m2; if (phm < 1) x[c] *= 1 + .25f * phm; } }
            cho[0].push(x[0] + chf[0]); cho[1].push(x[1] + chf[1]);
            if (chm > .001f) { chp += cInc; if (chp >= 1) chp -= 1; float w[2] = {0, 0}; for (int v = 0; v < 3; ++v) { const float a = std::sin(TAU * (chp + (float) v / 3)), b = std::sin(TAU * (chp + (float) v / 3 + .25f)); const float base = sr * (.0062f + .0033f * (float) v), dep = sr * .0036f * p[chodepth]; w[0] += cho[0].at(base + dep * a) * .60f + cho[1].at(base * 1.13f + dep * b) * .20f; w[1] += cho[1].at(base - dep * a) * .60f + cho[0].at(base * 1.13f - dep * b) * .20f; }
                const float m = chm; for (int c = 0; c < 2; ++c) { chf[c] = std::tanh(w[c] * p[chofb] * .55f); x[c] = x[c] * (1 - .40f * m) + w[c] * .72f * m; } } else chf[0] = chf[1] = 0;
            for (int c = 0; c < 2; ++c) { if (std::fabs(p[eqlo]) > .05f) x[c] = lo.run(c, x[c]); if (std::fabs(p[eqmid]) > .05f) x[c] = mid.run(c, x[c]); if (std::fabs(p[eqhi]) > .05f) x[c] = hi.run(c, x[c]); }
            at[0].push(x[0]); at[1].push(x[1]);
            if (aX > 0) {                                                 // the first slice of every bar half is played, then thrown back in pieces
                const double pos = beat * spb, win = 2 * spb, bl = std::fmod(pos, win); const long nth = (long) (bl / sl); const float in = (float) (bl - (double) nth * sl);
                if (nth == 0) { const float ed = clamp(std::min(in, (float) sl - in) / (sr * .0015f), 0, 1), m = p[atommix] * aX; for (int c = 0; c < 2; ++c) x[c] = lerp(x[c], x[c] * ed, m); }
                else { static const int PT[16] = {0, 0, 3, 0, 2, 0, 3, 1, 0, 2, 0, 3, 0, 1, 2, 3}; const int pat = PT[nth & 15]; const float len = (float) sl, r = pat == 3 ? len - in : pat == 1 ? std::fmod(in, len * .5f) : in, back = (float) bl - r, piece = pat == 1 ? len * .5f : len, inn = pat == 1 ? std::fmod(in, piece) : in;
                    const float ed = clamp(std::min(inn, piece - inn) / (sr * .0015f), 0, 1), dec = pat == 2 ? (1 - in / len) : 1.f, m = p[atommix] * aX; for (int c = 0; c < 2; ++c) x[c] = lerp(x[c], at[c].at(clamp(back, 0, sr * 4)) * ed * dec, m); } }
            beat += 1 / spb; if (beat >= 4) beat -= 4;
            if (dtX > 0) { dtX -= dS; if (dtX <= 0) { dt = dt2; dlr = dlr2; dtX = 0; } } else if (std::fabs(want - dt) > .004f * dt + 24 || ratio != dlr) { dt2 = want; dlr2 = ratio; dtX = 1; } else dt += (want - dt) * .0004f / k;      // another time: the new echo fades in, nothing chirps
            float y[2] = {dl[0].at(dt), dl[0].at(std::max(8.f, dt * dlr))}; if (dtX > 0) { const float f = dtX * dtX * (3 - 2 * dtX); y[0] = lerp(dl[0].at(dt2), y[0], f); y[1] = lerp(dl[0].at(std::max(8.f, dt2 * dlr2)), y[1], f); } for (int c = 0; c < 2; ++c) { dlps[c] += (y[c] - dlps[c]) * dLp; dhps[c] += (dlps[c] - dhps[c]) * dHp; y[c] = dlps[c] - dhps[c]; }
            const float mono = (x[0] + x[1]) * .5f, ds = dlm; auto round = [](float a) { return std::tanh(a * .45f) / .45f; }; dl[0].push(round(mono + y[0] * fb));   // one line, read twice: the right side hears it earlier, by the ratio of the mode, and both repeat together
            x[0] += y[0] * ds * 1.03f; x[1] += y[1] * ds * 1.03f;
            if (size < 0) size = sizeTo; const float away = sizeTo - size; if (std::fabs(away) > .12f || szDip < 1) { szDip += szUp ? dS * 3 : -dS * 3; if (szDip <= 0) { szDip = 0; size = sizeTo; szUp = true; hall.clear(); } if (szDip >= 1) { szDip = 1; szUp = false; } } else size += clamp(away, -1 / sr, 1 / sr);      // another room starts empty; a little bigger or smaller, and the walls walk there
            float hl = 0, hr = 0; hall.run((mono + (y[0] + y[1]) * ds * .35f) * .8f, t60, damp, hl, hr, size, .017f); { const float g = szDip * szDip * (3 - 2 * szDip); hl *= g; hr *= g; } const float rs = rvm * rvm * 1.1f + rvm * .15f; x[0] += hl * rs; x[1] += hr * rs;
            const float v = vol * vol * .85f; for (int c = 0; c < 2; ++c) { const float o = x[c] * v; hpy[c] = o - hpx[c] + hpa * hpy[c]; hpx[c] = o; x[c] = hpy[c]; }      // room above a single note: chords add up as they are, like the real one's (within .1 dB); its output lets go below 10 Hz
            if (!std::isfinite(x[0] + x[1])) { x[0] = x[1] = 0; clear(); }
            const float pk = std::max(std::fabs(x[0]), std::fabs(x[1])), tg = pk > .68f ? .68f / pk : 1.f; limg += (tg - limg) * (tg < limg ? .35f : .00008f / k); for (int c = 0; c < 2; ++c) { float o = x[c] * limg; const float a = std::fabs(o); if (a > .6f) o = std::copysign(.6f + .107f * std::tanh((a - .6f) / .107f), o); (c ? R : L)[i] = o; }
        }
        hall.flush();
    }
};
}
