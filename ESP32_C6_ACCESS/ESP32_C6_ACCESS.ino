// ============================================================
// ESP32_C6_ACCESS.ino — Zarlar buitenverlichting (ACCESS1, ACCESS2, ACCESS3 …)
// Filip Delannoy (FiDel), Zarlardinge — https://github.com/FidelDworp/ESP32C6_ACCESS
// Standaard: docs/ACCESS_STANDAARD.md (één sketch voor alle ACCESS-controllers;
// wat per controller verschilt is een instelling in /settings, bewaard in NVS)
//
// Compileren (Arduino IDE):
//   Board ESP32C6 Dev Module · Flash Size 16MB · Partition Scheme Custom (partitions.csv)
//   USB CDC On Boot: Disabled  (IO12/IO13 zijn op het shield gewone pinnen; seriële
//   monitor via de poort UART). Bibliotheken: ESP32Async/ESPAsyncWebServer + AsyncTCP.
// Updaten: OTA via http://<ip>/update met bin/ESP32_C6_ACCESS_vX.Y.ino.bin
//
// ── VERSIEHISTORIE ──────────────────────────────────────────
// v0.3.11 (17dec26): CONFIGBESTAND + DAG/NACHT DUIDELIJKER (FiDel 17/12).
//   - /settings → "Configuratie bewaren": /config.json bekijken of downloaden (ACCESSn_config_JJJJ-MM-DD.json,
//     alle NVS-instellingen met label in de volgorde van /settings, wachtwoord als ***) en terugzetten via
//     /config_restore (bestand kiezen → voorbeeld → bevestigen → herstart). Zoals ROOM v3.12 / Vakantiehuizen
//     v1.16–1.17. WiFi-naam en -wachtwoord worden niet teruggezet. Bestand bewaren in de repo, map bin/.
//   - Instelling "Zonder bron" weg: zonder enige bron is het altijd NACHT (PIR's blijven werken). NVS "nf" gewist.
//   - Bron dag/nacht overal met naam: "luxsensor", "ACCESS <ip>", "zonklok" (berekende zonsopgang en
//     -ondergang, klok via internet), "vast: nacht". /settings toont de actieve bron met de zontijden;
//     de landingspagina zet de bron naast dag/nacht.
// v0.3.10 (16dec26): MANUEEL PER ZONE + "UIT" BLIJFT UIT + PIR DIE BLIJFT HANGEN (FiDel 16/12, keuze b).
//   - /set_zone v=0: zone uit en blijft uit tot de override-tijd (was: zone uit + hele controller AUTO).
//     v=1: zone aan (zoals voorheen). Manueel geldt nu PER ZONE met een eigen override-tijd; de andere
//     zones blijven op AUTO. au (/json) = 1 als geen enkele zone manueel staat.
//   - Terug naar AUTO: nieuw /set_zone?auto=1 (alle zones). Portal en server.js v2.15 gebruiken dat.
//   - PIR-ingang langer dan 5 min onafgebroken hoog → genegeerd tot hij weer laag wordt (lamp dooft na
//     de brandtijd). /advanced: "blijft hoog". Aanleiding: lijnen E en N2 bleven uren hoog (16/12).
// v0.3.9 (9dec26): PIR JA/NEE PER ZONE. /settings: "PIR ja/nee" per slot (NVS zp1..4, standaard ja).
//   Nee: ingang genegeerd + interne pull-down (geen zwevende ingang = geen valse beweging), m<zone> = 0,
//   AUTO zet de zone niet aan; de zone blijft bedienbaar (tegel, portal, /set_zone). /advanced: "geen PIR".
//   Aanleiding: ACCESS3 zonder PIR's, IO12 zweefde hoog → E bleef op volle kracht. /json ongewijzigd.
// v0.3.8 (6dec26): DAG/NACHT-BRON ZONDER EIGEN SENSOR. Eerste bron die werkt (lb, contract §3.1):
//   0 eigen sensor · 1 andere ACCESS (elke 60 s /json van "Dag/nacht van", alleen als die lb=0 heeft;
//   zijn nt overnemen; geldig 3 min) · 2 zon (opgang/ondergang Zarlardinge 50,78 N 3,84 O, NOAA,
//   ± marge in min) · -1 vast (instelling). Klok: Date-header van http://www.google.com/generate_204
//   (geen SNTP: crash met HTTP op core 3.3.12, zie Vakantiehuizen); bij de start en dan elke 6 u,
//   bij fout elke 5 min opnieuw; geldig 48 u. /advanced: bron, klok, zon op/onder. /json ongewijzigd.
// v0.3.7 (6dec26): /json "ae" (grootste blok) en "af" (laagste heap) in KB i.p.v. bytes, zoals ROOM en
//   ACCESS_STANDAARD §3.1 ("zoals ROOM"). Keys ongewijzigd; alleen de eenheid is rechtgezet (fout sinds v0.1).
// v0.3.6 (6dec26): GOOGLE SHEETS BEREIKBAAR + DIAGNOSE (eerste test v0.3.5: HTTP -1 na 12 s).
//   - DNS-reserve bij vast IP zoals ROOM v3.13: WiFi.config(ip, gw, mask, gw, 8.8.8.8) en elke minuut
//     checkStaticDns(): staat de DNS op 0.0.0.0, dan opnieuw router + 8.8.8.8.
//   - Vóór de post eerst de naam van het Apps Script opzoeken: Diagnose zegt nu of DNS faalt of de
//     verbinding (TLS/HTTP), met de foutreden in woorden (HTTPClient::errorToString). Regel "DNS" in Diagnose.
//   - Verbinden geeft het op na 4 s (setConnectTimeout), antwoord na 5 s: minder lang stilstaan bij een fout.
//   - /settings: naam van de sheet "*S-ACCESS_Log". /json ongewijzigd.
// v0.3.5 (6dec26): ZELF LOGGEN NAAR GOOGLE SHEETS (zoals Vakantiehuizen; principe FiDel 4/12:
//   elke controller logt zelf, het Dashboard toont alleen nog).
//   - /settings: "Google Script-URL" (leeg = niet loggen) en "Loginterval" (1–60 min, standaard 10).
//   - Elke loginterval een HTTPS-POST van /json + "ctrl" (naam) + "ver" (versie) naar het Apps Script
//     (GoogleScript/ACCESS_GoogleScript.gs, sheet "*S-ACCESS_Log"). Eerste post één interval na de opstart.
//     Geen doorverwijzing volgen (Apps Script antwoordt 302 na verwerking), timeout 5 s.
//   - Het bewegingsvenster van m<zone> = het loginterval (de aparte instelling "Venster beweging" is weg):
//     elke logregel telt precies de triggers sinds de vorige.
//   - /advanced → Diagnose: Google Sheets (aan/uit, laatste HTTP-code en duur, hoelang geleden, fouten).
//   - Nieuwe stap in de diagnose-kruimels: "Google Sheets (POST)".
//   - /json ongewijzigd (de extra velden "ctrl" en "ver" gaan alleen naar het logblad).
// v0.3.4 (4dec26): OTA-PAGINA ZOALS ROOM v3.6.1 / VAKANTIEHUIZEN v1.13.
//   - "Nu actief: ACCESS vX · uptime", upload met voortgangsbalk (% en KB), daarna volgt de
//     pagina zelf de herstart via het nieuwe adres /ver ("versie|uptime_s"): "Terug online:
//     ACCESS vX (na N s)", met waarschuwing als het nog dezelfde versie is; startte de controller
//     niet opnieuw, dan "update niet gelukt". Reboot-knop.
//   - Strenge controle: alleen "gelukt" als Update.begin/write/end(true) allemaal lukten; een
//     afgebroken vorige upload wordt opgeruimd (Update.abort); de reden van een fout wordt
//     getoond en bewaard (/advanced → Diagnose: laatste mislukte OTA + aantal sinds opstart).
//   - Herstart na OTA blijft vanuit loop() (restart_at), nooit in de webcallback.
//   - /json ongewijzigd.
// v0.3.3 (4dec26): BEWEGING PER 10 MIN + ROOD PUNT = NU BEWEGING (beslist 4/12).
//   - Venster voor m<zone> standaard 600 s i.p.v. 60 s (nog altijd instelbaar 10–600 s in
//     /settings): m<zone> = aantal PIR-triggers in de laatste 10 min, zodat een log om de 10 min
//     precies telt wat er sinds de vorige regel gebeurde. Buffer 20 → 100 tijdstempels per zone.
//     Was het venster al in NVS bewaard (zelf aangepast), dan blijft die waarde.
//   - Landingspagina: het rode punt op het grondplan en op de tegel staat alleen aan zolang de
//     PIR NU hoog is (p uit /status_json); het aantal staat ernaast als "N/10 min".
//   - Label "/min" volgt overal het ingestelde venster ("/10 min", "/min", "/N s").
//   - /json: geen nieuwe of gewijzigde keys; alleen de betekenis van m<zone> (per venster).
// v0.3.2 (23nov26): WIFI-HERSTEL NA STROOMPANNE (zoals Dashboard v6.6, HVAC v2.1, ECO v2.1,
//   S-ENERGY v1.31). Vroeger: lukte WiFi niet binnen 20 s bij de opstart, dan toegangspunt
//   "ACCESS-<naam>" en checkWiFi() deed daarna NIETS meer (return bij ap_mode) — ook als de STA
//   vanzelf terugkwam bleven AP en DNS voorgoed aan en startte mDNS nooit. Nu:
//   - SSID ingesteld (niet leeg, niet "netwerknaam"): nood-AP in AP_STA-modus, de controller
//     blijft de router proberen (elke 30 s; 60 s zolang het nood-AP open is). Verbonden → AP en
//     DNS uit, mDNS gestart. Na 10 min zonder netwerk en zonder iemand op het AP → herstart.
//   - Geen SSID: toegangspunt voor de eerste instelling, zoals vroeger.
//   - PIR's, deuren, lux en verlichting werkten al los van WiFi; dat blijft zo.
//   - /advanced en /settings tonen "nood-AP" naast "toegangspunt". /json ongewijzigd.
// v0.3.1 (12nov26): nota met de vaste IP-adressen en zonecodes van ACCESS1–3 bij "Controller
//   en netwerk" in /settings (één sketch voor drie controllers: naam en IP altijd samen aanpassen).
// v0.3 (12nov26): LUXSENSOR EN DAG/NACHT (standaard §2.2, eigen sensor).
//   - TSL2561 op I2C (SDA IO13, SCL IO11, 100 kHz), eigen code volgens de datasheet (geen
//     bibliotheek): zoekt 0x39/0x29/0x49, 402 ms integratie, automatische versterking (16x in het
//     donker, 1x bij veel licht), lezen om de 2 s; 3 fouten na elkaar = "ontbreekt", dan om de
//     minuut opnieuw zoeken. Aan/uit in /settings.
//   - Dag/nacht: lichtdrempel (standaard 150 lux) met hysterese ± (standaard 30 lux) én
//     vertraging: nacht als lux ≤ drempel − hysterese gedurende 1 min, dag als lux ≥ drempel +
//     hysterese gedurende 5 min; zolang een eigen zone brandt nooit naar dag (eigen lamp op de
//     sensor). Alles instelbaar. Zonder (werkende) sensor: de vaste dag/nacht-instelling.
//   - /json: lux, nt, lb (0 = eigen sensor, −1 = geen) met echte waarden; geen nieuwe keys.
//   - Navigatie: huisje (&#127968;) naar de landingspagina, zoals ROOM en Sjalay.
//   - /advanced: blok Luxsensor (adres, kanalen, versterking, dag/nacht en wachttijd).
// v0.2.4 (12nov26): LANDINGSPAGINA "/" (landing.h, zoals ROOM): modus (tik in MANUEEL = terug
//   naar AUTO), dag/nacht, vereenvoudigd grondplan met ALLE zones en deuren op een vaste plaats
//   per code (één pagina voor ACCESS1–3; alleen de eigen zones/deuren in kleur en bedienbaar),
//   tegels per zone (tik = aan/uit, schuifje = dimmen) en deuren. De vorige statuspagina staat
//   nu op /advanced (technisch). Omschrijvingen: D voordeur, W4 veldkant, S terras, W1 parking,
//   N1 puntgevel rechts, N2 puntgevel links, E binnenplaats. /status_json + "lux".
// v0.2.3 (12nov26): DIMMEN zoals ROOM (updateFades): elke wijziging van helderheid (PIR,
//   manueel, schuifje) loopt zacht over de DIMTIJD (instelbaar 0–10 s, standaard 2 s, één
//   waarde zoals ROOM) met een sinuscurve; stap om de 20 ms. GAMMACURVE 2,2: de helderheid in %
//   is wat het oog ziet (1 % = heel zwak, 50 % = half zo fel). PWM-resolutie volgt de frequentie
//   (14 bit bij 1 kHz) zodat ook 1 % nog vloeiend dimt; > 0 % is altijd minstens 1 tik aan.
//   l<zone> in /json blijft de doelhelderheid.
// v0.2.2 (12nov26): BEWEGING PER MINUUT, zoals ROOM (w/x): per zone een buffer van 20
//   tijdstempels; m<zone> in /json = aantal triggers in het glijdende venster (standaard 60 s,
//   instelbaar 10–600 s in /settings) i.p.v. "beweging laatste 10 min (1/0)" (beslist 12/11).
//   Statuspagina: bolletje (rood > 0), "N/min" en laatste beweging; geen teller sinds opstart.
// v0.2.1 (12nov26): PIR-ingangen weer ZONDER interne pull-down: de AM312 heeft een zwakke
//   uitgang (±tientallen kΩ) en haalde met de ±45 kΩ pull-down maar 1,63 V (< drempel, altijd
//   "rust"). Zweven vermijden: zones zonder PIR op "uit" zetten (worden niet gelezen) en in de
//   hardware 470 kΩ–1 MΩ pull-down per PIR-lijn (standaard §1.1).
//   Status- en settingspagina tonen de plaats op de Optionix-plaatjes: "Sense 2 · IO5",
//   "Option 5 · IO19" (in plaats van "slot 1"), voor montage en foutzoeken.
// v0.2 (12nov26): ZONES (standaard §2.1, §3.1).
//   - AUTO: beweging → licht aan op de helderheid van de zone, uit na de brandtijd sinds de
//     laatste beweging. Dag/nacht komt in v0.3 (lux): tot dan de instelling "dag/nacht"
//     (standaard ALTIJD NACHT, om te testen). In MANUEEL starten PIR's geen licht; wat door
//     een PIR brandde, gaat uit na zijn brandtijd.
//   - MANUEEL (override, één modus per controller, au): /set_zone?z=<zone>&v=1[&b=0..100] zet
//     een zone manueel aan; na de override-tijd (standaard 30 min) of bij v=0 (zone uit) gaat
//     de hele controller terug naar AUTO.
//   - /settings: per zone aan/uit, helderheid (100 %), brandtijd (30 s); per controller
//     override-tijd en dag/nacht. Statuspagina: knoppen Aan/Uit + helderheidsschuifje per zone,
//     modus en resterende override-tijd.
//   - FIX: PIR-ingangen met interne pull-down (zwevende ingangen gaven duizenden valse
//     bewegingen); slots zonder zonecode of uitgeschakeld worden niet gelezen.
//   - /json: echte l<zone>, au en nt. Geen nieuwe keys. /set_test blijft (test, overschrijft
//     de zone tot /set_test?b=-1 of een /set_zone), niet meer op de pagina.
// v0.1.1 (12nov26): PINVERDELING NA DE PIR-TEST (standaard §1.1 / §6.2). Een AM312 op IO3
//   werkte niet: zijn uitgang kan de 4,7 kΩ pull-up van de DS18B20-bus op het shield niet laag
//   trekken (rust 2,71 V). PIR's nu op pinnen zonder pull-up: slot 1 IO5, slot 2 IO12,
//   slot 3 IO2, slot 4 IO7. PWM-pinnen ongewijzigd (IO19, IO18, IO10, IO1).
//   Reed-contacten (deuren) op IO3 en IO6, die al een pull-up op het shield hebben: deurcode
//   en "contact gesloten = deur dicht/open" per ingang in /settings, ontdenderd, alleen
//   getoond (nog niet in /json; dat is v0.5).
//   Statuspagina ververst vanzelf om de 2 s (/status_json, geen contract) en heeft nu de
//   TEST-schuifjes (weg uit /settings).
// v0.1 (11nov26): BASIS. WiFi (vast IP, geen modemslaap, herverbinden), AP-modus
//   "ACCESS-<naam>" met captive portal als WiFi niet lukt, mDNS <naam>.local, OTA via
//   /update, /settings (naam, WiFi, IP, PWM-frequentie, zonecode en polariteit per zoneslot),
//   Diagnose (herstartreden, opstarts, laatste stap vóór herstart, laatste 3 herstarts,
//   geheugen, WiFi), /json met de keys van ACCESS_STANDAARD §3.1 (m<zone>, l<zone>, au …;
//   alleen de zones die een zonecode hebben), nog zonder zonelogica.
//   Zoneslots 1–4: de PWM-uitgangen staan vanaf de opstart op UIT; de PIR-ingangen worden
//   gelezen en getoond. TEST-schuifjes per zone (niet bewaard, /set_test) om de LED-drivers
//   op 3,3 V en de PWM-frequentie uit te proberen. Nog geen AUTO/MANUEEL (v0.2) en geen
//   dag/nacht of lux (v0.3).
// ============================================================

