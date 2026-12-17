// Bluetooth Low Energy: WLAN-Einrichtung und Status über die App (nur kurz nach dem Start aktiv)
#pragma once
#include <Arduino.h>

typedef void (*BleWriteFn)(const String& json);

// Startet BLE mit Gerätenamen. wifi/cmd werden im BLE-Task aufgerufen (nur kurz puffern!).
void bleBegin(const char* name, BleWriteFn onWifi, BleWriteFn onCmd);
// Schaltet BLE ab und gibt den Speicher frei (danach erst nach Neustart wieder möglich).
void bleEnd();
bool bleActive();
bool bleClientConnected();
// Setzt den Info-Wert (JSON) und benachrichtigt verbundene Apps, wenn er sich geändert hat.
void bleSetInfo(const String& json);
