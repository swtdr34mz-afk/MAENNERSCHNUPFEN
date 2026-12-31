#include "Engine.h"
namespace mfs {
static float secs(float x, float lo, float ratio) { return lo * std::pow(ratio, x); }
static float coef(float t, float sr) { return -std::expm1(-1.f / std::max(1.f, t * sr)); }
static float cube(float x) { return x * std::fabs(x) * std::fabs(x); }

// contour: sine to triangle or square, triangle to falling or rising saw, saw hollow or bulging, square's width
float Lfo::run(float inc, int shape, float c, bool env, Rng& r) {
    if (!done) ph += inc;
    if (ph >= 1) { if (env) { ph = .99999f; done = true; } else ph -= std::floor(ph); a = b; b = r.bi(); }
    const float q = env && shape < 2 ? ph * .5f + (shape == 1 ? .75f : 0) : ph; float x = 0;
    switch (shape) {
        case 0: { x = std::sin(TAU * q); if (c < 0) { const float t = std::asin(x) * (2 / PI); x = lerp(x, t, -c); } else if (c > 0) x = std::tanh(x * (1 + 14 * c * c)) / std::tanh(1 + 14 * c * c); break; }
        case 1: { float w = q + .25f; w -= std::floor(w); const float m = clamp(.5f + .5f * c, .01f, .99f); x = w < m ? 2 * w / m - 1 : 1 - 2 * (w - m) / (1 - m); break; }
        case 2: x = 2 * std::pow(1 - ph, std::exp2(-2.f * c)) - 1; break;
        case 3: x = ph < .5f + .48f * c ? 1.f : -1.f; break;
        case 4: x = a; break;
        default: x = lerp(a, b, ph * ph * (3 - 2 * ph)); }
    if (env) { x = shape == 0 ? std::fabs(x) : x * .5f + .5f; if (done && shape < 4) x = 0; }
    return out = x; }

Engine::Engine() : bank(Bank::get()) { for (auto* q : {&held, &latched, &arpNow, &chord}) q->reserve(256); heldV.reserve(256);      // (nothing is allocated while it plays)
    for (auto& x : cs) x = .5f; init(); prepare(48000, 512); }
void Engine::prepare(double s, int) { sr = s; fx.prepare(s); reset(); }
void Engine::reset() { for (auto& q : v) q = Voice(); fx.clear(); held.clear(); heldV.clear(); latched.clear(); arpNow.clear(); arpStep = -1; std::memcpy(p, target, sizeof p); idle = 1 << 24; }
int Engine::active() const { int n = 0; for (auto& q : v) n += q.ae.st != 0; return n; }

void Engine::start(int note, float vel, int chan, bool legato) {
    if (!active()) for (int i = 0; i < NPARAM; ++i) if (i < dist || i == volume) p[i] = target[i];          // nothing sounds: a new sound is there at once, not on its way
    const int uni = (int) target[unison], km = (int) target[keymode], lim = (int) target[limit]; idle = 0; const bool slide_ = target[porta] > .001f && (km == 0 || km == 1 || km == 3 || legato);
    if (km && legato) { bool any = false; for (auto& q : v) if (q.ae.st && q.gate && !q.dying) { any = true; q.note = note; q.chan = chan; if (!slide_) q.glide = (float) note; if (km < 3) { q.fe.on(); q.ae.on(); q.vel = vel; q.snap = q.body = 1; } } if (any) { last = (float) note; return; } }
    auto kill = [](Voice& q) { q.dying = true; q.gate = q.sustained = false; q.ae.off(); q.fe.off(); };
    if (km) for (auto& q : v) if (q.ae.st && !q.dying) kill(q);
    for (int u = 0; u < std::min(uni, std::max(1, lim)); ++u) {
        int n = 0; Voice* old = nullptr; for (auto& q : v) if (q.ae.st && !q.dying) { ++n; if (!old || q.gate < old->gate || (q.gate == old->gate && q.born < old->born)) old = &q; }
        if (n >= lim && old) kill(*old);                                // the limit: the oldest fades in 2 ms, it is never cut
        Voice* b = nullptr; for (auto& q : v) if (!q.ae.st) { b = &q; break; } if (!b) for (auto& q : v) if (q.dying && (!b || q.ae.v < b->ae.v)) b = &q; if (!b) b = &v[0];
        *b = Voice(); Voice& q = *b; q.note = note; q.chan = chan; q.vel = vel; q.gate = true; q.born = ++count; q.rnd = rng.bi(); q.glide = slide_ ? last : (float) note;
        q.uni = uni > 1 ? 2.f * (float) u / (float) (uni - 1) - 1 : 0; tune += .3777f; tune -= std::floor(tune); q.off = (tune - .47f) * .061f;          // every voice a little off, as measured
        const float pi = target[phinit]; auto fr = [](float x) { return x - std::floor(x); }; const float sp = uni > 1 ? .37f * (float) u * pi : 0; q.o1.start(rng, pi > .004f ? fr(sp) : -1); q.o2.start(rng, pi > .004f ? fr(pi + sp) : -1); q.o3.start(rng, pi > .004f ? fr(1 - pi + sp) : -1); q.subp = pi > .004f ? 0 : rng.uni();
        q.l1.ph = target[l1env] > .5f ? 0 : fr(g1.ph + target[ulfo] * (float) u / (float) uni); q.l2.ph = target[l2env] > .5f ? 0 : fr(g2.ph + target[ulfo] * (float) u / (float) uni); q.l1.a = rng.bi(); q.l1.b = rng.bi(); q.l2.a = rng.bi(); q.l2.b = rng.bi();
        q.bend = cb[chan & 15]; q.press = cp[chan & 15]; q.slide = cs[chan & 15]; q.snap = q.body = 1; q.fe.on(); q.ae.on(); }
    last = (float) note; }
void Engine::stop(int note, int chan) { for (auto& q : v) if (q.gate && q.note == note && q.chan == chan) { if (ped) { q.sustained = true; continue; } q.gate = false; q.fe.off(); q.ae.off(); } }
void Engine::noteOn(int note, float vel, int chan) {
    if (vel <= 0) { noteOff(note, chan); return; } const bool ar = target[arp] > .5f, legato = !held.empty() && !ar;
    if (target[hold] > .5f && held.empty()) { if (!ar) for (int n : latched) stop(n, 0); latched.clear(); if (ar) { arpClock = 0; arpPos = 0; arpStep = -1; } }
    for (size_t i = 0; i < held.size(); ++i) if (held[i] == note) { held.erase(held.begin() + (long) i); heldV.erase(heldV.begin() + (long) i); break; }
    if (held.size() < 32) { held.push_back(note); heldV.push_back(vel); }
    if (ar) { if (held.size() == 1 && latched.empty()) { arpClock = 0; arpPos = 0; arpStep = -1; } idle = 0; return; }
    start(note, vel, chan, legato); }
void Engine::noteOff(int note, int chan) {
    const bool top = !held.empty() && held.back() == note; for (size_t i = 0; i < held.size(); ++i) if (held[i] == note) { held.erase(held.begin() + (long) i); heldV.erase(heldV.begin() + (long) i); break; }
    if (target[hold] > .5f) { if (std::find(latched.begin(), latched.end(), note) == latched.end()) latched.push_back(note); return; }
    if (target[arp] > .5f) return;
    if (target[keymode] > .5f && !held.empty()) { if (top) start(held.back(), heldV.back(), chan, true); return; }
    stop(note, chan); }
void Engine::allOff() { held.clear(); heldV.clear(); latched.clear(); ped = false; for (auto& q : v) if (q.ae.st) { q.gate = q.sustained = false; q.fe.off(); q.ae.off(); } }
void Engine::panic() { allOff(); for (auto& q : v) q = Voice(); fx.clear(); arpNow.clear(); for (int i = 0; i < 16; ++i) { cb[i] = cp[i] = 0; cs[i] = .5f; } mw = 0; }
void Engine::pedal(bool on) { ped = on; if (!on) for (auto& q : v) if (q.sustained) { q.sustained = q.gate = false; q.fe.off(); q.ae.off(); } }

void Engine::arpTick(int n, double bpm, double ppq) {
    if (!(target[hold] > .5f) && !latched.empty()) { if (!(target[arp] > .5f)) for (int k : latched) if (std::find(held.begin(), held.end(), k) == held.end()) stop(k, 0); latched.clear(); }
    auto quiet = [&] { const bool pp = ped; ped = false; for (int k : arpNow) stop(k, 0); ped = pp; arpNow.clear(); };
    if (!(target[arp] > .5f)) { if (arpWas) quiet(); arpWas = false; return; } if (!arpWas) { for (int k : held) stop(k, 0); arpWas = true; arpClock = 0; arpStep = -1; arpPos = 0; }
    auto& s = chord; s.assign(held.begin(), held.end()); for (int k : latched) if (std::find(s.begin(), s.end(), k) == s.end()) s.push_back(k); if (s.empty()) { quiet(); arpClock = 0; arpStep = -1; arpPos = 0; return; }
    static const float PAT[8][16] = {{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}, {1,0,.7f,.8f,1,0,.7f,.8f,1,0,.7f,.8f,1,0,.7f,.8f}, {0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1}, {1,0,0,1,0,0,1,0,1,0,0,1,0,0,1,0}, {1,.5f,.8f,1,.45f,.9f,.5f,1,.8f,.5f,1,.6f,.9f,.45f,1,.7f}, {1,1,0,1,1,0,1,0,1,1,0,1,0,1,1,1}, {1,0,0,1,0,0,1,0,0,1,0,0,1,0,.7f,0}, {1,0,.8f,0,0,1,0,.7f,1,0,0,.8f,0,1,.6f,0}};
    const double D = ARPRATE[(int) target[arprate]], pos = ppq >= 0 ? ppq / D : arpClock * bpm / (60 * sr * D); const long k = (long) std::floor(pos + 1e-9); const double in = pos - (double) k, sw = (k & 1) ? target[arpswing] * .33 : 0;
    if (!arpNow.empty() && (k != arpStep ? in >= sw : in >= sw + target[arpgate] * (1 - sw) * .98)) quiet();
    if (k != arpStep && in >= sw) { arpStep = k; arpBeat = !arpBeat; const float pv = PAT[(int) target[arppat]][(size_t) (k & 15)];
        if (pv > 0) { const int mode = (int) target[arpmode], oc = (int) target[arpoct]; const float vel = clamp((heldV.empty() ? .8f : heldV.back()) * pv, .05f, 1); if (mode != 4) std::sort(s.begin(), s.end()); const int m = (int) s.size() * oc; auto put = [&](int i) { const int nn = std::min(127, s[(size_t) i % s.size()] + 12 * (i / (int) s.size())); start(nn, vel, 0, false); arpNow.push_back(nn); };
            if (mode == 5) { const int o = arpPos % oc; for (int i = 0; i < (int) s.size(); ++i) put(i + o * (int) s.size()); }
            else { int i = mode == 1 ? m - 1 - arpPos % m : mode == 3 ? (int) (rng.uni() * (float) m) : arpPos % m; if (mode == 2) { const int c = std::max(1, 2 * m - 2), q = arpPos % c; i = q < m ? q : c - q; } put(std::min(std::max(i, 0), m - 1)); }
            ++arpPos; } }
    arpClock += n; }

// one control step of one voice; the oscillators inside run at twice the rate
void Engine::render(Voice& q, float* L, float* R, int n) {
    const float s1 = (float) sr, s2 = s1 * 2, ctl = (float) n / s1; const float* P = p; const Bank& B = *bank;
    q.age += ctl; if (q.gate || !mpe_) { const int c = q.chan & 15; q.bend += (cb[c] - q.bend) * .35f; q.press += (std::max(cp[c], cp[0]) - q.press) * .25f; q.slide += (cs[c] - q.slide) * .25f; }
    // --- modulation, once per step
    float d[NDST]{}; auto rate = [&](int r, int c, float m) { const float cl = CLK[(int) P[c]]; return cl > 0 ? ctl * (float) (tempo_ / 60) / cl : ctl * secs(clamp(P[r] + m, 0, 1), .02f, 3000) * (1 + q.rnd * .02f); };
    float src[NSRC] = {0, q.vel, ((float) q.note - 60) / 36, mwS, q.press, q.bend, q.fe.v, q.ae.v, q.l1.out, q.l2.out, l3.out, q.rnd, q.slide * 2 - 1};
    auto matrix = [&] { for (auto& x : d) x = 0; for (int m = 0; m < 6; ++m) { const int b = m1src + m * SLOT; const float s = src[(int) P[b]]; if (s != 0) for (int t = 0; t < 3; ++t) d[(int) P[b + 1 + t * 2]] += s * P[b + 2 + t * 2]; }
        d[(int) P[l1dst]] += src[S_LFO1] * P[l1amt]; d[(int) P[l2dst]] += src[S_LFO2] * P[l2amt]; const float f3 = P[l3fade] > .01f ? clamp(q.age / (P[l3fade] * P[l3fade] * 6), 0, 1) : 1.f; d[(int) P[l3dst]] += src[S_LFO3] * f3 * clamp(P[l3amt] + d[D_L3D], -1, 1); };
    matrix(); src[S_LFO1] = P[l1poly] > .5f || P[l1env] > .5f ? q.l1.run(rate(l1rate, l1clk, d[D_L1R]), (int) P[l1shape], P[l1cont], P[l1env] > .5f, rng) : g1.out; src[S_LFO2] = P[l2poly] > .5f || P[l2env] > .5f ? q.l2.run(rate(l2rate, l2clk, d[D_L2R]), (int) P[l2shape], P[l2cont], P[l2env] > .5f, rng) : g2.out; matrix();
    const float l1 = src[S_LFO1], l2 = src[S_LFO2], fe0 = q.fe.v;
    q.glide += ((float) q.note - q.glide) * (P[porta] > .001f ? coef(.35f * secs(P[porta], .008f, 260), 1 / ctl) : 1);
    const float ud = clamp(P[udet] + d[D_UDET], 0, 1), base = q.glide + P[octave] * 12 + (q.chan ? q.bend * 48 + cb[0] * P[bend_] : q.bend * P[bend_]) + q.off + q.uni * ud * ud * .6f + cube(d[D_PITCH]) * 48;
    auto hz = [&](float note) { return clamp(440 * std::exp2((note - 69) / 12), 4, s1 * .47f); };
    const float n1 = base + P[o1semi] + cube(P[l1o1]) * 24 * l1 + cube(d[D_P1]) * 48, n2 = base + P[o2semi] + cube(P[l1o2]) * 24 * l1 + P[o2detune] * P[o2detune] * .9f + cube(P[envp2]) * 48 * fe0 + cube(d[D_P2]) * 48, n3 = base + P[o3semi] + cube(P[l1o2]) * 24 * l1 - P[o3detune] * P[o3detune] * .9f + cube(d[D_P3]) * 48;
    const float i1 = hz(n1) / s2, i2 = hz(n2) / s2, i3 = hz(n3) / s2, vs = P[velshape] * (q.vel - .5f), sh1 = clamp(P[o1shape] + P[l2sh] * l2 + vs + d[D_SHAPE1], 0, 1), sh2 = clamp(P[o2shape] + P[l2sh] * l2 + vs + d[D_SHAPE2], 0, 1), w1 = clamp(P[o1wave] + P[l1pw] * l1 + d[D_WAVE1], 0, 1), w2 = clamp(P[o2wave] + P[l1pw] * l1 + d[D_WAVE2], 0, 1), w3 = clamp(P[o3wave] + P[l1pw] * l1, 0, 1);
    const float fm_ = clamp(P[fm] + P[l2fm] * l2 + P[envfm] * fe0 + P[velfm] * q.vel + d[D_FM], 0, 1), bal = clamp(P[balance] + d[D_BAL], -1, 1), f1o = (P[o1formant] + d[D_FORM1] * 24) / 12, f2o = (P[o2formant] + d[D_FORM2] * 24) / 12, r1 = std::exp2(f1o + w1 * 2), r2 = std::exp2(f2o + w2 * 2), z1 = 420 * std::exp2(f1o + w1 * 2), z2 = 420 * std::exp2(f2o + w2 * 2);
    const int m1 = (int) P[o1model], m2 = (int) P[o2model]; const float a1 = std::sqrt(.5f * (1 - bal)), a2 = std::sqrt(.5f * (1 + bal)), a3 = P[o3on] > .5f ? P[o3vol] * .7f : 0, sb_ = clamp(P[sub] + d[D_SUB], 0, 1), hsub1 = m1 == 1 ? sb_ : 0, hsub2 = m2 == 1 ? sb_ : 0, subv = m1 != 1 ? sb_ * .8f : 0; const bool syn = P[oscsync] > .5f; const float hs = syn ? std::exp2(fm_ * 3) : 1;
    const float ov = clamp(P[oscvol] + d[D_OSCVOL] + P[l1gain] * l1, -1, 1), og = ov < 0 ? (1 + ov) * (1 + ov) : 1, up = std::max(0.f, ov), drv = 1 + 2 * up + 15 * up * up, mka = 1 / std::pow(drv, .22f); const int st = (int) P[sat]; static const float MK[13] = {0, .32f, .02f, .10f, .10f, .10f, 0, .95f, 0, 0, 0, 0, 0}; const float mk = 1 / std::pow(drv, MK[st]);   // turned up, it gets thicker and about 3 dB louder, like an amp
    // --- filters. While both are taken together, resonance, envelope and keyfollow of the first count for the second as well
    const bool tw = P[both] > .5f; const float k0 = q.glide - 60, mpc = (q.slide - .5f) * 48 + (q.chan ? q.press * 24 : 0) + d[D_CUT] * 96, kf_1 = P[kf1], kf_2 = tw ? P[kf1] : P[kf2], ea = clamp(1 + P[velenv] * (q.vel - (P[velenv] > 0 ? 1.f : 0.f)) + d[D_ENV], -2, 2);
    const float t1 = P[cut1] + k0 * kf_1 * 1.27f + P[l2c1] * l2 * 64 + d[D_CUT1] * 96 + mpc, t2 = (P[cutlink] > .5f ? P[cut1] : 64) + P[cut2] + k0 * kf_2 * 1.27f + P[l2c2] * l2 * 64 + d[D_CUT2] * 96 + mpc; if (q.fresh) { q.c1 = t1; q.c2 = t2; }
    const float st1 = (t1 - q.c1) / (float) n, st2 = (t2 - q.c2) / (float) n, e1 = P[env1] * 127 * ea, e2 = (tw ? P[env1] : P[env2]) * 127 * ea * (P[pol2] > .5f ? -1.f : 1.f); const int fm1 = (int) P[mode1], fm2 = (int) P[mode2], rt = (int) P[routing]; const bool ana = fm1 >= 4;
    auto g_ = [&](float c, float rate_) { return std::tan(PI * clamp(75.3f * std::exp2(clamp(c, -40, 140) * .0655f) / rate_, .0001f, rate_ > s1 * 1.5f ? .249f : .4985f)); };
    const float rm = P[l1res] * l1 + d[D_RES], rs1 = clamp(P[res1] + rm, 0, 1), rs2 = clamp((tw ? P[res1] : P[res2]) + rm, 0, 1); auto dampOf = [](float r) { return 1.3666f * std::pow(1 - r, 1.35f) + .035f; }; const float kk1 = dampOf(rs1), kk2 = dampOf(rs2), so1 = rs1 * rs1 * .012f, so2 = rs2 * rs2 * .012f, lk1 = rs1 * 4.15f, fb = clamp(P[fbal] + d[D_FBAL], -1, 1), c1_ = 1 / (1 + rs1 * rs1 * .75f), c2_ = 1 / (1 + rs2 * rs2 * .75f);
    // --- envelopes: seconds into coefficients
    auto ac = [&](float x) { return 1.f / std::max(5.f, secs(x, .0004f, 20000) * s1); }; auto dc = [&](float x) { return coef(secs(x, .003f, 7000) * .24f, s1); }; auto sl = [&](float x) { return std::fabs(x) < .01f ? 0.f : (x > 0 ? 1.f : -1.f) / (secs(1 - std::fabs(x), .05f, 400) * s1); };
    const float fA = ac(P[fa]), fD = dc(P[fd]), fS = P[fs], fL = sl(P[fsl]), fR = dc(P[fr]), aA = ac(P[aa]), aD = dc(P[ad]), aS = P[as], aL = sl(P[asl]), aR = q.dying ? coef(.0011f, s1) : dc(P[ar]), snD = 1 - coef(.0016f, s1), boD = 1 - coef(.013f, s1), pu = clamp(P[punch] + d[D_PUNCH], 0, 1);
    const float pan = clamp(q.uni * P[uspread] + P[l2pan] * l2 + d[D_PAN], -1, 1), ve = P[velvol] >= 0 ? 1 - P[velvol] * (1 - q.vel) : 1 + P[velvol] * q.vel, am = ve * clamp(1 + d[D_AMP], 0, 2) * .30f / std::sqrt(std::max(1.f, P[unison] * .75f)), gl = std::cos((pan + 1) * PI / 4) * am * 1.414f, gr = std::sin((pan + 1) * PI / 4) * am * 1.414f; if (q.fresh) { q.gL = gl; q.gR = gr; q.fresh = false; } const float dl = (gl - q.gL) / (float) n, dr = (gr - q.gR) / (float) n;
    const float nc = P[ncolor], nzl = coef(1.f / (TAU * 9000 * std::pow(.03f, std::max(0.f, -nc))), s2), fmd = fm_ * fm_ * 1.6f, nv = clamp(P[noise] + d[D_NOISE], 0, 1), nzg = nv * nv * 1.2f, rg = rt == 3 ? 0 : clamp(P[ring] + d[D_RING], 0, 1) * 1.3f; const int fmm = (int) P[fmmode]; float g1_ = 0, g2_ = 0;
    // --- the saturation stage: curves, or one of the small filters and reducers
    const float bits = std::exp2(9 - 7.5f * up), lpc = 1 - std::exp(-TAU * secs(1 - up, 90, 200) / s2), hpc = 1 - std::exp(-TAU * secs(up, 20, 300) / s2); const int hold_ = 1 + (int) (st == 10 ? up * .5f / i1 : up * up * 90); const float smix = st == 0 ? 0 : st == 6 ? clamp((ov + 1) * 3, 0, 1) : clamp(ov * 10, 0, 1);
    auto stage = [&](float x) { return st <= 7 ? curve(st, x * drv) * mk : st == 8 ? std::round(x * bits) / bits : st <= 10 ? (--q.hold <= 0 ? (q.hold = hold_, q.sh = x) : q.sh) : (q.fz += (x - q.fz) * (st == 11 ? lpc : hpc), st == 11 ? q.fz : x - q.fz); };
    auto play = [&](Osc& o, int model, float inc, float shape, float wave, int tab, float ratio, float foz, float hsb, float mod, float ago) { switch (model) { case 1: return o.hyper(inc, shape, wave, hsb, hs); case 2: return o.wave(B, inc, tab, shape, wave, mod); case 3: return o.grain(B, inc, tab, shape, ratio, mod); case 4: return o.formant(B, inc, tab, shape, foz, s2, mod); default: return o.classic(B, inc, shape, wave, mod, ago); } };
    const bool need2 = a2 > .001f || rg > .001f;
    for (int i = 0; i < n; ++i) {
        const float fe = q.fe.run(fA, fD, fS, fL, fR), ae = q.ae.run(aA, aD, aS, aL, aR); if (!q.ae.st) break;
        for (int os = 0; os < 2; ++os) {
            const float x1 = play(q.o1, m1, i1, sh1, w1, (int) P[o1table], r1, z1, hsub1, 0, -1), wh = rng.bi(); q.nz += (wh - q.nz) * nzl; const float nzv = nc > 0 ? wh - q.nz * nc : lerp(wh, q.nz * 2, -nc);
            float mod = 0; if (fmd > 1e-5f && m2 != 1) { const float tri = 1 - 4 * std::fabs(q.o1.ph - .5f); mod = fmd * (fmm == 0 ? tri * .5f + .5f : fmm == 1 ? tri : fmm == 2 ? x1 : wh * .5f); }
            const float x2 = need2 ? play(q.o2, m2, i2, sh2, w2, (int) P[o2table], r2, z2, hsub2, mod, syn && m2 == 0 ? q.o1.wrapped : -1) : 0, x3 = a3 > 0 ? q.o3.classic(B, i3, P[o3shape], w3, 0, -1) : 0;
            float sb = 0; if (subv > 0) { const float si = i1 * .5f, bf = q.subp; q.subp += si; if (q.subp >= 1) { q.subp -= 1; if (P[subshape] < .5f) q.subb.step(2, clamp(q.subp / si, 0, 1)); } if (P[subshape] < .5f) { if (bf < .5f && q.subp >= .5f) q.subb.step(-2, clamp((q.subp - .5f) / si, 0, 1)); sb = q.subs.run(q.subp < .5f ? 1.f : -1.f, q.subb); } else sb = (1 - 4 * std::fabs(q.subp - .5f)) * 1.4f; }
            const float A = (x1 * a1 + sb * subv) * og, Bq = (x2 * a2 + x3 * a3) * og, C = nzv * nzg + x1 * x2 * rg;
            if (rt == 3) { q.da.push(A); q.db.push(Bq + C); } else q.da.push(A + Bq + C); }
        const float xa = q.da.out(), xb = rt == 3 ? q.db.out() : 0;
        if ((i & 1) == 0) { g1_ = g_(q.c1 + fe * e1, ana ? s2 : s1); g2_ = g_(q.c2 + fe * e2, s1); } q.c1 += st1; q.c2 += st2;
        auto F1 = [&](float x) { if (ana) return q.drv.run(x, 1, [&](float h) { return q.lad.run(h * drv * .75f, g1_, lk1, fm1 - 3) * 1.5f * mka; }); float y = q.f[0][0].run(x, g1_, kk1, fm1, so1) * c1_; if (rt == 1) y = q.f[0][1].run(y, g1_, 1.4f, fm1, 0); return q.drv.run(y, smix, stage); };
        auto F2 = [&](float x) { return q.f[1][0].run(x, g2_, kk2, fm2, so2) * c2_; };
        float yl, yr; if (rt == 3) { const float a = F1(xa) * (1 - std::max(0.f, fb)), b = F2(xb) * (1 + std::min(0.f, fb)), w = P[uspread]; yl = lerp((a + b) * .7f, a * 1.2f, w); yr = lerp((a + b) * .7f, b * 1.2f, w); }
        else { const float a = F1(xa); if (rt == 2) yl = yr = a * std::min(1.f, 1 - fb) * .75f + F2(xa) * std::min(1.f, 1 + fb) * .75f; else { const float b = F2(fb > 0 ? lerp(a, xa, fb) : a); yl = yr = fb < 0 ? lerp(b, a, -fb) : b; } }
        if (st == 7) { q.dcy = yl - q.dcx + .9975f * q.dcy; q.dcx = yl; yl = yr = rt == 3 ? yl : q.dcy; }
        q.snap *= snD; q.body *= boD; const float e = ae * ae * (.35f + .65f * ae) * (1 + pu * (1.3f * q.snap + 1.5f * q.body)); L[i] += yl * e * q.gL; R[i] += yr * e * q.gR; q.gL += dl; q.gR += dr; }
}

void Engine::process(float* L, float* R, int n, double bpm, double ppq) {
    const int STEP = 16; tempo_ = bpm = std::max(20., bpm); for (int at = 0; at < n; at += STEP) {
        const int m = std::min(STEP, n - at); const float c = 1 - std::pow(.935f, (float) m / 16), cs_ = 1 - std::pow(.965f, (float) m / 16);
        for (int i = 0; i < NPARAM; ++i) { const float t = target[i]; if (p[i] != t) p[i] = INFO[i].kind != LIN || std::fabs(t - p[i]) < 1e-5f * (INFO[i].hi - INFO[i].lo) ? t : p[i] + (t - p[i]) * (i >= dist || i == volume || i == cut1 || i == cut2 ? cs_ : c); }
        mwS += (mw - mwS) * .15f; const double q = ppq < 0 ? -1 : ppq + at * bpm / (60 * sr); arpTick(m, bpm, q); const float ct = (float) m / (float) sr;
        auto go = [&](Lfo& l, int r, int k, int s, int cn) { const float cl = CLK[(int) p[k]]; if (cl > 0 && q >= 0) { const float ph = (float) (std::fmod(q, (double) cl) / cl); if (ph < l.ph) l.ph = ph - 1e-6f + 1; else l.ph = ph; return l.run(0, (int) p[s], cn < 0 ? 0 : p[cn], false, rng); } return l.run(cl > 0 ? ct * (float) (bpm / 60) / cl : ct * secs(p[r], .02f, 3000), (int) p[s], cn < 0 ? 0 : p[cn], false, rng); };
        lfoOut[0] = go(g1, l1rate, l1clk, l1shape, l1cont); lfoOut[1] = go(g2, l2rate, l2clk, l2shape, l2cont); lfoOut[2] = go(l3, l3rate, l3clk, l3shape, -1);
        for (int i = 0; i < m; ++i) L[at + i] = R[at + i] = 0;
        bool any = false; for (auto& w : v) if (w.ae.st) { any = true; render(w, L + at, R + at, m); }
        if (any && !std::isfinite(L[at] + R[at] + L[at + m - 1] + R[at + m - 1])) { for (auto& w : v) w = Voice(); for (int i = 0; i < m; ++i) L[at + i] = R[at + i] = 0; }
        if (any) idle = 0; else if (idle > (int) (sr * 4.5)) continue;     // silence costs nothing
        fx.block(L + at, R + at, m, p, bpm, q); if (!any) { float pk = 0; for (int i = 0; i < m; ++i) pk = std::max(pk, std::fabs(L[at + i]) + std::fabs(R[at + i])); idle = pk > 2e-6f ? 0 : idle + m; } }
}
}
