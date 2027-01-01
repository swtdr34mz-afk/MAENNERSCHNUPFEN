# HANDOFF MÄNNERSCHNUPFEN

Digitaler Polysynth nach Vorbild Access Virus TI2 (Optik: dunkler TI2 Desktop, rote Lampen). ASCII-Name überall in Dateien und DAW: MAENNERSCHNUPFEN.

## Stand
- Engine 2.2 fertig (`dsp/`), Plugin fertig (`src/`), Testversion als PR mit den Labels `test` + `hold` (baut nur Windows).
- Gemessen an Aufnahmen eines echten Geräts: Filter (zwei Pole je Stufe, Q .7135, 75,3 Hz bis ca. 24 kHz), Sägezahn, Hypersaw-Breite, Bass-Shelf 260 Hz. Nur Zahlen im Repo, nie Aufnahmen.
- Alte Fehler der Schwester-Synths (aus deren CHANGES.md) sind abgeglichen und stehen als Tests in `tests/known_tests.cpp` und hinten in `tests/program_tests.cpp`.
- Regler drehen sich als Ganzes: acht Drehstufen (`render_parts.py OUT turn`), auf dem Panel liegt nur ihr Schatten.
- Akkorde (Aufnahme INIT mit Akkorden): das Original mischt linear (±0,1 dB), Stimmen ±4,3 Cent verstimmt. Engine seitdem 6 dB leiser je Ton, damit der Begrenzer bei Akkorden nicht greift (Test in known_tests).
- SIGNATURE (drei, entschieden 1.1.2027): POLY Sick Leave, PAD Shivers, BRASS Blown Nose, eigene Sounds. Der Bass Patient Zero ist raus.
- POLY Sick Leave ist seit 1.1.2027 eine echte Hypersaw-Wand (Gewicht um 170 Hz, leicht angezerrt je Stimme, kein Tonhöhen-Wandern), weil „fetter“ gewünscht war.
- Drei personalisierte Werkspresets des Auftraggebers gibt es 1:1 nur als private Programme (`*.schnupfen`, per Chat übergeben). Sie gehören nie ins Repo, in den Installer oder auf die Homepage.
- Engine an diesen drei Sounds geeicht (bekannte Reglerstellung gegen Aufnahme): Attack, Decay, Release, Sustain, Slope, LFO-Tempo (52 = 1,15 Hz, 95 = 5,0, 102 = 7,0), Detune (42 = 5 Cent) und Unison-Detune (113 = ±16 Cent, oben enger), Pulsbreite (127 = Stille), FM als echte Tempo-Modulation, EQ-Bereiche, Delay, Hallzeit je Raumgröße, LFO-Env-Mode. Split-Routing: links nur Osc 1, rechts nur Osc 2/3, je mit allen Unison-Stimmen. Die Zahlen stehen als Tests am Ende von `tests/known_tests.cpp`.
- Lehre: Terzband-Vergleiche allein täuschen (falsches Unison und fehlender Osc 2 fielen nicht auf). Immer auch Tonhöhe gegen Zeit (viele Teiltöne auf einer Cent-Achse übereinander, je Kanal) und die Form eines einzelnen Zyklus vergleichen.
- Oszillator-Kanten: gefensterter Sinc über zehn Samples, auch bei FM, Sync und bewegter Pulsbreite (vorher Störtöne unter hohen Noten bei Sync + FM).
- Tests: `tests/engine_tests.cpp` (ohne JUCE), `tests/program_tests.cpp` (`-DMFS_PTEST=ON`), Standard-Test (`-DSWTD_STANDARD=ON`), Regler (`-DSWTD_KNOBS=ON`).

## Grenzen
- Nichts aus der Firmware des Herstellers, keine Werkspresets oder Wavetables, keine Aufnahmen aus einem Emulator.

## Offen
- Hörtest der Testversion (am meisten offen: Bläser-Ansatz der ersten 50 ms und der Hall), dann Klang nachstellen (Presets in `dsp/Presets.h`).
- Weitere Aufnahmen: Hypersaw mit Density 5 und 9, Resonanz-Reihe, Attack- und LFO-Tempo-Reihe (LFO bisher nur bei 52/95/102 gemessen). Offen auch: waren die äußeren Filternoten wirklich Cutoff 0 und 127?
- Vor dem Release: Name im Markenregister prüfen, unabhängiger Prüfer (Skill), Homepage-Karte, Manual, Mac- und Linux-Build, Icon ansehen, Label `test`/`hold` weg.
- Idee: Schalter für die CC-Belegung des Originals (Steuern mit der Hardware).

## Befehle
- Panel neu zeichnen: `python3 tools/preview/panel.py --export` (schreibt res/panel.jpg, res/case.jpg, res/led.png, src/Layout.h, src/PixelFont.h).
- Bilder ohne Fenster: `-DMFS_SNAPSHOT=ON`, dann `MfsShot out.png 1 PROGRAMM ANSICHT MENÜ SEITE`.
