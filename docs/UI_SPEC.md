# Visuell specifikation: klassisk Minesweeper

## Status och precision

Detta är en **implementationsnorm**, inte en uppmätning av originalresurser. Normen har verifierats mot implementationens faktiska pixelutdata i flera granskningsrundor; det innebär inte att varje nu angivet krav redan är implementerat. Ingen originalbild eller originalbinär har granskats. Historiskt osäkra men bindande val märks **[osäkert]**, bland annat minans exakta glyf, smileyns detaljer och valet av 2 px segment. Pixeljämförelse med en lokalt tillgänglig, lagligt åtkomlig originalbild av rätt Windows-version vid 100 % återstår. Windows 95, 98 och XP kan skilja sig åt. Ingen antagen historisk detalj är ett påstående om uppmätt exakthet.

## Koordinater och layout

Alla koordinater och mått är heltal i logiska px vid 1×. Origo är klientytans övre vänstra hörn, x ökar åt höger och y nedåt. Rektanglar anges `(x,y,bredd,höjd)` och täcker `x..x+bredd-1`, `y..y+höjd-1`. Ritordningen är bakgrund, ramar, innehåll, överlägg. Klipp alla element till sin rektangel. Ritning av enskilda pixlar ska inte använda centrerade pennor med tvetydiga ändpunkter: fyll 1×1-rektanglar.

* Menyrad: `(0,0,W,19*scale)` [osäkert]. Menyradens bakgrund och bevel ritas i den canonicala presentationen (nearest-neighbor-skala). **MenyTEXT ritas separat efter bufferten med Qt:s normala textritning** — `setPixelSize(qRound(11*scale))`, ej fet, svart penna, **med textantialiasing** (användbarhet undantag: läsbar text vid alla DPRs, inte pixelart). Lodrätt centrerad i y=0..`19*scale-1`. Live-bevel använder standardpen 1 logisk px (ej `1*scale` logiska px). Formler: `p=qRound(4*scale)`, `gap=qRound(8*scale)`, `H=qRound(19*scale)`, `A=Fm.horizontalAdvance(clean label)`. **Game** item: `x=p`, `width=A+2*p`, `height=H`. **Game** text: `x=2*p`. **Help** item: `x=p+(A+2*p)+gap`. **Help** text: `x=Help-x+p`. Vid 1× engelska: Game item `x=4,width=39`, text `x=8`; Help item `x=51`, text `x=55`. Öppen menyetikett: upphöjd 1 logisk px-kant enligt kanttabellen. Tangentbordsåtkomst bevaras; ingen ytterligare marginal. Engelska `Game`/`Help` och `Beginner`/`Intermediate`/`Expert`/`Custom` är avsiktliga; svensk version: `Spel`/`Hjälp`. Typsnittsfamilj [osäkert].
* Under menyn: enfärgad yta med 7 px yttermarginal upptill, till vänster, till höger och nedtill [osäkert]. Ingen extra Qt-layoutmarginal eller spacing.
* Toppanel: `(TOPBAR_X,TOPBAR_Y,P,34)`, där `TOPBAR_X=7`, `TOPBAR_Y=26`, `P=W-14`; nedsänkt ram 2 px. Inre rektangel är `(TOPBAR_X+2,TOPBAR_Y+2,P-4,30)` = `(9,28,W-18,30)`. Minräknaren börjar vid inre vänsterkant + 4, timern vid inre högra exklusiva kant − 4 − 39; båda är 39×23 med y=`TOPBAR_Y+5`. Smiley är 26×26, x=`floor((W-26)/2)`, y=`TOPBAR_Y+4`. Formlerna behåller marginal och centrering vid alla brädbredder; `P` skiljer panelbredd från klientbredd `W`.
* Spelfältsram: `(7,66,16*C+6,16*R+6)`, 3 px, alltså 6 px mellan toppanel och spelfältsram. Första rutan ligger `(10,69)`. Ruta `(kolumn,rad)` ligger på `(10+16*kolumn,69+16*rad)`.
* Varje ruta är exakt 16×16. Stängd ruta har upphöjd kant 2 px; öppen ruta är en plan 1 px rutlinje upptill och till vänster, inte en full nedsänkt 3D-ram. Nedtryckt förhandsvisning använder samma plana yta och rutlinjer. Detta är ett medvetet undantag från beskrivningen ”öppnad tom ruta nedsänkt”: en full bevel runt varje öppen ruta ger inte klassisk sammanhängande spelplan [osäkert: verifiera mot originalbild].

För C kolumner och R rader: `W=16*C+20`, `H=16*R+79`. Höjden inkluderar menyraden men **inte** titelrad eller fönsterhanterarens dekoration.

