# Minesweeper

Linux-klon av klassiskt Minesweeper (Windows 95-stil) i C++20 med Qt6 Widgets.
Projektet är en pixel-accurat rekonstruktion enligt `docs/UI_SPEC.md`.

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

## Kör

```bash
./build/minesweeper
```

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
| `--seed`      | godtyckligt heltal (default 1) |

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

## Fönsterstorlekar

Svårighet | Kolumner | Rader | Minen | Storlek (B × H)
----------|----------|-------|-------|------------------
Beginner  | 9        | 9     | 10    | 164 × 223
Intermediate | 16   | 16    | 40    | 276 × 335
Expert    | 30       | 16    | 99    | 500 × 335

Formel: `width = 16 × cols + 20`, `height = 16 × rows + 79`.

## Arkitektur

```
src/
  core/       Qt-fri spelmotor
    Difficulty.cpp/h    Svårighetsgrader (9×9×10, 16×16×40, 30×16×99)
    Rng.h               RNG-abstraktion (StdRng, SeqRng)
    Board.cpp/h         Rutnät med minor, granntell, flaggor
    GameEngine.cpp/h    Spelstatus, first-click-skydd, chord, timer
  ui/           Rendering och UI
    Theme.h             Alla mått och färger (en källa)
    Bevel.cpp/h         Win95-bevel-ramar
    DigitDisplay.cpp/h  7-segment display (000–999)
    SmileyButton.cpp/h  26×26 smiley-knapp (leende/överraskad/död/sov)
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