#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>
#include <WiFiClientSecure.h>      // v0.3.5: Google Sheets (HTTPS)
#include <HTTPClient.h>
#include "nvs.h"                  // v0.3.11: configbestand (NVS overlopen)
#include <Preferences.h>
#include <math.h>                 // v0.2.3: sin() en pow() voor dimmen en gamma
#include <Wire.h>                 // v0.3: I2C voor de TSL2561
#include <esp_system.h>
#include <esp_attr.h>
#include "hal/usb_serial_jtag_ll.h"
#include "landing.h"              // v0.2.4: landingspagina "/"

#if ARDUINO_USB_CDC_ON_BOOT
#error "ACCESS: zet in de Arduino IDE Tools -> USB CDC On Boot op Disabled (seriele monitor via de poort UART)"
#endif

#define ACCESS_VERSION "v0.3.11"   // enige plaats met het versienummer

// ── ZONESLOTS (ACCESS_STANDAARD §1.1) ───────────────────────
//            slot:      1    2    3    4
const uint8_t PIR_PIN[4] = { 5,  12,   2,   7 };   // RoomSense 2 · RoomSense 4 · Option 3 · RoomSense 5 (v0.1.1)
const uint8_t PWM_PIN[4] = { 19, 18,  10,   1 };   // Option 5    · Option 4    · Option 2 · RoomSense 6
// Plaats op de Optionix-plaatjes (v0.2.1), voor de pagina's
const char* const PIR_LOC[4] = { "Sense 2", "Sense 4", "Option 3", "Sense 5" };
const char* const PWM_LOC[4] = { "Option 5", "Option 4", "Option 2", "Sense 6" };
#define NUM_ZONES   4
// Deurcontacten (reed naar GND); beide pinnen hebben een pull-up op het shield (v0.1.1)
#define NUM_DOORS   2
const uint8_t DOOR_PIN[NUM_DOORS] = { 3, 6 };      // RoomSense 1 · RoomSense 3
const char* const DOOR_LOC[NUM_DOORS] = { "Sense 1", "Sense 3" };
// v0.2.3: resolutie volgt de frequentie (LEDC-klok 80 MHz): 14 bit bij 1 kHz, minder bij hogere Hz
uint8_t  pwm_bits = 14;
uint32_t pwm_full = 1UL << 14;                   // duty = pwm_full → constant hoog (echt 100 %)
#define GAMMA       2.2f
#define FADE_STEP_MS 20
#define I2C_SDA     13                              // v0.3: TSL2561
#define I2C_SCL     11
#define MOV_BUF_SIZE 100                            // v0.3.3: tijdstempels per zone (was 20; venster nu 10 min)

// ── INSTELLINGEN (NVS "access-cfg") ─────────────────────────
Preferences prefs;
char ctrl_name[24]  = "ACCESS1";
char wifi_ssid[33]  = "netwerknaam";
char wifi_pass[65]  = "paswoord";
char static_ip[16]  = "192.168.0.82";
char mdns_name[24]  = "access1";
uint16_t pwm_freq   = 1000;                         // Hz (standaard §6: starten op 1 kHz)
bool active_low[NUM_ZONES] = { true, true, true, true };  // 0 V = licht aan (zoals R8-ACCESS)
// Zonecode per slot (ACCESS_STANDAARD §1.1.1) = de enige naam van de zone overal.
// Standaard die van ACCESS1: slot 1 D (voordeur), slot 2 W4 (veldkant), slot 3 S (terras), slot 4 vrij.
char zone_code[NUM_ZONES][4] = { "D", "W4", "S", "" };
// Deurcode per reed-ingang (standaard §4.1). Standaard die van ACCESS1: SD (schuifdeur), VD (voordeur).
char door_code[NUM_DOORS][4] = { "SD", "VD" };
bool door_closed_low[NUM_DOORS] = { true, true };   // contact gesloten (0 V) = deur dicht
// v0.2: zones en modus
bool     zone_en[NUM_ZONES]     = { true, true, true, true };   // zone aan/uit
bool     pir_en[NUM_ZONES]      = { true, true, true, true };   // v0.3.9: PIR aangesloten (nee = ingang negeren)
uint8_t  zone_bright[NUM_ZONES] = { 100, 100, 100, 100 };       // helderheid in AUTO (%)
uint16_t zone_burn_s[NUM_ZONES] = { 30, 30, 30, 30 };           // brandtijd na de laatste beweging (s)
uint16_t override_min = 30;                                     // MANUEEL → terug naar AUTO na … min
uint16_t mov_window_s = 600;                                    // v0.3.5: = log_min × 60 (venster voor m<zone>)
// v0.3.5: Google Sheets
char     gas_url[200] = "";       // Apps Script-webapp-URL; leeg = niet loggen
uint8_t  log_min      = 10;       // loginterval (min) = bewegingsvenster
uint8_t  fade_s = 2;                                            // v0.2.3: dimtijd (s), 0 = direct (ROOM: fade_duration)
const bool force_night = true;                                  // v0.3.11: zonder enige bron altijd nacht (geen instelling meer)
char     dn_peer[16]  = "192.168.0.82";                         // v0.3.8: dag/nacht van deze ACCESS (leeg = niet)
int8_t   sun_marge    = 0;                                      // v0.3.8: nacht = onder + marge .. op - marge (min)
// v0.3: luxsensor en dag/nacht
bool     lux_en      = true;      // TSL2561 gebruiken (als hij gevonden wordt)
uint16_t lux_thr     = 150;       // lichtdrempel (lux)
uint16_t lux_hyst    = 30;        // hysterese ± (lux)
uint16_t night_dly_s = 60;        // zo lang onder de band → nacht
uint16_t day_dly_s   = 300;       // zo lang boven de band → dag

// ── TOESTAND ────────────────────────────────────────────────
uint8_t  out_pct[NUM_ZONES]   = { 0, 0, 0, 0 };    // helderheid nu (0–100 %); v0.1: alleen TEST
bool     pir_now[NUM_ZONES]   = { false, false, false, false };
bool     pir_seen[NUM_ZONES]  = { false, false, false, false };
uint32_t pir_last[NUM_ZONES]  = { 0, 0, 0, 0 };
uint32_t mov_times[NUM_ZONES][MOV_BUF_SIZE] = {};  // v0.2.2: tijdstempels van triggers (0 = leeg)
uint8_t  mov_trig[NUM_ZONES]  = { 0, 0, 0, 0 };    // triggers in het venster (m<zone>)
bool     door_open[NUM_DOORS]  = { false, false };   // ontdenderde toestand
// v0.2: modus en zonetoestand
bool     auto_mode = true;                           // au: true = AUTO, false = MANUEEL
uint32_t zone_ovr_until[NUM_ZONES] = { 0, 0, 0, 0 };  // v0.3.10: millis waarop MANUEEL van deze zone afloopt
bool     pir_stuck[NUM_ZONES]      = { false, false, false, false };   // v0.3.10: > 5 min hoog → negeren
uint32_t pir_high_since[NUM_ZONES] = { 0, 0, 0, 0 };
#define PIR_STUCK_MS 300000UL
bool     zone_manual[NUM_ZONES]   = { false, false, false, false };  // manueel aan
uint8_t  zone_manual_b[NUM_ZONES] = { 100, 100, 100, 100 };
bool     pir_lit[NUM_ZONES]       = { false, false, false, false };  // brandt door een PIR
uint32_t pir_off_at[NUM_ZONES]    = { 0, 0, 0, 0 };
int8_t   test_pct[NUM_ZONES]      = { -1, -1, -1, -1 };  // /set_test: −1 = geen test
uint8_t  door_raw_n[NUM_DOORS] = { 0, 0 };           // aantal opeenvolgende afwijkende lezingen
bool     door_seen[NUM_DOORS]  = { false, false };
uint32_t door_last[NUM_DOORS]  = { 0, 0 };           // laatste opening (millis)
uint32_t door_count[NUM_DOORS] = { 0, 0 };           // aantal openingen sinds opstart
bool ap_mode = false;                 // toegangspunt actief (setup of nood-AP)
bool ap_rescue = false;               // v0.3.2: nood-AP (SSID ingesteld, router onbereikbaar)
uint32_t wifi_lost_since = 0;         // v0.3.2: millis() sinds de verbinding weg is (0 = verbonden)
uint32_t wifi_last_try = 0;
#define WIFI_RETRY_MS        30000UL  // nieuwe poging elke 30 s
#define WIFI_RETRY_AP_MS     60000UL  // met open nood-AP elke 60 s (stoort de AP minder)
#define WIFI_REBOOT_MS      600000UL  // 10 min zonder netwerk en niemand op het AP → herstart
bool mdns_ok = false;
DNSServer dnsServer;
AsyncWebServer server(80);
volatile bool restart_requested = false;
uint32_t restart_at = 0;
// v0.3.4: OTA-toestand (zoals ROOM v3.5.1)
char ota_err[64] = "";                // eerste fout van de lopende/laatste upload ("" = geen)
char ota_last_fail[64] = "";          // reden van de laatste mislukte upload (Diagnose)
bool ota_done = false;                // laatste upload correct afgerond (Update.end(true) OK)
uint32_t ota_fail_count = 0;          // mislukte uploads sinds de opstart

// ── DIAGNOSE: herstartreden, opstarts, laatste stap (zoals ROOM v3.3+) ──
esp_reset_reason_t boot_reason = ESP_RST_UNKNOWN;
uint32_t boot_count = 0;
char prev_step[96] = "";
char hist[3][160] = { "", "", "" };

const char* resetReasonText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "Stroom aangezet";
    case ESP_RST_EXT:       return "Reset-knop / extern";
    case ESP_RST_SW:        return "Software (OTA, instellingen of herstart)";
    case ESP_RST_PANIC:     return "CRASH (fout in de software)";
    case ESP_RST_INT_WDT:   return "Watchdog (interrupt)";
    case ESP_RST_TASK_WDT:  return "Watchdog (taak hing vast)";
    case ESP_RST_WDT:       return "Watchdog (andere)";
    case ESP_RST_DEEPSLEEP: return "Uit diepe slaap";
    case ESP_RST_BROWNOUT:  return "Spanningsdip (brown-out)";
    default:                return "Onbekend";
  }
}

enum CrumbLoop : uint8_t { CL_NONE = 0, CL_SETUP, CL_WIFI, CL_PIR, CL_OUT, CL_IDLE, CL_LUX, CL_POST, CL_DN, CL_COUNT };
const char* const CRUMB_LOOP_TXT[CL_COUNT] = {
  "onbekend", "opstarten (setup)", "WiFi-controle", "PIR lezen", "uitgangen", "wachten (rust)", "luxsensor (I2C)", "Google Sheets (POST)", "dag/nacht (klok, ACCESS)"
};
enum CrumbWeb : uint8_t { CW_NONE = 0, CW_HOME, CW_JSON, CW_SETTINGS, CW_SAVE, CW_OTA, CW_TEST, CW_OTHER, CW_ZONE, CW_ADV, CW_COUNT };
const char* const CRUMB_WEB_TXT[CW_COUNT] = {
  "geen", "/ (status)", "/json", "/settings", "/save_settings", "/update (OTA)", "/set_test", "andere opdracht", "/set_zone", "/advanced"
};
#define CRUMB_MAGIC 0x5A414331UL   // "ZAC1"
RTC_NOINIT_ATTR uint32_t crumb_magic;
RTC_NOINIT_ATTR uint8_t  crumb_loop;
RTC_NOINIT_ATTR uint8_t  crumb_web;
RTC_NOINIT_ATTR uint32_t crumb_web_s;
RTC_NOINIT_ATTR uint32_t crumb_up_s;
static inline void crumbL(uint8_t c) { crumb_loop = c; }
static inline void crumbW(uint8_t c) { crumb_web = c; crumb_web_s = millis() / 1000; }

// IO12/IO13 los van de ingebouwde USB-PHY (zoals ROOM v3.4.2)
void releaseUsbPins() {
  usb_serial_jtag_pull_override_vals_t none = {};
  usb_serial_jtag_ll_phy_enable_pull_override(&none);
  usb_serial_jtag_ll_phy_enable_pad(false);
}

// ── UITGANGEN ───────────────────────────────────────────────
// Licht UIT = het niveau dat de driver uitzet: bij actief laag is dat 3,3 V (HIGH).
void outputsSafeEarly() {
  for (int z = 0; z < NUM_ZONES; z++) {
    pinMode(PWM_PIN[z], OUTPUT);
    digitalWrite(PWM_PIN[z], HIGH);     // standaard actief laag → HIGH = uit
  }
}

// v0.2.3: huidige (gedimde) helderheid per zone en de lopende overgang
float fade_cur[NUM_ZONES]   = { 0, 0, 0, 0 };     // helderheid nu (%), tijdens het dimmen
float fade_start[NUM_ZONES] = { 0, 0, 0, 0 };
float fade_prog[NUM_ZONES]  = { 1, 1, 1, 1 };     // 0 → 1; 1 = klaar

// Schrijft een helderheid (%, zoals het oog ze ziet) naar de PWM-pin, met gammacurve
void writePwm(int z, float pct) {
  uint32_t duty = 0;
  if (pct > 0.0f) {
    float lin = powf(constrain(pct, 0.0f, 100.0f) / 100.0f, GAMMA);
    duty = (uint32_t)lroundf(lin * pwm_full);
    if (duty < 1) duty = 1;                           // > 0 % is altijd minstens 1 tik aan
  }
  if (active_low[z]) duty = pwm_full - duty;           // aan = laag; 0 % → constant hoog
  ledcWrite(PWM_PIN[z], duty);
}

// Nieuwe doelhelderheid: start een zachte overgang (of direct bij dimtijd 0)
void setOutput(int z, int pct) {
  pct = constrain(pct, 0, 100);
  out_pct[z] = pct;
  if (fade_s == 0) { fade_cur[z] = pct; fade_prog[z] = 1; writePwm(z, pct); return; }
  fade_start[z] = fade_cur[z];
  fade_prog[z] = 0;
}

void updateFades() {                    // elke 20 ms
  static uint32_t last = 0;
  if (millis() - last < FADE_STEP_MS) return;
  last = millis();
  float step = fade_s ? (float)FADE_STEP_MS / (fade_s * 1000.0f) : 1.0f;
  for (int z = 0; z < NUM_ZONES; z++) {
    if (fade_prog[z] >= 1.0f) continue;
    fade_prog[z] += step;
    if (fade_prog[z] >= 1.0f) { fade_prog[z] = 1.0f; fade_cur[z] = out_pct[z]; }
    else {
      float ease = sinf(fade_prog[z] * (float)M_PI / 2.0f);     // zoals ROOM
      fade_cur[z] = fade_start[z] + (out_pct[z] - fade_start[z]) * ease;
    }
    writePwm(z, fade_cur[z]);
  }
}

void outputsInit() {
  pwm_bits = 14;                                       // v0.2.3: zo fijn als de frequentie toelaat
  while (pwm_bits > 8 && (uint32_t)pwm_freq * (1UL << pwm_bits) > 40000000UL) pwm_bits--;
  pwm_full = 1UL << pwm_bits;
  for (int z = 0; z < NUM_ZONES; z++) {
    ledcAttach(PWM_PIN[z], pwm_freq, pwm_bits);
    out_pct[z] = 0; fade_cur[z] = 0; fade_prog[z] = 1;
    writePwm(z, 0);
  }
}

