/*
 * Frostfutter-Automat – ESP32 Firmware
 *
 *  - Dosierpumpe (H-Brücke, vor/rück, getrennt kalibrierbar)
 *  - Rührer (H-Brücke, PWM-Geschwindigkeit, beide Richtungen, unabhängig steuerbar)
 *  - Vor jeder Dosierung einstellbare Rührzeit
 *  - Zeitplan (NTP), Füllstandsberechnung, Rücksaugen
 *  - NTC-Temperaturfühler (R25, B-Wert, Festwiderstand, Offset-/2-Punkt-Kalibrierung)
 *  - 2x WS2812B 8x8 Panels (Standard GPIO 23)
 *  - Alle GPIOs frei einstellbar
 *  - Weboberfläche (als App auf dem Handy-Startbildschirm nutzbar), OTA-Update
 */
#include <Arduino.h>
#include <algorithm>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <Update.h>
#include <ESPAsyncWebServer.h>
#include <Adafruit_NeoPixel.h>
#include <deque>
#include <time.h>

#include "config.h"
#include "motor.h"
#include "web_ui.h"
#include "web_ui_gz.h"  // dieselbe Oberfläche gzip-gepackt (tools/make_web_gz.py)
#include "pwm.h"
#include "ble.h"
#include "plugs.h"
#include "cloud.h"

#define FW_VERSION "1.11.4"

// Kennung im Firmware-Abbild: das OTA-Update nimmt nur Firmware desselben Gerätetyps an
__attribute__((used)) static const char DEV_MARK[] = "@@DEVTYPE=" DEV_TYPE "@@";

// ======================================================================= Globale Objekte
static AsyncWebServer server(80);
static DNSServer dns;
static Preferences prefs;
static const char* resetText = "";   // Grund des letzten Neustarts
static uint32_t bootCount = 0, brownoutCount = 0;
static uint32_t ledStartAt = 0;      // LEDs erst kurz nach dem Start, dann sanft hochfahren
// LEDs beim Update ruhig halten: Während Flash-Schreibzugriffen wird nichts an die LEDs gesendet
// (die WS2812 halten dann einfach das letzte Bild), und ein Software-Neustart lässt sie an.
static volatile bool otaBusy = false;
static volatile uint32_t otaLastData = 0;
#define LED_HOLD_MAGIC 0x4C454448UL
RTC_NOINIT_ATTR static uint32_t ledHoldMagic;  // überlebt einen Software-Neustart
static bool ledHold = false;
#define LED_START_DELAY 1500
#define LED_RAMP_MS     2500
// Wichtig: den Konstruktor mit Parametern nehmen. Nur er legt beim ESP32 (Core 3.x) den internen
// Mutex an – mit dem leeren Konstruktor macht strip.show() stillschweigend gar nichts.
static Adafruit_NeoPixel strip(0, -1, NEO_GRB + NEO_KHZ800);
static HBridge stirM, pumpM;
static SemaphoreHandle_t mtx;

static std::deque<String> cmdQueue;   // Befehle aus dem Webserver
static String pendingConfig;          // neue Konfiguration aus dem Webserver
static String statusCache = "{}";
static String configCache = "{}";
static bool configDirty = true;

// ======================================================================= Laufzeitzustand
enum Phase { P_IDLE, P_PRESTIR, P_SETTLE, P_PUMP, P_RETRACT, P_MANUAL, P_CAL };
static const char* PHASE_ID[] = {"idle", "prestir", "settle", "pump", "retract", "manual", "cal"};
static const char* PHASE_TXT[] = {"Bereit", "Rühren vor Dosierung", "Beruhigen", "Dosieren",
                                  "Rücksaugen", "Pumpe manuell", "Kalibrierlauf"};

struct Run {
  Phase    ph = P_IDLE;
  uint32_t t0 = 0;
  uint32_t dur = 0;     // ms
  float    ml = 0;      // Dosiermenge (netto)
  int      dir = 1;     // Pumpenrichtung manuell/Kalibrierung
  int      speed = 100;
  String   src;
} run;
static float pendingMl = 0;

struct ManualStir {
  bool     active = false;
  int      speed = 0;
  uint8_t  dir = DIR_FWD;
  uint32_t until = 0;  // 0 = endlos
} mstir;

struct NtcState {
  float mv = NAN, r = NAN, raw = NAN, t = NAN;
  bool  fault = true, alarm = false;
  // Plausibilitätsfilter
  float    lastT = NAN;   // letzter angenommener Einzelwert (ungeglättet)
  float    candT = NAN;   // verworfener Wert, der sich evtl. als echt herausstellt
  uint8_t  candN = 0;     // wie oft hintereinander ein ähnlicher "Sprung"-Wert kam
  uint8_t  outN = 0;      // wie oft hintereinander außerhalb des Messbereichs
  float    noise = 0;     // gleitender Zähler verworfener Werte (~letzte Minute)
  uint32_t spikes = 0;    // verworfene Werte seit dem Start
  bool     noisy = false;
} ntcs[MAX_NTC];

// mV -> Temperatur ohne Offset (NAN, wenn außerhalb des Messbereichs)
static float ntcMvToRaw(const NtcCfg& c, float v, float* rOut = nullptr) {
  float vcc = cfg.vccMv;
  if (isnan(v) || v < 15 || v > min(vcc - 15, 3150.0f)) return NAN;
  float r = c.ntcToGnd ? c.rSeries * v / (vcc - v) : c.rSeries * (vcc - v) / v;
  if (rOut) *rOut = r;
  float invT = 1.0f / 298.15f + logf(r / c.r25) / c.beta;
  return 1.0f / invT - 273.15f;
}

struct Stats {
  float    remaining = 0;
  float    retracted = 0;   // aktuell zurückgesaugte Menge (wird bei nächster Dosierung vorgepumpt)
  float    todayMl = 0;
  int      todayYday = -1;
  uint32_t total = 0;
  uint32_t lastDose = 0;
  float    lastMl = 0;
} stats;

struct Cal {
  bool  done = false;
  int   dir = 0;      // 0 = vor, 1 = rück
  float sec = 0;
} cal;

static bool     coolOn = false;     // Kühlung angefordert (Hysterese)
static int      coolPwr = 0;        // Peltier-Leistung %
static String   coolState = "aus";
static bool     hotTrip = false;    // Übertemperatur heiße Seite
static bool     coolFail = false;   // Peltier läuft auf Volllast, Kammer wird aber nicht kalt
static uint32_t coolHighSince = 0;
static String   emergText = "";     // Notfall-Grund, leer = kein Notfall
static bool     emergAck = false;   // Ton quittiert
static int      fanPct = 0;
static uint32_t fanKickUntil = 0;
static uint32_t fanTestUntil = 0;
static bool     alarmActive = false;
static bool     resLow = false;
static bool     rebootNeeded = false;
static bool     apMode = false;
static uint32_t apStaOkSince = 0;
static uint32_t staLostSince = 0;

// Bluetooth
static uint32_t bleT0 = 0;          // Start von Bluetooth
static uint32_t bleStaSince = 0;    // seit wann WLAN verbunden ist
static String   bleWifiReq;         // WLAN-Daten aus der App (vom BLE-Task)
static String   bleWifiState;       // "", "connecting", "ok", "fail", "key"
static String   bleTrySsid, bleTryPass;
static uint32_t bleTryT0 = 0;
static int      bleLeft = 0;        // Sekunden bis Bluetooth aus
static uint32_t ledTestStart = 0;
static uint32_t rebootAt = 0;
static uint32_t stirIntervalStart = 0;
static String   msg;
static uint32_t msgId = 0;
static int      lastSchedKey = -1;

static void notify(const String& m) {
  msg = m;
  msgId++;
  Serial.println("[info] " + m);
}

// ======================================================================= Hilfsfunktionen
static bool timeValid() { return time(nullptr) > 1700000000; }

static bool localNow(struct tm& t) {
  if (!timeValid()) return false;
  time_t n = time(nullptr);
  localtime_r(&n, &t);
  return true;
}

static String fmtTime(uint32_t epoch, const char* f) {
  if (!epoch) return "–";
  time_t e = epoch;
  struct tm t;
  localtime_r(&e, &t);
  char b[32];
  strftime(b, sizeof b, f, &t);
  return b;
}

static int signedSpeed(uint8_t dir, int speed) {
  if (dir == DIR_REV) return -speed;
  if (dir == DIR_ALT) {
    uint32_t per = max<uint16_t>(1, cfg.stirAltSec);
    return ((millis() / 1000 / per) & 1) ? -speed : speed;
  }
  return speed;
}

static void saveStats() {
  prefs.putFloat("rem", stats.remaining);
  prefs.putFloat("retr", stats.retracted);
  prefs.putFloat("today", stats.todayMl);
  prefs.putInt("yday", stats.todayYday);
  prefs.putUInt("total", stats.total);
  prefs.putUInt("last", stats.lastDose);
  prefs.putFloat("lastMl", stats.lastMl);
}

static void loadStats() {
  stats.remaining = prefs.getFloat("rem", cfg.reservoirMl);
  stats.retracted = prefs.getFloat("retr", 0);
  stats.todayMl = prefs.getFloat("today", 0);
  stats.todayYday = prefs.getInt("yday", -1);
  stats.total = prefs.getUInt("total", 0);
  stats.lastDose = prefs.getUInt("last", 0);
  stats.lastMl = prefs.getFloat("lastMl", 0);
}

// ======================================================================= Dosierablauf
static void enterPhase(Phase p, uint32_t durMs) {
  run.ph = p;
  run.t0 = millis();
  run.dur = durMs;
}

// Schlauch leer ziehen (Pumpe rückwärts). Ohne Rückwärts-Kalibrierung wird die Vorwärts-Förderrate genommen.
static bool startRetract() {
  if (!cfg.retract || cfg.retractMl <= 0) return false;
  float rate = cfg.mlsRev > 0 ? cfg.mlsRev : cfg.mlsFwd;
  if (rate <= 0) return false;
  if (cfg.mlsRev <= 0) notify("Hinweis: Pumpe rückwärts nicht kalibriert – Vorwärtswert wird verwendet");
  enterPhase(P_RETRACT, (uint32_t)(cfg.retractMl / rate * 1000.0f));
  pumpM.setTarget(-cfg.pumpSpeed);
  stats.retracted = cfg.retractMl;
  return true;
}

