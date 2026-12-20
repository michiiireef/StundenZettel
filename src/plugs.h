#pragma once
// WLAN-Steckdosen (Tasmota, Shelly Plus/Gen2, Shelly Gen1): schalten und beim Füttern
// automatisch pausieren (z.B. Abschäumer aus, x Minuten nach der Fütterung wieder an).
#include <Arduino.h>
#include <ArduinoJson.h>

void plugsBegin();                 // Hintergrund-Task starten, nach Neustart pausierte Steckdosen wieder einschalten
void plugsLoop(bool feeding);      // in loop() aufrufen; feeding = gerade läuft eine Fütterung
void plugsFeedStart();             // Fütterung beginnt: Steckdosen mit "beim Füttern aus" ausschalten
void plugsCmd(int i, int action);  // 0 = aus, 1 = an, 2 = Pause testen (wie beim Füttern), 3 = Pause beenden
void plugsStatus(JsonArray a);     // Zustand für /api/status
void plugsMaint(uint16_t minutes); // Wartung: Steckdosen mit "bei Wartung aus" für x min aus (0 = Wartung beenden)
int32_t plugsMaintLeft();          // Restzeit der Wartung in s, 0 = keine