// ── NVS ─────────────────────────────────────────────────────
void makeMdnsName() {   // "ACCESS1" → "access1" (alleen letters, cijfers en '-')
  size_t j = 0;
  for (size_t i = 0; ctrl_name[i] && j < sizeof(mdns_name) - 1; i++) {
    char c = ctrl_name[i];
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') mdns_name[j++] = c;
  }
  mdns_name[j] = 0;
  if (!j) strlcpy(mdns_name, "access", sizeof(mdns_name));
}

void loadSettings() {
  prefs.begin("access-cfg", false);
  prefs.getString("name", ctrl_name, sizeof(ctrl_name));
  prefs.getString("ssid", wifi_ssid, sizeof(wifi_ssid));
  prefs.getString("pass", wifi_pass, sizeof(wifi_pass));
  prefs.getString("ip",   static_ip, sizeof(static_ip));
  pwm_freq = constrain(prefs.getUShort("pwm_hz", 1000), 100, 20000);
  for (int z = 0; z < NUM_ZONES; z++) {
    char k[8]; snprintf(k, sizeof(k), "pol%d", z + 1);
    active_low[z] = prefs.getBool(k, true);
    snprintf(k, sizeof(k), "zc%d", z + 1);
    if (prefs.isKey(k)) prefs.getString(k, zone_code[z], sizeof(zone_code[z]));
    snprintf(k, sizeof(k), "ze%d", z + 1); zone_en[z]     = prefs.getBool(k, true);
    snprintf(k, sizeof(k), "zp%d", z + 1); pir_en[z]      = prefs.getBool(k, true);   // v0.3.9
    snprintf(k, sizeof(k), "zb%d", z + 1); zone_bright[z] = constrain(prefs.getUChar(k, 100), 1, 100);
    snprintf(k, sizeof(k), "zt%d", z + 1); zone_burn_s[z] = constrain(prefs.getUShort(k, 30), 5, 3600);
  }
  override_min = constrain(prefs.getUShort("ov_min", 30), 1, 240);
  prefs.getString("gas_url", gas_url, sizeof(gas_url));            // v0.3.5
  log_min      = constrain(prefs.getUChar("log_min", 10), 1, 60);
  mov_window_s = (uint16_t)log_min * 60;                           // v0.3.5: venster = loginterval
  fade_s       = constrain(prefs.getUChar("fade_s", 2), 0, 10);
  if (prefs.isKey("nf")) prefs.remove("nf");                       // v0.3.11: instelling "Zonder bron" vervallen
  prefs.getString("dn_peer", dn_peer, sizeof(dn_peer));            // v0.3.8
  sun_marge    = constrain(prefs.getChar("sun_m", 0), -60, 60);
  lux_en       = prefs.getBool("lux_en", true);
  lux_thr      = constrain(prefs.getUShort("lux_thr", 150), 1, 10000);
  lux_hyst     = constrain(prefs.getUShort("lux_hy", 30), 0, 5000);
  night_dly_s  = constrain(prefs.getUShort("nt_dly", 60), 0, 3600);
  day_dly_s    = constrain(prefs.getUShort("dg_dly", 300), 0, 3600);
  for (int d = 0; d < NUM_DOORS; d++) {
    char k[8]; snprintf(k, sizeof(k), "dc%d", d + 1);
    if (prefs.isKey(k)) prefs.getString(k, door_code[d], sizeof(door_code[d]));
    snprintf(k, sizeof(k), "dl%d", d + 1);
    door_closed_low[d] = prefs.getBool(k, true);
  }
  makeMdnsName();
}

// ── WIFI ────────────────────────────────────────────────────
bool wifiConfigured() {                 // v0.3.2
  return wifi_ssid[0] && strcmp(wifi_ssid, "netwerknaam") != 0;
}

void startMdns() {                      // v0.3.2: na elke (her)verbinding
  MDNS.end();
  mdns_ok = MDNS.begin(mdns_name);
  if (mdns_ok) { MDNS.addService("http", "tcp", 80); Serial.printf("[mDNS] http://%s.local\n", mdns_name); }
}

// v0.3.6: DNS-reserve bij vast IP (zoals ROOM v3.13)
bool      static_ip_used = false;
IPAddress static_gw;
void checkStaticDns() {
  if (!static_ip_used || WiFi.status() != WL_CONNECTED) return;
  if (WiFi.dnsIP(0) == IPAddress(0, 0, 0, 0)) {
    WiFi.setDNS(static_gw, IPAddress(8, 8, 8, 8));
    Serial.println("[DNS] was 0.0.0.0 → router + 8.8.8.8");
  }
}

void startWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                 // geen modemslaap: stabieler en sneller antwoord
  WiFi.setHostname(mdns_name);
  IPAddress ip;
  if (ip.fromString(static_ip)) {
    IPAddress gw = ip; gw[3] = 1;
    WiFi.config(ip, gw, IPAddress(255, 255, 255, 0), gw, IPAddress(8, 8, 8, 8));   // v0.3.6: DNS router + 8.8.8.8
    static_ip_used = true; static_gw = gw;
  }
  if (wifiConfigured()) {
    WiFi.setAutoReconnect(true);
    WiFi.begin(wifi_ssid, wifi_pass);
    Serial.printf("[WiFi] Verbinden met %s ", wifi_ssid);
    for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print('.'); }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("\n[WiFi] Verbonden: %s (%d dBm)\n", WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
      startMdns();
      return;
    }
  }
  // Geen WiFi: eigen toegangspunt met captive portal, instellen via http://192.168.4.1/settings
  // v0.3.2: met ingestelde SSID is dit een NOOD-AP — de router wordt verder geprobeerd (checkWiFi).
  WiFi.mode(WIFI_AP_STA);
  char ap[40]; snprintf(ap, sizeof(ap), "ACCESS-%s", ctrl_name);
  WiFi.softAP(ap);
  IPAddress ap_ip(192, 168, 4, 1);
  WiFi.softAPConfig(ap_ip, ap_ip, IPAddress(255, 255, 255, 0));
  dnsServer.start(53, "*", ap_ip);
  ap_mode = true;
  if (wifiConfigured()) {
    ap_rescue = true;
    wifi_lost_since = millis();
    wifi_last_try = millis();
    Serial.printf("\n[WiFi] Router niet bereikbaar → nood-AP %s, blijft de router proberen\n", ap);
  } else {
    Serial.printf("\n[WiFi] Geen WiFi ingesteld → toegangspunt %s, http://192.168.4.1/settings\n", ap);
  }
}

// v0.3.2: elke loop() — blijft proberen (ook met nood-AP), sluit het nood-AP zodra verbonden,
//         herstart na 10 min zonder netwerk en zonder iemand op het AP.
void checkWiFi() {
  if (!wifiConfigured()) return;        // eerste instelling: niets te bewaken
  uint32_t now = millis();

  if (WiFi.status() == WL_CONNECTED) {
    { static uint32_t last_dns = 0;     // v0.3.6: elke minuut
      if (now - last_dns > 60000UL) { last_dns = now; checkStaticDns(); } }
    if (wifi_lost_since) {
      Serial.printf("[WiFi] Terug verbonden na %lu s: %s\n",
                    (unsigned long)((now - wifi_lost_since) / 1000), WiFi.localIP().toString().c_str());
      wifi_lost_since = 0;
      if (ap_rescue) {
        dnsServer.stop();
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(false);
        ap_rescue = false;
        ap_mode = false;
        Serial.println("[WiFi] Nood-AP gesloten");
      }
      startMdns();
      checkStaticDns();                 // v0.3.6
    }
    return;
  }

  // ── Niet verbonden ──
  if (!wifi_lost_since) {
    wifi_lost_since = now;
    wifi_last_try = now;
    Serial.println("[WiFi] Verbinding weg — blijft proberen");
  }
  uint32_t retry_ms = ap_rescue ? WIFI_RETRY_AP_MS : WIFI_RETRY_MS;
  if (now - wifi_last_try >= retry_ms) {
    wifi_last_try = now;
    Serial.printf("[WiFi] Opnieuw verbinden (al %lu s weg)\n", (unsigned long)((now - wifi_lost_since) / 1000));
    WiFi.disconnect(false, false);
    WiFi.begin(wifi_ssid, wifi_pass);
  }
  if (now - wifi_lost_since >= WIFI_REBOOT_MS && WiFi.softAPgetStationNum() == 0) {
    Serial.println("[WiFi] 10 min zonder netwerk → herstart");
    for (int z = 0; z < NUM_ZONES; z++) writePwm(z, 0);
    delay(100);
    ESP.restart();
  }
}

// ── PIR ─────────────────────────────────────────────────────
void readDoors();                       // hieronder

// v0.2.2: triggers per venster, zoals pushEvent()/countRecent() in ROOM
void pushTrigger(int z) {
  uint32_t now = millis(), win = (uint32_t)mov_window_s * 1000UL;
  int oldest = 0;
  for (int i = 0; i < MOV_BUF_SIZE; i++) {
    if (mov_times[z][i] == 0 || now - mov_times[z][i] > win) { mov_times[z][i] = now ? now : 1; return; }
    if (mov_times[z][i] < mov_times[z][oldest]) oldest = i;
  }
  mov_times[z][oldest] = now ? now : 1;     // buffer vol: oudste overschrijven
}

// v0.3.3: label voor het venster van m<zone>: "/10 min", "/min", "/N s"
const char* movLabel() {
  static char b[12];
  if (mov_window_s % 60 == 0) { if (mov_window_s == 60) return "/min"; snprintf(b, sizeof(b), "/%u min", mov_window_s / 60); }
  else snprintf(b, sizeof(b), "/%u s", mov_window_s);
  return b;
}

uint8_t countTriggers(int z) {
  uint32_t now = millis(), win = (uint32_t)mov_window_s * 1000UL; uint8_t c = 0;
  for (int i = 0; i < MOV_BUF_SIZE; i++) if (mov_times[z][i] && now - mov_times[z][i] <= win) c++;
  return c;
}
bool zoneUsed(int z) { return zone_code[z][0] && zone_en[z]; }
bool pirUsed(int z)  { return zoneUsed(z) && pir_en[z]; }   // v0.3.9
// v0.3.9: PIR-ingangen: met PIR geen interne pull (AM312 te zwak, v0.2.1); zonder PIR pull-down (niet zweven)
void applyPirPins() { for (int z = 0; z < NUM_ZONES; z++) pinMode(PIR_PIN[z], pir_en[z] ? INPUT : INPUT_PULLDOWN); }

void readPIRs() {                       // elke 50 ms
  static uint32_t last = 0;
  if (millis() - last < 50) return;
  last = millis();
  for (int z = 0; z < NUM_ZONES; z++) {
    bool raw = pirUsed(z) && digitalRead(PIR_PIN[z]) == HIGH;  // v0.3.9: alleen zones met PIR
    if (raw) {                                                   // v0.3.10: blijft de lijn hangen?
      if (!pir_high_since[z]) pir_high_since[z] = millis() | 1;
      else if (!pir_stuck[z] && millis() - pir_high_since[z] > PIR_STUCK_MS) {
        pir_stuck[z] = true; Serial.printf("[PIR] %s blijft hoog: genegeerd\n", zone_code[z]);
      }
    } else { pir_high_since[z] = 0; pir_stuck[z] = false; }
    bool v = raw && !pir_stuck[z];
    if (v && !pir_now[z]) { pushTrigger(z); mov_trig[z] = countTriggers(z); }   // v0.2.2
    if (v) { pir_seen[z] = true; pir_last[z] = millis(); }
    pir_now[z] = v;
  }
  readDoors();
  static uint32_t last_cnt = 0;           // v0.2.2: minstens om de seconde herberekenen (laten zakken)
  if (millis() - last_cnt >= 1000) {
    last_cnt = millis();
    for (int z = 0; z < NUM_ZONES; z++) mov_trig[z] = pirUsed(z) ? countTriggers(z) : 0;
  }
}

// ── DEURCONTACTEN ───────────────────────────────────────────
bool doorReadOpen(int d) {
  bool low = digitalRead(DOOR_PIN[d]) == LOW;
  return door_closed_low[d] ? !low : low;
}

void readDoors() {                      // samen met de PIR's, elke 50 ms; 2 gelijke lezingen = ontdenderd
  for (int d = 0; d < NUM_DOORS; d++) {
    if (!door_code[d][0]) { door_open[d] = false; continue; }
    bool o = doorReadOpen(d);
    if (o == door_open[d]) { door_raw_n[d] = 0; continue; }
    if (++door_raw_n[d] < 2) continue;
    door_raw_n[d] = 0;
    door_open[d] = o;
    if (o) { door_seen[d] = true; door_last[d] = millis(); door_count[d]++; }
    Serial.printf("[DEUR] %s %s\n", door_code[d], o ? "open" : "dicht");
  }
}

int motionRecent(int z) { return mov_trig[z]; }   // v0.2.2: triggers in het venster (m<zone>)

// ── ZONES (v0.2, standaard §2.1) ────────────────────────────
// ── LUXSENSOR TSL2561 (v0.3, datasheet TAOS/ams) ────────────
uint8_t  tsl_addr = 0;            // 0 = niet gevonden
bool     tsl_gain16 = true;       // true = 16x (donker), false = 1x (veel licht)
uint8_t  tsl_err = 0;             // fouten na elkaar
uint32_t tsl_last_try = 0, tsl_last_ok = 0;
bool     tsl_skip = false;        // eerste lezing na een versterkingswissel overslaan
uint16_t tsl_ch0 = 0, tsl_ch1 = 0;
long     lux_now = -1;            // −1 = geen geldige meting
bool     night_state = true;      // dag/nacht volgens de sensor
bool     dn_init = false;         // eerste geldige meting bepaalt meteen dag/nacht
uint32_t dn_since = 0;            // sinds wanneer de lux aan de andere kant van de band ligt (0 = niet)

bool tslWrite(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(tsl_addr); Wire.write(0x80 | reg); Wire.write(v);
  return Wire.endTransmission() == 0;
}
bool tslRead16(uint8_t reg, uint16_t& v) {
  Wire.beginTransmission(tsl_addr); Wire.write(0x80 | 0x20 | reg);       // CMD + WORD
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((int)tsl_addr, 2) != 2) return false;
  uint8_t lo = Wire.read(), hi = Wire.read();
  v = (uint16_t)hi << 8 | lo; return true;
}
bool tslSetTiming() { return tslWrite(0x01, (tsl_gain16 ? 0x10 : 0x00) | 0x02); }  // 402 ms

void tslFind() {
  tsl_last_try = millis();
  const uint8_t adr[3] = { 0x39, 0x29, 0x49 };
  for (uint8_t a : adr) {
    tsl_addr = a;
    Wire.beginTransmission(a); Wire.write(0x80 | 0x0A);
    if (Wire.endTransmission() != 0) continue;
    if (Wire.requestFrom((int)a, 1) != 1) continue;
    uint8_t id = Wire.read();
    if ((id & 0xF0) != 0x50 && (id & 0xF0) != 0x10) continue;   // TSL2561 / TSL2560
    if (tslWrite(0x00, 0x03) && tslSetTiming()) {               // aan + timing
      tsl_err = 0; tsl_skip = true;
      Serial.printf("[LUX] TSL2561 gevonden op 0x%02X (id 0x%02X)\n", a, id);
      return;
    }
  }
  tsl_addr = 0;
  Serial.println(F("[LUX] TSL2561 niet gevonden"));
}

// Lux volgens de datasheet (pakket T/FN/CL), kanalen genormaliseerd naar 16x en 402 ms
long tslLux(uint16_t c0, uint16_t c1) {
  if (c0 == 0) return 0;
  float ch0 = c0, ch1 = c1;
  if (!tsl_gain16) { ch0 *= 16.0f; ch1 *= 16.0f; }
  float r = ch1 / ch0, lux;
  if      (r <= 0.50f) lux = 0.0304f * ch0 - 0.062f * ch0 * powf(r, 1.4f);
  else if (r <= 0.61f) lux = 0.0224f * ch0 - 0.031f * ch1;
  else if (r <= 0.80f) lux = 0.0128f * ch0 - 0.0153f * ch1;
  else if (r <= 1.30f) lux = 0.00146f * ch0 - 0.00112f * ch1;
  else lux = 0;
  return lux < 0 ? 0 : lroundf(lux);
}