static void startPumpPhase() {
  float pumpMl = run.ml + stats.retracted;  // zurückgesaugten Schlauchinhalt wieder vorpumpen
  enterPhase(P_PUMP, (uint32_t)(pumpMl / cfg.mlsFwd * 1000.0f));
  pumpM.setTarget(cfg.pumpSpeed);
}

static bool startDose(float ml, const String& src) {
  if (ml <= 0) return false;
  if (cfg.mlsFwd <= 0) {
    notify("Pumpe vorwärts ist nicht kalibriert – Dosierung abgebrochen");
    return false;
  }
  if (!pumpM.ready()) {
    notify("Pumpen-Pins nicht konfiguriert");
    return false;
  }
  if (ml > cfg.maxDoseMl) {
    notify("Menge auf Maximum " + String(cfg.maxDoseMl, 1) + " ml begrenzt");
    ml = cfg.maxDoseMl;
  }
  if (run.ph != P_IDLE) {
    pendingMl += ml;
    notify("Dosierung eingereiht (" + String(ml, 1) + " ml)");
    return true;
  }
  run.ml = ml;
  run.src = src;
  if (cfg.preStirSec > 0 && stirM.ready())
    enterPhase(P_PRESTIR, (uint32_t)(cfg.preStirSec * 1000));
  else if (cfg.settleSec > 0)
    enterPhase(P_SETTLE, (uint32_t)(cfg.settleSec * 1000));
  else
    startPumpPhase();
  plugsFeedStart();
  notify("Dosierung gestartet: " + String(ml, 1) + " ml (" + src + ")");
  return true;
}

static void finishRun() {
  pumpM.stopNow();
  run.ph = P_IDLE;
  if (pendingMl > 0) {
    float m = pendingMl;
    pendingMl = 0;
    startDose(m, "Warteschlange");
  }
}

static void abortAll() {
  pumpM.stopNow();
  pendingMl = 0;
  mstir.active = false;
  if (run.ph != P_IDLE) notify("Abgebrochen");
  run.ph = P_IDLE;
}

static void doseUpdate() {
  if (run.ph == P_IDLE) return;
  uint32_t el = millis() - run.t0;
  if (el < run.dur && !(run.ph == P_MANUAL && run.dur == 0)) return;

  switch (run.ph) {
    case P_PRESTIR:
      if (cfg.settleSec > 0) enterPhase(P_SETTLE, (uint32_t)(cfg.settleSec * 1000));
      else startPumpPhase();
      break;
    case P_SETTLE:
      startPumpPhase();
      break;
    case P_PUMP: {
      pumpM.stopNow();
      stats.retracted = 0;
      stats.remaining = max(0.0f, stats.remaining - run.ml);
      stats.todayMl += run.ml;
      stats.total++;
      stats.lastMl = run.ml;
      if (timeValid()) stats.lastDose = time(nullptr);
      notify("Dosiert: " + String(stats.lastMl, 1) + " ml");
      if (!startRetract()) finishRun();
      saveStats();
      break;
    }
    case P_RETRACT:
      finishRun();
      break;
    case P_MANUAL:
      if (run.dur == 0 && el < 600000) return;  // "endlos" max. 10 min Sicherheit
      finishRun();
      break;
    case P_CAL:
      cal.done = true;
      cal.dir = run.dir > 0 ? 0 : 1;
      cal.sec = el / 1000.0f;
      finishRun();
      notify("Kalibrierlauf fertig – gepumpte Menge messen und eintragen");
      break;
    default:
      finishRun();
  }
}

static float runProgress() {
  if (run.ph == P_IDLE || run.dur == 0) return 0;
  return min(1.0f, (millis() - run.t0) / (float)run.dur);
}

// ======================================================================= Rührer
// Läuft gerade ein Rührer-Zeitfenster? Liefert dessen Index oder -1. Fenster über Mitternacht zählen zum Starttag.
static int stirSchedActive() {
  struct tm t;
  if (!localNow(t)) return -1;
  int nowMin = t.tm_hour * 60 + t.tm_min;
  int today = (t.tm_wday + 6) % 7;  // Mo = 0
  for (int i = 0; i < MAX_STIR_SCHED; i++) {
    const StirSchedCfg& e = cfg.stirSched[i];
    if (!e.enabled || !e.dur) continue;
    int end = e.min + e.dur;
    if ((e.days >> today) & 1 && nowMin >= e.min && nowMin < end) return i;
    int yday = (today + 6) % 7;  // gestern gestartet, läuft über Mitternacht
    if (end > 1440 && (e.days >> yday) & 1 && nowMin < end - 1440) return i;
  }
  return -1;
}

static int stirTarget() {
  bool doseStir = run.ph == P_PRESTIR ||
                  (cfg.stirDuringDose && (run.ph == P_PUMP || run.ph == P_RETRACT));
  if (doseStir) return signedSpeed(cfg.preStirDir, cfg.preStirSpeed);
  if (run.ph == P_SETTLE) return 0;

  if (mstir.active) {
    if (mstir.until && (int32_t)(millis() - mstir.until) >= 0) mstir.active = false;
    else return signedSpeed(mstir.dir, mstir.speed);
  }
  int si = stirSchedActive();
  if (si >= 0) return signedSpeed(cfg.stirSched[si].dir, cfg.stirSched[si].speed);
  switch (cfg.stirMode) {
    case 1:
      return signedSpeed(cfg.stirDir, cfg.stirSpeed);
    case 2: {
      uint32_t cyc = (uint32_t)cfg.stirOnSec + cfg.stirOffSec;
      uint32_t pos = ((millis() - stirIntervalStart) / 1000) % max<uint32_t>(1, cyc);
      return pos < cfg.stirOnSec ? signedSpeed(cfg.stirDir, cfg.stirSpeed) : 0;
    }
    default:
      return 0;
  }
}

// ======================================================================= NTC
static void ntcUpdate() {
  for (int i = 0; i < MAX_NTC; i++) {
    NtcCfg& c = cfg.ntc[i];
    NtcState& s = ntcs[i];
    if (!c.enabled || c.pin < 0) {
      s = NtcState();
      continue;
    }
    // Messungen über ca. 2 ms verteilen (mehrere PWM-Perioden von Peltier/Lüfter), sortieren und
    // nur die mittlere Hälfte mitteln: Ausreißer durch Störspitzen (PWM, WLAN) fallen so heraus.
    int ns = constrain((int)cfg.adcSamples, 1, 64);
    uint16_t smp[64];
    for (int k = 0; k < ns; k++) {
      smp[k] = analogReadMilliVolts(c.pin);
      if (ns > 1) delayMicroseconds(37);
    }
    std::sort(smp, smp + ns);
    int lo = ns / 4, hi = ns - ns / 4;
    if (hi <= lo) { lo = 0; hi = ns; }
    uint32_t sum = 0;
    for (int k = lo; k < hi; k++) sum += smp[k];
    float mv = sum / (float)(hi - lo);
    s.noise *= 0.99f;  // Aufruf alle 0,5 s -> Zähler klingt in ca. 1 min ab

    // Plausibilität: Ein Wert, der sich schneller als ntcMaxRate °C/s ändert, kann physikalisch nicht stimmen
    // (Wackelkontakt, Kondenswasser, Störspitze). Er wird verworfen, der letzte gute Wert bleibt stehen.
    // Kommt derselbe neue Wert aber 3 s lang immer wieder, ist er echt (z.B. Fühler umgesteckt) und wird übernommen.
    float tNow = ntcMvToRaw(c, mv);
    bool reject = false, resync = false;
    if (isnan(tNow)) {  // außerhalb des Messbereichs: erst nach 3 Messungen (1,5 s) als Fühlerfehler werten
      if (++s.outN < 3 && !s.fault) reject = true;
      else {  // dauerhaft -> echter Fehler; die vorher verworfenen zählen nicht als Störung
        if (!s.fault) {
          uint8_t k = min<uint8_t>(s.outN - 1, (uint8_t)std::min<uint32_t>(255, s.spikes));
          s.spikes -= k;
          s.noise = max(0.0f, s.noise - k);
        }
        s.outN = 3;
        s.mv = mv, resync = true;
      }
    } else {
      s.outN = 0;
      if (cfg.ntcMaxRate > 0 && !s.fault && !isnan(s.lastT) && fabsf(tNow - s.lastT) > max(1.0f, cfg.ntcMaxRate * 0.5f)) {
        if (!isnan(s.candT) && fabsf(tNow - s.candT) <= max(1.0f, cfg.ntcMaxRate * 0.5f)) s.candN++;
        else s.candN = 1;
        s.candT = tNow;
        if (s.candN >= 6) {  // 3 s stabil auf neuem Wert -> echt; die vorher verworfenen zählen nicht als Störung
          resync = true;
          uint8_t k = min<uint8_t>(s.candN - 1, (uint8_t)min<uint32_t>(255, s.spikes));
          s.spikes -= k;
          s.noise = max(0.0f, s.noise - k);
        }
        else reject = true;
      } else {
        s.candN = 0;
        s.candT = NAN;
      }
    }
    if (reject) {
      s.spikes++;
      s.noise += 1;
    } else {
      // Glättung: Zeitkonstante ntcSmoothSec (Aufruf alle 0,5 s)
      float a = cfg.ntcSmoothSec ? 0.5f / (cfg.ntcSmoothSec + 0.5f) : 1.0f;
      if (isnan(s.mv) || resync || s.fault) s.mv = mv;
      else s.mv += (mv - s.mv) * a;
      s.candN = 0;
      s.candT = NAN;
      s.lastT = tNow;
      float r = NAN;
      float raw = ntcMvToRaw(c, s.mv, &r);
      if (isnan(raw)) {  // offen, Kurzschluss oder ADC am Anschlag
        s.fault = true;
        s.r = s.raw = s.t = NAN;
      } else {
        s.fault = false;
        s.r = r;
        s.raw = raw;
        s.t = s.raw + c.offset;
      }
    }
    s.noisy = s.noise >= 3;
    s.alarm = c.alarm && (s.fault || s.t < c.tMin || s.t > c.tMax);
  }
}

