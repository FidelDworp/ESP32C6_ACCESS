// ============================================================
// ACCESS CONTROLLER DATA LOGGER - Google Apps Script v1.1
// Ontvangt de POST van de ACCESS-controllers zelf (ACCESS1–3, sketch v0.3.5+):
// /json + "ctrl" (naam) + "ver" (versie), elk loginterval (standaard 10 min).
// Sheet "*S-ACCESS_Log", tabblad "Data": één rij per controller per interval.
// Opbouw zoals het ROOM-script (ESP32C6_ROOMS/GoogleScript, v1.11): keuzelijst in C1, menu, mail bij "geen gegevens".
//
// v1.1 (6dec26): "Bron dag/nacht" (lb) als tekst: 0 sensor · 1 andere ACCESS · 2 berekend · -1 vast (instelling).
// v1.0 (6dec26): eerste versie.
//
// ⚠️  DEPLOYMENT (belangrijk):
//   Eerste keer: Implementeren → Nieuwe implementatie → Type: Web-app → Uitvoeren als: ikzelf,
//   Toegang: iedereen → Implementeren → de URL (…/exec) in /settings van elke ACCESS ("Google Script-URL").
//   Bij elke update: Implementeren → Implementaties beheren → potlood (Bewerken) → Versie: "Nieuwe versie"
//   → Implementeren. De URL blijft dan DEZELFDE. "Nieuwe implementatie" geeft altijd een nieuwe URL.
// ============================================================

// ============================================================
// ⚙️  CONFIGURATIE
// ============================================================
const SHEET_NAME  = "Data";
const MAX_ROWS    = 20000;     // 3 controllers × 144 rijen/dag ≈ 46 dagen
const HEADER_ROWS = 2;         // rij 1 = keuzelijst (C1) + titel (D1), rij 2 = kolomtitels
const FILTER_CELL = "C1";      // keuzelijst controllerfilter
const CTRL_COL    = 3;         // kolom C = Controller
const TITEL       = "ACCESS CONTROLLER DATA LOGGER v1.1";
// ============================================================

// Kolomlijst: [titel, JSON-key, soort]
//   "num0" ontbrekend → 0 · "leeg" ontbrekend → lege cel · "tekst" · speciaal: "_ts" (tijdstempel)
//   Zones die niet op deze controller zitten, blijven leeg.
const ZONES = [["D", "voordeur"], ["W4", "veldkant"], ["S", "terras"], ["W1", "parking"],
               ["N1", "puntgevel rechts"], ["N2", "puntgevel links"], ["E", "binnenplaats"]];
const COLUMNS = [].concat(
  [
    ["Tijdstempel",  "_ts",  "tekst"],   // A
    ["Uptime (s)",   "a",    "num0"],    // B
    ["Controller",   "ctrl", "tekst"],   // C  (keuzelijst in C1)
    ["Versie",       "ver",  "tekst"],   // D
    ["Auto",         "au",   "num0"],    // E  1 = AUTO, 0 = MANUEEL
    ["Nacht",        "nt",   "num0"],    // F
    ["Lux",          "lux",  "lux"],     // G  -1 (geen sensor) → leeg
    ["Bron dag/nacht","lb",  "lb"],      // H  v1.1: als tekst (LB_TEKST)
  ],
  ZONES.reduce(function (acc, z) {       // per zone: beweging (triggers in het interval) en licht %
    const k = z[0].toLowerCase();
    acc.push([z[0] + " beweging", "m" + k, "leeg"]);
    acc.push([z[0] + " licht (%)", "l" + k, "leeg"]);
    return acc;
  }, []),
  [
    ["RSSI (dBm)",   "ac",   "num0"],
    ["Mem (%)",      "ad",   "num0"],
    ["Heap block",   "ae",   "num0"],
    ["Heap min",     "af",   "num0"],
  ]
);
const NCOLS = COLUMNS.length;   // 26
// v1.1: bron dag/nacht (ACCESS_STANDAARD §3.1, key lb)
const LB_TEKST = { "0": "sensor", "1": "andere ACCESS", "2": "berekend", "-1": "vast" };