bool zonesLit() { for (int z = 0; z < NUM_ZONES; z++) if (out_pct[z] > 0 || fade_cur[z] > 0.5f) return true; return false; }

void updateDayNight() {           // na elke geldige meting
  uint32_t now = millis();
  long lo = (long)lux_thr - lux_hyst, hi = (long)lux_thr + lux_hyst;
  if (!dn_init) { night_state = lux_now < (long)lux_thr; dn_init = true; dn_since = 0;
                  Serial.printf("[LUX] start: %s (%ld lux)\n", night_state ? "nacht" : "dag", lux_now); return; }
  bool other = night_state ? (lux_now >= hi) : (lux_now <= lo);
  if (night_state && zonesLit()) other = false;                 // eigen lamp op de sensor: nooit naar dag
  if (!other) { dn_since = 0; return; }
  if (!dn_since) dn_since = now ? now : 1;
  uint32_t need = (uint32_t)(night_state ? day_dly_s : night_dly_s) * 1000UL;
  if (now - dn_since >= need) {
    night_state = !night_state; dn_since = 0;
    Serial.printf("[LUX] → %s (%ld lux)\n", night_state ? "nacht" : "dag", lux_now);
  }
}

void readLux() {                  // om de 2 s
  static uint32_t last = 0;
  if (!lux_en) { lux_now = -1; return; }
  if (millis() - last < 2000) return;
  last = millis();
  if (!tsl_addr) { if (millis() - tsl_last_try >= 60000UL || !tsl_last_try) tslFind(); return; }
  uint16_t c0, c1;
  if (!tslRead16(0x0C, c0) || !tslRead16(0x0E, c1)) {
    if (++tsl_err >= 3) { Serial.println(F("[LUX] 3 fouten → ontbreekt")); tsl_addr = 0; lux_now = -1; }
    return;
  }
  tsl_err = 0;
  if (tsl_skip) { tsl_skip = false; return; }                   // integratie na wissel nog niet klaar
  tsl_ch0 = c0; tsl_ch1 = c1;
  if (tsl_gain16 && (c0 > 60000 || c1 > 60000)) { tsl_gain16 = false; tslSetTiming(); tsl_skip = true; return; }
  if (!tsl_gain16 && c0 < 500) { tsl_gain16 = true; tslSetTiming(); tsl_skip = true; return; }
  lux_now = (!tsl_gain16 && (c0 >= 65535 || c1 >= 65535)) ? 40000 : tslLux(c0, c1);   // verzadigd: ±40.000
  tsl_last_ok = millis();
  updateDayNight();
}

// Bron dag/nacht: 0 = eigen sensor, −1 = geen (vaste instelling)
bool dayNightSourceOwn() { return lux_en && tsl_addr && lux_now >= 0 && millis() - tsl_last_ok < 10000UL; }

// ── v0.3.8: KLOK (Date-header) EN ZON ───────────────────────
uint32_t clk_epoch = 0, clk_ms = 0, clk_try = 0;      // UTC-tijd op millis() clk_ms; laatste poging
bool     clk_tried = false;
// "Sun, 06 Dec 2026 19:15:00 GMT" → UTC-epoch (0 = fout)
uint32_t parseHttpDate(const char* d) {
  static const char* M = "JanFebMarAprMayJunJulAugSepOctNovDec";
  int dd, yy, hh, mi, ss; char mon[4];
  if (sscanf(d, "%*3s, %d %3s %d %d:%d:%d", &dd, mon, &yy, &hh, &mi, &ss) != 6) return 0;
  const char* f = strstr(M, mon); if (!f || yy < 2024) return 0;
  int mo = (f - M) / 3 + 1;
  int y = yy - (mo <= 2), era = y / 400, yoe = y - era * 400;             // dagen sinds 1970 (Hinnant)
  int doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + dd - 1;
  int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  long days = (long)era * 146097 + doe - 719468;
  return (uint32_t)(days * 86400L + hh * 3600L + mi * 60L + ss);
}
bool clockOk() { return clk_epoch && millis() - clk_ms < 48UL * 3600000UL; }
uint32_t nowUtc() { return clk_epoch + (millis() - clk_ms) / 1000; }
void syncClock() {
  clk_try = millis(); clk_tried = true;
  if (ap_mode || WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  const char* keys[] = { "Date" };
  http.setConnectTimeout(3000); http.setTimeout(3000);
  if (!http.begin("http://www.google.com/generate_204")) return;
  http.collectHeaders(keys, 1);
  int c = http.GET();
  uint32_t e = c > 0 ? parseHttpDate(http.header("Date").c_str()) : 0;
  http.end();
  if (e) { clk_epoch = e; clk_ms = millis(); Serial.printf("[Klok] %lu (UTC)\n", (unsigned long)e); }
  else Serial.printf("[Klok] mislukt (HTTP %d)\n", c);
}
// Zonsopgang/-ondergang (NOAA, zenit 90,833°) in minuten na middernacht UTC; false = geen (pooldag/-nacht)
bool sunTimes(uint32_t epoch, int& rise, int& set) {
  const float LAT = 50.78f, LON = 3.84f, R = 0.0174533f;
  long d1970 = epoch / 86400UL;
  // dag van het jaar
  long z = d1970 + 719468, era = z / 146097, doe = z - era * 146097;
  long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  long doy0 = doe - (365 * yoe + yoe / 4 - yoe / 100);                    // dag sinds 1 maart
  long mp = (5 * doy0 + 2) / 153, mo = mp < 10 ? mp + 3 : mp - 9;
  long y = yoe + era * 400 + (mo <= 2);
  bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
  long doy = mo >= 3 ? doy0 + 60 + (leap ? 1 : 0) : doy0 - 305;         // 1 jan = 1
  float g = 2.0f * PI / (leap ? 366 : 365) * (doy - 1);
  float eqt = 229.18f * (0.000075f + 0.001868f * cosf(g) - 0.032077f * sinf(g) - 0.014615f * cosf(2 * g) - 0.040849f * sinf(2 * g));
  float decl = 0.006918f - 0.399912f * cosf(g) + 0.070257f * sinf(g) - 0.006758f * cosf(2 * g) + 0.000907f * sinf(2 * g)
             - 0.002697f * cosf(3 * g) + 0.00148f * sinf(3 * g);
  float c = cosf(90.833f * R) / (cosf(LAT * R) * cosf(decl)) - tanf(LAT * R) * tanf(decl);
  if (c < -1 || c > 1) return false;
  float ha = acosf(c) / R;
  rise = (int)lroundf(720 - 4 * (LON + ha) - eqt);
  set  = (int)lroundf(720 - 4 * (LON - ha) - eqt);
  return true;
}
bool sunNight() {
  int r, st; uint32_t e = nowUtc();
  if (!sunTimes(e, r, st)) return force_night;
  int m = (e % 86400UL) / 60;
  return m >= st + sun_marge || m < r - sun_marge;
}
// Belgische tijd voor de weergave (CET/CEST: laatste zondag maart/oktober 01:00 UTC)
int beOffsetMin(uint32_t e) {
  long d = e / 86400L, z = d + 719468, era = z / 146097, doe = z - era * 146097;
  long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, y = yoe + era * 400;
  long doy0 = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy0 + 2) / 153, mo = mp < 10 ? mp + 3 : mp - 9;
  if (mo <= 2) y++;
  auto lastSun = [](long yr, int m) -> uint32_t {       // epoch van de laatste zondag van maand m, 01:00 UTC
    long yy = yr - (m <= 2), er = yy / 400, ye = yy - er * 400;
    int dom = (m == 3 || m == 10) ? 31 : 30;
    long dy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dom - 1;
    long de = ye * 365 + ye / 4 - ye / 100 + dy, days = er * 146097 + de - 719468;
    long wd = (days + 4) % 7;                            // 0 = zondag
    return (uint32_t)((days - wd) * 86400L + 3600L);
  };
  return (e >= lastSun(y, 3) && e < lastSun(y, 10)) ? 120 : 60;
}

// ── v0.3.8: DAG/NACHT VAN EEN ANDERE ACCESS ─────────────────
uint32_t peer_ok_ms = 0, peer_try = 0; bool peer_nt = true;
void pollPeer() {
  if (!dn_peer[0] || !strcmp(dn_peer, static_ip) || ap_mode || WiFi.status() != WL_CONNECTED) return;
  if (millis() - peer_try < 60000UL && peer_try) return;
  peer_try = millis();
  HTTPClient http;
  char url[40]; snprintf(url, sizeof(url), "http://%s/json", dn_peer);
  http.setConnectTimeout(1500); http.setTimeout(1500);
  if (!http.begin(url)) return;
  if (http.GET() == 200) {
    String b = http.getString();
    const char* lb = strstr(b.c_str(), "\"lb\":");
    const char* nt = strstr(b.c_str(), "\"nt\":");
    if (lb && nt && atoi(lb + 5) == 0) { peer_nt = atoi(nt + 5) != 0; peer_ok_ms = millis(); }
  }
  http.end();
}
bool peerOk() { return peer_ok_ms && millis() - peer_ok_ms < 180000UL; }

void handleDayNightSources() {          // vanuit loop()
  if (dayNightSourceOwn()) return;      // eigen sensor werkt: niets ophalen
  pollPeer();
  uint32_t wait = clockOk() ? 6UL * 3600000UL : 300000UL;
  if (!clk_tried || millis() - clk_try >= wait) syncClock();
}

int dayNightSource() {
  if (dayNightSourceOwn()) return 0;
  if (peerOk()) return 1;
  if (clockOk()) return 2;
  return -1;
}
// v0.3.11: bron dag/nacht in woorden ("zonklok (op 08:35 · onder 16:41)", …)
void dnBronText(char* b, size_t n) {
  switch (dayNightSource()) {
    case 0: snprintf(b, n, "luxsensor"); break;
    case 1: snprintf(b, n, "ACCESS %s", dn_peer); break;
    case 2: {
      uint32_t e = nowUtc(); int off = beOffsetMin(e), r, st;
      if (sunTimes(e, r, st)) snprintf(b, n, "zonklok (op %02d:%02d &middot; onder %02d:%02d)",
                                       ((r + off) / 60) % 24, (r + off) % 60, ((st + off) / 60) % 24, (st + off) % 60);
      else snprintf(b, n, "zonklok");
      break;
    }
    default: snprintf(b, n, "vast: nacht (geen bron)"); break;
  }
}
bool isNight() {
  switch (dayNightSource()) {
    case 0:  return night_state;
    case 1:  return peer_nt;
    case 2:  return sunNight();
    default: return force_night;
  }
}

int zoneByCode(const String& c) {
  for (int z = 0; z < NUM_ZONES; z++)
    if (zone_code[z][0] && c.equalsIgnoreCase(zone_code[z])) return z;
  return -1;
}

void backToAuto(const char* why) {
  auto_mode = true;
  for (int z = 0; z < NUM_ZONES; z++) zone_manual[z] = false;   // v0.3.10: alle zones
  Serial.printf("[MODUS] AUTO (%s)\n", why);
}

void updateZones() {                    // elke 50 ms, na readPIRs()
  static uint32_t last = 0;
  if (millis() - last < 50) return;
  last = millis();
  uint32_t now = millis();
  bool any = false;                       // v0.3.10: override per zone
  for (int z = 0; z < NUM_ZONES; z++) {
    if (zone_manual[z] && (int32_t)(now - zone_ovr_until[z]) >= 0) {
      zone_manual[z] = false; Serial.printf("[MODUS] %s terug AUTO (override-tijd voorbij)\n", zone_code[z]);
    }
    if (zone_manual[z]) any = true;
  }
  auto_mode = !any;
  bool night = isNight();
  for (int z = 0; z < NUM_ZONES; z++) {
    int target = 0;
    if (zoneUsed(z)) {
      if (pir_now[z] && !zone_manual[z] && night) {          // AUTO (deze zone): beweging + nacht
        pir_lit[z] = true;
        pir_off_at[z] = now + (uint32_t)zone_burn_s[z] * 1000UL;
      } else if (pir_now[z] && pir_lit[z] && !zone_manual[z]) {   // brandt al: brandtijd verlengen
        pir_off_at[z] = now + (uint32_t)zone_burn_s[z] * 1000UL;
      }
      if (pir_lit[z] && (int32_t)(now - pir_off_at[z]) >= 0) pir_lit[z] = false;
      if (zone_manual[z])  target = zone_manual_b[z];
      else if (pir_lit[z]) target = zone_bright[z];
    } else {
      pir_lit[z] = false; zone_manual[z] = false;
    }
    if (test_pct[z] >= 0) target = test_pct[z];             // /set_test gaat voor
    if (target != out_pct[z]) setOutput(z, target);
  }
}

// ── WEB: gedeelde opmaak ────────────────────────────────────
void pageHead(AsyncResponseStream* p, const char* title, const char* active) {
  p->print(F("<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\"><title>"));
  p->print(title);
  p->print(F("</title><style>"
    "body{font-family:Arial,sans-serif;background:#fff;margin:0}"
    ".hd{display:flex;background:#ffcc00;color:#000;padding:10px 15px;font-size:18px;font-weight:bold}"
    ".hd .r{flex:1;text-align:right;font-size:14px;font-weight:normal}"
    ".nav{display:flex;flex-wrap:wrap;gap:6px;padding:8px 10px;border-bottom:3px solid #c00}"
    ".nav a{background:#369;color:#fff;padding:7px 12px;text-decoration:none;font-weight:bold;font-size:13px;border-radius:6px}"
    ".nav a.on{background:#c00}"
    ".m{padding:12px 15px;max-width:760px}"
    "h3{color:#369;margin:18px 0 6px}"
    "table{border-collapse:collapse;width:100%}td,th{padding:5px 6px;border-bottom:1px solid #ddd;font-size:14px;text-align:left}"
    "th{background:#f3f3f3}input[type=text],input[type=password],input[type=number]{width:100%;box-sizing:border-box;padding:5px}"
    ".btn{background:#369;color:#fff;padding:9px 18px;border:none;border-radius:7px;font-size:15px;cursor:pointer;margin:6px 4px 0 0}"
    ".red{background:#c00}.ok{color:#080;font-weight:bold}.bad{color:#c00;font-weight:bold}.dim{color:#888}"
    "</style></head><body><div class=\"hd\"><div>"));
  p->print(ctrl_name);
  p->print(F("<span style=\"font-size:12px;font-weight:normal;opacity:.75\"> &middot; ACCESS " ACCESS_VERSION "</span></div><div class=\"r\">"));
  p->printf("%lu s", (unsigned long)(millis() / 1000));
  p->print(F("</div></div><div class=\"nav\">"));
  const char* links[][2] = { {"/", "&#127968;"}, {"/advanced", "Technisch"}, {"/settings", "Settings"}, {"/json", "JSON"}, {"/update", "OTA"} };
  for (auto& l : links)
    p->printf("<a href=\"%s\"%s>%s</a>", l[0], strcmp(l[0], active) == 0 ? " class=\"on\"" : "", l[1]);
  p->print(F("</div><div class=\"m\">"));
}

void pageFoot(AsyncResponseStream* p) {
  p->print(F("</div></body></html>"));
}

