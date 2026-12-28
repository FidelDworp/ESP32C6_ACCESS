# ACCESS-standaard (Zarlar buitenverlichting)

*v1.5 — 28 dec 2026 — Filip Delannoy (FiDel). Status: **vastgelegd** (zones, `/json`-keys, gedrag). Wijzigen alleen met akkoord van FiDel. Sketch: **v0.3.3** (zones, AUTO/MANUEEL, dimmen, landingspagina, luxsensor), op het testbord.*

**Functie:** de ACCESS-controllers gebruiken dezelfde processor en hetzelfde shield als de room-controllers, maar bedienen de **buitenverlichting rondom het huis**: PIR-sensoren detecteren beweging, en modules met een PWM-ingang dimmen de lichten. De standaardlampen zijn **2 LED's van 9,5 V / 300 mA in serie**, gevoed met 24 V door de modules.

Alle buitenverlichting van Zarlardinge draait op **dezelfde hardware en dezelfde sketch** `ESP32_C6_ACCESS`, op minstens drie controllers: ACCESS1 (.82), ACCESS2 (.83) en ACCESS3 (.84). Wat per controller verschilt (zones, namen, luxsensor), is een **instelling** in `/settings` (NVS), nooit een aparte sketch. Zelfde aanpak als de [ROOM-standaard](https://github.com/FidelDworp/ESP32C6_ROOMS/blob/main/docs/ROOM_STANDAARD.md).

---

## 1. Hardware

| Onderdeel | Standaard |
|---|---|
| Controller | ESP32-C6-DevKitM-1 (16 MB flash) op het **Zarlar shield** |
| Zones | **maximaal 4 per controller**, elk een PIR-ingang en een PWM-uitgang (§1.1) |
| Lampen | per zone een **LED-driver (module) van 300 mA** (constante stroom) met PWM-stuuringang, gevoed met 24 V. Standaard: **2 LED-lampen 9,5 V / 300 mA in serie** (±2,9 W per lamp) |
| Luxsensor | **TSL2561** op de I2C-bus (IO13 SDA / IO11 SCL, 3,3 V, adres 0x39), op **één** controller: waar hij het daglicht het best ziet (normaal ACCESS1). Per controller aan/uit in `/settings` |
| Voeding PIR's | Op het ESP32-shield (v1.0 en v2.0) is **RoomSense 8 vast 3,3 V**: er is **geen jumper** (die zat alleen op het PhotoniX-shield). **RoomSense levert alleen 3,3 V; de Option-aansluiting heeft zowel 3,3 V als 5 V.** AM312 werkt op 3,3 V. Een HC-SR501 of andere 5 V-sensor: voeden uit **Option 1 (+5 V)**, en **altijd nakijken dat zijn uitgangen onder 3,3 V blijven** (de ESP32-C6 verdraagt geen 5 V op een pin). De uitgang van een HC-SR501 is 3,3 V |

**Gouden regel: een ESP32-pin ziet nooit meer dan 3,3 V.** Elke signaalader meten vóór aansluiten.

### 1.1 Vaste plaatsen per zone ("zoneslots")

Elke controller heeft dezelfde 4 zoneslots op vaste pinnen. Een controller gebruikt alleen de slots die hij nodig heeft. Zo is de hardware van ACCESS1, 2 en 3 identiek.

**Beslist 12/11 (na de PIR-test, sketch v0.1.1):** PIR's alleen op pinnen **zonder** pull-up; de twee pinnen **met** pull-up op het shield (IO3, IO6) zijn voor de deurcontacten.

| Slot | PIR-ingang | PWM-uitgang | ACCESS1 (vandaag op R8: PIR / PWM) |
|---|---|---|---|
| 1 | IO5 (RoomSense 2) | IO19 (Option 5) | **D** Voordeur (MOV-W1 / PWM-W1) |
| 2 | IO12 (RoomSense 4) | IO18 (Option 4) | **W4** Veldkant (MOV-W2 / PWM-W2) |
| 3 | IO2 (Option 3) | IO10 (Option 2) | **S** Terras (MOV-S / PWM-S) |
| 4 | IO7 (RoomSense 5) | IO1 (RoomSense 6) | vrij |
| Deur 1 | IO3 (RoomSense 1), pull-up 4,7 kΩ | — | `SD` schuifdeur |
| Deur 2 | IO6 (RoomSense 3), pull-up | — | `VD` voordeur |

### 1.1.1 Zones en lampgroepen (beslist 8/11)

De lampgroepen zijn die van de plattegrond op FiDels tekening *ACCESS-WASPL bedrading* (telkens een paar lampen op één module). Een **zone** = één PWM-uitgang + de PIR('s) ervoor; ze kan meerdere lampgroepen sturen. **De zonecode is overal de enige naam** van die zone: `/settings`, `/json`, bediening, Dashboard, RPi.

| Controller | Zone | Lampgroepen | Muur | Toestand 8/11 |
|---|---|---|---|---|
| ACCESS1 (.82) | `S` | S1 + S2 | S (tuinzijde) | werkt (R8) |
| ACCESS1 | `W4` | W4 | W (veldzijde) | werkt (R8) |
| ACCESS1 | `D` (voordeur) | W2 + DN, DS + W3 | W | werkt (R8) |
| ACCESS2 (.83) | `W1` | W1 | W | nog niet in gebruik |
| ACCESS2 | `N1` | N1 | N | nog niet in gebruik |
| ACCESS3 (.84) | `N2` | N2 | N | nog niet in gebruik · **18/11 gemeten: LED-paar N2 geeft niets** (spots onder de NO-dakrand van de puntgevel, lange ladder; nakijken/vervangen met Maarten) |
| ACCESS3 | `E` | E1 + E2 (elk een eigen driver van 300 mA, samen op PWM E) | E | nog niet in gebruik · **18/11 gemeten: E1 defect** (meestal ±20 mA, af en toe een flits van 300 mA; spots op de oostelijke dakrand boven de schuine trap, met Maarten) · E2 werkt |

ACCESS2 en ACCESS3 staan in de gastenkamer; W1 en N1 zitten in de hoek waar ACCESS2 komt. Windrichtingen in het Engels, zoals op de tekening: **W, S, N, E**.

- PIR-ingangen: rechtstreeks (een AM312 op 3,3 V heeft geen serieweerstand nodig; 1 kΩ mag). **De sketch zet geen interne pull-up of pull-down** (v0.2.1). Zone **zonder PIR** (instelling "PIR: nee", v0.3.9): de sketch negeert de ingang en zet de interne pull-down, zodat een open ingang geen valse beweging geeft.
- **HC-SR501:** voeding 5 V uit **Option 1**, uitgang 3,3 V; **1 kΩ in serie** op de signaalader. Komt er ooit een PIR op **IO3**: niet groter dan 1 kΩ, want IO3 heeft op het shield een 4,7 kΩ pull-up voor de T-BUS (overgenomen uit het geschrapte §5 van `ESP32C6_ROOMS/docs/aansluitingen.md`, 25/11).
- **Per PIR-lijn een pull-down van 470 kΩ – 1 MΩ** naar GND op het Optionix-plaatje (aanbevolen, 12/11): houdt een losse of gebroken kabel op 0 V. De AM312 heeft een zwakke uitgang (gedraagt zich als ±tientallen kΩ): met de interne pull-down van ±45 kΩ haalde hij maar 1,63 V (v0.2, test 12/11), te weinig voor "hoog" (±2,5 V). Met 470 kΩ – 1 MΩ blijft hij ±3 V. Een HC-SR501 werkt met elke waarde.
- Een gebruikte zone zonder aangesloten PIR (bv. op het testbord): in `/settings` op **uit** zetten, dan wordt de ingang niet gelezen.
- **Waarom (test 12/11):** een AM312 op IO3 werkte niet: zijn uitgang kan de 4,7 kΩ pull-up van de DS18B20-bus niet laag trekken (rust 2,71 V, beweging 3,24 V) → altijd "beweging". Op IO5 (geen pull-up): 3,0 V beweging, 0 V rust. ✅
- **Gemeten signaalniveaus (ACCESS3, 4/12, sensoren gevoed met 5 V uit Option 1).** De ESP32-C6 ziet "hoog" vanaf ±2,5 V (0,75 × 3,3 V) en "laag" onder ±0,8 V (0,25 × 3,3 V).

  | Zone | Sensor | Rechtstreeks: aan / uit | Via PIReX: aan / uit | Aansluiting |
  |---|---|---|---|---|
  | E1 | radar (zoals aan de voordeur) | 3,30 V / 0,01 V | 3,03 V / 0,53 V¹ | PIReX slot 1 → Sense 4 (IO12) |
  | E2 | AM312 | 3,00 V / 0,01 V | 2,76 V / 0,53 V¹ | PIReX slot 2 → Sense 4 (IO12) |
  | N2 | HC-SR501 | 3,28 V / – · **aangesloten: 3,27 V / 0,01 V** | (3,08 V, niet gebruikt) | signaal **rechtstreeks** naar Sense 2 (IO5); Vcc en GND via PIReX slot 4 |

  ¹ Uitgang van de PIReX met E1 en E2 samen. De PIReX verliest ±0,25–0,3 V (diodes). Geen enkel type komt boven 3,3 V: **geen deler nodig**, 1 kΩ in serie volstaat. De AM312 via de PIReX (2,76 V) heeft de kleinste marge. "Uit" via de PIReX is 0,53 V: nog laag, maar een pull-down van 470 kΩ – 1 MΩ trekt de lijn naar 0 V.
- Deurcontacten: reed tussen de pin en GND; de pull-up van het shield volstaat (de sketch zet ook de interne pull-up aan).
- IO1 heeft op het shield een 10 kΩ pull-up naar 3V3: bij "0 V = aan" blijft dat licht uit tijdens het opstarten.
- Vrij: IO4 (Option 6, eventueel statuspixel). **Niet** gebruikt voor iets anders zonder dit document aan te passen.

### 1.1.2 Aansluiten op de Optionix-plaatjes (11/11)

Elke connector krijgt een **Optionix-plaatje** met 8 soldeercontacten. Zelfde verdeling op elke ACCESS (volgt de zoneslots):

| Pin | **RoomSense** | **Option** |
|---|---|---|
| 1 | IO3 · **deur 1** (reed) | +5 V |
| 2 | IO5 · **PIR slot 1** | IO10 · **PWM slot 3** |
| 3 | IO6 · **deur 2** (reed) | IO2 · **PIR slot 3** |
| 4 | IO12 · **PIR slot 2** | IO18 · **PWM slot 2** |
| 5 | IO7 · **PIR slot 4** | IO19 · **PWM slot 1** |
| 6 | IO1 · **PWM slot 4** | IO4 · vrij (statuspixel) |
| 7 | GND | GND |
| 8 | sensorvoeding: **3,3 V** (vast op het ESP32-shield) | 3V3 |

**Per controller** (labels voor de plaatjes, plaats van de controller, 12/11; "gemeten" = zonder iets aangesloten):

| Pin | **ACCESS1** (BURO, aan de Ligne Roset) RS | Opt | **ACCESS2** (Gastenkamer, hoek boven de spiegel) RS | Opt | **ACCESS3** (Gastenkamer, boven de ingang) RS | Opt | Gemeten RS / Opt |
|---|---|---|---|---|---|---|---|
| 1 | IO3 · reed **SD** | +5 V | IO3 · vrij (reed) | +5 V | IO3 · reed **AD** | +5 V | 3,3 / 5 V ⚠️ |
| 2 | IO5 · PIR **D** | IO10 · PWM **S** | IO5 · PIR **W1** | IO10 · vrij | IO5 · PIR **N2** | IO10 · vrij | 0 / 3,3 |
| 3 | IO6 · reed **VD** | IO2 · PIR **S** | IO6 · vrij (reed) | IO2 · vrij | IO6 · reed **BD** | IO2 · vrij | 3,3 / 0 |
| 4 | IO12 · PIR **W4** | IO18 · PWM **W4** | IO12 · PIR **N1** | IO18 · PWM **N1** | IO12 · PIR **E** | IO18 · PWM **E** | 0 / 3,3 |
| 5 | IO7 · vrij (PIR slot 4) | IO19 · PWM **D** | IO7 · vrij (PIR slot 4) | IO19 · PWM **W1** | IO7 · vrij (PIR slot 4) | IO19 · PWM **N2** | 0 / 3,3 |
| 6 | IO1 · vrij | IO4 · vrij | IO1 · vrij | IO4 · vrij | IO1 · vrij | IO4 · vrij | 3,3 / 0 |
| 7 | GND | GND | GND | GND | GND | GND | — |
| 8 | sensorvoeding 3,3 V | 3V3 | sensorvoeding 3,3 V | 3V3 | sensorvoeding 3,3 V | 3V3 | 3,3 / 3,3 |

Zonecodes in `/settings`: ACCESS1 slot 1 `D`, 2 `W4`, 3 `S` · ACCESS2 slot 1 `W1`, 2 `N1` · ACCESS3 slot 1 `N2`, 2 `E` (beslist 11/11). De oude R8-klemmen MOV-E, PWM-E, MOV-N1 en PWM-N1 worden op ACCESS1 **niet** aangesloten.

- Gemeten 3,3 V op IO3 = pull-up 4,7 kΩ (T-BUS) op het shield; op IO6 = pull-up van de DHT-lijn (beide ideaal voor de reed-contacten); op IO1 = PWM uit + pull-up 10 kΩ; op de andere PWM-pinnen = uitgang uit (actief laag).
- ✅ **Option 1 = +5 V: opgelost (12/11).** Op **shield v1.0** heet die pin "reserve" en is hij niet verbonden: daar moet een **brugje naar 5 V** gesoldeerd worden (zo gedaan op het testbord). Vanaf **shield v2.0** is hij vast met 5 V verbonden. **Onthouden:** elke controller die nog op een shield v1.0 gebouwd wordt en een HC-SR501 of een andere 5 V-sensor krijgt, heeft dat brugje nodig.

**Testbord:** de LED-driver op **slot 1**: stuuringang op **Option 5 (IO19)**, massa op **Option 7 (GND)**; een PIR op **RoomSense 1 (IO3)**, voeding RoomSense 8, massa RoomSense 7, 1 kΩ in serie op de signaalader.
- **Gemeenschappelijke massa:** de min van de 24 V-voeding moet aan de GND van de ESP32, tenzij de stuuringang van de driver galvanisch gescheiden is (nakijken op de driver).

### 1.2 Stuuringang van de LED-drivers: 3,3 V

- De Photon R8-ACCESS stuurt dezelfde drivers vandaag met **3,3 V**, en dat werkt. **Beslist:** eerst zonder buffer.
- **Getest 12/11 (testbord, v0.1, 1 kHz):** driver 300 mA met twee LED's op 24 V, rechtstreeks op IO19 zonder buffer: **0 V = 100 % aan, 3,3 V = uit**, dimmen werkt. **Geen buffer nodig.**
- Alleen als het ooit toch nodig blijkt: **74AHCT1G125 per uitgang, of één 74HCT125 voor 4 uitgangen**, met **10 kΩ pull-up naar 3V3 op de ingang**, zodat de lichten uit blijven tijdens het opstarten.
- Polariteit: vandaag **0 V = licht aan** (uitgangen actief laag). Per zone omkeerbaar in `/settings`.

## 2. Gedrag

### 2.1 Per zone

| Modus | Wat |
|---|---|
| **AUTO** (standaard) | **Beslist: nacht én beweging** (zoals de ROOM-sketch: donker én beweging). Licht aan op de ingestelde helderheid, uit na de brandtijd sinds de laatste beweging. Overdag gebeurt er niets |
| **MANUEEL** (override) | **Per zone** (FiDel 16/12, sketch v0.3.10; was één modus per controller sinds 8/11): een zone manueel **aan** (dag of nacht, met helderheid) of manueel **uit**; die zone blijft zo tot haar override-tijd voorbij is (standaard **30 min**, instelbaar), de andere zones blijven op AUTO. Terug naar AUTO: na de override-tijd of met `/set_zone?auto=1` (alle zones). |

**Dimmen (beslist 12/11, sketch v0.2.3):** elke wijziging van helderheid loopt zacht over één **dimtijd** per controller (0–10 s, standaard 2 s, zoals ROOM), met een sinuscurve. De helderheid in % volgt een **gammacurve 2,2** (wat het oog ziet). `l<zone>` in `/json` is de doelhelderheid.

Per zone in `/settings`: zonecode · muur (W, S, N, E) · aan/uit · helderheid (%) · brandtijd (standaard 30 s, zoals R8) · polariteit. Per controller: override-tijd. Geen meeschakelen tussen zones (de koppeling W1 → W2 van R8 vervalt).

### 2.2 Dag of nacht

1. **Eigen luxsensor** (als die op deze controller zit; sketch v0.3): **lichtdrempel** (standaard **150 lux**) met **hysterese ±** (standaard 30 lux) én **vertraging**: nacht als de lux **1 min** ≤ drempel − hysterese blijft, dag als ze **5 min** ≥ drempel + hysterese blijft. Zolang een eigen zone brandt, nooit naar dag (eigen lamp op de sensor). Alles instelbaar (beslist 12/11; vervangt 5/10 lux van S-OUTSIDE). De hysterese vangt de trage schemering op, de vertraging korte pieken (autolampen).
2. **Dag/nacht van een andere ACCESS** (sketch v0.3.8): elke minuut `/json` van de controller in "Dag/nacht van" (IP, standaard .82). Alleen als die zelf een werkende sensor heeft (`lb` = 0) wordt zijn `nt` overgenomen (zijn hysterese en vertraging zitten er al in). Geldig 3 min.
3. **Berekende zonsopgang en zonsondergang** (v0.3.8) voor Zarlardinge (50,78° N, 3,84° O, NOAA), nacht = ondergang + marge tot opgang − marge (marge instelbaar, standaard 0 min). De klok komt uit de Date-header van `http://www.google.com/generate_204` (bij de start, dan elke 6 u; geldig 48 u). **Geen SNTP**: dat gaf in Vakantiehuizen crashes samen met HTTP op core 3.3.12.
4. **Geen bron: altijd nacht** (sinds v0.3.11 vast; de instelling "Zonder bron" is vervallen), zodat de PIR's blijven werken.

De bron heet op de pagina's: "luxsensor", "ACCESS <ip>", "zonklok" (berekende zonsopgang/-ondergang, met de tijden) of "vast: nacht".

De controller neemt altijd de eerste bron die werkt. Zo blijft elke controller zelfstandig werken.

De bron die in gebruik is, staat in de UI en in `/json`.

**Tot v0.3** (sketch v0.2): geen luxbron. In `/settings` staat dag/nacht vast: standaard **altijd nacht**, zodat de PIR's al getest kunnen worden (`nt` = 1, `lb` = −1).

**Let op:** de TSL2561 verzadigt boven ±40.000 lux (felle zon). Voor dag/nacht maakt dat niet uit; voor andere toepassingen wel.

## 3. Software

- **Eén sketch** `ESP32_C6_ACCESS`, zelfde basis als de andere ESP32-sketches: vast IP, mDNS (`access1.local` …), `/settings`, `/update` (OTA), Diagnose (herstartreden, geheugen, WiFi), geen Matter.
- **Landingspagina "/"** (`landing.h`, sinds v0.2.4): één pagina voor alle ACCESS-controllers met een vereenvoudigd grondplan (alle 7 zones en 4 deuren op een vaste plaats per code); elke controller kleurt en bedient alleen zijn eigen zones en deuren. Omschrijvingen: D voordeur · W4 veldkant · S terras · W1 parking · N1 puntgevel rechts · N2 puntgevel links · E binnenplaats. Technische pagina: `/advanced`.
- **RPi-portal** (`server.js` v2.16): kaart Buiten en `access.html` (alle zones op één grondplan), op basis van `/json` en `/set_zone`; `POST /api/set/accessN {auto:1}` → `/set_zone?auto=1`. Apple Home: 7 lampen + "Auto ACCESS1–3" (plugin v0.9.1).
- **Apple Home** via de RPi-bridge (`server.js`), zoals nu voor R8-ACCESS.
- **Dashboard:** rij 3 (de 4 muren) leest later `/json` van ACCESS1–3 in plaats van de Photon, met de muurletters **W·S·N·E** (nu W·Z·N·O). Eigen Dashboard-versie, eigen GO.
- **De lux in `/json`**, zodat ook het Dashboard, de ECO en anderen hem kunnen lezen. Daarmee is een aparte OUTSIDE-controller (.72) waarschijnlijk overbodig.
- **`/json` is een contract.** Keys en bedieningsadressen worden vastgelegd vóór v0.2 en daarna niet meer gewijzigd zonder akkoord. Een controller stuurt alleen de keys van zijn eigen zones.

### 3.1 `/json`-keys en bediening (beslist 8/11)

Per zone: **`m` + zonecode** en **`l` + zonecode**, in kleine letters.

| Key | Betekenis |
|---|---|
| `a` | uptime (s) |
| `m<zone>` | **beweging: aantal PIR-triggers in de laatste 10 min** (glijdend venster, standaard 600 s, instelbaar 10–600 s; beslist 4/12, was per minuut sinds 12/11); 0 = rust. Zelfde venster als het log (om de 10 min): `ms`, `mw4`, `md` (ACCESS1) · `mw1`, `mn1` (ACCESS2) · `mn2`, `me` (ACCESS3) |
| `l<zone>` | licht nu, helderheid 0–100 %: `ls`, `lw4`, `ld` · `lw1`, `ln1` · `ln2`, `le` |
| `au` | 1 = alle zones op AUTO, 0 = minstens één zone manueel (sinds v0.3.10) |
| `lux` | lux (−1 = geen bron) |
| `nt` | nacht (1/0) |
| `lb` | bron dag/nacht: 0 = eigen sensor, 1 = andere ACCESS, 2 = berekend (zon), −1 = vast (instelling) (1 en 2 sinds v0.3.8) |
| `ac`, `ad`, `ae`, `af` | RSSI (dBm), heap %, grootste blok (KB), laagste heap (KB), zoals ROOM (KB sinds sketch v0.3.7; daarvoor per vergissing bytes) |

Voorbeeld ACCESS1: `{"a":3600,"ms":0,"ls":0,"mw4":0,"lw4":0,"md":3,"ld":80,"au":1,"lux":2,"nt":1,"lb":0,…}`

Bediening: `/set_zone?z=<zone>&v=1` (manueel aan), `v=0` (manueel uit: blijft uit tot de override-tijd; tot v0.3.9 was dit "uit + terug naar AUTO"), optioneel `&b=0..100` (helderheid). Bv. `/set_zone?z=D&v=1&b=60`. **Terug naar AUTO:** `/set_zone?auto=1` (v0.3.10). Een PIR-ingang die > 5 min onafgebroken hoog blijft, wordt genegeerd tot hij weer laag wordt (v0.3.10).

Alleen om te testen, **geen contract**: `/set_test?z=1..4&b=0..100` zet een zoneslot tijdelijk op een helderheid (niet bewaard; sinds v0.1).

**Overgang van R8:** de Photon gebruikt `mw1`/`lw1` voor de voordeur en `mw2`/`lw2` voor de veldkant. Die keys worden **niet** behouden (`lw1` betekent straks lampgroep W1 op ACCESS2). Het Dashboard en `server.js` gaan om op het moment dat ACCESS1 de Photon vervangt (v0.4).

## 4. Niet in de standaard

### 4.1 Deurcontacten (gepland, 11/11) en sloten

**Sloten:** de drie elektrische sloten staan al op **aparte controllers met een geheim**. Dat blijft zo: **geen sloten in ACCESS** (beslist 11/11).

Die aparte controllers zijn kant-en-klare **Athom-modules met 2 relais en een ingebouwde ESP32** (Chinees merk). Gedrag (Filip, 24/12/2026), voor **alle drie de deuren**:

- **Werkt de module niet of is de stroom weg:** naar buiten kan altijd; binnenkomen met de gewone sleutel.
- **Winkelsloten:** palletje in de **winkelstand** = de deur gaat niet op slot. In de andere stand blijft de grendel dicht.

- **Relais (27/12/2026):** module voordeur: relais 1 = voordeur, relais 2 vrij. Module achterdeur: relais 1 = achterdeur, relais 2 = bovendeur (B&B).

**Stand deurcontacten (28/12/2026):** nog geen enkel contact geplaatst; enkel de datakabels liggen er. Magneetjes en reed-schakelaars zijn in voorraad. Lage prioriteit.

**Geen I2C-expander op ACCESS1 (beslist 28/12/2026).** De 16-kanaals expander op R8-ACCESS was bedoeld om sloten, deurcontacten, bel en poort vanaf één plaats te bedienen. De sketch van R8 heeft hem nooit gebruikt. De taken zijn nu verdeeld over de Athom-modules en ACCESS1–3. Expander (IO-eXboX by iTroniX, adres 0x20) en lintkabels zijn weggenomen op 28/12/2026; de losse uiteinden van de lintkabel waren nergens aangesloten.

**De kabel "ACCESS"** (8 paren, kast wasplaats/ACCESS) blijft liggen als reserve en wordt niet afgeknipt. Op ACCESS1 zijn er later drie draden van nodig: SD-Sense → RoomSense 1 (IO3), VD-Sense → RoomSense 3 (IO6), GND → RoomSense 7. Vóór het aansluiten elke draad meten tegenover GND (moet 0 V zijn).

**Deurcontacten:** een **reed-relais per deur**, 4 deuren:

| Controller | Deur | Code (voorstel) | Pin (voorstel) |
|---|---|---|---|
| ACCESS1 (BURO, aan de Ligne Roset) | Schuifdeur | `SD` | RoomSense 1 · IO3 |
| ACCESS1 | Voordeur | `VD` | RoomSense 3 · IO6 |
| ACCESS3 (Gastenkamer, boven de ingang) | Achterdeur | `AD` | RoomSense 1 · IO3 |
| ACCESS3 | Bovendeur | `BD` | RoomSense 3 · IO6 |

Voorstel, nog te bevestigen:
- **Aansluiting:** reed-contact tussen de pin en **GND**. IO3 en IO6 hebben op het shield al een pull-up (gemeten 3,3 V): **geen extra weerstand nodig** (12/11). Eventueel 100 nF naar GND als filter.
- **Zo staan de pinnen overal gelijk.** ACCESS2 gebruikt ze (nog) niet.
- **Sinds sketch v0.1.1:** deurcode en betekenis van het contact in `/settings`, toestand op de statuspagina (nog niet in `/json`).
- **Software:** per ingang in `/settings` een deurcode (leeg = niet gebruikt) en "contact gesloten = deur dicht" of omgekeerd. Ontdenderen (±50 ms). Telling en tijdstip van de laatste opening, zichtbaar op `/` en in Diagnose.
- **`/json`:** per deur `c<code>` in kleine letters, 1 = **open**, 0 = dicht: `csd`, `cvd` (ACCESS1) · `cad`, `cbd` (ACCESS3). Achteraan toegevoegd, zoals afgesproken voor nieuwe keys.
- **Wanneer:** als v0.5, na het plaatsen van ACCESS1 (v0.4), of eerder als FiDel dat wil.

### 4.2 Wat er niet in komt

- Geen andere sensoren (temperatuur, CO2…), geen pixels, geen relais, **geen sloten**. Deurcontacten: zie §4.1.
- Spelregels zoals bij de rooms: iets nieuws alleen als het in de standaard past; eerst dit document aanpassen, dan hardware en code; experimenten in `ESP32C6_Experiments`.

## 5. Stappenplan

Telkens één versie, na GO, met versiekop, changelog en een 48 u-test.

| Versie | Wat |
|---|---|
| v0.1 | **Basis:** WiFi, OTA, mDNS, `/settings`, `/json`, Diagnose (hergebruikt uit ROOM). Op het testbord (§6.2) |
| v0.2 | **Zones:** PIR, brandtijd, helderheid (PWM), AUTO/MANUEEL met override-tijd, `/set_zone`. Nog zonder dag/nacht |
| v0.3 | **Dag/nacht:** TSL2561, lux delen tussen de controllers, berekende terugval |
| v0.4 | **Plaatsen als ACCESS1.** R8-ACCESS uit; `server.js` en Dashboard (rij 3) naar ACCESS1. Daarna ACCESS2 en ACCESS3 in de gastenkamer |
| v0.5 | **Deurcontacten** (voorstel §4.1): ACCESS1 schuifdeur + voordeur, ACCESS3 achterdeur + bovendeur |

## 6. Beslissingen (FiDel)

1. **Zones en controllers** (8/11, vervangt de N1-beslissing van 7/11): zie §1.1.1. ACCESS1 = S, W4, D · ACCESS2 = W1, N1 · ACCESS3 = N2, E.
2. **Testbord** voor v0.1–v0.3: een losse ESP32-C6 op een shield, met **één LED-driver en twee lampen 9,5 V / 300 mA in serie op 24 V**, aangesloten op slot 1 (§1.1.2). In de maak (11/11).
3. **PWM-frequentie** van de drivers: **start op 1 kHz**, daarna testen op geflikker en lawaai; bijstellen indien nodig.

4. **`/json`-keys** (8/11): zonecode als naam, licht in %, één modus per controller (§3.1).
5. **Manuele override** max. 30 min (instelbaar); brandtijd instelbaar (8/11).

## 6.1 Afwijkingen in R8-ACCESS (Photon), opgelost door de nieuwe sketch

- Beweging aan de voordeur schakelde ook de veldkant (W1 → W2, "tijdelijk"): vervalt.
- Geen dag/nacht: de lampen gingen ook overdag aan.
- Geen dimmen: alles aan/uit, ook op PWM-pinnen.
- Na een manueel commando bleven lampen die door een PIR brandden, aan tot iemand terug naar AUTO schakelde.
- Brandtijd 30 s vast in de code.
- `lw2` bleef 0 bij beweging aan de voordeur, terwijl de code W2 mee aanzette: op het testbord de uitgangen apart controleren.

**Nog na te kijken op de tekening:** de nieuwe PIR's MOV-W1, MOV-W3 en MOV-DN gaan via het PIReX-printje samen naar één ingang. Met de nieuwe zones horen W3 en DN bij `D` (ACCESS1) en W1 bij ACCESS2.

## 6.3 Beweging per 10 minuten (beslist 4/12; per minuut sinds 12/11)

`m<zone>` telt de PIR-triggers in de laatste **10 min** (glijdend venster, 600 s). Een log om de 10 min telt zo precies wat er sinds de vorige regel gebeurde, zonder gaten of dubbeltellingen. FiDel wil hetzelfde principe voor ROOM (`w`/`x`; daar standaard nog 60 s): af te spreken in het Rooms-gesprek. Sketch v0.3.3.

- **Landingspagina van de controller:** rood punt = PIR **nu** hoog (live, uit `/status_json`); het aantal staat ernaast als "N/10 min".
- **Portal en Dashboard:** geen live PIR-status in `/json` (bewust, FiDel 4/12): ze tonen wat er in de periode gebeurde, als rood bolletje met het aantal en "N/10 min".

## 6.2 Pinverdeling na de PIR-test (beslist 12/11)

PIR slot 1 → IO5, slot 2 → IO12, slot 3 → IO2, slot 4 → IO7; deurcontacten op IO3 en IO6 (pull-up op het shield); PWM ongewijzigd. Zie §1.1 en §1.1.2. Sketch v0.1.1.

## 7. Historiek

| Versie | Datum | Wat |
|---|---|---|
| v1.5 | 28 dec 2026 | §4.1: geen I2C-expander op ACCESS1; stand van de deurcontacten en de ACCESS-kabel; relais van de Athom-modules |
| v1.4 | 17 dec 2026 | Geen bron = altijd nacht (instelling vervallen), bron "zonklok" bij naam; configbestand `/config.json` + `/config_restore`; sketch v0.3.11 |
| v1.3 | 16 dec 2026 | MANUEEL per zone, `v=0` = manueel uit, `/set_zone?auto=1`, `au` = alle zones AUTO; PIR die blijft hangen wordt genegeerd; sketch v0.3.10, server.js v2.16 |
| v1.2 | 9 dec 2026 | Zone zonder PIR ("PIR: nee", interne pull-down); sketch v0.3.9 |
| v1.1 | 6 dec 2026 | §2.2: dag/nacht-bronnen in volgorde sensor → andere ACCESS → zon (klok via Date-header, geen SNTP) → vast; `lb` 1 en 2; `ae`/`af` in KB; sketch v0.3.8 |
| v1.0 | 4 dec 2026 | `m<zone>` = triggers per 10 min (venster 600 s), rood punt op de landingspagina = PIR nu hoog; portal toont het aantal (§3.1, §6.3); sketch v0.3.3 |
| v0.9 | 4 dec 2026 | Gemeten signaalniveaus van radar, AM312 en HC-SR501 op ACCESS3, rechtstreeks en via de PIReX (§1.1.1) |
| v0.8 | 25 nov 2026 | §1.2: link naar het geschrapte bufferschema in ESP32C6_ROOMS weg, alleen de regel voor een buffer als het ooit nodig blijkt; HC-SR501-regels (1 kΩ in serie, IO3 max 1 kΩ) overgenomen; brugje Option 1 op shield v1.0 onthouden; geen jumper op RoomSense 8 (vast 3,3 V), 5 V-sensoren uit Option met uitgangen onder 3,3 V |
| v0.7 | 12 nov 2026 | Dag/nacht: drempel 150 lux ± 30 lux, vertraging 1 min (nacht) / 5 min (dag), nooit naar dag zolang een eigen zone brandt; sketch v0.3 (TSL2561) |
| v0.6 | 12 nov 2026 | `m<zone>` = triggers per minuut (zoals ROOM); PIR-lijnen zonder interne pull-down, 470 kΩ–1 MΩ extern; sketch v0.2.2 |
| v0.5 | 12 nov 2026 | Test 12/11: PWM op 3,3 V zonder buffer werkt; AM312 op IO3 niet (pull-up) → nieuwe pinverdeling (PIR IO5, IO12, IO2, IO7; deuren IO3, IO6); plaatsen van ACCESS1–3; sketch v0.1.1 |
| v0.4 | 11 nov 2026 | Functiebeschrijving, standaardlampen 9,5 V / 300 mA. Sloten blijven op aparte controllers; 4 deurcontacten gepland (ACCESS1: schuifdeur, voordeur; ACCESS3: achterdeur, bovendeur), voorstel pinnen en keys (§4.1). Aansluitingen op de Optionix-plaatjes per controller (zonecodes per slot voor ACCESS1–3), RoomSense 8 vast 3,3 V, testbord (§1.1.2), `lb` −1 en testadres `/set_test`; sketch v0.1 |
| v0.3 | 8 nov 2026 | Zones per controller en zonecodes (S, W4, D · W1, N1 · N2, E), `/json`-keys vastgelegd, één modus per controller met override-tijd, afwijkingen R8 |
| v0.2 | 7 nov 2026 | Open vragen beantwoord: N1 blijft bij ACCESS1, testbord met één driver + LED, PWM start op 1 kHz |
| v0.1 | 7 nov 2026 | Eerste voorstel: zoneslots, LED-drivers 300 mA op 3,3 V, TSL2561 op één controller met delen en berekende terugval, AUTO alleen 's nachts, MANUEEL-override, stappenplan |
