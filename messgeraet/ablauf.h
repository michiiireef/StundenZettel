#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <time.h>
#include "dyn.h"
#include "config.h"
#include "endpunkt.h"
#include "kurven.h"
#include "pumpen.h"
#include "sensor.h"

// ---------------------------------------------------------------- Zustand -----
struct Einstellungen {
  float    schritteProMl[PUMPEN];
  bool     pumpeKal[PUMPEN];
  float    rest[PUMPEN];        // Reagenz in der Flasche, ml
  float    faktor[TESTS];       // Kalibrierfaktor gegen Referenz (Mg: fuer Ca+Mg)
  float    maxMl[TESTS];
  float    erwartet[TESTS];
  uint16_t intervallH;          // 0 = nur von Hand
  uint32_t letzterLauf;         // Unixzeit
};
// Eigener NVS-Eintrag, damit die Kalibrierung beim Update erhalten bleibt
struct Behaelter {
  float groesse[PUMPEN];        // Flasche, ml
  float schlauch[PUMPEN];       // Flasche bis Schlauchende, ml; 0 = nicht eingemessen
  bool  leer[PUMPEN];           // Schlauch leergepumpt, vor der naechsten Messung befuellen
  float abfall, abfallMax;      // ml
  float becken;                 // entnommenes Beckenwasser, ml
  float warnProzent;
};
struct Ergebnis { float wert, ml, mmolRoh; uint32_t zeit; bool ok; };

enum Befehl : uint8_t { B_TEST, B_ALLE, B_PUMPE_KAL, B_ENTLUEFTEN, B_LEEREN, B_SENSOR,
                       B_WECHSEL, B_SCHLAUCH, B_EINMESSEN, B_LIVE, B_TESTML, B_MANUELL, B_PLAN, B_HANDSEK, B_PORT };
struct Auftrag { Befehl b; uint8_t id; uint32_t wert; };

static Einstellungen cfg;
static Behaelter beh;
static struct { uint16_t roh[18]; uint8_t gain; bool led, voll; uint32_t nr; } bild = {};   // Live-Spektrum
static volatile bool liveAn = false, liveLed = false;
static volatile uint32_t liveBis = 0;
static char warteText[48] = "";             // Knopf "Weiter" auf der Weboberflaeche, leer = keiner
static volatile uint8_t warteNr = 0;        // schuetzt vor doppeltem Antippen
static volatile bool weiter = false;
static volatile int8_t kalId = -1;          // letzter Kalibrierlauf: Pumpe und wirklich gefahrene Schritte
static volatile uint32_t kalN = 0;
static Ergebnis letzte[TESTS] = {};
static const int HISTORIE = 90;
static struct { uint8_t test; float wert; uint32_t zeit; } hist[HISTORIE];
static int histN = 0;                       // Gesamtzahl, Ringpuffer
static Endpunkt kurve;                      // Auswertung des laufenden Tests
static Kurve kurven[TESTS];                 // Anzeige: eine Kurve je Element
static char status_[128] = "Bereit", fehler_[128] = "";
static volatile bool beschaeftigt = false, abbruch = false;
static volatile Befehl aktuell = B_TEST;     // laufender Auftrag, gilt nur wenn beschaeftigt
static volatile bool ruehrHand = false;     // von Hand eingeschaltet, laeuft bis zum Ausschalten
static struct { uint8_t pin, prozent; } ruehr = { PIN_RUEHRER, RUEHR_PROZENT };
static struct { uint16_t ms, prozent; } anlauf = { RUEHR_ANLAUF_MS, RUEHR_ANLAUF_PROZENT };   // Anlaufstoss, NVS "ranlauf"
static uint16_t ruehrHz = RUEHR_HZ;          // PWM-Frequenz, eigener NVS-Schluessel "ruehrhz"
static bool ruehrAn = false;                 // laeuft gerade (kein zweiter Anlaufstoss)
static bool ruehrDurch = false;              // Ruehrer laeuft waehrend der Titration durch
static volatile bool ergNeu = false;         // Ergebnis der laufenden Messung steht schon fest
static float zurueck[PUMPEN];                // so weit sind die Titrierleitungen zurueckgezogen (ml), NVS "rzug"
static float roehrchenMl = ROEHRCHEN_MAX_ML; // nach dem Einschalten: aus NVS "rohr", sonst unbekannt = voll
static volatile bool leert = false, leerOk = false;   // leeren() laeuft; Nutzer meldet "Roehrchen ist schon leer"
// Messablauf fuer die App: 0 = keiner, 1 Vorfuellen, 2 Spuelen, 3 Probe, 4 Puffer/Ruehren, 5 Leerwert,
// 6 Indikator, 7 Vorlauf, 8 Feinschritte, 9 Leeren/Zurueckziehen/Spuelen
static volatile uint8_t ablaufSchritt = 0;
// Messfortschritt fuer die App: Dauer der letzten 4 erfolgreichen Messungen je Test (s, NVS "dau1"),
// laufender Test, geplante und fertige Tests (Bitmasken)
static uint16_t dauer[3][4];

// Messeinstellungen, in der App aenderbar (eigener NVS-Eintrag "mes1")
struct MessTest { float schrittMin, schrittMax, vorlauf, minAenderung, pufferMl, indikatorMl; };
struct MessCfg  { MessTest t[3]; float probeMl; uint8_t spuelVor, spuelNach; uint16_t mischMs, beruhigMs, pufferRuehrMs; };
static MessCfg mes;
// Zeitplaene je Test (NVS "plan1"): Intervall in Stunden (0 = aus) und letzter Start (Unixzeit)
struct Zeitplan { uint16_t h[3]; uint32_t letzt[3]; };
static Zeitplan zp;
static volatile int8_t messTest = -1;
static volatile uint32_t messT0 = 0, planT0 = 0;
static volatile uint8_t planMaske = 0, planFertig = 0;
static Sensor sensor;
static Preferences nvs;
static SemaphoreHandle_t mtx;
static QueueHandle_t auftraege;

struct Sperre {
  Sperre()  { xSemaphoreTake(mtx, portMAX_DELAY); }
  ~Sperre() { xSemaphoreGive(mtx); }
};

struct Frage {
  Frage(const char *t) { Sperre s; strlcpy(warteText, t, sizeof warteText); weiter = false; warteNr = warteNr + 1; }
  ~Frage() { Sperre s; warteText[0] = 0; }
};

static void setText(char *ziel, size_t n, const char *fmt, va_list a) {
  char b[128]; vsnprintf(b, sizeof b, fmt, a);
  { Sperre s; strlcpy(ziel, b, n); }
  Serial.println(b);
}
static void status(const char *fmt, ...) { va_list a; va_start(a, fmt); setText(status_, sizeof status_, fmt, a); va_end(a); }
static bool fehler(const char *fmt, ...) { va_list a; va_start(a, fmt); setText(fehler_, sizeof fehler_, fmt, a); va_end(a); return false; }

// Pump- und Spuelmengen (ml), eigener NVS-Eintrag "zeit1", damit "mes1" gueltig bleibt
struct ZeitCfg { float spuelKh, spuelCaMg, abpump, vorLeer, endLeer, spuelRuehrS; };
static const ZeitCfg ZEIT_STANDARD = { SPUEL_ML, SPUEL_ML, ABPUMP_FAKTOR, VORLEER_ML, ENDLEER_ML, 3.0f };
static ZeitCfg zeit = ZEIT_STANDARD;
static bool zeitGueltig(const ZeitCfg &z, const float *d = dyn::v) {
  return z.spuelKh >= 2 && z.spuelKh <= ROEHRCHEN_MAX_ML - 1 && z.spuelCaMg >= 2 && z.spuelCaMg <= ROEHRCHEN_MAX_ML - 1
      && z.abpump >= 1.099f && z.abpump <= 2.001f && z.vorLeer >= 0 && z.vorLeer <= 50 && z.endLeer >= 0 && z.endLeer <= 50
      && z.spuelRuehrS >= 0 && z.spuelRuehrS <= 30
      && d[dyn::REST] + max(z.spuelKh, z.spuelCaMg) <= ROEHRCHEN_MAX_ML && d[dyn::REST] + d[dyn::SCHUTZ_ML] <= ROEHRCHEN_MAX_ML;
}