| Läge | Bräde | Bredd | Höjd | Klientyta |
|---|---:|---:|---:|---:|
| Beginner | 9×9 | 7+3+9×16+3+7 = 164 | 19+7+34+6+3+9×16+3+7 = 223 | **164×223** |
| Intermediate | 16×16 | 7+3+16×16+3+7 = 276 | 19+7+34+6+3+16×16+3+7 = 335 | **276×335** |
| Expert | 30×16 | 7+3+30×16+3+7 = 500 | 19+7+34+6+3+16×16+3+7 = 335 | **500×335** |

Om fönsterhanterarens ytterram inte ger klassisk känsla: rekommendera en systemritad titelrad och 4 px OS-ram [osäkert]; dessa ligger **utanför** klientytan, är inte garanterade av Qt/Linux och räknas inte in ovan. Rita inte ytterligare en klientram utan att uttryckligen ändra klientmåtten. Behåll systemets flyttning, stängning och tangentbordsfunktioner.

### Layouttabell: Beginner

Alla rektanglar är absoluta klientkoordinater. Avståndet mellan vänster display och smiley är 17 px; mellan smiley och höger display 17 px.

| Element | x | y | bredd | höjd |
|---|---:|---:|---:|---:|
| Klientyta | 0 | 0 | 164 | 223 |
| Menyrad | 0 | 0 | 164 | 19 |
| Yta under meny | 0 | 19 | 164 | 204 |
| Toppanel, inklusive ram | 7 | 26 | 150 | 34 |
| Toppanel, innanför ram | 9 | 28 | 146 | 30 |
| Minräknare | 13 | 31 | 39 | 23 |
| Minräknare tecken 1 / 2 / 3 | 13 / 26 / 39 | 31 | 13 vardera | 23 |
| Smileyknapp | 69 | 30 | 26 | 26 |
| Ansiktets 19×19-ruta | 72 | 33 | 19 | 19 |
| Timer | 112 | 31 | 39 | 23 |
| Timer tecken 1 / 2 / 3 | 112 / 125 / 138 | 31 | 13 vardera | 23 |
| Spelfältsram inklusive innehåll | 7 | 66 | 150 | 150 |
| Spelfält innanför ram | 10 | 69 | 144 | 144 |
| Första rutan | 10 | 69 | 16 | 16 |
| Sista rutan, rad 9 kolumn 9 | 138 | 197 | 16 | 16 |
| Nedre marginal | 0 | 216 | 164 | 7 |

### Layouttabell: Expert

| Element | x | y | bredd | höjd |
|---|---:|---:|---:|---:|
| Klientyta | 0 | 0 | 500 | 335 |
| Menyrad | 0 | 0 | 500 | 19 |
| Toppanel inklusive ram / inre | 7 / 9 | 26 / 28 | 486 / 482 | 34 / 30 |
| Minräknare | 13 | 31 | 39 | 23 |
| Smileyknapp / ansiktsruta | 237 / 240 | 30 / 33 | 26 / 19 | 26 / 19 |
| Timer | 448 | 31 | 39 | 23 |
| Spelfältsram / innehåll | 7 / 10 | 66 / 69 | 486 / 480 | 262 / 256 |
| Första / sista rutan | 10 / 474 | 69 / 309 | 16 | 16 |

Kontroll: Beginner `9+4=13`, `floor((164-26)/2)=69`, `(9+146)-4-39=112`; Expert `9+4=13`, `floor((500-26)/2)=237`, `(9+482)-4-39=448`. Den exklusiva högerkanten undviker ett koordinatfel på 1 px.

## Palett

Helt opaka färger, ingen färgblandning. I tabellen är klassisk rekonstruktion av segmentens släckta nyans och ikonfärger [osäkert].

| Användning | Hex |
|---|---|
| Yta, öppen spelplansbakgrund, knappfyllning | `#C0C0C0` |
| Ljus kant | `#FFFFFF` |
| Mörk kant, rutlinje | `#808080` |
| Mörk skugga, kontur, mina, flaggstång | `#000000` |
| Displaybakgrund | `#000000` |
| Segment tänt / släckt | `#FF0000` / `#400000` |
| 1 / 2 / 3 / 4 | `#0000FF` / `#008000` / `#FF0000` / `#000080` |
| 5 / 6 / 7 / 8 | `#800000` / `#008080` / `#000000` / `#808080` |
| Flagga: vimpel / stång och bas | `#FF0000` / `#000000` |
| Mina: kropp och taggar / glans | `#000000` / `#FFFFFF` |
| Exploderad rutas bakgrund / felkryss | `#FF0000` / `#FF0000` |
| Frågetecken | `#000000` |
| Smiley: ansikte / kontur och detaljer | `#FFFF00` / `#000000` |

