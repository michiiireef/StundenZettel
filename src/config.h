#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

#define MAX_NTC   3
#define MAX_SCHED 8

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

struct SchedCfg {
  bool     enabled;
  uint16_t min;      // Minute des Tages (0..1439)
  float    ml;
  uint8_t  days;     // Bit0 = Mo ... Bit6 = So
};

struct Config {
  // --- WLAN / System
  String ssid, pass, hostname, apPass, tz, ntp;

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
  NtcCfg   ntc[MAX_NTC];

  // --- Thermostat-Ausgang (optional, z.B. Lüfter/Peltier/Relais)
  bool     thermoEnabled;
  int8_t   thermoPin;
  uint8_t  thermoSensor;
  bool     thermoCooling; // true = Kühlen, false = Heizen
  float    thermoSet;
  float    thermoHyst;
  bool     thermoInvert;

  // --- LEDs (WS2812B)
  int8_t   ledPin;
  uint16_t ledCount;
  uint8_t  ledBrightness;
  uint8_t  ledMode;       // 0 aus, 1 Farbe, 2 Regenbogen, 3 Atmen, 4 Status, 5 Temperatur
  uint32_t ledColor;      // 0xRRGGBB
  uint8_t  ledOrder;      // 0 GRB, 1 RGB, 2 BRG, 3 RBG, 4 GBR, 5 BGR
  bool     ledDoseFx;     // Fortschrittsanzeige beim Dosieren
  bool     ledAlarmFx;    // Rot blinken bei Alarm
  bool     ledSched;      // Zeitsteuerung
  uint16_t ledOnMin;
  uint16_t ledOffMin;
};

extern Config cfg;

void configDefaults(Config& c);
void configToJson(const Config& c, JsonObject o, bool withSecrets);
// Wendet nur die im JSON vorhandenen Felder an. Gibt true zurück, wenn ein Neustart nötig ist.
bool configFromJson(Config& c, JsonObjectConst o);
bool configLoad();
bool configSave();