inline void messStandard() {
  for (int i = 0; i < TESTS; i++) {
    const TestCfg &c = TEST[i];
    mes.t[i] = { c.schrittMl, c.schrittMl, c.vorlauf, c.minAenderung, c.pufferMl, c.indikatorMl };
  }
  mes.probeMl = PROBE_ML; mes.spuelVor = SPUELEN_VORHER; mes.spuelNach = SPUELEN_NACHHER;
  mes.mischMs = MISCH_MS; mes.beruhigMs = BERUHIG_MS; mes.pufferRuehrMs = 8000;
}
// Platz zum Titrieren: Roehrchen minus Restwasser, Probe, Puffer und Indikator
static float platzMl(const MessCfg &m, uint8_t i, const float *d = dyn::v) { return ROEHRCHEN_MAX_ML - d[dyn::REST] - m.probeMl - m.t[i].pufferMl - m.t[i].indikatorMl; }
inline bool messGueltig(const MessCfg &m, const float *d = dyn::v) {
  if (!(m.probeMl >= 2 && m.probeMl <= 8) || m.spuelVor > 5 || m.spuelNach > 5) return false;
  if (m.mischMs < 300 || m.mischMs > 20000 || m.beruhigMs > 10000 || m.pufferRuehrMs < 1000 || m.pufferRuehrMs > 30000) return false;
  for (int i = 0; i < TESTS; i++) {
    const MessTest &t = m.t[i];
    if (!(t.schrittMin >= 0.002f && t.schrittMin <= t.schrittMax && t.schrittMax <= 0.5f)) return false;
    if (!(t.vorlauf >= 0 && t.vorlauf <= 0.95f) || !(t.minAenderung >= 0.03f && t.minAenderung <= 0.6f)) return false;
    if (!(t.pufferMl >= 0 && t.pufferMl <= 2) || !(t.indikatorMl >= 0 && t.indikatorMl <= 1)) return false;
    if (platzMl(m, i, d) < 0.5f) return false;   // Platz zum Titrieren
  }
  return true;
}
// Faellige Tests als Bitmaske. Mg braucht Ca aus demselben Lauf, deshalb kommt Ca dann mit.
static uint8_t faellig(uint32_t n) {
  uint8_t m = 0;
  for (int i = 0; i < TESTS; i++) if (zp.h[i] && n - zp.letzt[i] >= zp.h[i] * 3600UL) m |= 1 << i;
  if (m >> T_MG & 1) m |= 1 << T_CA;
  return m;
}
static void speichern() {
  Einstellungen k; Behaelter b;
  { Sperre s; k = cfg; b = beh; }
  nvs.putBytes("cfg1", &k, sizeof k);
  nvs.putBytes("beh1", &b, sizeof b);
}
// ------------------------------------------------------------------- Ruehrer --
static bool ruehrPinFrei(int pin) {
  for (uint8_t p : RUEHR_PINS) if (p == pin) return true;
  int8_t k = pumpen::portVon(pin);
  if (k >= 0) {
    for (int i = 0; i < PUMPEN; i++) if (pumpen::dran[i] && pumpen::port[i] == k) return false;
    return true;
  }
  return false;
}
static void ruehrer(bool an) {
  // haengt der Ruehrer an einem Pumpen-Ausgang, braucht er dessen Treiber
  if (an) pumpen::treiberWach(pumpen::wachRuehrer, pumpen::portVon(ruehr.pin) >= 0);
  if (an) {
    if (!ruehrAn && anlauf.ms) {
      ledcWrite(ruehr.pin, max((int)anlauf.prozent, (int)ruehr.prozent) * 255 / 100);
      for (uint32_t t0 = millis(); millis() - t0 < anlauf.ms && !(beschaeftigt && abbruch); ) delay(5);
    }
    ledcWrite(ruehr.pin, ruehr.prozent * 255 / 100);
  } else ledcWrite(ruehr.pin, 0);
  ruehrAn = an;
  if (!an) pumpen::treiberWach(pumpen::wachRuehrer, false);
}
static void ruehrAnschliessen() {
  pumpen::ruehrPin = ruehr.pin;
  if (!ledcAttach(ruehr.pin, ruehrHz, 8)) fehler("Ruehrer: GPIO %d laesst sich nicht nutzen", ruehr.pin);
  ledcWrite(ruehr.pin, 0); ruehrAn = false;
}
static void ruehrUmstecken(uint8_t neu) {             // alten Pin wieder in den Ruhezustand
  ledcWrite(ruehr.pin, 0); ledcDetach(ruehr.pin);
  pinMode(ruehr.pin, INPUT);
  if (pumpen::portVon(ruehr.pin) >= 0) { pinMode(ruehr.pin, OUTPUT); digitalWrite(ruehr.pin, pumpen::enHigh ? LOW : HIGH); }
  ruehr.pin = neu;
  ruehrAnschliessen();
  if (ruehrHand) ruehrer(true);
}
// Bei diesen Auftraegen darf ein von Hand eingeschalteter Ruehrer weiterlaufen
static bool ruehrenErlaubt(Befehl b) { return b == B_MANUELL || b == B_HANDSEK || b == B_TESTML || b == B_PORT || b == B_LIVE || b == B_PUMPE_KAL; }

static void laden() {
  nvs.begin("messgeraet", false);
  if (nvs.getBytesLength("cfg1") == sizeof cfg) nvs.getBytes("cfg1", &cfg, sizeof cfg);
  else {
    memset(&cfg, 0, sizeof cfg);
    for (int i = 0; i < PUMPEN; i++) { cfg.schritteProMl[i] = 5000; cfg.rest[i] = FLASCHE_ML; }
    for (int i = 0; i < TESTS; i++) { cfg.faktor[i] = 1; cfg.maxMl[i] = TEST[i].maxMl; cfg.erwartet[i] = TEST[i].erwartetMl; }
  }
  if (nvs.getBytesLength("beh1") == sizeof beh) nvs.getBytes("beh1", &beh, sizeof beh);
  else {
    memset(&beh, 0, sizeof beh);
    for (int i = 0; i < PUMPEN; i++) beh.groesse[i] = FLASCHE_ML;
    beh.abfallMax = ABFALL_MAX_ML; beh.warnProzent = 20;
  }
  pumpen::standard();                      // eigener Eintrag, damit die Kalibrierung ein Update uebersteht
  if (nvs.getBytesLength("mot1") == sizeof pumpen::motor) nvs.getBytes("mot1", &pumpen::motor, sizeof pumpen::motor);
  if (nvs.getBytesLength("dran") == sizeof pumpen::dran) nvs.getBytes("dran", pumpen::dran, sizeof pumpen::dran);
  if (nvs.getBytesLength("hz1") == sizeof pumpen::hz) nvs.getBytes("hz1", pumpen::hz, sizeof pumpen::hz);
  if (nvs.getBytesLength("dc1") == sizeof pumpen::dc) nvs.getBytes("dc1", pumpen::dc, sizeof pumpen::dc);
  pumpen::enHigh = nvs.getBool("enp", false);
  messStandard();
  roehrchenMl = nvs.getFloat("rohr", -1);          // -1: noch nie gespeichert
  const bool rohrNeu = roehrchenMl < 0;
  if (!(roehrchenMl >= 0 && roehrchenMl <= ROEHRCHEN_MAX_ML)) roehrchenMl = ROEHRCHEN_MAX_ML;
  dyn::standard(dyn::v);
  { size_t n = nvs.getBytesLength("dyn1"); if (n && n <= sizeof dyn::v) nvs.getBytes("dyn1", dyn::v, n); }
  if (!dyn::gueltig(dyn::v)) dyn::standard(dyn::v);
  if (nvs.getBytesLength("dynk") == sizeof dyn::kalZeit) nvs.getBytes("dynk", dyn::kalZeit, sizeof dyn::kalZeit);
  nvs.getString("rezept", dyn::rezept, sizeof dyn::rezept);
  if (nvs.getBytesLength("mes1") == sizeof mes) nvs.getBytes("mes1", &mes, sizeof mes);
  if (nvs.getBytesLength("zeit1") == sizeof zeit) nvs.getBytes("zeit1", &zeit, sizeof zeit);
  if (!zeitGueltig(zeit)) zeit = ZEIT_STANDARD;
  // "Vor der Messung abpumpen" = 0 heisst: der Nutzer haelt das Roehrchen fuer leer. Nur solange kein Stand gespeichert ist
  if (rohrNeu && zeit.vorLeer <= 0) roehrchenMl = dyn::v[dyn::REST];
  if (!messGueltig(mes)) messStandard();
  if (nvs.getBytesLength("rzug") == sizeof zurueck) nvs.getBytes("rzug", zurueck, sizeof zurueck);
  else for (float &z : zurueck) z = max(RUECKZUG_ML, dyn::v[dyn::RUECK]);      // Update von alter Version: hoechstens so weit
  if (nvs.getBytesLength("plan1") == sizeof zp) nvs.getBytes("plan1", &zp, sizeof zp);
  else for (int i = 0; i < TESTS; i++) { zp.h[i] = cfg.intervallH; zp.letzt[i] = cfg.letzterLauf; }   // alte Einstellung uebernehmen
  if (nvs.getBytesLength("his1") == sizeof hist) { nvs.getBytes("his1", hist, sizeof hist); histN = max(0, (int)nvs.getInt("hisN", 0)); }
  if (nvs.getBytesLength("dau1") == sizeof dauer) nvs.getBytes("dau1", dauer, sizeof dauer);
  if (nvs.getBytesLength("port1") == sizeof pumpen::port) nvs.getBytes("port1", pumpen::port, sizeof pumpen::port);
  for (auto &k : pumpen::port) if (k >= pumpen::PORTS) k = -1;   // frueher EN_EXT2: Pumpe ohne Ausgang, andere bleiben
  if (!pumpen::portsGueltig()) pumpen::portsStandard();
  if (nvs.getBytesLength("ruehr1") == sizeof ruehr) nvs.getBytes("ruehr1", &ruehr, sizeof ruehr);
  if (!ruehrPinFrei(ruehr.pin)) ruehr.pin = PIN_RUEHRER;
  if (ruehr.prozent < 1 || ruehr.prozent > 100) ruehr.prozent = RUEHR_PROZENT;
  if (nvs.getBytesLength("ranlauf") == sizeof anlauf) nvs.getBytes("ranlauf", &anlauf, sizeof anlauf);
  if (anlauf.ms > RUEHR_ANLAUF_MAX_MS || anlauf.prozent < 1 || anlauf.prozent > 100) anlauf = { RUEHR_ANLAUF_MS, RUEHR_ANLAUF_PROZENT };
  ruehrHz = nvs.getUShort("ruehrhz", RUEHR_HZ); if (ruehrHz < RUEHR_HZ_MIN || ruehrHz > RUEHR_HZ_MAX) ruehrHz = RUEHR_HZ;
  ruehrAnschliessen();
  pumpen::motorenAus();                    // EN-Pegel aus den Einstellungen gilt ab jetzt
  if (nvs.getBytesLength("erg1") == sizeof letzte) nvs.getBytes("erg1", letzte, sizeof letzte);
  if (LittleFS.begin(true)) for (int i = 0; i < TESTS; i++) kurven[i].laden(i);
}
static uint32_t jetzt() { time_t t = time(nullptr); return t > 1700000000 ? (uint32_t)t : 0; }

