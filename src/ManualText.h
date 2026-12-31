/* The offline manual (until the homepage manual makes it: tools/manuals, mantext.py) */
#pragma once
#include "SwtdHelp.h"
static const swtd::ManLine kManual[] = {
    {'P', "A 32-voice digital synth in the spirit of the Access Virus TI2: three oscillators with five models, two filters with saturation between them, three LFOs, a matrix, an arpeggiator and eight effects. It has a cold and wants you to know.", ""},
    {'H', "A sound in 10 seconds", ""},
    {'R', "1 INIT", "One saw. Turn SHAPE and CUTOFF."},
    {'R', "2 MODEL", "Press it until HYPER lights up. SHAPE: more saws. WAVE / PW: wider."},
    {'R', "3 Make it hit", "ENV AMOUNT up, filter DECAY short, PUNCH (filter EDIT, or the SOUND view) up, OSC VOLUME past the middle."},
    {'H', "The panel", ""},
    {'R', "The display", "Three values, three knobs under it. PAGE goes through everything, EDIT and SELECT go straight there. A click on the top line opens the list of sounds."},
    {'R', "OSC SELECT", "The knobs above belong to the oscillator that is lit."},
    {'R', "FILTERS, SELECT", "Both lit: resonance and envelope count for both filters."},
    {'R', "LFO SELECT", "Press on to the target you want, then turn the knob under the display. Lit targets are in use."},
    {'R', "SLOT 1 to 6", "Each has one source and three targets."},
    {'R', "SOUND", "Every parameter on one page. PANEL brings the front back."},
    {'R', "A section's name", "Click it: that part fills the window. X or ESC: back."},
    {'H', "Good to know", ""},
    {'R', "Knobs", "Shift: fine. Double click: back to the start value. Right click: MIDI Learn and the host's menu."},
    {'R', "Phase Init and Punch", "Together they make a bass line hit the same way every time."},
    {'R', "MPE", "Switches itself on when an MPE controller plays."},
    {'R', "Your sounds", "STORE puts them into Documents / swtdr34mz / MAENNERSCHNUPFEN / Programs, one file each. Swap them with friends."},
    {'P', "Unofficial and independent. Not affiliated with Access Music. No original presets, wavetables or code inside.", ""}};
