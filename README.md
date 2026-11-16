# Minesweeper

Linux-klon av klassiskt Minesweeper (Windows 95-stil) i C++20 med Qt6 Widgets.
Projektet närmar sig den klassiska stilen enligt `docs/UI_SPEC.md`.

## Beroenden

| Paket            | Versionskrav   |
|------------------|----------------|
| cmake            | ≥ 3.21         |
| byggsystem       | ninja          |
| C++-kompilator   | g++ med C++20  |
| Qt6              | qt6-base-dev (Widgets + Test) |

## Bygg

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

### Bygg utan tester

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build -j$(nproc)
```

## Kör

```bash
./build/minesweeper
```

## Installation

```bash
cmake --install build --prefix "$HOME/.local"
```

Installationsmålet innehåller `bin/minesweeper` och dokumentationsfiler.
Efter installation ligger dokumentationen i `<prefix>/share/doc/Minesweeper/` (README.md, UI_SPEC.md, KNOWN_LIMITATIONS.md); relativa länkar i den installerade README:n gäller därför inte.
Kör `minesweeper --help` för att verifiera.

## Testa

```bash
ctest --test-dir build --output-on-failure
```

## Headless skärmbild

```bash
QT_QPA_PLATFORM=offscreen ./build/minesweeper \
  --screenshot out.png \
  --difficulty expert \
  --state playing \
  --seed 7
```

Tillåtna värden:

| Flagga        | Värden                      |
|---------------|-----------------------------|
| `--difficulty`| `beginner` · `intermediate` · `expert` |
| `--state`     | `fresh` · `playing` · `lost` · `won` |
| `--seed`      | heltal i intervallet INT_MIN..UINT_MAX (default 1) |

## Kontroller

| Kontroll                      | Vad händer                              |
|-------------------------------|-----------------------------------------|
| Vänsterklick på ruta          | Öppnar ruta                           |
| Högerklick på ruta            | Flaggar → ? → Hidden (cykel)         |
| Mittenklick på sifferruta     | Chord — öppnar osäkra grannar        |
| F2                          | Startar nytt spel                     |
| Piltangenter                  | Flyttar fokus på brädet             |
| Space / Enter                 | Öppnar fokuserad ruta               |
| F                           | Flaggar fokuserad ruta              |
| Meny → Game → Beginner/...    | Byter svårighet, nytt spel           |
| Meny → Game → Marks (?)       | Vänder marks-flaggan                |
| Meny → Game → Best Times...   | Visar bästa tider per svårighetsgrad |
| Meny (menyrad klickbar)       | Klick på "Game"/"Help" öppnar meny    |

## Bästa tider

Bästa tid sparas automatiskt när ett spel vinner (status → Won).
"Best Times..." visar tider för Beginner, Intermediate och Expert.

## Fönsterstorlekar

Svårighet | Kolumner | Rader | Minen | Storlek (B × H)
----------|----------|-------|-------|------------------
Beginner  | 9        | 9     | 10    | 164 × 223
Intermediate | 16   | 16    | 40    | 276 × 335
Expert    | 30       | 16    | 99    | 500 × 335

Formel: `width = 16 × cols + 20`, `height = 16 × rows + 79`.

## Anpassade bräden

Custom-dialogens minområde: `1..(cols × rows − 9)` (upp till 9 skyddsceller kring första klick; området klipps vid kanten: 4 i hörn, 6 på kant).

## Timer

Timern startar endast vid första giltiga öppning (Ready → Playing) med verklig
förfluten tid via `QElapsedTimer`, 200 ms upplösning, display i hela sekunder
0..999. Stannar vid förlust eller vinst. Bästa tid sparas automatiskt vid vinst.

## Arkitektur

```
src/
  core/       Qt-fri spelmotor (statiskt bibliotek, .cpp-filer)
    Difficulty.cpp/h    Svårighetsgrader (9×9×10, 16×16×40, 30×16×99)
    Rng.h               RNG-abstraktion (StdRng, SeqRng)
    Board.cpp/h         Rutnät med minor, granntell, flaggor
    GameEngine.cpp/h    Spelstatus, first-click-skydd, chord, timer
  ui/           Rendering och UI (länkar Qt6::Widgets)
    Theme.h             Alla mått och färger (en källa)
    Bevel.cpp/h         Win95-bevel-ramar
    DigitDisplay.cpp/h  7-segment display (000–999)
    SmileyButton.cpp/h  26×26 smiley-knapp (leende/överraskad/död/vinst med solglasögon)
    TilePainter.cpp/h   Enkel rutritning (flagga, mina, siffra, kryss)
    GameRenderer.cpp/h  Central renderingsfunktion
    MainWindow.cpp/h    Huvudfönstret (mus, tangentbord, meny)
  app/          Inställningar och dialoger
    Settings.cpp/h      QSettings-baserad inställningslagring
    CustomDialog.cpp/h  Dialog för anpassade bräden
main.cpp        Entrépunkt + CLI-screenshot-läge
tests/          ctest-sviter (difficulty, board, engine, render, ui)
docs/           Specifikationer (UI_SPEC.md)
```

## Hur man läser UI_SPEC.md

`docs/UI_SPEC.md` innehåller alla pixelmått, färger och bevel-tabeller.
Varje mått är en konstant i `Theme.h`. Rendering i `GameRenderer.cpp`
använder dessa konstanter för att placera alla element. Specifikationen
är uppdelad i sektioner: menyrad, toppanel (minräknare/smileys/timer),
och spelfält (ram + rutor).
