#pragma once
// TPAP: Protokoll der Tapo-Steckdosen ab Firmware 1.4 (wenn „Drittanbieter-Kompatibilität“ in der Tapo-App aus ist).
// Anmeldung per SPAKE2+ (RFC 9383, P-256) mit dem Passwort des TP-Link-Kontos, danach AES-128-CCM.
#include <Arduino.h>
#include <vector>

struct TpapSess {
  bool ok = false;
  char host[72];   // Adresse:Port für die verschlüsselten Anfragen
  char stok[72];
  uint8_t key[16], nonce[12];
  uint32_t seq;
  uint32_t at;
};

// HTTP-POST (auch von plugs.cpp für KLAP genutzt). Liefert den HTTP-Status, -1 = nicht erreichbar.
int tpHttpPost(const char* hostPort, const String& path, const uint8_t* body, size_t len, const char* cookie,
               std::vector<uint8_t>& out, String* ck, const char* ctype = "application/octet-stream");

int tpapDiscover(const char* host);                                // 1 = TPAP, 0 = anderes Protokoll, -1 = nicht erreichbar
int tpapLogin(const char* host, const char* pass, TpapSess& s);    // 1 = ok, 0 = nicht erreichbar, -1 = Passwort falsch
bool tpapSend(TpapSess& s, const String& req, String& resp);       // verschlüsselte Anfrage
extern const char* tpLastErr;                                      // letzter Fehler (zur Anzeige)
