#pragma once
#include <Arduino.h>
#include "device.h"
#include <ArduinoJson.h>

#define MAX_NTC   3
#define MAX_SCHED 8
#define MAX_STIR_SCHED 48
#define FAN_PTS   4
#define MAX_PLUG  8   // Bitmaske in plugs.cpp: höchstens 8

// Richtungen
enum { DIR_FWD = 0, DIR_REV = 1, DIR_ALT = 2 };

// Eine Seite der H-Brücke (ein Motor)
struct MotorCfg {
  int8_t   in1;      // IN1-Pin
  int8_t   in2;      // IN2-Pin
  int8_t   en;       // EN/PWM-Pin; -1 = PWM direkt auf IN1/IN2 (DRV8833, MX1508, L298N mit Jumper ...)
  bool     invert;   // Drehrichtung tauschen
  uint32_t pwmFreq;  // PWM-Frequenz in Hz
  uint8_t  minDuty;  // Anlauf-Schwelle in % (unterhalb dreht der Motor nicht)
  uint16_t rampMs;   // Rampe 0 -> 100 % in ms (0 = sofort)
  bool     brake;    // Slow Decay (DRV8871): PWM-Pause bremst statt Freilauf -> ruhiger und linearer bei kleiner Drehzahl
};

struct NtcCfg {
  bool   enabled;
  String name;
  int8_t pin;        // ADC1-Pin (32..39) verwenden!
  float  r25;        // Nennwiderstand bei 25 °C (Ohm)
  float  beta;       // B-Wert
  float  rSeries;    // Festwiderstand (Ohm)
  bool   ntcToGnd;   // true: 3V3 - Festwiderstand - ADC - NTC - GND ; false: 3V3 - NTC - ADC - Festwiderstand - GND
  float  offset;     // Kalibrier-Offset in °C
  bool   alarm;      // Alarm aktiv
  float  tMin;       // Alarm unter
  float  tMax;       // Alarm über
};

// WLAN-Steckdose (z.B. Abschäumer): Tasmota oder Shelly, beim Füttern automatisch pausieren
struct PlugCfg {
  bool     enabled;
  String   name;
  uint8_t  type;      // 0 = Tasmota, 1 = Shelly Plus / Gen2+, 2 = Shelly Gen1, 3 = Tapo (KLAP)
  String   host;      // IP-Adresse (optional :Port)
  uint8_t  ch;        // Relais 1..8 (Tasmota: 0 = "Power" ohne Nummer)
  String   pass;      // Tasmota-Webpasswort (Benutzer admin) bzw. Tapo: Passwort des TP-Link-Kontos
  bool     feedPause; // beim Füttern ausschalten
  uint16_t pauseMin;  // wieder an x Minuten nach dem Ende der Fütterung
  bool     maint;     // bei Wartung (Aquarium sauber machen) ausschalten
  String   user;      // nur Tapo: E-Mail des TP-Link-Kontos
};

struct SchedCfg {
  bool     enabled;
  uint16_t min;      // Minute des Tages (0..1439)
  float    ml;
  uint8_t  days;     // Bit0 = Mo ... Bit6 = So
};

struct StirSchedCfg {
  bool     enabled;
  uint16_t min;      // Startzeit, Minute des Tages
  uint16_t dur;      // Dauer in Minuten
  uint8_t  speed;    // %
  uint8_t  dir;      // DIR_FWD / DIR_REV / DIR_ALT
  uint8_t  days;     // Bit0 = Mo ... Bit6 = So
};

struct Config {
  // --- WLAN / System
  String ssid, pass, hostname, apPass, tz, ntp;
  // Bluetooth (BLE) nach dem Start: WLAN-Einrichtung und Status über die App
  bool     bleEnabled;
  uint16_t bleWifiSec;    // aus nach x s, sobald WLAN verbunden
  uint16_t bleNoWifiSec;  // aus nach x s, wenn kein WLAN

  // --- H-Brücke
  MotorCfg stir;
  MotorCfg pump;

  // --- Rührer Automatik (unabhängig von der Pumpe)
  uint8_t  stirMode;      // 0 = aus, 1 = dauerhaft, 2 = Intervall
  uint8_t  stirSpeed;     // %
  uint8_t  stirDir;       // DIR_FWD / DIR_REV / DIR_ALT
  uint16_t stirAltSec;    // Richtungswechsel alle x s (bei DIR_ALT)
  uint16_t stirOnSec;     // Intervall: an
  uint16_t stirOffSec;    // Intervall: aus
  StirSchedCfg stirSched[MAX_STIR_SCHED];  // Zeitfenster, in denen der Rührer läuft (vor der Betriebsart)

  // --- Pumpe
  uint8_t  pumpSpeed;     // % (Kalibrierung gilt für diese Geschwindigkeit!)
  float    mlsFwd;        // ml/s vorwärts (kalibriert)
  float    mlsRev;        // ml/s rückwärts (kalibriert)
  float    calSec;        // Dauer Kalibrierlauf
  bool     retract;       // Schlauch nach jeder Dosierung leer ziehen
  float    retractMl;     // Schlauchvolumen bzw. Menge zum Leerziehen
  float    maxDoseMl;     // Sicherheitsgrenze pro Dosierung

  // --- Dosierablauf
  float    preStirSec;    // Rührzeit vor jeder Dosierung
  uint8_t  preStirSpeed;  // %
  uint8_t  preStirDir;    // DIR_FWD / DIR_REV / DIR_ALT
  float    settleSec;     // Pause zwischen Rühren und Pumpen
  bool     stirDuringDose;
  float    defaultMl;     // Menge für "Jetzt dosieren" / Taster
  float    reservoirMl;   // Behältervolumen
  float    warnMl;        // Warnung bei Restmenge unter
  int8_t   buttonPin;     // Taster (gegen GND), -1 = keiner

