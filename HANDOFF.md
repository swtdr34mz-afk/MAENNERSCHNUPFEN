# HANDOFF MÄNNERSCHNUPFEN

Digitaler Polysynth nach Vorbild Access Virus TI2 (Optik: dunkler TI2 Desktop, rote Lampen). ASCII-Name überall in Dateien und DAW: MAENNERSCHNUPFEN.

## Stand
- Engine 2.1 fertig (`dsp/`), Plugin fertig (`src/`), Testversion als PR mit den Labels `test` + `hold` (baut nur Windows).
- Gemessen an Aufnahmen eines echten Geräts: Filter (zwei Pole je Stufe, Q .7135, 75,3 Hz bis ca. 24 kHz), Sägezahn, Hypersaw-Breite, Bass-Shelf 260 Hz. Nur Zahlen im Repo, nie Aufnahmen.
- Alte Fehler der Schwester-Synths (aus deren CHANGES.md) sind abgeglichen und stehen als Tests in `tests/known_tests.cpp` und hinten in `tests/program_tests.cpp`.
- Regler drehen sich als Ganzes: acht Drehstufen (`render_parts.py OUT turn`), auf dem Panel liegt nur ihr Schatten.
- Akkorde (Aufnahme INIT mit Akkorden): das Original mischt linear (±0,1 dB), Stimmen ±4,3 Cent verstimmt. Engine seitdem 6 dB leiser je Ton, damit der Begrenzer bei Akkorden nicht greift (Test in known_tests).
- SIGNATURE (drei, entschieden 1.1.2027): POLY Sick Leave, PAD Shivers, BRASS Blown Nose, eigene Sounds. Der Bass Patient Zero ist raus.
- Drei personalisierte Werkspresets des Auftraggebers gibt es 1:1 nur als private Programme (`*.schnupfen`, per Chat übergeben). Sie gehören nie ins Repo, in den Installer oder auf die Homepage.
- Engine an diesen drei Sounds geeicht (bekannte Reglerstellung gegen Aufnahme): Attack, Decay, Release, Sustain, Slope, LFO-Tempo, Detune, Unison-Detune, Pulsbreite (127 = Stille), Delay-Zeit, -Feedback und -Modi, Hallzeit je Raumgröße, LFO-Env-Mode (ein ganzer Zyklus). Die Zahlen stehen als Tests am Ende von `tests/known_tests.cpp`.
- Oszillator-Kanten: gefensterter Sinc über zehn Samples, auch bei FM, Sync und bewegter Pulsbreite (vorher Störtöne unter hohen Noten bei Sync + FM).
- Tests: `tests/engine_tests.cpp` (ohne JUCE), `tests/program_tests.cpp` (`-DMFS_PTEST=ON`), Standard-Test (`-DSWTD_STANDARD=ON`), Regler (`-DSWTD_KNOBS=ON`).

## Grenzen
- Nichts aus der Firmware des Herstellers, keine Werkspresets oder Wavetables, keine Aufnahmen aus einem Emulator.

## Offen
- Hörtest der Testversion (Bläser weichen am meisten ab: im Original ist Oszillator 2 kaum zu hören, Grund unklar), dann Klang nachstellen (Presets in `dsp/Presets.h`).
- Weitere Aufnahmen: Hypersaw mit Density 5 und 9, Resonanz-Reihe, Attack- und LFO-Tempo-Reihe (LFO bisher nur bei 95/102 gemessen). Offen auch: waren die äußeren Filternoten wirklich Cutoff 0 und 127?
- Vor dem Release: Name im Markenregister prüfen, unabhängiger Prüfer (Skill), Homepage-Karte, Manual, Mac- und Linux-Build, Icon ansehen, Label `test`/`hold` weg.
- Idee: Schalter für die CC-Belegung des Originals (Steuern mit der Hardware).

## Befehle
- Panel neu zeichnen: `python3 tools/preview/panel.py --export` (schreibt res/panel.jpg, res/case.jpg, res/led.png, src/Layout.h, src/PixelFont.h).
- Bilder ohne Fenster: `-DMFS_SNAPSHOT=ON`, dann `MfsShot out.png 1 PROGRAMM ANSICHT MENÜ SEITE`.
