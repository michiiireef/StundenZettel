#include "config.h"
#include <LittleFS.h>

Config cfg;

static const char* CFG_FILE = "/config.json";

void configDefaults(Config& c) {
  c.ssid = "";
  c.pass = "";
  c.hostname = DEV_HOST;
  c.apPass = DEV_HOST;
  c.bleEnabled = true;
  c.bleWifiSec = 10;
  c.bleNoWifiSec = 60;
  c.tz = "CET-1CEST,M3.5.0,M10.5.0/3";
  c.ntp = "pool.ntp.org";

  // Frostfutter CTRL v2.2: L293D, EN fest auf 5 V -> PWM direkt auf IN1/IN2 (max. ca. 5 kHz)
  c.stir = {25, 26, -1, false, 2000, 30, 800};   // S_R1 / S_R2
  c.pump = {18, 19, -1, false, 2000, 25, 0};     // S_P1 / S_P2

  c.stirMode = 0;
  c.stirSpeed = 60;
  c.stirDir = DIR_FWD;
  c.stirAltSec = 10;
  c.stirOnSec = 30;
  c.stirOffSec = 600;
  for (int i = 0; i < MAX_STIR_SCHED; i++) c.stirSched[i] = {false, (uint16_t)(i * 30), 5, 50, 2, 0x7F};

  c.pumpSpeed = 100;
  c.mlsFwd = 0;
  c.mlsRev = 0;
  c.calSec = 30;
  c.retract = true;
  c.retractMl = 3;
  c.maxDoseMl = 50;

  c.preStirSec = 10;
  c.preStirSpeed = 80;
  c.preStirDir = DIR_FWD;
  c.settleSec = 0;
  c.stirDuringDose = true;
  c.defaultMl = 2;
  c.reservoirMl = 250;
  c.warnMl = 30;
  c.buttonPin = -1;

  for (int i = 0; i < MAX_SCHED; i++) c.sched[i] = {false, (uint16_t)(8 * 60 + i * 120), 2.0f, 0x7F};

  c.vccMv = 3300;
  c.adcSamples = 32;
  c.ntcSmoothSec = 5;
  c.ntcMaxRate = 5;
  const int8_t ntcPins[MAX_NTC] = {34, 35, 32};
  const char* ntcNames[MAX_NTC] = {"Kaeltekammer", "Kuehlkoerper warm", "NTC 3"};
  for (int i = 0; i < MAX_NTC; i++) {
    NtcCfg& n = c.ntc[i];
    n.enabled = i < 2;
    n.name = ntcNames[i];
    n.pin = ntcPins[i];
    n.r25 = 10000;
    n.beta = 3950;
    n.rSeries = 10000;
    n.ntcToGnd = false;  // Platine: NTC an 3,3 V, Festwiderstand 10k nach GND
    n.offset = 0;
    n.alarm = i < 2;
    n.tMin = i == 1 ? -10 : -15;
    n.tMax = i == 1 ? 60 : 8;
  }

  c.coolEnabled = false;
  c.coolPin = 16;
  c.coolMode = 2;
  c.coolSensor = 0;
  c.coolSet = 0;
  c.coolHyst = 2;   // an > +1 °C, aus < -1 °C
  c.coolBand = 3;
  c.coolMinPwr = 30;
  c.coolMaxPwr = 100;
  c.coolFreq = 20000;  // TC4420 + IRLZ44N
  c.coolInvert = false;
  c.hotSensor = 1;
  c.hotMax = 60;
  c.coolKp = 30;
  c.coolKi = 0.05f;
  c.coolKd = 0;
  c.coolMinCycle = 60;

  c.fanEnabled = true;
  c.fanPin = 17;
  c.fanFreq = 25000;
  c.fanInvert = false;
  c.fanMinCool = 60;
  c.fanBase = 60;      // 4-Pin-Lüfter im Dauerbetrieb
  c.fanTachoPin = -1;
  c.fanPulses = 2;
  c.fanMinRpm = 200;
  const float ft[FAN_PTS] = {30, 40, 50, 60};
  const uint8_t fp[FAN_PTS] = {60, 70, 85, 100};
  for (int i = 0; i < FAN_PTS; i++) {
    c.fanT[i] = ft[i];
    c.fanP[i] = fp[i];
  }

  c.auxPin = 4;
  c.auxMode = 0;
  c.auxPct = 100;
  c.auxFreq = 1000;
  c.auxOnMin = 8 * 60;
  c.auxOffMin = 22 * 60;

  c.ledPin = 23;
  c.ledCount = 128;  // 2 x 8x8
  c.ledType = 0;     // Panels
  c.ledBrightness = 40;
  c.ledMode = 4;
  c.ledColor = 0x0060FF;
  c.ledSpeed = 5;
  c.ledDensity = 5;
  c.khRL = 6.3f;
  c.khL = 7.3f;
  c.khH = 7.6f;
  c.khRH = 8.6f;
  c.poRL = 0.01f;
  c.poL = 0.03f;
  c.poH = 0.08f;
  c.poRH = 0.15f;
  c.phRL = 7.8f;
  c.phL = 8.0f;
  c.phH = 8.3f;
  c.phRH = 8.5f;
  for (int i = 0; i < MAX_PLUG; i++) c.plugs[i] = {false, i == 0 ? String("Abschäumer") : String("Steckdose ") + (i + 1), 0, "", 1, "", i == 0, 30, true};
  c.maintMin = 60;
  c.emergEnabled = true;
  c.emergTemp = 8.0f;
  c.coolFailMin = 20;
  c.buzzerPin = -1;
  c.ledOrder = 0;
  c.ledDoseFx = true;
  c.ledAlarmFx = true;
  c.ledMaxMa = 1200;  // 5-V-Wandler TSR 2-2450N liefert 2 A
  c.ledSched = false;
  c.ledOnMin = 8 * 60;
  c.ledOffMin = 22 * 60;

#if DEVICE_PLANKTON
  // Plankton-Automat: 2x DRV8871 (IN1/IN2 als PWM, kein EN), Slow Decay für langsames, gleichmäßiges Rühren
  c.stir = {25, 26, -1, false, 20000, 10, 800, true};
  c.pump = {18, 19, -1, false, 20000, 15, 0, true};
  c.stirMode = 2;      // Intervall: hält das Plankton in Schwebe
  c.stirSpeed = 30;
  c.stirOnSec = 30;
  c.stirOffSec = 300;
  c.preStirSpeed = 40;
  c.preStirSec = 15;
  c.defaultMl = 5;
  c.reservoirMl = 500;
  c.warnMl = 50;
  c.maxDoseMl = 100;
  for (int i = 0; i < MAX_NTC; i++) { c.ntc[i].enabled = false; c.ntc[i].alarm = false; c.ntc[i].pin = -1; }
  c.coolEnabled = false; c.coolPin = -1;
  c.fanEnabled = false;  c.fanPin = -1; c.fanTachoPin = -1;
  c.auxPin = -1; c.auxMode = 0;
  c.emergEnabled = false;
  c.ledPin = 23;
#endif
}