  SchedCfg sched[MAX_SCHED];

  // --- NTC
  uint16_t vccMv;         // Versorgungsspannung des Teilers in mV
  uint8_t  adcSamples;
  uint8_t  ntcSmoothSec;  // Glättung der Temperatur (Zeitkonstante in s)
  float    ntcMaxRate;    // Plausibilität: max. Änderung in °C/s, schnellere Sprünge werden verworfen (0 = aus)
  NtcCfg   ntc[MAX_NTC];

  // --- Kühlung (Peltier-Element am Futterbecher)
  bool     coolEnabled;
  int8_t   coolPin;       // MOSFET (PWM) oder Relais
  uint8_t  coolMode;      // 0 = Ein/Aus (Hysterese), 1 = PWM proportional, 2 = PID
  uint8_t  coolSensor;    // Fühler am Becher
  float    coolSet;       // Solltemperatur Becher
  float    coolHyst;      // Hysterese (K)
  float    coolBand;      // PWM: volle Leistung bei Soll + Band (K)
  uint8_t  coolMinPwr;    // PWM: Mindestleistung %
  uint8_t  coolMaxPwr;    // PWM: Höchstleistung %
  uint32_t coolFreq;      // PWM-Frequenz
  bool     coolInvert;    // Ausgang Low-aktiv
  int8_t   hotSensor;     // Fühler heiße Seite (-1 = keiner)
  float    hotMax;        // Übertemperatur heiße Seite -> Peltier aus
  float    coolKp;        // PID: % pro K
  float    coolKi;        // PID: % pro K·s
  float    coolKd;        // PID: % pro K/s
  uint16_t coolMinCycle;  // Ein/Aus: Mindestzeit an bzw. aus (s)

  // --- Lüfter heiße Seite
  bool     fanEnabled;
  int8_t   fanPin;        // PWM (4-Pin-Lüfter oder MOSFET)
  uint32_t fanFreq;
  bool     fanInvert;
  uint8_t  fanMinCool;    // Mindestdrehzahl %, solange die Kühlung läuft
  uint8_t  fanBase;       // Grunddrehzahl % (Dauerbetrieb)
  int8_t   fanTachoPin;   // Tacho-Eingang (-1 = keiner)
  uint8_t  fanPulses;     // Tacho-Impulse pro Umdrehung
  uint16_t fanMinRpm;     // Peltier nur, wenn Lüfter mindestens so schnell dreht
  float    fanT[FAN_PTS]; // Lüfterkurve: Temperatur ...
  uint8_t  fanP[FAN_PTS]; // ... -> Drehzahl %

  // --- Zusatzausgang S_LED (L+/L-, z.B. LED-Leiste)
  int8_t   auxPin;
  uint8_t  auxMode;       // 0 aus, 1 an, 2 Zeitplan
  uint8_t  auxPct;        // Helligkeit %
  uint32_t auxFreq;
  uint16_t auxOnMin, auxOffMin;

  // --- LEDs (WS2812B)
  int8_t   ledPin;
  uint16_t ledCount;
  uint8_t  ledType;       // 0 = Panels 8x8 (64 LEDs je Panel), 1 = LED-Strip
  uint8_t  ledBrightness;
  uint8_t  ledMode;       // 0 aus, 1 Farbe, 2 Regenbogen, 3 Atmen, 4 Status, 5 Temperatur, 6 Welle, 7 Eisglitzern, 8 Farbwechsel
  uint8_t  ledSpeed;      // Animationstempo 1..10 (5 = normal)
  uint8_t  ledDensity;    // Dichte des Musters 1..10 (5 = normal)
  uint32_t ledColor;      // 0xRRGGBB
  uint8_t  ledOrder;      // 0 GRB, 1 RGB, 2 BRG, 3 RBG, 4 GBR, 5 BGR
  bool     ledDoseFx;     // Fortschrittsanzeige beim Dosieren
  bool     ledAlarmFx;    // Rot blinken bei Alarm
  uint16_t ledMaxMa;      // Strombegrenzung Panels (mA)
  bool     ledSched;      // Zeitsteuerung
  uint16_t ledOnMin;
  uint16_t ledOffMin;

  // --- Farbbereiche für Messwerte anderer Geräte (MultiMate) in der Übersicht
  // rot unter RL, orange bis L, grün L..H, orange bis RH, rot darüber
  float khRL, khL, khH, khRH;
  float poRL, poL, poH, poRH;
  float phRL, phL, phH, phRH;

  // --- Notfall-Alarm (Futter zu warm / Peltier kühlt nicht)
  bool     emergEnabled;
  float    emergTemp;     // Kältekammer ab dieser Temperatur = Notfall
  uint16_t coolFailMin;   // Peltier volle Leistung ohne Wirkung so lange = Notfall (0 = aus)
  int8_t   buzzerPin;     // aktiver Summer, -1 = keiner

  // --- WLAN-Steckdosen
  PlugCfg  plugs[MAX_PLUG];
  uint16_t maintMin;      // Wartung: nach x Minuten automatisch wieder an
};

extern Config cfg;

void configDefaults(Config& c);
void configToJson(const Config& c, JsonObject o, bool withSecrets);
// Wendet nur die im JSON vorhandenen Felder an. Gibt true zurück, wenn ein Neustart nötig ist.
bool configFromJson(Config& c, JsonObjectConst o);
bool configLoad();
bool configSave();
