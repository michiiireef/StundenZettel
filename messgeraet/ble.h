#pragma once
// Bluetooth LE wie beim Frostfutter-Automaten: gleicher Dienst, gleiches Protokoll.
// Die App findet das Geraet ueber die Dienst-Kennung und richtet damit das WLAN ein.
#include <Arduino.h>
#include "src/nimble/NimBLEDevice.h"
#include <esp_bt.h>
#include <atomic>

namespace ble {
static const char *SVC  = "6e7f0001-f2a1-4c3b-9d1e-46726f737431";
static const char *INFO = "6e7f0002-f2a1-4c3b-9d1e-46726f737431";   // lesen/benachrichtigen
static const char *WLAN = "6e7f0003-f2a1-4c3b-9d1e-46726f737431";   // schreiben {"ssid","pass","key"}

static NimBLECharacteristic *infoC = nullptr;
static bool aktiv = false;
static std::atomic<int> apps{0};
static void (*aufWlan)(const String &) = nullptr;
static String zuletzt;

class SrvCB : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *, NimBLEConnInfo &) override { apps++; }
  void onDisconnect(NimBLEServer *, NimBLEConnInfo &, int) override { if (apps > 0) apps--; }
};
class WlanCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &) override {
    std::string v = c->getValue();
    if (aufWlan && v.size() && v.size() < 512) aufWlan(String(v.c_str()));
  }
};

static void start(const char *name, void (*cb)(const String &)) {
  if (aktiv) return;
  aufWlan = cb;
  NimBLEDevice::init(name);
  NimBLEDevice::setMTU(247);
  NimBLEServer *srv = NimBLEDevice::createServer();
  srv->setCallbacks(new SrvCB());
  NimBLEService *s = srv->createService(SVC);
  infoC = s->createCharacteristic(INFO, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  s->createCharacteristic(WLAN, NIMBLE_PROPERTY::WRITE)->setCallbacks(new WlanCB());
  NimBLEAdvertising *a = NimBLEDevice::getAdvertising();
  a->addServiceUUID(SVC);
  a->setName(name);
  a->enableScanResponse(true);
  a->start();
  aktiv = true;
  Serial.printf("[ble] an als '%s'\n", name);
}
static void ende() {                 // danach erst nach einem Neustart wieder moeglich
  if (!aktiv) return;
  aktiv = false; infoC = nullptr; apps = 0;
  NimBLEDevice::deinit(true);
  esp_bt_controller_mem_release(ESP_BT_MODE_BTDM);
  Serial.println("[ble] aus");
}
static void info(const String &json) {
  if (!aktiv || !infoC || json == zuletzt) return;
  zuletzt = json;
  infoC->setValue((const uint8_t *)json.c_str(), json.length());
  if (apps > 0) infoC->notify();
}
}  // namespace ble
