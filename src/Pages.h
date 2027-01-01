/* SPDX-License-Identifier: MPL-2.0
 * What the display's pages hold (three knobs each), and the SOUND view's columns with every parameter once. */
#pragma once
#include <vector>
#include "Params.h"

enum Menu { M_OSC, M_MIX, M_FILT, M_ENV, M_LFO, M_L1, M_L2, M_MTX, M_ARP, M_KEY, M_FXA, M_FXB, NMENU };
enum Graph { G_WAVE, G_FILT, G_ENV, G_LFO, G_MTX, G_ARP, G_BARS };
struct PageDef { const char *title; int p[3]; const char *n[3]; Graph graph; };

inline std::vector<PageDef> pagesOf(int menu, const std::atomic<int> *ui)
{
    using namespace mfs; using Pr = MfsProcessor; constexpr int no = -1;
    switch (menu) {
    case M_OSC: switch (ui[Pr::U_OSC].load()) {
        case 0: return {{"OSC 1", {o1table, o1shape, o1wave}, {"Table", "Shape", "Wave"}, G_WAVE}, {"OSC 1", {o1formant, phinit, velshape}, {"Formant", "Phase Init", "Vel > Shape"}, G_WAVE}};
        case 1: return {{"OSC 2", {o2table, o2shape, o2wave}, {"Table", "Shape", "Wave"}, G_WAVE}, {"OSC 2", {o2formant, fmmode, fm}, {"Formant", "FM Mode", "FM / Sync"}, G_WAVE}, {"OSC 2", {envp2, envfm, velfm}, {"Env > Pitch", "Env > FM", "Vel > FM"}, G_WAVE}};
        default: return {{"OSC 3", {o3shape, o3wave, o3vol}, {"Shape", "Wave", "Volume"}, G_WAVE}}; }
    case M_MIX: return {{"MIXER", {sub, subshape, ring}, {"Sub", "Sub Shape", "Ring Mod"}, G_BARS}, {"MIXER", {noise, ncolor, phinit}, {"Noise", "Noise Color", "Phase Init"}, G_BARS}};
    case M_FILT: return {{"FILTERS", {routing, sat, oscvol}, {"Routing", "Saturation", "Drive"}, G_FILT}, {"FILTERS", {mode1, kf1, velenv}, {"Filter 1", "Keyfollow", "Vel > Env"}, G_FILT}, {"FILTERS", {mode2, kf2, pol2}, {"Filter 2", "Keyfollow", "Polarity"}, G_FILT}, {"FILTERS", {res2, env2, cutlink}, {"Reso 2", "Env Amt 2", "Cut 2 Link"}, G_FILT}};
    case M_ENV: return {{"ENVELOPES", {fsl, asl, punch}, {"Filter Slope", "Amp Slope", "Punch"}, G_ENV}, {"ENVELOPES", {velvol, velenv, velshape}, {"Vel > Vol", "Vel > Env", "Vel > Shape"}, G_ENV}};
    case M_LFO: switch (ui[Pr::U_LFO].load()) {
        case 0: return {{"LFO 1", {l1rate, l1clk, l1cont}, {"Rate", "Clock", "Contour"}, G_LFO}, {"LFO 1", {l1shape, l1poly, l1env}, {"Shape", "Mode", "Env Mode"}, G_LFO}};
        case 1: return {{"LFO 2", {l2rate, l2clk, l2cont}, {"Rate", "Clock", "Contour"}, G_LFO}, {"LFO 2", {l2shape, l2poly, l2env}, {"Shape", "Mode", "Env Mode"}, G_LFO}};
        default: return {{"LFO 3", {l3dst, l3amt, l3fade}, {"Assign", "Amount", "Fade In"}, G_LFO}, {"LFO 3", {l3rate, l3clk, l3shape}, {"Rate", "Clock", "Shape"}, G_LFO}}; }
    case M_L1: return {{"LFO 1 TO", {l1o1, l1o2, l1pw}, {"Osc 1", "Osc 2/3", "PW"}, G_LFO}, {"LFO 1 TO", {l1res, l1gain, no}, {"Reso", "Gain", ""}, G_LFO}, {"LFO 1 TO", {l1dst, l1amt, no}, {"Assign", "Amount", ""}, G_LFO}};
    case M_L2: return {{"LFO 2 TO", {l2c1, l2c2, l2sh}, {"Cutoff 1", "Cutoff 2", "Shape"}, G_LFO}, {"LFO 2 TO", {l2fm, l2pan, no}, {"FM Amount", "Pan", ""}, G_LFO}, {"LFO 2 TO", {l2dst, l2amt, no}, {"Assign", "Amount", ""}, G_LFO}};
    case M_MTX: { const int b = m1src + juce::jlimit(0, 5, ui[Pr::U_SLOT].load()) * SLOT; static const char *const S[] = {"SLOT 1", "SLOT 2", "SLOT 3", "SLOT 4", "SLOT 5", "SLOT 6"}; const char *t = S[(b - m1src) / SLOT];
        return {{t, {b, b + 1, b + 2}, {"Source", "Target 1", "Amount 1"}, G_MTX}, {t, {b, b + 3, b + 4}, {"Source", "Target 2", "Amount 2"}, G_MTX}, {t, {b, b + 5, b + 6}, {"Source", "Target 3", "Amount 3"}, G_MTX}}; }
    case M_ARP: return {{"ARP", {arpmode, arpoct, arprate}, {"Mode", "Octaves", "Rate"}, G_ARP}, {"ARP", {arppat, arpgate, arpswing}, {"Pattern", "Gate", "Swing"}, G_ARP}, {"ARP", {tempo, hold, no}, {"Tempo", "Hold", ""}, G_ARP}};
    case M_KEY: return {{"KEYS", {keymode, porta, limit}, {"Key Mode", "Porta", "Voice Limit"}, G_BARS}, {"UNISON", {unison, udet, uspread}, {"Voices", "Detune", "Pan Spread"}, G_BARS}, {"KEYS", {ulfo, bend_, octave}, {"LFO Phase", "Bend Range", "Octave"}, G_BARS}};
    case M_FXA: switch (ui[Pr::U_FXA].load()) {
        case 0: return {{"DELAY", {dlclk, dltime, dlcol}, {"Clock", "Time", "Color"}, G_BARS}, {"DELAY", {dlmix, dlfb, dlmode}, {"Send", "Feedback", "Mode"}, G_BARS}};
        case 1: return {{"REVERB", {rvsize, rvtime, rvdamp}, {"Size", "Time", "Damping"}, G_BARS}};
        case 2: return {{"LOW EQ", {eqlo, eqlof, no}, {"Gain", "Frequency", ""}, G_BARS}};
        case 3: return {{"MID EQ", {eqmid, eqmidf, eqmidq}, {"Gain", "Frequency", "Q"}, G_BARS}};
        default: return {{"HIGH EQ", {eqhi, eqhif, no}, {"Gain", "Frequency", ""}, G_BARS}}; }
    default: switch (ui[Pr::U_FXB].load()) {
        case 0: return {{"DISTORTION", {dist, distamt, no}, {"Type", "Amount", ""}, G_BARS}};
        case 1: return {{"CHARACTER", {character, charfreq, no}, {"Amount", "Frequency", ""}, G_BARS}};
        case 2: return {{"CHORUS", {chomix, chorate, chodepth}, {"Mix", "Rate", "Depth"}, G_BARS}, {"CHORUS", {chofb, no, no}, {"Feedback", "", ""}, G_BARS}};
        case 3: return {{"PHASER", {phmix, phrate, phdepth}, {"Mix", "Rate", "Depth"}, G_BARS}, {"PHASER", {phfreq, phfb, no}, {"Frequency", "Feedback", ""}, G_BARS}};
        default: return {{"ATOMIZER", {atom, atomdiv, atommix}, {"On", "Slice", "Mix"}, G_BARS}}; } }
}