// ---------------------------------------------------------------- Lüfter-Tacho (optional)
static volatile uint32_t tachoCount = 0;
static void IRAM_ATTR tachoIsr() { tachoCount = tachoCount + 1; }
static int fanRpm = -1;  // -1 = kein Tacho

static void tachoUpdate() {
  if (cfg.fanTachoPin < 0) return;
  static uint32_t last = 0;
  uint32_t now = millis();
  if (now - last < 1000) return;
  noInterrupts();
  uint32_t n = tachoCount;
  tachoCount = 0;
  interrupts();
  fanRpm = (int)(n * 60000UL / max<uint32_t>(1, now - last) / max<uint8_t>(1, cfg.fanPulses));
  last = now;
}

static bool fanRunning() {
  if (cfg.fanPin < 0) return false;
  if (cfg.fanTachoPin >= 0) return fanRpm >= (int)cfg.fanMinRpm;  // echte Drehzahl prüfen
  return fanPct > 0;                                               // ohne Tacho: Lüfter angesteuert
}

// ---------------------------------------------------------------- Kühlung (Peltier)
// Modus 0: Ein/Aus mit Hysterese und Mindestzykluszeit
// Modus 1: PWM proportional zwischen Mindest- und Höchstleistung
// Modus 2: PID mit Teillast-PWM
// Sicherheit: Peltier nur bei laufendem Lüfter, aus bei Fühlerfehler oder Übertemperatur der Warmseite.
static float    pidI = 0, pidLastT = NAN;
static uint32_t pidLast = 0, coolSwitchAt = 0;
static bool     coolDemand = false;  // Kühlung wird angefordert (Lüfter hochfahren)

static void coolOutput(int pwr) {
  coolPwr = pwr;
  if (cfg.coolPin < 0) return;
  uint32_t d = (uint32_t)lroundf(pwr * 255 / 100.0f);
  pwmWrite(cfg.coolPin, CH_PELTIER, cfg.coolInvert ? 255 - d : d);
}

static void coolUpdate() {
  uint32_t now = millis();
  NtcState& s = ntcs[cfg.coolSensor];
  bool hotOk = true;
  if (cfg.hotSensor >= 0 && cfg.ntc[cfg.hotSensor].enabled) {
    NtcState& h = ntcs[cfg.hotSensor];
    if (h.fault || isnan(h.t)) hotOk = false;
    else if (h.t >= cfg.hotMax) hotTrip = true;
    else if (h.t < cfg.hotMax - 10) hotTrip = false;
  }
  String block = "";
  if (cfg.coolPin < 0) block = "kein Pin";
  else if (!cfg.coolEnabled) block = "aus";
  else if (s.fault || isnan(s.t)) block = "Fühlerfehler Kammer";
  else if (!hotOk) block = "Fühlerfehler Warmseite";
  else if (hotTrip) block = "Übertemperatur Warmseite";

  if (block.length()) {
    coolDemand = coolOn = false;
    pidI = 0;
    pidLastT = NAN;
    coolSwitchAt = 0;
    coolState = block;
    coolOutput(0);
    return;
  }

  float h = cfg.coolHyst / 2;
  float pwr = 0;
  if (cfg.coolMode == 2) {  // PID
    float dt = pidLast ? (now - pidLast) / 1000.0f : 0.5f;
    if (dt <= 0 || dt > 5) dt = 0.5f;
    pidLast = now;
    float e = s.t - cfg.coolSet;  // positiv = zu warm
    float dT = isnan(pidLastT) ? 0 : (s.t - pidLastT) / dt;
    pidLastT = s.t;
    pidI = constrain(pidI + cfg.coolKi * e * dt, 0.0f, (float)cfg.coolMaxPwr);
    float u = cfg.coolKp * e + pidI + cfg.coolKd * dT;
    pwr = constrain(u, 0.0f, (float)cfg.coolMaxPwr);
    if (pwr < 1) pwr = 0;
    coolOn = pwr > 0;
  } else {
    bool want = coolOn;
    if (s.t > cfg.coolSet + h) want = true;
    else if (s.t < cfg.coolSet - h) want = false;
    if (want != coolOn) {
      bool cycleOk = cfg.coolMode != 0 || coolSwitchAt == 0 || now - coolSwitchAt >= cfg.coolMinCycle * 1000UL;
      if (cycleOk) {
        coolOn = want;
        coolSwitchAt = now;
      }
    }
    if (coolOn) {
      if (cfg.coolMode == 0) pwr = 100;
      else {
        float f = constrain((s.t - (cfg.coolSet - h)) / cfg.coolBand, 0.0f, 1.0f);
        pwr = cfg.coolMinPwr + (cfg.coolMaxPwr - cfg.coolMinPwr) * f;
      }
    }
  }
  coolDemand = pwr > 0;

  if (coolDemand && !fanRunning()) {
    coolState = cfg.fanTachoPin >= 0 ? "Lüfter dreht nicht – Peltier gesperrt" : "Lüfter aus – Peltier gesperrt";
    coolOutput(0);
    return;
  }
  coolState = coolDemand ? "kühlt" : "Soll erreicht";
  coolOutput((int)lroundf(pwr));

  // Überwachung: lange volle Leistung, Kammer bleibt deutlich über Soll -> Peltier/Kühlkörper defekt
  if (coolPwr >= 80 && s.t > cfg.coolSet + 3) {
    if (!coolHighSince) coolHighSince = now ? now : 1;
    if (cfg.coolFailMin && now - coolHighSince >= cfg.coolFailMin * 60000UL) coolFail = true;
  } else {
    coolHighSince = 0;
    if (s.t <= cfg.coolSet + 1) coolFail = false;
  }
}

// Notfall: Futter zu warm, Peltier aus/gesperrt oder ohne Wirkung. Summer an buzzerPin piept.
static void emergUpdate(uint32_t now) {
  String em = "";
  if (cfg.emergEnabled && cfg.coolEnabled) {
    NtcState& s = ntcs[cfg.coolSensor];
    if (hotTrip) em = "Übertemperatur Warmseite – Peltier abgeschaltet";
    else if (s.fault || isnan(s.t)) em = "Fühlerfehler Kältekammer";
    else if (s.t >= cfg.emergTemp) em = "Futter zu warm: " + String(s.t, 1) + " °C";
    else if (coolFail) em = "Peltier kühlt nicht (seit " + String(cfg.coolFailMin) + " min Volllast)";
    else if (coolState.indexOf("gesperrt") >= 0 || coolState.indexOf("Fehler") >= 0) em = coolState;
  }
  if (em.length() && !emergText.length()) emergAck = false;  // neuer Notfall -> Ton wieder an
  emergText = em;
  if (cfg.buzzerPin >= 0) digitalWrite(cfg.buzzerPin, (em.length() && !emergAck && ((now / 500) & 1)) ? HIGH : LOW);
}

// ---------------------------------------------------------------- Lüfter Warmseite
// Lineare Kennlinie zwischen den Stützpunkten; unter dem ersten Punkt gilt die
// Grunddrehzahl, über dem letzten Punkt der Wert des letzten Punkts.
static int fanCurve(float t) {
  int n = FAN_PTS;
  if (t < cfg.fanT[0]) return 0;
  for (int i = 0; i < n - 1; i++) {
    float t0 = cfg.fanT[i], t1 = cfg.fanT[i + 1];
    if (t <= t1) {
      if (t1 <= t0) return cfg.fanP[i + 1];
      return (int)lroundf(cfg.fanP[i] + (cfg.fanP[i + 1] - cfg.fanP[i]) * (t - t0) / (t1 - t0));
    }
  }
  return cfg.fanP[n - 1];
}

static void fanUpdate() {
  if (cfg.fanPin < 0) return;
  int p = 0;
  if (fanTestUntil && (int32_t)(millis() - fanTestUntil) < 0) p = 100;
  else {
    fanTestUntil = 0;
    if (cfg.fanEnabled) {
      p = cfg.fanBase;
      bool hotCfg = cfg.hotSensor >= 0 && cfg.ntc[cfg.hotSensor].enabled;
      if (hotCfg) {
        NtcState& hs = ntcs[cfg.hotSensor];
        if (hs.fault || isnan(hs.t)) p = 100;  // Fühlerfehler -> sicher volle Drehzahl
        else p = max(p, fanCurve(hs.t));
      }
      if (coolDemand && p < cfg.fanMinCool) p = cfg.fanMinCool;
      if (hotTrip) p = 100;
    }
  }
  p = constrain(p, 0, 100);
  uint32_t now = millis();
  if (p > 0 && fanPct == 0) fanKickUntil = now + 1000;  // Anlaufhilfe: 1 s volle Drehzahl
  fanPct = p;
  int out = (p > 0 && (int32_t)(now - fanKickUntil) < 0) ? 100 : p;
  uint32_t d = (uint32_t)lroundf(out * 255 / 100.0f);
  pwmWrite(cfg.fanPin, CH_FAN, d);
}

// ---------------------------------------------------------------- Zusatzausgang S_LED (L+/L-)
static int auxPctNow = 0;
static bool inWindow(uint16_t on, uint16_t off) {
  struct tm t;
  if (!localNow(t)) return true;
  int m = t.tm_hour * 60 + t.tm_min;
  if (on <= off) return m >= on && m < off;
  return m >= on || m < off;  // über Mitternacht
}
static void auxUpdate() {
  if (cfg.auxPin < 0) return;
  int p = 0;
  if (cfg.auxMode == 1) p = cfg.auxPct;
  else if (cfg.auxMode == 2 && inWindow(cfg.auxOnMin, cfg.auxOffMin)) p = cfg.auxPct;
  auxPctNow = p;
  pwmWrite(cfg.auxPin, CH_AUX, (uint32_t)lroundf(p * 255 / 100.0f));
}

