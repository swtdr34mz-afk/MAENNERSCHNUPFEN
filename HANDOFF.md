# MÄNNERSCHNUPFEN – Stand

Synth nach dem Vorbild des Access Virus TI2 Desktop (dunkel, rote LEDs). Eigener Code, eigene Wavetables.

## Entschieden
- Name MÄNNERSCHNUPFEN, Repo MAENNERSCHNUPFEN. Look: dunkler TI2 Desktop, nicht der weiße Polar.
- Keine Firmware/ROM, keine Werkspresets, keine Wavetables des Herstellers, kein SysEx-Import.

## Fertig
- GUI-Vorschau `docs/preview.png` aus `tools/preview/panel.py` (Einheiten 2560 x 1080, prüft Überlappungen selbst).
- 3D-Teile `res/parts` aus `tools/parts/render_parts.py` (`pip install bpy`, SAMPLES=48).

## Vorschlag, noch nicht bestätigt
- Oszillator-Modelle CLASSIC, HYPER, WAVE, GRAIN, FORMANT; zwei Filter (LP HP BP BS + analog), 3 LFOs, Matrix mit 6 Slots, Arp, Effekte, ATOMIZER.
- SOUND-Ansicht für alles, was nicht aufs Panel passt. Multi-Modus weggelassen.
- MIDI-CC-Belegung wie das Original (Cutoff 40, Resonanz 42, Hüllkurven 54-63, LFO 1 ab 67, LFO 2 ab 79).

## Nächster Schritt
1. Freigabe des Looks. 2. Build-Abläufe auf `main` (Vorlage VORSPIEL). 3. Engine mit Tests, dann Panel in JUCE.
4. Namen vor dem Release im Markenregister prüfen.