// ── WEB: status ("/") — ververst zichzelf via /status_json ──
void handleStatus(AsyncWebServerRequest* req) {          // v0.2.4: nu op /advanced
  crumbW(CW_ADV);
  AsyncResponseStream* p = req->beginResponseStream("text/html; charset=utf-8");
  pageHead(p, "ACCESS technisch", "/advanced");
  p->print(F("<h3>Zones</h3><p>Modus: <b id=\"mo\">&hellip;</b> &middot; <span id=\"nt\"></span></p>"
             "<table><tr><th>Zone</th><th>PIR</th><th>Beweging</th><th>Licht</th></tr>"));
  for (int z = 0; z < NUM_ZONES; z++) {
    if (!zone_code[z][0]) continue;                   // vrije slots niet tonen
    p->printf("<tr><td><b>%s</b><br><span class=\"dim\">slot %d%s</span></td><td>%s &middot; IO%d: <span id=\"p%d\">&hellip;</span></td><td id=\"m%d\">&hellip;</td>"
              "<td><span class=\"dim\">%s &middot; IO%d</span><br><span id=\"b%d\">%d %%</span> <button class=\"btn\" style=\"padding:4px 10px\" onclick=\"zs(%d,1)\">Aan</button>"
              "<button class=\"btn red\" style=\"padding:4px 10px\" onclick=\"zs(%d,0)\">Uit</button><br>"
              "<input type=\"range\" min=\"1\" max=\"100\" value=\"%d\" id=\"r%d\" style=\"width:90%%\" "
              "oninput=\"document.getElementById('b%d').textContent=this.value+' %%'\" onchange=\"zs(%d,1,this.value)\"></td></tr>",
              zone_code[z], z + 1, !zone_en[z] ? " &middot; uit" : (!pir_en[z] ? " &middot; geen PIR" : ""), PIR_LOC[z], PIR_PIN[z], z, z,
              PWM_LOC[z], PWM_PIN[z], z, out_pct[z], z, z, zone_manual_b[z], z, z, z);
  }
  p->print(F("</table><h3>Deuren</h3><table><tr><th>Ingang</th><th>Deur</th><th>Toestand</th><th>Laatst open</th></tr>"));
  for (int d = 0; d < NUM_DOORS; d++)
    p->printf("<tr><td>%s &middot; IO%d</td><td><b>%s</b></td><td id=\"d%d\">&hellip;</td><td id=\"e%d\">&hellip;</td></tr>",
              DOOR_LOC[d], DOOR_PIN[d], door_code[d][0] ? door_code[d] : "(vrij)", d, d);
  p->print(F("</table><p class=\"dim\">Aan = zone manueel aan (de controller gaat naar MANUEEL); Uit = zone uit en terug naar AUTO. "
             "Dag/nacht met lux volgt in v0.3, deuren in /json in v0.5.</p>"));
  p->print(F("<h3>Luxsensor</h3><table>"));
  if (!lux_en) p->print(F("<tr><td>Status</td><td class=\"dim\">uit (in /settings)</td></tr>"));
  else if (!tsl_addr) p->print(F("<tr><td>Status</td><td class=\"bad\">TSL2561 niet gevonden (SDA IO13, SCL IO11); nieuwe poging om de minuut</td></tr>"));
  else {
    p->printf("<tr><td>Status</td><td class=\"ok\">TSL2561 op 0x%02X</td></tr>", tsl_addr);
    p->printf("<tr><td>Lux</td><td><b>%ld</b> lux &middot; kanalen %u / %u &middot; versterking %s</td></tr>",
              lux_now, tsl_ch0, tsl_ch1, tsl_gain16 ? "16x" : "1x");
  }
  {
    long lo = (long)lux_thr - lux_hyst, hi = (long)lux_thr + lux_hyst;
    char t[96]; dnBronText(t, sizeof(t));          // v0.3.11
    p->printf("<tr><td>Dag/nacht</td><td><b>%s</b> &middot; bron: %s &middot; (sensor: nacht &le; %ld lux, dag &ge; %ld lux)</td></tr>",
              isNight() ? "nacht" : "dag", t, lo, hi);
    if (clockOk()) {                    // v0.3.8: klok en zon (Belgische tijd)
      uint32_t e = nowUtc(); int off = beOffsetMin(e), r, st;
      int m = (int)((e % 86400UL) / 60 + off) % 1440;
      if (sunTimes(e, r, st))
        p->printf("<tr><td>Klok &middot; zon</td><td>%02d:%02d &middot; op %02d:%02d &middot; onder %02d:%02d</td></tr>",
                  m / 60, m % 60, ((r + off) / 60) % 24, (r + off) % 60, ((st + off) / 60) % 24, (st + off) % 60);
    } else p->print(F("<tr><td>Klok</td><td class=\"dim\">nog niet gezet</td></tr>"));
    if (dn_peer[0]) p->printf("<tr><td>ACCESS %s</td><td>%s</td></tr>", dn_peer,
                              peerOk() ? (peer_nt ? "nacht" : "dag") : "geen sensor of onbereikbaar");
    if (dayNightSource() == 0 && dn_since)
      p->printf("<tr><td>Wissel</td><td>naar %s over %lu s, als het zo blijft</td></tr>", night_state ? "dag" : "nacht",
                (unsigned long)(((night_state ? day_dly_s : night_dly_s) * 1000UL - (millis() - dn_since)) / 1000));
  }
  p->print(F("</table><h3>Netwerk</h3><table>"));
  p->printf("<tr><td>IP</td><td>%s</td></tr><tr><td>Naam</td><td>%s</td></tr><tr><td>WiFi</td><td id=\"w\">%d dBm</td></tr>",
            ap_mode ? (ap_rescue ? "192.168.4.1 (nood-AP, router wordt geprobeerd)" : "192.168.4.1 (toegangspunt)") : WiFi.localIP().toString().c_str(),
            mdns_ok ? (String(mdns_name) + ".local").c_str() : "&mdash;", (int)WiFi.RSSI());
  p->print(F("</table><script>var CODES=["));
  for (int z = 0; z < NUM_ZONES; z++) p->printf("%s'%s'", z ? "," : "", zone_code[z]);
  p->printf("];var WL='%s';", movLabel());
  p->print(F(
    "function ago(s){return s<0?'<span class=\"dim\">nog niet</span>':(s<120?s+' s':Math.round(s/60)+' min')+' geleden';}"
    "function zs(i,v,b){var c=CODES[i];fetch('/set_zone?z='+c+'&v='+v+(b?'&b='+b:'')).then(upd);}"
    "function upd(){fetch('/status_json').then(r=>r.json()).then(d=>{"
      "document.getElementById('mo').innerHTML=d.au?'AUTO':'<span class=\"bad\">MANUEEL</span> (nog '+Math.ceil(d.ov/60)+' min)';"
      "document.getElementById('nt').textContent=(d.nt?'nacht':'dag')+' (vast, tot v0.3)';"
      "d.z.forEach((z,i)=>{if(!document.getElementById('p'+i))return;"
        "document.getElementById('p'+i).innerHTML=z.st?'<span class=\"bad\">blijft hoog</span>':(z.p?'<span class=\"ok\">beweging</span>':'rust');"
        "document.getElementById('m'+i).innerHTML='<span style=\"display:inline-block;width:10px;height:10px;border-radius:5px;background:'+(z.n?'#c00':'#bbb')+'\"></span> <b>'+z.n+WL+'</b> &middot; laatste '+ago(z.a);"
        "document.getElementById('b'+i).innerHTML=z.l+' %'+(z.m?' <span class=\"bad\">manueel</span>':(z.k?' <span class=\"ok\">PIR</span>':''))+(z.t?' <span class=\"bad\">TEST</span>':'');"
      "});"
      "d.d.forEach((x,i)=>{"
        "document.getElementById('d'+i).innerHTML=x.c?(x.o?'<span class=\"bad\">OPEN</span>':'<span class=\"ok\">dicht</span>'):'<span class=\"dim\">niet gebruikt</span>';"
        "document.getElementById('e'+i).innerHTML=x.c?ago(x.a)+(x.n?' &middot; '+x.n+'&times;':''):'';"
      "});"
      "document.getElementById('w').textContent=d.w+' dBm';"
    "}).catch(()=>{});}"
    "upd();setInterval(upd,2000);</script>"));
  pageFoot(p);
  req->send(p);
}

// v0.2.4: landingspagina "/" (landing.h)
void handleLanding(AsyncWebServerRequest* req) {
  crumbW(CW_HOME);
  AsyncResponseStream* p = req->beginResponseStream("text/html; charset=utf-8");
  p->print(FPSTR(LANDING_KOP));
  p->print(ctrl_name);
  p->print(FPSTR(LANDING_MIDDEN));
  p->print(F("<script>var CFG={ver:\"ACCESS " ACCESS_VERSION "\",codes:["));
  for (int z = 0; z < NUM_ZONES; z++) p->printf("%s\"%s\"", z ? "," : "", zoneUsed(z) ? zone_code[z] : "");
  p->print(F("],deuren:["));
  for (int d = 0; d < NUM_DOORS; d++) p->printf("%s\"%s\"", d ? "," : "", door_code[d]);
  p->printf("],wl:\"%s\"};</script>", movLabel());   // v0.3.3: label venster
  p->print(FPSTR(LANDING_SCRIPT));
  req->send(p);
}

// Gegevens voor de status- en landingspagina (geen contract: kan wijzigen)
void handleStatusJson(AsyncWebServerRequest* req) {
  char b[700];
  int n = snprintf(b, sizeof(b), "{\"z\":[");
  for (int z = 0; z < NUM_ZONES; z++)
    n += snprintf(b + n, sizeof(b) - n, "%s{\"p\":%d,\"a\":%ld,\"n\":%lu,\"l\":%d,\"m\":%d,\"k\":%d,\"t\":%d,\"st\":%d}", z ? "," : "",
                  pir_now[z] ? 1 : 0, pir_seen[z] ? (long)((millis() - pir_last[z]) / 1000) : -1L,
                  (unsigned long)mov_trig[z], out_pct[z], zone_manual[z] ? 1 : 0, pir_lit[z] ? 1 : 0,
                  test_pct[z] >= 0 ? 1 : 0, pir_stuck[z] ? 1 : 0);
  n += snprintf(b + n, sizeof(b) - n, "],\"d\":[");
  for (int d = 0; d < NUM_DOORS; d++)
    n += snprintf(b + n, sizeof(b) - n, "%s{\"c\":%d,\"o\":%d,\"a\":%ld,\"n\":%lu}", d ? "," : "",
                  door_code[d][0] ? 1 : 0, door_open[d] ? 1 : 0,
                  door_seen[d] ? (long)((millis() - door_last[d]) / 1000) : -1L, (unsigned long)door_count[d]);
  long ov = 0;                          // v0.3.10: langste resterende override van de zones
  for (int z = 0; z < NUM_ZONES; z++) if (zone_manual[z]) { long r = (long)((int32_t)(zone_ovr_until[z] - millis()) / 1000); if (r > ov) ov = r; }
  snprintf(b + n, sizeof(b) - n, "],\"w\":%d,\"au\":%d,\"ov\":%ld,\"nt\":%d,\"lux\":%ld,\"lb\":%d}", (int)WiFi.RSSI(),
           auto_mode ? 1 : 0, ov < 0 ? 0 : ov, isNight() ? 1 : 0, dayNightSource() == 0 ? lux_now : -1L, dayNightSource());
  req->send(200, "application/json", b);
}

// ── WEB: /json (ACCESS_STANDAARD §3.1) ──────────────────────
// v0.3.5: /json opbouwen (ook voor het logblad). Met log=true komen "ctrl" en "ver" vooraan (alleen naar Sheets).
int buildJson(char* b, size_t sz, bool log) {
  int n = log ? snprintf(b, sz, "{\"ctrl\":\"%s\",\"ver\":\"%s\",\"a\":%lu", ctrl_name, ACCESS_VERSION, (unsigned long)(millis() / 1000))
              : snprintf(b, sz, "{\"a\":%lu", (unsigned long)(millis() / 1000));
  for (int z = 0; z < NUM_ZONES; z++) {             // alleen zones met een code (§3.1)
    if (!zone_code[z][0]) continue;
    char lc[4]; strlcpy(lc, zone_code[z], sizeof(lc));
    for (char* c = lc; *c; c++) if (*c >= 'A' && *c <= 'Z') *c += 'a' - 'A';
    n += snprintf(b + n, sz - n, ",\"m%s\":%d,\"l%s\":%d", lc, motionRecent(z), lc, out_pct[z]);
  }
  uint32_t heap = ESP.getFreeHeap(), total = ESP.getHeapSize();
  n += snprintf(b + n, sz - n,
    ",\"au\":%d,\"lux\":%ld,\"nt\":%d,\"lb\":%d,\"ac\":%d,\"ad\":%u,\"ae\":%u,\"af\":%u}",
    auto_mode ? 1 : 0, dayNightSource() == 0 ? lux_now : -1L, isNight() ? 1 : 0, dayNightSource(), (int)WiFi.RSSI(), total ? (unsigned)(heap * 100UL / total) : 0,
    (unsigned)(ESP.getMaxAllocHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024));   // v0.3.7: KB, zoals ROOM
  return n;
}

void handleJson(AsyncWebServerRequest* req) {
  crumbW(CW_JSON);
  char b[420];
  buildJson(b, sizeof(b), false);
  req->send(200, "application/json", b);
}

// ── GOOGLE SHEETS (v0.3.5, zoals Vakantiehuizen postToGoogleSheets) ──
uint32_t sheets_last = 0;         // millis() van de laatste poging (start: opstart)
int      sheets_code = 0;         // laatste HTTP-code (0 = nog niet gepost, <0 = verbindingsfout)
uint32_t sheets_ms   = 0;         // duur van de laatste post
uint32_t sheets_ok   = 0, sheets_fail = 0;
char     sheets_err[64] = "";     // v0.3.6: reden van de laatste fout ("" = geen)

void postToSheets() {
  sheets_last = millis();
  if (!gas_url[0] || ap_mode || WiFi.status() != WL_CONNECTED) return;
  crumbL(CL_POST);
  char body[480];
  buildJson(body, sizeof(body), true);
  // v0.3.6: eerst de naam opzoeken, zodat de diagnose DNS en verbinding uit elkaar houdt
  char host[64] = "";
  const char* h = strstr(gas_url, "://"); h = h ? h + 3 : gas_url;
  size_t hl = strcspn(h, "/:"); if (hl >= sizeof(host)) hl = sizeof(host) - 1;
  memcpy(host, h, hl); host[hl] = 0;
  IPAddress addr;
  uint32_t t0 = millis();
  if (!host[0] || !WiFi.hostByName(host, addr)) {
    sheets_code = -100; sheets_fail++; sheets_ms = millis() - t0;
    snprintf(sheets_err, sizeof(sheets_err), "DNS: %s niet gevonden", host[0] ? host : "(geen host)");
    Serial.printf("[Sheets] %s\n", sheets_err);
    return;
  }
  WiFiClientSecure client;
  client.setInsecure();                                    // Google-certificaat niet vastpinnen (zoals Vakantiehuizen)
  HTTPClient http;
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS); // Apps Script verwerkt de POST en antwoordt 302
  http.setConnectTimeout(4000);                            // v0.3.6: verbinden max. 4 s
  http.setTimeout(5000);
  if (!http.begin(client, gas_url)) { sheets_code = -1; sheets_fail++; strlcpy(sheets_err, "ongeldige URL", sizeof(sheets_err)); Serial.println("[Sheets] ongeldige URL"); return; }
  http.addHeader("Content-Type", "application/json");
  sheets_code = http.POST((uint8_t*)body, strlen(body));
  http.end();
  sheets_ms = millis() - t0;
  if (sheets_code == 200 || sheets_code == 302 || sheets_code == 303) { sheets_ok++; sheets_err[0] = 0; }
  else {
    sheets_fail++;
    if (sheets_code < 0) snprintf(sheets_err, sizeof(sheets_err), "verbinding: %s", HTTPClient::errorToString(sheets_code).c_str());
    else snprintf(sheets_err, sizeof(sheets_err), "antwoord HTTP %d", sheets_code);
  }
  Serial.printf("[Sheets] POST -> HTTP %d (%lu ms, %lu fouten)\n", sheets_code, (unsigned long)sheets_ms, (unsigned long)sheets_fail);
}

void handleSheets() {   // vanuit loop()
  if (millis() - sheets_last >= (uint32_t)log_min * 60000UL) postToSheets();
}

