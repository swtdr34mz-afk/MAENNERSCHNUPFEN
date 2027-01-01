// Every parameter of the sound, once: id, name, range, start value, kind. Ids never change after the first release; new ones go to the end.
#pragma once
#include <cstdio>
#include <cmath>
#include <cstring>
namespace mfs {
enum Kind { LIN, INT, SW };
struct Info { const char* id; const char* name; float lo, hi, def; Kind kind; const char* const* names; };
static const char* const N_MODEL[] = {"Classic", "Hyper", "Wave", "Grain", "Formant"};
static const char* const N_TABLE[] = {"Sine", "Fever", "Throat", "Comb", "Square Saw", "Glass", "Phlegm", "Bells", "Dust", "Needle", "Choir", "Spikes", "Sneeze", "Pills", "Cough", "Wheeze", "Gargle", "Menthol", "Pixel", "Tissue"};
static const char* const N_FM[] = {"Pos Triangle", "Triangle", "Osc 1", "Noise"};
static const char* const N_FILT[] = {"Low Pass", "High Pass", "Band Pass", "Band Stop", "Analog 1", "Analog 2", "Analog 3", "Analog 4"};
static const char* const N_ROUTE[] = {"Serial 4", "Serial 6", "Parallel", "Split"};
static const char* const N_SAT[] = {"Off", "Light", "Soft", "Medium", "Hard", "Digital", "Shaper", "Rectifier", "Bit Reducer", "Rate Reducer", "Rate + Follow", "Low Pass", "High Pass"};
static const char* const N_LFO[] = {"Sine", "Triangle", "Saw", "Square", "S&H", "S&G"};
static const char* const N_KEY[] = {"Poly", "Mono 1", "Mono 2", "Mono 3", "Mono 4"};
static const char* const N_CLK[] = {"Off", "4/1", "2/1", "1/1", "3/4", "1/2", "3/8", "1/3", "1/4", "3/16", "1/6", "1/8", "1/12", "1/16", "1/24", "1/32"};
static const float CLK[] = {0, 16, 8, 4, 3, 2, 1.5f, 4.f / 3, 1, .75f, 2.f / 3, .5f, 1.f / 3, .25f, 1.f / 6, .125f};       // in beats
static const char* const N_ARP[] = {"Up", "Down", "Up & Down", "Random", "As Played", "Chord"};
static const char* const N_ARPRATE[] = {"1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"};
static const float ARPRATE[] = {1, .5f, 1.f / 3, .25f, 1.f / 6, .125f};
static const char* const N_PAT[] = {"Straight", "Gallop", "Offbeat", "3-3-2", "Trance", "Stutter", "Dotted", "Broken"};
static const char* const N_DLMODE[] = {"Simple", "Ping Pong 2:1", "Ping Pong 4:3", "Ping Pong 4:1", "Ping Pong 8:7"};
static const float DLRATIO[] = {1, .5f, .75f, .25f, .875f};                          // how early the right side comes, against the left
static const char* const N_SLICE[] = {"1/1", "1/2", "1/4", "1/8", "1/16", "1/3"};
static const char* const N_ONOFF[] = {"Off", "On"};
static const char* const N_POL[] = {"Positive", "Negative"};
static const char* const N_SUB[] = {"Square", "Triangle"};
static const char* const N_LFOMODE[] = {"Mono", "Poly"};
static const char* const N_SRC[] = {"Off", "Velocity", "Key", "Mod Wheel", "Pressure", "Pitch Bend", "Filter Env", "Amp Env", "LFO 1", "LFO 2", "LFO 3", "Random", "Slide"};
static const char* const N_DST[] = {"Off", "Pitch", "Osc 1 Pitch", "Osc 2 Pitch", "Osc 3 Pitch", "Shape 1", "Shape 2", "Wave 1", "Wave 2", "Formant 1", "Formant 2", "FM / Sync", "Osc Balance", "Sub Osc", "Noise", "Ring Mod", "Osc Volume", "Cutoff 1+2", "Cutoff 1", "Cutoff 2", "Resonance", "Env Amount", "Filter Balance", "Volume", "Panorama", "LFO 1 Rate", "LFO 2 Rate", "LFO 3 Depth", "Unison Detune", "Punch"};
enum Src { S_OFF, S_VEL, S_KEY, S_WHEEL, S_PRESS, S_BEND, S_FENV, S_AENV, S_LFO1, S_LFO2, S_LFO3, S_RAND, S_SLIDE, NSRC };
enum Dst { D_OFF, D_PITCH, D_P1, D_P2, D_P3, D_SHAPE1, D_SHAPE2, D_WAVE1, D_WAVE2, D_FORM1, D_FORM2, D_FM, D_BAL, D_SUB, D_NOISE, D_RING, D_OSCVOL, D_CUT, D_CUT1, D_CUT2, D_RES, D_ENV, D_FBAL, D_AMP, D_PAN, D_L1R, D_L2R, D_L3D, D_UDET, D_PUNCH, NDST };
#define MFS_SLOT(X, s, S) X(m##s##src, "Slot " S " Source", 0, 12, 0, INT, N_SRC) X(m##s##d1, "Slot " S " Target 1", 0, 29, 0, INT, N_DST) X(m##s##a1, "Slot " S " Amount 1", -1, 1, 0, LIN, nullptr) X(m##s##d2, "Slot " S " Target 2", 0, 29, 0, INT, N_DST) X(m##s##a2, "Slot " S " Amount 2", -1, 1, 0, LIN, nullptr) X(m##s##d3, "Slot " S " Target 3", 0, 29, 0, INT, N_DST) X(m##s##a3, "Slot " S " Amount 3", -1, 1, 0, LIN, nullptr)
#define MFS_PARAMS(X) \
 X(volume,"Volume",0,1,.7f,LIN,nullptr) \
 X(o1model,"Osc 1 Model",0,4,0,INT,N_MODEL) X(o1shape,"Osc 1 Shape",0,1,.5f,LIN,nullptr) X(o1wave,"Osc 1 Wave / PW",0,1,0,LIN,nullptr) X(o1semi,"Osc 1 Semitone",-48,48,0,INT,nullptr) X(o1table,"Osc 1 Table",0,19,1,INT,N_TABLE) X(o1formant,"Osc 1 Formant",-24,24,0,LIN,nullptr) \
 X(o2model,"Osc 2 Model",0,4,0,INT,N_MODEL) X(o2shape,"Osc 2 Shape",0,1,.5f,LIN,nullptr) X(o2wave,"Osc 2 Wave / PW",0,1,0,LIN,nullptr) X(o2semi,"Osc 2 Semitone",-48,48,0,INT,nullptr) X(o2table,"Osc 2 Table",0,19,1,INT,N_TABLE) X(o2formant,"Osc 2 Formant",-24,24,0,LIN,nullptr) X(o2detune,"Osc 2 Detune",0,1,.12f,LIN,nullptr) \
 X(o3on,"Osc 3 On",0,1,0,SW,N_ONOFF) X(o3shape,"Osc 3 Shape",0,1,.5f,LIN,nullptr) X(o3wave,"Osc 3 Wave / PW",0,1,0,LIN,nullptr) X(o3semi,"Osc 3 Semitone",-48,48,0,INT,nullptr) X(o3detune,"Osc 3 Detune",0,1,.12f,LIN,nullptr) X(o3vol,"Osc 3 Volume",0,1,.7f,LIN,nullptr) \
 X(oscsync,"Sync",0,1,0,SW,N_ONOFF) X(fm,"FM / Sync Amount",0,1,0,LIN,nullptr) X(fmmode,"FM Mode",0,3,1,INT,N_FM) X(phinit,"Phase Init",0,1,0,LIN,nullptr) X(envp2,"Filter Env > Osc 2 Pitch",-1,1,0,LIN,nullptr) X(envfm,"Filter Env > FM / Sync",-1,1,0,LIN,nullptr) \
 X(balance,"Osc Balance",-1,1,-1,LIN,nullptr) X(sub,"Sub Osc",0,1,0,LIN,nullptr) X(subshape,"Sub Shape",0,1,0,INT,N_SUB) X(oscvol,"Osc Volume",-1,1,0,LIN,nullptr) X(noise,"Noise",0,1,0,LIN,nullptr) X(ncolor,"Noise Color",-1,1,0,LIN,nullptr) X(ring,"Ring Modulator",0,1,0,LIN,nullptr) \
 X(cut1,"Cutoff",0,127,127,LIN,nullptr) X(res1,"Resonance",0,1,0,LIN,nullptr) X(env1,"Env Amount",0,1,0,LIN,nullptr) X(kf1,"Keyfollow",-1,1,0,LIN,nullptr) X(mode1,"Filter 1 Mode",0,7,0,INT,N_FILT) \
 X(cut2,"Cutoff 2",-64,64,0,LIN,nullptr) X(res2,"Resonance 2",0,1,0,LIN,nullptr) X(env2,"Env Amount 2",0,1,0,LIN,nullptr) X(kf2,"Keyfollow 2",-1,1,0,LIN,nullptr) X(mode2,"Filter 2 Mode",0,3,0,INT,N_FILT) X(pol2,"Env Polarity 2",0,1,0,INT,N_POL) X(cutlink,"Cutoff Link",0,1,1,SW,N_ONOFF) X(both,"Filters Together",0,1,1,SW,N_ONOFF) \
 X(routing,"Filter Routing",0,3,0,INT,N_ROUTE) X(fbal,"Filter Balance",-1,1,0,LIN,nullptr) X(sat,"Saturation",0,12,1,INT,N_SAT) \
 X(fa,"Filter Attack",0,1,0,LIN,nullptr) X(fd,"Filter Decay",0,1,.5f,LIN,nullptr) X(fs,"Filter Sustain",0,1,0,LIN,nullptr) X(fsl,"Filter Sustain Slope",-1,1,0,LIN,nullptr) X(fr,"Filter Release",0,1,.3f,LIN,nullptr) \
 X(aa,"Amp Attack",0,1,0,LIN,nullptr) X(ad,"Amp Decay",0,1,1,LIN,nullptr) X(as,"Amp Sustain",0,1,1,LIN,nullptr) X(asl,"Amp Sustain Slope",-1,1,0,LIN,nullptr) X(ar,"Amp Release",0,1,.10f,LIN,nullptr) X(punch,"Punch",0,1,0,LIN,nullptr) \
 X(velvol,"Velocity > Volume",-1,1,.4f,LIN,nullptr) X(velenv,"Velocity > Env Amount",-1,1,0,LIN,nullptr) X(velshape,"Velocity > Shape",-1,1,0,LIN,nullptr) X(velfm,"Velocity > FM",-1,1,0,LIN,nullptr) \
 X(l1rate,"LFO 1 Rate",0,1,.45f,LIN,nullptr) X(l1shape,"LFO 1 Shape",0,5,0,INT,N_LFO) X(l1env,"LFO 1 Env Mode",0,1,0,SW,N_ONOFF) X(l1poly,"LFO 1 Mode",0,1,1,INT,N_LFOMODE) X(l1clk,"LFO 1 Clock",0,15,0,INT,N_CLK) X(l1cont,"LFO 1 Contour",-1,1,0,LIN,nullptr) X(l1o1,"LFO 1 > Osc 1",-1,1,0,LIN,nullptr) X(l1o2,"LFO 1 > Osc 2/3",-1,1,0,LIN,nullptr) X(l1pw,"LFO 1 > PW",-1,1,0,LIN,nullptr) X(l1res,"LFO 1 > Reso",-1,1,0,LIN,nullptr) X(l1gain,"LFO 1 > Gain",-1,1,0,LIN,nullptr) X(l1dst,"LFO 1 Assign",0,29,0,INT,N_DST) X(l1amt,"LFO 1 Assign Amount",-1,1,0,LIN,nullptr) \
 X(l2rate,"LFO 2 Rate",0,1,.35f,LIN,nullptr) X(l2shape,"LFO 2 Shape",0,5,1,INT,N_LFO) X(l2env,"LFO 2 Env Mode",0,1,0,SW,N_ONOFF) X(l2poly,"LFO 2 Mode",0,1,1,INT,N_LFOMODE) X(l2clk,"LFO 2 Clock",0,15,0,INT,N_CLK) X(l2cont,"LFO 2 Contour",-1,1,0,LIN,nullptr) X(l2c1,"LFO 2 > Cutoff 1",-1,1,0,LIN,nullptr) X(l2c2,"LFO 2 > Cutoff 2",-1,1,0,LIN,nullptr) X(l2sh,"LFO 2 > Shape",-1,1,0,LIN,nullptr) X(l2fm,"LFO 2 > FM",-1,1,0,LIN,nullptr) X(l2pan,"LFO 2 > Pan",-1,1,0,LIN,nullptr) X(l2dst,"LFO 2 Assign",0,29,0,INT,N_DST) X(l2amt,"LFO 2 Assign Amount",-1,1,0,LIN,nullptr) \
 X(l3rate,"LFO 3 Rate",0,1,.4f,LIN,nullptr) X(l3shape,"LFO 3 Shape",0,5,0,INT,N_LFO) X(l3clk,"LFO 3 Clock",0,15,0,INT,N_CLK) X(l3fade,"LFO 3 Fade In",0,1,0,LIN,nullptr) X(l3dst,"LFO 3 Assign",0,29,1,INT,N_DST) X(l3amt,"LFO 3 Amount",-1,1,0,LIN,nullptr) \
 X(keymode,"Key Mode",0,4,0,INT,N_KEY) X(porta,"Portamento",0,1,0,LIN,nullptr) X(unison,"Unison",1,16,1,INT,nullptr) X(udet,"Unison Detune",0,1,.45f,LIN,nullptr) X(uspread,"Pan Spread",0,1,.6f,LIN,nullptr) X(ulfo,"Unison LFO Phase",0,1,0,LIN,nullptr) X(octave,"Octave",-2,2,0,INT,nullptr) X(bend_,"Bend Range",0,24,2,INT,nullptr) \
 X(arp,"Arp On",0,1,0,SW,N_ONOFF) X(arpmode,"Arp Mode",0,5,0,INT,N_ARP) X(arpoct,"Arp Octaves",1,4,1,INT,nullptr) X(arprate,"Arp Rate",0,5,3,INT,N_ARPRATE) X(arpgate,"Arp Gate",.05f,1,.55f,LIN,nullptr) X(arppat,"Arp Pattern",0,7,0,INT,N_PAT) X(arpswing,"Arp Swing",0,1,0,LIN,nullptr) X(hold,"Hold",0,1,0,SW,N_ONOFF) X(tempo,"Tempo",63,190,120,LIN,nullptr) \
 MFS_SLOT(X,1,"1") MFS_SLOT(X,2,"2") MFS_SLOT(X,3,"3") MFS_SLOT(X,4,"4") MFS_SLOT(X,5,"5") MFS_SLOT(X,6,"6") \
 X(dist,"Distortion Type",0,8,2,INT,N_SAT) X(distamt,"Distortion",0,1,0,LIN,nullptr) X(charfreq,"Character Frequency",0,1,.5f,LIN,nullptr) X(character,"Character",0,1,.35f,LIN,nullptr) \
 X(chomix,"Chorus Mix",0,1,0,LIN,nullptr) X(chofb,"Chorus Feedback",-1,1,0,LIN,nullptr) X(chorate,"Chorus Rate",0,1,.3f,LIN,nullptr) X(chodepth,"Chorus Depth",0,1,.45f,LIN,nullptr) \
 X(phmix,"Phaser Mix",0,1,0,LIN,nullptr) X(phfb,"Phaser Feedback",-1,1,.4f,LIN,nullptr) X(phrate,"Phaser Rate",0,1,.2f,LIN,nullptr) X(phdepth,"Phaser Depth",0,1,.7f,LIN,nullptr) X(phfreq,"Phaser Frequency",0,1,.5f,LIN,nullptr) \
 X(atom,"Atomizer",0,1,0,SW,N_ONOFF) X(atomdiv,"Atomizer Slice",0,5,3,INT,N_SLICE) X(atommix,"Atomizer Mix",0,1,1,LIN,nullptr) \
 X(dlmix,"Delay Send",0,1,0,LIN,nullptr) X(dltime,"Delay Time",0,1,.45f,LIN,nullptr) X(dlclk,"Delay Clock",0,15,0,INT,N_CLK) X(dlfb,"Delay Feedback",0,1,.4f,LIN,nullptr) X(dlcol,"Delay Color",-1,1,-.2f,LIN,nullptr) X(dlmode,"Delay Mode",0,4,1,INT,N_DLMODE) \
 X(rvmix,"Reverb Send",0,1,0,LIN,nullptr) X(rvtime,"Reverb Time",0,1,.5f,LIN,nullptr) X(rvdamp,"Reverb Damping",0,1,.4f,LIN,nullptr) X(rvsize,"Reverb Size",0,1,.7f,LIN,nullptr) \
 X(eqlo,"Low EQ",-16,16,0,LIN,nullptr) X(eqlof,"Low EQ Freq",0,1,.34f,LIN,nullptr) X(eqmid,"Mid EQ",-16,16,0,LIN,nullptr) X(eqmidf,"Mid EQ Freq",0,1,.56f,LIN,nullptr) X(eqmidq,"Mid EQ Q",0,1,.40f,LIN,nullptr) X(eqhi,"High EQ",-16,16,0,LIN,nullptr) X(eqhif,"High EQ Freq",0,1,.67f,LIN,nullptr) \
 X(limit,"Voice Limit",1,32,32,INT,nullptr)
enum P {
#define X(i, n, a, b, d, k, s) i,
MFS_PARAMS(X)
#undef X
NPARAM };
static const Info INFO[NPARAM] = {
#define X(i, n, a, b, d, k, s) {#i, n, a, b, d, k, s},
MFS_PARAMS(X)
#undef X
};
constexpr int SLOT = m2src - m1src;
inline bool isSound(int id) { return id != limit && id != hold; }          // what a program keeps
// a value in the display's words
inline void words(int id, float v, char* t, size_t n) {
    const Info& I = INFO[id]; const char* s = I.id;
    if (I.names) { std::snprintf(t, n, "%s", I.names[(int) std::lround(v - 0)]); return; }
    if (I.kind == INT) { if (id == limit && v >= 32) std::snprintf(t, n, "Off"); else if (I.lo < 0) std::snprintf(t, n, "%+d", (int) std::lround(v)); else std::snprintf(t, n, "%d", (int) std::lround(v)); return; }
    if (id == cut1) { std::snprintf(t, n, "%.0f", v); return; } if (id == cut2) { std::snprintf(t, n, "%+.0f", v); return; } if (id == tempo) { std::snprintf(t, n, "%.0f bpm", v); return; }
    if (I.hi == 16) { std::snprintf(t, n, "%+.1f dB", v); return; } if (I.hi == 24) { std::snprintf(t, n, "%+.1f", v); return; }
    if (I.lo < 0) std::snprintf(t, n, "%+d", (int) std::lround(v * 64)); else std::snprintf(t, n, "%d", (int) std::lround(v * 127)); (void) s; }
}
