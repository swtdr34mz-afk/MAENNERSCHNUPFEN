# HANDOFF MÄNNERSCHNUPFEN

Digitaler Polysynth nach Vorbild Access Virus TI2 (Optik: dunkler TI2 Desktop, rote Lampen). ASCII-Name überall in Dateien und DAW: MAENNERSCHNUPFEN.

## Stand
- Engine 2.0 fertig (`dsp/`), Plugin fertig (`src/`), Testversion als PR mit den Labels `test` + `hold` (baut nur Windows).
- Gemessen an Aufnahmen eines echten Geräts: Filter (zwei Pole je Stufe, Q .7135, 75,3 Hz bis ca. 24 kHz), Sägezahn, Hypersaw-Breite, Bass-Shelf 260 Hz. Nur Zahlen im Repo, nie Aufnahmen.
- Alte Fehler der Schwester-Synths (aus deren CHANGES.md) sind abgeglichen und stehen als Tests in `tests/known_tests.cpp` und hinten in `tests/program_tests.cpp`.
- Regler drehen sich als Ganzes: acht Drehstufen (`render_parts.py OUT turn`), auf dem Panel liegt nur ihr Schatten.
- Tests: `tests/engine_tests.cpp` (ohne JUCE), `tests/program_tests.cpp` (`-DMFS_PTEST=ON`), Standard-Test (`-DSWTD_STANDARD=ON`), Regler (`-DSWTD_KNOBS=ON`).

## Grenzen
- Nichts aus der Firmware des Herstellers, keine Werkspresets oder Wavetables, keine Aufnahmen aus einem Emulator.

## Offen
- Hörtest der Testversion, dann Klang nachstellen (Presets in `dsp/Presets.h`).
- Weitere Aufnahmen: Hypersaw mit Density 5 und 9, Resonanz-Reihe, Decay- und Attack-Reihe. Offen auch: waren die äußeren Filternoten wirklich Cutoff 0 und 127?
- Vor dem Release: Name im Markenregister prüfen, unabhängiger Prüfer (Skill), Homepage-Karte, Manual, Mac- und Linux-Build, Icon ansehen, Label `test`/`hold` weg.
- Idee: Schalter für die CC-Belegung des Originals (Steuern mit der Hardware).

## Befehle
- Panel neu zeichnen: `python3 tools/preview/panel.py --export` (schreibt res/panel.jpg, res/case.jpg, res/led.png, src/Layout.h, src/PixelFont.h).
- Bilder ohne Fenster: `-DMFS_SNAPSHOT=ON`, dann `MfsShot out.png 1 PROGRAMM ANSICHT MENÜ SEITE`.
