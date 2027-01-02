#pragma once
#include <Wire.h>
#include "src/lib/Adafruit_AS7341.h"
#include "src/lib/Adafruit_AS7343.h"
#include "config.h"
#include "endpunkt.h"

// AS7343 und AS7341 haben beide die Adresse 0x39 -> automatische Erkennung.
class Sensor {
public:
  const char *name = "keiner";
  uint16_t roh[18] = {0};       // letzte Rohwerte, fuer die Anzeige
  uint8_t gain = 5;

  bool begin() {
    if (PIN_LED >= 0) pinMode(PIN_LED, OUTPUT);
    Wire.begin(PIN_SDA, PIN_SCL);
    Wire.setClock(400000);
    Wire.setTimeOut(50);
    if (_a41.begin())      { _typ = 41; name = "AS7341"; }
    else if (_a43.begin()) { _typ = 43; name = "AS7343"; }
    else                   { _typ = 0;  name = "keiner"; return false; }
    if (_typ == 41) _a41.setLEDCurrent(LED_MA);
    else            _a43.setLEDCurrent(LED_MA);
    led(false);                              // koennte nach einem Neustart noch leuchten
    zeit(false);
    setGain(gain);
    return true;
  }
  bool ok() const { return _typ != 0; }
  uint8_t typ() const { return _typ; }
  int kanaele() const { return _typ == 41 ? 12 : 18; }
  // Lampe bleibt an, bis dauer(false) kommt. Das Fremdlicht wird vorher einmal gemessen und weiter abgezogen.
  bool dauer(bool an, uint8_t test = 0) {
    _dauer = false; led(false);
    if (!an) return true;
    delay(20);
    if (!lies(_dunkel, test)) return false;
    led(true); _dauer = true;
    return true;
  }
  void led(bool an) {
    if (_dauer) an = true;
    if (PIN_LED >= 0) digitalWrite(PIN_LED, an ? HIGH : LOW);
    else if (_typ == 41) _a41.enableLED(an);
    else if (_typ == 43) _a43.enableLED(an);
  }
  // Kommt mit LED deutlich mehr Licht an als ohne?
  bool ledWirkt(uint8_t test) {
    Licht aus, an;
    led(false); delay(20);
    bool ok = lies(aus, test);
    led(true); delay(80);
    ok = lies(an, test) && ok;
    led(false);
    return ok && an.lang > 1.5f * aus.lang + 50;
  }

  // Waehlt die Verstaerkung so, dass kein Messkanal uebersteuert
  bool autoGain(uint8_t test) {
    led(true); delay(80);
    bool gut = false;
    for (int g = 10; g >= 0; g--) {
      setGain(g);
      Licht l;
      if (!lies(l, test)) break;
      if (max(l.kurz, max(l.lang, l.ref)) < 0.70f * VOLL) {
        gut = min(l.kurz, l.lang) > 100 && l.ref > 300; break;   // sonst zu dunkel
      }
    }
    led(false);
    return gut;
  }

  // Ein Bild fuer das Live-Spektrum; Verstaerkung passt sich ueber mehrere Bilder an
  bool live(bool an, bool &voll) {
    Licht l; voll = false;
    led(an); delay(30);
    for (int i = 0; i < 4; i++) {
      if (!lies(l, T_KH)) return false;
      uint16_t m = 0;
      for (int k = 0; k < kanaele(); k++) {
        if (_typ == 43 && (k % 6 == 4 || k % 6 == 5)) continue;    // Klar- und Flackerkanal
        if (_typ == 41 && (k == 4 || k == 5 || k == 10)) continue;
        m = max(m, roh[k]);
      }
      voll = m > 0.95f * VOLL;
      if (voll && gain > 0) setGain(gain > 3 ? gain - 3 : 0);
      else if (m < 0.2f * VOLL && gain < 10) { if (i == 3) break; setGain(gain + 1); }
      else break;
    }
    return true;
  }
  float faktor(uint8_t g) const { return g == 0 ? 0.5f : (float)(1u << (g - 1)); }

  // Median aus 5 Messungen, Fremdlicht abgezogen, auf Verstaerkung 1x normiert
  bool messe(Licht &out, uint8_t test) {
    Licht dunkel = _dunkel, m[5];
    if (!_dauer) {
      led(false); delay(20);
      if (!lies(dunkel, test)) return false;
      led(true); delay(60);
    }
    for (auto &x : m) if (!lies(x, test)) { led(false); return false; }
    led(false);
    for (auto &x : m)
      if (max(x.kurz, max(x.lang, x.ref)) > 0.97f * VOLL) return false;
    float f = gainFaktor();
    out.kurz = (median(m, &Licht::kurz) - dunkel.kurz) / f;
    out.lang = (median(m, &Licht::lang) - dunkel.lang) / f;
    out.ref  = (median(m, &Licht::ref)  - dunkel.ref)  / f;
    return true;
  }

  // Schnelle Einzelwerte des Referenzkanals fuer die Blasenerkennung.
  // Tiefrot wird von den Indikatorfarben kaum beeinflusst, von Luftblasen schon.
  void schnell(bool an) { zeit(an); led(an); if (an) delay(60); }
  bool schnellwert(float &w, uint8_t test) {
    Licht l; if (!lies(l, test)) return false;
    w = l.ref; return true;
  }

private:
  static constexpr float VOLL = 18000.0f;    // (ATIME+1)*(ASTEP+1)
  Adafruit_AS7341 _a41;
  Adafruit_AS7343 _a43;
  int _typ = 0;
  bool _dauer = false;
  Licht _dunkel;

  float gainFaktor() const { return faktor(gain); }

  void setGain(uint8_t g) {
    gain = g;
    if (_typ == 41) _a41.setGain((as7341_gain_t)g);
    if (_typ == 43) _a43.setGain((as7343_gain_t)g);
  }
  void zeit(bool schnell) {                  // je Zyklus 50 ms bzw. 17 ms
    uint8_t a = schnell ? 9 : 29;
    if (_typ == 41) { _a41.setATIME(a); _a41.setASTEP(599); }
    if (_typ == 43) { _a43.setATIME(a); _a43.setASTEP(599); }
  }

  bool lies(Licht &l, uint8_t test) {
    if (_typ == 41) {
      // nicht readAllChannels(): das wuerde bei Sensorausfall ewig warten
      _a41.startReading();
      uint32_t t0 = millis();
      while (!_a41.checkReadingProgress()) {
        if (millis() - t0 > 1000) return false;
        delay(1);
      }
      _a41.getAllChannels(roh);
      l.kurz = roh[test == T_KH ? AS7341_CHANNEL_445nm_F2 : AS7341_CHANNEL_515nm_F4];
      l.lang = roh[AS7341_CHANNEL_630nm_F7];
      l.ref  = roh[AS7341_CHANNEL_680nm_F8];
      return true;
    }
    if (_typ == 43) {
      if (!_a43.readAllChannels(roh)) return false;
      l.kurz = roh[test == T_KH ? AS7343_CHANNEL_FZ : AS7343_CHANNEL_F4];
      l.lang = roh[test == T_KH ? AS7343_CHANNEL_FXL : AS7343_CHANNEL_F6];
      l.ref  = roh[AS7343_CHANNEL_F7];
      return true;
    }
    return false;
  }

  static float median(const Licht *m, float Licht::*k) {
    float a[5];
    for (int i = 0; i < 5; i++) a[i] = m[i].*k;
    for (int i = 1; i < 5; i++)
      for (int j = i; j > 0 && a[j] < a[j - 1]; j--) { float t = a[j]; a[j] = a[j - 1]; a[j - 1] = t; }
    return a[2];
  }
};
