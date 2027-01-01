#include "Engine.h"
namespace mfs {
static float secs(float x, float lo, float ratio) { return lo * std::pow(ratio, x); }
// an LFO's speed in Hz. Measured on a real one: 1.15 at 52, 5.0 at 95, 7.0 at 102 of 127; a modulation of 1 is eight octaves
static float lfoHz(float x, float mod) { static const float X[] = {0, 52 / 127.f, 95 / 127.f, 102 / 127.f, 1}, Y[] = {-3.5f, .14f, 1.603f, 1.939f, 3.14f}; int i = 0; while (i < 3 && x > X[i + 1]) ++i; return std::min(120.f, std::exp(lerp(Y[i], Y[i + 1], (x - X[i]) / (X[i + 1] - X[i])) + mod * 5.545f)); }
static float coef(float t, float sr) { return -std::expm1(-1.f / std::max(1.f, t * sr)); }
static float cube(float x) { return x * std::fabs(x) * std::fabs(x); }

// contour: sine to triangle or square, triangle to falling or rising saw, saw hollow or bulging, square's width
float Lfo::run(float inc, int shape, float c, bool env, Rng& r) {
    if (!done) ph += inc;
    if (ph >= 1) { if (env) { ph = .99999f; done = true; } else ph -= std::floor(ph); a = b; b = r.bi(); }
    const float q = env && shape == 0 ? ph * .5f : env && shape == 1 ? ph + .75f : ph;      // as an envelope: once up and down again
    float x = 0;
    switch (shape) {
        case 0: { x = std::sin(TAU * q); if (c < 0) { const float t = std::asin(x) * (2 / PI); x = lerp(x, t, -c); } else if (c > 0) x = std::tanh(x * (1 + 14 * c * c)) / std::tanh(1 + 14 * c * c); break; }
        case 1: { float w = q + .25f; w -= std::floor(w); const float m = clamp(.5f + .5f * c, .01f, .99f); x = w < m ? 2 * w / m - 1 : 1 - 2 * (w - m) / (1 - m); break; }
        case 2: x = 2 * std::pow(1 - ph, std::exp2(-2.f * c)) - 1; break;
        case 3: x = ph < .5f + .48f * c ? 1.f : -1.f; break;
        case 4: x = a; break;
        default: x = lerp(a, b, ph * ph * (3 - 2 * ph)); }
    if (env) { x = shape == 0 ? std::fabs(x) : x * .5f + .5f; if (done && shape < 4) x = 0; }
    return out = x; }

Engine::Engine() : bank(Bank::get()) { keys.reserve(256); arpNow.reserve(256); chord.reserve(256);      // (nothing is allocated while it plays)
    for (auto& x : cs) x = .5f; init(); prepare(48000, 512); }
void Engine::prepare(double s, int) { sr = s; fx.prepare(s); reset(); }
void Engine::reset() { for (auto& q : v) q = Voice(); fx.clear(); keys.clear(); arpNow.clear(); arpStep = -1; dip = 1; rampLeft = 0; std::memcpy(p, target, sizeof p); std::memcpy(aim, target, sizeof p); idle = 1 << 24; }
int Engine::active() const { int n = 0; for (auto& q : v) n += q.ae.st != 0; return n; }

// A key and its voices. Whatever happens in between (another key mode, ARP, HOLD, another program), a voice without its key is let go: reconcile().
void Engine::release(Voice& q) { q.gate = q.sustained = false; q.fe.off(); q.ae.off(); }
Engine::Key* Engine::find(int note, int chan) { for (auto& k : keys) if (k.note == note && k.chan == chan) return &k; return nullptr; }

void Engine::start(int note, float vel, int chan, bool legato, bool back) {
    if (!active()) for (int i = 0; i < NPARAM; ++i) if (i < dist || i == volume) p[i] = aim[i] = target[i];          // nothing sounds: a new sound is there at once, not on its way
    const int uni = (int) target[unison], km = (int) target[keymode], lim = (int) target[limit]; idle = 0; const bool slide_ = target[porta] > .001f && (km == 0 || km == 1 || km == 3 || legato);
    if (km && legato) { bool any = false; for (auto& q : v) if (q.ae.st && q.gate && !q.dying) { any = true; q.note = note; q.chan = chan; q.sustained = false; if (!slide_) q.glide = (float) note; if (km < 3 && !back) { q.fe.on(); q.ae.on(); q.vel = vel; q.snap = q.body = 1; } } if (any || back) { last = (float) note; return; } }
    auto kill = [](Voice& q) { q.dying = true; q.gate = q.sustained = false; q.ae.off(); q.fe.off(); };
    if (km) { for (auto& q : v) if (q.ae.st && !q.dying) kill(q); } else for (auto& q : v) if (q.ae.st && q.sustained && q.note == note && q.chan == chan) release(q);       // (struck again under the pedal: the old one rings out)
    for (int u = 0; u < std::min(uni, std::max(1, lim)); ++u) {
        int n = 0; Voice* old = nullptr; for (auto& q : v) if (q.ae.st && !q.dying) { ++n; if (!old || q.gate < old->gate || (q.gate == old->gate && q.born < old->born)) old = &q; }
        if (n >= lim && old) kill(*old);                                // the limit: the oldest fades in 2 ms, it is never cut
        Voice* b = nullptr; for (auto& q : v) if (!q.ae.st) { b = &q; break; } if (!b) for (auto& q : v) if (q.dying && (!b || q.ae.v < b->ae.v)) b = &q; if (!b) b = &v[0];
        *b = Voice(); Voice& q = *b; q.note = note; q.chan = chan; q.vel = vel; q.gate = true; q.arp = arping; q.born = ++count; q.rnd = rng.bi(); q.glide = slide_ ? last : (float) note;
        q.uni = uni > 1 ? 2.f * (float) u / (float) (uni - 1) - 1 : 0; q.pan = flip ? -q.uni : q.uni; q.part = u; tune += .3777f; tune -= std::floor(tune); q.off = (tune - .5f) * .086f;          // every voice a little off: 4.3 cents either way, as measured over 26 notes
        const float pi = target[phinit]; auto fr = [](float x) { return x - std::floor(x); }; const float sp = uni > 1 ? .37f * (float) u * pi : 0; q.o1.start(rng, pi > .004f ? fr(sp) : -1); q.o2.start(rng, pi > .004f ? fr(pi + sp) : -1); q.o3.start(rng, pi > .004f ? fr(1 - pi + sp) : -1); q.subp = pi > .004f ? 0 : rng.uni();
        q.l1.ph = target[l1env] > .5f ? 0 : fr(g1.ph + target[ulfo] * (float) u / (float) uni); q.l2.ph = target[l2env] > .5f ? 0 : fr(g2.ph + target[ulfo] * (float) u / (float) uni); q.l1.a = rng.bi(); q.l1.b = rng.bi(); q.l2.a = rng.bi(); q.l2.b = rng.bi();
        q.bend = cb[chan & 15]; q.press = cp[chan & 15]; q.slide = cs[chan & 15]; q.snap = q.body = 1; q.fe.on(); q.ae.on(); }
    flip = !flip; last = (float) note; }                                  // (the sharp side of a unison is left, then right: no sound leans)
void Engine::stop(int note, int chan) { for (auto& q : v) if (q.gate && q.note == note && q.chan == chan) { if (ped && !q.arp) q.sustained = true; else release(q); } }

void Engine::noteOn(int note, float vel, int chan) {
    if (vel <= 0) { noteOff(note, chan); return; } const bool ar = target[arp] > .5f; idle = 0;
    if (target[hold] > .5f) { bool down = false; for (auto& k : keys) down |= !k.latched; if (!down) { if (!ar) for (auto& k : keys) for (auto& q : v) if (q.gate && !q.arp && q.note == k.note && q.chan == k.chan) release(q); if (!keys.empty() && ar) arpPos = 0; keys.clear(); } }      // a new chord takes the held one's place
    long long first = clock, again = -1; if (Key* k = find(note, chan)) { if (!k->latched) { first = k->first; again = clock; } keys.erase(keys.begin() + (k - keys.data())); if (!ar && target[keymode] < .5f) for (auto& q : v) if (q.gate && !q.arp && q.note == note && q.chan == chan) release(q); }
    const bool legato = !keys.empty(); if (keys.size() >= 128) keys.erase(keys.begin()); keys.push_back({note, chan, vel, first, again, false});
    if (!ar) start(note, vel, chan, legato); }
void Engine::noteOff(int note, int chan) {
    Key* k = find(note, chan); if (!k || k->latched) { if (!k) stop(note, chan); return; }
    // the next chord shares this note and its start came before the old end: that end isn't the new note's. (Two starts at once are one note sent twice: its end counts.)
    if (k->again >= 0 && (double) (clock - k->again) < .021 * sr && (double) (k->again - k->first) > .005 * sr) { k->first = k->again; k->again = -1; return; }
    if (target[hold] > .5f) { k->latched = true; return; }
    const bool top = k == &keys.back(); keys.erase(keys.begin() + (k - keys.data())); if (target[arp] > .5f) return;
    if (target[keymode] > .5f && !keys.empty()) { if (top) { const Key b = keys.back(); start(b.note, b.vel, b.chan, true, true); } return; }      // back to the key below, without striking it
    stop(note, chan); }
void Engine::allOff() { keys.clear(); ped = false; for (auto& q : v) if (q.ae.st) release(q); }
void Engine::panic() { allOff(); for (auto& q : v) q = Voice(); fx.clear(); arpNow.clear(); arpPos = 0; arpStep = -1; arpClock = 0; for (int i = 0; i < 16; ++i) { cb[i] = cp[i] = 0; cs[i] = .5f; } mw = 0; }
void Engine::pedal(bool on) { ped = on; if (!on) for (auto& q : v) if (q.sustained) release(q); }
void Engine::reconcile() {
    const bool ar = target[arp] > .5f; for (auto& q : v) if (q.ae.st && q.gate && !q.dying) {
        if (q.sustained) { if (!ped) release(q); continue; }
        const bool mine = q.arp ? std::find(arpNow.begin(), arpNow.end(), q.note) != arpNow.end() : !ar && find(q.note, q.chan); if (!mine) { if (ped && !q.arp) q.sustained = true; else release(q); } } }

void Engine::arpTick(int n, double bpm, double ppq) {
    if (!(target[hold] > .5f)) for (size_t i = keys.size(); i-- > 0;) if (keys[i].latched) keys.erase(keys.begin() + (long) i);
    auto quiet = [&] { for (int k : arpNow) for (auto& q : v) if (q.gate && q.arp && q.note == k) release(q); arpNow.clear(); };
    if (!(target[arp] > .5f)) { if (arpWas) quiet(); arpWas = false; emptySince = clock - (1LL << 30); return; } if (!arpWas) { arpWas = true; arpClock = 0; arpStep = -1; arpPos = 0; }
    auto& s = chord; s.clear(); for (auto& k : keys) if (std::find(s.begin(), s.end(), k.note) == s.end()) s.push_back(k.note);
    if (s.empty()) { if (!wasEmpty) { wasEmpty = true; emptySince = clock; } quiet(); if ((double) (clock - emptySince) > .02 * sr) { arpClock = 0; arpStep = -1; arpPos = 0; } else arpClock += n; return; } wasEmpty = false;      // (a part that ends where the next begins: the pattern rolls on)
    static const float PAT[8][16] = {{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}, {1,0,.7f,.8f,1,0,.7f,.8f,1,0,.7f,.8f,1,0,.7f,.8f}, {0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1}, {1,0,0,1,0,0,1,0,1,0,0,1,0,0,1,0}, {1,.5f,.8f,1,.45f,.9f,.5f,1,.8f,.5f,1,.6f,.9f,.45f,1,.7f}, {1,1,0,1,1,0,1,0,1,1,0,1,0,1,1,1}, {1,0,0,1,0,0,1,0,0,1,0,0,1,0,.7f,0}, {1,0,.8f,0,0,1,0,.7f,1,0,0,.8f,0,1,.6f,0}};
    const double D = ARPRATE[(int) target[arprate]], pos = ppq >= 0 ? ppq / D : arpClock * bpm / (60 * sr * D); long k = (long) std::floor(pos + 1e-9); double in = pos - (double) k; if (arpStep >= 0 && k == arpStep - 1 && in > .9) { k = arpStep; in = 0; }          // (the host's position wobbles: not a step back)
    if (arpStep < 0 && ppq >= 0 && in > .5) arpStep = k;                                                         // (begun late in a step: wait for the next)
    const double sw = (k & 1) ? target[arpswing] * .33 : 0;
    if (!arpNow.empty() && (k != arpStep ? in >= sw : in >= sw + target[arpgate] * (1 - sw) * .98)) quiet();
    if (k != arpStep && in >= sw) { arpStep = k; arpBeat = !arpBeat; const float pv = PAT[(int) target[arppat]][(size_t) (k & 15)];
        if (pv > 0) { const int mode = (int) target[arpmode], oc = (int) target[arpoct]; const float vel = clamp(keys.back().vel * pv, .05f, 1); if (mode != 4) std::sort(s.begin(), s.end()); const int m = (int) s.size() * oc; auto put = [&](int i) { const int nn = std::min(127, s[(size_t) i % s.size()] + 12 * (i / (int) s.size())); arping = true; start(nn, vel, 0, false); arping = false; arpNow.push_back(nn); };
            if (mode == 5) { const int o = arpPos % oc; for (int i = 0; i < (int) s.size(); ++i) put(i + o * (int) s.size()); }
            else { int i = mode == 1 ? m - 1 - arpPos % m : mode == 3 ? (int) (rng.uni() * (float) m) : arpPos % m; if (mode == 2) { const int c = std::max(1, 2 * m - 2), q = arpPos % c; i = q < m ? q : c - q; } put(std::min(std::max(i, 0), m - 1)); }
            ++arpPos; } }
    arpClock += n; }

// what can't glide: another wave, filter or saturation is changed while the voices hold their breath (3 ms down, 3 ms up)
static constexpr int SWITCHES[] = {unison, o1model, o2model, o1table, o2table, o3on, oscsync, fmmode, subshape, mode1, mode2, routing, sat, cutlink, both, pol2};
// what takes effect at once: the envelopes' times and the start of a note
static constexpr int ATONCE[] = {fa, fd, fsl, fr, aa, ad, asl, ar, punch, phinit, porta};
bool Engine::switched() const { for (int i : SWITCHES) if (p[i] != target[i]) return true; return false; }

// one control step of one voice; the oscillators inside run at twice the rate

void Engine::render(Voice& q, float* L, float* R, int n) {
    const float s1 = (float) sr, s2 = s1 * 2, ctl = (float) n / s1; const float* P = p; const Bank& B = *bank;
    q.age += ctl; if (q.gate || !mpe_) { const int c = q.chan & 15; q.bend += (cb[c] - q.bend) * .35f; q.press += (std::max(cp[c], cp[0]) - q.press) * .25f; q.slide += (cs[c] - q.slide) * .25f; }
    // --- modulation, once per step
    float d[NDST]{}; auto rate = [&](int r, int c, float m) { const float cl = CLK[(int) P[c]]; return cl > 0 ? ctl * (float) (tempo_ / 60) / cl : ctl * lfoHz(P[r], m) * (1 + q.rnd * .02f); };
    float src[NSRC] = {0, q.vel, ((float) q.note - 60) / 36, mwS, q.press, q.bend, q.fe.v, q.ae.v, q.l1.out, q.l2.out, l3.out, q.rnd, q.slide * 2 - 1};
    auto matrix = [&] { for (auto& x : d) x = 0; for (int m = 0; m < 6; ++m) { const int b = m1src + m * SLOT; const float s = src[(int) P[b]]; if (s != 0) for (int t = 0; t < 3; ++t) d[(int) P[b + 1 + t * 2]] += s * P[b + 2 + t * 2]; }
        d[(int) P[l1dst]] += src[S_LFO1] * P[l1amt]; d[(int) P[l2dst]] += src[S_LFO2] * P[l2amt]; const float f3 = P[l3fade] > .01f ? clamp(q.age / (P[l3fade] * P[l3fade] * 6), 0, 1) : 1.f; d[(int) P[l3dst]] += src[S_LFO3] * f3 * clamp(P[l3amt] + d[D_L3D], -1, 1); };
    matrix(); src[S_LFO1] = P[l1poly] > .5f || P[l1env] > .5f ? q.l1.run(rate(l1rate, l1clk, d[D_L1R]), (int) P[l1shape], P[l1cont], P[l1env] > .5f, rng) : g1.out; src[S_LFO2] = P[l2poly] > .5f || P[l2env] > .5f ? q.l2.run(rate(l2rate, l2clk, d[D_L2R]), (int) P[l2shape], P[l2cont], P[l2env] > .5f, rng) : g2.out; matrix();
    const float l1 = src[S_LFO1], l2 = src[S_LFO2], fe0 = q.fe.v;
    q.glide += ((float) q.note - q.glide) * (P[porta] > .001f ? coef(.35f * secs(P[porta], .008f, 260), 1 / ctl) : 1);
    const float ud = clamp(P[udet] + d[D_UDET], 0, 1), base = q.glide + P[octave] * 12 + (q.chan ? q.bend * 48 + cb[0] * P[bend_] : q.bend * P[bend_]) + q.off + q.uni * ud * ud * .203f * std::exp2((60 - q.glide) / 48) + cube(d[D_PITCH]) * 48;
    auto hz = [&](float note) { return clamp(440 * std::exp2((note - 69) / 12), 4, s1 * .47f); };
    const float dt_ = std::exp2((60 - q.glide) / 92);      // in cents, everything is a little tighter higher up
    const float n1 = base + P[o1semi] + cube(P[l1o1]) * 24 * l1 + cube(d[D_P1]) * 48, n2 = base + P[o2semi] + cube(P[l1o2]) * 24 * l1 + P[o2detune] * P[o2detune] * .46f * dt_ + cube(P[envp2]) * 48 * fe0 + cube(d[D_P2]) * 48, n3 = base + P[o3semi] + cube(P[l1o2]) * 24 * l1 - P[o3detune] * P[o3detune] * .46f * dt_ + cube(d[D_P3]) * 48;
    const float i1 = hz(n1) / s2, i2 = hz(n2) / s2, i3 = hz(n3) / s2, vs = P[velshape] * (q.vel - .5f), sh1 = clamp(P[o1shape] + P[l2sh] * l2 + vs + d[D_SHAPE1], 0, 1), sh2 = clamp(P[o2shape] + P[l2sh] * l2 + vs + d[D_SHAPE2], 0, 1), w1 = clamp(P[o1wave] + P[l1pw] * .5f * l1 + d[D_WAVE1], 0, 1), w2 = clamp(P[o2wave] + P[l1pw] * .5f * l1 + d[D_WAVE2], 0, 1), w3 = clamp(P[o3wave] + P[l1pw] * .5f * l1 + d[D_WAVE2], 0, 1);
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
    auto ac = [&](float x) { return 1.f / std::max(5.f, secs(x, .0004f, 20000) * s1); }; auto dc = [&](float x) { return coef(.0015f + 17 * std::pow(x, 3.05f), s1); }; /* measured: loudness falls with 40 ms at 23 of 127, 45 ms at 25 */ auto sl = [&](float x) { return std::fabs(x) < .01f ? 0.f : (x > 0 ? 1.f : -1.f) / (secs(1 - std::fabs(x), .65f, 150) * s1); };
    const float fA = ac(P[fa]), fD = dc(P[fd]), fS = P[fs], fL = sl(P[fsl]), fR = dc(P[fr]), aA = ac(P[aa]), aD = dc(P[ad]), aS = std::pow(P[as], .385f) /* so that half the knob is half the loudness */, aL = sl(P[asl]), aR = q.dying ? coef(.0011f, s1) : dc(P[ar]), snD = 1 - coef(.0016f, s1), boD = 1 - coef(.013f, s1), pu = clamp(P[punch] + d[D_PUNCH], 0, 1);
    const float pan = clamp((rt == 3 ? 0.f : q.pan * P[uspread]) + P[l2pan] * l2 + d[D_PAN], -1, 1), ve = P[velvol] >= 0 ? 1 - P[velvol] * (1 - q.vel) : 1 + P[velvol] * q.vel, am = ve * clamp(1 + d[D_AMP], 0, 2) * .30f / std::sqrt(std::max(1.f, P[unison] * .75f)), gl = std::cos((pan + 1) * PI / 4) * am * 1.414f, gr = std::sin((pan + 1) * PI / 4) * am * 1.414f; if (q.fresh) { q.gL = gl; q.gR = gr; q.fresh = false; } const float dl = (gl - q.gL) / (float) n, dr = (gr - q.gR) / (float) n;
    const float nc = P[ncolor], nzl = coef(1.f / (TAU * 9000 * std::pow(.03f, std::max(0.f, -nc))), s2), fmd = fm_ * fm_ * 1.6f, fmi = m2 == 0 ? 24.8f * std::pow(fm_, 2.3f) : 0.f /* a pulse or saw is bent in its speed */, nv = clamp(P[noise] + d[D_NOISE], 0, 1), nzg = nv * nv * 1.2f, rg = rt == 3 ? 0 : clamp(P[ring] + d[D_RING], 0, 1) * 1.3f; const int fmm = (int) P[fmmode]; float g1_ = 0, g2_ = 0;
    // --- the saturation stage: curves, or one of the small filters and reducers
    const float bits = std::exp2(9 - 7.5f * up), lpc = 1 - std::exp(-TAU * secs(1 - up, 90, 200) / s2), hpc = 1 - std::exp(-TAU * secs(up, 20, 300) / s2); const int hold_ = 1 + (int) (st == 10 ? up * .5f / i1 : up * up * 90); const float smix = st == 0 ? 0 : st == 6 ? clamp((ov + 1) * 3, 0, 1) : clamp(ov * 10, 0, 1);
    auto stage = [&](float x) { return st <= 7 ? curve(st, x * drv) * mk : st == 8 ? std::round(x * bits) / bits : st <= 10 ? (--q.hold <= 0 ? (q.hold = hold_, q.sh = x) : q.sh) : (q.fz += (x - q.fz) * (st == 11 ? lpc : hpc), st == 11 ? q.fz : x - q.fz); };
    auto play = [&](Osc& o, int model, float inc, float shape, float wave, int tab, float ratio, float foz, float hsb, float mod, float ago) { switch (model) { case 1: return o.hyper(inc, shape, wave, hsb, hs); case 2: return o.wave(B, inc, tab, shape, wave, mod); case 3: return o.grain(B, inc, tab, shape, ratio, mod); case 4: return o.formant(B, inc, tab, shape, foz, s2, mod); default: return o.classic(B, inc, shape, wave, mod, ago); } };
    const bool need2 = a2 > .001f || rg > .001f;
    for (int i = 0; i < n; ++i) {
        const float fe = q.fe.run(fA, fD, fS, fL, fR), ae = q.ae.run(aA, aD, aS, aL, aR); if (!q.ae.st) break;
        for (int os = 0; os < 2; ++os) {
            const float x1 = play(q.o1, m1, i1, sh1, w1, (int) P[o1table], r1, z1, hsub1, 0, -1), wh = rng.bi(); q.nz += (wh - q.nz) * nzl; const float nzv = nc > 0 ? wh - q.nz * nc : lerp(wh, q.nz * 2, -nc);
            float mod = 0; if (fmd > 1e-5f && m2 != 1) { const float tri = 1 - 4 * std::fabs(q.o1.ph - .5f); if (m2 == 0) mod = fmi * (fmm == 0 ? .5f - tri * .5f : fmm == 1 ? -tri : fmm == 2 ? x1 : wh); else mod = fmd * (fmm == 0 ? tri * .5f + .5f : fmm == 1 ? tri : fmm == 2 ? x1 : wh * .5f); }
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
    const int STEP = 16; rampLeft = n; tempo_ = bpm = std::max(20., bpm); for (int at = 0; at < n; at += STEP) {
        const int m = std::min(STEP, n - at); const float c = 1 - std::pow(.935f, (float) m / 16), cs_ = 1 - std::pow(.965f, (float) m / 16);
        const float part = rampLeft > m ? (float) m / (float) rampLeft : 1.f; rampLeft = std::max(0, rampLeft - m);      // a knob's way is spread over the host's whole block
        const bool sw = switched(), alive = active() > 0; if (sw && alive && dip > 0) dip = std::max(0.f, dip - (float) m / (.003f * (float) sr)); else { if (sw) { if (p[mode1] != target[mode1] || p[mode2] != target[mode2] || p[routing] != target[routing]) for (auto& q : v) { for (auto& a : q.f) for (auto& b : a) b = {}; q.lad = {}; }      // another kind of filter starts empty, or it rings with what the old one held
            const int uw = (int) p[unison], un = (int) target[unison]; for (int i = 0; i < NPARAM; ++i) p[i] = aim[i] = target[i];
            for (auto& q : v) { q.fresh = true; if (q.dying || (un < uw && q.part >= un)) q.ae = {}; else if (un < uw) { const float way = q.uni * q.pan < 0 ? -1.f : 1.f; q.uni = un > 1 ? 2.f * (float) q.part / (float) (un - 1) - 1 : 0; q.pan = way * q.uni; } } } if (dip < 1)      // (all of it while it is silent: no knob has to travel afterwards)
            dip = alive ? std::min(1.f, dip + (float) m / (.003f * (float) sr)) : 1; }
        for (int i : ATONCE) p[i] = aim[i] = target[i];
        for (int i = 0; i < NPARAM; ++i) { if (aim[i] != target[i]) aim[i] += (target[i] - aim[i]) * part; const float t = aim[i]; if (p[i] == t) continue; if (INFO[i].kind != LIN) { if (std::find(std::begin(SWITCHES), std::end(SWITCHES), i) == std::end(SWITCHES)) p[i] = aim[i] = target[i]; else aim[i] = target[i]; continue; } p[i] = std::fabs(t - p[i]) < 1e-5f * (INFO[i].hi - INFO[i].lo) ? t : p[i] + (t - p[i]) * (i >= dist || i == volume || i == cut1 || i == cut2 ? cs_ : c); }
        mwS += (mw - mwS) * .15f; const double q = ppq < 0 ? -1 : ppq + at * bpm / (60 * sr); arpTick(m, bpm, q); reconcile(); clock += m; const float ct = (float) m / (float) sr;
        auto go = [&](Lfo& l, int r, int k, int s, int cn) { const float cl = CLK[(int) p[k]]; if (cl > 0 && q >= 0) { const float ph = (float) (std::fmod(q, (double) cl) / cl); if (ph < l.ph) l.ph = ph - 1e-6f + 1; else l.ph = ph; return l.run(0, (int) p[s], cn < 0 ? 0 : p[cn], false, rng); } return l.run(cl > 0 ? ct * (float) (bpm / 60) / cl : ct * lfoHz(p[r], 0), (int) p[s], cn < 0 ? 0 : p[cn], false, rng); };
        lfoOut[0] = go(g1, l1rate, l1clk, l1shape, l1cont); lfoOut[1] = go(g2, l2rate, l2clk, l2shape, l2cont); lfoOut[2] = go(l3, l3rate, l3clk, l3shape, -1);
        for (int i = 0; i < m; ++i) L[at + i] = R[at + i] = 0;
        bool any = false; for (auto& w : v) if (w.ae.st) { any = true; render(w, L + at, R + at, m); }
        if (any && (dip < 1 || dipWas < 1)) { const float d0 = dipWas * dipWas * (3 - 2 * dipWas), d1 = dip * dip * (3 - 2 * dip); for (int i = 0; i < m; ++i) { const float g = d0 + (d1 - d0) * (float) (i + 1) / (float) m; L[at + i] *= g; R[at + i] *= g; } } dipWas = dip;
        if (any && !std::isfinite(L[at] + R[at] + L[at + m - 1] + R[at + m - 1])) { for (auto& w : v) w = Voice(); for (int i = 0; i < m; ++i) L[at + i] = R[at + i] = 0; }
        if (any) idle = 0; else if (idle > (int) (sr * 4.5)) continue;     // silence costs nothing
        fx.block(L + at, R + at, m, p, bpm, q); if (!any) { float pk = 0; for (int i = 0; i < m; ++i) pk = std::max(pk, std::fabs(L[at + i]) + std::fabs(R[at + i])); idle = pk > 2e-6f ? 0 : idle + m; } }
}
}