// ======================================================================= LEDs
static const neoPixelType ORDERS[] = {NEO_GRB, NEO_RGB, NEO_BRG, NEO_RBG, NEO_GBR, NEO_BGR};

static void ledsApplyCfg() {
  if (cfg.ledPin < 0) return;
  strip.updateType(ORDERS[cfg.ledOrder] + NEO_KHZ800);
  strip.updateLength(cfg.ledCount);
  strip.setPin(cfg.ledPin);
  strip.begin();
}

static uint32_t dimColor(uint32_t c, float f) {
  uint8_t r = ((c >> 16) & 0xFF) * f, g = ((c >> 8) & 0xFF) * f, b = (c & 0xFF) * f;
  return Adafruit_NeoPixel::Color(r, g, b);
}

static uint32_t mixColor(uint32_t a, uint32_t b, float f) {
  f = constrain(f, 0.0f, 1.0f);
  uint8_t r = ((a >> 16) & 0xFF) + (((int)((b >> 16) & 0xFF) - (int)((a >> 16) & 0xFF)) * f);
  uint8_t g = ((a >> 8) & 0xFF) + (((int)((b >> 8) & 0xFF) - (int)((a >> 8) & 0xFF)) * f);
  uint8_t bb = (a & 0xFF) + (((int)(b & 0xFF) - (int)(a & 0xFF)) * f);
  return Adafruit_NeoPixel::Color(r, g, bb);
}

static bool ledScheduleOn() {
  if (!cfg.ledSched) return true;
  struct tm t;
  if (!localNow(t)) return true;
  int m = t.tm_hour * 60 + t.tm_min;
  if (cfg.ledOnMin <= cfg.ledOffMin) return m >= cfg.ledOnMin && m < cfg.ledOffMin;
  return m >= cfg.ledOnMin || m < cfg.ledOffMin;  // über Mitternacht
}

// Lage einer LED für die Muster: Zeile r (0..7) und Spalte x.
// Panels 8x8: je Panel 8 Zeilen à 8 LEDs, Panels nebeneinander.
// Strip: eine Linie – x = Position, r läuft über die Länge von 0 bis 7 (für Verläufe).
static inline void ledRX(int i, int n, int& r, int& x) {
  if (cfg.ledType == 1) { x = i; r = n > 1 ? (i * 8) / n : 0; }
  else { r = (i % 64) / 8; x = (i / 64) * 8 + i % 8; }
}

static void ledsUpdate() {
  if (cfg.ledPin < 0 || cfg.ledCount == 0) return;
  if (otaBusy) {  // Update läuft: letztes Bild stehen lassen (abgebrochene Übertragung nach 20 s freigeben)
    if (millis() - otaLastData < 20000) return;
    otaBusy = false;
  }
  // Strombegrenzung: bei Vollweiß ca. 60 mA je LED -> Helligkeit so deckeln, dass ledMaxMa nicht überschritten wird
  static uint8_t lastBri = 0;
  uint32_t cap = (uint32_t)cfg.ledMaxMa * 255UL / max<uint32_t>(1, (uint32_t)cfg.ledCount * 60UL);
  uint8_t bri = (uint8_t)min<uint32_t>(cfg.ledBrightness, max<uint32_t>(1, min<uint32_t>(255, cap)));
  // Sanftes Hochfahren nach dem Start: erst LED_START_DELAY ms aus, dann über LED_RAMP_MS heller werden.
  // Verhindert, dass der Einschaltstrom aller LEDs die 5 V einbrechen lässt (Brownout -> Neustart).
  uint32_t since = millis() - ledStartAt;
  if (since < LED_START_DELAY) bri = 0;
  else if (since < LED_START_DELAY + LED_RAMP_MS) bri = (uint8_t)((uint32_t)bri * (since - LED_START_DELAY) / LED_RAMP_MS);
  if (lastBri != bri) {
    strip.setBrightness(bri);
    lastBri = bri;
  }
  uint32_t now = millis();
  int n = cfg.ledCount;
  strip.clear();

  // LED-Test: ein Lauflicht zeigt die Reihenfolge, danach Panel 1 rot / Panel 2 grün
  if (ledTestStart) {
    uint32_t el = now - ledTestStart;
    uint32_t walk = (uint32_t)n * 40;
    if (el < walk) {
      int i = el / 40;
      strip.setPixelColor(i, 0xFFFFFF);
    } else if (el < walk + 3000) {
      if (cfg.ledType == 1) {  // Strip: alle LEDs nacheinander rot, grün, blau
        uint32_t ph = (el - walk) / 1000;
        strip.fill(ph == 0 ? 0xFF0000 : (ph == 1 ? 0x00FF00 : 0x0000FF));
      } else
        for (int i = 0; i < n; i++) strip.setPixelColor(i, i < 64 ? 0xFF0000 : (i < 128 ? 0x00FF00 : 0x0000FF));
    } else {
      ledTestStart = 0;
    }
    strip.show();
    return;
  }

  if (alarmActive && cfg.ledAlarmFx) {
    if ((now / 500) & 1) strip.fill(0xFF0000);
    strip.show();
    return;
  }
  if (!ledScheduleOn()) {
    strip.show();
    return;
  }

  bool dosing = run.ph == P_PRESTIR || run.ph == P_SETTLE || run.ph == P_PUMP || run.ph == P_RETRACT;
  if (dosing && cfg.ledDoseFx) {
    if (run.ph == P_PUMP) {
      int lit = (int)(runProgress() * n + 0.5f);
      for (int i = 0; i < n; i++) strip.setPixelColor(i, i < lit ? 0x0080FF : 0x000814);
    } else if (run.ph == P_RETRACT) {
      strip.fill(0x400040);
    } else {
      // Rühren: drehender Farbverlauf
      strip.rainbow((now * 40) & 0xFFFF, 2);
    }
    strip.show();
    return;
  }

  // Animationen: dieselben Formeln nutzt die Live-Vorschau in der Weboberfläche (web_ui.h, ledPix)
  const float sp = cfg.ledSpeed / 5.0f;
  const float dn = cfg.ledDensity / 5.0f;  // Dichte: 0,2 (weit) .. 2 (eng)
  const float ts = now / 1000.0f;
  switch (cfg.ledMode) {
    case 1:
      strip.fill(cfg.ledColor);
      break;
    case 2:  // Regenbogen läuft über alle LEDs
      for (int i = 0; i < n; i++) {
        uint16_t h = (uint16_t)((uint32_t)(now * 10 * sp) + (uint32_t)(i * 65536.0f * dn / n));
        strip.setPixelColor(i, strip.gamma32(Adafruit_NeoPixel::ColorHSV(h)));
      }
      break;
    case 3: {  // Atmen
      float f = 0.15f + 0.85f * (0.5f + 0.5f * sinf(ts * 1.6f * sp));
      strip.fill(dimColor(cfg.ledColor, f));
      break;
    }
    case 6:  // Welle: helle Bänder wandern schräg über die Panels
      for (int i = 0; i < n; i++) {
        int r, c;
        ledRX(i, n, r, c);
        if (cfg.ledType != 1) c = i % 8;
        float f = 0.1f + 0.9f * (0.5f + 0.5f * sinf((r * 0.9f + c * 0.35f) * dn - ts * 2.5f * sp));
        strip.setPixelColor(i, dimColor(cfg.ledColor, f * f));
      }
      break;
    case 7:  // Eisglitzern: gedimmte Grundfarbe, einzelne LEDs funkeln eisweiß
      for (int i = 0; i < n; i++) {
        uint32_t h = (uint32_t)i * 2654435761UL;
        float ph = ((h >> 16) & 0xFFFF) / 65536.0f * 6.2832f;
        float fr = 1.2f + ((h >> 8) & 0xFF) / 255.0f * 1.5f;
        float s = 0.5f + 0.5f * sinf(ts * sp * fr + ph);
        s = powf(s, 8.0f / dn);  // höhere Dichte = mehr funkelnde LEDs
        uint8_t r0 = ((cfg.ledColor >> 16) & 0xFF) * 0.25f, g0 = ((cfg.ledColor >> 8) & 0xFF) * 0.25f, b0 = (cfg.ledColor & 0xFF) * 0.25f;
        strip.setPixelColor(i, r0 + (200 - r0) * s, g0 + (230 - g0) * s, b0 + (255 - b0) * s);
      }
      break;
    case 8:  // Farbwechsel: alle LEDs gemeinsam durch alle Farben
      strip.fill(strip.gamma32(Adafruit_NeoPixel::ColorHSV((uint16_t)(uint32_t)(now * 4 * sp))));
      break;
    case 9:  // Ozean: Lichtspiel (Kaustik) wie Sonnenlicht im Wasser
      for (int i = 0; i < n; i++) {
        int r, x;
        ledRX(i, n, r, x);
        float v = sinf(x * 0.55f * dn + ts * 1.3f * sp) + sinf(r * 0.7f * dn - ts * 1.1f * sp) + sinf((x + r) * 0.4f * dn + ts * 0.7f * sp);
        float f = (v + 3) / 6;
        f = f * f * f;
        strip.setPixelColor(i, mixColor(0x001450, 0x78DCFF, f));
      }
      break;
    case 10:  // Polarlicht: grün-violette Schleier ziehen über die Panels
      for (int i = 0; i < n; i++) {
        int r, x;
        ledRX(i, n, r, x);
        float b = 0.5f + 0.5f * sinf(r * 0.8f + x * 0.3f * dn + ts * 1.2f * sp + sinf(x * 0.4f + ts * sp));
        float hf = 0.5f + 0.5f * sinf(x * 0.15f * dn - ts * 0.4f * sp);
        uint16_t h = (uint16_t)(21845 + hf * 28000);
        strip.setPixelColor(i, Adafruit_NeoPixel::ColorHSV(h, 255, (uint8_t)(255 * b * b)));
      }
      break;
    case 11: {  // Komet: heller Kopf mit Schweif in der gewählten Farbe
      float pos = fmodf(ts * 8 * sp, (float)n), tail = 3 + 12 / dn;
      for (int i = 0; i < n; i++) {
        float d = fmodf(pos - i + n, (float)n);
        if (d < 1) strip.setPixelColor(i, mixColor(cfg.ledColor, 0xFFFFFF, 0.6f));
        else if (d < tail) {
          float f = 1 - d / tail;
          strip.setPixelColor(i, dimColor(cfg.ledColor, f * f));
        }
      }
      break;
    }
    case 12:  // Sternenhimmel: dunkles Nachtblau, Sterne funkeln
      for (int i = 0; i < n; i++) {
        uint32_t h = (uint32_t)i * 2654435761UL;
        uint32_t c = 0x00020C;
        if ((float)((h >> 4) & 0xFF) < 40 * dn) {
          float ph = ((h >> 16) & 0xFFFF) / 65536.0f * 6.2832f, fr = 0.6f + ((h >> 8) & 0xFF) / 255.0f;
          float s = 0.5f + 0.5f * sinf(ts * sp * fr + ph);
          c = mixColor(c, 0xFFF4E0, 0.15f + 0.85f * s * s * s);
        }
        strip.setPixelColor(i, c);
      }
      break;
    case 13:  // Abendrot: warmer Verlauf von orange (unten) nach violett (oben), atmet sanft
      for (int i = 0; i < n; i++) {
        int r, x;
        ledRX(i, n, r, x);
        float rr = cfg.ledType == 1 ? (n > 1 ? i * 7.0f / (n - 1) : 0) : r;  // Strip: stufenloser Verlauf
        float f = constrain(rr / 7.0f + 0.25f * sinf(ts * 0.3f * sp + (cfg.ledType == 1 ? 0 : (i / 64) * 0.8f)), 0.0f, 1.0f);
        strip.setPixelColor(i, mixColor(0xFF7814, 0x501478, f));
      }
      break;
    case 4: {  // Status
      uint32_t c = 0x00A000;                   // OK: grün
      if (resLow) c = 0xC08000;                 // Vorrat niedrig: gelb
      if (run.ph == P_MANUAL || run.ph == P_CAL) c = 0x0040FF;
      if (apMode) c = ((now / 1000) & 1) ? 0x00A0A0 : 0x003030;  // Setup-Modus: cyan
      strip.fill(c);
      break;
    }
    case 5: {  // Temperatur von Fühler 1: blau (kalt, tMin) -> rot (warm, tMax)
      NtcState& s = ntcs[0];
      if (s.fault || isnan(s.t)) strip.fill((now / 500) & 1 ? 0x808080 : 0);
      else {
        float lo = cfg.ntc[0].tMin, hi = cfg.ntc[0].tMax;
        float f = hi > lo ? constrain((s.t - lo) / (hi - lo), 0.0f, 1.0f) : 0.5f;
        strip.fill(Adafruit_NeoPixel::ColorHSV((uint16_t)(43690 * (1.0f - f))));
      }
      break;
    }
    default:
      break;
  }
  strip.show();
}

