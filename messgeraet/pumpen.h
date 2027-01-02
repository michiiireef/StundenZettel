#pragma once
#include <Arduino.h>
#include <driver/gpio.h>
#include "config.h"

// Schrittausgabe per Hardware-Timer (80 kHz) mit Rampe. Es laeuft immer nur eine Pumpe.
namespace pumpen {
static const uint32_t TAKT = 80000;
static hw_timer_t *timer = nullptr;
static volatile bool     laeuft = false, high = false;
static volatile uint32_t rest = 0, rampe = 0, phase = 0, inc = 0, incZiel = 0, incRampe = 0, incMin = 0;
static volatile gpio_num_t pin = GPIO_NUM_NC;
// DC-Pumpe am Schrittmotor-Treiber: der Treiber wird per RST auf 45° gesetzt und dann auf 0° (Spule A +100 %)
// bzw. 180° (Spule A -100 %) gestellt. Dort bleibt er stehen: die DC-Pumpe an A1/A2 läuft mit dem per Vref
// begrenzten Strom. "Schritte" sind dann Millisekunden Laufzeit, Kalibrierung also ms pro ml.
static const uint32_t DC_HZ = 1000;
static volatile bool dcModus = false;
static volatile uint16_t dcTick = 0;
static volatile gpio_num_t dcEn = GPIO_NUM_NC;

// Je Pumpe auf der Weboberflaeche einstellbar, gilt ab dem naechsten Lauf
struct Motor { bool umkehr[PUMPEN], sanft[PUMPEN]; };
static Motor motor;
static bool dran[PUMPEN];                  // angeschlossen? sonst gesperrt
static uint16_t hz[PUMPEN];                // Schritte/s je Pumpe (App: ml/min), eigener NVS-Eintrag "hz1"
static bool dc[PUMPEN];                    // DC-Pumpe statt Schrittmotor, NVS "dc1"
static volatile int8_t aktId = -1;          // laufende Pumpe und Schritte des Laufs, fuer den Balken in der App
static volatile uint32_t gesamt = 0;
static bool enHigh = false;                // false: EN LOW = Treiber an (A4988, DRV8825, TMC). true: umgekehrt. NVS "enp"
static const uint32_t HZ_MIN = 300, HZ_MAX = 36000;

// Ports der KHfix4U: welche Pumpe an welchem Anschluss haengt, ist in der App waehlbar (NVS "port1").
// Reihenfolge nicht aendern, der Index ist gespeichert. EN_EXT7 (GPIO 13, Summer) fehlt absichtlich.
// EN_EXT2 (GPIO 12) fehlt ebenfalls absichtlich: In 1.14.0/1.14.1 trieb die Firmware GPIO 12 dauerhaft auf HIGH,
// danach liefen die Ausgaenge der Zusatzplatinen nicht mehr (DIR folgte nicht). 1.13 hat GPIO 12 nie angefasst.
// 1.14.3 schaltete ihn nur bei Bedarf, auch das stoerte die Motoren. Nicht wieder aufnehmen.
struct Port { const char *name; int8_t pin; };
static const Port PORT[] = { {"TANK", 32}, {"WASTE", 4}, {"TITRATION", 25}, {"EN_EXT1", 15},
                             {"EN_EXT3", 26}, {"EN_EXT4", 33}, {"EN_EXT5", 23}, {"EN_EXT6", 14} };
static const int8_t PORTS = sizeof PORT / sizeof PORT[0];
static int8_t ruehrPin = -1;               // haengt der Ruehrer an einem EXT-Ausgang, bleibt der hier unberuehrt
static int8_t port[PUMPEN];                // Index in PORT, -1 = keiner
inline int8_t portVon(int8_t pin) { for (int8_t k = 0; k < PORTS; k++) if (PORT[k].pin == pin) return k; return -1; }
inline void portsStandard() { for (int i = 0; i < PUMPEN; i++) port[i] = portVon(PUMPE[i].en); }
inline bool portsGueltig() {
  for (int i = 0; i < PUMPEN; i++) {
    if (port[i] < -1 || port[i] >= PORTS) return false;
    for (int j = 0; j < i; j++) if (port[i] >= 0 && port[i] == port[j]) return false;
  }
  return true;
}
inline int8_t enPin(uint8_t id) { return port[id] >= 0 ? PORT[port[id]].pin : -1; }
inline void standard() { for (int i = 0; i < PUMPEN; i++) { dc[i] = false; motor.umkehr[i] = PUMPE[i].invertieren; motor.sanft[i] = true; dran[i] = i < ERSTE_PUMPEN; hz[i] = PUMPE[i].schritteProSek; } portsStandard(); }
inline uint32_t hzVon(uint8_t id) { return dc[id] ? DC_HZ : constrain((uint32_t)hz[id], HZ_MIN, HZ_MAX); }

static void IRAM_ATTR isr() {
  if (!laeuft) return;
  if (dcModus) {                           // DC: nur die Zeit zählen, kein Schrittsignal
    if (++dcTick < TAKT / DC_HZ) return;
    dcTick = 0;
    if (rest == 0) { laeuft = false; gpio_set_level(dcEn, enHigh ? 0 : 1); return; }
    rest = rest - 1;
    return;
  }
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

// Im Stillstand alle Treiber ueber das gemeinsame RST abschalten. Das wirkt auch dort, wo EN nicht ankommt
// (EN offen = Treiber dauernd an, Motor wird warm). Waehrend eines ganzen Auftrags bleibt RST HIGH: jeder Reset
// setzt den Mikroschritt-Zaehler zurueck, der Motor kann dabei um bis zu 2 Vollschritte springen.
static portMUX_TYPE wachMux = portMUX_INITIALIZER_UNLOCKED;
static bool wachAuftrag = false, wachRuehrer = false;
inline void treiberWach(bool &wer, bool an) {
  portENTER_CRITICAL(&wachMux);
  bool vorher = wachAuftrag || wachRuehrer;
  wer = an;
  bool soll = wachAuftrag || wachRuehrer;
  if (soll != vorher) gpio_set_level((gpio_num_t)PIN_RST, soll);
  portEXIT_CRITICAL(&wachMux);
  if (soll && !vorher) delay(3);          // Aufwachzeit des DRV8825: 1,7 ms
}

inline void motorenAus() {
  for (auto &p : PORT) if (p.pin != ruehrPin) digitalWrite(p.pin, enHigh ? LOW : HIGH);   // alle Ports, auch unbelegte
}

inline bool begin() {
  for (auto &p : PORT) { pinMode(p.pin, OUTPUT); digitalWrite(p.pin, HIGH); }
  for (auto &p : PUMPE) {
    pinMode(p.step, OUTPUT); digitalWrite(p.step, LOW);
    if (p.dir >= 0) pinMode(p.dir, OUTPUT);
  }
  pinMode(PIN_RST, OUTPUT); digitalWrite(PIN_RST, LOW);    // stromlos, bis ein Auftrag die Treiber braucht
  timer = timerBegin(4000000);
  if (!timer) return false;
  timerAttachInterrupt(timer, &isr);
  timerAlarm(timer, 4000000 / TAKT, true, 0);
  return true;
}

inline void starteSchritte(int8_t en, uint32_t schritte, bool dirHigh, uint32_t hz, bool sanft) {
  digitalWrite(PIN_DIR, dirHigh ? HIGH : LOW);
  digitalWrite(en, enHigh ? HIGH : LOW);
  delay(3);
  uint32_t hzMin = min<uint32_t>(HZ_MIN, hz);
  pin = (gpio_num_t)PIN_STEP;
  incZiel  = (uint32_t)(((uint64_t)hz << 32) / TAKT);
  incMin   = (uint32_t)(((uint64_t)hzMin << 32) / TAKT);
  incRampe = sanft ? incZiel / (hz > 18000 ? TAKT / 2 : TAKT / 4) + 1 : 0;   // 0,25 s bis volle Geschwindigkeit, schnelle Laeufe 0,5 s
  inc = sanft ? incMin : incZiel; phase = 0; rampe = 0; rest = schritte; gesamt = schritte; high = false;
  laeuft = true;
}
inline void starte(uint8_t id, uint32_t schritte, bool rueckwaerts) {
  const PumpeCfg &p = PUMPE[id];
  if (!schritte || !dran[id] || enPin(id) < 0) return;
  motorenAus();
  dcModus = false;
  aktId = id;
  if (dc[id]) {
    // alle Treiber auf 45° zurücksetzen, dann 8 Mikroschritte (-> 0°) bzw. 24 (-> 180°)
    digitalWrite(PIN_RST, LOW); delayMicroseconds(50); digitalWrite(PIN_RST, HIGH); delay(2);
    digitalWrite(enPin(id), enHigh ? HIGH : LOW);
    delay(1);
    if (p.dir >= 0) digitalWrite(p.dir, LOW);
    delayMicroseconds(5);
    int n = (rueckwaerts != motor.umkehr[id]) ? 24 : 8;
    for (int i = 0; i < n; i++) { digitalWrite(p.step, HIGH); delayMicroseconds(4); digitalWrite(p.step, LOW); delayMicroseconds(300); }
    dcEn = (gpio_num_t)enPin(id); dcTick = 0; rest = schritte; gesamt = schritte; high = false;
    dcModus = true;
    laeuft = true;
    return;
  }
  starteSchritte(enPin(id), schritte, rueckwaerts != motor.umkehr[id], hzVon(id), motor.sanft[id]);
}

inline void stopp() {
  laeuft = false;
  delayMicroseconds(60);
  if (pin != GPIO_NUM_NC) gpio_set_level((gpio_num_t)pin, 0);
  high = false;
  motorenAus();
}
}  // namespace pumpen
