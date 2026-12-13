# Minesweeper

Linux-klon av klassiskt Minesweeper (Windows 95-stil) i C++20 med Qt6 Widgets.
Projektet närmar sig den klassiska stilen enligt `docs/UI_SPEC.md`.

## Om det här projektet

Det här spelet är en **testbädd för en lokal AI-modell**. Koden är skriven för
att utvärdera modellens förmåga att bygga, felsöka och underhålla en komplett
C++20/Qt6-kodbas, utvecklat iterativt i omgångar ("Runda 1–10").

## Språk / Language

Appen stödjer språkväxling mellan engelska ("en") och svenska ("sv") via
**Game → Language → English/Svenska**. Valet sparas automatiskt i QSettings
och återställs vid nästa start. Alla användargränssnitt, menyer, dialoger
och ritade menytexter lokaliserades fullständigt (se `src/app/LanguageManager.h/cpp`).
Dialogknappar (OK i QMessageBox) använder nu appens egen katalog (ok/Ok)
istället för Qt:s inbyggda lokaliseringsmekanism.

> **Notera:** Användarikoner (16/32/48/64/128/256 px) genererades från
> `docs/minesweeper.png` via ImageMagick och embeddas via Qt Resources.
> De installeras till `hicolor/<sz>x<sz>/apps/minesweeper.png`.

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

Testsviter (6 sviter, 211 registrerade funktioner, 223 livscykel-inklusive körningar, 0 fail/0 skip):

| Suite          | Funktioner | Livscykel-körningar | Innehåll                           |
|----------------|-----------:|--------------------:|------------------------------------|
| `test_difficulty` | 15         | 17                  | Svårighetsvals, validering, presets |
| `test_board`      | 21         | 23                  | Rutnät, grannar, minor, state      |
| `test_engine`     | 30         | 32                  | First-click, chord, timer, vinst    |
| `test_render`     | 23         | 25                  | DPR, ikonladdning, fysisk inverse  |
| `test_ui`         | 54         | 56                  | Mus/klick, meny, dialog, skala     |
| `test_fixes`      | 68         | 70                  | Resize, raster, input, **lokalisering (17), popup-ankrar** |

**Obs:** 223 är livscykel-inklusive körningar (init + cleanup + test), inte antalet funktioner.

Alla 6 testprocesser körs isolerade med fail-closed (före appstart). Faktisk profilkontaminering är historiskt möjlig men inte aktuell bevisad. Utvecklarens tidigare motsägelsefulla misslyckandepåståenden stämmer inte med aktuell körning.

Lokaliseringstester (`test_fixes`): scale-märkning, språkmeny, dialogknappar,
popup-ankrar (exact position regression), game-state-bevarande, best-times-mnemonik, about-kropp, app-titel,
och persistence.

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
| Meny → Game → Scale (1×/1.5×/2×/2.5×/3×) | Ändrar UI-skala (persist) |
| Meny → Game → Marks (?)       | Vänder marks-flaggan                |
| Meny → Game → Best Times...   | Visar bästa tider per svårighetsgrad |
| Meny (menyrad klickbar)       | Klick på "Game"/"Help" öppnar meny    |

## Bästa tider

Bästa tid sparas automatiskt när ett spel vinner (status → Won).
Bästa tider sparas endast för de tre preset-nivåerna (Beginner, Intermediate, Expert);
anpassade bräden sparar ingen bästa tid.
"Best Times..." visar tider för Beginner, Intermediate och Expert.

**Återställ av bästa tider:** kräver explicit bekräftelse (säker Avbryt som standard).
Endast 3 presets (111-key paths: `best/9x9x10`, `best/16x16x40`, `best/30x16x99`).
Inga preferenser/anpassade poäng/automatisk verklig profil-återställning.
Ändrad spelstatus bevaras. Återställningsvägen klarar alla inmatningar utan att påverka spel.
Temporära kataloger rensas efter process (valfritt); användarinställningar raderas aldrig.

## Fönsterstorlekar

Svårighet | Kolumner | Rader | Minen | Storlek (B × H) vid 1×
----------|----------|-------|-------|--------------------------
Beginner  | 9        | 9     | 10    | 164 × 223
Intermediate | 16   | 16    | 40    | 276 × 335
Expert    | 30       | 16    | 99    | 500 × 335

Formel: `width = 16 × cols + 20`, `height = 16 × rows + 79`.
Faktisk fönsterstorlek = `qRound(base × scale)` där scale väljs i Game → Scale (1×, 1.5×, 2×, 2.5×, 3×) och persistieras i inställningar.

## Skala

Spelet stödjer runtime-UI-skala 1×, 1.5×, 2×, 2.5× och 3×.
Skalan väljs via **Game → Scale** och sparas automatiskt.
Rendering sker vid varje paint (ingen cache): kanonisk QImage renderas
vid DPR=1, skala=1, och skalas sedan med `Qt::FastTransformation`
(till fysisk storlek = qRound(qRound(logical × scale) × DPR)).
Muskoordinater mappas via per-axel LUT (nearest-neighbor) byggda från
QtFast-skalning — inte nominell division.
Popupmenyer anpassas med skalad font och padding.
Popup-ankrar använder forwardAnchor via LUT och qRound(device/dpr).
Skaländring startar inte om eller återställer det pågående spelet.
Skärmbildsläget (`--screenshot`) använder alltid 1× (kanonisk storlek).

**Live final res, AA-text skalad 11×appscale med padding-geometry, bräde nearest unchanged.**
Alla 40 menykombinationer (en/sv × app 1/1.5/2/2.5/3 × DPR 1/1.25/1.5/2) verifierade:
342 checks per DPR, 1 368 totalt, 0 misslyckanden.
Native custom-resize: 24 forced-focus nyckelförsök passera alla språk/backend-rundor.

## Anpassade bräden

Custom-dialogens minområde: `1..(cols × rows − 9)` (upp till 9 skyddsceller kring första klick; området klipps vid kanten: 4 i hörn, 6 på kant).
Kolumner och rader accepteras i intervallet 9–64. Motorstöd (`Board::supports`) tillåter 1–64 per dimension.

## Timer

Timern startar endast vid första giltiga öppning (Ready → Playing) med verklig
förfluten tid via `QElapsedTimer`, 200 ms upplösning, display i hela sekunder
0..999. Stannar vid förlust eller vinst. Bästa tid sparas automatiskt vid vinst.

## Arkitektur

```
src/
  core/       Qt-fri spelmotor (statiskt bibliotek, .cpp-filer)
    Difficulty.cpp/h    Svårighetsgrader (9×9×10, 16×16×40, 30×16×99); validering 9–64 per dimension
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
tests/          ctest-sviter (difficulty, board, engine, render, ui, fixes — 211 registrerade funktioner, 223 livscykel-körningar)
docs/           Specifikationer (UI_SPEC.md)
```

## Hur man läser UI_SPEC.md

`docs/UI_SPEC.md` innehåller alla pixelmått, färger och bevel-tabeller.
Varje mått är en konstant i `Theme.h`. Rendering i `GameRenderer.cpp`
använder dessa konstanter för att placera alla element. Specifikationen
är uppdelad i sektioner: menyrad, toppanel (minräknare/smileys/timer),
och spelfält (ram + rutor).