// ======================================================================= Zeitplan
static void scheduleUpdate() {
  struct tm t;
  if (!localNow(t)) return;
  if (t.tm_yday != stats.todayYday) {
    stats.todayYday = t.tm_yday;
    stats.todayMl = 0;
    saveStats();
  }
  int key = t.tm_yday * 1440 + t.tm_hour * 60 + t.tm_min;
  if (key == lastSchedKey) return;
  lastSchedKey = key;
  int m = t.tm_hour * 60 + t.tm_min;
  int dayBit = 1 << ((t.tm_wday + 6) % 7);  // Mo = Bit0
  for (int i = 0; i < MAX_SCHED; i++) {
    SchedCfg& s = cfg.sched[i];
    if (s.enabled && s.min == m && (s.days & dayBit)) startDose(s.ml, "Zeitplan " + String(i + 1));
  }
}

static String nextDoseText() {
  struct tm t;
  if (!localNow(t)) return "Uhrzeit nicht synchronisiert";
  static const char* WD[] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
  int nowM = t.tm_hour * 60 + t.tm_min;
  int today = (t.tm_wday + 6) % 7;
  for (int d = 0; d < 8; d++) {
    int wd = (today + d) % 7;
    int best = -1;
    for (int i = 0; i < MAX_SCHED; i++) {
      SchedCfg& s = cfg.sched[i];
      if (!s.enabled || !(s.days & (1 << wd))) continue;
      if (d == 0 && s.min <= nowM) continue;
      if (best < 0 || s.min < cfg.sched[best].min) best = i;
    }
    if (best >= 0) {
      char b[48];
      snprintf(b, sizeof b, "%s %02d:%02d – %.1f ml", d == 0 ? "Heute" : (d == 1 ? "Morgen" : WD[wd]),
               cfg.sched[best].min / 60, cfg.sched[best].min % 60, cfg.sched[best].ml);
      return b;
    }
  }
  return "keine geplant";
}

// ======================================================================= Taster
static void buttonUpdate() {
  if (cfg.buttonPin < 0) return;
  static bool last = false;
  static uint32_t changed = 0;
  bool pressed = digitalRead(cfg.buttonPin) == LOW;
  if (pressed != last && millis() - changed > 50) {
    changed = millis();
    last = pressed;
    if (pressed) {
      if (run.ph != P_IDLE) abortAll();
      else startDose(cfg.defaultMl, "Taster");
    }
  }
}

// ======================================================================= Befehle
static void handleCommand(const String& body) {
  JsonDocument d;
  if (deserializeJson(d, body)) return;
  String c = d["cmd"] | "";

  if (c == "dose") {
    startDose(d["ml"] | cfg.defaultMl, "manuell");
  } else if (c == "abort") {
    abortAll();
  } else if (c == "maint") {
    uint16_t m = d["min"].isNull() ? cfg.maintMin : (uint16_t)constrain(d["min"].as<int>(), 0, 1440);
    plugsMaint(m);
    notify(m ? "Wartung: Pumpen " + String(m) + " min aus" : String("Wartung beendet – Pumpen wieder an"));
  } else if (c == "plug") {
    plugsCmd(d["i"] | -1, d["a"] | -1);
  } else if (c == "stir") {
    mstir.active = true;
    mstir.speed = constrain(d["speed"] | (int)cfg.stirSpeed, 0, 100);
    mstir.dir = constrain(d["dir"] | 0, 0, 2);
    float sec = d["sec"] | 0.0f;
    mstir.until = sec > 0 ? millis() + (uint32_t)(sec * 1000) : 0;
  } else if (c == "stirStop") {
    mstir.active = true;  // manuell "aus" (übersteuert Automatik bis "Automatik" gewählt wird)
    mstir.speed = 0;
    mstir.until = 0;
  } else if (c == "stirAuto") {
    mstir.active = false;
    stirIntervalStart = millis();
  } else if (c == "pump") {
    if (run.ph != P_IDLE) { notify("Pumpe ist beschäftigt"); return; }
    run.dir = (d["dir"] | 0) == 1 ? -1 : 1;
    run.speed = constrain(d["speed"] | (int)cfg.pumpSpeed, 1, 100);
    float sec = d["sec"] | 0.0f;
    enterPhase(P_MANUAL, (uint32_t)(sec * 1000));
    pumpM.setTarget(run.dir * run.speed);
  } else if (c == "pumpStop") {
    if (run.ph == P_MANUAL || run.ph == P_CAL) finishRun();
  } else if (c == "calStart") {
    if (run.ph != P_IDLE) { notify("Pumpe ist beschäftigt"); return; }
    float sec = d["sec"] | cfg.calSec;
    if (sec < 1) sec = 1;
    cfg.calSec = sec;
    configDirty = true;
    run.dir = (d["dir"] | 0) == 1 ? -1 : 1;
    cal.done = false;
    enterPhase(P_CAL, (uint32_t)(sec * 1000));
    pumpM.setTarget(run.dir * cfg.pumpSpeed);
    notify(String("Kalibrierlauf ") + (run.dir > 0 ? "vorwärts" : "rückwärts") + " gestartet");
  } else if (c == "calSave") {
    int dir = d["dir"] | 0;
    float ml = d["ml"] | 0.0f;
    float sec = d["sec"] | ((cal.done && cal.dir == dir) ? cal.sec : cfg.calSec);
    if (ml <= 0 || sec <= 0) { notify("Ungültige Werte"); return; }
    float mls = ml / sec;
    if (dir == 0) cfg.mlsFwd = mls; else cfg.mlsRev = mls;
    configSave();
    configDirty = true;
    cal.done = false;
    notify(String("Kalibrierung ") + (dir == 0 ? "vorwärts" : "rückwärts") + " gespeichert: " + String(mls, 4) + " ml/s");
  } else if (c == "ntcCal") {
    int i = d["idx"] | -1;
    if (i < 0 || i >= MAX_NTC || isnan(ntcs[i].raw)) { notify("Fühler liefert keinen Wert"); return; }
    float ist = d["temp"] | 0.0f;
    cfg.ntc[i].offset = ist - ntcs[i].raw;
    configSave();
    configDirty = true;
    notify("Offset Fühler " + String(i + 1) + ": " + String(cfg.ntc[i].offset, 2) + " °C");
  } else if (c == "refill") {
    stats.remaining = d["ml"] | cfg.reservoirMl;
    saveStats();
    notify("Füllstand gesetzt: " + String(stats.remaining, 0) + " ml");
  } else if (c == "retractNow") {
    if (run.ph != P_IDLE) { notify("Pumpe ist beschäftigt"); return; }
    if (cfg.retractMl <= 0 || (cfg.mlsRev <= 0 && cfg.mlsFwd <= 0)) { notify("Schlauchvolumen bzw. Kalibrierung fehlt"); return; }
    bool en = cfg.retract;
    cfg.retract = true;
    startRetract();
    cfg.retract = en;
    run.ml = 0;
    saveStats();
  } else if (c == "resetLine") {
    stats.retracted = 0;
    saveStats();
  } else if (c == "resetStats") {
    stats.todayMl = 0;
    stats.total = 0;
    saveStats();
  } else if (c == "emergAck") {
    emergAck = true;
  } else if (c == "fanTest") {
    fanTestUntil = millis() + 5000;
  } else if (c == "resetBootStats") {
    prefs.putUInt("boots", 0);
    prefs.putUInt("brown", 0);
    bootCount = brownoutCount = 0;
  } else if (c == "ledTest") {
    ledTestStart = millis();
  } else if (c == "reboot") {
    rebootAt = millis() + 800;
  } else if (c == "factory") {
    LittleFS.remove("/config.json");
    prefs.clear();
    rebootAt = millis() + 800;
  }
}