// ------------------------------------------------------------ Grundfunktionen --
static bool warte(uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) { if (abbruch) return fehler("Abgebrochen"); delay(10); }
  return !abbruch || fehler("Abgebrochen");
}
static bool ruehren(uint32_t ms) { ruehrer(true); bool ok = warte(ms); if (!ruehrDurch) ruehrer(false); return ok; }

// gefahren != nullptr: der Knopf "Weiter" beendet den Lauf vorzeitig
static bool fahreSchritte(uint8_t p, uint32_t schritte, bool rueck, uint32_t *gefahren = nullptr) {
  if (!pumpen::dran[p]) return fehler("Pumpe \"%s\" ist noch nicht angeschlossen", PUMPE[p].name);
  if (pumpen::enPin(p) < 0) return fehler("Pumpe \"%s\" hat keinen Port", PUMPE[p].name);
  uint32_t limit = 5000 + (uint64_t)schritte * 2000 / pumpen::hzVon(p), t0 = millis();
  pumpen::starte(p, schritte, rueck);
  while (pumpen::laeuft) {
    if (abbruch) { pumpen::stopp(); if (gefahren) *gefahren = schritte - pumpen::rest; return fehler("Abgebrochen"); }
    if (millis() - t0 > limit) { pumpen::stopp(); return fehler("Pumpe %s: Zeitlimit", PUMPE[p].name); }
    if ((gefahren && weiter && !leert) || (leert && leerOk)) pumpen::stopp();
    delay(2);
  }
  if (gefahren) *gefahren = schritte - pumpen::rest;
  pumpen::motorenAus();
  return true;
}

// Bucht Volumen und prueft den Ueberlauf, bevor sich etwas bewegt
static bool buche(uint8_t p, float ml) {
  if (p != P_ABWASSER && ml > 0 && roehrchenMl + ml > ROEHRCHEN_MAX_ML + 0.01f)
    return fehler("Ueberlaufschutz: %.1f + %.1f ml passen nicht ins Roehrchen", roehrchenMl, ml);
  if (p != P_ABWASSER) roehrchenMl = max(0.0f, roehrchenMl + ml);
  if (PUMPE[p].reagenz) { Sperre s; cfg.rest[p] = constrain(cfg.rest[p] - ml, 0.0f, beh.groesse[p]); }
  if (p == P_PROBE && ml > 0) { Sperre s; beh.becken += ml; }
  return true;
}
static bool dosiere(uint8_t p, float ml) {        // ml < 0 = zurueckziehen
  if (ml == 0) return true;
  if (!buche(p, ml)) return false;
  return fahreSchritte(p, lroundf(fabsf(ml) * cfg.schritteProMl[p]), ml < 0);
}
// Pumpt immer mindestens den gebuchten Inhalt (+ Zuschlag) ab, sonst stimmt der Ueberlaufschutz nicht
static bool leeren(float mindestMl = VORLEER_ML) {
  float ml = max(roehrchenMl * zeit.abpump, mindestMl);
  uint32_t n = lroundf(ml * cfg.schritteProMl[P_ABWASSER]), gefahren = 0;
  leerOk = false; leert = true;
  bool ok = n == 0 || fahreSchritte(P_ABWASSER, n, false, &gefahren);
  leert = false;
  if (!ok) {                                       // abgebrochen: was schon abgepumpt ist, zaehlt (vorsichtig gerechnet)
    float weg = min(roehrchenMl, gefahren / cfg.schritteProMl[P_ABWASSER] / zeit.abpump);
    { Sperre s; beh.abfall += weg; }
    roehrchenMl -= weg;
    return false;
  }
  { Sperre s; beh.abfall += max(0.0f, roehrchenMl - dyn::v[dyn::REST]); }
  roehrchenMl = dyn::v[dyn::REST];
  return true;
}
static bool titrierLeitung(uint8_t p) { return p == P_HCL || p == P_EDTA; }
static float schlauchMl(uint8_t p) { return beh.schlauch[p] > 0 ? beh.schlauch[p] : SCHLAUCH_ML; }
// Rueckzug im Ruhezustand; nie bis in die Flasche, sonst stimmt der Fuellstand nicht
static float rueckzug(uint8_t p) { return beh.schlauch[p] > 0 ? min(dyn::v[dyn::RUECK], 0.8f * beh.schlauch[p]) : dyn::v[dyn::RUECK]; }
// So weit ist jede Titrierleitung wirklich zurueckgezogen. Wird der Rueckzug verstellt, fuellt der naechste Test trotzdem
// die richtige Menge vor; sonst titriert er Luft und zeigt zu hohe Werte. Im Zweifel zu gross: dann fliesst nur etwas mehr durch.
static void merkeZurueck(uint8_t p, float ml) { zurueck[p] = ml; nvs.putBytes("rzug", zurueck, sizeof zurueck); }
static bool zieheZurueck(uint8_t p) {        // nur bei voller Leitung aufrufen
  float ml = rueckzug(p);
  merkeZurueck(p, ml);
  return dosiere(p, -ml);
}
static void merkeLeer(uint8_t p, bool leer) { { Sperre s; beh.leer[p] = leer; } speichern(); }
// Von Hand bewegt (ml < 0 = zurueck): der Stand der Titrierleitung zaehlt mit. Ueber 10 ml passt das Vorfuellen
// nicht mehr ins Roehrchen, dann muss der Schlauch erst befuellt werden.
static void handBewegt(uint8_t p, float ml) {
  if (!titrierLeitung(p) || ml == 0) return;
  float z = zurueck[p] - ml;
  merkeZurueck(p, constrain(z, 0.0f, 10.0f));
  if (z > 10) merkeLeer(p, true);
}

static bool schlauchLeeren(uint8_t p) {
  if (!leeren()) return false;
  merkeLeer(p, true);
  return dosiere(p, -schlauchMl(p) * 1.2f);
}
static bool schlauchFuellen(uint8_t p) {
  if (!leeren() || !dosiere(p, schlauchMl(p) * 1.2f) || !leeren()) return false;
  if (titrierLeitung(p) && !zieheZurueck(p)) return false;
  merkeLeer(p, false);
  return true;
}
static bool spuelen(int n, uint8_t test) {
  for (int i = 0; i < n; i++) {
    status("Spuelen %d/%d", i + 1, n);
    if (!dosiere(P_PROBE, test == T_KH ? zeit.spuelKh : zeit.spuelCaMg) || (zeit.spuelRuehrS > 0 && !ruehren((uint32_t)(zeit.spuelRuehrS * 1000))) || !leeren()) return false;
  }
  return true;
}

