// ============================================================================
//  KH / Ca / Mg - Titrationsautomat   ESP32 D1 Mini + AS7343 oder AS7341
//
//  Arduino IDE: Board "WEMOS D1 MINI ESP32", ESP32-Core 3.x
//  Partition Scheme: "Minimal SPIFFS (Large APPS with OTA)" - noetig fuer WLAN-Updates
//  Bibliotheken liegen im Ordner src, es muss nichts installiert werden.
//  Pins und Reagenzien: config.h       Aufbau/Kalibrierung: ANLEITUNG.md
// ============================================================================
#include "config.h"
#include "ablauf.h"
#include "web.h"
#include "leds.h"
#include "ph.h"
#include "diagnose.h"

void setup() {
  bool pumpenOk = pumpen::begin();          // zuerst: Motoren sicher aus
  Serial.begin(115200);
  mtx = xSemaphoreCreateMutex();
  auftraege = xQueueCreate(1, sizeof(Auftrag));
  laden();
  leds::laden();
  { Preferences p; if (p.begin("cloud", false)) { p.clear(); p.end(); } }   // Reste des früheren Fernzugriffs löschen
  if (!pumpenOk) fehler("Timer fuer Pumpen nicht verfuegbar");
  if (sensor.begin()) status("Bereit, Sensor %s", sensor.name);
  else fehler("Kein AS7341/AS7343 gefunden (SDA %d, SCL %d)", PIN_SDA, PIN_SCL);
  ph::laden();
  waechter::pruefen();                      // nach sensor.begin(): dessen Fehler geht vor
  xTaskCreatePinnedToCore(arbeitsTask, "messung", 8192, nullptr, 2, nullptr, 1);
  netz::start();
  webStart();
  waechter::start();
}

void loop() {
  waechter::schritt();
  web.handleClient();
  netz::schritt();
  leds::schritt();
  ph::schritt();
  diagnose::schritt();
  vormerkUebernehmen();
  nvsNachholen();
  static uint32_t t = 0;
  if (millis() - t > 10000) {               // Automatik
    t = millis();
    uint32_t n = jetzt();
    if (n && !beschaeftigt) { uint8_t m = faellig(n); if (m) beauftrage(B_PLAN, m); }   // Zeitplaene je Test
  }
  delay(2);
}