// Jeder GPIO darf nur einer Funktion gehören
static String pinConflict(const Config& c) {
  struct P { int8_t pin; const char* name; };
  P l[] = {{c.ledPin, "LED-Daten"}, {c.stir.in1, "Rührer IN1"}, {c.stir.in2, "Rührer IN2"}, {c.stir.en, "Rührer EN"},
           {c.pump.in1, "Pumpe IN1"}, {c.pump.in2, "Pumpe IN2"}, {c.pump.en, "Pumpe EN"},
           // ausgeschaltete Fühler belegen keinen Pin
           {c.ntc[0].enabled ? c.ntc[0].pin : (int8_t)-1, "NTC 1"},
           {c.ntc[1].enabled ? c.ntc[1].pin : (int8_t)-1, "NTC 2"},
           {c.ntc[2].enabled ? c.ntc[2].pin : (int8_t)-1, "NTC 3"},
           {c.coolPin, "Peltier"}, {c.fanPin, "Lüfter PWM"}, {c.fanTachoPin, "Lüfter Tacho"},
           {c.auxPin, "Ausgang L+/L−"}, {c.buttonPin, "Taster"}, {c.buzzerPin, "Summer"}};
  const int n = sizeof(l) / sizeof(l[0]);
  for (int i = 0; i < n; i++) {
    if (l[i].pin < 0) continue;
    for (int j = i + 1; j < n; j++)
      if (l[j].pin == l[i].pin)
        return String("GPIO ") + l[i].pin + " doppelt belegt (" + l[i].name + " und " + l[j].name + ")";
  }
  return "";
}

static void applyPendingConfig(const String& body) {
  JsonDocument d;
  if (deserializeJson(d, body)) { notify("Konfiguration ungültig"); return; }
  uint16_t oldCount = cfg.ledCount;
  uint8_t oldOrder = cfg.ledOrder;
  uint8_t oldStirMode = cfg.stirMode;
  static Config backup;  // static: nicht auf dem Stack
  backup = cfg;
  bool needReboot = configFromJson(cfg, d.as<JsonObjectConst>());
  String dup = pinConflict(cfg);
  if (dup.length()) {  // GPIO doppelt vergeben -> nichts übernehmen
    cfg = backup;
    notify("Nicht gespeichert: " + dup);
    return;
  }
  if (needReboot) rebootNeeded = true;
  if (oldCount != cfg.ledCount || oldOrder != cfg.ledOrder) ledsApplyCfg();
  if (oldStirMode != cfg.stirMode) stirIntervalStart = millis();
  configSave();
  configDirty = true;
  notify(rebootNeeded ? "Gespeichert – Neustart nötig, damit Pins/WLAN übernommen werden" : "Gespeichert");
}

// ======================================================================= Status
static void buildStatus() {
  JsonDocument d;
  struct tm t;
  if (localNow(t)) {
    char b[24];
    strftime(b, sizeof b, "%d.%m.%Y %H:%M:%S", &t);
    d["time"] = b;
  } else d["time"] = "";
  d["timeValid"] = timeValid();
  d["uptime"] = millis() / 1000;
  d["heap"] = ESP.getFreeHeap();
  d["fw"] = FW_VERSION;
  d["type"] = DEV_TYPE;
  d["reset"] = resetText;
  d["boots"] = bootCount;
  d["brownouts"] = brownoutCount;

  JsonObject w = d["wifi"].to<JsonObject>();
  w["ap"] = apMode;
  w["sta"] = WiFi.status() == WL_CONNECTED;
  w["ip"] = WiFi.localIP().toString();
  w["apIp"] = WiFi.softAPIP().toString();
  w["rssi"] = WiFi.RSSI();
  w["ssid"] = WiFi.SSID();

  JsonObject bl = d["ble"].to<JsonObject>();
  bl["on"] = bleActive();
  bl["left"] = bleActive() ? bleLeft : 0;
  bl["client"] = bleClientConnected();

  d["phase"] = PHASE_ID[run.ph];
  d["phaseText"] = PHASE_TXT[run.ph];
  d["progress"] = runProgress();
  d["remainSec"] = run.ph == P_IDLE || run.dur == 0 ? 0 : max<int32_t>(0, (int32_t)(run.dur - (millis() - run.t0))) / 1000.0f;
  d["elapsedSec"] = run.ph == P_IDLE ? 0 : (millis() - run.t0) / 1000.0f;
  d["doseMl"] = run.ph >= P_PRESTIR && run.ph <= P_RETRACT ? run.ml : 0;
  d["pendingMl"] = pendingMl;

  d["stir"] = stirM.current();
  d["stirReady"] = stirM.ready();
  d["stirManual"] = mstir.active;
  d["stirSched"] = stirSchedActive();
  d["pump"] = pumpM.current();
  d["pumpReady"] = pumpM.ready();

  plugsStatus(d["plugs"].to<JsonArray>());
  d["maint"] = plugsMaintLeft();

  JsonArray na = d["ntc"].to<JsonArray>();
  for (int i = 0; i < MAX_NTC; i++) {
    JsonObject e = na.add<JsonObject>();
    e["name"] = cfg.ntc[i].name;
    e["enabled"] = cfg.ntc[i].enabled;
    if (!isnan(ntcs[i].t)) e["t"] = roundf(ntcs[i].t * 10) / 10;
    if (!isnan(ntcs[i].raw)) e["raw"] = roundf(ntcs[i].raw * 100) / 100;
    if (!isnan(ntcs[i].r)) e["r"] = (int)ntcs[i].r;
    if (!isnan(ntcs[i].mv)) e["mv"] = (int)ntcs[i].mv;
    e["fault"] = ntcs[i].fault;
    e["noisy"] = ntcs[i].noisy;
    e["spikes"] = ntcs[i].spikes;
    e["alarm"] = ntcs[i].alarm;
  }
  JsonObject co = d["cool"].to<JsonObject>();
  co["enabled"] = cfg.coolEnabled;
  co["pwr"] = coolPwr;
  co["state"] = coolState;
  co["hotTrip"] = hotTrip;
  co["set"] = cfg.coolSet;
  co["sensor"] = cfg.coolSensor;
  co["hotSensor"] = cfg.hotSensor;
  co["hotMax"] = cfg.hotMax;
  co["pidI"] = roundf(pidI * 10) / 10;
  d["fan"] = fanPct;
  d["fanRpm"] = fanRpm;
  d["aux"] = auxPctNow;

  JsonObject r = d["res"].to<JsonObject>();
  r["remaining"] = roundf(stats.remaining * 10) / 10;
  r["capacity"] = cfg.reservoirMl;
  r["low"] = resLow;
  r["retracted"] = stats.retracted;
  d["todayMl"] = roundf(stats.todayMl * 10) / 10;
  d["total"] = stats.total;
  d["lastDose"] = fmtTime(stats.lastDose, "%d.%m. %H:%M");
  d["lastMl"] = stats.lastMl;
  d["nextDose"] = nextDoseText();

  JsonObject c = d["cal"].to<JsonObject>();
  c["done"] = cal.done;
  c["dir"] = cal.dir;
  c["sec"] = cal.sec;

  d["alarm"] = alarmActive;
  JsonObject emo = d["emerg"].to<JsonObject>();
  emo["on"] = emergText.length() > 0;
  emo["text"] = emergText;
  emo["ack"] = emergAck;
  d["msg"] = msg;
  d["msgId"] = msgId;
  d["rebootNeeded"] = rebootNeeded;
  d["cloud"] = serialized(cloud::json());

  String s;
  serializeJson(d, s);
  xSemaphoreTake(mtx, portMAX_DELAY);
  statusCache = s;
  xSemaphoreGive(mtx);
}

static void buildConfigCache() {
  JsonDocument d;
  configToJson(cfg, d.to<JsonObject>(), false);
  String s;
  serializeJson(d, s);
  xSemaphoreTake(mtx, portMAX_DELAY);
  configCache = s;
  xSemaphoreGive(mtx);
}

// ======================================================================= WLAN
static void startAP() {
  if (apMode) return;
  char name[32];
  snprintf(name, sizeof name, DEV_SHORT "-%04X", (uint16_t)(ESP.getEfuseMac() >> 32));
  WiFi.mode(cfg.ssid.length() ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(name, cfg.apPass.c_str());
  dns.start(53, "*", WiFi.softAPIP());
  apMode = true;
  Serial.printf("[wifi] Access-Point '%s' gestartet, IP %s\n", name, WiFi.softAPIP().toString().c_str());
}

static void stopAP() {
  if (!apMode) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apMode = false;
  Serial.println("[wifi] Access-Point beendet");
}

static void wifiBegin() {
  WiFi.persistent(false);
  WiFi.setHostname(cfg.hostname.c_str());
  if (cfg.ssid.length()) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
    Serial.printf("[wifi] Verbinde mit '%s'", cfg.ssid.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
      delay(250);
      Serial.print('.');
    }
    Serial.println();
  }
  if (WiFi.status() == WL_CONNECTED) Serial.printf("[wifi] Verbunden, IP %s\n", WiFi.localIP().toString().c_str());
  else startAP();
  // Mit aktivem Bluetooth muss das WLAN-Modem schlafen dürfen (sonst Absturz), danach volle Leistung
  WiFi.setSleep(bleActive());
  if (MDNS.begin(cfg.hostname.c_str())) MDNS.addService("http", "tcp", 80);
}