// Titriermittel dosieren und dabei den Lichtstrahl auf Luftblasen beobachten.
// Schrittreste werden mitgefuehrt, damit sich kein Rundungsfehler aufsummiert.
struct Titration {
  uint8_t test, pumpe; float ml = 0; uint32_t schritte = 0; int blasen = 0;
};
static bool titriere(Titration &t, float zielMl) {
  if (!buche(t.pumpe, zielMl - t.ml)) return false;
  uint32_t ziel = lroundf(zielMl * cfg.schritteProMl[t.pumpe]);
  float lo = 1e9, hi = 0, erster = 0, letzter = 0, w;
  sensor.schnell(true);
  bool ok = sensor.schnellwert(erster, t.test);
  if (ok) {
    uint32_t n = ziel - t.schritte;
    uint32_t t0 = millis(), limit = 5000 + (uint64_t)n * 2000 / pumpen::hzVon(t.pumpe);
    pumpen::starte(t.pumpe, n, false);
    uint32_t ende = 0;                            // 400 ms nachbeobachten
    while (ok && (!ende || millis() - ende < 400)) {
      if (!pumpen::laeuft && !ende) ende = millis();
      if (abbruch || millis() - t0 > limit) { ok = false; break; }
      ok = sensor.schnellwert(w, t.test);
      if (ok) { lo = min(lo, w); hi = max(hi, w); letzter = w; }
    }
    pumpen::stopp();
  }
  sensor.schnell(false);
  if (abbruch) return fehler("Abgebrochen");
  if (!ok) return fehler("Sensor oder Pumpe antwortet nicht");
  t.ml = zielMl; t.schritte = ziel;
  float f = BLASE_PROZENT / 100 * (ruehrAn ? 3 : 1);   // mit Ruehrer schwankt das Licht von selbst
  if (lo < min(erster, letzter) * (1 - f) || hi > max(erster, letzter) * (1 + f)) {
    t.blasen++;
    status("%s: Luftblase erkannt (%d)", TEST[t.test].name, t.blasen);
  }
  return true;
}
// Mischen, beruhigen, messen; der Punkt landet auch in der angezeigten Kurve. fern = 1 weit vor dem Umschlag, 0 nahe dran
static bool verhaeltnis(uint8_t test, const Licht &leer, float ml, float &r, float fern = 1) {
  uint32_t nah = max((uint32_t)mes.beruhigMs, (uint32_t)(dyn::v[dyn::WMAX] * 1000));
  uint32_t ruhe = nah - (uint32_t)((nah - mes.beruhigMs) * fern);
  if (!ruehren(mes.mischMs) || !warte(ruhe)) return false;
  Licht l;
  if (!sensor.messe(l, test)) return fehler("Sensorfehler oder Uebersteuerung");
  r = farbverhaeltnis(leer, l);
  if (dyn::an(dyn::AD_AN) && !isnan(r)) {          // weiter warten, solange der Farbwert noch wandert
    uint32_t t0 = millis(), tv = t0, mehr = (uint32_t)(max(ruhe, (uint32_t)1000) * (dyn::v[dyn::AD_F] - 1));
    while (millis() - t0 < mehr) {
      if (!warte(1000)) return false;
      float alt = r;
      if (!sensor.messe(l, test)) return fehler("Sensorfehler oder Uebersteuerung");
      r = farbverhaeltnis(leer, l);
      uint32_t n = millis(); float s = (n - tv) / 1000.0f; tv = n;
      if (isnan(r) || fabsf(r - alt) / s < dyn::v[dyn::AD_SW]) break;
    }
  }
  if (!isnan(r)) { Sperre s; kurven[test].punkt(ml, r, sensor.roh); }
  return true;
}

// Start-Stabilisierung: ruhen (3a) oder ruehren (3b). Mit "Dyn" frueher fertig, sobald das Licht dreimal ruhig war
static bool stabil(uint8_t test, const char *was, float sek, float schwelle, bool dynamisch, bool mitRuehrer) {
  if (sek <= 0) return true;
  status("%s: %s, hoechstens %.0f s", TEST[test].name, was, sek);
  if (dynamisch && !sensor.autoGain(test)) dynamisch = false;       // dann einfach die volle Zeit
  if (mitRuehrer) ruehrer(true);
  uint32_t t0 = millis(), tv = 0, ms = (uint32_t)(sek * 1000); int ruhig = 0; float alt = 0; bool ok = true;
  while (ok && millis() - t0 < ms) {
    uint32_t rest = ms - (millis() - t0);
    ok = warte(min(rest, (uint32_t)2000));
    Licht l;
    if (!ok || !dynamisch) continue;
    if (!sensor.messe(l, test) || l.kurz <= 0) { ruhig = 0; alt = 0; continue; }
    uint32_t n = millis();
    if (alt > 0) ruhig = fabsf(l.kurz - alt) / alt / ((n - tv) / 1000.0f) < schwelle ? ruhig + 1 : 0;
    alt = l.kurz; tv = n;
    if (ruhig >= 3) break;
  }
  if (mitRuehrer && !ruehrDurch) ruehrer(false);
  return ok;
}

// ----------------------------------------------------------------- Ein Test ----
enum Ausgang { A_OK, A_FEHLER, A_UEBERFAHREN, A_BLASEN };

