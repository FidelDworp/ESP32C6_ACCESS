# Overdracht — ACCESS (buitenverlichting, ESP32C6_ACCESS)

*Stand 23 november 2026 — Filip Delannoy (FiDel), Zarlardinge (BE)*

Dit document start een nieuw gesprek met Claude over de buitenverlichting: de Photon R8-ACCESS van vandaag en de ESP32-controllers ACCESS1–3 die nog ontworpen moeten worden. Alle details: [`README.md`](../README.md).

**Werkwijze en afspraken:** zie de [overkoepelende overdracht](https://github.com/FidelDworp/Zarlardinge-Home-Automation/blob/main/docs/ZARLAR_OVERDRACHT.md). Kort: Nederlands · nooit een sketch of script zonder GO · eerst een plan, één stap per versie (versiekop + changelog) en daarna een 48 u-test · alles via OTA · `/json`-keys en bedieningsadressen niet wijzigen zonder akkoord · README en deze overdracht mee bijwerken · na GO compileert Claude en zet de `.bin` in `bin/`.

---

## 1. Wat en waar

| Controller | IP | Muren | Stand |
|---|---|---|---|
| ACCESS1 | 192.168.0.82 | Zuid + West | nog te ontwerpen; neemt R8-ACCESS over |
| ACCESS2 | 192.168.0.83 | Noord (B&B) | nog te ontwerpen |
| ACCESS3 | 192.168.0.84 | Oost (B&B) | nog te ontwerpen |

- **Eén sketch** `ESP32_C6_ACCESS` voor de drie; verschillen worden instellingen.
- **Vandaag:** Photon **R8-ACCESS** (westmuur slaapkamer): W1 Voordeur, W2 Veldkant, S Terras, met PIR (30 s) en manuele bediening; uitgangen actief laag. Laatste sketch: `old/R8-ACCESS.ino` (origineel in `PHOTON_ROOMS`).
- **Dashboard rij 3** (W·Z·N·O) leest `JSON_status` van R8-ACCESS via de Cloudflare Worker (`mw1`, `mw2`, `ms`, `lw1`, `lw2`, `ls`, `au`).
- **Apple Home:** Voordeur, Veldkant en Terras via de RPi-bridge (`server.js` v2.12).

## 2. Ontwerp: de ACCESS-standaard

Zie [`ACCESS_STANDAARD.md`](ACCESS_STANDAARD.md) (v0.3, vastgelegd 8/11). **Beslist door FiDel (7–8/11):**
- Uitgangen: **PWM naar LED-drivers van 300 mA** (standaard 2 LED-lampen 9,5 V / 300 mA in serie op 24 V); de drivers werken op de Photon met 3,3 V → eerst zonder buffer, buffer naar 5 V alleen als nodig.
- **Luxsensor (TSL2561)** normaal op ACCESS1, mogelijk op ACCESS2 of 3: waar hij het daglicht het best permanent ziet.
- **AUTO alleen 's nachts**, tenzij manueel aangezet (**override zoals in de ROOM-sketch**).

- **Zones (8/11):** ACCESS1 = `S` (S1+S2), `W4`, `D` voordeur (W2+DN, DS+W3) · ACCESS2 = `W1`, `N1` · ACCESS3 = `N2`, `E` (E1+E2). Zonecode = enige naam overal.
- **`/json`:** `m<zone>` / `l<zone>` (licht 0–100 %), één modus `au` per controller, manuele override max. 30 min (instelbaar). De R8-keys `mw1`/`lw1`/`mw2`/`lw2` vervallen bij de overstap (v0.4: Dashboard + `server.js` mee om).
- Testbord = losse ESP32-C6 op shield met één driver + LED op een houten bordje (FiDel maakt het week van 9/11); **PWM start op 1 kHz**.

Afwijkingen van de Photon-sketch: zie §6.1 van de standaard.

**Deurcontacten (gepland v0.5, 11/11):** reed-relais op IO6/IO7: ACCESS1 schuifdeur (`SD`) en voordeur (`VD`), ACCESS3 achterdeur (`AD`) en bovendeur (`BD`); keys `c<code>` (voorstel, standaard §4.1). **Sloten** blijven op hun eigen controllers met een geheim (beslist).

## 3. Open punten (vóór het ontwerp van ACCESS1)

1. Terraslicht (S) gaat niet aan, ook niet via Apple Home: andere oorzaak, te onderzoeken.
2. Koppeling W1 → W2 nagaan (`lw2` bleef 0 bij beweging aan de voordeur).
3. PIR W2 volgens de code defect.
4. **Sketch v0.1.1 op het testbord** (12/11): `bin/ESP32_C6_ACCESS_v0.1.1.ino.bin`.
   - **Test 12/11 (v0.1):** PWM op 3,3 V zonder buffer werkt (0 V = 100 % aan, 3,3 V = uit, 1 kHz). Een AM312 op IO3 werkte niet (pull-up van de DS18B20-bus) → **nieuwe pinverdeling** (standaard §1.1, §6.2): PIR's op IO5, IO12, IO2, IO7; deurcontacten op IO3 en IO6.
   - v0.1.1: nieuwe pinnen, deurcontacten tonen (codes in `/settings`), statuspagina ververst om de 2 s, testschuifjes op de statuspagina.
   - Getest 12/11: PIR D op IO5 en de reed-ingangen werken. Niet-aangesloten PIR-ingangen zweefden (duizenden valse bewegingen) → opgelost in v0.2 (pull-down).
5. **Sketch v0.2.2** (12/11): `bin/ESP32_C6_ACCESS_v0.2.2.ino.bin`. Nieuw t.o.v. v0.2.1: `m<zone>` = triggers per minuut (zoals ROOM, beslist 12/11). Daarvoor v0.2.1: v0.2 had een interne pull-down op de PIR's: de AM312 haalde dan maar 1,63 V → in v0.2.1 weer zonder; hardware 470 kΩ–1 MΩ pull-down per PIR-lijn (standaard §1.1). Pagina's tonen de plaats op de plaatjes ("Sense 2 · IO5", "Option 5 · IO19"). AUTO = beweging → licht op helderheid, uit na brandtijd; dag/nacht tot v0.3 vast (standaard altijd nacht). MANUEEL via `/set_zone?z=<zone>&v=1[&b=..]` of de knoppen op de statuspagina; `v=0` of na de override-tijd (30 min) → hele controller terug naar AUTO (beslist 12/11). Te testen: beweging voor PIR D → lamp aan, uit 30 s na de laatste beweging; Aan/Uit-knoppen; daarna 48 u-test en plan + GO voor v0.3 (lux, dag/nacht).
5. PIReX-combinatie MOV-W1 + MOV-W3 + MOV-DN nakijken (W1 gaat naar ACCESS2).

6. **Gepland (voorstel 12/11, nog geen GO):**
   - **v0.2.3 dimmen: klaar** (`bin/ESP32_C6_ACCESS_v0.2.3.ino.bin`): één dimtijd (0–10 s, standaard 2 s, zoals ROOM), sinuscurve, gammacurve 2,2, PWM 14 bit bij 1 kHz (beslist 12/11).
   - **v0.2.4 landingspagina: klaar** (`bin/ESP32_C6_ACCESS_v0.2.4.ino.bin`; `landing.h`, zoals ROOM; statuspagina → `/advanced`): modusknop, dag/nacht, vereenvoudigd grondplan (FiDels tekening, met het afdak boven de voordeur aan de westkant) met alle 7 zones en 4 deuren, vast per zonecode in de pagina; elke controller kleurt en bedient alleen zijn eigen zones/deuren, de rest grijs. Tegels per zone (tik = aan/uit, schuifje = dimmen).
   - **Plaats van de deuren op het plan (FiDel 12/11):** VD onder het afdak · SD aan de tuinzijde (S), links · AD aan de oostkant op de plaats van de trap (bovenaan, bij E1) · BD binnen de huisomtrek, links van AD.
   - Omschrijvingen per zone (FiDel 12/11): D voordeur · W4 veldkant · S terras · W1 parking · N1 puntgevel rechts · N2 puntgevel links · E binnenplaats.
   - **Open (12/11):** de LED pulseert bij lage waarden (0–20 %) tijdens trage dimtijden (10 s). Vermoedelijk de driver (opstarttijd per PWM-puls): FiDel test vaste lage waarden met dimtijd 0 en PWM 250/500/2000 Hz.
7. **Sketch v0.3 (luxsensor) klaar** (12/11): `bin/ESP32_C6_ACCESS_v0.3.ino.bin`. TSL2561 op I2C (IO13/IO11), eigen code, automatische versterking; dag/nacht met drempel 150 ± 30 lux en vertraging 1/5 min; `lux`, `nt`, `lb` in `/json`; blok Luxsensor op `/advanced`; huisje in de navigatie. FiDel monteert de TSL2561 van het room-testbord.
   - **v0.3.1** (12/11): nota met de vaste IP-adressen en zonecodes van ACCESS1–3 in `/settings`.
   - **v0.3.2** (23/11, getest): wifi-herstel na stroompanne. Vroeger bleef de controller na een mislukte start voorgoed in AP (`checkWiFi()` stopte bij `ap_mode`). Nu nood-AP `ACCESS-<naam>` in AP_STA, blijft de router proberen, sluit het nood-AP zodra verbonden en start mDNS; herstart na 10 min zonder netwerk. `bin/ESP32_C6_ACCESS_v0.3.2.ino.bin` (gebouwd in de IDE). Les: een Claude-build met nieuwere AsyncTCP/WebServer startte na OTA niet op → vaste versies (overkoepelende overdracht §5).
   - **v0.3.3** (4/12): `m<zone>` = PIR-triggers in de laatste **10 min** (venster standaard 600 s, buffer 100 per zone); rood punt op de landingspagina = PIR **nu** hoog; label "N/10 min". Gebouwd in de sessie met de vaste versies (core 3.3.12, AsyncTCP 3.5.0, WebServer 3.12.1). `bin/ESP32_C6_ACCESS_v0.3.3.ino.bin`. Na OTA in `/settings` nakijken: venster beweging = 600 s (een zelf bewaarde waarde blijft staan).
   - **v0.3.4** (4/12): OTA-pagina zoals ROOM v3.6.1 / Vakantiehuizen v1.13: voortgangsbalk, `/ver` (versie|uptime) → "Terug online", strenge controle (begin/write/end), foutreden + laatste mislukte OTA in Diagnose, Reboot-knop. `bin/ESP32_C6_ACCESS_v0.3.4.ino.bin` (core 3.3.12, AsyncTCP 3.5.0, WebServer 3.12.1). Let op: de eerste upload ván v0.3.3 naar v0.3.4 gebeurt nog met de oude pagina.
   - **v0.3.5** (6/12): **zelf loggen naar Google Sheets** (principe 4/12). `/settings`: Google Script-URL + loginterval (1–60 min, standaard 10); het bewegingsvenster = het loginterval (instelling "Venster beweging" weg). HTTPS-POST van `/json` + `ctrl` + `ver`, eerste post één interval na de opstart; status in Diagnose. `/json` ongewijzigd. `bin/ESP32_C6_ACCESS_v0.3.5.ino.bin`. De post blokkeert de loop ±1–2 s (TLS): fades staan dan even stil; nagaan in de 48 u-test (heap min `af` tijdens de post).
   - **v0.3.6** (6/12): eerste test v0.3.5 gaf HTTP -1 na 12 s (Google niet bereikt). DNS-reserve bij vast IP zoals ROOM v3.13 (router + 8.8.8.8, elke minuut gecontroleerd), naam eerst opzoeken → Diagnose zegt "DNS" of "verbinding: …" met de reden, regel DNS in Diagnose, verbinden max. 4 s. `bin/ESP32_C6_ACCESS_v0.3.6.ino.bin`.
   - **v0.3.6 getest (6/12 19:55):** eerste rij ACCESS3 in de sheet, HTTP 302. Het lag dus aan de DNS bij vast IP.
   - **v0.3.7** (6/12): `/json` `ae` en `af` in **KB** i.p.v. bytes, zoals ROOM en de standaard (fout sinds v0.1). De eerste logrij (bytes) is in de sheet met de hand omgezet naar KB. `bin/ESP32_C6_ACCESS_v0.3.7.ino.bin`.
   - **Script v1.1** (6/12): kolom "Bron dag/nacht" als tekst (sensor · andere ACCESS · berekend · vast); de eerste 4 rijen met de hand omgezet.
   - **v0.3.8** (6/12): dag/nacht zonder eigen sensor: sensor → andere ACCESS ("Dag/nacht van", standaard .82, alleen als die `lb` = 0 heeft) → zon (NOAA, Zarlardinge, marge in min; klok uit de Date-header van google.com/generate_204, geen SNTP) → vast. `/advanced`: bron, klok, zon op/onder. Getest op de pc: zon 6/12 op 08:31, onder 16:41; 21/6 05:31–22:01; zomertijd wisselt juist. Portal toont "· ACCESS" of "· zon". `bin/ESP32_C6_ACCESS_v0.3.8.ino.bin`.
   - **v0.3.9** (9/12): per zone "PIR ja/nee" in `/settings`. Nee = ingang genegeerd + interne pull-down, `m<zone>` = 0, AUTO zet de zone niet aan, bedienen blijft kan. Aanleiding: ACCESS3 nog zonder PIR's, IO12 zweefde hoog → E bleef op volle kracht. `bin/ESP32_C6_ACCESS_v0.3.9.ino.bin`.
   - **ACCESS3 hardware (9/12):** bedradingskast B&B geplaatst. E1 werkt; E2 brandt gedimd (slecht contact); N2 werkt niet (vermoedelijk oxidatie; ladder + zacht weer). PIR's nog niet aangesloten.
   - **Sheet "*S-ACCESS_Log"** (gemaakt 6/12, door FiDel hernoemd en bij de andere logsheets gezet): `1Yj3PyC-pSa7QXXIoZ4t436vczCC3Wo2fEtxHjJFttSw`. Apps Script [`GoogleScript/ACCESS_GoogleScript.gs`](../GoogleScript/ACCESS_GoogleScript.gs) v1.0: tabblad Data, keuzelijst controller in C1, 26 vaste kolommen (per zone D·W4·S·W1·N1·N2·E: beweging en licht %; lege cellen voor zones van een andere controller), menu ACCESS, mail als een controller > 30 min niets stuurt. **Installeren:** sheet openen → Extensies → Apps Script → code plakken → opslaan → Implementeren → Nieuwe implementatie → Web-app, uitvoeren als ikzelf, toegang **iedereen** (met "alleen ikzelf" stuurt Google de controller naar een aanmeldpagina: hij krijgt ook 302 en denkt dat het gelukt is, maar er komt geen rij; zelfde instelling als bij ROOM en Vakantiehuizen) → URL in `/settings` van elke ACCESS; daarna in de sheet menu ACCESS → Installeren / herstellen.
   - **Voor het Rooms-gesprek (4/12):** FiDel wil ook in ROOM `w`/`x` per 10 min (daar standaard `mov_window` 60 s). Daar te beslissen en te doen.
   - **ACCESS3 (4/12):** oude ACCESS1-controller omgedoopt tot ACCESS3 (.84); zonecodes in `/settings` slot 1 `N2`, slot 2 `E`. PIR's: E1 radar + E2 AM312 via PIReX → Sense 4, N2 HC-SR501 rechtstreeks → Sense 2; PIReX op 5 V (Option 1). Metingen in de standaard §1.1.1.
   - **Volgende:** lux van een andere ACCESS via `/json` + berekende zonsopgang/-ondergang (NTP) als terugval.
   - TSL2561 van het room-testbord lijkt defect (12/11); FiDel soldeert een andere.
   - ✅ Option 1 mat 0 V: opgelost (12/11). Shield v1.0 heeft daar een niet-verbonden "reserve"-pin → brugje naar 5 V solderen; vanaf shield v2.0 vast 5 V (`ACCESS_STANDAARD.md` §1.1.2).
8. **Portal (RPi, `server.js` v2.13, 12/11):** één kaart **Buiten** op de startpagina en één pagina `access.html` met **alle zones van ACCESS1–3 op één grondplan** (modus-pil per controller, dag/nacht van ACCESS1, tegels per gevel met aan/uit en dimmen, offline = grijs; onderaan Controller UI met keuze 1/2/3). Leest alleen de `/json`-keys (`m<zone>`, `l<zone>`, `au`, `lux`, `nt`, `lb`); bediening `POST /api/set/accessN {z, v, b}` → `/set_zone`. Deuren pas na v0.5 (`/json`). Apple Home en Dashboard-matrix blijven bij R8 tot v0.4.
