#include "Engine.h"
#include <cstring>
namespace mfs {
static float secs(float x, float lo, float ratio) { return lo * std::pow(ratio, x); }
static float coef(float t, float sr) { return -std::expm1(-1.f / std::max(1.f, t * sr)); }
float Lfo::run(float inc, int shape, bool env, Rng& r) {
    if (!done) ph += inc;
    if (ph >= 1) { if (env) { ph = .99999f; done = true; } else ph -= std::floor(ph); a = b; b = r.bi(); }
    float x = 0; switch (shape) { case 0: x = std::sin(TAU * ph); break; case 1: x = ph < .25f ? 4 * ph : ph < .75f ? 2 - 4 * ph : 4 * ph - 4; break; case 2: x = 1 - 2 * ph; break; case 3: x = ph < .5f ? 1.f : -1.f; break; case 4: x = a; break; default: x = lerp(a, b, ph * ph * (3 - 2 * ph)); }
    if (env) { x = shape == 0 ? std::sin(PI * ph) : shape == 1 ? 1 - std::fabs(2 * ph - 1) : x * .5f + .5f; if (done) x = shape == 4 || shape == 5 ? x : 0; } return out = x; }
Engine::Engine() : bank(Bank::get()) { init(); prepare(48000, 512); }
void Engine::prepare(double s, int block) { sr = s; fx.prepare(s); hl.assign((size_t) std::max(64, block * 2 + 64), 0.f); hr = hl; reset(); }
void Engine::reset() { for (auto& q : v) q = Voice(); fx.clear(); held.clear(); heldV.clear(); arpNote = -1; std::memset(dec, 0, sizeof dec); std::memcpy(p, target, sizeof p); idle = 1 << 20; }
int Engine::active() const { int n = 0; for (auto& q : v) n += q.ae.st != 0; return n; }
void Engine::start(int note, float vel, int chan, bool legato) {
    const int uni = (int) target[unison]; const bool mono = target[keymode] > .5f; idle = 0;
    if (mono && legato) { for (auto& q : v) if (q.ae.st && q.gate) { q.note = note; q.chan = chan; if (target[keymode] < 1.5f) { q.fe.on(); q.ae.on(); q.vel = vel; } } last = (float) note; return; }
    if (mono) for (auto& q : v) if (q.ae.st) { q.gate = false; q.ae.off(); q.fe.off(); q.fade = 1; }
    for (int u = 0; u < uni; ++u) {
        Voice* b = nullptr; for (auto& q : v) if (!q.ae.st) { b = &q; break; }
        if (!b) { for (auto& q : v) if (!b || (q.gate < b->gate) || (q.gate == b->gate && q.born < b->born)) b = &q; }
        const float keep1 = b->l1.ph, keep2 = b->l2.ph; *b = Voice(); auto& q = *b; q.note = note; q.chan = chan; q.vel = vel; q.gate = true; q.born = ++count; q.rnd = rng.bi(); q.glide = target[porta] > .001f ? last : (float) note;
        const float x = uni > 1 ? 2.f * (float) u / (float) (uni - 1) - 1 : 0; q.det = x * target[udet] * target[udet] * .6f; q.pan = uni > 1 ? x * target[uspread] : (count & 1 ? .22f : -.22f) * target[uspread];
        q.o1.start(rng); q.o2.start(rng); q.o3.start(rng); q.subp = rng.uni(); q.l1.ph = keep1; q.l2.ph = keep2; q.l1.start(rng, target[l1env] > .5f); q.l2.start(rng, target[l2env] > .5f); q.uph = uni > 1 ? (float) u / (float) uni : 0; q.fe.on(); q.ae.on(); q.pk = 1; }
    last = (float) note; }
void Engine::stop(int note, int chan) { for (auto& q : v) if (q.gate && q.note == note && q.chan == chan) { if (ped) { q.sustained = true; continue; } q.gate = false; q.fe.off(); q.ae.off(); } }
void Engine::noteOn(int note, float vel, int chan) {
    if (vel <= 0) { noteOff(note, chan); return; } const bool legato = !held.empty() && !(target[arp] > .5f);
    for (size_t i = 0; i < held.size(); ++i) if (held[i] == note) { held.erase(held.begin() + (long) i); heldV.erase(heldV.begin() + (long) i); break; }
    if (held.size() < 32) { held.push_back(note); heldV.push_back(vel); } if (target[arp] > .5f) { if (held.size() == 1) { arpClock = 0; arpPos = 0; arpDir = 1; } idle = 0; return; } start(note, vel, chan, legato); }
void Engine::noteOff(int note, int chan) {
    bool top = !held.empty() && held.back() == note; for (size_t i = 0; i < held.size(); ++i) if (held[i] == note) { held.erase(held.begin() + (long) i); heldV.erase(heldV.begin() + (long) i); break; }
    if (target[arp] > .5f) return;
    if (target[keymode] > .5f && !held.empty()) { if (top) start(held.back(), heldV.back(), chan, true); return; } stop(note, chan); }
void Engine::allOff() { held.clear(); heldV.clear(); ped = false; for (auto& q : v) if (q.ae.st) { q.gate = false; q.fe.off(); q.ae.off(); } }
void Engine::pedal(bool on) { ped = on; if (!on) for (auto& q : v) if (q.sustained) { q.sustained = q.gate = false; q.fe.off(); q.ae.off(); } }
void Engine::bend(float x, int c) { for (auto& q : v) if (!c || q.chan == c) q.bend = x; }
void Engine::pressure(float x, int c) { for (auto& q : v) if (!c || q.chan == c) q.press = x; }
void Engine::arpTick(int n, double bpm) {
    const bool on = target[arp] > .5f; if (!on) { if (arpWas && arpNote >= 0) { stop(arpNote, 0); arpNote = -1; } arpWas = false; return; } arpWas = true;
    static const double D[6] = {1, .5, 1. / 3, .25, 1. / 6, .125}; const double len = D[(int) target[arprate]] * sr * 60 / bpm; if (held.empty()) { if (arpNote >= 0) { stop(arpNote, 0); arpNote = -1; } arpClock = 0; return; }
    if (arpNote >= 0 && arpClock >= len * target[arpgate]) { stop(arpNote, 0); arpNote = -1; }
    if (arpClock <= 0 || arpClock >= len) { if (arpClock >= len) arpClock -= len; std::vector<int> s = held; const int mode = (int) target[arpmode], oc = (int) target[arpoct], m = (int) s.size() * oc; if (mode != 4) std::sort(s.begin(), s.end());
        int i = mode == 1 ? m - 1 - arpPos % m : mode == 3 ? (int) (rng.uni() * (float) m) : arpPos % m; if (mode == 2) { const int c = std::max(1, 2 * m - 2), k = arpPos % c; i = k < m ? k : c - k; } i = std::min(std::max(i, 0), m - 1); ++arpPos; if (arpNote >= 0) stop(arpNote, 0); arpNote = std::min(127, s[(size_t) i % s.size()] + 12 * (i / (int) s.size())); start(arpNote, heldV.back(), 0, false); }
    arpClock += n; }

void Engine::render(Voice& q, float* L, float* R, int n) {             // n samples at twice the rate, one control step
    const float s2 = (float) sr * 2, ctl = (float) n / s2; const float* P = p; const Bank& B = *bank;
    // --- modulation, once per step
    const float l1 = P[l1poly] > .5f ? q.l1.run(ctl * secs(P[l1rate], .02f, 3000), (int) P[l1shape], P[l1env] > .5f, rng) : g1.out, l2 = P[l2poly] > .5f ? q.l2.run(ctl * secs(P[l2rate], .02f, 3000), (int) P[l2shape], P[l2env] > .5f, rng) : g2.out;
    float d[18]{}; const float src[12] = {0, q.vel, ((float) q.note - 60) / 36, mw, q.press, q.bend, q.fe.v, q.ae.v, l1, l2, l3.out, q.rnd};
    for (int m = 0; m < 6; ++m) d[(int) P[m1dst + m * 3]] += src[(int) P[m1src + m * 3]] * P[m1amt + m * 3];
    const float gt = P[porta] > .001f ? coef(.35f * secs(P[porta], .008f, 260) , 1 / ctl) : 1; q.glide += ((float) q.note - q.glide) * gt;
    const float base = q.glide + P[octave] * 12 + q.bend * P[bend_] + q.det + l3.out * P[l3amt] * std::fabs(P[l3amt]) * 12 + d[D_PITCH] * std::fabs(d[D_PITCH]) * 48;
    auto hz = [&](float note) { return clamp(440 * std::exp2((note - 69) / 12), 4, (float) sr * .47f); };
    const float vib1 = P[l1o1] * std::fabs(P[l1o1]) * 24 * l1, vib2 = P[l1o2] * std::fabs(P[l1o2]) * 24 * l1; const float n1 = base + P[o1semi] + vib1 + d[D_P1] * std::fabs(d[D_P1]) * 48, n2 = base + P[o2semi] + vib2 + P[o2detune] * P[o2detune] * .9f + d[D_P2] * std::fabs(d[D_P2]) * 48, n3 = base + P[o3semi] + vib2 - P[o3detune] * P[o3detune] * .9f;
    const float i1 = hz(n1) / s2, i2 = hz(n2) / s2, i3 = hz(n3) / s2; const float sh1 = clamp(P[o1shape] + P[l2sh] * l2 + d[D_SHAPE1], 0, 1), sh2 = clamp(P[o2shape] + P[l2sh] * l2 + d[D_SHAPE2], 0, 1), w1 = clamp(P[o1wave] + P[l1pw] * l1 + d[D_WAVE1], 0, 1), w2 = clamp(P[o2wave] + P[l1pw] * l1 + d[D_WAVE2], 0, 1);
    const float fm_ = clamp(P[fm] + P[l2fm] * l2 + d[D_FM], 0, 1), bal = clamp(P[balance] + d[D_BAL], -1, 1), r1 = std::exp2((P[o1formant] + d[D_FORM1] * 24) / 12), r2 = std::exp2((P[o2formant] + d[D_FORM2] * 24) / 12), fo1 = 500 * std::exp2((P[o1formant] + d[D_FORM1] * 24) / 12) , fo2 = 500 * std::exp2((P[o2formant] + d[D_FORM2] * 24) / 12);
    const int m1 = (int) P[o1model], m2 = (int) P[o2model]; const float a1 = std::sqrt(.5f * (1 - bal)), a2 = std::sqrt(.5f * (1 + bal)) , a3 = P[o3on] > .5f ? P[o3vol] : 0; const float hsub1 = m1 == 1 ? P[sub] : 0, hsub2 = m2 == 1 ? P[sub] : 0, subv = m1 != 1 ? P[sub] : 0;
    const float ov = clamp(P[oscvol] + d[D_OSCVOL] + P[l1gain] * l1, -1, 1), og = ov < 0 ? (1 + ov) * (1 + ov) : 1, drv = ov > 0 ? 1 + 14 * ov * ov + 2 * ov : 1; const int sat_ = (int) P[sat]; const float mk = ov > 0 ? 1 / std::pow(drv, .7f) : 1;
    // --- filters
    const float k1 = ((float) q.glide - 60) * P[kf1], k2 = ((float) q.glide - 60) * P[kf2]; const float lk = P[link] > .5f ? P[cut1] : 64;
    const float t1 = P[cut1] + k1 + P[l2c1] * l2 * 64 + d[D_CUT1] * 96, t2 = lk + P[cut2] + k2 + P[l2c2] * l2 * 64 + d[D_CUT2] * 96; if (q.fresh) { q.c1 = t1; q.c2 = t2; }
    const float st1 = (t1 - q.c1) / (float) n, st2 = (t2 - q.c2) / (float) n, e1 = P[env1] * P[env1] * 127, e2 = P[env2] * P[env2] * 127 * (P[pol2] > .5f ? -1.f : 1.f); auto g_ = [&](float c) { return std::tan(PI * clamp(18 * std::exp2(clamp(c, 0, 130) / 12.2f) / s2, .0001f, .23f)); };
    const float rm = P[l1res] * l1 + d[D_RES], rs1 = clamp(P[res1] + rm, 0, 1), rs2 = clamp(P[res2] + rm, 0, 1), kk1 = 1.95f * std::pow(1 - rs1, 1.35f) + .045f, kk2 = 1.95f * std::pow(1 - rs2, 1.35f) + .045f, lk1 = rs1 * 3.95f; const int fm1 = (int) P[mode1], fm2 = (int) P[mode2], rt = (int) P[routing]; const float fb = P[fbal], comp1 = 1 / (1 + rs1 * .9f), comp2 = 1 / (1 + rs2 * .9f);
    // --- envelopes: seconds into coefficients
    auto ac = [&](float x) { return 1.f / std::max(8.f, secs(x, .0006f, 14000) * s2); }; auto dc = [&](float x) { return coef(secs(x, .003f, 7000) * .24f, s2); }; auto sl = [&](float x) { return std::fabs(x) < .01f ? 0.f : (x > 0 ? 1.f : -1.f) / (secs(1 - std::fabs(x), .05f, 400) * s2); };
    const float fA = ac(P[fa]), fD = dc(P[fd]), fS = P[fs], fL = sl(P[fsl]), fR = dc(P[fr]), aA = ac(P[aa]), aD = dc(P[ad]), aS = P[as], aL = sl(P[asl]), aR = q.fade > 0 ? coef(.0025f, s2) : dc(P[ar]), pd = coef(.0045f, s2);
    const float pan = clamp(q.pan + P[l2pan] * l2 + d[D_PAN], -1, 1), am = (.35f + .65f * q.vel) * clamp(1 + d[D_AMP], 0, 2) * .30f / std::sqrt(std::max(1.f, P[unison] * .75f)), gl = std::cos((pan + 1) * PI / 4) * am * 1.414f, gr = std::sin((pan + 1) * PI / 4) * am * 1.414f; if (q.fresh) { q.gL = gl; q.gR = gr; q.fresh = false; } const float dl = (gl - q.gL) / (float) n, dr = (gr - q.gR) / (float) n;
    const bool syn = P[sync] > .5f; const int fmm = (int) P[fmmode]; const float nc = P[ncolor], nzl = coef(1.f / (TAU * 9000 * std::pow(.03f, std::max(0.f, -nc))), s2), fmd = fm_ * fm_ * 1.6f; float g1_ = 0, g2_ = 0;
    for (int i = 0; i < n; ++i) {
        const float fe = q.fe.run(fA, fD, fS, fL, fR), ae = q.ae.run(aA, aD, aS, aL, aR); if (!q.ae.st) break; float wid = 0;
        auto play = [&](Osc& o, int model, float inc, float shape, float wave, int tab, float ratio, float foz, float hs, float mod, float ago) { switch (model) { case 1: return o.hyper(inc, shape, wave, hs, wid); case 2: return o.wave(B, inc, tab, shape, mod); case 3: return o.grain(B, inc, tab, shape, ratio, mod); case 4: return o.formant(B, inc, tab, shape, foz * (1 + wave * 3), s2, mod); default: return o.classic(B, inc, shape, wave, mod, ago); } };
        const float x1 = play(q.o1, m1, i1, sh1, w1, (int) P[o1table], r1 * (1 + w1 * 3), fo1, hsub1, 0, -1); const float wh = rng.bi(); q.nz += (wh - q.nz) * nzl; const float nzv = nc > 0 ? wh - q.nz * nc : q.nz * (1 - nc * 1.5f);
        float mod = 0; if (fmd > 1e-5f) { const float p1 = q.o1.ph, tri = 1 - 4 * std::fabs(p1 - .5f); mod = fmd * (fmm == 0 ? tri * .5f + .5f : fmm == 1 ? tri : fmm == 2 ? x1 : wh * .5f); }
        const float x2 = a2 > .001f || P[ring] > .001f ? play(q.o2, m2, i2, sh2, w2, (int) P[o2table], r2 * (1 + w2 * 3), fo2, hsub2, mod, syn && m2 == 0 ? q.o1.wrapped : -1) : 0; const float x3 = a3 > 0 ? q.o3.classic(B, i3, P[o3shape], w2, 0, -1) : 0;
        float sb = 0; if (subv > 0) { const float si = i1 * .5f; const float bf = q.subp; q.subp += si; if (q.subp >= 1) { q.subp -= 1; if (P[subshape] < .5f) q.subb.step(2, clamp(q.subp / si, 0, 1)); } if (P[subshape] < .5f) { if (bf < .5f && q.subp >= .5f) q.subb.step(-2, clamp((q.subp - .5f) / si, 0, 1)); sb = q.subs.run(q.subp < .5f ? 1.f : -1.f, q.subb); } else sb = 1 - 4 * std::fabs(q.subp - .5f); }
        const float A = (x1 * a1 + sb * subv * .8f) * og, Bq = (x2 * a2 + x3 * a3 * .7f) * og, C = nzv * P[noise] * P[noise] * 1.2f + (rt == 3 ? 0 : x1 * x2 * P[ring] * 1.3f);
        if ((i & 3) == 0) { g1_ = g_(q.c1 + fe * e1); g2_ = g_(q.c2 + fe * e2); } q.c1 += st1; q.c2 += st2;
        auto F1 = [&](float x) { if (fm1 >= 4) return q.lad.run(x * drv * .8f, g1_, lk1, fm1 - 3) * 1.4f * mk; float y = q.f[0][0].run(x, g1_, kk1, fm1) * comp1; if (rt == 1) y = q.f[0][1].run(y, g1_, 1.2f, fm1); return y; }; auto F2 = [&](float x) { return q.f[1][0].run(x, g2_, kk2, fm2) * comp2; }; auto S = [&](float x) { return fm1 >= 4 ? x : sat_ == 0 ? x : shaper(sat_, x * drv) * (ov > 0 ? mk : 1.f); };
        float yl, yr; if (rt == 3) { const float a = S(F1(A)) * (1 - std::max(0.f, fb)), b = F2(Bq + C) * (1 + std::min(0.f, fb)); yl = a * 1.2f + b * .2f; yr = b * 1.2f + a * .2f; } else { const float x = A + Bq + C; const float a = S(F1(x)); if (rt == 2) yl = yr = a * std::min(1.f, 1 - fb) * .75f + F2(x) * std::min(1.f, 1 + fb) * .75f; else { const float b = F2(fb > 0 ? lerp(a, x, fb) : a); yl = yr = fb < 0 ? lerp(b, a, -fb) : b; } }
        q.pk += -q.pk * pd; const float e = ae * ae * (.35f + .65f * ae) * (1 + q.pk * P[punch] * 1.6f); L[i] += yl * e * q.gL; R[i] += yr * e * q.gR; q.gL += dl; q.gR += dr; }
}

void Engine::process(float* L, float* R, int n, double bpm) {
    const int STEP = 16; for (int at = 0; at < n; at += STEP) {
        const int m = std::min(STEP, n - at); const float c = 1 - std::pow(.86f, (float) m / 16);
        for (int i = 0; i < NPARAM; ++i) p[i] = INFO[i].kind == LIN ? (std::fabs(target[i] - p[i]) < 1e-5f ? target[i] : p[i] + (target[i] - p[i]) * c) : target[i];
        arpTick(m, bpm); const float ct = (float) m / (float) sr; lfoOut[0] = g1.run(ct * secs(p[l1rate], .02f, 3000), (int) p[l1shape], false, rng); lfoOut[1] = g2.run(ct * secs(p[l2rate], .02f, 3000), (int) p[l2shape], false, rng); lfoOut[2] = l3.run(ct * secs(p[l3rate], .02f, 3000), (int) p[l3shape], false, rng);
        float hl_[64]{}, hr_[64]{}; bool any = false; for (auto& q : v) if (q.ae.st) { any = true; render(q, hl_, hr_, m * 2); }
        // back to the host's rate: a short linear-phase half-band
        for (int i = 0; i < m; ++i) for (int ch = 0; ch < 2; ++ch) { const float* s = ch ? hr_ : hl_; float* z = dec[ch]; for (int k = 0; k < 2; ++k) { std::memmove(z + 1, z, 23 * sizeof(float)); z[0] = s[i * 2 + k]; }
                const float y = .5f * z[11] + .3171f * (z[10] + z[12]) - .1027f * (z[8] + z[14]) + .0573f * (z[6] + z[16]) - .0354f * (z[4] + z[18]) + .0216f * (z[2] + z[20]) - .0121f * (z[0] + z[22]); (ch ? R : L)[at + i] = y; }
        if (any) idle = 0; else idle += m; if (idle > (int) (sr * 14)) { for (int i = 0; i < m; ++i) L[at + i] = R[at + i] = 0; continue; } fx.block(L + at, R + at, m, p, bpm); }
}
}