static void wifiUpdate() {
  if (apMode) dns.processNextRequest();
  bool sta = WiFi.status() == WL_CONNECTED;
  uint32_t now = millis();
  if (apMode && sta) {
    if (!apStaOkSince) apStaOkSince = now;
    if (now - apStaOkSince > 120000) stopAP();  // nach 2 min stabiler Verbindung AP aus
  } else apStaOkSince = 0;
  if (!apMode && !sta) {
    if (!staLostSince) staLostSince = now;
    if (now - staLostSince > 60000) startAP();  // nach 1 min ohne WLAN Setup-AP an
  } else staLostSince = 0;
}

// ======================================================================= Bluetooth
static String deviceName() {
  char name[32];
  snprintf(name, sizeof name, DEV_SHORT "-%04X", (uint16_t)(ESP.getEfuseMac() >> 32));
  return name;
}

// Aufrufe aus dem BLE-Task: nur puffern, Verarbeitung in loop()
static void bleWifiWrite(const String& json) {
  xSemaphoreTake(mtx, portMAX_DELAY);
  bleWifiReq = json;
  xSemaphoreGive(mtx);
}

static void bleCmdWrite(const String& json) {
  JsonDocument d;
  if (deserializeJson(d, json)) return;
  if (cfg.apPass != (d["key"] | "")) return;  // Setup-Passwort nötig
  xSemaphoreTake(mtx, portMAX_DELAY);
  if (cmdQueue.size() < 20) cmdQueue.push_back(json);
  xSemaphoreGive(mtx);
}

static void bleStart() {
  if (!cfg.bleEnabled) return;
  bleT0 = millis();
  bleBegin(deviceName().c_str(), bleWifiWrite, bleCmdWrite);
}

static void bleUpdate(uint32_t now) {
  if (!bleActive()) return;

  // Neues WLAN aus der App: verbinden testen, erst bei Erfolg speichern
  String req;
  xSemaphoreTake(mtx, portMAX_DELAY);
  req = bleWifiReq;
  bleWifiReq = "";
  xSemaphoreGive(mtx);
  if (req.length() && !bleTryT0) {
    JsonDocument d;
    if (!deserializeJson(d, req)) {
      if (cfg.apPass != (d["key"] | "")) bleWifiState = "key";
      else if (!String(d["ssid"] | "").length()) bleWifiState = "fail";
      else {
        bleTrySsid = d["ssid"] | "";
        bleTryPass = d["pass"] | "";
        Serial.printf("[ble] Teste WLAN '%s'\n", bleTrySsid.c_str());
        WiFi.mode(apMode ? WIFI_AP_STA : WIFI_STA);
        WiFi.disconnect(false);
        WiFi.begin(bleTrySsid.c_str(), bleTryPass.c_str());
        bleTryT0 = now ? now : 1;
        bleWifiState = "connecting";
      }
    }
  }
  bool sta = WiFi.status() == WL_CONNECTED;
  if (bleTryT0) {
    if (sta && WiFi.SSID() == bleTrySsid) {
      cfg.ssid = bleTrySsid;
      cfg.pass = bleTryPass;
      configSave();
      configDirty = true;
      bleWifiState = "ok";
      bleTryT0 = 0;
      Serial.printf("[ble] WLAN gespeichert, IP %s\n", WiFi.localIP().toString().c_str());
    } else if (now - bleTryT0 > 20000) {
      bleWifiState = "fail";
      bleTryT0 = 0;
      if (cfg.ssid.length()) WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());  // altes WLAN wieder
      else if (!apMode) startAP();
    }
  }

  // Abschaltzeit: mit WLAN x s nach Verbindung, ohne WLAN x s nach dem Start
  if (sta && !bleTryT0) {
    if (!bleStaSince) bleStaSince = now;
  } else bleStaSince = 0;
  uint32_t off = bleStaSince ? bleStaSince + cfg.bleWifiSec * 1000UL : bleT0 + cfg.bleNoWifiSec * 1000UL;
  int32_t left = (int32_t)(off - now);
  // Solange die App verbunden ist oder ein WLAN getestet wird, warten (höchstens 5 min nach Start)
  bool busy = bleClientConnected() || bleTryT0;
  if (busy && now - bleT0 < 300000 && left < 3000) left = 3000;
  bleLeft = max<int32_t>(0, left / 1000);
  if (left <= 0) {
    bleEnd();
    WiFi.setSleep(false);
    return;
  }

  JsonDocument i;
  i["name"] = deviceName();
  i["host"] = cfg.hostname;
  i["sta"] = sta;
  i["ip"] = sta ? WiFi.localIP().toString() : String("");
  i["ssid"] = sta ? WiFi.SSID() : cfg.ssid;
  i["ap"] = apMode;
  i["fw"] = FW_VERSION;
  i["type"] = DEV_TYPE;
  i["left"] = bleLeft;
  i["wifi"] = bleWifiState;
  String js;
  serializeJson(i, js);
  bleSetInfo(js);
}

// ======================================================================= Webserver
// Gerätekennung "@@DEVTYPE=<typ>@@" im hochgeladenen Firmware-Abbild suchen (über Blockgrenzen hinweg)
static uint8_t otaType = 0;        // 0 = keine Kennung gefunden, 1 = passt, 2 = anderer Gerätetyp
static char otaFound[17];
static uint8_t otaSt = 0, otaN = 0;
static void otaScanReset() { otaType = 0; otaSt = 0; otaN = 0; otaFound[0] = 0; }
static void otaScan(const uint8_t* d, size_t n) {
  static const char P[] = {'@', '@', 'D', 'E', 'V', 'T', 'Y', 'P', 'E', '='};
  static char buf[17];
  for (size_t k = 0; k < n && otaType != 2; k++) {
    char ch = (char)d[k];
    if (otaSt < sizeof P) {                       // Präfix suchen
      if (ch == P[otaSt]) otaSt++;
      else if (otaSt == 2 && ch == '@') {}        // "@@@..." -> weiter bei "@@"
      else otaSt = ch == '@' ? 1 : 0;
      if (otaSt == sizeof P) otaN = 0;
    } else if (otaSt == sizeof P) {               // Typname a-z
      if (ch >= 'a' && ch <= 'z' && otaN < 16) buf[otaN++] = ch;
      else if (ch == '@' && otaN >= 2) otaSt++;
      else otaSt = ch == '@' ? 1 : 0;
    } else {                                      // zweites '@' am Ende
      if (ch == '@') {
        buf[otaN] = 0;
        if (strcmp(buf, DEV_TYPE) == 0) { if (otaType == 0) otaType = 1; }
        else { strcpy(otaFound, buf); otaType = 2; }
      }
      otaSt = 0;
    }
  }
}

static void collectBody(AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
  if (total > 32768) return;
  if (index == 0) {
    req->_tempObject = malloc(total + 1);
    if (!req->_tempObject) return;
  }
  char* buf = (char*)req->_tempObject;
  if (!buf) return;
  memcpy(buf + index, data, len);
  if (index + len == total) buf[total] = 0;
}

