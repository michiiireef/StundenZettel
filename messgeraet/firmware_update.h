#pragma once
#include <Update.h>
#include <WebServer.h>
#include "ablauf.h"

// Firmware-Update ueber WLAN wie beim Frostfutter-Automaten:
// POST /update, Feld "firmware". Angenommen wird nur ein Abbild mit passender Geraetekennung.
// Braucht das Partition Scheme "Minimal SPIFFS (Large APPS with OTA)".
// webStart() gibt die Kennung aus; ohne diese Verwendung wuerde der Linker sie entfernen.
static const char KENNUNG[] = "@@DEVTYPE=" GERAET_TYP "@@";

#include <esp_task_wdt.h>
namespace ota {
static const char ANFANG[] = "@@DEVTYPE=";
static bool aktiv = false, fertig = false, passt = false;
static char meldung[120] = "";
static uint8_t treffer = 0, nTyp = 0;
static char typ[17];

static bool ablehnen(const char *t) { strlcpy(meldung, t, sizeof meldung); return false; }

static void suche(const uint8_t *p, size_t n) {      // auch ueber Blockgrenzen hinweg
  const uint8_t lang = sizeof ANFANG - 1;
  for (size_t i = 0; i < n && !passt; i++) {
    char c = (char)p[i];
    if (treffer < lang) {
      if (c == ANFANG[treffer]) { if (++treffer == lang) nTyp = 0; }
      else treffer = c != '@' ? 0 : treffer == 2 ? 2 : 1;           // "@@@DEV..." mitnehmen
    } else if (c >= 'a' && c <= 'z' && nTyp < 16) typ[nTyp++] = c;
    else {
      typ[nTyp] = 0;
      if (c == '@' && !strcmp(typ, GERAET_TYP)) passt = true;
      treffer = c == '@' ? 1 : 0;
    }
  }
}
static void schluss() {                              // Upload gescheitert: Geraet wieder freigeben
  if (Update.isRunning()) Update.abort();
  if (aktiv) beschaeftigt = false;
  aktiv = false;
}
static bool beginne(WebServer &web) {
  fertig = false; passt = false; treffer = nTyp = 0; meldung[0] = 0;
  // fremde Webseiten im Browser duerfen nichts hochladen (die App sendet keinen Origin)
  String o = web.header("Origin");
  if (o.length() && o != "null" && o != "http://" + web.hostHeader()) return ablehnen("Nicht erlaubt");
  if (beschaeftigt) return ablehnen("Geraet arbeitet gerade, bitte spaeter");
  beschaeftigt = aktiv = true;                       // solange startet keine Messung
  if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
    schluss();
    return ablehnen("Kein Platz fuer Updates. Einmal per USB mit Partition Scheme \"Minimal SPIFFS\" hochladen");
  }
  status("Firmware-Update laeuft");
  return true;
}
static void empfang(WebServer &web) {
  HTTPUpload &u = web.upload();
  esp_task_wdt_reset();                              // der ganze Upload laeuft in einem loop()-Durchgang
  if (u.status == UPLOAD_FILE_START) beginne(web);
  else if (!aktiv) return;
  else if (u.status == UPLOAD_FILE_WRITE) {
    suche(u.buf, u.currentSize);
    if (Update.write(u.buf, u.currentSize) != u.currentSize) {
      ablehnen(Update.errorString()); schluss(); status("Update fehlgeschlagen");
    }
  } else if (u.status == UPLOAD_FILE_END) {
    if (!passt) { ablehnen("Das ist keine Firmware fuer dieses Geraet"); schluss(); status("Update abgelehnt"); }
    else if (!Update.end(true)) { ablehnen(Update.errorString()); schluss(); status("Update fehlgeschlagen"); }
    else fertig = true;
  } else { ablehnen("Upload abgebrochen"); schluss(); status("Update abgebrochen"); }
}
static void antwort(WebServer &web) {
  if (!fertig) { web.send(400, "text/plain", meldung[0] ? meldung : "Keine Datei empfangen"); return; }
  status("Update fertig, Neustart");
  web.send(200, "text/plain", "Update fertig, Neustart");
  delay(800);
  ESP.restart();
}
}  // namespace ota
