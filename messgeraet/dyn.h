#pragma once
#include <Arduino.h>
#include "config.h"

// Erweiterte Messeinstellungen (Dynamische Titration, Stabilisierung, Endpunkt, Spuelung, Korrektur).
// Alle Startwerte lassen den Messablauf so, wie er ohne diese Datei war. Gespeichert als float-Feld unter
// NVS "dyn1": neue Eintraege nur HINTEN anfuegen, dann bleiben alte Werte beim Update gueltig.
namespace dyn {
enum Feld : uint8_t { WMAX, EXPO, AD_AN, AD_SW, AD_F, A_S, A_SW, A_DYN, B_S, B_SW, B_DYN, PRUEF, TOL, VORF, REST,
                      SCHNELL, SCHUTZ, SCHUTZ_ML, SCHUTZ_AB, LEITUNG, MOL_KH, MOL_EDTA, OFF_KH, OFF_CA, OFF_MG, ERINN, RUECK, DURCH, FELDER };
struct Def { const char *key; float min, max, std; };
static const Def D[FELDER] = {
  { "wmax",   0,      60,    0      },   // s Beruhigen nahe am Umschlag, 0 = wie "ruhe"
  { "expo",   0.5f,   6,     2.5f   },   // Form der Rampe von Schritt max. auf min.
  { "adan",   0,      1,     0      },   // nach jeder Dosis warten, bis der Farbwert ruhig ist
  { "adsw",   0.0005f,0.1f,  0.003f },   // Aenderung des Farbwerts pro s
  { "adf",    1,      10,    4      },   // hoechstens das x-fache der Wartezeit
  { "as",     0,      600,   0      },   // 3a Ruhezeit s
  { "asw",    0.0005f,0.1f,  0.005f },   // relative Lichtaenderung pro s
  { "adyn",   0,      1,     1      },
  { "bs",     0,      600,   0      },   // 3b Mischzeit s
  { "bsw",    0.0005f,0.1f,  0.005f },
  { "bdyn",   0,      1,     1      },
  { "pruef",  0,      120,   0      },   // s am Endpunkt nachruehren und pruefen
  { "tol",    0.001f, 0.1f,  0.008f },
  { "vorf",   0,      3,     VORFUELL_EXTRA_ML },
  { "rest",   0,      3,     0      },   // ml, die nach dem Abpumpen stehen bleiben
  { "schnell",0,      1,     0      },
  { "schutz", 0,      1,     0      },
  { "schutzml",2,     13,    12     },
  { "schutzab",0,     1,     0      },
  { "leitung",0,      100,   0      },   // ml Becken -> Roehrchen
  { "molkh",  0.001f, 0.2f,  0.010f },
  { "moledta",0.001f, 0.5f,  0.050f },
  { "offkh",  -20,    20,    0      },
  { "offca",  -200,   200,   0      },
  { "offmg",  -500,   500,   0      },
  { "erinn",  0,      365,   7      },
  { "rueck",  0,      3,     RUECKZUG_ML },  // ml, Titrierleitung nach dem Test zurueckziehen; 0 = bleibt voll
  { "durch",  0,      1,     1      },   // Lampe ab Start der Messung, Ruehrer ab dem Mischen, beide bis zum Farbumschlag
};
static float v[FELDER];
static uint32_t kalZeit[TESTS] = {};       // letzte Kalibrierung je Test, NVS "dynk"
static char rezept[401] = "";              // Notiz, NVS "rezept"

inline void standard(float *z) { for (int i = 0; i < FELDER; i++) z[i] = D[i].std; }
inline bool gueltig(const float *z) {
  for (int i = 0; i < FELDER; i++) if (!isfinite(z[i]) || z[i] < D[i].min - 1e-6f || z[i] > D[i].max + 1e-4f) return false;
  return true;
}
inline bool an(Feld f) { return v[f] > 0.5f; }
inline float mol(uint8_t test) { return v[test == T_KH ? MOL_KH : MOL_EDTA]; }
inline float offset(uint8_t test) { return v[OFF_KH + test]; }
// 1 = weit weg vom Umschlag, 0 = Umschlag hat begonnen. p = 0..1 Anteil der Farbaenderung bis dahin
inline float fern(float p) { return p >= 1 ? 0 : p <= 0 ? 1 : powf(1 - p, v[EXPO]); }
}
