#pragma once
// Waechter: haengt loop() laenger als 60 s, startet das Geraet neu (alle Pumpen sind danach aus), statt unerreichbar
// zu bleiben. Der Grund des letzten ungewollten Neustarts bleibt im NVS, auch wenn danach der Stecker gezogen wird.
#include <esp_task_wdt.h>
#include "ablauf.h"

namespace waechter {
static const uint32_t MARKE = 0x57A7C4E1;
RTC_NOINIT_ATTR static uint32_t rtcMarke, rtcSchritt, rtcLief;   // ueberlebt einen Absturz, nicht das Ausstecken
static char ausfall[72] = "";

// einmal in setup()
inline void pruefen() {
  esp_reset_reason_t r = esp_reset_reason();
  const char *w = r == ESP_RST_PANIC ? "Programmabsturz"
                : r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT ? "Programm hing"
                : r == ESP_RST_BROWNOUT ? "Spannung zu niedrig" : nullptr;
  if (w) {
    bool lief = rtcMarke == MARKE && rtcSchritt >= 1 && rtcSchritt <= 9;
    if (lief) snprintf(ausfall, sizeof ausfall, "%s, Messung Schritt %u, nach %lu min", w, (unsigned)rtcSchritt, (unsigned long)(rtcLief / 60));
    else if (rtcMarke == MARKE) snprintf(ausfall, sizeof ausfall, "%s, nach %lu min", w, (unsigned long)(rtcLief / 60));
    else strlcpy(ausfall, w, sizeof ausfall);
    nvs.putString("ausfall", ausfall);
    if (lief && sensor.ok()) fehler("Messung abgebrochen, Geraet neu gestartet: %s (Schritt %u)", w, (unsigned)rtcSchritt);
  } else strlcpy(ausfall, nvs.getString("ausfall", "").c_str(), sizeof ausfall);
  rtcMarke = MARKE; rtcSchritt = 0; rtcLief = 0;
}
inline void start() {
  esp_task_wdt_config_t c = { 60000, 1 << 0, true };
  esp_task_wdt_reconfigure(&c);
  esp_task_wdt_add(nullptr);                // loop()-Task
}
inline void schritt() {
  esp_task_wdt_reset();
  rtcSchritt = ablaufSchritt; rtcLief = millis() / 1000;
}
}  // namespace waechter