Bakgrunden är **inte** 50 % dither: använd enfärgad `#C0C0C0`. Inget raster, textur, gradient eller halvtransparent skugga.

## Kantalgoritmer

Alla följande regler har explicita hörn: skriv först hela överkanten och hela vänsterkanten, därefter hela nederkanten och hela högerkanten, utom för rutor där ordningen är den omvända. Därigenom får övre högra och nedre vänstra hörnet neder-/högerkantens färg, men på rutor över-/vänsterkantens färg. Nästa ring ritas en pixel inåt. Fyll hela rektangeln med `#C0C0C0` före ringarna, eller rutans innandöme efter ringarna.

| Variant | Ring | Över + vänster | Neder + höger |
|---|---:|---|---|
| Raised 1 px | 0 | `#FFFFFF` | `#808080` |
| Raised 2 px, knapp | 0 | `#FFFFFF` | `#000000` |
| Raised 2 px, knapp | 1 | `#C0C0C0` | `#808080` |
| Raised 2 px, ruta | 0 och 1 | `#FFFFFF` | `#808080` |
| Sunken 1 px | 0 | `#808080` | `#FFFFFF` |
| Sunken 2 px, panel | 0 | `#808080` | `#FFFFFF` |
| Sunken 2 px, panel | 1 | `#000000` | `#C0C0C0` |
| Spelfältsram 3 px | 0 | `#808080` | `#FFFFFF` |
| Spelfältsram 3 px | 1 | `#000000` | `#C0C0C0` |
| Spelfältsram 3 px | 2 | `#808080` | `#C0C0C0` |

Ring 2 för spelfältet samt knappens inre ring är [osäkert]. Rutans grå mörka kant ersätter svart: svart gav ett hårt svartrutigt intryck i stället för en mjuk grå 3D-kant. Knappar behåller svart ytterskugga. Ingen automatisk Qt-style-bevel. Stängd rutas innandöme är `(2,2,12,12)`. Öppen rutas lokala yta fylls `#C0C0C0`, rita sedan y=0, x=0..15 och x=0, y=0..15 i `#808080`. Detta ger 1 px kant på över-/vänstersidan och ingen extra linje på neder-/högersidan. Rutor ritas utan mellanrum.

## Displayer: 3 × 13×23

Varje display består av tre kant-i-kant-celler, svart bakgrund utan separat ram [osäkert]. I varje cell är lokala x=0..12 och y=0..22. Segmenten är heltäckande rektanglar, ingen AA eller rundning [osäkert]. Rita släckta respektive aktiva segment i sina färger. Horisontella segment är 7×2 och vertikala 2×6; minsta gap är 1 px. Valet 2 px är historiskt [osäkert], men bindande: 3 px blev grötigt på 13×23; 2 px ger bättre läsbarhet och originalintryck.

| Segment | Rektangel `(x,y,w,h)` |
|---|---|
| a, överst | `(3,1,7,2)` |
| f, övre vänster | `(0,4,2,6)` |
| b, övre höger | `(11,4,2,6)` |
| g, mitt | `(3,10,7,2)` |
| e, nedre vänster | `(0,13,2,6)` |
| c, nedre höger | `(11,13,2,6)` |
| d, nederst | `(3,20,7,2)` |

Aktiva segment: `0=abcdef`, `1=bc`, `2=abdeg`, `3=abcdg`, `4=bcfg`, `5=acdfg`, `6=acdefg`, `7=abc`, `8=abcdefg`, `9=abcdfg`, `-=g`. Nollans mittsegment är släckt; minustecknets enda tända segment är g. Rita inte alls tecken utanför `0–9` och `-`: kontroll före tabellindexering förhindrar index utanför tabellen. Segmenten är ordnade i **en rad**, aldrig radbrutna.

Timer visar heltal 000–999, mättas vid 999. Minräknare visar 000–999 för icke-negativa värden och `-01` till `-99` för negativa; mätta vid -99 respektive 999. Tre tecken och inledande nollor ger stabil displaybredd även vid negativa värden. Exempel: `000`, `009`, `-01`. Färger och former ändras inte med värdet.

## Rutikoner och siffror

Koordinater i detta avsnitt är lokala till 16×16-rutan. Ikoner klipps till rutan. Måtten nedan är valda, reproducerbara approximationer [osäkert]; kontrollera pixel för pixel mot originalresurs.

