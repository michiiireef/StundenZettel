#pragma once
#include <Arduino.h>
#include <driver/gpio.h>
#include "config.h"

// Schrittausgabe per Hardware-Timer (40 kHz) mit Rampe. Es laeuft immer nur eine Pumpe.
namespace pumpen {
static const uint32_t TAKT = 40000;
static hw_timer_t *timer = nullptr;
static volatile bool     laeuft = false, high = false;
static volatile uint32_t rest = 0, rampe = 0, phase = 0, inc = 0, incZiel = 0, incRampe = 0, incMin = 0;
static volatile gpio_num_t pin = GPIO_NUM_NC;

// Je Pumpe auf der Weboberflaeche einstellbar, gilt ab dem naechsten Lauf
struct Motor { bool umkehr[PUMPEN], sanft[PUMPEN]; };
static Motor motor;
static bool dran[PUMPEN];                  // angeschlossen? sonst gesperrt
static uint16_t hz[PUMPEN];                // Schritte/s je Pumpe (App: ml/min), eigener NVS-Eintrag "hz1"
static bool enHigh = false;                // false: EN LOW = Treiber an (A4988, DRV8825, TMC). true: umgekehrt. NVS "enp"
static const uint32_t HZ_MIN = 300, HZ_MAX = 18000;
inline void standard() { for (int i = 0; i < PUMPEN; i++) { motor.umkehr[i] = PUMPE[i].invertieren; motor.sanft[i] = true; dran[i] = i < ERSTE_PUMPEN; hz[i] = PUMPE[i].schritteProSek; } }
inline uint32_t hzVon(uint8_t id) { return constrain((uint32_t)hz[id], HZ_MIN, HZ_MAX); }

static void IRAM_ATTR isr() {
  if (!laeuft) return;
  if (high) {
    gpio_set_level((gpio_num_t)pin, 0); high = false;
    if (rest == 0) { laeuft = false; return; }
  }
  if (rest <= rampe) { if (inc > incMin + incRampe) inc = inc - incRampe; }
  else if (inc < incZiel) inc = inc + incRampe;
  uint32_t alt = phase;
  phase = phase + inc;
  if (phase < alt) {                       // Ueberlauf = ein Schritt
    gpio_set_level((gpio_num_t)pin, 1); high = true;
    if (inc < incZiel && rest > rampe) rampe = rampe + 1;
    rest = rest - 1;
  }
}

inline void motorenAus() {
  for (auto &p : PUMPE) if (p.en >= 0) digitalWrite(p.en, enHigh ? LOW : HIGH);
}

inline bool begin() {
  for (auto &p : PUMPE) {
    if (p.en >= 0) { pinMode(p.en, OUTPUT); digitalWrite(p.en, HIGH); }
    pinMode(p.step, OUTPUT); digitalWrite(p.step, LOW);
    if (p.dir >= 0) pinMode(p.dir, OUTPUT);
  }
  pinMode(PIN_RST, OUTPUT); digitalWrite(PIN_RST, HIGH);   // erst wenn alle Motoren aus sind
  timer = timerBegin(1000000);
  if (!timer) return false;
  timerAttachInterrupt(timer, &isr);
  timerAlarm(timer, 1000000 / TAKT, true, 0);
  return true;
}

inline void starte(uint8_t id, uint32_t schritte, bool rueckwaerts) {
  const PumpeCfg &p = PUMPE[id];
  if (!schritte || !dran[id]) return;
  motorenAus();
  if (p.dir >= 0) digitalWrite(p.dir, (rueckwaerts != motor.umkehr[id]) ? HIGH : LOW);
  digitalWrite(p.en, enHigh ? HIGH : LOW);
  delay(3);
  uint32_t hz = hzVon(id);
  uint32_t hzMin = min<uint32_t>(HZ_MIN, hz);
  pin = (gpio_num_t)p.step;
  incZiel  = (uint32_t)(((uint64_t)hz << 32) / TAKT);
  incMin   = (uint32_t)(((uint64_t)hzMin << 32) / TAKT);
  incRampe = motor.sanft[id] ? incZiel / (TAKT / 4) + 1 : 0;   // 0,25 s bis volle Geschwindigkeit
  inc = motor.sanft[id] ? incMin : incZiel; phase = 0; rampe = 0; rest = schritte; high = false;
  laeuft = true;
}

inline void stopp() {
  laeuft = false;
  delayMicroseconds(60);
  if (pin != GPIO_NUM_NC) gpio_set_level((gpio_num_t)pin, 0);
  high = false;
  motorenAus();
}
}  // namespace pumpen