// ── WEB: /settings ──────────────────────────────────────────
// ── v0.3.11: CONFIGBESTAND (zoals ROOM v3.12 / Vakantiehuizen v1.16–1.17) ──
// Labels in de volgorde van /settings. Sleutel op '*' = reeks (sleutel + 1..4, label met %d).
// kind: 's' gewoon, 'x' geheim (***). rt (terugzetten): 'b' bool, 'S' ushort, 'c' uchar, 'C' char, 's' tekst, '-' niet.
struct CfgLabel { const char* key; const char* label; char kind; char rt; };
const CfgLabel CFG_LABELS[] = {
  {"name",    "Naam van de controller", 's', 's'},
  {"ssid",    "WiFi SSID", 's', '-'},
  {"pass",    "WiFi wachtwoord", 'x', '-'},
  {"ip",      "Vast IP", 's', 's'},
  {"pwm_hz",  "PWM-frequentie (Hz)", 's', 'S'},
  {"pol*",    "Slot %d: uitgang actief laag (1 = ja)", 's', 'b'},
  {"zc*",     "Slot %d: zonecode", 's', 's'},
  {"ze*",     "Slot %d: zone aan (1) / uit (0)", 's', 'b'},
  {"zp*",     "Slot %d: PIR aangesloten (1 = ja)", 's', 'b'},
  {"zb*",     "Slot %d: helderheid (%%)", 's', 'c'},
  {"zt*",     "Slot %d: brandtijd (s)", 's', 'S'},
  {"fade_s",  "Dimtijd (s)", 's', 'c'},
  {"ov_min",  "Override-tijd (min)", 's', 'S'},
  {"gas_url", "Google Script-URL", 's', 's'},
  {"log_min", "Loginterval (min)", 's', 'c'},
  {"lux_en",  "Luxsensor gebruiken (1 = ja)", 's', 'b'},
  {"lux_thr", "Lichtdrempel (lux)", 's', 'S'},
  {"lux_hy",  "Lichtdrempel: marge (lux)", 's', 'S'},
  {"nt_dly",  "Vertraging naar nacht (s)", 's', 'S'},
  {"dg_dly",  "Vertraging naar dag (s)", 's', 'S'},
  {"dn_peer", "Dag/nacht van (IP)", 's', 's'},
  {"sun_m",   "Zonklok: marge (min)", 's', 'C'},
  {"dc*",     "Deuringang %d: deurcode", 's', 's'},
  {"dl*",     "Deuringang %d: contact gesloten = dicht (1)", 's', 'b'},
};
const int CFG_LABELS_N = sizeof(CFG_LABELS) / sizeof(CFG_LABELS[0]);

void cfgPrintJsonStr(AsyncResponseStream* p, const char* v) {
  p->print('"');
  for (const char* c = v; *c; c++) {
    if (*c == '"' || *c == '\\') { p->print('\\'); p->print(*c); }
    else if ((uint8_t)*c < 0x20) p->printf("\\u%04x", (uint8_t)*c);
    else p->print(*c);
  }
  p->print('"');
}

void cfgPrintEntry(AsyncResponseStream* p, nvs_handle_t h, const char* key, nvs_type_t type, const char* label, char kind, bool& first) {
  p->print(first ? "\n    " : ",\n    ");
  first = false;
  cfgPrintJsonStr(p, key);
  p->print(": { \"label\": "); cfgPrintJsonStr(p, label); p->print(", \"value\": ");
  switch (type) {
    case NVS_TYPE_U8:  { uint8_t v = 0;  nvs_get_u8(h, key, &v);  p->printf("%u", (unsigned)v); break; }
    case NVS_TYPE_I8:  { int8_t v = 0;   nvs_get_i8(h, key, &v);  p->printf("%d", (int)v); break; }
    case NVS_TYPE_U16: { uint16_t v = 0; nvs_get_u16(h, key, &v); p->printf("%u", (unsigned)v); break; }
    case NVS_TYPE_I16: { int16_t v = 0;  nvs_get_i16(h, key, &v); p->printf("%d", (int)v); break; }
    case NVS_TYPE_U32: { uint32_t v = 0; nvs_get_u32(h, key, &v); p->printf("%lu", (unsigned long)v); break; }
    case NVS_TYPE_I32: { int32_t v = 0;  nvs_get_i32(h, key, &v); p->printf("%ld", (long)v); break; }
    case NVS_TYPE_STR: {
      size_t len = 0;
      if (nvs_get_str(h, key, NULL, &len) != ESP_OK || len == 0 || len > 512) { p->print("\"\""); break; }
      char* buf = (char*)malloc(len);
      if (!buf) { p->print("null"); break; }
      nvs_get_str(h, key, buf, &len);
      if (kind == 'x') p->print(buf[0] ? "\"***\"" : "\"\""); else cfgPrintJsonStr(p, buf);
      free(buf);
      break;
    }
    default: p->print("null"); break;
  }
  p->print(" }");
}

void handleConfigExport(AsyncWebServerRequest* req) {
  crumbW(CW_OTHER);
  char date[11] = "";                                       // datum van de browser (?d=JJJJ-MM-DD)
  if (req->hasParam("d")) {
    String d = req->getParam("d")->value(); int n = 0;
    for (unsigned i = 0; i < d.length() && n < 10; i++) { char c = d[i]; if ((c >= '0' && c <= '9') || c == '-') date[n++] = c; }
    date[n] = 0;
  }
  const int MAXK = 80;
  struct K { char key[16]; nvs_type_t type; bool done; };
  K* keys = (K*)malloc(sizeof(K) * MAXK);
  if (!keys) { req->send(500, "text/plain", "geen geheugen"); return; }
  int nk = 0;
  nvs_iterator_t it = NULL;
  esp_err_t res = nvs_entry_find(NVS_DEFAULT_PART_NAME, "access-cfg", NVS_TYPE_ANY, &it);
  while (res == ESP_OK && nk < MAXK) {
    nvs_entry_info_t info; nvs_entry_info(it, &info);
    strlcpy(keys[nk].key, info.key, sizeof(keys[nk].key)); keys[nk].type = info.type; keys[nk].done = false; nk++;
    res = nvs_entry_next(&it);
  }
  nvs_release_iterator(it);
  nvs_handle_t h;
  if (nvs_open("access-cfg", NVS_READONLY, &h) != ESP_OK) { free(keys); req->send(500, "text/plain", "NVS niet leesbaar"); return; }
  AsyncResponseStream* p = req->beginResponseStream("application/json");
  if (req->hasParam("dl")) {
    char fn[80], rn[24]; int n = 0;
    for (const char* c = ctrl_name; *c && n < 20; c++) if (isalnum((uint8_t)*c) || *c == '-' || *c == '_') rn[n++] = *c;
    rn[n] = 0;
    snprintf(fn, sizeof(fn), "attachment; filename=\"%s_config%s%s.json\"", rn[0] ? rn : "access", date[0] ? "_" : "", date);
    p->addHeader("Content-Disposition", fn);
  }
  p->print("{\n  \"controller\": "); cfgPrintJsonStr(p, ctrl_name);
  p->print(",\n  \"version\": \"ACCESS " ACCESS_VERSION "\"");
  p->print(",\n  \"date\": "); cfgPrintJsonStr(p, date);
  p->print(",\n  \"mac\": "); cfgPrintJsonStr(p, WiFi.macAddress().c_str());
  p->printf(",\n  \"ip\": \"%s\"", WiFi.localIP().toString().c_str());
  p->print(",\n  \"nvs\": {");
  bool first = true;
  char kbuf[16], lbuf[72];
  for (int t = 0; t < CFG_LABELS_N; t++) {
    const CfgLabel& L = CFG_LABELS[t];
    size_t kl = strlen(L.key);
    if (kl && L.key[kl - 1] == '*') {
      for (int idx = 1; idx <= 8; idx++) {
        snprintf(kbuf, sizeof(kbuf), "%.*s%d", (int)(kl - 1), L.key, idx);
        for (int i = 0; i < nk; i++) if (!keys[i].done && !strcmp(keys[i].key, kbuf)) {
          snprintf(lbuf, sizeof(lbuf), L.label, idx);
          cfgPrintEntry(p, h, kbuf, keys[i].type, lbuf, L.kind, first); keys[i].done = true;
        }
      }
    } else {
      for (int i = 0; i < nk; i++) if (!keys[i].done && !strcmp(keys[i].key, L.key)) {
        cfgPrintEntry(p, h, L.key, keys[i].type, L.label, L.kind, first); keys[i].done = true;
      }
    }
  }
  for (int i = 0; i < nk; i++) if (!keys[i].done) cfgPrintEntry(p, h, keys[i].key, keys[i].type, "(geen label)", 's', first);
  p->print("\n  }\n}\n");
  nvs_close(h);
  free(keys);
  req->send(p);
}

int cfgFindLabel(const char* key) {
  for (int t = 0; t < CFG_LABELS_N; t++) {
    const char* k = CFG_LABELS[t].key; size_t kl = strlen(k);
    if (kl && k[kl - 1] == '*') {
      if (strncmp(key, k, kl - 1)) continue;
      const char* d = key + kl - 1;
      if (!*d) continue;
      bool digits = true;
      for (; *d; d++) if (*d < '0' || *d > '9') { digits = false; break; }
      if (digits) return t;
    } else if (!strcmp(key, k)) return t;
  }
  return -1;
}

// POST /config_restore, veld "cfg" = regels "sleutel<TAB>waarde" (de browser zet het JSON-bestand om)
void handleConfigRestore(AsyncWebServerRequest* req) {
  crumbW(CW_SAVE);
  if (!req->hasParam("cfg", true)) { req->send(400, "text/plain", "Geen gegevens ontvangen."); return; }
  String cfg = req->getParam("cfg", true)->value();
  int ok = 0, skipped = 0; String skip;
  int pos = 0;
  while (pos < (int)cfg.length()) {
    int nl = cfg.indexOf('\n', pos); if (nl < 0) nl = cfg.length();
    String line = cfg.substring(pos, nl); pos = nl + 1;
    line.replace("\r", "");
    int tab = line.indexOf('\t'); if (tab <= 0) continue;
    String key = line.substring(0, tab), val = line.substring(tab + 1);
    int t = (key.length() <= 15) ? cfgFindLabel(key.c_str()) : -1;
    char rt = (t >= 0) ? CFG_LABELS[t].rt : '-';
    if (rt != '-' && val != "***") {
      switch (rt) {
        case 'b': prefs.putBool(key.c_str(), val.toInt() != 0 || val == "true"); break;
        case 'S': prefs.putUShort(key.c_str(), (uint16_t)constrain(val.toInt(), 0, 65535)); break;
        case 'c': prefs.putUChar(key.c_str(), (uint8_t)constrain(val.toInt(), 0, 255)); break;
        case 'C': prefs.putChar(key.c_str(), (int8_t)constrain(val.toInt(), -128, 127)); break;
        default:  prefs.putString(key.c_str(), val); break;
      }
      ok++;
    } else { skipped++; if (skip.length() < 200) { skip += skip.length() ? ", " : ""; skip += key; } }
  }
  Serial.printf("[CONFIG] %d instellingen teruggezet, %d overgeslagen\n", ok, skipped);
  char msg[320];
  snprintf(msg, sizeof(msg), "%d instellingen teruggezet. Niet teruggezet (%d): %s. De controller herstart nu.", ok, skipped, skip.length() ? skip.c_str() : "-");
  req->send(200, "text/plain", msg);
  if (ok > 0) { restart_requested = true; restart_at = millis() + 3000; }   // herstart vanuit loop()
}