static void bucheErgebnis(uint8_t id, float ml);
// So viel HCl kommt vor dem ersten Farbwert hinein. Darunter ist die Farbe so schwach, dass sie mit jeder Dosis stark
// wandert und wie ein Umschlag aussieht. Ist der Vorlauf nicht groesser, geht es ab hier gleich in Feinschritten weiter.
static const float START_HCL_ML = 0.3f;
static float vorlaufGut = 0;                 // bis hierhin (ml) war die Farbe im Vorlauf noch unveraendert
static Ausgang versuch(uint8_t id, float vorlaufMl, float &endMl) {
  const TestCfg &c = TEST[id];
  Titration t; t.test = id; t.pumpe = c.titrierPumpe;
  float maxMl = cfg.maxMl[id];

  const bool schnell = dyn::an(dyn::SCHNELL);
  const float spuelMl = id == T_KH ? zeit.spuelKh : zeit.spuelCaMg;
  float platz = max(TEST_ABFALL_ML, max(dyn::v[dyn::LEITUNG], mes.spuelVor * spuelMl) + mes.spuelNach * spuelMl + 2 * ROEHRCHEN_MAX_ML);
  if (beh.abfall + platz > beh.abfallMax) { fehler("Abfallbehaelter fast voll (%.0f von %.0f ml), bitte leeren", beh.abfall, beh.abfallMax); return A_FEHLER; }
  status("%s: leeren und Leitung vorfuellen", c.name); ablaufSchritt = 1;
  const bool durch = dyn::an(dyn::DURCH);
  if (durch) sensor.dauer(true);                   // Lampe ab Start; so ist sie beim Leerwert auch schon warm
  float vorfuellen = zurueck[c.titrierPumpe] + dyn::v[dyn::VORF];      // 0 = Leitung ist noch voll
  if (!leeren(zeit.vorLeer)) return A_FEHLER;
  if (vorfuellen > 0 && (!dosiere(c.titrierPumpe, vorfuellen) || !leeren(zeit.vorLeer))) return A_FEHLER;
  // Ab hier ist die Leitung voll: bei jedem Ausgang wieder zurueckziehen
  merkeZurueck(c.titrierPumpe, 0);
  auto lauf = [&]() -> Ausgang {
    ablaufSchritt = 2;
    // Altes Wasser aus der Probenleitung holen; was die Spuelgaenge ohnehin foerdern, zaehlt mit
    for (float alt = schnell ? 0 : dyn::v[dyn::LEITUNG] - mes.spuelVor * spuelMl; alt > 0.05f; ) {
      float ml = min(alt, spuelMl);
      status("%s: Probenleitung spuelen, noch %.1f ml", c.name, alt);
      if (!dosiere(P_PROBE, ml) || !leeren()) return A_FEHLER;
      alt -= ml;
    }
    if (!schnell && !spuelen(mes.spuelVor, id)) return A_FEHLER;
    status("%s: Probe einfuellen", c.name); ablaufSchritt = 3;
    if (!dosiere(P_PROBE, mes.probeMl)) return A_FEHLER;
    ablaufSchritt = 4;
    if (!schnell && !stabil(id, "Probe ruht", dyn::v[dyn::A_S], dyn::v[dyn::A_SW], dyn::an(dyn::A_DYN), false)) return A_FEHLER;
    if (durch) { ruehrDurch = true; ruehrer(true); }   // ab hier laeuft er bis zum Ende von lauf()
    if (c.pufferPumpe >= 0 && !dosiere(c.pufferPumpe, mes.t[id].pufferMl)) return A_FEHLER;
    if (!ruehren(c.pufferPumpe >= 0 ? mes.pufferRuehrMs : mes.mischMs)) return A_FEHLER;
    if (!schnell && !stabil(id, "Probe mischen", dyn::v[dyn::B_S], dyn::v[dyn::B_SW], dyn::an(dyn::B_DYN), true)) return A_FEHLER;
    if (!warte(mes.beruhigMs)) return A_FEHLER;

    // Leerwert NACH dem Puffer: Mg(OH)2-Truebung beim Ca-Test ist damit enthalten
    Licht leer; ablaufSchritt = 5;
    if (!sensor.autoGain(id)) { fehler("%s: zu wenig Licht am Sensor (LED/Position/Truebung?)", c.name); return A_FEHLER; }
    if (!sensor.messe(leer, id)) { fehler("%s: Leerwert fehlgeschlagen", c.name); return A_FEHLER; }

    { Sperre s; kurven[id].start(sensor.typ(), jetzt()); }
    float r0; ablaufSchritt = 6;
    status("%s: Indikator zugeben, Ruehrer laeuft", c.name);
    ruehrer(true);                                 // laeuft bis zum Ende des Mischens in verhaeltnis() durch
    bool drin = c.indikatorPumpe >= 0 ? dosiere(c.indikatorPumpe, mes.t[id].indikatorMl)
                                      : titriere(t, START_HCL_ML);   // Farbe steckt in der HCl
    if (!drin) { ruehrer(false); return A_FEHLER; }
    if (!verhaeltnis(id, leer, t.ml, r0)) return A_FEHLER;
    if (isnan(r0)) { fehler("%s: keine Indikatorfarbe erkannt", c.name); return A_FEHLER; }

    status("%s: Vorlauf %.2f ml", c.name, vorlaufMl); ablaufSchritt = 7;
    float r = r0, basis = r0, portion = max(vorlaufMl / 6, 0.15f);
    vorlaufGut = t.ml;
    while (t.ml < vorlaufMl - 0.001f) {           // Portionen, je ein Kurvenpunkt
      if (!titriere(t, min(vorlaufMl, t.ml + portion))) return A_FEHLER;
      if (t.blasen >= BLASEN_MAX) return A_BLASEN;
      if (!verhaeltnis(id, leer, t.ml, r)) return A_FEHLER;
      if (isnan(r)) { fehler("%s: Farbsignal verloren", c.name); return A_FEHLER; }
      int u = vorlaufUrteil(r, basis, r0);
      if (u == 2) return A_UEBERFAHREN;         // zwischen zwei Portionen umgeschlagen: zu grob fuer ein Ergebnis
      if (u == 1) break;                           // Umschlag beginnt frueher als erwartet: gleich mit Feinschritten weiter
      vorlaufGut = t.ml; basis = r;
    }
    r0 = basis;                                    // der Umschlag zaehlt ab hier, langsames Wandern davor nicht
    { Sperre s; kurve.start(r0, mes.t[id].minAenderung); kurve.punkt(t.ml, r); }
    ablaufSchritt = 8; int pruefungen = 0;
    while (true) {
      // grosse Schritte bis der Umschlag beginnt, dann kleine
      const MessTest &m = mes.t[id];
      float fern = dyn::fern(kurve.naehe());
      // Der Umschlag kann mitten in einem grossen Schritt liegen: nie mehr als 8 % der bisherigen Menge auf einmal
      float grob = max(m.schrittMin, min(m.schrittMax, max(0.08f * t.ml, 0.02f)));
      float ziel = t.ml + max(m.schrittMin + (grob - m.schrittMin) * fern, min(kurve.schrittBoden(maxMl), 0.05f));
      if (ziel > maxMl + 0.001f || kurve.voll()) {
        fehler("%s: kein Farbumschlag bis %.2f ml", c.name, t.ml); return A_FEHLER;
      }
      if (!titriere(t, ziel)) return A_FEHLER;
      if (t.blasen >= BLASEN_MAX) return A_BLASEN;
      if (!verhaeltnis(id, leer, t.ml, r, fern)) return A_FEHLER;
      if (isnan(r)) { fehler("%s: Farbsignal verloren", c.name); return A_FEHLER; }
      status("%s: %.2f ml, Farbwert %.3f", c.name, t.ml, r);
      bool fertig;
      { Sperre s; fertig = kurve.punkt(t.ml, r); if (fertig) endMl = kurve.ergebnis(); }
      // Endpunkt pruefen: kippt die Farbe beim Nachruehren zurueck, war es noch nicht der Endpunkt
      if (fertig && !schnell && dyn::v[dyn::PRUEF] > 0 && pruefungen < 5) {
        float r2; pruefungen++;
        status("%s: Endpunkt pruefen, %.0f s", c.name, dyn::v[dyn::PRUEF]);
        if (!ruehren((uint32_t)(dyn::v[dyn::PRUEF] * 1000)) || !verhaeltnis(id, leer, t.ml, r2, 0)) return A_FEHLER;
        if (isnan(r2)) { fehler("%s: Farbsignal verloren", c.name); return A_FEHLER; }
        if (fabsf(r - r0) - fabsf(r2 - r0) > dyn::v[dyn::TOL]) {
          fertig = false; r = r2;
          Sperre s; kurve.r[kurve.n - 1] = r2;
        }
      }
      if (fertig) return isnan(endMl) ? A_FEHLER : A_OK;
    }
  };
  Ausgang a = lauf();
  ruehrDurch = false; ruehrer(false); sensor.dauer(false);
  if (a == A_OK) bucheErgebnis(id, endMl);         // sofort anzeigen, nicht erst nach dem Leeren
  if (kurven[id].k.zustand == K_LAEUFT) {
    { Sperre s; kurven[id].k.zustand = a == A_OK ? K_FERTIG : K_ABBRUCH; kurven[id].k.endMl = a == A_OK ? endMl : 0; }
    kurven[id].speichern(id);
  }
  if (abbruch) return A_FEHLER;                    // Sofortstopp: nichts mehr bewegen
  if (a == A_UEBERFAHREN) fehler("%s: Umschlag kam zu frueh (%.2f bis %.2f ml)", c.name, vorlaufGut, t.ml);   // Grund sofort zeigen
  else if (a == A_BLASEN) fehler("%s: Luft in der Titrierleitung", c.name);
  status("%s: leeren, Leitung zurueckziehen", c.name); ablaufSchritt = 9;
  bool sauber = leeren();
  sauber = zieheZurueck(c.titrierPumpe) && sauber;
  sauber = sauber && (schnell || spuelen(mes.spuelNach, id));
  if (sauber && zeit.endLeer > 0 && !schnell) { status("%s: Messkammer leersaugen", c.name); sauber = leeren(zeit.endLeer); }
  if (sauber && dyn::an(dyn::SCHUTZ)) {
    status("%s: Schutzbefuellung", c.name);
    sauber = dosiere(P_PROBE, dyn::v[dyn::SCHUTZ_ML]) && (!dyn::an(dyn::SCHUTZ_AB) || leeren(zeit.endLeer));
  }
  return sauber ? a : (a == A_OK ? A_OK : A_FEHLER);
}

// Sind alle Pumpen dieses Tests angeschlossen?
static bool belegt(uint8_t id) {
  const TestCfg &c = TEST[id];
  int8_t noetig[] = { P_PROBE, P_ABWASSER, (int8_t)c.titrierPumpe, c.pufferPumpe, c.indikatorPumpe };
  for (int8_t p : noetig) if (p >= 0 && !pumpen::dran[p]) return false;
  return true;
}
static bool bereit(uint8_t id) {
  const TestCfg &c = TEST[id];
  if (!sensor.ok() && !sensor.begin()) return fehler("Kein AS7341/AS7343 gefunden");
  int8_t noetig[] = { P_PROBE, P_ABWASSER, (int8_t)c.titrierPumpe, c.pufferPumpe, c.indikatorPumpe };
  for (int8_t p : noetig) {
    if (p < 0) continue;
    if (!pumpen::dran[p]) return fehler("%s: Pumpe \"%s\" ist noch nicht angeschlossen", c.name, PUMPE[p].name);
    if (!cfg.pumpeKal[p]) return fehler("Pumpe \"%s\" erst kalibrieren", PUMPE[p].name);
    // Mini-Pumpen mit Getriebe brauchen 1,3 bis 1,5 Mio. Schritte/ml, erst weit darueber ist es ein Eingabefehler
    if (!pumpen::dc[p] && (cfg.schritteProMl[p] > 5000000 || cfg.schritteProMl[p] < 100)) return fehler("Kalibrierung von \"%s\" unplausibel, bitte neu kalibrieren", PUMPE[p].name);
    if (PUMPE[p].reagenz && cfg.rest[p] < FLASCHE_WARN_ML) return fehler("%s fast leer", PUMPE[p].name);
    if (PUMPE[p].reagenz && beh.leer[p]) return fehler("Schlauch von \"%s\" ist leer, erst befuellen", PUMPE[p].name);
  }
  if (id == T_MG && !letzte[T_CA].ok) return fehler("Mg braucht zuerst eine gueltige Ca-Messung");
  return true;
}

