# MÄNNERSCHNUPFEN – Stand 31.12.2026, Branch `first-build`

Synth nach dem Vorbild des Access Virus TI2 Desktop (dunkel, rote LEDs). Eigener Code, eigene Wavetables.

## Entschieden
- Name MÄNNERSCHNUPFEN, Repo MAENNERSCHNUPFEN. Look freigegeben: `docs/preview.png` (dunkler TI2 Desktop).
- Keine Firmware/ROM, keine Aufnahmen aus dem Emulator, keine Werkspresets, kein SysEx-Import. Messen nur an einem echten Gerät (C0PYC4T).

## Fertig
- GUI-Vorschau aus `tools/preview/panel.py` (2560 x 1080, prüft Überlappungen selbst), 3D-Teile aus `tools/parts/render_parts.py`.
- Engine in `dsp/` ohne JUCE: `Params.h` (alle Parameter), `Osc.h` (CLASSIC, HYPER, WAVE, GRAIN, FORMANT, 12 eigene Tabellen), `Engine.*` (32 Stimmen, 2 Filter, 3 LFOs, Matrix, Arp), `Fx.h` (alle Effekte, ATOMIZER, Gehörschutz -3 dBFS).
- Tests: `g++ -std=c++17 -O2 dsp/Engine.cpp tests/engine_tests.cpp`. Klangprobe: `tools/demo/demo.cpp`.

## Geschätzt – braucht Aufnahmen vom echten Gerät
- Hüllkurvenzeiten, Cutoff-Kurve, Resonanz, Spread-Kurve des Hypersaw, Sättigung.

## Offen
- Arp folgt noch nicht der Position der DAW, HOLD ohne Funktion, MPE pro Stimme fehlt noch, Matrix hat ein Ziel je Slot (Original drei).
- CPU: 16 Stimmen mit 2 Oszillatoren rund 45 % eines Kerns im Test, vor dem Release senken. Tabellen brauchen 1 s beim Laden: in einen Thread oder schneller rechnen.

## Nächster Schritt
1. Klang abnehmen lassen. 2. Build-Abläufe auf `main` (Vorlage VORSPIEL). 3. JUCE-Plugin mit Panel und SOUND-Ansicht. 4. Windows-Testversion (`test` + `hold`).
5. Namen vor dem Release im Markenregister prüfen.