static void setupServer() {
  // Oberfläche gzip-gepackt (~5x kleiner). Mit ETag: hat die App/der Browser sie schon,
  // antwortet der ESP nur mit "304 – unverändert" und die Seite kommt sofort aus dem Speicher.
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* r) {
    if (r->hasHeader("If-None-Match") && r->header("If-None-Match") == INDEX_ETAG) {
      AsyncWebServerResponse* res = r->beginResponse(304);
      res->addHeader("ETag", INDEX_ETAG);
      res->addHeader("Cache-Control", "no-cache");
      r->send(res);
      return;
    }
    AsyncWebServerResponse* res = r->beginResponse(200, "text/html; charset=utf-8", INDEX_HTML_GZ, sizeof(INDEX_HTML_GZ));
    res->addHeader("Content-Encoding", "gzip");
    res->addHeader("ETag", INDEX_ETAG);
    res->addHeader("Cache-Control", "no-cache");
    r->send(res);
  });
  server.on("/manifest.json", HTTP_GET, [](AsyncWebServerRequest* r) {
    r->send(200, "application/manifest+json", MANIFEST_JSON);
  });
  server.on("/icon.svg", HTTP_GET, [](AsyncWebServerRequest* r) {
    r->send(200, "image/svg+xml", ICON_SVG);
  });
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest* r) {
    xSemaphoreTake(mtx, portMAX_DELAY);
    String s = statusCache;
    xSemaphoreGive(mtx);
    r->send(200, "application/json", s);
  });
  // Fernzugriff (MQTT): nur im Heimnetz einstellbar, über die Cloud gesperrt
  server.on("/api/cloud", HTTP_POST, [](AsyncWebServerRequest* r) {
    auto a = [r](const char* k) { return r->hasParam(k, true) ? r->getParam(k, true)->value() : String(); };
    bool ok = cloud::setzen(a("host"), a("port").toInt(), a("user"), a("pass"), a("an") == "1");
    r->send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });
  server.on("/api/config", HTTP_GET, [](AsyncWebServerRequest* r) {
    xSemaphoreTake(mtx, portMAX_DELAY);
    String s = configCache;
    xSemaphoreGive(mtx);
    r->send(200, "application/json", s);
  });
  server.on("/api/config", HTTP_POST, [](AsyncWebServerRequest* r) {
    char* b = (char*)r->_tempObject;
    if (!b) { r->send(400, "application/json", "{\"ok\":false}"); return; }
    xSemaphoreTake(mtx, portMAX_DELAY);
    pendingConfig = b;
    xSemaphoreGive(mtx);
    r->send(200, "application/json", "{\"ok\":true}");
  }, nullptr, collectBody);
  server.on("/api/cmd", HTTP_POST, [](AsyncWebServerRequest* r) {
    char* b = (char*)r->_tempObject;
    if (!b) { r->send(400, "application/json", "{\"ok\":false}"); return; }
    xSemaphoreTake(mtx, portMAX_DELAY);
    if (cmdQueue.size() < 20) cmdQueue.push_back(String(b));
    xSemaphoreGive(mtx);
    r->send(200, "application/json", "{\"ok\":true}");
  }, nullptr, collectBody);

  // Firmware-Update (OTA) über die Weboberfläche
  server.on("/update", HTTP_POST, [](AsyncWebServerRequest* r) {
    if (otaType != 1) {
      String m = otaType == 2 ? String("Falsche Firmware: Die Datei ist für den ") + otaFound + "-Automaten, dieses Gerät ist ein " DEV_NAME "."
                              : String("Falsche Firmware: Die Datei ist keine " DEV_NAME "-Firmware.");
      r->send(400, "text/plain", m);
      return;
    }
    bool ok = !Update.hasError();
    r->send(ok ? 200 : 500, "text/plain", ok ? "OK – Neustart..." : "Update fehlgeschlagen");
    if (ok) rebootAt = millis() + 1000;
    else otaBusy = false;
  }, [](AsyncWebServerRequest* r, const String& fn, size_t index, uint8_t* data, size_t len, bool final) {
    otaLastData = millis();
    if (index == 0) {
      otaBusy = true;
      pumpM.stopNow();
      stirM.stopNow();
      otaScanReset();
      Serial.printf("[ota] Start: %s\n", fn.c_str());
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
    }
    if (otaType == 2) return;  // falscher Gerätetyp erkannt -> Rest verwerfen
    otaScan(data, len);
    if (otaType == 2) {
      Update.abort();
      otaBusy = false;
      Serial.printf("[ota] abgelehnt: Firmware für %s\n", otaFound);
      return;
    }
    if (len && Update.write(data, len) != len) Update.printError(Serial);
    if (final) {
      if (otaType == 0) {
#if DEVICE_PLANKTON
        Update.abort();  // ohne Kennung: keine Plankton-Firmware
        otaBusy = false;
        Serial.println("[ota] abgelehnt: keine Geraetekennung");
        return;
#else
        otaType = 1;     // ältere Frostfutter-Firmware (vor 1.7.0) hat noch keine Kennung
#endif
      }
      if (Update.end(true)) Serial.printf("[ota] Fertig: %u Bytes\n", (unsigned)(index + len));
      else { Update.printError(Serial); otaBusy = false; }
    }
  });

  server.onNotFound([](AsyncWebServerRequest* r) {
    if (r->method() == HTTP_OPTIONS) { r->send(204); return; }
    r->redirect("/");  // Captive Portal im Setup-Modus
  });
  server.begin();
}

// ======================================================================= Setup / Loop
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== " DEV_NAME " " FW_VERSION " ===");
  Serial.println(DEV_MARK);
  mtx = xSemaphoreCreateMutex();

  if (!LittleFS.begin(true)) Serial.println("[fs] LittleFS-Fehler");
  if (!configLoad()) {
    Serial.println("[cfg] Standardkonfiguration wird verwendet");
    configSave();
  }
  if (cfg.coolPin >= 0) {  // Peltier sofort sicher aus, noch vor allem anderen
    pinMode(cfg.coolPin, OUTPUT);
    digitalWrite(cfg.coolPin, cfg.coolInvert ? HIGH : LOW);
  }
  prefs.begin("stats", false);
  {
    esp_reset_reason_t rr = esp_reset_reason();
    switch (rr) {
      case ESP_RST_POWERON:  resetText = "Strom eingeschaltet"; break;
      case ESP_RST_SW:       resetText = "Neustart per Software/Update"; ledHold = ledHoldMagic == LED_HOLD_MAGIC; break;
      case ESP_RST_PANIC:    resetText = "Absturz (Firmware-Fehler)"; break;
      case ESP_RST_INT_WDT:
      case ESP_RST_TASK_WDT:
      case ESP_RST_WDT:      resetText = "Watchdog (Firmware hing)"; break;
      case ESP_RST_BROWNOUT: resetText = "Brownout – Spannung eingebrochen"; break;
      case ESP_RST_EXT:      resetText = "Reset-Taste"; break;
      case ESP_RST_DEEPSLEEP:resetText = "Aufwachen"; break;
      default:               resetText = "unbekannt"; break;
    }
    bootCount = prefs.getUInt("boots", 0) + 1;
    prefs.putUInt("boots", bootCount);
    brownoutCount = prefs.getUInt("brown", 0) + (rr == ESP_RST_BROWNOUT ? 1 : 0);
    if (rr == ESP_RST_BROWNOUT) prefs.putUInt("brown", brownoutCount);
    Serial.printf("[boot] Grund: %s, Starts: %u, Brownouts: %u\n", resetText, bootCount, brownoutCount);
  }
  loadStats();

  // Motoren zuerst, damit die H-Brücke sofort einen definierten Zustand hat
  stirM.begin(&cfg.stir, CH_STIR);  // LEDC-Kanäle 0/1
  pumpM.begin(&cfg.pump, CH_PUMP);  // LEDC-Kanäle 2/3

  // Peltier und Lüfter
  if (cfg.coolPin >= 0) {
    pwmSetup(cfg.coolPin, CH_PELTIER, cfg.coolFreq);
    pwmWrite(cfg.coolPin, CH_PELTIER, cfg.coolInvert ? 255 : 0);
  }
  if (cfg.fanTachoPin >= 0) {
    pinMode(cfg.fanTachoPin, cfg.fanTachoPin >= 34 ? INPUT : INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(cfg.fanTachoPin), tachoIsr, FALLING);
  }
  if (cfg.auxPin >= 0) {
    pwmSetup(cfg.auxPin, CH_AUX, cfg.auxFreq);
    pwmWrite(cfg.auxPin, CH_AUX, 0);
  }
  if (cfg.fanPin >= 0) {
    pwmSetup(cfg.fanPin, CH_FAN, cfg.fanFreq);
    pwmWrite(cfg.fanPin, CH_FAN, 0);
  }
  if (cfg.buttonPin >= 0) pinMode(cfg.buttonPin, cfg.buttonPin >= 34 ? INPUT : INPUT_PULLUP);
  if (cfg.buzzerPin >= 0 && cfg.buzzerPin < 34) {
    pinMode(cfg.buzzerPin, OUTPUT);
    digitalWrite(cfg.buzzerPin, LOW);
  } else cfg.buzzerPin = -1;
  for (int i = 0; i < MAX_NTC; i++)
    if (cfg.ntc[i].enabled && cfg.ntc[i].pin >= 0) {
      pinMode(cfg.ntc[i].pin, INPUT);
      analogSetPinAttenuation(cfg.ntc[i].pin, ADC_11db);  // Messbereich bis ca. 3,1 V
    }

  ledHoldMagic = 0;
  ledsApplyCfg();
  if (ledHold) {
    // Neustart nach Update/Einstellung: LEDs leuchten noch -> nicht ausschalten, ohne Pause und Hochfahren weiter
    ledStartAt = millis() - (LED_START_DELAY + LED_RAMP_MS);
  } else {
    ledStartAt = millis();
    strip.clear();
    strip.show();
  }

  bleStart();  // vor dem WLAN, damit die App das Gerät auch während des Verbindens findet
  wifiBegin();
  plugsBegin();
  cloud::begin(DEVICE_PLANKTON ? "pl" : "ff");
  cloud::warteAuf(bleActive);
  configTzTime(cfg.tz.c_str(), cfg.ntp.c_str());
  setupServer();
  stirIntervalStart = millis();
  ntcUpdate();
  buildConfigCache();
  buildStatus();
  Serial.println("[sys] bereit");
}

void loop() {
  uint32_t now = millis();

  // Befehle / Konfiguration aus dem Webserver übernehmen
  String c, pc;
  xSemaphoreTake(mtx, portMAX_DELAY);
  if (!cmdQueue.empty()) {
    c = cmdQueue.front();
    cmdQueue.pop_front();
  }
  if (pendingConfig.length()) {
    pc = pendingConfig;
    pendingConfig = "";
  }
  xSemaphoreGive(mtx);
  if (pc.length()) applyPendingConfig(pc);
  if (c.length()) handleCommand(c);

  scheduleUpdate();
  doseUpdate();
  cloud::schritt();
  plugsLoop(run.ph != P_IDLE || pendingMl > 0);
  buttonUpdate();

  // Pumpe läuft nur in einer aktiven Phase
  if (run.ph == P_IDLE || run.ph == P_PRESTIR || run.ph == P_SETTLE) pumpM.setTarget(0);
  stirM.setTarget(stirTarget());
  stirM.update();
  pumpM.update();

  static uint32_t tNtc = 0, tLed = 0, tStat = 0;
  if (now - tNtc >= 500) {
    tNtc = now;
    ntcUpdate();
    tachoUpdate();
    coolUpdate();
    fanUpdate();
    auxUpdate();
    alarmActive = false;
    for (int i = 0; i < MAX_NTC; i++) alarmActive |= ntcs[i].alarm;
    alarmActive |= hotTrip;
    emergUpdate(now);
    alarmActive |= emergText.length() > 0;
    resLow = cfg.reservoirMl > 0 && stats.remaining < cfg.warnMl;
    bleUpdate(now);
  }
  if (now - tLed >= 33) {
    tLed = now;
    ledsUpdate();
  }
  if (now - tStat >= 400) {
    tStat = now;
    if (configDirty) {
      configDirty = false;
      buildConfigCache();
    }
    buildStatus();
  }

  wifiUpdate();
  if (rebootAt && (int32_t)(now - rebootAt) >= 0) {
    stirM.stopNow();
    pumpM.stopNow();
    ledHoldMagic = LED_HOLD_MAGIC;  // LEDs nicht ausschalten, nach dem Start direkt weiter
    delay(100);
    ESP.restart();
  }
  delay(2);
}