struct Row { int p; const char *n; };
struct Group { int col; const char *title; std::vector<Row> rows; };
inline const std::vector<Group> &soundGroups()
{
    using namespace mfs;
    static const std::vector<Group> G = {
        {0, "OSC 1", {{o1model,"Model"},{o1table,"Table"},{o1shape,"Shape"},{o1wave,"Wave / PW"},{o1semi,"Semitone"},{o1formant,"Formant"}}},
        {0, "OSC 2", {{o2model,"Model"},{o2table,"Table"},{o2shape,"Shape"},{o2wave,"Wave / PW"},{o2semi,"Semitone"},{o2detune,"Detune"},{o2formant,"Formant"}}},
        {0, "OSC 3", {{o3on,"Osc 3"},{o3shape,"Shape"},{o3wave,"Wave / PW"},{o3semi,"Semitone"},{o3detune,"Detune"},{o3vol,"Volume"}}},
        {1, "FM AND SYNC", {{oscsync,"Sync"},{fm,"FM / Sync"},{fmmode,"FM Mode"},{envfm,"Env > FM / Sync"},{envp2,"Env > Osc 2 Pitch"},{phinit,"Phase Init"}}},
        {1, "MIXER", {{balance,"Balance"},{sub,"Sub Osc"},{subshape,"Sub Shape"},{oscvol,"Osc Volume"},{noise,"Noise"},{ncolor,"Noise Color"},{ring,"Ring Mod"}}},
        {1, "KEYS", {{keymode,"Key Mode"},{porta,"Portamento"},{unison,"Unison"},{udet,"Unison Detune"},{uspread,"Pan Spread"},{ulfo,"LFO Phase"},{octave,"Octave"},{bend_,"Bend Range"},{limit,"Voice Limit"}}},
        {2, "FILTERS", {{cut1,"Cutoff"},{res1,"Resonance"},{env1,"Env Amount"},{kf1,"Keyfollow"},{mode1,"Filter 1"},{cut2,"Cutoff 2"},{res2,"Resonance 2"},{env2,"Env Amount 2"},{kf2,"Keyfollow 2"},{mode2,"Filter 2"},{cutlink,"Cutoff 2 Link"},{both,"Together"},{pol2,"Env 2 Polarity"},{routing,"Routing"},{fbal,"Balance"},{sat,"Saturation"}}},
        {2, "FILTER ENVELOPE", {{fa,"Attack"},{fd,"Decay"},{fs,"Sustain"},{fsl,"Slope"},{fr,"Release"}}},
        {3, "AMPLIFIER ENVELOPE", {{aa,"Attack"},{ad,"Decay"},{as,"Sustain"},{asl,"Slope"},{ar,"Release"},{punch,"Punch"}}},
        {3, "VELOCITY TO", {{velvol,"Volume"},{velenv,"Env Amount"},{velshape,"Shape"},{velfm,"FM"}}},
        {3, "ARP", {{arp,"Arp"},{arpmode,"Mode"},{arpoct,"Octaves"},{arprate,"Rate"},{arpgate,"Gate"},{arppat,"Pattern"},{arpswing,"Swing"},{hold,"Hold"},{tempo,"Tempo"}}},
        {3, "ATOMIZER", {{atom,"Atomizer"},{atomdiv,"Slice"},{atommix,"Mix"}}},
        {4, "LFO 1", {{l1rate,"Rate"},{l1shape,"Shape"},{l1env,"Env Mode"},{l1poly,"Mode"},{l1clk,"Clock"},{l1cont,"Contour"},{l1o1,"> Osc 1"},{l1o2,"> Osc 2/3"},{l1pw,"> PW"},{l1res,"> Reso"},{l1gain,"> Gain"},{l1dst,"Assign"},{l1amt,"Assign Amount"}}},
        {4, "LFO 3", {{l3rate,"Rate"},{l3shape,"Shape"},{l3clk,"Clock"},{l3fade,"Fade In"},{l3dst,"Assign"},{l3amt,"Amount"}}},
        {4, "OUTPUT", {{dist,"Distortion Type"},{distamt,"Distortion"},{character,"Character"},{charfreq,"Character Freq"},{volume,"Volume"}}},
        {5, "LFO 2", {{l2rate,"Rate"},{l2shape,"Shape"},{l2env,"Env Mode"},{l2poly,"Mode"},{l2clk,"Clock"},{l2cont,"Contour"},{l2c1,"> Cutoff 1"},{l2c2,"> Cutoff 2"},{l2sh,"> Shape"},{l2fm,"> FM"},{l2pan,"> Pan"},{l2dst,"Assign"},{l2amt,"Assign Amount"}}},
        {5, "EQ", {{eqlo,"Low"},{eqlof,"Low Freq"},{eqmid,"Mid"},{eqmidf,"Mid Freq"},{eqmidq,"Mid Q"},{eqhi,"High"},{eqhif,"High Freq"}}},
        {6, "CHORUS", {{chomix,"Mix"},{chorate,"Rate"},{chodepth,"Depth"},{chofb,"Feedback"}}},
        {6, "PHASER", {{phmix,"Mix"},{phrate,"Rate"},{phdepth,"Depth"},{phfreq,"Frequency"},{phfb,"Feedback"}}},
        {6, "DELAY", {{dlmix,"Send"},{dltime,"Time"},{dlclk,"Clock"},{dlmode,"Mode"},{dlfb,"Feedback"},{dlcol,"Color"}}},
        {6, "REVERB", {{rvmix,"Send"},{rvtime,"Time"},{rvdamp,"Damping"},{rvsize,"Size"}}}};
    return G;
}
