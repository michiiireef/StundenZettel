#pragma once
// LED-Panele (WS2812) an einer Datenleitung, hintereinander: je ein Panel pro Test.
// Es leuchtet das Panel des Tests, der gerade gemessen wird. Ausgabe per RMT, ohne Bibliothek.
#include <Arduino.h>
#include "ablauf.h"

namespace leds {
static const int8_t PINS[] = { 2, 16, 17 };        // frei auf der Platine; alle anderen sind belegt
static const uint16_t N_MAX = 256;                  // LEDs je Panel

struct Cfg {
  int8_t   pin;          // -1 = aus
  uint16_t n;            // LEDs je Panel
  uint8_t  hell;         // 0..255
  uint8_t  panel[TESTS]; // Panel (0..2) je Test
  uint32_t farbe[TESTS]; // 0xRRGGBB je Test
  bool     an;
};
static Cfg c;
static rmt_data_t *buf = nullptr;
static int8_t aktPin = -1;
static int8_t zeigt = -2;                            // -1 = alles aus
static uint32_t testBis = 0;
static int8_t testPanel = -1;
static bool neu = true;

inline void standard() {
  c.pin = -1; c.n = 64; c.hell = 60; c.an = true;
  c.panel[T_CA] = 0; c.panel[T_MG] = 1; c.panel[T_KH] = 2;      // 1 = Ca, 2 = Mg, 3 = KH
  c.farbe[T_KH] = 0x1E90FF; c.farbe[T_CA] = 0x30FF60; c.farbe[T_MG] = 0xB040FF;
}
inline bool pinErlaubt(int p) { if (p == -1) return true; for (auto x : PINS) if (x == p) return true; return false; }
inline bool gueltig(const Cfg &x) {
  if (!pinErlaubt(x.pin) || x.n < 1 || x.n > N_MAX) return false;
  for (int i = 0; i < TESTS; i++) if (x.panel[i] > 2) return false;
  return true;
}

// Pin und Puffer passend zur Einstellung vorbereiten
inline void einrichten() {
  if (aktPin == c.pin && buf) return;
  if (aktPin >= 0) { rmtDeinit(aktPin); pinMode(aktPin, INPUT); aktPin = -1; }
  free(buf); buf = nullptr;
  if (c.pin < 0) return;
  buf = (rmt_data_t *)malloc(sizeof(rmt_data_t) * 24 * 3 * c.n);
  if (!buf) return;
  if (!rmtInit(c.pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 10000000)) { free(buf); buf = nullptr; return; }
  aktPin = c.pin;
}

inline void schreibe(int8_t panel) {
  einrichten();
  if (!buf) return;
  uint32_t k = 0;
  for (int p = 0; p < 3; p++) {
    uint32_t f = 0;
    if (p == panel) for (int i = 0; i < TESTS; i++) if (c.panel[i] == p) { f = c.farbe[i]; break; }
    if (p == panel && !f && p == testPanel && millis() < testBis) f = 0xFFFFFF;   // Test eines unbelegten Panels
    uint8_t r = ((f >> 16) & 255) * c.hell / 255, g = ((f >> 8) & 255) * c.hell / 255, b = (f & 255) * c.hell / 255;
    uint32_t grb = ((uint32_t)g << 16) | ((uint32_t)r << 8) | b;
    for (uint16_t i = 0; i < c.n; i++)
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
  if (nvs.getBytesLength("led1") == sizeof c) nvs.getBytes("led1", &c, sizeof c);
  if (!gueltig(c)) standard();
  neu = true;
}
inline void speichern() { nvs.putBytes("led1", &c, sizeof c); neu = true; }
inline void test(int8_t panel) { testPanel = panel; testBis = millis() + 5000; neu = true; }

// aus loop(): nur bei Aenderung neu schreiben
inline void schritt() {
  static uint32_t t = 0, auffr = 0;
  if (millis() - t < 100) return;
  t = millis();
  int8_t soll = -1;
  if (testPanel >= 0 && millis() < testBis) soll = testPanel;
  else if (c.an && messTest >= 0) soll = c.panel[messTest];
  if (testPanel >= 0 && millis() >= testBis) { testPanel = -1; neu = true; }
  if (c.pin < 0) { if (aktPin >= 0) einrichten(); zeigt = -2; return; }
  // alle 10 s auffrischen, falls ein Panel nach einer Stoerung falsch leuchtet
  if (soll != zeigt || neu || millis() - auffr > 10000) { schreibe(soll); zeigt = soll; neu = false; auffr = millis(); }
}
}  // namespace leds
