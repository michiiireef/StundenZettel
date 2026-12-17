#include "config.h"
#include <LittleFS.h>

Config cfg;

static const char* CFG_FILE = "/config.json";

void configDefaults(Config& c) {
  c.ssid = "";
  c.pass = "";
  c.hostname = "frostfutter";
  c.apPass = "frostfutter";
  c.tz = "CET-1CEST,M3.5.0,M10.5.0/3";
  c.ntp = "pool.ntp.org";

  c.stir = {25, 26, 27, false, 2000, 30, 800};   // L293D: EN = PWM, max. ca. 5 kHz
  c.pump = {18, 19, 13, false, 2000, 25, 0};

  c.stirMode = 0;
  c.stirSpeed = 60;
  c.stirDir = DIR_FWD;
  c.stirAltSec = 10;
  c.stirOnSec = 30;
  c.stirOffSec = 600;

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
  c.adcSamples = 16;
  const int8_t ntcPins[MAX_NTC] = {34, 35, 32};
  const char* ntcNames[MAX_NTC] = {"Futterbehaelter", "Umgebung", "NTC 3"};
  for (int i = 0; i < MAX_NTC; i++) {
    NtcCfg& n = c.ntc[i];
    n.enabled = i < 2;
    n.name = ntcNames[i];
    n.pin = ntcPins[i];
    n.r25 = 10000;
    n.beta = 3950;
    n.rSeries = 10000;
    n.ntcToGnd = true;
    n.offset = 0;
    n.alarm = false;
    n.tMin = -30;
    n.tMax = 8;
  }

  c.thermoEnabled = false;
  c.thermoPin = -1;
  c.thermoSensor = 0;
  c.thermoCooling = true;
  c.thermoSet = 4;
  c.thermoHyst = 1;
  c.thermoInvert = false;

  c.ledPin = 23;
  c.ledCount = 128;  // 2 x 8x8
  c.ledBrightness = 40;
  c.ledMode = 4;
  c.ledColor = 0x0060FF;
  c.ledOrder = 0;
  c.ledDoseFx = true;
  c.ledAlarmFx = true;
  c.ledSched = false;
  c.ledOnMin = 8 * 60;
  c.ledOffMin = 22 * 60;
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

  JsonObject s = o["stir"].to<JsonObject>();
  motorToJson(c.stir, s);
  s["mode"] = c.stirMode;
  s["speed"] = c.stirSpeed;
  s["dir"] = c.stirDir;
  s["altSec"] = c.stirAltSec;
  s["onSec"] = c.stirOnSec;
  s["offSec"] = c.stirOffSec;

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

  JsonObject t = o["thermo"].to<JsonObject>();
  t["enabled"] = c.thermoEnabled;
  t["pin"] = c.thermoPin;
  t["sensor"] = c.thermoSensor;
  t["cooling"] = c.thermoCooling;
  t["set"] = c.thermoSet;
  t["hyst"] = c.thermoHyst;
  t["invert"] = c.thermoInvert;

  JsonObject l = o["led"].to<JsonObject>();
  l["pin"] = c.ledPin;
  l["count"] = c.ledCount;
  l["brightness"] = c.ledBrightness;
  l["mode"] = c.ledMode;
  l["color"] = c.ledColor;
  l["order"] = c.ledOrder;
  l["doseFx"] = c.ledDoseFx;
  l["alarmFx"] = c.ledAlarmFx;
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

  JsonObjectConst s = o["stir"].as<JsonObjectConst>();
  if (!s.isNull()) {
    motorFromJson(c.stir, s, reboot);
    rdClamp(s["mode"], c.stirMode, 0, 2);
    rdClamp(s["speed"], c.stirSpeed, 0, 100);
    rdClamp(s["dir"], c.stirDir, 0, 2);
    rdClamp(s["altSec"], c.stirAltSec, 1, 3600);
    rdClamp(s["onSec"], c.stirOnSec, 1, 36000);
    rdClamp(s["offSec"], c.stirOffSec, 1, 36000);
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
    JsonArrayConst na = n["sensors"].as<JsonArrayConst>();
    for (int i = 0; i < MAX_NTC && i < (int)na.size(); i++) {
      JsonObjectConst e = na[i].as<JsonObjectConst>();
      if (e.isNull()) continue;
      NtcCfg& x = c.ntc[i];
      rd(e["enabled"], x.enabled);
      rd(e["name"], x.name);
      rdPin(e["pin"], x.pin, reboot);
      rdClamp(e["r25"], x.r25, 10, 10000000);
      rdClamp(e["beta"], x.beta, 100, 20000);
      rdClamp(e["rSeries"], x.rSeries, 10, 10000000);
      rd(e["ntcToGnd"], x.ntcToGnd);
      rdClamp(e["offset"], x.offset, -50, 50);
      rd(e["alarm"], x.alarm);
      rdClamp(e["tMin"], x.tMin, -100, 200);
      rdClamp(e["tMax"], x.tMax, -100, 200);
    }
  }

  JsonObjectConst t = o["thermo"].as<JsonObjectConst>();
  if (!t.isNull()) {
    rd(t["enabled"], c.thermoEnabled);
    rdPin(t["pin"], c.thermoPin, reboot);
    rdClamp(t["sensor"], c.thermoSensor, 0, MAX_NTC - 1);
    rd(t["cooling"], c.thermoCooling);
    rdClamp(t["set"], c.thermoSet, -50, 100);
    rdClamp(t["hyst"], c.thermoHyst, 0.1, 20);
    rd(t["invert"], c.thermoInvert);
  }

  JsonObjectConst l = o["led"].as<JsonObjectConst>();
  if (!l.isNull()) {
    rdPin(l["pin"], c.ledPin, reboot);
    rdClamp(l["count"], c.ledCount, 0, 1024);
    rdClamp(l["brightness"], c.ledBrightness, 0, 255);
    rdClamp(l["mode"], c.ledMode, 0, 5);
    rdClamp(l["color"], c.ledColor, 0, 0xFFFFFF);
    rdClamp(l["order"], c.ledOrder, 0, 5);
    rd(l["doseFx"], c.ledDoseFx);
    rd(l["alarmFx"], c.ledAlarmFx);
    rd(l["sched"], c.ledSched);
    rdClamp(l["onMin"], c.ledOnMin, 0, 1439);
    rdClamp(l["offMin"], c.ledOffMin, 0, 1439);
  }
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