* **Flagga:** på stängd ruta, ovanpå bevel. Stång svart: x=8, y=4..11. Röd vimpel är raderna y=4: x=5..7; y=5: x=3..7; y=6: x=2..7; y=7: x=3..7; y=8: x=5..7. Svart bas: x=6..10, y=11 och x=5..11, y=12. Ingen flagga förskjuts vid normaltillstånd.
* **Mina:** på öppen ruta. Kroppens centrum `(8,8)`, fyll svart alla heltalspixlar med `(x-8)²+(y-8)²≤16` (radie 4). Åtta svarta taggar är linjer från centrum till ändpunkterna `(8,2)`, `(8,14)`, `(2,8)`, `(14,8)`, `(4,4)`, `(12,4)`, `(4,12)`, `(12,12)`; diagonalerna är 45° pixelsteg, axiella taggar sträcker sig 2 px utanför kroppen. Rita till sist en vit glanspixel `(7,6)`.
* **Exploderad mina:** rita öppen ruta, fyll `(1,1,14,14)` rött och rita därefter minan svart med svarta taggar och vit glansprick. Grå rutlinjer förblir synliga; svart mina på rött ger igenkännbar kontrast.
* **Felaktig flagga:** endast efter förlust, för varje flaggad cell utan mina (`!mine`), rita stängd ruta + flagga + rött kryss med pixlar `(i,i)` och `(15-i,i)` för i=3..12, 1 px tjockt. Villkoret markerar felplacering, inte en korrekt flaggad mina. Originalversioner kan visa en överkryssad mina i stället [osäkert].
* **Frågetecken:** rita svart 5×7-matrisen nedan på `(6,4)` ovanpå stängd ruta. Frågetecknet ersätter flaggan, inte minan.

För öppnade tal rita följande 5×7-matris i respektive klassisk sifferfärg enligt paletten. `#` betyder en hel färgad pixel och `.` ingen pixel. Koda varje rad med 5 bitar MSB-först: bit 4 är vänster pixel, bit 0 höger; detta förhindrar spegelvändning. Ursprung `(6,5)` i 16×16-rutan, samma för alla tal. Ingen font, fetstil, AA eller skalning inom rutan. Femmans två sista rader är korrigerade för en läsbar klassisk form; övriga siffror behålls.

```text
1       2       3       4       5       6       7       8       ?
..#..   .###.   ####.   ...#.   #####   .###.   #####   .###.   .###.
.##..   #...#   ....#   ..##.   #....   #....   ....#   #...#   #...#
..#..   ....#   ....#   .#.#.   #....   #....   ...#.   #...#   ....#
..#..   ...#.   .###.   #..#.   ####.   ####.   ..#..   .###.   ...#.
..#..   ..#..   ....#   #####   ....#   #...#   .#...   #...#   ..#..
..#..   .#...   ....#   ...#.   ...#.   #...#   .#...   #...#   .....
.###.   #####   ####.   ...#.   ###..   .###.   .#...   .###.   ..#..
```

## Smiley och knapp

Knapp 26×26, raised 2 px enligt tabellen. Ansiktets lokala ruta börjar på knappens `(3,3)`, storlek 19×19. All geometri nedan har origo i ansiktsrutan. Ansiktscirkelns centrum är `(9,9)`, radie 9. För exakt rasterisering: fyll svart för alla heltalspunkter med `(x-9)²+(y-9)²≤81`; fyll därefter gult där `(x-9)²+(y-9)²≤64`. Därmed är konturen svart och pixelbestämd, utan att förlita sig på Qt:s ellipsrasterisering. Alla detaljer är svarta. Geometrin och dimensionen [osäkert] verifieras mot originalbild.

* **Leende:** ögon `(6,6,2,3)` och `(11,6,2,3)`. Munpixlar: `(5,12)`, `(6,13)`, `(7,14)`, `(8,14)`, `(9,14)`, `(10,14)`, `(11,14)`, `(12,13)`, `(13,12)`.
* **Förvånad:** samma ögon; mun är svarta pixlar `(8,12)`, `(9,12)`, `(10,12)`, `(7,13)`, `(11,13)`, `(7,14)`, `(11,14)`, `(8,15)`, `(9,15)`, `(10,15)`; den gula mittpunkten lämnas orörd.
* **Död:** två X-ögon: för vartdera x-ursprunget 5 respektive 11, rita `(x+i,6+i)` och `(x+2-i,6+i)` för i=0..2. Mun: `(6,14)`, `(7,13)`, `(8,13)`, `(9,13)`, `(10,13)`, `(11,13)`, `(12,14)`.
* **Vinst:** solglasögon som svarta rektanglar `(3,6,5,3)` och `(11,6,5,3)` med svart brygga `(8,7,3,1)`; samma mun som leende.