static bool messungLauf(uint8_t id);
static bool messung(uint8_t id) {
  messTest = id; messT0 = millis(); ergNeu = false;
  if (jetzt()) { zp.letzt[id] = jetzt(); nvs.putBytes("plan1", &zp, sizeof zp); }
  bool ok = messungLauf(id);
  if (ok) {
    for (int k = 3; k > 0; k--) dauer[id][k] = dauer[id][k - 1];
    dauer[id][0] = (uint16_t)min<uint32_t>((millis() - messT0) / 1000, 65535);
    nvs.putBytes("dau1", dauer, sizeof dauer);
  }
  messTest = -1; planFertig |= 1 << id;
  return ok;
}
static void bucheErgebnis(uint8_t id, float ml) {
  const TestCfg &c = TEST[id];
  float mmol = mmolProLiter(ml, dyn::mol(id), mes.probeMl + dyn::v[dyn::REST]), wert;
  float korr = mmol * cfg.faktor[id];
  if (id == T_KH)      wert = korr * DKH_PRO_MEQ;
  else if (id == T_CA) wert = korr * MG_CA;
  else                 wert = (korr - letzte[T_CA].wert / MG_CA) * MG_MG;
  wert += dyn::offset(id);
  {
    Sperre s;
    letzte[id] = { wert, ml, mmol, jetzt(), true };
    cfg.erwartet[id] = ml;
    auto &h = hist[histN % HISTORIE]; h.test = id; h.wert = wert; h.zeit = jetzt(); histN++;
    fehler_[0] = 0;
  }
  nvs.putBytes("erg1", letzte, sizeof letzte);
  nvs.putBytes("his1", hist, sizeof hist); nvs.putInt("hisN", histN);
  ergNeu = true;
  status("%s = %.2f %s (%.3f ml)", c.name, wert, c.einheit, ml);
}
static bool messungLauf(uint8_t id) {
  const TestCfg &c = TEST[id];
  if (!bereit(id)) return false;
  float vorlauf = min(cfg.erwartet[id] * mes.t[id].vorlauf, cfg.maxMl[id] * 0.9f), ml = NAN;
  if (!letzte[id].ok) vorlauf *= 0.67f;            // noch nie gemessen: der Verbrauch ist nur geschaetzt
  Ausgang a = A_FEHLER;
  for (int i = 0, blasen = 0; i < 3; i++) {
    a = versuch(id, vorlauf, ml);
    if (a == A_UEBERFAHREN) {                      // naechster Versuch hoert vor dem Umschlag auf, auch bei der naechsten Messung
      vorlauf = max(min(vorlaufGut, vorlauf) * 0.8f, 0.2f);
      if (mes.t[id].vorlauf > 0.05f) { Sperre s; cfg.erwartet[id] = vorlauf / mes.t[id].vorlauf; }
    }
    else if (a != A_BLASEN || ++blasen >= 2) break;
  }
  if (a != A_OK) { speichern(); return false; }     // Fehlertext steht schon

  { Sperre s; fehler_[0] = 0; }
  speichern();
  status("%s = %.2f %s (%.3f ml)", c.name, letzte[id].wert, c.einheit, ml);
  return true;
}

static void merkeKal(uint8_t id) { if (jetzt()) { dyn::kalZeit[id] = jetzt(); nvs.putBytes("dynk", dyn::kalZeit, sizeof dyn::kalZeit); } }
// Referenzwert (Tropfentest/Referenzloesung) -> Faktor; wirkt auch auf den letzten Wert
static bool kalibriereTest(uint8_t id, float ref) {
  if (id >= TESTS || !letzte[id].ok || !(ref > 0) || !(letzte[id].mmolRoh > 0)) return false;
  float ziel = ref; ref -= dyn::offset(id);
  if (!(ref > 0)) return false;
  Sperre s;
  float soll = id == T_KH ? ref / DKH_PRO_MEQ : id == T_CA ? ref / MG_CA
             : ref / MG_MG + letzte[T_CA].wert / MG_CA;
  float f = soll / letzte[id].mmolRoh;
  if (f < 0.5f || f > 2.0f) return false;           // unplausibel -> erst Fehler suchen
  cfg.faktor[id] = f;
  letzte[id].wert = ziel;
  merkeKal(id);
  return true;
}
// KH mit Referenz vergleichen: bis 2,5 dKH Abweichung ueber den Offset, darueber ueber die Saeurekonzentration
static bool smartKal(float wahr, float gemessen) {
  if (!(wahr >= 1 && wahr <= 30) || !(gemessen >= 1 && gemessen <= 30)) return false;
  float neu[dyn::FELDER]; memcpy(neu, dyn::v, sizeof neu);
  if (fabsf(wahr - gemessen) <= 2.5f) neu[dyn::OFF_KH] += wahr - gemessen;
  else {
    float a = gemessen - neu[dyn::OFF_KH], b = wahr - neu[dyn::OFF_KH];
    if (!(a > 0.1f && b > 0.1f) || b / a < 0.4f || b / a > 2.5f) return false;
    neu[dyn::MOL_KH] *= b / a;
  }
  if (!dyn::gueltig(neu)) return false;
  {
    Sperre s;
    if (letzte[T_KH].ok && fabsf(letzte[T_KH].wert - gemessen) < 0.006f) {   // Messwert von eben mitziehen
      letzte[T_KH].mmolRoh *= neu[dyn::MOL_KH] / dyn::v[dyn::MOL_KH];
      letzte[T_KH].wert = wahr;
    }
    memcpy(dyn::v, neu, sizeof neu);
  }
  nvs.putBytes("dyn1", dyn::v, sizeof dyn::v);
  nvs.putBytes("erg1", letzte, sizeof letzte);
  merkeKal(T_KH);
  return true;
}

// ------------------------------------------------------------ Reagenzwechsel ----
static bool pumpeKlar(uint8_t p) {
  if (!pumpen::dran[p]) return fehler("Pumpe \"%s\" ist noch nicht angeschlossen", PUMPE[p].name);
  if (!cfg.pumpeKal[p] || !cfg.pumpeKal[P_ABWASSER]) return fehler("Erst diese Pumpe und die Abwasserpumpe kalibrieren");
  return true;
}
// pause = Sekunden zum Flaschentausch, 0 = auf den Knopf warten
static bool wechsel(uint8_t p, uint32_t pause) {
  const char *n = PUMPE[p].name;
  status("%s 1/3: Schlauch leeren", n);
  if (!schlauchLeeren(p)) return false;
  {
    Frage f("Neue Flasche ist angeschlossen");
    uint32_t dauer = pause ? pause : 900, t0 = millis(), letzte = UINT32_MAX;
    if (!pause) status("%s 2/3: Flasche tauschen, dann bestaetigen", n);
    while (!weiter) {
      uint32_t s = (millis() - t0) / 1000;
      if (s >= dauer) { if (pause) break; return fehler("Flaschentausch nicht bestaetigt, Schlauch ist leer"); }
      if (pause && s != letzte) { letzte = s; status("%s 2/3: Flasche tauschen, noch %lu s", n, (unsigned long)(dauer - s)); }
      if (!warte(50)) return false;
    }
  }
  status("%s 3/3: Schlauch befuellen", n);
  if (!schlauchFuellen(p)) return false;
  { Sperre s; cfg.rest[p] = beh.groesse[p]; }
  status("%s: Reagenzwechsel fertig", n);
  return true;
}
// Schlauchvolumen messen: leer pumpen, dann vorwaerts bis zum Tippen am Schlauchende
static bool einmessen(uint8_t p) {
  uint32_t n = lroundf(EINMESS_MAX_ML * cfg.schritteProMl[p]), schritte = 0;
  if (!leeren()) return false;
  merkeLeer(p, true);
  status("%s einmessen 1/2: Schlauch wird leer gepumpt", PUMPE[p].name);
  { Frage f("Schlauch ist leer"); if (!fahreSchritte(p, n, true, &schritte)) return false; }
  if (!warte(500)) return false;
  status("%s einmessen 2/2: Schlauchende beobachten", PUMPE[p].name);
  bool ok;
  { Frage f("Fluessigkeit ist am Schlauchende"); ok = fahreSchritte(p, n, false, &schritte); }
  float ml = schritte / cfg.schritteProMl[p];
  roehrchenMl += ml;                                // vorsichtshalber: es koennte alles im Roehrchen sein
  if (!ok) return false;
  if (schritte >= n) return fehler("Nicht eingemessen: bis %.0f ml nicht bestaetigt", EINMESS_MAX_ML);
  if (ml < 0.03f) return fehler("Nicht eingemessen: zu frueh getippt");
  { Sperre s; beh.schlauch[p] = ml; }
  if (!leeren() || (titrierLeitung(p) && !zieheZurueck(p))) return false;
  merkeLeer(p, false);
  status("%s: Schlauch hat %.3f ml", PUMPE[p].name, ml);
  return true;
}