// Plankton: Hardware ohne Kühlung/Fühler – egal was gespeichert oder importiert wurde
static void enforceDevice(Config& c) {
#if DEVICE_PLANKTON
  for (int i = 0; i < MAX_NTC; i++) { c.ntc[i].enabled = false; c.ntc[i].alarm = false; c.ntc[i].pin = -1; }
  c.coolEnabled = false; c.coolPin = -1;
  c.fanEnabled = false;  c.fanPin = -1; c.fanTachoPin = -1;
  c.auxPin = -1; c.auxMode = 0;
  c.emergEnabled = false;
  c.ledPin = 23;  // LED fest an GPIO 23
#else
  (void)c;
#endif
}

// ---------------------------------------------------------------- JSON
static void motorToJson(const MotorCfg& m, JsonObject o) {
  o["in1"] = m.in1;
  o["in2"] = m.in2;
  o["en"] = m.en;
  o["invert"] = m.invert;
  o["freq"] = m.pwmFreq;
  o["minDuty"] = m.minDuty;
  o["rampMs"] = m.rampMs;
  o["brake"] = m.brake;
}

void configToJson(const Config& c, JsonObject o, bool withSecrets) {
  JsonObject w = o["wifi"].to<JsonObject>();
  w["ssid"] = c.ssid;
  w["pass"] = withSecrets ? c.pass : String("");
  w["hasPass"] = c.pass.length() > 0;
  w["hostname"] = c.hostname;
  w["apPass"] = withSecrets ? c.apPass : String("");
  w["tz"] = c.tz;
  w["ntp"] = c.ntp;

  JsonObject bl = o["ble"].to<JsonObject>();
  bl["enabled"] = c.bleEnabled;
  bl["wifiSec"] = c.bleWifiSec;
  bl["noWifiSec"] = c.bleNoWifiSec;

  JsonObject s = o["stir"].to<JsonObject>();
  motorToJson(c.stir, s);
  s["mode"] = c.stirMode;
  s["speed"] = c.stirSpeed;
  s["dir"] = c.stirDir;
  s["altSec"] = c.stirAltSec;
  s["onSec"] = c.stirOnSec;
  s["offSec"] = c.stirOffSec;
  JsonArray ss = s["sched"].to<JsonArray>();
  for (int i = 0; i < MAX_STIR_SCHED; i++) {
    JsonObject e = ss.add<JsonObject>();
    e["enabled"] = c.stirSched[i].enabled;
    e["min"] = c.stirSched[i].min;
    e["dur"] = c.stirSched[i].dur;
    e["speed"] = c.stirSched[i].speed;
    e["dir"] = c.stirSched[i].dir;
    e["days"] = c.stirSched[i].days;
  }

  JsonObject p = o["pump"].to<JsonObject>();
  motorToJson(c.pump, p);
  p["speed"] = c.pumpSpeed;
  p["mlsFwd"] = c.mlsFwd;
  p["mlsRev"] = c.mlsRev;
  p["calSec"] = c.calSec;
  p["retract"] = c.retract;
  p["retractMl"] = c.retractMl;
  p["maxDoseMl"] = c.maxDoseMl;

  JsonObject d = o["dose"].to<JsonObject>();
  d["preStirSec"] = c.preStirSec;
  d["preStirSpeed"] = c.preStirSpeed;
  d["preStirDir"] = c.preStirDir;
  d["settleSec"] = c.settleSec;
  d["stirDuring"] = c.stirDuringDose;
  d["defaultMl"] = c.defaultMl;
  d["reservoirMl"] = c.reservoirMl;
  d["warnMl"] = c.warnMl;
  d["buttonPin"] = c.buttonPin;

  JsonArray sa = o["sched"].to<JsonArray>();
  for (int i = 0; i < MAX_SCHED; i++) {
    JsonObject e = sa.add<JsonObject>();
    e["enabled"] = c.sched[i].enabled;
    e["min"] = c.sched[i].min;
    e["ml"] = c.sched[i].ml;
    e["days"] = c.sched[i].days;
  }

  JsonObject n = o["ntc"].to<JsonObject>();
  n["vccMv"] = c.vccMv;
  n["samples"] = c.adcSamples;
  n["smooth"] = c.ntcSmoothSec;
  n["maxRate"] = c.ntcMaxRate;
  JsonArray na = n["sensors"].to<JsonArray>();
  for (int i = 0; i < MAX_NTC; i++) {
    const NtcCfg& x = c.ntc[i];
    JsonObject e = na.add<JsonObject>();
    e["enabled"] = x.enabled;
    e["name"] = x.name;
    e["pin"] = x.pin;
    e["r25"] = x.r25;
    e["beta"] = x.beta;
    e["rSeries"] = x.rSeries;
    e["ntcToGnd"] = x.ntcToGnd;
    e["offset"] = x.offset;
    e["alarm"] = x.alarm;
    e["tMin"] = x.tMin;
    e["tMax"] = x.tMax;
  }

  JsonObject t = o["cool"].to<JsonObject>();
  t["enabled"] = c.coolEnabled;
  t["pin"] = c.coolPin;
  t["mode"] = c.coolMode;
  t["sensor"] = c.coolSensor;
  t["set"] = c.coolSet;
  t["hyst"] = c.coolHyst;
  t["band"] = c.coolBand;
  t["minPwr"] = c.coolMinPwr;
  t["maxPwr"] = c.coolMaxPwr;
  t["freq"] = c.coolFreq;
  t["invert"] = c.coolInvert;
  t["hotSensor"] = c.hotSensor;
  t["hotMax"] = c.hotMax;
  t["kp"] = c.coolKp;
  t["ki"] = c.coolKi;
  t["kd"] = c.coolKd;
  t["minCycle"] = c.coolMinCycle;

  JsonObject f = o["fan"].to<JsonObject>();
  f["enabled"] = c.fanEnabled;
  f["pin"] = c.fanPin;
  f["freq"] = c.fanFreq;
  f["invert"] = c.fanInvert;
  f["minCool"] = c.fanMinCool;
  f["base"] = c.fanBase;
  f["tachoPin"] = c.fanTachoPin;
  f["pulses"] = c.fanPulses;
  f["minRpm"] = c.fanMinRpm;

  JsonObject a = o["aux"].to<JsonObject>();
  a["pin"] = c.auxPin;
  a["mode"] = c.auxMode;
  a["pct"] = c.auxPct;
  a["freq"] = c.auxFreq;
  a["onMin"] = c.auxOnMin;
  a["offMin"] = c.auxOffMin;
  JsonArray fc = f["curve"].to<JsonArray>();
  for (int i = 0; i < FAN_PTS; i++) {
    JsonObject e = fc.add<JsonObject>();
    e["t"] = c.fanT[i];
    e["p"] = c.fanP[i];
  }

  JsonObject l = o["led"].to<JsonObject>();
  l["pin"] = c.ledPin;
  l["count"] = c.ledCount;
  l["type"] = c.ledType;
  l["brightness"] = c.ledBrightness;
  l["mode"] = c.ledMode;
  l["speed"] = c.ledSpeed;
  l["density"] = c.ledDensity;
  JsonObject rg = o["range"].to<JsonObject>();
  rg["khRL"] = c.khRL;
  rg["khL"] = c.khL;
  rg["khH"] = c.khH;
  rg["khRH"] = c.khRH;
  rg["poRL"] = c.poRL;
  rg["poL"] = c.poL;
  rg["poH"] = c.poH;
  rg["poRH"] = c.poRH;
  rg["phRL"] = c.phRL;
  rg["phL"] = c.phL;
  rg["phH"] = c.phH;
  rg["phRH"] = c.phRH;
  JsonArray pa = o["plugs"].to<JsonArray>();
  for (int i = 0; i < MAX_PLUG; i++) {
    JsonObject e = pa.add<JsonObject>();
    const PlugCfg& p = c.plugs[i];
    e["enabled"] = p.enabled;
    e["name"] = p.name;
    e["type"] = p.type;
    e["host"] = p.host;
    e["ch"] = p.ch;
    e["pass"] = withSecrets ? p.pass : String("");
    e["hasPass"] = p.pass.length() > 0;
    e["user"] = p.user;
    e["feedPause"] = p.feedPause;
    e["pauseMin"] = p.pauseMin;
    e["maint"] = p.maint;
  }
  o["maint"].to<JsonObject>()["min"] = c.maintMin;
  JsonObject em = o["emerg"].to<JsonObject>();
  em["enabled"] = c.emergEnabled;
  em["temp"] = c.emergTemp;
  em["failMin"] = c.coolFailMin;
  em["pin"] = c.buzzerPin;
  l["color"] = c.ledColor;
  l["order"] = c.ledOrder;
  l["doseFx"] = c.ledDoseFx;
  l["alarmFx"] = c.ledAlarmFx;
  l["maxMa"] = c.ledMaxMa;
  l["sched"] = c.ledSched;
  l["onMin"] = c.ledOnMin;
  l["offMin"] = c.ledOffMin;
}

