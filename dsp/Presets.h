// The sounds it comes with: INIT and three to learn from. Everything else is the player's own.
#pragma once
#include "Params.h"
#include <vector>
namespace mfs {
struct Set { int id; float v; };
struct Factory { const char* name; const char* cat; std::vector<Set> set; };
inline const std::vector<Factory>& factory() {
    static const std::vector<Factory> F = {
        {"INIT", "INIT", {}},
        // short and hard: a deep envelope with a very short decay, both filters, saturation between them, PUNCH up, every note alike (PHASE INIT)
        {"SIGNATURE BASS - Patient Zero", "BASS", {{keymode,2},{porta,.30f},{o1model,0},{o1shape,.5f},{o2model,0},{o2shape,1},{o2wave,.22f},{o2semi,0},{o2detune,.24f},{balance,-.12f},{sub,.55f},{subshape,0},{phinit,.34f},{mode1,0},{mode2,0},{routing,0},{cut1,43},{cut2,6},{res1,.36f},{env1,.70f},{kf1,.35f},{sat,3},{oscvol,.36f},{fa,0},{fd,.37f},{fs,.13f},{fr,.28f},{aa,0},{ad,.62f},{as,.70f},{ar,.16f},{punch,.75f},{velenv,.35f},{dist,1},{distamt,.18f},{character,.42f},{charfreq,.40f},{dlmix,.06f},{dlclk,9},{dlfb,.22f},{dlcol,-.45f},{rvmix,.035f},{rvtime,.28f},{m1src,S_WHEEL},{m1d1,D_CUT},{m1a1,.40f},{m1d2,D_FM},{m1a2,.35f},{volume,.72f},{uspread,0}}},
        // wide and quick: nine saws, a plucked filter, a bell an octave up from the wavetable
        {"SIGNATURE POLY - Sick Leave", "POLY", {{o1model,1},{o1shape,.80f},{o1wave,.40f},{sub,.14f},{o2model,2},{o2table,7},{o2shape,.30f},{o2wave,.25f},{o2semi,12},{balance,-.38f},{phinit,0},{cut1,52},{cut2,6},{res1,.20f},{env1,.56f},{kf1,.45f},{mode1,0},{routing,0},{sat,1},{oscvol,.12f},{fa,0},{fd,.44f},{fs,.16f},{fr,.42f},{aa,0},{ad,.70f},{as,.60f},{ar,.38f},{punch,.35f},{velenv,.30f},{unison,2},{udet,.26f},{uspread,.80f},{chomix,.22f},{chorate,.22f},{chodepth,.40f},{character,.32f},{charfreq,.55f},{dlmix,.24f},{dlclk,9},{dlfb,.40f},{dlcol,-.35f},{rvmix,.16f},{rvtime,.50f},{eqhi,1.5f},{m1src,S_WHEEL},{m1d1,D_CUT},{m1a1,.45f},{m1d2,D_WAVE1},{m1a2,.25f},{volume,.60f}}},
        // slow air: a throat and a choir that never stand still
        {"SIGNATURE PAD - Vapour Bath", "PAD", {{o1model,3},{o1table,2},{o1shape,.35f},{o1wave,.10f},{o1formant,-3},{o2model,4},{o2table,10},{o2shape,.30f},{o2wave,.05f},{o2formant,4},{o2detune,.28f},{o3on,1},{o3shape,.5f},{o3semi,-12},{o3detune,.2f},{o3vol,.34f},{balance,-.05f},{cut1,76},{res1,.10f},{env1,.30f},{kf1,.35f},{cut2,8},{mode1,0},{fa,.72f},{fd,.8f},{fs,.6f},{fr,.7f},{aa,.63f},{ad,.7f},{as,.85f},{ar,.68f},{l2rate,.21f},{l2shape,0},{l2sh,.24f},{l1rate,.26f},{l1shape,0},{l2pan,.18f},{l1dst,D_FORM1},{l1amt,.10f},{l3dst,D_FORM2},{l3amt,.08f},{l3rate,.24f},{m1src,S_WHEEL},{m1d1,D_SHAPE1},{m1a1,.5f},{m1d2,D_SHAPE2},{m1a2,.5f},{unison,2},{udet,.24f},{uspread,.9f},{chomix,.55f},{chorate,.16f},{chodepth,.55f},{dlmix,.16f},{dltime,.80f},{dlfb,.45f},{dlcol,-.5f},{rvmix,.50f},{rvtime,.72f},{rvdamp,.45f},{eqlo,-1.5f},{volume,.60f}}}};
    return F; }
}
