// The sounds it comes with: INIT and a few to learn from. Everything else is the player's own.
#pragma once
#include "Params.h"
#include <vector>
namespace mfs {
struct Set { int id; float v; };
struct Factory { const char* name; const char* cat; std::vector<Set> set; };
inline const std::vector<Factory>& factory() {
    static const std::vector<Factory> F = {
        {"INIT", "INIT", {}},
        // a wall of three pulses that never stand still: one LFO breathes on all of them, a second, quicker one on two and three, and four voices of it stand side by side
        {"SIGNATURE POLY - Sick Leave", "POLY", {{o1model,0},{o1shape,1},{o1wave,.30f},{o2model,0},{o2shape,1},{o2wave,.52f},{o2detune,.24f},{o3on,1},{o3shape,1},{o3wave,.40f},{o3detune,.30f},{o3vol,.55f},{balance,.06f},{sub,.16f},{phinit,0},{l1rate,.60f},{l1shape,0},{l1pw,.55f},{l2rate,.70f},{l2shape,1},{l2dst,D_WAVE2},{l2amt,.24f},{m2src,S_KEY},{m2d1,D_L1R},{m2a1,.12f},{m2d2,D_L2R},{m2a2,.16f},{mode1,0},{routing,0},{both,1},{cut1,84},{cut2,4},{res1,.07f},{env1,.38f},{kf1,.38f},{velenv,.35f},{fa,0},{fd,.66f},{fs,.52f},{fr,.50f},{sat,1},{oscvol,.08f},{aa,.12f},{ad,.72f},{as,.80f},{ar,.34f},{unison,4},{udet,.64f},{uspread,1},{character,.35f},{chomix,.14f},{chorate,.24f},{dlmix,.40f},{dlclk,9},{dlmode,2},{dlfb,.28f},{dlcol,-.25f},{rvmix,.30f},{rvtime,.55f},{rvsize,.60f},{rvdamp,.35f},{m1src,S_WHEEL},{m1d1,D_ENV},{m1a1,-.55f},{m1d2,D_CUT},{m1a2,-.12f},{volume,.54f}}},
        // a tick of ice, and the cold hall it was struck in: the note itself is gone at once, what stays is wind through a narrow filter that follows the key, so that the air is in tune
        {"SIGNATURE PAD - Shivers", "PAD", {{o1model,0},{o1shape,0},{o1wave,0},{o2model,2},{o2table,7},{o2shape,.12f},{o2wave,.08f},{o2semi,12},{balance,-.80f},{noise,.80f},{ncolor,-.10f},{routing,3},{both,0},{cutlink,0},{mode1,0},{cut1,96},{kf1,.50f},{res1,.05f},{env1,.10f},{mode2,2},{cut2,-36},{kf2,1},{res2,.89f},{env2,0},{fbal,.06f},{sat,0},{fa,0},{fd,.40f},{fs,0},{fr,.50f},{aa,.10f},{ad,.22f},{as,.13f},{ar,.58f},{punch,.10f},{velvol,.50f},{uspread,0},{l2rate,.42f},{l2shape,5},{l2pan,.30f},{l3dst,D_NOISE},{l3amt,.20f},{l3rate,.30f},{l3shape,0},{l3fade,.45f},{chomix,.22f},{chorate,.16f},{chodepth,.50f},{dlmix,.30f},{dlclk,10},{dlmode,2},{dlfb,.45f},{dlcol,-.45f},{rvmix,.64f},{rvtime,.90f},{rvsize,1},{rvdamp,.42f},{m1src,S_WHEEL},{m1d1,D_NOISE},{m1a1,.35f},{m1d2,D_SHAPE2},{m1a2,.55f},{volume,.95f}}},
        // a section, not a trumpet: a thin pulse beside a saw, one desk on the left and one on the right; LFO 2 runs once per note and is the breath that opens the sound and lets it sink again
        {"SIGNATURE BRASS - Blown Nose", "BRASS", {{o1model,0},{o1shape,1},{o1wave,.80f},{o2model,0},{o2shape,.5f},{o2detune,.22f},{balance,-.30f},{phinit,0},{mode1,0},{mode2,0},{routing,0},{both,0},{cut1,42},{cut2,20},{res1,.04f},{res2,0},{env1,.40f},{env2,.56f},{kf1,.58f},{kf2,.58f},{velenv,.40f},{velvol,.40f},{sat,0},{fa,.50f},{fd,.42f},{fs,.45f},{fr,.20f},{aa,.36f},{ad,.45f},{as,.82f},{ar,.16f},{l2env,1},{l2shape,1},{l2cont,-.45f},{l2rate,.36f},{l2c1,.24f},{l2c2,.14f},{unison,2},{udet,.36f},{uspread,1},{l3dst,D_PITCH},{l3amt,.10f},{l3rate,.74f},{l3shape,5},{character,.10f},{eqmid,3.5f},{eqmidf,.42f},{eqmidq,.15f},{rvmix,.68f},{rvtime,.68f},{rvsize,.50f},{rvdamp,.40f},{m1src,S_WHEEL},{m1d1,D_CUT},{m1a1,.20f},{m2src,S_PRESS},{m2d1,D_CUT},{m2a1,.16f},{volume,.49f}}}};
    return F; }
}