void handleSettings(AsyncWebServerRequest* req) {
  crumbW(CW_SETTINGS);
  AsyncResponseStream* p = req->beginResponseStream("text/html; charset=utf-8");
  pageHead(p, "Settings", "/settings");
  p->print(F("<form action=\"/save_settings\" method=\"GET\"><h3>Controller en netwerk</h3><table>"));
  p->printf("<tr><td>Naam</td><td><input type=\"text\" name=\"name\" maxlength=\"23\" value=\"%s\"></td></tr>", ctrl_name);
  p->printf("<tr><td>WiFi-netwerk</td><td><input type=\"text\" name=\"ssid\" maxlength=\"32\" value=\"%s\"></td></tr>", wifi_ssid);
  p->print(F("<tr><td>WiFi-paswoord</td><td><input type=\"password\" name=\"pass\" maxlength=\"64\" placeholder=\"(ongewijzigd)\"></td></tr>"));
  p->printf("<tr><td>Vast IP</td><td><input type=\"text\" name=\"ip\" maxlength=\"15\" value=\"%s\"></td></tr>", static_ip);
  p->print(F("<tr><td colspan=\"2\" class=\"dim\" style=\"background:#fffbe6\">"
             "<b>Vaste adressen</b> (één sketch voor alle ACCESS-controllers; naam en IP altijd samen aanpassen, nooit twee keer hetzelfde IP):<br>"
             "ACCESS1 &middot; <b>192.168.0.82</b> &middot; BURO &middot; zones D, W4, S &middot; deuren SD, VD<br>"
             "ACCESS2 &middot; <b>192.168.0.83</b> &middot; B&amp;B &middot; zones W1, N1<br>"
             "ACCESS3 &middot; <b>192.168.0.84</b> &middot; B&amp;B &middot; zones N2, E &middot; deuren AD, BD</td></tr>"));
  p->print(F("</table><h3>Uitgangen</h3><table>"));
  p->printf("<tr><td>PWM-frequentie (Hz)</td><td><input type=\"number\" name=\"hz\" min=\"100\" max=\"20000\" value=\"%u\"></td></tr>", pwm_freq);
  for (int z = 0; z < NUM_ZONES; z++)
    p->printf("<tr><td>Slot %d<br><span class=\"dim\">PIR %s &middot; IO%d<br>licht %s &middot; IO%d</span></td><td>zonecode <input type=\"text\" name=\"zc%d\" maxlength=\"3\" value=\"%s\" "
              "style=\"width:4em\" placeholder=\"vrij\"> &middot; licht aan bij "
              "<label><input type=\"radio\" name=\"pol%d\" value=\"1\"%s> 0 V</label> "
              "<label><input type=\"radio\" name=\"pol%d\" value=\"0\"%s> 3,3 V</label><br>"
              "zone <select name=\"ze%d\"><option value=\"1\"%s>aan</option><option value=\"0\"%s>uit</option></select> &middot; "
              "PIR <select name=\"zp%d\"><option value=\"1\"%s>ja</option><option value=\"0\"%s>nee</option></select> &middot; "
              "helderheid <input type=\"number\" name=\"zb%d\" min=\"1\" max=\"100\" value=\"%u\" style=\"width:4.5em\"> %% &middot; "
              "brandtijd <input type=\"number\" name=\"zt%d\" min=\"5\" max=\"3600\" value=\"%u\" style=\"width:5em\"> s</td></tr>",
              z + 1, PIR_LOC[z], PIR_PIN[z], PWM_LOC[z], PWM_PIN[z], z + 1, zone_code[z],
              z + 1, active_low[z] ? " checked" : "", z + 1, active_low[z] ? "" : " checked",
              z + 1, zone_en[z] ? " selected" : "", zone_en[z] ? "" : " selected",
              z + 1, pir_en[z] ? " selected" : "", pir_en[z] ? "" : " selected",
              z + 1, zone_bright[z], z + 1, zone_burn_s[z]);
  p->print(F("<tr><td colspan=\"2\" class=\"dim\">Zonecode = de naam van de zone overal (ACCESS1: D, W4, S; ACCESS2: W1, N1; ACCESS3: N2, E). Leeg = slot niet gebruikt.</td></tr>"));
  p->printf("<tr><td>Dimtijd (zacht aan en uit)</td><td><input type=\"number\" name=\"fd\" min=\"0\" max=\"10\" value=\"%u\" style=\"width:5em\"> s <span class=\"dim\">(0 = direct)</span></td></tr>", fade_s);
  p->printf("<tr><td>Override-tijd (MANUEEL → AUTO)</td><td><input type=\"number\" name=\"ov\" min=\"1\" max=\"240\" value=\"%u\" style=\"width:5em\"> min</td></tr>", override_min);
  p->print(F("</table><h3>Google Sheets</h3><table>"));   // v0.3.5
  p->printf("<tr><td>Google Script-URL</td><td><input type=\"text\" name=\"gu\" maxlength=\"199\" value=\"%s\" placeholder=\"leeg = niet loggen\"></td></tr>", gas_url);
  p->printf("<tr><td>Loginterval</td><td><input type=\"number\" name=\"li\" min=\"1\" max=\"60\" value=\"%u\" style=\"width:5em\"> min "
            "<span class=\"dim\">(= ook het venster voor beweging m&lt;zone&gt;)</span></td></tr>", log_min);
  p->print(F("<tr><td colspan=\"2\" class=\"dim\">Eén Apps Script voor ACCESS1–3 (sheet \"*S-ACCESS_Log\"): op elke controller dezelfde URL.</td></tr>"));
  p->print(F("</table><h3>Dag en nacht</h3><table>"));
  p->printf("<tr><td>Luxsensor (TSL2561)</td><td><select name=\"le\"><option value=\"1\"%s>gebruiken</option><option value=\"0\"%s>uit</option></select></td></tr>",
            lux_en ? " selected" : "", lux_en ? "" : " selected");
  p->printf("<tr><td>Lichtdrempel</td><td><input type=\"number\" name=\"lt\" min=\"1\" max=\"10000\" value=\"%u\" style=\"width:6em\"> lux "
            "&plusmn; <input type=\"number\" name=\"lh\" min=\"0\" max=\"5000\" value=\"%u\" style=\"width:5em\"> lux</td></tr>", lux_thr, lux_hyst);
  p->printf("<tr><td>Vertraging</td><td>naar nacht <input type=\"number\" name=\"nd\" min=\"0\" max=\"3600\" value=\"%u\" style=\"width:5em\"> s &middot; "
            "naar dag <input type=\"number\" name=\"dd\" min=\"0\" max=\"3600\" value=\"%u\" style=\"width:5em\"> s</td></tr>", night_dly_s, day_dly_s);
  p->printf("<tr><td>Dag/nacht van</td><td><input type=\"text\" name=\"dp\" maxlength=\"15\" value=\"%s\" style=\"width:9em\" placeholder=\"leeg = niet\"> "
            "<span class=\"dim\">(ACCESS met sensor)</span></td></tr>", dn_peer);   // v0.3.8
  p->printf("<tr><td>Zon: marge</td><td><input type=\"number\" name=\"sm\" min=\"-60\" max=\"60\" value=\"%d\" style=\"width:5em\"> min "
            "<span class=\"dim\">(+ = later nacht)</span></td></tr>", sun_marge);
  { char t[96]; dnBronText(t, sizeof(t));          // v0.3.11
    p->printf("<tr><td>Bron nu</td><td><b>%s</b> &middot; %s</td></tr>", t, isNight() ? "nacht" : "dag"); }
  p->print(F("<tr><td colspan=\"2\" class=\"dim\">De controller neemt de eerste bron die werkt: 1 luxsensor &middot; 2 ACCESS uit \"Dag/nacht van\" "
             "(alleen als die zelf een werkende sensor heeft) &middot; 3 <b>zonklok</b>: berekende zonsopgang en -ondergang voor Zarlardinge, "
             "klok via internet (google.com) &middot; 4 geen bron: altijd nacht.</td></tr>"));
  p->print(F("</table><h3>Deuren (reed-contacten)</h3><table>"));
  for (int d = 0; d < NUM_DOORS; d++)
    p->printf("<tr><td>Ingang %d<br><span class=\"dim\">%s &middot; IO%d</span></td><td>deurcode <input type=\"text\" name=\"dc%d\" maxlength=\"3\" value=\"%s\" "
              "style=\"width:4em\" placeholder=\"vrij\"> &middot; contact gesloten = deur "
              "<label><input type=\"radio\" name=\"dl%d\" value=\"1\"%s> dicht</label> "
              "<label><input type=\"radio\" name=\"dl%d\" value=\"0\"%s> open</label></td></tr>",
              d + 1, DOOR_LOC[d], DOOR_PIN[d], d + 1, door_code[d],
              d + 1, door_closed_low[d] ? " checked" : "", d + 1, door_closed_low[d] ? "" : " checked");
  p->print(F("<tr><td colspan=\"2\" class=\"dim\">ACCESS1: SD, VD · ACCESS3: AD, BD · ACCESS2: leeg.</td></tr>"));
  p->print(F("</table><button class=\"btn\" type=\"submit\">Opslaan</button>"
             "<span class=\"dim\"> Bij een andere naam, WiFi, IP of frequentie herstart de controller.</span></form>"));

  // v0.3.11: configuratie bewaren en terugzetten
  p->printf("<script>var CUR=\"%s\";</script>", ctrl_name);
  p->print(F("<h3>Configuratie bewaren</h3>"
    "<p class=\"dim\">Alle instellingen met uitleg, in de volgorde van deze pagina (wachtwoord als ***). "
    "Na elke wijziging: downloaden en bewaren (repo, map bin/), voor als de controller ooit vervangen moet worden.</p>"
    "<a class=\"btn\" id=\"cfgview\" href=\"/config.json\" target=\"_blank\">Bekijken</a> "
    "<a class=\"btn\" id=\"cfgdl\" href=\"/config.json?dl=1\">Downloaden</a>"
    "<p class=\"dim\"><b>Terugzetten</b> (bv. op een nieuwe controller): kies een configbestand, controleer het voorbeeld en bevestig. "
    "WiFi-naam en -wachtwoord worden niet overschreven. Daarna herstart de controller.</p>"
    "<input type=\"file\" id=\"cfgfile\" accept=\".json,application/json\">"
    "<div id=\"cfgprev\" style=\"font-size:12px;margin-top:8px\"></div>"
    "<script>(function(){var d=new Date();var s=d.getFullYear()+'-'+('0'+(d.getMonth()+1)).slice(-2)+'-'+('0'+d.getDate()).slice(-2);"
    "document.getElementById('cfgview').href='/config.json?d='+s;document.getElementById('cfgdl').href='/config.json?dl=1&d='+s;"
    "var f=document.getElementById('cfgfile'),pv=document.getElementById('cfgprev'),lines='';"
    "function esc(t){return String(t).replace(/[&<>]/g,function(c){return{'&':'&amp;','<':'&lt;','>':'&gt;'}[c];});}"
    "f.onchange=function(){var fl=f.files[0];if(!fl)return;var rd=new FileReader();rd.onload=function(){var j;"
    "try{j=JSON.parse(rd.result);}catch(e){pv.innerHTML='<b style=\"color:#c00\">Geen geldig configbestand.</b>';return;}"
    "if(!j||!j.nvs){pv.innerHTML='<b style=\"color:#c00\">Geen geldig configbestand (geen nvs).</b>';return;}"
    "var h='',n=0;lines='';"
    "if(j.controller&&j.controller!==CUR)h+='<p style=\"color:#c60\"><b>Let op:</b> bestand van \"'+esc(j.controller)+'\", deze controller heet \"'+esc(CUR)+'\".</p>';"
    "h+='<p>Bestand: '+esc(j.controller||'?')+', firmware '+esc(j.version||'?')+', '+esc(j.date||'?')+'</p><table style=\"width:100%\">';"
    "for(var k in j.nvs){var e=j.nvs[k],v=(e&&typeof e==='object'&&'value' in e)?e.value:e;if(v===null||v===undefined)continue;"
    "var sv=String(v).replace(/[\\t\\r\\n]/g,' ');lines+=k+'\\t'+sv+'\\n';n++;"
    "h+='<tr><td>'+esc((e&&e.label)||k)+'</td><td style=\"word-break:break-all\">'+esc(sv)+'</td></tr>';}"
    "h+='</table><button type=\"button\" class=\"btn\" id=\"cfggo\">Deze '+n+' instellingen terugzetten</button>';"
    "pv.innerHTML=h;document.getElementById('cfggo').onclick=function(){if(!confirm('Instellingen overschrijven en herstarten?'))return;"
    "var b=this;b.disabled=true;b.textContent='Bezig...';"
    "fetch('/config_restore',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'cfg='+encodeURIComponent(lines)})"
    ".then(function(r){return r.text();}).then(function(t){pv.innerHTML='<p><b>'+esc(t)+'</b></p>';setTimeout(function(){location.reload();},20000);})"
    ".catch(function(){pv.innerHTML='<b style=\"color:#c00\">Terugzetten mislukt.</b>';});};};rd.readAsText(fl);};})();</script>"));

  // DIAGNOSE
  uint32_t up = millis() / 1000;
  p->print(F("<h3>Diagnose</h3><table>"));
  p->printf("<tr><td>Versie</td><td>ACCESS " ACCESS_VERSION "</td></tr>");
  p->printf("<tr><td>Laatste herstart</td><td>%s (opstart #%u)</td></tr>", resetReasonText(boot_reason), (unsigned)boot_count);
  p->printf("<tr><td>Laatste stap ervoor</td><td>%s</td></tr>", prev_step[0] ? prev_step : "<span class=\"dim\">niet gekend (stroom aan of eerste start)</span>");
  p->printf("<tr><td>Vorige herstarts</td><td>%s<br>%s<br>%s</td></tr>", hist[0], hist[1], hist[2]);
  p->printf("<tr><td>Uptime</td><td>%lu d %02lu:%02lu:%02lu</td></tr>",
            (unsigned long)(up / 86400), (unsigned long)(up / 3600 % 24), (unsigned long)(up / 60 % 60), (unsigned long)(up % 60));
  p->printf("<tr><td>Geheugen vrij / laagste / grootste blok</td><td>%u / %u / %u KB</td></tr>",
            (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024), (unsigned)(ESP.getMaxAllocHeap() / 1024));
  p->printf("<tr><td>DNS</td><td>%s &middot; %s</td></tr>", WiFi.dnsIP(0).toString().c_str(), WiFi.dnsIP(1).toString().c_str());   // v0.3.6
  p->printf("<tr><td>WiFi</td><td>%s &middot; %d dBm &middot; MAC %s</td></tr>",
            ap_mode ? (ap_rescue ? "nood-AP (router wordt geprobeerd)" : "toegangspunt") : (WiFi.status() == WL_CONNECTED ? "verbonden" : "niet verbonden"),
            (int)WiFi.RSSI(), WiFi.macAddress().c_str());
  if (!gas_url[0]) p->print(F("<tr><td>Google Sheets</td><td class=\"dim\">uit (geen Script-URL in Settings)</td></tr>"));   // v0.3.5
  else {
    uint32_t ago = (millis() - sheets_last) / 1000;
    if (sheets_code == 0) p->printf("<tr><td>Google Sheets</td><td>aan, elke %u min &middot; eerste post binnen %lu s</td></tr>", log_min, (unsigned long)((uint32_t)log_min * 60 - ago));
    else p->printf("<tr><td>Google Sheets</td><td>aan, elke %u min &middot; laatste: <span class=\"%s\">HTTP %d</span> in %lu ms, %lu s geleden &middot; %lu OK / %lu fout</td></tr>",
                   log_min, (sheets_code == 200 || sheets_code == 302 || sheets_code == 303) ? "ok" : "bad", sheets_code,
                   (unsigned long)sheets_ms, (unsigned long)ago, (unsigned long)sheets_ok, (unsigned long)sheets_fail);
    if (sheets_err[0]) p->printf("<tr><td>Sheets: laatste fout</td><td class=\"bad\">%s</td></tr>", sheets_err);   // v0.3.6
  }
  if (ota_fail_count)   // v0.3.4
    p->printf("<tr><td>OTA mislukt (sinds opstart)</td><td class=\"bad\">%u &times; &middot; laatste: %s</td></tr>", (unsigned)ota_fail_count, ota_last_fail);
  p->print(F("</table><button class=\"btn red\" onclick=\"if(confirm('Herstarten?'))location.href='/reboot'\">Herstarten</button>"));
  pageFoot(p);
  req->send(p);
}

void handleSave(AsyncWebServerRequest* req) {
  crumbW(CW_SAVE);
  bool restart = false;
  auto getStr = [&](const char* key, char* dst, size_t n, const char* nvs) {
    if (!req->hasParam(key)) return;
    String v = req->getParam(key)->value(); v.trim();
    if (!v.length() || v == dst) return;
    strlcpy(dst, v.c_str(), n); prefs.putString(nvs, dst); restart = true;
  };
  getStr("name", ctrl_name, sizeof(ctrl_name), "name");
  getStr("ssid", wifi_ssid, sizeof(wifi_ssid), "ssid");
  getStr("ip",   static_ip, sizeof(static_ip), "ip");
  if (req->hasParam("pass") && req->getParam("pass")->value().length()) {
    strlcpy(wifi_pass, req->getParam("pass")->value().c_str(), sizeof(wifi_pass));
    prefs.putString("pass", wifi_pass); restart = true;
  }
  if (req->hasParam("hz")) {
    uint16_t hz = constrain(req->getParam("hz")->value().toInt(), 100, 20000);
    if (hz != pwm_freq) { pwm_freq = hz; prefs.putUShort("pwm_hz", hz); restart = true; }
  }
  for (int z = 0; z < NUM_ZONES; z++) {
    char k[8]; snprintf(k, sizeof(k), "pol%d", z + 1);
    if (!req->hasParam(k)) continue;
    bool al = req->getParam(k)->value() == "1";
    if (al != active_low[z]) { active_low[z] = al; prefs.putBool(k, al); writePwm(z, fade_cur[z]); }
  }
  for (int z = 0; z < NUM_ZONES; z++) {             // zonecode: hoofdletters/cijfers, max 3 tekens
    char k[8]; snprintf(k, sizeof(k), "zc%d", z + 1);
    if (!req->hasParam(k)) continue;
    String v = req->getParam(k)->value(); v.trim(); v.toUpperCase();
    char c[4] = ""; size_t j = 0;
    for (size_t i = 0; i < v.length() && j < 3; i++) { char ch = v[i]; if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) c[j++] = ch; }
    c[j] = 0;
    if (strcmp(c, zone_code[z])) { strlcpy(zone_code[z], c, sizeof(zone_code[z])); prefs.putString(k, c); }
  }
  for (int z = 0; z < NUM_ZONES; z++) {             // v0.2: zone aan/uit, helderheid, brandtijd
    char k[8];
    snprintf(k, sizeof(k), "ze%d", z + 1);
    if (req->hasParam(k)) { bool v = req->getParam(k)->value() == "1"; if (v != zone_en[z]) { zone_en[z] = v; prefs.putBool(k, v); } }
    snprintf(k, sizeof(k), "zp%d", z + 1);          // v0.3.9
    if (req->hasParam(k)) { bool v = req->getParam(k)->value() == "1"; if (v != pir_en[z]) { pir_en[z] = v; prefs.putBool(k, v); pir_now[z] = false; applyPirPins(); } }
    snprintf(k, sizeof(k), "zb%d", z + 1);
    if (req->hasParam(k)) { uint8_t v = constrain(req->getParam(k)->value().toInt(), 1, 100); if (v != zone_bright[z]) { zone_bright[z] = v; prefs.putUChar(k, v); } }
    snprintf(k, sizeof(k), "zt%d", z + 1);
    if (req->hasParam(k)) { uint16_t v = constrain(req->getParam(k)->value().toInt(), 5, 3600); if (v != zone_burn_s[z]) { zone_burn_s[z] = v; prefs.putUShort(k, v); } }
  }
  if (req->hasParam("fd")) { uint8_t v = constrain(req->getParam("fd")->value().toInt(), 0, 10); if (v != fade_s) { fade_s = v; prefs.putUChar("fade_s", v); } }
  if (req->hasParam("li")) {   // v0.3.5: loginterval = bewegingsvenster
    uint8_t v = constrain(req->getParam("li")->value().toInt(), 1, 60);
    if (v != log_min) { log_min = v; mov_window_s = (uint16_t)v * 60; prefs.putUChar("log_min", v); }
  }
  if (req->hasParam("gu")) {
    String u = req->getParam("gu")->value(); u.trim();
    if (u != gas_url) { strlcpy(gas_url, u.c_str(), sizeof(gas_url)); prefs.putString("gas_url", gas_url); }
  }
  if (req->hasParam("ov")) { uint16_t v = constrain(req->getParam("ov")->value().toInt(), 1, 240); if (v != override_min) { override_min = v; prefs.putUShort("ov_min", v); } }
  if (req->hasParam("le")) { bool v = req->getParam("le")->value() == "1"; if (v != lux_en) { lux_en = v; prefs.putBool("lux_en", v); if (!v) lux_now = -1; } }
  if (req->hasParam("lt")) { uint16_t v = constrain(req->getParam("lt")->value().toInt(), 1, 10000); if (v != lux_thr) { lux_thr = v; prefs.putUShort("lux_thr", v); } }
  if (req->hasParam("lh")) { uint16_t v = constrain(req->getParam("lh")->value().toInt(), 0, 5000); if (v != lux_hyst) { lux_hyst = v; prefs.putUShort("lux_hy", v); } }
  if (req->hasParam("nd")) { uint16_t v = constrain(req->getParam("nd")->value().toInt(), 0, 3600); if (v != night_dly_s) { night_dly_s = v; prefs.putUShort("nt_dly", v); } }
  if (req->hasParam("dd")) { uint16_t v = constrain(req->getParam("dd")->value().toInt(), 0, 3600); if (v != day_dly_s) { day_dly_s = v; prefs.putUShort("dg_dly", v); } }
  if (req->hasParam("dp")) {   // v0.3.8
    String v = req->getParam("dp")->value(); v.trim();
    if (v != dn_peer) { strlcpy(dn_peer, v.c_str(), sizeof(dn_peer)); prefs.putString("dn_peer", dn_peer); peer_ok_ms = 0; }
  }
  if (req->hasParam("sm")) { int8_t v = constrain(req->getParam("sm")->value().toInt(), -60, 60); if (v != sun_marge) { sun_marge = v; prefs.putChar("sun_m", v); } }
  for (int d = 0; d < NUM_DOORS; d++) {             // deurcode + betekenis van het contact
    char k[8]; snprintf(k, sizeof(k), "dc%d", d + 1);
    if (req->hasParam(k)) {
      String v = req->getParam(k)->value(); v.trim(); v.toUpperCase();
      char c[4] = ""; size_t j = 0;
      for (size_t i = 0; i < v.length() && j < 3; i++) { char ch = v[i]; if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) c[j++] = ch; }
      c[j] = 0;
      if (strcmp(c, door_code[d])) { strlcpy(door_code[d], c, sizeof(door_code[d])); prefs.putString(k, c); }
    }
    snprintf(k, sizeof(k), "dl%d", d + 1);
    if (req->hasParam(k)) {
      bool cl = req->getParam(k)->value() == "1";
      if (cl != door_closed_low[d]) { door_closed_low[d] = cl; prefs.putBool(k, cl); }
    }
  }
  req->send(200, "text/html; charset=utf-8", restart
    ? "<meta http-equiv=\"refresh\" content=\"12;url=/settings\"><h3>Opgeslagen. De controller herstart&hellip;</h3>"
    : "<meta http-equiv=\"refresh\" content=\"1;url=/settings\"><h3>Opgeslagen.</h3>");
  if (restart) { restart_requested = true; restart_at = millis() + 1500; }
}