Nedtryckt smileyknapp använder sunken 2 px i stället för raised 2 px och flyttar **hela ansiktet** `(1,1)` utan att flytta knappramen. Klipp till knappens inre `(2,2,22,22)`. Ansiktstillstånd och knapptryckning är separata tillstånd.

## Visuella interaktionstillstånd

1. Stängd, omarkerad ruta under vänsterknapp före släpp visas som plan öppen tom ruta; innehåll avslöjas först vid giltigt släpp. Släpp utanför eller avbruten gest återställer utseendet utan öppning. Flaggade rutor förhandsöppnas inte.
2. Vid chord med båda knapparna över ett redan öppnat tal visas samtliga angränsande stängda, omarkerade rutor som plana tomma rutor samtidigt; flaggor och redan öppna rutor ändras inte. Vid avbruten gest återställs förhandsvisningen. Faktisk öppning och eventuell förlust sker först när spelreglernas chord-villkor uppfylls vid släpp.
3. Smiley visar förvånat ansikte medan en giltig öppnings- eller chord-gest hålls nere över spelplanen, annars leende under pågående spel. Förlust visar död; vinst visar solglasögon. Sluttillstånd har företräde över förvåning. Att trycka på smiley ger nedtryckt knapp, och giltigt släpp återstartar enligt spelets regler.
4. Markering växlar enligt spelets konfiguration flagga → frågetecken → omarkerad, eller flagga → omarkerad om frågor är avstängda. Ingen hover-effekt, färgändring eller animation: klassisk Windows Minesweeper har ingen sådan rut-hover. Ett eventuellt tangentbordsfokus ska däremot vara synligt och får inte döljas: rita en svart/vit 1 px alternerande punktlinje innanför aktuell rutas kant, utan att ändra rutans tillstånd. Ange tangentbordsstyrning i hjälpmenyn. Fokusmarkeringen är ett tillgänglighetstillägg, inte en påstått originaltrogen detalj.

## HiDPI och implementation

Rita i logiska 1×-koordinater. Anropa `QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::Round)` före skapandet av `QApplication`. Stäng av `QPainter::Antialiasing` och `SmoothPixmapTransform`. **Textundantag:** menytext (menyraden + popup-menyer + språkmeny) använder **antialiasing** som en användbarhetsförbättring — läsbarhet vid alla DPRs och skalor. Spelbrädans pixlar, rutor, siffror och smiley behåller **ingen antialiasing** (pixelart-regeln oförändrad). Vid skalning över 1× låt Qt skala logiska koordinater; avrundningspolicyn kan ändra den effektiva skalningsfaktorn. Vid icke-heltalig faktisk skalning garanteras inte jämnt stora fysiska pixlar: kontrollera 100 %, 150 % och 200 % på målplattformen och jämför pixelperfekt vid 100 %. Ingen separat dubbelapplicerad device-pixel-ratio.

### Checklista för utvecklare

- [ ] Beräkna klientmått och absoluta positioner med formlerna; nollställ oavsiktliga Qt-layoutmarginaler. Kontrollera särskilt att menyraden ingår i höjden.
- [ ] Implementera `drawRaised(QPainter&, QRect, int)` och `drawSunken(...)` med tabellens ringfärger och hörnordning; särskild `drawBoardFrame` för 3 px.
- [ ] Implementera `drawTile`, `drawFlag`, `drawMine`, `drawQuestion`, `drawDigitMatrix` och felkrysset med lokala heltalskoordinater och uttrycklig klippning.
- [ ] Implementera `drawSevenSegmentChar` och en formatterare för exakt tre tecken; rita släckta segment först och verifiera `000`, `-01`, `999` utan radbrytning.
- [ ] Implementera `drawSmiley(face, pressed)` med pixelregeln för cirkeln, fyra ansikten och separat knappbevel.
- [ ] Testa alla tillstånd, avbrutet musklick, chord, markering, vinst/förlust, synligt fokus och menyn med tangentbord. Säkerställ att färg inte är enda informationsbäraren.
- [ ] Följ respektive kantordning, inklusive rutornas undantag; undvik AA, Qt-standardfonter för brädsiffror, fel färg för 4–8, en smiley större än 26×26 och ramar som lägger till oväntade pixlar.
- [ ] Gör skärmbilds- och pixeljämförelse vid 1× samt kontrollera DPI, menyradsklippning och tangentbordsåtkomst på målplattformen. Historisk pixelöverensstämmelse är inte verifierad i denna specifikation.