// ============================================================
// ONTVANGEN — elk loginterval per controller
// ============================================================
function doPost(e) {
  try {
    const data  = JSON.parse(e.postData.contents);
    const sheet = getDataSheet_();
    if (sheet.getLastRow() < HEADER_ROWS) setupHeaders_();   // nieuwe sheet: koppen vanzelf

    const timestamp = Utilities.formatDate(new Date(), "Europe/Brussels", "yyyy-MM-dd HH:mm:ss");
    const ctrl = String(data.ctrl || "?");

    const row = COLUMNS.map(function (col) {
      const key = col[1], kind = col[2];
      if (key === "_ts") return timestamp;
      if (key === "ctrl") return ctrl;
      const v = data[key];
      if (v === undefined || v === null || v === "") return (kind === "num0") ? 0 : "";
      if (kind === "lux") return Number(v) < 0 ? "" : v;
      if (kind === "lb") return LB_TEKST[String(v)] || String(v);   // v1.1
      return v;
    });

    sheet.appendRow(row);
    if (sheet.getLastRow() - HEADER_ROWS > MAX_ROWS) sheet.deleteRow(HEADER_ROWS + 1);   // oudste rij weg

    const lijstGewijzigd = addCtrlToList_(sheet, ctrl);
    const keuze = String(sheet.getRange(FILTER_CELL).getValue() || "ALL");
    if (keuze !== "ALL" || lijstGewijzigd) applyFilter_(sheet, keuze);

    try { merkPost_(ctrl); } catch (err) { Logger.log("alarm fout: " + err); }

    return ContentService.createTextOutput(JSON.stringify({ status: "success", ctrl: ctrl, timestamp: timestamp }))
      .setMimeType(ContentService.MimeType.JSON);
  } catch (error) {
    Logger.log("doPost fout: " + error.toString());
    return ContentService.createTextOutput(JSON.stringify({ status: "error", message: error.toString() }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}


// ============================================================
// CONTROLLERFILTER — keuzelijst in C1
// ============================================================
function onEdit(e) {
  if (!e || !e.range) return;
  const sheet = e.range.getSheet();
  if (sheet.getName() !== SHEET_NAME || e.range.getA1Notation() !== FILTER_CELL) return;
  applyFilter_(sheet, String(e.value || "ALL"));
}

// Filter op kolom C: één controller tonen, of alles (ALL). Verbergt alleen rijen, wist niets.
function applyFilter_(sheet, keuze) {
  const bestaand = sheet.getFilter();
  if (bestaand) bestaand.remove();
  if (!keuze || keuze === "ALL") return;
  const lastRow = Math.max(sheet.getLastRow(), HEADER_ROWS + 1);
  const range = sheet.getRange(1, 1, lastRow, NCOLS);   // vanaf rij 1: filterknopjes in de zwarte balk
  const kol = columnLetter_(CTRL_COL);
  const kop = String(COLUMNS[CTRL_COL - 1][0]).replace(/"/g, '""');
  const naam = String(keuze).replace(/"/g, '""');
  const formule = '=(($' + kol + '2="' + kop + '")+($' + kol + '2="' + naam + '"))>0';
  range.createFilter().setColumnFilterCriteria(CTRL_COL,
    SpreadsheetApp.newFilterCriteria().whenFormulaSatisfied(formule).build());
}

function columnLetter_(n) {
  let s = "";
  while (n > 0) { const m = (n - 1) % 26; s = String.fromCharCode(65 + m) + s; n = Math.floor((n - 1) / 26); }
  return s;
}

function addCtrlToList_(sheet, ctrl) {
  if (!ctrl || ctrl === "?") return false;
  const props = PropertiesService.getDocumentProperties();
  const lijst = JSON.parse(props.getProperty("ctrls") || "[]");
  if (lijst.indexOf(ctrl) !== -1) return false;
  lijst.push(ctrl); lijst.sort();
  props.setProperty("ctrls", JSON.stringify(lijst));
  setDropdown_(sheet, lijst);
  return true;
}

function setDropdown_(sheet, lijst) {
  const cell = sheet.getRange(FILTER_CELL);
  cell.setDataValidation(SpreadsheetApp.newDataValidation()
    .requireValueInList(["ALL"].concat(lijst), true).setAllowInvalid(false).build());
  if (!cell.getValue()) cell.setValue("ALL");
}


// ============================================================
// MENU "ACCESS"
// ============================================================
function onOpen() {
  SpreadsheetApp.getUi().createMenu("ACCESS")
    .addItem("Installeren / herstellen", "installeren")
    .addItem("Controllerlijst herbouwen", "lijstHerbouwen")
    .addItem("Testmail sturen", "testmailSturen")
    .addItem("Alarmen wissen", "alarmenWissen")
    .addToUi();
}

function melding_(tekst) {
  Logger.log(tekst);
  try { SpreadsheetApp.getActiveSpreadsheet().toast(tekst, "ACCESS", 8); } catch (e) {}
}

// Koppen en opmaak, controllerlijst, filter ALL, controle "geen gegevens" elke 10 min. Data blijft staan.
function installeren() {
  const sheet = getDataSheet_();
  setupHeaders_();
  const n = bouwLijst_(sheet);
  applyFilter_(sheet, "ALL");
  ScriptApp.getProjectTriggers().forEach(function (t) {
    if (t.getHandlerFunction() === "controleGeenGegevens") ScriptApp.deleteTrigger(t);
  });
  ScriptApp.newTrigger("controleGeenGegevens").timeBased().everyMinutes(10).create();
  melding_("Koppen en opmaak hersteld (" + NCOLS + " kolommen), controllers: " + n +
           ", filter: ALL. Controle 'geen gegevens' elke 10 min; mails naar " + ALARM_MAIL + ".");
}

function lijstHerbouwen() {
  const n = bouwLijst_(getDataSheet_());
  melding_("Controllerlijst herbouwd: " + n + " controllers.");
}

function bouwLijst_(sheet) {
  const last = sheet.getLastRow(), set = {};
  if (last > HEADER_ROWS) {
    sheet.getRange(HEADER_ROWS + 1, CTRL_COL, last - HEADER_ROWS, 1).getValues().forEach(function (r) {
      const v = String(r[0] || "").trim();
      if (v && v !== "?") set[v] = true;
    });
  }
  const lijst = Object.keys(set).sort();
  PropertiesService.getDocumentProperties().setProperty("ctrls", JSON.stringify(lijst));
  const cell = sheet.getRange(FILTER_CELL);
  const keuze = String(cell.getValue() || "ALL");
  if (keuze !== "ALL" && lijst.indexOf(keuze) === -1) { cell.setDataValidation(null); cell.setValue("ALL"); applyFilter_(sheet, "ALL"); }
  setDropdown_(sheet, lijst);
  return lijst.length;
}

function setupHeaders_() {
  const ss = SpreadsheetApp.getActiveSpreadsheet();
  const sheet = getDataSheet_();
  if (sheet.getMaxColumns() < NCOLS) sheet.insertColumnsAfter(sheet.getMaxColumns(), NCOLS - sheet.getMaxColumns());
  const kop = sheet.getRange(1, 1, HEADER_ROWS, sheet.getMaxColumns());
  kop.clear(); kop.clearDataValidations();

  // Rij 1: A1 "Controller →", C1 keuzelijst, D1 titel + URL
  sheet.getRange(1, 1, 1, sheet.getMaxColumns())
    .setBackground("#222222").setFontColor("#cccccc").setFontSize(9).setVerticalAlignment("middle");
  sheet.getRange("A1").setValue("Controllerfilter →").setHorizontalAlignment("right").setFontStyle("italic");
  const keuze = sheet.getRange(FILTER_CELL);
  keuze.setBackground("#ffffff").setFontColor("#000000").setFontSize(10).setFontWeight("bold").setHorizontalAlignment("center");
  setDropdown_(sheet, JSON.parse(PropertiesService.getDocumentProperties().getProperty("ctrls") || "[]"));
  keuze.setValue("ALL");
  sheet.getRange("D1").setValue(TITEL + "  |  " + ss.getUrl()).setFontStyle("italic").setHorizontalAlignment("left");
  sheet.setRowHeight(1, 24);

  // Rij 2: kolomtitels
  sheet.getRange(2, 1, 1, NCOLS).setValues([COLUMNS.map(function (c) { return c[0]; })])
    .setFontSize(10).setFontColor("#ffffff").setBackground("#000000")
    .setHorizontalAlignment("center").setVerticalAlignment("middle").setWrap(true);
  sheet.setRowHeight(2, 36);

  for (let c = 1; c <= NCOLS; c++) sheet.setColumnWidth(c, 60);
  sheet.setColumnWidth(1, 135);   // Tijdstempel
  sheet.setColumnWidth(3, 90);    // Controller
  sheet.setFrozenRows(HEADER_ROWS);
  sheet.setFrozenColumns(1);
}


// ============================================================
// MAIL "GEEN GEGEVENS" — per controller (zoals het ROOM-script v1.11)
// ============================================================
const ALARM_MAIL    = "filip.delannoy@gmail.com";
const ALARM_PAUSE_H = 6;      // uren tussen twee mails voor dezelfde controller
const NODATA_MIN    = 30;     // minuten zonder POST (= 3 gemiste posts bij 10 min)
const ALARM_TZ      = "Europe/Brussels";

function alarmNow_() { return Utilities.formatDate(new Date(), ALARM_TZ, "yyyy-MM-dd HH:mm"); }
function ctrlKey_(c) { return String(c || "?").replace(/[^A-Za-z0-9_-]/g, "_") + "_"; }

function merkPost_(ctrl) {   // bij elke POST
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) return;
  try {
    const props = PropertiesService.getScriptProperties();
    const k = ctrlKey_(ctrl);
    props.setProperty(k + "lastPost", String(Date.now()));
    props.setProperty(k + "name", ctrl);
    if (props.getProperty(k + "nodata_active") === "1") {
      props.deleteProperty(k + "nodata_active"); props.deleteProperty(k + "nodata_last");
      MailApp.sendEmail(ALARM_MAIL, "✅ " + ctrl + " stuurt weer gegevens", "De controller stuurt weer gegevens (" + alarmNow_() + ").");
    }
  } finally { lock.releaseLock(); }
}

function controleGeenGegevens() {   // tijd-trigger elke 10 min (gemaakt door Installeren)
  const lock = LockService.getScriptLock();
  if (!lock.tryLock(5000)) return;
  try {
    const props = PropertiesService.getScriptProperties();
    const all = props.getProperties(), now = Date.now();
    Object.keys(all).forEach(function (key) {
      if (!/_lastPost$/.test(key)) return;
      const k = key.slice(0, -"lastPost".length);
      const ctrl = all[k + "name"] || k.slice(0, -1);
      const lastPost = Number(all[key] || 0);
      if (!lastPost) return;
      const min = (now - lastPost) / 60000;
      if (min < NODATA_MIN) return;
      const active = all[k + "nodata_active"] === "1", last = Number(all[k + "nodata_last"] || 0);
      if (!active || (now - last) >= ALARM_PAUSE_H * 3600000) {
        MailApp.sendEmail(ALARM_MAIL, "⚠️ " + ctrl + " stuurt geen gegevens meer",
          "Laatste gegevens: " + Utilities.formatDate(new Date(lastPost), ALARM_TZ, "yyyy-MM-dd HH:mm") +
          " (" + Math.floor(min) + " min geleden).\nMogelijke oorzaken: stroom, Wi-Fi, de controller of een lege Script-URL in /settings.\n\nTijdstip: " + alarmNow_());
        props.setProperty(k + "nodata_active", "1");
        props.setProperty(k + "nodata_last", String(now));
      }
    });
  } finally { lock.releaseLock(); }
}

function testmailSturen() {
  MailApp.sendEmail(ALARM_MAIL, "ACCESS: proefmail", "Proefmail van het ACCESS-logscript (" + alarmNow_() +
    ").\n\nAlarm: geen gegevens > " + NODATA_MIN + " min per controller, max. 1 mail per " + ALARM_PAUSE_H + " u.");
  melding_("Proefmail verstuurd naar " + ALARM_MAIL + ".");
}

function alarmenWissen() {
  PropertiesService.getScriptProperties().deleteAllProperties();
  melding_("Alle alarmtoestand gewist.");
}


// ============================================================
// HULPFUNCTIES
// ============================================================
function getDataSheet_() {
  const ss = SpreadsheetApp.getActiveSpreadsheet();
  return ss.getSheetByName(SHEET_NAME) || ss.insertSheet(SHEET_NAME, 0);
}
