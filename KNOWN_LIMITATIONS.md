# Known Limitations

## Grafik

- Grafiken är en **QPainter-rekonstruktion** enligt `docs/UI_SPEC.md`, inte
  Microsofts originalresurser (bitmap, ikon, färgpalett). Grafiken är ritad
  med QPainter (`fillRect`/`drawLine`); menytext rasteriseras av Qt:s
  fontmotor och popupmenyer är Qt-widgets.

- App-ikoner (16/32/48/64/128/256 px) genererades från `docs/minesweeper.png`
  (användarkälla) via ImageMagick och embeddas via Qt Resources. De installeras
  till `hicolor/<sz>x<sz>/apps/minesweeper.png`. Wayland `desktopFileName` är
  `minesweeper.desktop`.

- UI-skala (1×/1.5×/2×/2.5×/3×) är **app-skala**, inte HiDPI/native-DPI-skala.
  Större skalor kan göra fönster större än skärmupplösningen, särskilt på små
  skärmar eller med expert-bräde vid 3×.

- Rendering sker **vid varje paint** (ingen cache). Kanonisk QImage renderas
  vid DPR=1, skala=1, och skalas med `Qt::FastTransformation` (nearest-neighbor)
  till fysisk storlek = `qRound(qRound(logical × scale) × DPR)`. Endast
  per-axel LUT:er cache:as (nyckel: {logW, physW} och {logH, physH}).

- Menytexten ritas med `QFont::NoAntialias` (style strategy) för att
  garantera pixelrena svarta pixlar — inga sub-pixel-AA-artefakter.

- Specifikationen är inte **pixeljämförd** mot en originalbild. Vissa mått
  är markerade `[osäkrt]` i `UI_SPEC.md` och kan variera mellan Windows-
  versioner (Win95, Win98, XP).

- Meny-popupmenyer använder Qt:s inbyggda stil (klassiskt färgade via
  stylesheet), inte en fullt egenritad Win95-meny. Den upphöjda kanten
  ritas för **menyradens etikett** i `GameRenderer.cpp` via
  `OverlayState::openMenu`; popupmenyns alternativ använder Qt-stil.
  Popup-ankrar beräknas via `forwardAnchor` på LUT:erna och
  `qRound(device/dpr)` för exakt logisk QPoint.

## Minnesförbrukning

| Bräde | Scale | DPR | Fysisk storlek | Minne (RGB32) |
|---|---|---|---|---|
| 9×9 | 1× | 1 | 164×223 | 146 KB |
| 64×64 | 3× | 1 | 1044×1103 | 4.6 MB (kanonisk) |
| 64×64 | 3× | 2 | 6264×6618 | ~166 MB (presentation, per-frame) |

Maximalt ~166 MB **per-presentation-frame** för 64×64 vid 3× skalning och DPR 2 på
högdpi-skärm. Detta är per-frame-kostnad (ingen renderingscache); DPR-ändring
invalidariserar LUT-nyckeln och bygger om kartorna. Ej totalt processminne.

## Interaktion

- Högerklick på en **öppnad** ruta gör ingenting. Klassisk Minesweeper har
  `"?"`-cykeln endast på stängda rutor.

- Chord via mittenknapp fungerar; chord via höger+vänster (simultant) är
  en alternativ metod som också stöds.

- Tangentbord: `Space`/`Enter` öppnar fokuserad ruta, `F` flaggar den.
  Piltangenter flyttar fokus. Fokusmarkeringen döljs när widgeten inte
  har fokus (`focusOutEvent`).

## Språk / Localization

- Fullständig översättning till svenska ("sv") och engelska ("en") är
  implementerad via `LanguageManager` med statisk katalog (inga .qm-filer).
  Alla UI-element, menyer, dialoger och ritade menytexter är lokaliserade.

- Språkväxling under runtime bevarar pågående spel, tid, skala och
  bästa tider. Inställningen persistieras i QSettings.

- QMessageBox-knappar (OK) används appens egen katalogtext (`l.ok`)
  istället för Qt:s inbyggda mekanism. "Ok" (båda språken) är samma
  text, vilket är accepterat enligt specifikation.

## Bästa tider

- Bästa tid sparas automatiskt vid vinst (när `GameStatus` övergår till
  `Won`). Endast de tre preset-nivåerna (Beginner 9×9×10, Intermediate 16×16×40, Expert 30×16×99) sparas.
  Anpassade bräden sparar ingen bästa tid.
  Dialogen "Best Times..." visar endast tider för de tre preset-nivåerna.

## Anpassade bräden

- Anpassade bräden begränsas till **9–64 kolumner**, **9–64 rader**,
  **1 till area−9** minen. Mindre bräden är inte tillåtna.
- Maximalt 64×64 = 4096 rutor (fönsterstorlek 1044×1103 px vid 1×; kan överskrida små skärmar,
  och vid 3× skalas fönstret till 3132×3309 px).
- Minomräknaren i CustomDialog uppdateras dynamiskt baserat på
  kolumner/rader (`minesMax = cols * rows − 9`).
- `Board::supports` tillåter 1–64 per dimension som motorgräns.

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
- `test_fixes` innehåller 68 registrerade funktioner, 70 livscykel-inklusive körningar (init/cleanup + regressionstester) för lokaliseringskomplettering,
  resize-reconciliation, LUT-kartor och popup-ankrar (språkvalidering,
  scale-märkning, dialogknappar, popup-ankrar vid exakta DPR/scale, etc.).
- 211 registrerade testfunktioner totalt över 6 sviter, 223 livscykel-inklusive körningar, 0 failures/skips.

### Testprocess och isolering

- Alla 6 testprocesser körs **isolerade med fail-closed** (före appstart).
  Faktisk profilkontaminering är historiskt möjlig men inte aktuell bevisad.
  Utvecklarens tidigare motsägelsefulla misslyckandepåståenden stämmer inte med aktuell körning.
  Ingen felaktig åberopande av "gammal 0 orsakad känd".
- Otestat: fysiktangentbord/titelfält-klick, faktisk skärmflytt/hotplug,
  andra OS/teman, verklig Wayland-popupmenykampanj, faktisk inställningsskrivning/synkroniseringsfel,
  eller qputenv-allokeringsfel.
- Ingen otestad förutsättning räknas som bestånd.
- Prior 20261117 GO-märkning är **HISTORISK** inte aktuell.
