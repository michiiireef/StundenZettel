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

// Vorlauf: Die Farbe wandert beim Dosieren langsam mit (mehr Farbstoff, sinkender pH). Ein Umschlag ist es erst,
// wenn sie sich innerhalb EINER Portion deutlich aendert. 0 = weiter, 1 = Umschlag beginnt, 2 = schon zu weit
inline int vorlaufUrteil(float r, float vorher, float r0) {
  float d = fabsf(r - vorher);
  return d > 0.12f ? 2 : d > 0.06f || fabsf(r - r0) > 0.25f ? 1 : 0;
}

class Endpunkt {
public:
  static const int MAXP = 250;
  float v[MAXP], r[MAXP];
  int n = 0;

  void start(float r0, float minAenderung) { n = 0; _r0 = r0; _min = minAenderung; }

  bool voll() const { return n >= MAXP; }

  // Wie nah ist der Umschlag? 0 = Farbe wandert hoechstens langsam, ab 1 = sie kippt. Zaehlt nur die Aenderung auf den
  // letzten 0,15 ml: Ueber die ganze Strecke summiert sieht langsames Wandern irgendwann wie ein Umschlag aus.
  float naehe() const {
    if (n < 2) return 0;
    int a = n - 1;
    while (a > 0 && v[n - 1] - v[a] < 0.149f) a--;
    float jetzt = n > 2 && a < n - 2 ? (r[n - 1] + r[n - 2]) / 2 : r[n - 1];
    float vorher = a > 0 ? (r[a] + r[a - 1]) / 2 : r[a];
    return (fabsf(jetzt - vorher) - 0.05f) / (_min * 0.3f);
  }
  // Kleinster Schritt, mit dem die Messpunkte bis zur groessten Menge reichen
  float schrittBoden(float maxMl) const { return n < MAXP - 10 ? (maxMl - v[n - 1]) / (MAXP - 10 - n) : 0.05f; }

  // Messpunkt anhaengen; true = Umschlag vollstaendig durchlaufen
  bool punkt(float ml, float verh) {
    if (voll()) return false;
    v[n] = ml; r[n] = verh; n++;
    if (n < 7 || sprung() < _min) return false;
    for (int i = n - 3; i < n; i++) if (fabsf(r[i] - _r0) < _min) return false;      // ein Ausreisser ist kein Umschlag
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
  float mitte(int i) const {                 // Median mit den Nachbarn, am Rand der Wert selbst
    if (i < 1 || i > n - 2) return r[i];
    return fmaxf(fminf(r[i - 1], r[i + 1]), fminf(fmaxf(r[i - 1], r[i + 1]), r[i]));
  }
  // Groesste Aenderung auf kurzer Strecke. Ein Umschlag ist steil; wandert die Farbe nur langsam, zaehlt das nicht.
  float sprung() const {
    float g = 0;
    for (int i = 0; i < n - 1; i++)
      for (int j = i + 1; j < n && (j == i + 1 || v[j] - v[i] <= fmaxf(0.3f, 0.15f * v[j])); j++) g = fmaxf(g, fabsf(mitte(j) - mitte(i)));
    return g;
  }
  float steigung(int i) const {
    int a = i - 1, b = i + 1;               // mindestens 0,04 ml breit, sonst misst man bei feinen Schritten nur Rauschen
    while (v[b] - v[a] < 0.039f && (a > 0 || b < n - 1)) { if (a > 0) a--; if (b < n - 1) b++; }
    float dv = v[b] - v[a];
    return dv > 0 ? fabsf(r[b] - r[a]) / dv : 0;
  }
};

// Verbrauch -> mmol/l in der Probe (HCl: Alkalitaet in meq/l, EDTA: Ca bzw. Ca+Mg)
inline float mmolProLiter(float ml, float mol, float probeMl) {
  return ml * mol / probeMl * 1000.0f;
}
static const float DKH_PRO_MEQ = 2.804f, MG_CA = 40.078f, MG_MG = 24.305f;