// ── WEB: OTA ────────────────────────────────────────────────
void handleUpdatePage(AsyncWebServerRequest* req) {   // v0.3.4: zoals ROOM v3.6.1
  crumbW(CW_OTA);
  AsyncResponseStream* p = req->beginResponseStream("text/html; charset=utf-8");
  pageHead(p, "OTA", "/update");
  p->printf("<div style=\"text-align:center\"><h3>OTA Firmware Update</h3>"
    "<p style=\"font-size:13px;color:#555\">Nu actief: <b>ACCESS %s</b> &middot; uptime %lu s</p>"
    "<input type=\"file\" id=\"otaf\" accept=\".bin\"><br><br>"
    "<button class=\"btn\" type=\"button\" id=\"otab\" onclick=\"otaUp()\">Upload</button>"
    "<div style=\"max-width:420px;height:18px;background:#eee;border-radius:9px;margin:14px auto 6px auto;overflow:hidden\">"
    "<div id=\"otafill\" style=\"height:100%%;width:0;background:#369\"></div></div>"
    "<p id=\"otamsg\" style=\"font-size:14px\">Kies een .bin-bestand (bin/ESP32_C6_ACCESS_vX.Y.Z.ino.bin uit de repo). "
    "Na een geslaagde upload herstart de controller vanzelf; deze pagina meldt wanneer hij terug is.</p>"
    "<button class=\"btn red\" onclick=\"if(confirm('Herstarten?'))location.href='/reboot'\">Reboot</button></div>",
    ACCESS_VERSION, (unsigned long)(millis() / 1000UL));
  p->print(F(R"JS(<script>
var OLDV=")JS" ACCESS_VERSION R"JS(";
function m(t){document.getElementById('otamsg').innerHTML=t;}
function otaUp(){
  var f=document.getElementById('otaf').files[0];
  if(!f){m('Kies eerst een .bin-bestand.');return;}
  document.getElementById('otab').disabled=true;
  var fd=new FormData();fd.append('update',f,f.name);
  var x=new XMLHttpRequest();
  x.upload.onprogress=function(e){if(e.lengthComputable){var p=Math.round(e.loaded*100/e.total);
    document.getElementById('otafill').style.width=p+'%';
    m('Uploaden: <b>'+p+'%</b> ('+Math.round(e.loaded/1024)+' van '+Math.round(e.total/1024)+' KB)');}};
  x.onload=function(){
    if(x.status==200&&x.responseText.indexOf('Update succesvol')>=0){m('Upload geslaagd. Controller herstart...');wacht();}
    else{document.getElementById('otab').disabled=false;m(x.responseText.replace(/<a[^>]*>.*?<\/a>/g,''));}};
  x.onerror=function(){m('Verbinding verbroken tijdens of na de upload. Even nagaan of de controller herstart...');wacht();};
  x.open('POST','/update');x.send(fd);
}
function wacht(){
  var t0=Date.now();
  var iv=setInterval(function(){
    var s=Math.round((Date.now()-t0)/1000);
    if(s>180){clearInterval(iv);m('Na 3 minuten nog geen antwoord: probeer straks <a href="/advanced">/advanced</a>.');return;}
    fetch('/ver?'+Date.now(),{cache:'no-store'}).then(function(r){return r.text();}).then(function(t){
      var p=t.split('|'),v=p[0],up=+p[1];
      if(up<s+15){clearInterval(iv);document.getElementById('otafill').style.width='100%';
        m('&#9989; <b>Terug online</b>: ACCESS '+v+' (na '+s+' s)'+(v===OLDV?' &mdash; let op: zelfde versie als voordien':'')+'. Even geduld, naar Technisch...');
        setTimeout(function(){location.href='/advanced';},3000);}
      else if(s>30){clearInterval(iv);document.getElementById('otab').disabled=false;
        m('&#10060; Controller herstartte niet en draait nog ACCESS '+v+': de update is niet gelukt. Probeer opnieuw.');}
      else m('Controller herstart... '+s+' s');
    }).catch(function(){m('Controller herstart... '+s+' s (nog geen antwoord)');});
  },2000);
}
</script>)JS"));
  pageFoot(p);
  req->send(p);
}

void setupWeb() {
  server.on("/", HTTP_GET, handleLanding);
  server.on("/advanced", HTTP_GET, handleStatus);
  server.on("/json", HTTP_GET, handleJson);
  server.on("/status_json", HTTP_GET, handleStatusJson);
  server.on("/settings", HTTP_GET, handleSettings);
  server.on("/save_settings", HTTP_GET, handleSave);
  server.on("/update", HTTP_GET, handleUpdatePage);
  // v0.3.4: "versie|uptime_s" voor de OTA-pagina (zoals ROOM)
  server.on("/config.json", HTTP_GET, handleConfigExport);          // v0.3.11
  server.on("/config_restore", HTTP_POST, handleConfigRestore);
  server.on("/ver", HTTP_GET, [](AsyncWebServerRequest* req) {
    char b[32];
    snprintf(b, sizeof(b), "%s|%lu", ACCESS_VERSION, (unsigned long)(millis() / 1000UL));
    req->send(200, "text/plain", b);
  });
  server.on("/update", HTTP_POST, [](AsyncWebServerRequest* req) {   // v0.3.4: strenge controle
    bool ok = ota_done && ota_err[0] == 0;
    if (ok) {
      req->send(200, "text/html; charset=utf-8", "<h3 style=\"color:#080\">Update succesvol!</h3><p>Herstart binnen enkele seconden&hellip;</p>");
      restart_requested = true; restart_at = millis() + 3000;   // herstart vanuit loop(); antwoord komt eerst aan
    } else {
      if (ota_err[0] == 0) strlcpy(ota_err, Update.hasError() ? Update.errorString() : "upload onvolledig", sizeof(ota_err));
      if (Update.isRunning()) Update.abort();
      strlcpy(ota_last_fail, ota_err, sizeof(ota_last_fail));
      ota_fail_count++;
      Serial.printf("[OTA] Mislukt: %s\n", ota_err);
      char b[220];
      snprintf(b, sizeof(b), "<h3 style=\"color:#c00\">Update mislukt!</h3><p>Reden: %s</p><p>De huidige firmware blijft draaien. Probeer opnieuw.</p><a href=\"/update\">Terug</a>", ota_err);
      req->send(200, "text/html; charset=utf-8", b);
    }
  }, [](AsyncWebServerRequest* req, String fn, size_t index, uint8_t* data, size_t len, bool final) {
    if (!index) {
      crumbW(CW_OTA);
      Serial.printf("[OTA] gestart: %s (%u bytes)\n", fn.c_str(), (unsigned)req->contentLength());
      ota_err[0] = 0; ota_done = false;
      if (Update.isRunning()) { Serial.println("[OTA] vorige onvolledige upload afgebroken"); Update.abort(); }
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) snprintf(ota_err, sizeof(ota_err), "start mislukt: %s", Update.errorString());
    }
    if (ota_err[0] == 0 && Update.write(data, len) != len)
      snprintf(ota_err, sizeof(ota_err), "schrijven mislukt: %s", Update.errorString());
    if (final) {
      if (ota_err[0] == 0) {
        if (Update.end(true)) { ota_done = true; Serial.printf("[OTA] klaar: %u bytes\n", (unsigned)(index + len)); }
        else snprintf(ota_err, sizeof(ota_err), "afronden mislukt: %s", Update.errorString());
      }
    }
  });
  server.on("/set_test", HTTP_GET, [](AsyncWebServerRequest* req) {   // TEST, geen contract
    crumbW(CW_TEST);
    if (!req->hasParam("z") || !req->hasParam("b")) { req->send(400, "text/plain", "z=1..4&b=0..100"); return; }
    int z = req->getParam("z")->value().toInt() - 1;
    if (z < 0 || z >= NUM_ZONES) { req->send(400, "text/plain", "z=1..4"); return; }
    int b = req->getParam("b")->value().toInt();
    test_pct[z] = b < 0 ? -1 : constrain(b, 0, 100);   // b=-1: test stoppen
    req->send(200, "text/plain", "OK");
  });
  // v0.2: bediening (contract, standaard §3.1): /set_zone?z=<zone>&v=1|0[&b=0..100]
  server.on("/set_zone", HTTP_GET, [](AsyncWebServerRequest* req) {
    crumbW(CW_ZONE);
    if (req->hasParam("auto") && req->getParam("auto")->value() == "1") {   // v0.3.10: alle zones terug AUTO
      for (int i = 0; i < NUM_ZONES; i++) test_pct[i] = -1;
      backToAuto("commando auto=1");
      req->send(200, "text/plain", "OK"); return;
    }
    if (!req->hasParam("z") || !req->hasParam("v")) { req->send(400, "text/plain", "z=<zone>&v=1|0[&b=0..100] of auto=1"); return; }
    int z = zoneByCode(req->getParam("z")->value());
    if (z < 0 || !zone_en[z]) { req->send(404, "text/plain", "zone onbekend of uit"); return; }
    for (int i = 0; i < NUM_ZONES; i++) test_pct[i] = -1;   // een echte opdracht stopt elke test
    bool aan = req->getParam("v")->value() == "1";
    uint8_t b = aan ? (req->hasParam("b") ? constrain(req->getParam("b")->value().toInt(), 0, 100) : zone_bright[z]) : 0;
    zone_manual[z] = true; zone_manual_b[z] = b;            // v0.3.10: aan én uit = manueel voor deze zone
    if (!aan) pir_lit[z] = false;
    zone_ovr_until[z] = millis() + (uint32_t)override_min * 60000UL;
    auto_mode = false;
    Serial.printf("[MODUS] MANUEEL: %s %s %u %% (%u min)\n", zone_code[z], aan ? "aan op" : "uit", b, override_min);
    req->send(200, "text/plain", "OK");
  });
  server.on("/reboot", HTTP_GET, [](AsyncWebServerRequest* req) {
    crumbW(CW_OTHER);
    req->send(200, "text/html; charset=utf-8", "<meta http-equiv=\"refresh\" content=\"12;url=/\"><h3>Herstarten&hellip;</h3>");
    restart_requested = true; restart_at = millis() + 1000;
  });
  // captive portal (toegangspunt): alles naar /settings
  server.onNotFound([](AsyncWebServerRequest* req) {
    if (ap_mode) req->redirect("http://192.168.4.1/settings");
    else req->send(404, "text/plain", "Niet gevonden");
  });
  server.begin();
}

// ── DIAGNOSE bij opstart ────────────────────────────────────
void bootDiagnose() {
  boot_reason = esp_reset_reason();
  Preferences d;
  d.begin("crash-log", false);
  boot_count = d.getUInt("boots", 0) + 1;
  d.putUInt("boots", boot_count);
  bool crumbs_ok = (crumb_magic == CRUMB_MAGIC) && (boot_reason != ESP_RST_POWERON);
  char entry[160];
  if (crumbs_ok) {
    uint8_t cl = crumb_loop < CL_COUNT ? crumb_loop : CL_NONE;
    uint8_t cw = crumb_web  < CW_COUNT ? crumb_web  : CW_NONE;
    uint32_t ago = (crumb_up_s >= crumb_web_s) ? crumb_up_s - crumb_web_s : 0;
    if (cw == CW_NONE) snprintf(prev_step, sizeof(prev_step), "loop: %s", CRUMB_LOOP_TXT[cl]);
    else snprintf(prev_step, sizeof(prev_step), "loop: %s &middot; web: %s (%lu s ervoor)",
                  CRUMB_LOOP_TXT[cl], CRUMB_WEB_TXT[cw], (unsigned long)ago);
    snprintf(entry, sizeof(entry), "#%u %s &middot; na %.1f u &middot; %s",
             (unsigned)boot_count, resetReasonText(boot_reason), crumb_up_s / 3600.0f, prev_step);
  } else {
    snprintf(entry, sizeof(entry), "#%u %s", (unsigned)boot_count, resetReasonText(boot_reason));
  }
  String h1 = d.getString("h1", ""), h2 = d.getString("h2", "");
  d.putString("h3", h2); d.putString("h2", h1); d.putString("h1", entry);
  strlcpy(hist[0], entry, sizeof(hist[0]));
  strlcpy(hist[1], h1.c_str(), sizeof(hist[1]));
  strlcpy(hist[2], h2.c_str(), sizeof(hist[2]));
  d.end();
  crumb_magic = CRUMB_MAGIC;
  crumb_loop = CL_SETUP; crumb_web = CW_NONE; crumb_web_s = 0; crumb_up_s = 0;
  Serial.printf("\n=== ESP32-C6 ACCESS %s ===\n[BOOT] Opstart #%u — %s\n", ACCESS_VERSION,
                (unsigned)boot_count, resetReasonText(boot_reason));
  if (crumbs_ok) Serial.printf("[BOOT] Laatste stap ervoor: %s\n", prev_step);
}

// ── SETUP / LOOP ────────────────────────────────────────────
void setup() {
  outputsSafeEarly();                   // eerst: lichten uit
  releaseUsbPins();                     // IO12 (PIR zone 4) en IO13 (I2C) vrij
  Serial.begin(115200);
  delay(300);
  bootDiagnose();
  loadSettings();
  applyPirPins();                       // v0.3.9 (met PIR: INPUT zoals v0.2.1; zonder: pull-down)
  for (int d = 0; d < NUM_DOORS; d++) pinMode(DOOR_PIN[d], INPUT_PULLUP);   // + pull-up op het shield
  delay(5);
  for (int d = 0; d < NUM_DOORS; d++) door_open[d] = door_code[d][0] && doorReadOpen(d);   // begintoestand, telt niet als opening
  outputsInit();
  Wire.begin(I2C_SDA, I2C_SCL); Wire.setClock(100000); Wire.setTimeOut(50);   // v0.3: luxsensor
  Serial.printf("[CFG] %s · IP %s · PWM %u Hz\n", ctrl_name, static_ip, pwm_freq);
  startWiFi();
  setupWeb();
  sheets_last = millis();               // v0.3.5: eerste post één loginterval na de opstart
}

void loop() {
  crumb_up_s = millis() / 1000;
  crumbL(CL_WIFI);  checkWiFi();
  if (ap_mode) dnsServer.processNextRequest();
  crumbL(CL_PIR);   readPIRs();
  crumbL(CL_OUT);   updateZones(); updateFades();
  crumbL(CL_LUX);   readLux();
  handleSheets();                       // v0.3.5 (zet zelf de kruimel CL_POST)
  crumbL(CL_DN);    handleDayNightSources();   // v0.3.8
  crumbL(CL_IDLE);
  if (restart_requested && (int32_t)(millis() - restart_at) >= 0) {
    for (int z = 0; z < NUM_ZONES; z++) writePwm(z, 0);
    delay(100);
    ESP.restart();
  }
  delay(5);
}
