// Every parameter of the sound, once: id, name, range, start value. Ids never change after the first release.
#pragma once
namespace mfs {
enum Kind { LIN, INT, SW };
struct Info { const char* id; const char* name; float lo, hi, def; Kind kind; };
#define MFS_PARAMS(X) \
 X(volume,"Volume",0,1,.7f,LIN) \
 X(o1model,"Osc 1 Model",0,4,0,INT) X(o1shape,"Osc 1 Shape",0,1,.5f,LIN) X(o1wave,"Osc 1 Wave / PW",0,1,0,LIN) X(o1semi,"Osc 1 Semitone",-48,48,0,INT) X(o1table,"Osc 1 Table",0,11,1,INT) X(o1formant,"Osc 1 Formant",-24,24,0,LIN) \
 X(o2model,"Osc 2 Model",0,4,0,INT) X(o2shape,"Osc 2 Shape",0,1,.5f,LIN) X(o2wave,"Osc 2 Wave / PW",0,1,0,LIN) X(o2semi,"Osc 2 Semitone",-48,48,0,INT) X(o2table,"Osc 2 Table",0,11,1,INT) X(o2formant,"Osc 2 Formant",-24,24,0,LIN) \
 X(o2detune,"Osc 2 Detune",0,1,.12f,LIN) X(o3on,"Osc 3 On",0,1,0,SW) X(o3shape,"Osc 3 Shape",0,1,.5f,LIN) X(o3semi,"Osc 3 Semitone",-48,48,0,INT) X(o3detune,"Osc 3 Detune",0,1,.12f,LIN) X(o3vol,"Osc 3 Volume",0,1,.7f,LIN) \
 X(sync,"Sync",0,1,0,SW) X(fm,"FM Amount",0,1,0,LIN) X(fmmode,"FM Mode",0,3,1,INT) X(balance,"Osc Balance",-1,1,-1,LIN) X(sub,"Sub Osc",0,1,0,LIN) X(subshape,"Sub Shape",0,1,0,SW) X(oscvol,"Osc Volume",-1,1,0,LIN) X(noise,"Noise",0,1,0,LIN) X(ncolor,"Noise Color",-1,1,0,LIN) X(ring,"Ring Modulator",0,1,0,LIN) \
 X(cut1,"Cutoff",0,127,127,LIN) X(res1,"Resonance",0,1,0,LIN) X(env1,"Env Amount",0,1,0,LIN) X(kf1,"Keyfollow",-1,1,.33f,LIN) X(mode1,"Filter 1 Mode",0,7,0,INT) \
 X(cut2,"Cutoff 2",-64,63,0,LIN) X(res2,"Resonance 2",0,1,0,LIN) X(env2,"Env Amount 2",0,1,0,LIN) X(kf2,"Keyfollow 2",-1,1,.33f,LIN) X(mode2,"Filter 2 Mode",0,3,0,INT) X(pol2,"Env Polarity 2",0,1,0,SW) X(link,"Cutoff Link",0,1,1,SW) \
 X(routing,"Filter Routing",0,3,0,INT) X(fbal,"Filter Balance",-1,1,0,LIN) X(sat,"Saturation",0,7,1,INT) \
 X(fa,"Filter Attack",0,1,0,LIN) X(fd,"Filter Decay",0,1,.5f,LIN) X(fs,"Filter Sustain",0,1,0,LIN) X(fsl,"Filter Sustain Slope",-1,1,0,LIN) X(fr,"Filter Release",0,1,.3f,LIN) \
 X(aa,"Amp Attack",0,1,0,LIN) X(ad,"Amp Decay",0,1,.5f,LIN) X(as,"Amp Sustain",0,1,1,LIN) X(asl,"Amp Sustain Slope",-1,1,0,LIN) X(ar,"Amp Release",0,1,.16f,LIN) X(punch,"Punch",0,1,.2f,LIN) \
 X(l1rate,"LFO 1 Rate",0,1,.45f,LIN) X(l1shape,"LFO 1 Shape",0,5,0,INT) X(l1env,"LFO 1 Env Mode",0,1,0,SW) X(l1poly,"LFO 1 Poly",0,1,1,SW) X(l1o1,"LFO 1 > Osc 1",-1,1,0,LIN) X(l1o2,"LFO 1 > Osc 2/3",-1,1,0,LIN) X(l1pw,"LFO 1 > PW",-1,1,0,LIN) X(l1res,"LFO 1 > Reso",-1,1,0,LIN) X(l1gain,"LFO 1 > Gain",-1,1,0,LIN) \
 X(l2rate,"LFO 2 Rate",0,1,.35f,LIN) X(l2shape,"LFO 2 Shape",0,5,1,INT) X(l2env,"LFO 2 Env Mode",0,1,0,SW) X(l2poly,"LFO 2 Poly",0,1,1,SW) X(l2c1,"LFO 2 > Cutoff 1",-1,1,0,LIN) X(l2c2,"LFO 2 > Cutoff 2",-1,1,0,LIN) X(l2sh,"LFO 2 > Shape",-1,1,0,LIN) X(l2fm,"LFO 2 > FM",-1,1,0,LIN) X(l2pan,"LFO 2 > Pan",-1,1,0,LIN) \
 X(l3rate,"LFO 3 Rate",0,1,.4f,LIN) X(l3shape,"LFO 3 Shape",0,5,0,INT) X(l3fade,"LFO 3 Fade In",0,1,0,LIN) X(l3amt,"LFO 3 > Pitch",-1,1,0,LIN) \
 X(keymode,"Key Mode",0,2,0,INT) X(porta,"Portamento",0,1,0,LIN) X(unison,"Unison",1,8,1,INT) X(udet,"Unison Detune",0,1,.3f,LIN) X(uspread,"Pan Spread",0,1,.6f,LIN) X(octave,"Octave",-2,2,0,INT) X(bend_,"Bend Range",0,24,2,INT) \
 X(dist,"Distortion Type",0,7,0,INT) X(distamt,"Distortion",0,1,.3f,LIN) X(character,"Character",0,1,0,LIN) \
 X(chomix,"Chorus Mix",0,1,0,LIN) X(chorate,"Chorus Rate",0,1,.3f,LIN) X(chodepth,"Chorus Depth",0,1,.45f,LIN) \
 X(phmix,"Phaser Mix",0,1,0,LIN) X(phrate,"Phaser Rate",0,1,.2f,LIN) X(phfb,"Phaser Feedback",0,1,.4f,LIN) \
 X(eqlo,"Low EQ",-16,16,0,LIN) X(eqmid,"Mid EQ",-16,16,0,LIN) X(eqmidf,"Mid EQ Freq",0,1,.5f,LIN) X(eqhi,"High EQ",-16,16,0,LIN) \
 X(dlmix,"Delay Send",0,1,0,LIN) X(dltime,"Delay Time",0,1,.45f,LIN) X(dlfb,"Delay Feedback",0,1,.4f,LIN) X(dlcol,"Delay Color",-1,1,-.2f,LIN) \
 X(rvmix,"Reverb Send",0,1,0,LIN) X(rvtime,"Reverb Time",0,1,.5f,LIN) X(rvdamp,"Reverb Damping",0,1,.4f,LIN) \
 X(atom,"Atomizer",0,1,0,SW) X(atomdiv,"Atomizer Slice",0,5,2,INT) X(atommix,"Atomizer Mix",0,1,1,LIN) \
 X(arp,"Arp On",0,1,0,SW) X(arpmode,"Arp Mode",0,4,0,INT) X(arpoct,"Arp Octaves",1,4,1,INT) X(arprate,"Arp Rate",0,5,3,INT) X(arpgate,"Arp Gate",0.05f,1,.55f,LIN) X(hold,"Hold",0,1,0,SW) \
 X(m1src,"Slot 1 Source",0,11,0,INT) X(m1dst,"Slot 1 Target",0,17,0,INT) X(m1amt,"Slot 1 Amount",-1,1,0,LIN) X(m2src,"Slot 2 Source",0,11,0,INT) X(m2dst,"Slot 2 Target",0,17,0,INT) X(m2amt,"Slot 2 Amount",-1,1,0,LIN) \
 X(m3src,"Slot 3 Source",0,11,0,INT) X(m3dst,"Slot 3 Target",0,17,0,INT) X(m3amt,"Slot 3 Amount",-1,1,0,LIN) X(m4src,"Slot 4 Source",0,11,0,INT) X(m4dst,"Slot 4 Target",0,17,0,INT) X(m4amt,"Slot 4 Amount",-1,1,0,LIN) \
 X(m5src,"Slot 5 Source",0,11,0,INT) X(m5dst,"Slot 5 Target",0,17,0,INT) X(m5amt,"Slot 5 Amount",-1,1,0,LIN) X(m6src,"Slot 6 Source",0,11,0,INT) X(m6dst,"Slot 6 Target",0,17,0,INT) X(m6amt,"Slot 6 Amount",-1,1,0,LIN)
enum P {
#define X(i, n, a, b, d, k) i,
MFS_PARAMS(X)
#undef X
NPARAM };
static const Info INFO[NPARAM] = {
#define X(i, n, a, b, d, k) {#i, n, a, b, d, k},
MFS_PARAMS(X)
#undef X
};
enum Src { S_OFF, S_VEL, S_KEY, S_WHEEL, S_PRESS, S_BEND, S_FENV, S_AENV, S_LFO1, S_LFO2, S_LFO3, S_RAND };
enum Dst { D_OFF, D_PITCH, D_P1, D_P2, D_SHAPE1, D_SHAPE2, D_WAVE1, D_WAVE2, D_FORM1, D_FORM2, D_FM, D_BAL, D_CUT1, D_CUT2, D_RES, D_OSCVOL, D_PAN, D_AMP };
}
