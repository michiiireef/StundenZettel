// Bluetooth Low Energy (NimBLE): kleiner GATT-Dienst für die Frostfutter-App
//   INFO  (lesen/benachrichtigen): {"name","sta","ip","ssid","ap","fw","left","wifi"}
//   WIFI  (schreiben): {"ssid","pass","key"}  -> neues WLAN testen und speichern
//   CMD   (schreiben): wie /api/cmd, zusätzlich "key"
#include "ble.h"
#include <NimBLEDevice.h>
#include <esp_bt.h>
#include <atomic>

#define SVC_UUID  "6e7f0001-f2a1-4c3b-9d1e-46726f737431"
#define INFO_UUID "6e7f0002-f2a1-4c3b-9d1e-46726f737431"
#define WIFI_UUID "6e7f0003-f2a1-4c3b-9d1e-46726f737431"
#define CMD_UUID  "6e7f0004-f2a1-4c3b-9d1e-46726f737431"

static NimBLECharacteristic* infoC = nullptr;
static bool active = false;
static std::atomic<int> clients{0};
static BleWriteFn fnWifi = nullptr, fnCmd = nullptr;
static String lastInfo;

class SrvCB : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*, NimBLEConnInfo&) override { clients++; }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    if (clients > 0) clients--;
  }
};

class WriteCB : public NimBLECharacteristicCallbacks {
 public:
  explicit WriteCB(BleWriteFn* f) : fn(f) {}
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo&) override {
    std::string v = c->getValue();
    if (*fn && v.size() && v.size() < 512) (*fn)(String(v.c_str()));
  }
 private:
  BleWriteFn* fn;
};

void bleBegin(const char* name, BleWriteFn onWifi, BleWriteFn onCmd) {
  if (active) return;
  fnWifi = onWifi;
  fnCmd = onCmd;
  NimBLEDevice::init(name);
  NimBLEDevice::setMTU(247);
  NimBLEServer* srv = NimBLEDevice::createServer();
  srv->setCallbacks(new SrvCB());
  NimBLEService* svc = srv->createService(SVC_UUID);
  infoC = svc->createCharacteristic(INFO_UUID, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  svc->createCharacteristic(WIFI_UUID, NIMBLE_PROPERTY::WRITE)->setCallbacks(new WriteCB(&fnWifi));
  svc->createCharacteristic(CMD_UUID, NIMBLE_PROPERTY::WRITE)->setCallbacks(new WriteCB(&fnCmd));
  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  adv->addServiceUUID(SVC_UUID);
  adv->setName(name);
  adv->enableScanResponse(true);
  adv->start();
  active = true;
  Serial.printf("[ble] Bluetooth an als '%s'\n", name);
}

void bleEnd() {
  if (!active) return;
  active = false;
  infoC = nullptr;
  clients = 0;
  NimBLEDevice::deinit(true);
  // Speicher des Bluetooth-Controllers zurückgeben (ca. 30-60 kB mehr freier RAM für WLAN/Webserver)
  esp_bt_controller_mem_release(ESP_BT_MODE_BTDM);
  Serial.println("[ble] Bluetooth aus");
}

bool bleActive() { return active; }
bool bleClientConnected() { return active && clients > 0; }

void bleSetInfo(const String& json) {
  if (!active || !infoC || json == lastInfo) return;
  lastInfo = json;
  infoC->setValue((const uint8_t*)json.c_str(), json.length());
  if (clients > 0) infoC->notify();
}