// Probenleitung Becken -> Roehrchen messen: leer druecken, dann foerdern, bis Wasser am Roehrchen ankommt
static bool einmessenLeitung() {
  uint32_t n = lroundf(EINMESS_LEITUNG_ML * cfg.schritteProMl[P_PROBE]), zurueck = 0, vor = 0;
  if (!leeren()) return false;
  status("Probenleitung 1/2: wird ins Becken zurueckgedrueckt");
  { Frage f("Leitung ist leer"); if (!fahreSchritte(P_PROBE, n, true, &zurueck)) return false; }
  if (!warte(500)) return false;
  status("Probenleitung 2/2: beobachten, wann Wasser im Roehrchen ankommt");
  // In Portionen foerdern und nach jeder abpumpen: wie viel Wasser wirklich in der Leitung fehlte, ist unbekannt.
  // So passt es auch dann ins Roehrchen, wenn niemand tippt oder viel zu weit zurueckgedrueckt wurde.
  uint32_t grenze = min(n, zurueck + (uint32_t)lroundf(5 * cfg.schritteProMl[P_PROBE]));
  {
    Frage f("Wasser ist im Roehrchen");
    while (vor < grenze && !weiter) {
      uint32_t teil = min(grenze - vor, (uint32_t)lroundf(5 * cfg.schritteProMl[P_PROBE])), g = 0;
      roehrchenMl = min(ROEHRCHEN_MAX_ML, roehrchenMl + teil / cfg.schritteProMl[P_PROBE]);
      if (!fahreSchritte(P_PROBE, teil, false, &g)) return false;
      vor += g;
      if (!weiter && !leeren()) return false;
    }
    if (!weiter) return fehler("Probenleitung nicht eingemessen: nicht bestaetigt");
  }
  float ml = vor / cfg.schritteProMl[P_PROBE];
  if (ml < 0.1f) return fehler("Probenleitung nicht eingemessen: zu frueh getippt");
  { Sperre s; dyn::v[dyn::LEITUNG] = ml; }
  nvs.putBytes("dyn1", dyn::v, sizeof dyn::v);
  if (!leeren()) return false;
  status("Probenleitung hat %.1f ml", ml);
  return true;
}

// Pumpe von Hand laufen lassen, auch unkalibriert
static const uint32_t DAUER_MAX_S = 1800;     // Dauerlauf: spaetestens nach 30 min ist Schluss
static void handSekunden(uint8_t id, uint32_t sek, bool rueck) {
  bool dauer = sek == DAUER_MAX_S;
  if (dauer) status("Dauerlauf: %s %s, bis STOPP (hoechstens 30 min)", PUMPE[id].name, rueck ? "zurueck" : "vor");
  else status("Hand: %s %s, %lu s", PUMPE[id].name, rueck ? "zurueck" : "vor", (unsigned long)sek);
  uint32_t n = sek * pumpen::hzVon(id), gefahren = 0;     // DC-Pumpe: 1 Schritt = 1 ms
  weiter = false;
  // Danach ist unbekannt, wie voll das Roehrchen ist und wo die Fluessigkeit im Schlauch steht
  if (id != P_ABWASSER || rueck) roehrchenMl = ROEHRCHEN_MAX_ML;
  if (PUMPE[id].reagenz && rueck) merkeLeer(id, true);
  bool ok = fahreSchritte(id, n, rueck, &gefahren);
  if (PUMPE[id].reagenz && cfg.pumpeKal[id] && !rueck) {
    { Sperre s; cfg.rest[id] = max(0.0f, cfg.rest[id] - gefahren / cfg.schritteProMl[id]); }
    handBewegt(id, gefahren / cfg.schritteProMl[id]);
  }
  if (dauer && abbruch) { { Sperre s; fehler_[0] = 0; } ok = true; }      // STOPP ist hier das normale Ende
  if (ok) status("%s: %s fertig", dauer ? "Dauerlauf" : "Hand", PUMPE[id].name);
}

// Ausgang pruefen: 5 s drehen und die Pins zuruecklesen. Ist eine Pumpe zugeordnet, laeuft sie wie bei der
// Handsteuerung (Tempo, Rampe, DC), auch wenn sie ausgeschaltet ist.
static void portTest(uint8_t k, bool dirHigh) {
  const pumpen::Port &c = pumpen::PORT[k];
  if (c.pin == ruehr.pin) { fehler("%s ist dem Ruehrer zugeordnet", c.name); return; }
  int id = -1;
  for (int i = 0; i < PUMPEN; i++) if (pumpen::port[i] == k) id = i;
  bool dcPumpe = id >= 0 && pumpen::dc[id];
  uint32_t hz = id >= 0 ? pumpen::hzVon(id) : 3000, n = 5 * hz;
  status("Test %s: GPIO %d, dreht 5 s", c.name, c.pin);
  if (id >= 0) {
    bool rueck = dirHigh != pumpen::motor.umkehr[id], war = pumpen::dran[id];
    if (id != P_ABWASSER || rueck) roehrchenMl = ROEHRCHEN_MAX_ML;      // danach unbekannt, wie voll es ist
    if (PUMPE[id].reagenz && rueck) merkeLeer(id, true);
    pumpen::dran[id] = true;
    pumpen::starte(id, n, rueck);
    pumpen::dran[id] = war;
  } else {
    pumpen::motorenAus();
    pumpen::dcModus = false;
    pumpen::starteSchritte(c.pin, n, dirHigh, hz, true);
  }
  int an = pumpen::enHigh ? HIGH : LOW;
  bool en = true, rst = true, andere = true, dir = true;
  uint32_t t0 = millis();
  while (pumpen::laeuft && !abbruch && millis() - t0 < 15000) {
    bool e = digitalRead(c.pin) == an;
    if (pumpen::laeuft) en = en && e;      // DC: der Timer schaltet am Ende selbst ab
    rst = rst && digitalRead(PIN_RST) == HIGH;
    dir = dir && digitalRead(PIN_DIR) == (dirHigh && !dcPumpe ? HIGH : LOW);
    for (auto &q : pumpen::PORT) if (q.pin != c.pin && q.pin != ruehr.pin && digitalRead(q.pin) == an) andere = false;
    delay(20);
  }
  bool ganz = !pumpen::laeuft;
  pumpen::stopp();
  if (id >= 0 && PUMPE[id].reagenz && cfg.pumpeKal[id] && dirHigh == pumpen::motor.umkehr[id]) {
    Sperre z; cfg.rest[id] = max(0.0f, cfg.rest[id] - (n - pumpen::rest) / cfg.schritteProMl[id]);
  }
  if (abbruch) fehler("Abgebrochen");
  else if (!en)     fehler("%s: GPIO %d schaltet nicht (Kurzschluss?)", c.name, c.pin);
  else if (!rst)    fehler("RST (GPIO %d) geht nicht auf HIGH (Kurzschluss?)", PIN_RST);
  else if (!dir)    fehler("DIR (GPIO %d) folgt nicht (Kurzschluss?)", PIN_DIR);
  else if (!andere) fehler("Ein anderer EN-Pin schaltet mit (Kabel vertauscht oder gebrueckt?)");
  else if (!ganz)   fehler("Test %s: Zeitlimit", c.name);
  else status("%s: ESP32 in Ordnung (GPIO %d). Dreht der Motor nicht: Kabel, Platine oder Treiber", c.name, c.pin);
}

