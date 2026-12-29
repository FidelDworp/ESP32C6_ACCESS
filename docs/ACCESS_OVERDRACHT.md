# Overdracht — ACCESS (buitenverlichting, ESP32C6_ACCESS)

*Stand 28 december 2026 — Filip Delannoy (FiDel), Zarlardinge (BE)*

Dit document start een nieuw gesprek met Claude over de buitenverlichting. Ontwerp en contract: [`ACCESS_STANDAARD.md`](ACCESS_STANDAARD.md). Versiegeschiedenis: de kop van de sketch.

**Werkwijze en afspraken:** zie de [overkoepelende overdracht](https://github.com/FidelDworp/Zarlardinge-Home-Automation/blob/main/docs/ZARLAR_OVERDRACHT.md) (ook de algemene lessen §1). Kort: Nederlands · nooit een sketch of script zonder GO · eerst een plan, één stap per versie (versiekop + changelog) en daarna een 48 u-test · alles via OTA · `/json`-keys en bedieningsadressen niet wijzigen zonder akkoord · na GO compileert Claude met de vaste versies en zet de `.bin` in `bin/`.

---

## 1. Stand

| Controller | IP | Zones | Stand |
|---|---|---|---|
| ACCESS1 | 192.168.0.82 | D, W4, S (zuid + west) | klaar op tafel (28/12): shield v1.0, sketch v0.3.11, online op .82. Nog te plaatsen (v0.4); neemt de Photon R8-ACCESS over |
| ACCESS2 | 192.168.0.83 | W1, N1 (noord, gastenkamer) | nog te bouwen |
| ACCESS3 | 192.168.0.84 | N2, E (Gastenkamer) | **draait sketch v0.3.11** (17/12; RPi op server.js v2.16) in de bedradingskast van de gastenkamer (vroeger het testbord "ACCESS1") |

- **Sketch v0.3.11** (`bin/ESP32_C6_ACCESS_v0.3.11.ino.bin`, gebouwd in de sessie met de vaste versies): zones met AUTO/MANUEEL en override, dimmen (sinus, gamma 2,2, PWM 14 bit/1 kHz), landingspagina met grondplan, luxsensor TSL2561, dag/nacht-bronnen (sensor → andere ACCESS → zon → vast), wifi-herstel, OTA-pagina zoals ROOM, zelf loggen naar Google Sheets, "PIR ja/nee" per zone, MANUEEL per zone ("uit" blijft uit tot de override-tijd, terug naar AUTO met `/set_zone?auto=1`), PIR die > 5 min hoog blijft wordt genegeerd, configbestand (`/config.json` bekijken/downloaden, terugzetten), bron dag/nacht bij naam (zonklok) en zonder bron altijd nacht.
- **ACCESS3 hardware (16/12):** E1 werkt; E2 brandt gedimd (slecht contact); N2-lamp werkt niet (vermoedelijk oxidatie). **PIR's in de dakrand aangesloten (16/12):** E1 en E2 (via PIReX → Sense 4) werken perfect; **N2 (HC-SR501 → Sense 2) reageert niet**: op de foto (17/12) ontbreekt de witte Fresnel-lens, het gat in het houten plaatje staat open (vocht, insecten) → sensor vervangen en de lens/opening afdichten. N2-lamp en N2-PIR vervangen vraagt een hoge uitschuifladder en beter weer; tot dan "PIR: nee" voor N2. Metingen in de standaard §1.1.1. Pull-down van 470 kΩ–1 MΩ op Sense 4 aanbevolen (rust 0,53 V achter de PIReX).
- **Geen luxsensor in gebruik:** de TSL2561 van het room-testbord lijkt defect; FiDel soldeert een andere. ACCESS3 gebruikt nu de berekende zon (`lb` = 2). "Dag/nacht van" leegmaken zolang .82 niet bestaat (anders elke minuut tot 1,5 s wachten).
- **Logging:** sheet "*S-ACCESS_Log" (`1Yj3PyC-pSa7QXXIoZ4t436vczCC3Wo2fEtxHjJFttSw`), Apps Script [`GoogleScript/ACCESS_GoogleScript.gs`](../GoogleScript/ACCESS_GoogleScript.gs) v1.1: één rij per controller per loginterval, keuzelijst controller in C1, mail als een controller > 30 min niets stuurt. Installeren: Extensies → Apps Script → code plakken → Implementeren → Web-app, uitvoeren als ikzelf, toegang **iedereen** → URL in `/settings` van elke ACCESS → in de sheet menu ACCESS → Installeren / herstellen.
- **Portal (RPi, server.js v2.16):** één kaart **Buiten** en één pagina `access.html` met alle zones van ACCESS1–3 op één grondplan, Controller UI onderaan met keuze 1/2/3.
- **Apple Home (plugin v0.9.1):** 7 lampen ("Voordeur (D)" …) en 3 schakelaars "Auto ACCESS1–3" als aparte toestellen; elk volgt zijn eigen controller ("geen reactie" als die offline is). De Photon-knoppen Terras/Veldkant/Voordeur (R8) blijven tot v0.4.
- **Dashboard rij 3** leest nog R8-ACCESS (Worker: `mw1`, `mw2`, `ms`, `lw1`, `lw2`, `ls`, `au`) tot v0.4.

## 2. Volgende stappen

0. **Configbestand** `bin/ACCESS3_config_2026-12-28.json` (v0.3.11) staat in de repo; na elke wijziging in `/settings` opnieuw downloaden. Pull-down 100 kΩ op Sense 4 zit erop (17/12); ook op Sense 2 aanbevolen. 's Avonds de PIR's opvolgen in de sheet (16/12 bleven E en N2 uren hoog).

- **Voeding ACCESS1 (beslist 28/12):** één omvormertje XL4015 (12 V in, vanaf de 12V-rail in de keukenkast via een eigen zekering van 2 A; 5,06 V uit; het printje hangt sinds 29/12 in de keukenkast, nog niet aangesloten) voor ACCESS1 en de controller van de wasplaats samen, met de 5V-zekering van 2 A erachter. Zie ROOMS_OVERDRACHT 4e. **Bij het wisselen:** MOV-W1 van RS 1 naar RS 2, MOV-W2 van RS 2 naar RS 4, MOV-E/PWM-E/MOV-N1/PWM-N1 los, en het **brugje tussen RS 8 en Option 1 weg** (RS 8 is op het ESP32-shield een 3,3V-uitgang).
- **Nieuw bord (28/12):** `bin/ESP32_C6_ACCESS_v0.3.11_VOLLEDIG.bin` (bootloader + partitietabel + firmware) op adres `0x0` via https://espressif.github.io/esptool-js/, poort "UART". Nooit via OTA. Samengesteld uit de bootloader en partitietabel van ROOM v3.26 (zelfde core en partities) en de bestaande `v0.3.11.ino.bin`. ACCESS1 komt op een shield v1.0 met brugje Option 1 → VCC_5V.

1. **v0.4 — ACCESS1 plaatsen** (in de kast wasplaats/ACCESS, zonder de I2C-expander van R8, zie standaard §4.1)**:** Dashboard rij 3 en `server.js` (KNOPPEN Terras/Veldkant/Voordeur weg) naar ACCESS1, R8 uit. Vooraf nakijken bij R8: terraslicht (S) gaat niet aan (andere oorzaak), koppeling W1 → W2, PIR W2 volgens de code defect, PIReX-combinatie MOV-W1 + MOV-W3 + MOV-DN (W1 gaat naar ACCESS2).
2. **v0.5 — deurcontacten in `/json`** (`c<code>`, standaard §4.1: ACCESS1 `SD`, `VD`; ACCESS3 `AD`, `BD`), daarna deuren in de portal. Stand 28/12: nog geen contacten geplaatst, enkel datakabels; reed-schakelaars en magneetjes in voorraad; lage prioriteit.
3. **ACCESS2** bouwen.
4. **Open:** de LED pulseert bij lage waarden (0–20 %) tijdens trage dimtijden (10 s); vermoedelijk de driver: test vaste lage waarden met dimtijd 0 en PWM 250/500/2000 Hz. De post naar Google blokkeert de loop ±1–2 s (fades staan even stil): opvolgen.

5. **Apple Home: elk element een apart toestel (FiDel 9/12).** Elke lamp, sensor of schakelaar van een room of systeem verschijnt als **apart toestel met eigen naam**, niet als onderdeel van één samengesteld toestel (Apple toont de namen van onderdelen niet). Gedaan: buitenlichten (bridge v0.9.1), gastenkamer (bridge v0.10, `apart: true` in `ROOMS_APPLE`). De bridge staat in de umbrella-repo (`matterbridge-zarlar`). **ACCESS: in orde** (7 zones en 3 Auto-schakelaars als aparte toestellen). Nieuwe zones of deurcontacten (v0.5) ook als aparte toestellen.

6. **Idee (FiDel 28/12): radar aan de voordeur vervangen door een LD2420.** De bestaande radar onder het afdak (achter een laagje triplex) reageert slecht op bezoekers; oorzaak nog niet gekend. Eerst na het plaatsen van ACCESS1 de triggers van zone `D` opvolgen. LD2420: gegevens in [ROOMS aansluitingen §5](https://github.com/FidelDworp/ESP32C6_ROOMS/blob/main/docs/aansluitingen.md). Aandachtspunten: voeding 3,3 V (de kabel levert 5 V → regelaartje ter plaatse), bedoeld voor binnen (droog inbouwen), afstand begrenzen tegen voorbijgangers en planten. De sketch reageert al op het hoog worden van het signaal, maar negeert een ingang die langer dan 5 min hoog blijft.

## 3. Lessen uit deze repo

- **Vast IP:** DNS = router + 8.8.8.8 en elke minuut nakijken, anders faalt HTTPS naar Google (HTTP −1 na 12 s; v0.3.6). Geldt voor elke sketch met vast IP (overkoepelende overdracht §1).
- **Zwevende ingang** zonder sensor = valse beweging (IO12 hoog → E bleef op volle kracht). Zone zonder PIR: "PIR: nee" (ingang negeren + interne pull-down). Met een AM312 géén interne pull-down (te zwak: 1,63 V), wel 470 kΩ–1 MΩ extern.
- **Eenheden in `/json`** gelijk houden met de andere controllers: `ae`/`af` in KB, zoals ROOM (ACCESS stuurde tot v0.3.7 bytes).
- **Shield v1.0:** Option 1 is een niet-verbonden "reserve"-pin → brugje naar 5 V voor een HC-SR501 of andere 5 V-sensor; RoomSense levert alleen 3,3 V. 5 V-sensoren uit Option, met uitgangen onder 3,3 V (standaard §1.1.2).
