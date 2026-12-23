#pragma once
// WS2812-LEDs (z.B. zwei 8x8-Panele hintereinander) an EINER Datenleitung.
// Jeder Test (KH, Ca, Mg) hat einen frei einstellbaren LED-Bereich (von..bis) und eine Farbe.
// Während einer Messung leuchtet der Bereich des laufenden Tests. Ausgabe per RMT, ohne Bibliothek.
#include <Arduino.h>
#include "ablauf.h"

namespace leds {
static const int8_t PINS[] = { 2, 16, 17 };        // Platine: GPIO 2 (über 74AHCT125 auf 5 V)
static const uint16_t N_MAX = 512;                  // LEDs gesamt

struct Cfg {
  int8_t   pin;          // -1 = aus
  uint8_t  hell;         // 0..255
  uint16_t n;            // LEDs gesamt (alle Panele zusammen)
  uint16_t von[TESTS];   // erste LED je Test (1..n)
  uint16_t bis[TESTS];   // letzte LED je Test (von..n)
  uint32_t farbe[TESTS]; // 0xRRGGBB je Test
  bool     an;
};
static Cfg c;
static rmt_data_t *buf = nullptr;
static int8_t aktPin = -1;
static uint16_t bufN = 0;
static int8_t zeigt = -2;                            // Test, dessen Bereich leuchtet; -1 = alles aus
static uint32_t testBis = 0;
static int8_t testT = -1;
static bool neu = true;

inline void standard() {
  c.pin = 2; c.n = 128; c.hell = 60; c.an = true;
  c.von[T_KH] = 1;  c.bis[T_KH] = 43;
  c.von[T_CA] = 44; c.bis[T_CA] = 86;
  c.von[T_MG] = 87; c.bis[T_MG] = 128;
  c.farbe[T_KH] = 0x1E90FF; c.farbe[T_CA] = 0x30FF60; c.farbe[T_MG] = 0xB040FF;
}
inline bool pinErlaubt(int p) { if (p == -1) return true; for (auto x : PINS) if (x == p) return true; return false; }
inline bool gueltig(const Cfg &x) {
  if (!pinErlaubt(x.pin) || x.n < 1 || x.n > N_MAX) return false;
  for (int i = 0; i < TESTS; i++) if (x.von[i] < 1 || x.bis[i] < x.von[i] || x.bis[i] > x.n) return false;
  return true;
}

// Pin und Puffer passend zur Einstellung vorbereiten
inline void einrichten() {
  if (aktPin == c.pin && buf && bufN == c.n) return;
  if (aktPin >= 0) { rmtDeinit(aktPin); pinMode(aktPin, INPUT); aktPin = -1; }
  free(buf); buf = nullptr; bufN = 0;
  if (c.pin < 0) return;
  buf = (rmt_data_t *)malloc(sizeof(rmt_data_t) * 24 * c.n);
  if (!buf) return;
  if (!rmtInit(c.pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 10000000)) { free(buf); buf = nullptr; return; }
  aktPin = c.pin; bufN = c.n;
}

// t = Test, dessen Bereich leuchtet (-1 = alle aus)
inline void schreibe(int8_t t) {
  einrichten();
  if (!buf) return;
  uint32_t f = t >= 0 ? (c.farbe[t] ? c.farbe[t] : 0xFFFFFF) : 0;
  uint8_t r = ((f >> 16) & 255) * c.hell / 255, g = ((f >> 8) & 255) * c.hell / 255, b = (f & 255) * c.hell / 255;
  uint32_t an = ((uint32_t)g << 16) | ((uint32_t)r << 8) | b, k = 0;
  for (uint16_t i = 1; i <= c.n; i++) {
    uint32_t grb = (t >= 0 && i >= c.von[t] && i <= c.bis[t]) ? an : 0;
    for (int bit = 23; bit >= 0; bit--) {
      bool eins = grb >> bit & 1;                     // 10 MHz: 0,1 us je Takt
      buf[k].level0 = 1; buf[k].duration0 = eins ? 8 : 4;
      buf[k].level1 = 0; buf[k].duration1 = eins ? 4 : 8;
      k++;
    }
  }
  rmtWrite(c.pin, buf, k, 100);
  delayMicroseconds(300);                                // Reset-Pause
}

inline void laden() {
  standard();
  if (nvs.getBytesLength("led2") == sizeof c) nvs.getBytes("led2", &c, sizeof c);
  if (!gueltig(c)) standard();
  neu = true;
}
inline void speichern() { nvs.putBytes("led2", &c, sizeof c); neu = true; }
inline void test(int8_t t) { testT = t; testBis = millis() + 5000; neu = true; }

// aus loop(): nur bei Aenderung neu schreiben
inline void schritt() {
  static uint32_t t = 0, auffr = 0;
  if (millis() - t < 100) return;
  t = millis();
  int8_t soll = -1;
  if (testT >= 0 && millis() < testBis) soll = testT;
  else if (c.an && messTest >= 0) soll = messTest;
  if (testT >= 0 && millis() >= testBis) { testT = -1; neu = true; }
  if (c.pin < 0) { if (aktPin >= 0) einrichten(); zeigt = -2; return; }
  // alle 10 s auffrischen, falls eine LED nach einer Stoerung falsch leuchtet
  if (soll != zeigt || neu || millis() - auffr > 10000) { schreibe(soll); zeigt = soll; neu = false; auffr = millis(); }
}
}  // namespace leds
