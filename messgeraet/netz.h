#pragma once
#include <WiFi.h>
#include <ESPmDNS.h>
#include "src/lib/ArduinoJson.h"
#include "ablauf.h"
#include "ble.h"

// WLAN ohne Wartezeiten in loop(). Neue Zugangsdaten (App per BLE oder Webseite) werden
// erst getestet und nur bei Erfolg gespeichert.
namespace netz {
static String ssid, pass, neuSsid, neuPass, bleAnfrage;
static char geraet[24];
static const char *zustand = "";     // "", connecting, ok, fail, key  (Texte erwartet die App)
static uint32_t testT0 = 0, startT = 0, wlanSeit = 0, apFrei = 0;
static bool apAn = false;
static uint32_t abrisse = 0, wegSeit = 0;   // WLAN-Abrisse seit dem Einschalten (fuer die App)

static bool verbunden() { return WiFi.status() == WL_CONNECTED; }

static void apStart() {
  if (apAn) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(geraet, SETUP_PASSWORT);
  apAn = true; apFrei = 0;
  Serial.printf("Setup-WLAN \"%s\" -> http://192.168.4.1\n", geraet);
}
static void teste(const String &s, const String &p) {
  neuSsid = s; neuPass = p;
  WiFi.disconnect(false);
  // alte Verbindung muss weg sein, sonst gaelte ein falsches Passwort als "ok"
  for (int i = 0; i < 100 && verbunden(); i++) delay(10);
  WiFi.begin(s.c_str(), p.c_str());
  testT0 = millis() | 1;
  zustand = "connecting";
}
static void ausBle(const String &json) { Sperre s; bleAnfrage = json; }   // BLE-Task: nur ablegen

static void start() {
  uint64_t mac = ESP.getEfuseMac();
  snprintf(geraet, sizeof geraet, "%s-%02X%02X", GERAET_NAME, (unsigned)(mac >> 32) & 0xFF, (unsigned)(mac >> 40) & 0xFF);
  ssid = nvs.getString("ssid", ""); pass = nvs.getString("pass", "");
  startT = millis();
  WiFi.setHostname(HOSTNAME);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (ssid.length()) WiFi.begin(ssid.c_str(), pass.c_str());
  else apStart();
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org");
  MDNS.begin(HOSTNAME);
  MDNS.setInstanceName(geraet);
  MDNS.addService("http", "tcp", 80);          // darueber findet die App das Geraet im WLAN
  ble::start(geraet, ausBle);
}

static void bleSchritt(uint32_t t, bool sta) {
  if (!ble::aktiv) return;
  String a;
  { Sperre s; a = bleAnfrage; bleAnfrage = ""; }
  if (a.length() && !testT0) {
    JsonDocument d;
    if (!deserializeJson(d, a)) {
      const char *s = d["ssid"] | "", *key = d["key"] | "";
      if (strcmp(key, SETUP_PASSWORT)) zustand = "key";
      else if (!*s) zustand = "fail";
      else { teste(s, d["pass"] | ""); sta = false; }
    }
  }
  // mit WLAN 10 s, ohne WLAN 60 s; solange die App verbunden ist laenger, max. 5 min
  int32_t rest = wlanSeit ? (int32_t)(wlanSeit + BLE_MIT_WLAN_S * 1000UL - t)
                          : (int32_t)(startT + BLE_OHNE_WLAN_S * 1000UL - t);
  if ((ble::apps > 0 || testT0) && t - startT < 300000 && rest < 3000) rest = 3000;
  if (rest <= 0) { ble::ende(); WiFi.setSleep(false); return; }

  JsonDocument i;
  i["name"] = geraet;
  i["sta"]  = sta;
  i["ip"]   = sta ? WiFi.localIP().toString() : String("");
  i["ssid"] = sta ? WiFi.SSID() : ssid;
  i["ap"]   = apAn;
  i["fw"]   = FW_VERSION;
  i["type"] = GERAET_TYP;
  i["left"] = rest / 1000;
  i["wifi"] = zustand;
  String js; serializeJson(i, js);
  ble::info(js);
}

static void schritt() {              // aus loop()
  static uint32_t letzt = 0;
  uint32_t t = millis();
  if (t - letzt < 100) return;
  letzt = t;
  bool sta = verbunden();
  if (testT0) {
    if (sta && WiFi.SSID() == neuSsid) {
      ssid = neuSsid; pass = neuPass;
      nvs.putString("ssid", ssid); nvs.putString("pass", pass);
      zustand = "ok"; testT0 = 0;
      Serial.printf("WLAN gespeichert, http://%s\n", WiFi.localIP().toString().c_str());
    } else if (t - testT0 > 20000) {
      zustand = "fail"; testT0 = 0;
      if (ssid.length()) WiFi.begin(ssid.c_str(), pass.c_str());
      else apStart();
    }
  }
  // Reisst das WLAN ab und das automatische Verbinden hilft nicht: alle 45 s ganz neu anmelden
  if (sta || testT0 || !ssid.length() || WiFi.softAPgetStationNum() > 0) wegSeit = 0;
  else if (!wegSeit) { wegSeit = t | 1; if (wlanSeit) abrisse++; }
  else if (t - wegSeit > 45000) { wegSeit = t | 1; WiFi.disconnect(false); WiFi.begin(ssid.c_str(), pass.c_str()); }
  if (sta && !testT0) { if (!wlanSeit) wlanSeit = t | 1; } else wlanSeit = 0;

  if (!apAn && !sta && !testT0 && t - startT > 20000 && t - startT < 300000) apStart();
  if (apAn && wlanSeit && WiFi.softAPgetStationNum() == 0) {   // Setup-WLAN nicht offen stehen lassen
    if (!apFrei) apFrei = t | 1;
    if (t - apFrei > 60000) { WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); apAn = false; }
  } else apFrei = 0;
  bleSchritt(t, sta);
}
}  // namespace netz
