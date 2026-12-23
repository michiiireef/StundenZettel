#pragma once
// Reine Rechenlogik ohne Hardware (dadurch am PC testbar)
#include <math.h>
#include <stdint.h>

struct Licht { float kurz, lang, ref; };   // Helligkeiten der drei Messkanaele

// Farbverhaeltnis 0..1: Anteil der "blauen" Farbform an der Gesamtfaerbung.
// Truebung wird ueber den Referenzkanal (tiefrot) abgezogen, die Farbstoffmenge
// kuerzt sich heraus. NAN = noch zu wenig Farbe.
inline float farbverhaeltnis(const Licht &leer, const Licht &jetzt) {
  if (jetzt.kurz <= 0 || jetzt.lang <= 0 || jetzt.ref <= 0 ||
      leer.kurz <= 0 || leer.lang <= 0 || leer.ref <= 0) return NAN;
  float aRef  = log10f(leer.ref  / jetzt.ref);
  float aKurz = log10f(leer.kurz / jetzt.kurz) - aRef;
  float aLang = log10f(leer.lang / jetzt.lang) - aRef;
  if (aKurz < 0) aKurz = 0;
  if (aLang < 0) aLang = 0;
  float summe = aKurz + aLang;
  return summe < 0.02f ? NAN : aLang / summe;
}

class Endpunkt {
public:
  static const int MAXP = 250;
  float v[MAXP], r[MAXP];
  int n = 0;

  void start(float r0, float minAenderung) { n = 0; _r0 = r0; _min = minAenderung; }

  bool voll() const { return n >= MAXP; }

  // Messpunkt anhaengen; true = Umschlag vollstaendig durchlaufen
  bool punkt(float ml, float verh) {
    if (voll()) return false;
    v[n] = ml; r[n] = verh; n++;
    if (n < 7 || fabsf(verh - _r0) < _min) return false;
    float smax = 0;
    for (int i = 1; i < n - 1; i++) smax = fmaxf(smax, steigung(i));
    if (smax <= 0) return false;
    for (int i = n - 4; i < n - 1; i++)
      if (steigung(i) > 0.25f * smax) return false;
    return true;
  }

  // Schwerpunkt der Steigung rund um ihr Maximum -> feiner als ein Dosierschritt
  float ergebnis() const {
    int m = -1; float smax = 0;
    for (int i = 1; i < n - 1; i++)
      if (steigung(i) > smax) { smax = steigung(i); m = i; }
    if (m < 0) return NAN;
    int a = m, b = m;
    while (a > 1     && steigung(a - 1) > 0.3f * smax) a--;
    while (b < n - 2 && steigung(b + 1) > 0.3f * smax) b++;
    float s = 0, sv = 0;
    for (int i = a; i <= b; i++) { s += steigung(i); sv += steigung(i) * v[i]; }
    return sv / s;
  }

private:
  float _r0 = 0, _min = 0.15f;
  float steigung(int i) const {
    float dv = v[i + 1] - v[i - 1];
    return dv > 0 ? fabsf(r[i + 1] - r[i - 1]) / dv : 0;
  }
};

// Verbrauch -> mmol/l in der Probe (HCl: Alkalitaet in meq/l, EDTA: Ca bzw. Ca+Mg)
inline float mmolProLiter(float ml, float mol, float probeMl) {
  return ml * mol / probeMl * 1000.0f;
}
static const float DKH_PRO_MEQ = 2.804f, MG_CA = 40.078f, MG_MG = 24.305f;
