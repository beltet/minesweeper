# Known Limitations

## Grafik

- Grafiken är en **QPainter-rekonstruktion** enligt `docs/UI_SPEC.md`, inte
  Microsofts originalresurser (bitmap, ikon, färgpalett). Grafiken är ritad
  med QPainter (`fillRect`/`drawLine`); menytext rasteriseras av Qt:s
  fontmotor och popupmenyer är Qt-widgets.

- Menytexten ritas med `QFont::NoAntialias` (style strategy) för att
  garantera pixelrena svarta pixlar — inga sub-pixel-AA-artefakter.

- Specifikationen är inte **pixeljämförd** mot en originalbild. Vissa mått
  är markerade `[osäkrt]` i `UI_SPEC.md` och kan variera mellan Windows-
  versioner (Win95, Win98, XP).

- Meny-popupmenyer använder Qt:s inbyggda stil (klassiskt färgade via
  stylesheet), inte en fullt egenritad Win95-meny. Den upphöjda kanten
  ritas för **menyradens etikett** i `GameRenderer.cpp` via
  `OverlayState::openMenu`; popupmenyns alternativ använder Qt-stil.

## Interaktion

- Högerklick på en **öppnad** ruta gör ingenting. Klassisk Minesweeper har
  `"?"`-cykeln endast på stängda rutor.

- Chord via mittenknapp fungerar; chord via höger+vänster (simultant) är
  en alternativ metod som också stöds.

- Tangentbord: `Space`/`Enter` öppnar fokuserad ruta, `F` flaggar den.
  Piltangenter flyttar fokus. Fokusmarkeringen döljs när widgeten inte
  har fokus (`focusOutEvent`).

## Bästa tider

- Bästa tid sparas automatiskt vid vinst (när `GameStatus` övergår till
  `Won`). Dialogen "Best Times..." visar tider för Beginner, Intermediate
  och Expert.

## Anpassade bräden

- Anpassade bräden begränsas till **9–30 kolumner**, **9–24 rader**,
  **1 till area−9** minen. Mindre bräden är inte tillåtna.
- Minomräknaren i CustomDialog uppdateras dynamiskt baserat på
  kolumner/rader (`minesMax = cols * rows − 9`).

## Timer

- Timern startar endast vid första giltiga öppning (Ready → Playing) med verklig
  förfluten tid via `QElapsedTimer`, 200 ms upplösning, display i hela sekunder
  0..999. Stannar vid förlust eller vinst. Bästa tid sparas automatiskt vid vinst.
  Den startas inte vid chord, flaggning eller menyinteraktion.

## Skärmbildsläge

- `--state playing/lost/won` replays en sekvens av drag med samma seed
  för att nå önskat läge. Sekvensen är fastkodad i `main.cpp` och
  täcker inte alla möjliga spelbanor — sekvensen försöker alltid nå ett
  faktiskt förlustläge genom att öppna en mina; om brädet redan är avgjort
  kan screenshot-läget i stället visa vinst.
- CLI-validering: okänt `--difficulty` eller `--state` ger exitkod 2
  med felmeddelande till stderr.

## Testning

- `test_ui` kräver `QT_QPA_PLATFORM=offscreen` för headless körning.
  Interaktionstester använder `QTest::mouseClick` med `qWait(50 ms)`
  mellan händelser för att garantera att Qt:s event loop hinner
  bearbeta klicket.
- `BUILD_TESTING=OFF` bygger enbart applikationen utan Qt6::Test.
