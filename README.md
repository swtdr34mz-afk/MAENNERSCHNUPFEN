# MÄNNERSCHNUPFEN

A free digital polysynth plugin in the spirit of the Access Virus TI2. It has a cold.

![the panel](docs/panel.png)

- Three oscillators, five models: Classic, Hyper (up to nine saws, with sync for each), Wave, Grain, Formant. Twenty wavetables of its own.
- Two filters, saturation between them in every voice (twelve kinds), Punch, Phase Init.
- Three LFOs, a matrix with six slots and three targets each, an arpeggiator that follows the song.
- Distortion, character, chorus, phaser, atomizer, delay, reverb, EQ.
- 32 voices, MPE, a front panel and a SOUND view with every parameter on one page.

VST3 for Windows, VST3 / AU / app for the Mac, VST3 / LV2 / app for Linux.

## Build

    git clone --recursive https://github.com/swtdr34mz-afk/MAENNERSCHNUPFEN
    cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release

`dsp/` is the engine (no JUCE), `src/` the plugin, `tools/preview/panel.py` draws the panel, `tools/parts` renders its knobs and buttons.

Unofficial and independent, not affiliated with Access Music. No original presets, wavetables, samples or code inside.
Letters: Saira and Jersey 10 (SIL Open Font License).