// Liest einen Wert nur, wenn er im JSON vorhanden ist
template <typename T>
static void rd(JsonVariantConst v, T& out) {
  if (!v.isNull()) out = v.as<T>();
}
template <typename T>
static void rdClamp(JsonVariantConst v, T& out, double lo, double hi) {
  if (v.isNull()) return;
  double x = v.as<double>();
  if (x < lo) x = lo;
  if (x > hi) x = hi;
  out = (T)x;
}
static void rdPin(JsonVariantConst v, int8_t& out, bool& changed) {
  if (v.isNull()) return;
  int p = v.as<int>();
  if (p < -1 || p > 39) p = -1;
  if (p != out) changed = true;
  out = (int8_t)p;
}

static void motorFromJson(MotorCfg& m, JsonObjectConst o, bool& reboot) {
  if (o.isNull()) return;
  rdPin(o["in1"], m.in1, reboot);
  rdPin(o["in2"], m.in2, reboot);
  rdPin(o["en"], m.en, reboot);
  rd(o["invert"], m.invert);
  uint32_t f = m.pwmFreq;
  rdClamp(o["freq"], m.pwmFreq, 100, 40000);
  if (f != m.pwmFreq) reboot = true;
  rdClamp(o["minDuty"], m.minDuty, 0, 99);
  rdClamp(o["rampMs"], m.rampMs, 0, 10000);
  rd(o["brake"], m.brake);
}

