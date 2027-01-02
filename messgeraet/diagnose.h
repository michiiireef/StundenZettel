#pragma once
// Selbstpruefung der EN-Ausgaenge im Stillstand: Jeder Pin wird am ESP32 zurueckgelesen. Liegt einer auf 0 V,
// obwohl er HIGH sein soll, werden die Leitungen, die die Firmware sonst auf 0 V haelt, einzeln losgelassen.
// Steigt der EN-Pin dabei an, haben die beiden Kontakt.
#include "ablauf.h"
#include "leds.h"

namespace diagnose {
static int8_t gemeldet = -1;               // Index in PORT, dessen Fehler schon gemeldet ist
static bool erste = true;

inline bool hoch(int8_t p) { delayMicroseconds(300); return digitalRead(p) == HIGH; }

// Ausgang kurz auf HIGH legen und danach wieder auf LOW
inline bool mitHigh(int8_t quelle, int8_t p) {
  digitalWrite(quelle, HIGH);
  bool h = hoch(p);
  digitalWrite(quelle, LOW);
  return h;
}

static void suche(const pumpen::Port &q) {
  const char *wer = nullptr; int gpio = -1;
  ledcDetach(ruehr.pin); pinMode(ruehr.pin, INPUT);
  if (hoch(q.pin)) { wer = "Ruehrer"; gpio = ruehr.pin; }
  ruehrAnschliessen();
  if (!wer && leds::aktPin >= 0) {
    int8_t l = leds::aktPin;
    rmtDeinit(l); pinMode(l, INPUT);
    if (hoch(q.pin)) { wer = "LEDs"; gpio = l; }
    leds::aktPin = -1; leds::neu = true;   // leds::einrichten() richtet den Pin neu ein
  }
  if (!wer && mitHigh(PIN_STEP, q.pin)) { wer = "STEP"; gpio = PIN_STEP; }
  if (!wer && digitalRead(PIN_DIR) == LOW && mitHigh(PIN_DIR, q.pin)) { wer = "DIR"; gpio = PIN_DIR; }
  if (!wer && mitHigh(PIN_RST, q.pin)) { wer = "RST"; gpio = PIN_RST; }
  if (wer) {
    fehler("%s (GPIO %d) liegt auf 0 V: Kontakt mit GPIO %d (%s)", q.name, q.pin, gpio, wer);
    return;
  }
  pinMode(q.pin, INPUT_PULLUP); delay(2);
  bool frei = hoch(q.pin);
  pinMode(q.pin, OUTPUT); digitalWrite(q.pin, HIGH);
  if (!frei) fehler("%s (GPIO %d) wird von aussen auf 0 V gezogen (Kabel, Loetbruecke, Treiber)", q.name, q.pin);
  else if (hoch(q.pin)) fehler("%s (GPIO %d) war in der Firmware verstellt und ist neu gesetzt", q.name, q.pin);
  else fehler("%s (GPIO %d): Ausgang des ESP32 schafft kein HIGH (Pin defekt?)", q.name, q.pin);
}

// aus loop(): alle 3 s, nur wenn nichts laeuft
inline void schritt() {
  static uint32_t t = 0;
  if (millis() - t < 3000) return;
  t = millis();
  if (beschaeftigt || ruehrHand || pumpen::enHigh || pumpen::laeuft) return;
  for (int8_t k = 0; k < pumpen::PORTS; k++) {
    const pumpen::Port &q = pumpen::PORT[k];
    if (q.pin == ruehr.pin || hoch(q.pin)) { if (gemeldet == k) gemeldet = -1; continue; }
    if (gemeldet == k) return;             // schon gemeldet
    gemeldet = k; erste = false;
    suche(q);
    return;
  }
  if (erste) { erste = false; status("EN-Pruefung: alle Ausgaenge am ESP32 sind aus (3,3 V)"); }
}
}  // namespace diagnose
