#pragma once
// Becken-pH in Echtzeit: pH-Sonde mit Verstärkerplatine (z.B. DFRobot Gravity pH V2) an einem ADS1115.
// Der ADS1115 hängt am selben I2C-Bus wie der Farbsensor (SDA 21, SCL 22, Adresse 0x48, ADDR an GND).
// Eigener schlanker Treiber (zwei Register), keine Bibliothek nötig.
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <math.h>
#include <time.h>

namespace ph {
struct Cfg { uint8_t an, kanal, addr, rsv; float u[2], p[2]; float off; uint32_t kalZeit; uint16_t tage, rsv2; };   // Kalibrierpunkte: Spannung (mV) -> pH, Offset, letzte Kalibrierung, Erinnerung
static Cfg c;
static bool da = false;                   // ADS1115 antwortet
static float mv = NAN, roh = NAN;         // geglättet / letzter Rohwert, mV
static uint32_t nr = 0;                   // zählt Messwerte (App erkennt neue)
static uint8_t fehlt = 0;
static uint32_t tLese = 0, tInit = 0, tSek = 0, tHist = 0;
static float sek[8]; static uint8_t sekI = 0, sekN = 0;   // je Sekunde ein Wert, für "stabil"
static const int HIST = 288;              // 24 h, alle 5 min ein Mittelwert (pH x 100)
static const uint32_t HIST_MS = 300000;
static int16_t hist[HIST]; static uint16_t histN = 0;
static float histSum = 0; static uint16_t histZahl = 0;

inline void standard() { c = {0, 0, 0x48, 0, {1500.0f, 2032.0f}, {7.0f, 4.0f}, 0.0f, 0, 30, 0}; }   // DFRobot pH V2, ungefähr
inline bool gueltig(const Cfg &x) { return x.kanal < 4 && x.addr >= 0x48 && x.addr <= 0x4B && fabsf(x.u[0] - x.u[1]) > 20 && fabsf(x.p[0] - x.p[1]) > 0.5f && fabsf(x.off) <= 5 && x.tage <= 365; }
inline void laden() {
  standard();
  Preferences p; if (p.begin("ph", true)) { Cfg x; if (p.getBytesLength("c") == sizeof x) { p.getBytes("c", &x, sizeof x); if (gueltig(x)) c = x; } p.end(); }
}
inline void speichern() { Preferences p; if (p.begin("ph", false)) { p.putBytes("c", &c, sizeof c); p.end(); } }

// Dauerbetrieb, Eingang AINx gegen GND, ±4,096 V (0,125 mV je Stufe), 128 Messungen/s
inline bool starten() {
  uint16_t k = ((4 + c.kanal) << 12) | (1 << 9) | (0 << 8) | (4 << 5) | 3;
  Wire.beginTransmission(c.addr); Wire.write(0x01); Wire.write(k >> 8); Wire.write(k & 0xFF);
  da = Wire.endTransmission() == 0;
  mv = roh = NAN; sekN = 0; fehlt = 0;
  return da;
}
inline bool lies(float &m) {
  Wire.beginTransmission(c.addr); Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((int)c.addr, 2) != 2) return false;
  int16_t r = (int16_t)((Wire.read() << 8) | Wire.read());
  m = r * 0.125f;
  return true;
}

inline float steilheit() { return (c.u[1] - c.u[0]) / (c.p[1] - c.p[0]); }   // mV je pH
inline float sonde() { return isnan(mv) ? NAN : c.p[0] + (mv - c.u[0]) / steilheit(); }   // ohne Offset
inline float wert() { return sonde() + c.off; }
inline bool faellig() { time_t n = time(nullptr); return c.an && c.tage && n > 1700000000 && (!c.kalZeit || n - (time_t)c.kalZeit > (time_t)c.tage * 86400); }
inline bool stabil() {                    // letzte 5 s innerhalb von 1,5 mV
  if (sekN < 5) return false;
  float lo = 1e9, hi = -1e9;
  for (int i = 0; i < 5; i++) { float v = sek[(sekI + 8 - 1 - i) % 8]; lo = min(lo, v); hi = max(hi, v); }
  return hi - lo < 1.5f;
}

// aus loop(): alle 100 ms lesen, gleitend glätten
inline void schritt() {
  if (!c.an) { da = false; return; }
  uint32_t t = millis();
  if (!da) { if (t - tInit > 5000 || !tInit) { tInit = t; if (starten()) delay(10); } if (!da) return; }
  if (t - tLese < 100) return;
  tLese = t;
  float m;
  if (!lies(m)) { if (++fehlt > 10) da = false; return; }
  fehlt = 0; roh = m;
  mv = isnan(mv) ? m : mv + (m - mv) * 0.15f;
  nr++;
  if (t - tSek >= 1000) { tSek = t; sek[sekI] = mv; sekI = (sekI + 1) % 8; if (sekN < 8) sekN++; }
  float w = wert();
  if (isfinite(w)) { histSum += w; histZahl++; }
  if (!tHist) tHist = t;
  if (t - tHist >= HIST_MS) {
    tHist = t;
    if (histZahl) { hist[histN % HIST] = (int16_t)lroundf(histSum / histZahl * 100); histN++; }
    histSum = 0; histZahl = 0;
  }
}

inline void json(String &j, bool mitVerlauf) {
  char b[360]; float w = wert();
  snprintf(b, sizeof b, "{\"an\":%s,\"da\":%s,\"v\":%s,\"mv\":%s,\"roh\":%s,\"stabil\":%s,\"kanal\":%u,\"addr\":%u,\"kal\":[[%.1f,%.2f],[%.1f,%.2f]],\"steil\":%.1f,\"off\":%.2f,\"kalZeit\":%lu,\"tage\":%u,\"faellig\":%s,\"nr\":%lu",
           c.an ? "true" : "false", da ? "true" : "false", isfinite(w) && da ? String(w, 3).c_str() : "null",
           isfinite(mv) && da ? String(mv, 1).c_str() : "null", isfinite(roh) && da ? String(roh, 1).c_str() : "null",
           stabil() ? "true" : "false", c.kanal, c.addr, c.u[0], c.p[0], c.u[1], c.p[1], steilheit(), c.off, (unsigned long)c.kalZeit, c.tage, faellig() ? "true" : "false", (unsigned long)nr);
  j += b;
  if (mitVerlauf) {                       // älteste zuerst, je 5 min
    j += ",\"histMin\":5,\"hist\":[";
    int n = min((int)histN, HIST);
    for (int i = 0; i < n; i++) { if (i) j += ','; j += hist[(histN - n + i) % HIST]; }
    j += ']';
  }
  j += '}';
}
}  // namespace ph