bool configFromJson(Config& c, JsonObjectConst o) {
  bool reboot = false;

  JsonObjectConst w = o["wifi"].as<JsonObjectConst>();
  if (!w.isNull()) {
    String old = c.ssid + "|" + c.pass + "|" + c.hostname + "|" + c.apPass;
    rd(w["ssid"], c.ssid);
    if (!w["pass"].isNull() && w["pass"].as<String>().length()) c.pass = w["pass"].as<String>();
    if (w["clearPass"] | false) c.pass = "";
    rd(w["hostname"], c.hostname);
    if (!w["apPass"].isNull() && w["apPass"].as<String>().length() >= 8) c.apPass = w["apPass"].as<String>();
    rd(w["tz"], c.tz);
    rd(w["ntp"], c.ntp);
    if (old != c.ssid + "|" + c.pass + "|" + c.hostname + "|" + c.apPass) reboot = true;
  }

  JsonObjectConst bl = o["ble"].as<JsonObjectConst>();
  if (!bl.isNull()) {
    rd(bl["enabled"], c.bleEnabled);
    rdClamp(bl["wifiSec"], c.bleWifiSec, 5, 600);
    rdClamp(bl["noWifiSec"], c.bleNoWifiSec, 10, 600);
  }

  JsonObjectConst s = o["stir"].as<JsonObjectConst>();
  if (!s.isNull()) {
    motorFromJson(c.stir, s, reboot);
    rdClamp(s["mode"], c.stirMode, 0, 2);
    rdClamp(s["speed"], c.stirSpeed, 0, 100);
    rdClamp(s["dir"], c.stirDir, 0, 2);
    rdClamp(s["altSec"], c.stirAltSec, 1, 3600);
    rdClamp(s["onSec"], c.stirOnSec, 1, 36000);
    rdClamp(s["offSec"], c.stirOffSec, 1, 36000);
    JsonArrayConst ss = s["sched"].as<JsonArrayConst>();
    for (int i = 0; i < MAX_STIR_SCHED && i < (int)ss.size(); i++) {
      JsonObjectConst e = ss[i];
      rd(e["enabled"], c.stirSched[i].enabled);
      rdClamp(e["min"], c.stirSched[i].min, 0, 1439);
      rdClamp(e["dur"], c.stirSched[i].dur, 1, 1440);
      rdClamp(e["speed"], c.stirSched[i].speed, 0, 100);
      rdClamp(e["dir"], c.stirSched[i].dir, 0, 2);
      rdClamp(e["days"], c.stirSched[i].days, 0, 127);
    }
  }

  JsonObjectConst p = o["pump"].as<JsonObjectConst>();
  if (!p.isNull()) {
    motorFromJson(c.pump, p, reboot);
    rdClamp(p["speed"], c.pumpSpeed, 1, 100);
    rdClamp(p["mlsFwd"], c.mlsFwd, 0, 1000);
    rdClamp(p["mlsRev"], c.mlsRev, 0, 1000);
    rdClamp(p["calSec"], c.calSec, 1, 600);
    rd(p["retract"], c.retract);
    rdClamp(p["retractMl"], c.retractMl, 0, 100);
    rdClamp(p["maxDoseMl"], c.maxDoseMl, 0.1, 5000);
  }

  JsonObjectConst d = o["dose"].as<JsonObjectConst>();
  if (!d.isNull()) {
    rdClamp(d["preStirSec"], c.preStirSec, 0, 3600);
    rdClamp(d["preStirSpeed"], c.preStirSpeed, 0, 100);
    rdClamp(d["preStirDir"], c.preStirDir, 0, 2);
    rdClamp(d["settleSec"], c.settleSec, 0, 600);
    rd(d["stirDuring"], c.stirDuringDose);
    rdClamp(d["defaultMl"], c.defaultMl, 0.1, 5000);
    rdClamp(d["reservoirMl"], c.reservoirMl, 0, 100000);
    rdClamp(d["warnMl"], c.warnMl, 0, 100000);
    rdPin(d["buttonPin"], c.buttonPin, reboot);
  }

  JsonArrayConst sa = o["sched"].as<JsonArrayConst>();
  if (!sa.isNull()) {
    for (int i = 0; i < MAX_SCHED && i < (int)sa.size(); i++) {
      JsonObjectConst e = sa[i].as<JsonObjectConst>();
      if (e.isNull()) continue;
      rd(e["enabled"], c.sched[i].enabled);
      rdClamp(e["min"], c.sched[i].min, 0, 1439);
      rdClamp(e["ml"], c.sched[i].ml, 0.1, 5000);
      rdClamp(e["days"], c.sched[i].days, 0, 127);
    }
  }

  JsonObjectConst n = o["ntc"].as<JsonObjectConst>();
  if (!n.isNull()) {
    rdClamp(n["vccMv"], c.vccMv, 1000, 5500);
    rdClamp(n["samples"], c.adcSamples, 1, 64);
    rdClamp(n["smooth"], c.ntcSmoothSec, 0, 60);
    rdClamp(n["maxRate"], c.ntcMaxRate, 0.0f, 50.0f);
    JsonArrayConst na = n["sensors"].as<JsonArrayConst>();
    for (int i = 0; i < MAX_NTC && i < (int)na.size(); i++) {
      JsonObjectConst e = na[i].as<JsonObjectConst>();
      if (e.isNull()) continue;
      NtcCfg& x = c.ntc[i];
      rd(e["enabled"], x.enabled);
      rd(e["name"], x.name);
      rdPin(e["pin"], x.pin, reboot);
      rdClamp(e["r25"], x.r25, 10, 10000000);
      // Unplausible B-Werte (z.B. aus einer missglückten Kalibrierung) nicht übernehmen
      if (!e["beta"].isNull()) {
        float b = e["beta"].as<float>();
        if (b >= 1000 && b <= 10000) x.beta = b;
      }
      rdClamp(e["rSeries"], x.rSeries, 10, 10000000);
      rd(e["ntcToGnd"], x.ntcToGnd);
      rdClamp(e["offset"], x.offset, -50, 50);
      rd(e["alarm"], x.alarm);
      rdClamp(e["tMin"], x.tMin, -100, 200);
      rdClamp(e["tMax"], x.tMax, -100, 200);
    }
  }

  JsonObjectConst t = o["cool"].as<JsonObjectConst>();
  if (!t.isNull()) {
    rd(t["enabled"], c.coolEnabled);
    rdPin(t["pin"], c.coolPin, reboot);
    uint8_t oldMode = c.coolMode;
    uint32_t oldFreq = c.coolFreq;
    rdClamp(t["mode"], c.coolMode, 0, 2);
    rdClamp(t["freq"], c.coolFreq, 1, 40000);
    if (oldMode != c.coolMode || oldFreq != c.coolFreq) reboot = true;
    rdClamp(t["sensor"], c.coolSensor, 0, MAX_NTC - 1);
    rdClamp(t["set"], c.coolSet, -30, 40);
    rdClamp(t["hyst"], c.coolHyst, 0.1, 10);
    rdClamp(t["band"], c.coolBand, 0.5, 30);
    rdClamp(t["minPwr"], c.coolMinPwr, 0, 100);
    rdClamp(t["maxPwr"], c.coolMaxPwr, 1, 100);
    rd(t["invert"], c.coolInvert);
    rdClamp(t["hotSensor"], c.hotSensor, -1, MAX_NTC - 1);
    rdClamp(t["hotMax"], c.hotMax, 20, 120);
    rdClamp(t["kp"], c.coolKp, 0, 1000);
    rdClamp(t["ki"], c.coolKi, 0, 100);
    rdClamp(t["kd"], c.coolKd, 0, 10000);
    rdClamp(t["minCycle"], c.coolMinCycle, 0, 3600);
  }

  JsonObjectConst f = o["fan"].as<JsonObjectConst>();
  if (!f.isNull()) {
    rd(f["enabled"], c.fanEnabled);
    rdPin(f["pin"], c.fanPin, reboot);
    uint32_t oldFreq = c.fanFreq;
    rdClamp(f["freq"], c.fanFreq, 1, 40000);
    if (oldFreq != c.fanFreq) reboot = true;
    c.fanInvert = false;  // 4-Pin-PWM-Lüfter direkt am ESP: nie invertieren (Option entfernt)
    rdClamp(f["minCool"], c.fanMinCool, 0, 100);
    rdClamp(f["base"], c.fanBase, 0, 100);
    rdPin(f["tachoPin"], c.fanTachoPin, reboot);
    rdClamp(f["pulses"], c.fanPulses, 1, 8);
    rdClamp(f["minRpm"], c.fanMinRpm, 0, 10000);
    JsonArrayConst fc = f["curve"].as<JsonArrayConst>();
    for (int i = 0; i < FAN_PTS && i < (int)fc.size(); i++) {
      JsonObjectConst e = fc[i].as<JsonObjectConst>();
      if (e.isNull()) continue;
      rdClamp(e["t"], c.fanT[i], -20, 120);
      rdClamp(e["p"], c.fanP[i], 0, 100);
    }
  }

  JsonObjectConst a = o["aux"].as<JsonObjectConst>();
  if (!a.isNull()) {
    rdPin(a["pin"], c.auxPin, reboot);
    uint32_t oldFreq = c.auxFreq;
    rdClamp(a["freq"], c.auxFreq, 1, 40000);
    if (oldFreq != c.auxFreq) reboot = true;
    rdClamp(a["mode"], c.auxMode, 0, 2);
    rdClamp(a["pct"], c.auxPct, 0, 100);
    rdClamp(a["onMin"], c.auxOnMin, 0, 1439);
    rdClamp(a["offMin"], c.auxOffMin, 0, 1439);
  }

  JsonObjectConst rg = o["range"].as<JsonObjectConst>();
  if (!rg.isNull()) {
    rdClamp(rg["khRL"], c.khRL, 0, 30);
    rdClamp(rg["khL"], c.khL, 0, 30);
    rdClamp(rg["khH"], c.khH, 0, 30);
    rdClamp(rg["khRH"], c.khRH, 0, 30);
    rdClamp(rg["poRL"], c.poRL, 0, 5);
    rdClamp(rg["poL"], c.poL, 0, 5);
    rdClamp(rg["poH"], c.poH, 0, 5);
    rdClamp(rg["poRH"], c.poRH, 0, 5);
    rdClamp(rg["phRL"], c.phRL, 0, 14);
    rdClamp(rg["phL"], c.phL, 0, 14);
    rdClamp(rg["phH"], c.phH, 0, 14);
    rdClamp(rg["phRH"], c.phRH, 0, 14);
  }
  JsonArrayConst pa = o["plugs"].as<JsonArrayConst>();
  for (int i = 0; i < MAX_PLUG && i < (int)pa.size(); i++) {
    JsonObjectConst e = pa[i];
    if (e.isNull()) continue;
    PlugCfg& p = c.plugs[i];
    rd(e["enabled"], p.enabled);
    if (!e["name"].isNull()) p.name = e["name"].as<String>().substring(0, 24);
    rdClamp(e["type"], p.type, 0, 3);
    if (!e["host"].isNull()) {
      String h = e["host"].as<String>();
      h.trim();
      if (h.startsWith("http://")) h = h.substring(7);
      while (h.endsWith("/")) h.remove(h.length() - 1);
      p.host = h.substring(0, 60);
    }
    rdClamp(e["ch"], p.ch, 0, 8);
    if (!e["pass"].isNull() && e["pass"].as<String>().length()) p.pass = e["pass"].as<String>().substring(0, 63);
    if (e["clearPass"] | false) p.pass = "";
    if (!e["user"].isNull()) { p.user = e["user"].as<String>(); p.user.trim(); p.user = p.user.substring(0, 79); }
    rd(e["feedPause"], p.feedPause);
    rdClamp(e["pauseMin"], p.pauseMin, 1, 720);
    rd(e["maint"], p.maint);
  }
  rdClamp(o["maint"]["min"], c.maintMin, 1, 1440);
  JsonObjectConst em = o["emerg"].as<JsonObjectConst>();
  if (!em.isNull()) {
    rd(em["enabled"], c.emergEnabled);
    rdClamp(em["temp"], c.emergTemp, -10, 40);
    rdClamp(em["failMin"], c.coolFailMin, 0, 240);
    rdPin(em["pin"], c.buzzerPin, reboot);
  }

  JsonObjectConst l = o["led"].as<JsonObjectConst>();
  if (!l.isNull()) {
    rdPin(l["pin"], c.ledPin, reboot);
    rdClamp(l["count"], c.ledCount, 0, 1024);
    rdClamp(l["type"], c.ledType, 0, 1);
    rdClamp(l["brightness"], c.ledBrightness, 0, 255);
    rdClamp(l["mode"], c.ledMode, 0, 13);
    rdClamp(l["speed"], c.ledSpeed, 1, 10);
    rdClamp(l["density"], c.ledDensity, 1, 10);
    rdClamp(l["color"], c.ledColor, 0, 0xFFFFFF);
    rdClamp(l["order"], c.ledOrder, 0, 5);
    rd(l["doseFx"], c.ledDoseFx);
    rd(l["alarmFx"], c.ledAlarmFx);
    rdClamp(l["maxMa"], c.ledMaxMa, 100, 20000);
    rd(l["sched"], c.ledSched);
    rdClamp(l["onMin"], c.ledOnMin, 0, 1439);
    rdClamp(l["offMin"], c.ledOffMin, 0, 1439);
  }
  enforceDevice(c);
  return reboot;
}

// ---------------------------------------------------------------- Datei
bool configLoad() {
  configDefaults(cfg);
  File f = LittleFS.open(CFG_FILE, "r");
  if (!f) return false;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    Serial.printf("[cfg] JSON-Fehler: %s\n", err.c_str());
    return false;
  }
  configFromJson(cfg, doc.as<JsonObjectConst>());
  enforceDevice(cfg);
  return true;
}

bool configSave() {
  JsonDocument doc;
  configToJson(cfg, doc.to<JsonObject>(), true);
  File f = LittleFS.open("/config.tmp", "w");
  if (!f) return false;
  serializeJson(doc, f);
  f.close();
  LittleFS.remove(CFG_FILE);
  return LittleFS.rename("/config.tmp", CFG_FILE);
}