// ------------------------------------------------------------- Arbeits-Task ----
static void ausfuehren(const Auftrag &a) {
  switch (a.b) {
    case B_TEST: planMaske = 1 << a.id; planFertig = 0; planT0 = millis(); messung(a.id); break;
    case B_ALLE:
    case B_PLAN:
      planMaske = 0; planFertig = 0; planT0 = millis();
      for (uint8_t i = 0; i < TESTS; i++) if (belegt(i) && (a.b == B_ALLE || (a.id >> i & 1))) planMaske |= 1 << i;
      { Sperre s; cfg.letzterLauf = jetzt(); }
      speichern();
      {
        bool caOk = false; char erster[128] = "";
        for (uint8_t i = 0; i < TESTS && !abbruch; i++) {
          if (!(planMaske >> i & 1)) continue;       // nicht geplant oder Pumpen fehlen
          if (i == T_MG && !caOk) { planMaske &= ~(1 << i); continue; }   // Mg nie mit altem Ca rechnen
          bool ok = messung(i);
          if (i == T_CA) caOk = ok;
          if (!ok && !erster[0]) strlcpy(erster, fehler_, sizeof erster);
        }
        if (erster[0]) fehler("%s", erster);
      }
      break;
    case B_PUMPE_KAL:
      if (pumpen::dc[a.id]) status("Kalibrierlauf %s: %.1f s", PUMPE[a.id].name, a.wert / 1000.0f);
      else status("Kalibrierlauf %s: %lu Schritte", PUMPE[a.id].name, (unsigned long)a.wert);
      {
        uint32_t n = 0;
        kalId = -1; weiter = false;
        bool ok = fahreSchritte(a.id, a.wert, false, &n);
        if (!ok && abbruch && n >= 100) {            // STOPP: mit den gefahrenen Schritten laesst sich auch kalibrieren
          { Sperre s; fehler_[0] = 0; }
          status("Kalibrierlauf nach %lu %s gestoppt - Menge eintragen", (unsigned long)n, pumpen::dc[a.id] ? "ms" : "Schritten");
          ok = true;
        } else if (ok) status("Kalibrierlauf fertig - Menge eintragen");
        if (ok) { kalN = n; kalId = a.id; }
      }
      break;
    case B_ENTLUEFTEN:                               // 2 ml ins Roehrchen, danach leeren
      if (!pumpeKlar(a.id)) break;
      status("Entluefte %s", PUMPE[a.id].name);
      if (!leeren() || !dosiere(a.id, 2.0f + (titrierLeitung(a.id) ? zurueck[a.id] : 0))) break;
      // Titrierleitungen muessen im Ruhezustand zurueckgezogen sein
      if (!leeren()) break;
      if (titrierLeitung(a.id) && !zieheZurueck(a.id)) break;
      merkeLeer(a.id, false); status("Entlueften fertig");
      break;
    case B_LEEREN:
      if (!cfg.pumpeKal[P_ABWASSER]) { fehler("Erst die Abwasserpumpe kalibrieren"); break; }
      status("Leere Roehrchen"); if (leeren()) status("Roehrchen leer");
      break;
    case B_SENSOR:
      if (!sensor.ok() && !sensor.begin()) { fehler("Kein AS7341/AS7343 gefunden"); break; }
      { bool hell = sensor.autoGain(T_KH);
        bool wirkt = sensor.ledWirkt(T_KH);
        status("%s: Verstaerkungsstufe %d, Licht %s, LED %s", sensor.name, sensor.gain, hell ? "ok" : "ZU SCHWACH/ZU HELL", wirkt ? "ok" : "OHNE WIRKUNG");
        sensor.led(true); warte(3000); sensor.led(false); }   // zum Hinschauen
      break;
    case B_HANDSEK:   handSekunden(a.id, a.wert >> 1, a.wert & 1); break;
    case B_PORT:      portTest(a.id, a.wert); break;
    case B_WECHSEL:   if (pumpeKlar(a.id)) wechsel(a.id, a.wert); break;
    case B_EINMESSEN: if (pumpeKlar(a.id)) { if (a.id == P_PROBE) einmessenLeitung(); else einmessen(a.id); } break;
    case B_MANUELL: {                                 // Handbetrieb, wert = Mikroliter (negativ = rueckwaerts)
      if (!cfg.pumpeKal[a.id]) { fehler("Erst %s kalibrieren", PUMPE[a.id].name); break; }
      float ml = (int32_t)a.wert / 1000.0f;
      status("Hand: %s %.2f ml %s", PUMPE[a.id].name, fabsf(ml), ml < 0 ? "zurueck" : "vor");
      float vorher = roehrchenMl;
      if (ml < 0) handBewegt(a.id, ml);               // rueckwaerts sofort merken, auch wenn abgebrochen wird
      if (!dosiere(a.id, ml)) break;
      if (ml > 0) handBewegt(a.id, ml);
      if (a.id == P_ABWASSER && ml > 0) { float weg = min(vorher, ml); Sperre s; beh.abfall += weg; roehrchenMl = max(0.0f, vorher - weg); }
      status("Hand: %s fertig, Roehrchen ca. %.1f ml", PUMPE[a.id].name, roehrchenMl);
      break; }
    case B_TESTML: {                                  // Probelauf in ein Messgefaess, wert = Mikroliter
      if (!cfg.pumpeKal[a.id]) { fehler("Erst %s kalibrieren", PUMPE[a.id].name); break; }
      float ml = a.wert / 1000.0f;
      status("Probelauf %s: %.2f ml", PUMPE[a.id].name, ml);
      if (fahreSchritte(a.id, lroundf(ml * cfg.schritteProMl[a.id]), false)) {
        if (PUMPE[a.id].reagenz) { Sperre s; cfg.rest[a.id] = max(0.0f, cfg.rest[a.id] - ml); }
        handBewegt(a.id, ml);
        status("Probelauf %s: %.2f ml fertig", PUMPE[a.id].name, ml);
      }
      break; }
    case B_SCHLAUCH:
      if (!pumpeKlar(a.id)) break;
      status("%s: Schlauch %s", PUMPE[a.id].name, a.wert ? "befuellen" : "leeren");
      if (a.wert ? schlauchFuellen(a.id) : schlauchLeeren(a.id)) status("%s: Schlauch %s", PUMPE[a.id].name, a.wert ? "befuellt" : "leer");
      break;
    case B_LIVE:                                      // endet, wenn die Seite nicht mehr nachfragt
      if (!sensor.ok() && !sensor.begin()) { fehler("Kein AS7341/AS7343 gefunden"); break; }
      liveAn = true;
      do {
        bool voll, an = liveLed;
        if (!sensor.live(an, voll)) { fehler("Sensor antwortet nicht"); break; }
        Sperre s;
        memcpy(bild.roh, sensor.roh, sizeof bild.roh); bild.gain = sensor.gain; bild.led = an; bild.voll = voll; bild.nr++;
      } while (!abbruch && (int32_t)(liveBis - millis()) > 0);
      liveAn = false;
      break;
  }
}
static void bearbeiten(const Auftrag &a) {
  abbruch = false; { Sperre s; fehler_[0] = 0; }
  if (!ruehrenErlaubt(a.b)) { ruehrHand = false; ruehrer(false); }
  if (a.b != B_LIVE && a.b != B_SENSOR) pumpen::treiberWach(pumpen::wachAuftrag, true);
  const bool bewegt = a.b != B_LIVE && a.b != B_SENSOR;
  if (bewegt) nvs.putFloat("rohr", ROEHRCHEN_MAX_ML);     // Strom weg mitten im Auftrag: Stand unbekannt
  ausfuehren(a);
  if (bewegt) nvs.putFloat("rohr", roehrchenMl);          // sonst bleibt der Stand ueber einen Neustart bekannt
  if (a.b != B_LIVE && a.b != B_SENSOR) speichern();      // Fuellstaende
  if (!ruehrHand) ruehrer(false);
  ruehrDurch = false; sensor.dauer(false); pumpen::stopp();
  pumpen::treiberWach(pumpen::wachAuftrag, false);   // Stillstand: alle Motoren stromlos
  if (fehler_[0]) status("Gestoppt");
}
static void arbeitsTask(void *) {
  Auftrag a;
  for (;;) {
    if (xQueueReceive(auftraege, &a, portMAX_DELAY) != pdTRUE) continue;
    bearbeiten(a);
    beschaeftigt = false; ablaufSchritt = 0; planMaske = 0; planFertig = 0;
  }
}
// Messeinstellungen, die waehrend eines Laufs gespeichert wurden: gelten erst danach, damit sich eine laufende
// Messung nicht mittendrin aendert. Alles hier nur aus loop()/Webserver aufrufen.
static struct { bool feld[dyn::FELDER], dynDa, messDa; float v[dyn::FELDER]; MessCfg m; ZeitCfg z; } vormerk = {};
static void dynStand(float *z) { for (int i = 0; i < dyn::FELDER; i++) z[i] = vormerk.feld[i] ? vormerk.v[i] : dyn::v[i]; }
static const MessCfg &messStand() { return vormerk.messDa ? vormerk.m : mes; }
static const ZeitCfg &zeitStand() { return vormerk.messDa ? vormerk.z : zeit; }
static void vormerkUebernehmen() {
  if (beschaeftigt || !(vormerk.dynDa || vormerk.messDa)) return;
  float d[dyn::FELDER]; dynStand(d);
  MessCfg m = messStand(); ZeitCfg z = zeitStand();
  if (dyn::gueltig(d) && messGueltig(m, d) && zeitGueltig(z, d)) {
    Sperre s;
    memcpy(dyn::v, d, sizeof d); mes = m; zeit = z;
    for (int i = 0; i < TESTS; i++) cfg.maxMl[i] = min(cfg.maxMl[i], platzMl(mes, i));
  }
  memset(&vormerk, 0, sizeof vormerk);
  nvs.putBytes("dyn1", dyn::v, sizeof dyn::v);
  nvs.putBytes("mes1", &mes, sizeof mes); nvs.putBytes("zeit1", &zeit, sizeof zeit);
  speichern();
}
// Nur aus loop()/Webserver aufrufen
static bool beauftrage(Befehl b, uint8_t id = 0, uint32_t wert = 0) {
  if (beschaeftigt) return false;
  vormerkUebernehmen();
  aktuell = b; beschaeftigt = true;
  Auftrag a{ b, id, wert };
  if (xQueueSend(auftraege, &a, 0) == pdTRUE) return true;
  beschaeftigt = false; return false;
}
