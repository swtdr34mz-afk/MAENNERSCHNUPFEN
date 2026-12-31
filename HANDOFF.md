# MÄNNERSCHNUPFEN – Stand 31.12.2026, Branch `first-build`

Synth nach dem Vorbild des Access Virus TI2 Desktop (dunkel, rote LEDs). Eigener Code, eigene Wavetables.

## Entschieden
- Name MÄNNERSCHNUPFEN, Repo MAENNERSCHNUPFEN. Look freigegeben: `docs/preview.png` (dunkler TI2 Desktop).
- Keine Firmware/ROM, keine Aufnahmen aus dem Emulator, keine Werkspresets, kein SysEx-Import. Messen nur an einem echten Gerät (C0PYC4T).

## Fertig
- GUI-Vorschau aus `tools/preview/panel.py` (2560 x 1080, prüft Überlappungen selbst), 3D-Teile aus `tools/parts/render_parts.py`.
- Engine in `dsp/` ohne JUCE: `Params.h` (alle Parameter), `Osc.h` (CLASSIC, HYPER, WAVE, GRAIN, FORMANT, 12 eigene Tabellen), `Engine.*` (32 Stimmen, 2 Filter, 3 LFOs, Matrix, Arp), `Fx.h` (alle Effekte, ATOMIZER, Gehörschutz -3 dBFS).
- Tests: `g++ -std=c++17 -O2 dsp/Engine.cpp tests/engine_tests.cpp`. Klangprobe: `tools/demo/demo.cpp`.

## Gemessen (31.12.2026, Aufnahmen: Saw C1-C6, Hypersaw Spread 0/32/64/96/127, Cutoff in 28 Schritten) und eingebaut
- Filter: zwei gleiche 2-Pol-Stufen bei 48 kHz, Q 0,7135 ohne Resonanz (Fit auf 0,02 dB). Cutoff 75,3 Hz * 2^(8,318 * Wert/127), 127 = ganz offen. Annahme: der erste Schritt war Cutoff 0.
- Hypersaw: 3 gleich laute Saws, Paar bei +-2,0 / 6,3 / 19,5 / 62,1 Cent (Spread 32/64/96/127), exponentiell.
- Saw: gerade bis 10 kHz, dann -1,2 dB bei 14k, -4,1 bei 18k, -9,9 bei 22k (steckt im FIR `Down`).
- Jede Stimme bis +-3 Cent verstimmt. Startpatch hat ein Bass-Shelf: 1. Ordnung, 260 Hz, +2,7 dB (CHARACTER 0,35 = INIT).
- Die Aufnahmen selbst gehören nicht ins Repo.

## Geschätzt – braucht noch Aufnahmen
- Hypersaw mit Density 5 und 9 (Lage der weiteren Saws), Resonanz, Hüllkurvenzeiten, Sättigung, HP/BP/BS.

## Offen
- Arp folgt noch nicht der Position der DAW, HOLD ohne Funktion, MPE pro Stimme fehlt, Matrix hat ein Ziel je Slot (Original drei).
- Aus dem Handbuch noch einzubauen: Hüllkurve auf Osc-2-Tonhöhe und FM, Anschlag auf Shape/PW/FM, feste Startphase, HyperSync.
- Die drei Sounds in `tools/demo` klingen durch die neue Filterkurve anders: neu abstimmen. Tabellen brauchen 1 s beim Laden.
- CPU: 16 Stimmen 15 bis 26 % eines Kerns im Test.

## Nächster Schritt
1. Klang abnehmen lassen. 2. Build-Abläufe auf `main` (Vorlage VORSPIEL). 3. JUCE-Plugin mit Panel und SOUND-Ansicht. 4. Windows-Testversion (`test` + `hold`).
5. Namen vor dem Release im Markenregister prüfen.
