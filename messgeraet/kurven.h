#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include "config.h"

// Je Element (KH, Ca, Mg) eine eigene Titrationskurve mit Zeit, ml, Farbwert und
// allen optischen Kanaelen. Bleibt im Flash erhalten, auch nach einem Neustart.
struct Kanal { uint8_t idx; const char *name; uint16_t nm; };

static const Kanal KAN43[] = {               // idx = Position in Sensor::roh
  {12, "F1", 405}, {6, "F2", 425}, {0, "FZ", 450}, {7, "F3", 475}, {8, "F4", 515}, {15, "F5", 550},
  {1, "FY", 555}, {2, "FXL", 600}, {9, "F6", 640}, {13, "F7", 690}, {14, "F8", 745}, {3, "NIR", 855} };
static const Kanal KAN41[] = {
  {0, "F1", 415}, {1, "F2", 445}, {2, "F3", 480}, {3, "F4", 515}, {6, "F5", 555},
  {7, "F6", 590}, {8, "F7", 630}, {9, "F8", 680}, {11, "NIR", 910} };
static const int KAN_MAX = 12;

struct KPunkt { uint16_t zeit, ml, r; uint16_t k[KAN_MAX]; };   // 0,1 s | 0,001 ml | 0,0001
enum KZustand : uint8_t { K_LEER, K_LAEUFT, K_FERTIG, K_ABBRUCH };
struct KKopf { uint32_t kennung, start; float endMl; uint16_t n; uint8_t typ, zustand; };

class Kurve {
public:
  static const int MAXP = 270;
  KKopf k = {};
  KPunkt p[MAXP];

  static int kanaele(uint8_t typ, const Kanal *&liste) {
    if (typ == 41) { liste = KAN41; return sizeof KAN41 / sizeof KAN41[0]; }
    liste = KAN43; return typ == 43 ? sizeof KAN43 / sizeof KAN43[0] : 0;
  }
  void start(uint8_t typ, uint32_t unixzeit) {
    k = { KENNUNG, unixzeit, 0, 0, typ, K_LAEUFT }; _t0 = millis();
  }
  void punkt(float ml, float r, const uint16_t *roh) {
    if (k.n >= MAXP) return;
    KPunkt &x = p[k.n];
    x.zeit = min<uint32_t>((millis() - _t0) / 100, 65535);
    x.ml = lroundf(ml * 1000); x.r = lroundf(constrain(r, 0.0f, 1.0f) * 10000);
    const Kanal *l; int n = kanaele(k.typ, l);
    for (int i = 0; i < KAN_MAX; i++) x.k[i] = i < n ? roh[l[i].idx] : 0;
    k.n++;
  }
  void speichern(int id) {
    File f = LittleFS.open(pfad(id), "w");
    if (!f) return;
    f.write((const uint8_t *)&k, sizeof k);
    f.write((const uint8_t *)p, k.n * sizeof(KPunkt));
    f.close();
  }
  void laden(int id) {
    if (!LittleFS.exists(pfad(id))) return;
    File f = LittleFS.open(pfad(id), "r");
    KKopf h;
    if (f && f.read((uint8_t *)&h, sizeof h) == sizeof h && h.kennung == KENNUNG && h.n <= MAXP &&
        f.read((uint8_t *)p, h.n * sizeof(KPunkt)) == h.n * sizeof(KPunkt)) k = h;
    if (f) f.close();
  }

private:
  static const uint32_t KENNUNG = 0x4B563031;
  uint32_t _t0 = 0;
  static const char *pfad(int id) { static const char *P[] = { "/kh.bin", "/ca.bin", "/mg.bin" }; return P[id]; }
};
