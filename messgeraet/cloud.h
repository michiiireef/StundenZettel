#pragma once
// Fernzugriff über einen MQTT-Server (z.B. HiveMQ Cloud), ohne VPN und ohne Portfreigabe.
// Das Gerät verbindet sich selbst verschlüsselt (TLS) mit dem Server. Die App schickt ihre
// Anfragen an  rf/<id>/req , das Gerät reicht sie an den eigenen Webserver weiter (nur /api/...)
// und antwortet an  rf/<id>/res/<app> .  rf/<id>/on  zeigt, ob das Gerät verbunden ist.
// Gemeinsam für Futterautomat, Plankton und Messgerät. Nutzt den MQTT-Client des ESP32-Kerns.
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include "mqtt_client.h"
#include "esp_system.h"

namespace cloud {

// Stammzertifikate: Let's Encrypt (die meisten Server) und DigiCert (EMQX Cloud: Global Root CA)
static const char CA[] = R"PEM(
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----
-----BEGIN CERTIFICATE-----
MIICGzCCAaGgAwIBAgIQQdKd0XLq7qeAwSxs6S+HUjAKBggqhkjOPQQDAzBPMQsw
CQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJuZXQgU2VjdXJpdHkgUmVzZWFyY2gg
R3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBYMjAeFw0yMDA5MDQwMDAwMDBaFw00
MDA5MTcxNjAwMDBaME8xCzAJBgNVBAYTAlVTMSkwJwYDVQQKEyBJbnRlcm5ldCBT
ZWN1cml0eSBSZXNlYXJjaCBHcm91cDEVMBMGA1UEAxMMSVNSRyBSb290IFgyMHYw
EAYHKoZIzj0CAQYFK4EEACIDYgAEzZvVn4CDCuwJSvMWSj5cz3es3mcFDR0HttwW
+1qLFNvicWDEukWVEYmO6gbf9yoWHKS5xcUy4APgHoIYOIvXRdgKam7mAHf7AlF9
ItgKbppbd9/w+kHsOdx1ymgHDB/qo0IwQDAOBgNVHQ8BAf8EBAMCAQYwDwYDVR0T
AQH/BAUwAwEB/zAdBgNVHQ4EFgQUfEKWrt5LSDv6kviejM9ti6lyN5UwCgYIKoZI
zj0EAwMDaAAwZQIwe3lORlCEwkSHRhtFcP9Ymd70/aTSVaYgLXTWNLxBo1BfASdW
tL4ndQavEi51mI38AjEAi/V3bNTIZargCyzuFJ0nN6T5U6VR5CmD1/iQMVtCnwr1
/q4AaOeMSQ+2b1tbFfLn
-----END CERTIFICATE-----
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
-----BEGIN CERTIFICATE-----
MIIDrzCCApegAwIBAgIQCDvgVpBCRrGhdWrJWZHHSjANBgkqhkiG9w0BAQUFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBD
QTAeFw0wNjExMTAwMDAwMDBaFw0zMTExMTAwMDAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IENBMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEA4jvhEXLeqKTTo1eqUKKPC3eQyaKl7hLOllsB
CSDMAZOnTjC3U/dDxGkAV53ijSLdhwZAAIEJzs4bg7/fzTtxRuLWZscFs3YnFo97
nh6Vfe63SKMI2tavegw5BmV/Sl0fvBf4q77uKNd0f3p4mVmFaG5cIzJLv07A6Fpt
43C/dxC//AH2hdmoRBBYMql1GNXRor5H4idq9Joz+EkIYIvUX7Q6hL+hqkpMfT7P
T19sdl6gSzeRntwi5m3OFBqOasv+zbMUZBfHWymeMr/y7vrTC0LUq7dBMtoM1O/4
gdW7jVg/tRvoSSiicNoxBN33shbyTApOB6jtSj1etX+jkMOvJwIDAQABo2MwYTAO
BgNVHQ8BAf8EBAMCAYYwDwYDVR0TAQH/BAUwAwEB/zAdBgNVHQ4EFgQUA95QNVbR
TLtm8KPiGxvDl7I90VUwHwYDVR0jBBgwFoAUA95QNVbRTLtm8KPiGxvDl7I90VUw
DQYJKoZIhvcNAQEFBQADggEBAMucN6pIExIK+t1EnE9SsPTfrgT1eXkIoyQY/Esr
hMAtudXH/vTBH1jLuG2cenTnmCmrEbXjcKChzUyImZOMkXDiqw8cvpOp/2PV5Adg
06O/nVsJ8dWO41P0jmP6P6fbtGbfYmbW0W5BjfIttep3Sp+dWOIrWcBAI+0tKIJF
PnlUkiaY4IBIqDfv8NZ5YBberOgOzW6sRBc4L0na4UU+Krk2U886UAb3LujEV0ls
YSEY1QSteDwsOoBrp+uvFRTp2InBuThs4pFsiv9kuXclVzDAGySj4dzp30d8tbQk
CAUw7C29C79Fv1C5qfPrmAESrciIxpg0X40KPMbp1ZWVbd4=
-----END CERTIFICATE-----
)PEM";

struct Cfg { char host[80]; uint16_t port; char user[48]; char pass[80]; bool an; };
static Cfg c;
static char id[20] = "";
static char tReq[40], tOn[40], tSt[40];
static esp_mqtt_client_handle_t cli = nullptr;
static volatile bool verbunden = false, neu = false, weg = false;
static char fehler[64] = "";
static uint16_t lokalPort = 80;
static uint32_t anfragen = 0;
static QueueHandle_t q = nullptr;
// Absturzschutz: stürzt das Gerät zweimal ab, während die Cloud läuft, bleibt sie bis zum nächsten
// normalen Start (Strom, Neustart, Update) oder neuen Zugangsdaten aus – das Gerät bleibt erreichbar.
RTC_NOINIT_ATTR static uint32_t rtcMagic, rtcAbsturz, rtcLaeuft;
static bool pausiert = false;
static void *reserve = nullptr;   // freier Block für TLS, früh gesichert, bevor sich der Speicher zerstückelt
static const size_t RESERVE = 40000;
static bool (*blockiert)() = nullptr;   // z.B. Bluetooth noch an: dann warten (braucht viel Speicher)
inline void warteAuf(bool (*f)()) { blockiert = f; }
static uint32_t tNaechst = 0, tStart = 0;
static uint8_t fehlversuche = 0;   // in Folge; macht die Pausen länger, damit ein Gerät ohne Verbindung nicht dauernd Speicher bindet

struct Anf { char rid[24]; char an[32]; char m[8]; char p[120]; char ct[48]; char *b; size_t bl; };

inline void laden() {
  Preferences p; p.begin("cloud", true);
  memset(&c, 0, sizeof c);
  if (p.getBytesLength("c") == sizeof c) p.getBytes("c", &c, sizeof c);
  p.end();
  if (!c.port) c.port = 8883;
}
inline void speichern() { Preferences p; p.begin("cloud", false); p.putBytes("c", &c, sizeof c); p.end(); neu = true; }

// o = fertige Nachricht (Kopf + Inhalt), wird ohne weitere Kopie gesendet
static void sende(const Anf &a, const String &o) {
  if (!cli || !verbunden) return;
  char t[80];
  if (!a.an[0]) snprintf(t, sizeof t, "%s", tSt);                  // eigener Status (gespeichert)
  else snprintf(t, sizeof t, "rf/%s/res/%s", id, a.an);
  // immer QoS 0: geht in Stücken direkt raus; QoS 1 hielte eine Kopie der ganzen Nachricht im Speicher
  esp_mqtt_client_publish(cli, t, o.c_str(), o.length(), 0, a.an[0] ? 0 : 1);
}
static void antworten(const Anf &a, int code, const String &body) {
  if (!cli || !verbunden) return;
  String o; o.reserve(body.length() + 40);
  o += a.rid; o += '\n'; o += code; o += '\n'; o += body;
  sende(a, o);
}
// Mindestens so viel Speicher am Stück muss frei bleiben, sonst lehnt die Cloud Anfragen ab
// (der eigene Webserver und die App im Heimnetz gehen vor)
static const uint32_t MIN_BLOCK = 14000;

// Anfragen an den eigenen Webserver weiterreichen (eigene Aufgabe, damit MQTT nicht blockiert)
static void arbeiter(void *) {
  Anf a;
  for (;;) {
    if (xQueueReceive(q, &a, portMAX_DELAY) != pdTRUE) continue;
    if (ESP.getMaxAllocHeap() < MIN_BLOCK) { free(a.b); antworten(a, 503, ""); continue; }
    // schlichtes HTTP/1.0 an den eigenen Webserver (HTTPClient bräuchte zu viel IRAM)
    // Die Antwort kommt direkt hinter den Kopf der MQTT-Nachricht: keine zweite Kopie.
    String body; int code = -1, laenge = -1; size_t kopf = 0; bool ganz = true;
    WiFiClient wc;
    wc.setTimeout(10);
    if (wc.connect(IPAddress(127, 0, 0, 1), lokalPort, 3000)) {
      bool post = strcmp(a.m, "POST") == 0;
      String k; k.reserve(200);
      k += post ? "POST " : "GET "; k += a.p; k += " HTTP/1.0\r\nHost: 127.0.0.1\r\nConnection: close\r\n";
      if (post) { if (a.ct[0]) { k += "Content-Type: "; k += a.ct; k += "\r\n"; } k += "Content-Length: "; k += a.bl; k += "\r\n"; }
      k += "\r\n";
      wc.print(k);
      if (post && a.bl) wc.write((const uint8_t *)a.b, a.bl);
      String z = wc.readStringUntil('\n');                 // "HTTP/1.1 200 OK"
      int sp = z.indexOf(' ');
      if (sp > 0) code = z.substring(sp + 1).toInt();
      while (wc.connected() || wc.available()) {             // Kopfzeilen überspringen
        z = wc.readStringUntil('\n');
        if (z.length() <= 1) break;
        if (z.length() > 15 && strncasecmp(z.c_str(), "Content-Length:", 15) == 0) laenge = z.substring(15).toInt();
      }
      body += a.rid; body += '\n'; body += code; body += '\n';
      kopf = body.length();
      // Platz gleich passend holen (bei unbekannter Länge 12 kB), damit beim Anhängen nichts umkopiert wird
      if (!body.reserve(kopf + (laenge >= 0 && laenge < 31000 ? laenge : 12288) + 1)) body.reserve(kopf + 2048);
      uint32_t t0 = millis();
      while ((wc.connected() || wc.available()) && millis() - t0 < 10000 && body.length() < 31000 && ESP.getMaxAllocHeap() > 6000) {
        int n = wc.available();
        if (n <= 0) { delay(2); continue; }
        char buf[512]; n = wc.read((uint8_t *)buf, min(n, (int)sizeof buf));
        if (n > 0) body.concat(buf, n);
      }
      // abgebrochen (Zeit, Speicher) oder unvollständig: lieber Fehler als halbes JSON
      ganz = laenge >= 0 ? body.length() - kopf >= (size_t)laenge : !(wc.connected() || wc.available());
      wc.stop();
    }
    free(a.b);
    if (code <= 0 || !ganz || body.length() > 30000) { body = ""; antworten(a, code > 0 ? 413 : 502, body); }
    else sende(a, body);
    anfragen++;
  }
}

// Format der Anfrage, zeilenweise: id, Antwort-Kennung, Methode, Pfad, Content-Type, danach der Inhalt
static void anfrage(const char *d, int n) {
  Anf a = {}; const char *e = d + n, *s = d;
  char *f[5] = { a.rid, a.an, a.m, a.p, a.ct }; size_t g[5] = { sizeof a.rid, sizeof a.an, sizeof a.m, sizeof a.p, sizeof a.ct };
  for (int i = 0; i < 5; i++) {
    const char *z = (const char *)memchr(s, '\n', e - s);
    if (!z) return;
    size_t l = min((size_t)(z - s), g[i] - 1); memcpy(f[i], s, l); f[i][l] = 0; s = z + 1;
  }
  for (char *x = a.an; *x; x++) if (!isalnum((unsigned char)*x) && *x != '-' && *x != '_') return;   // kein Platzhalter im Thema
  if (!a.an[0]) return;
  // nur die Programmschnittstelle; Zugangsdaten und Firmware-Update nicht von außen
  if (ESP.getMaxAllocHeap() < MIN_BLOCK) { antworten(a, 503, ""); return; }
  bool ok = strncmp(a.p, "/api/", 5) == 0 && strncmp(a.p, "/api/cloud", 10) != 0 && !strstr(a.p, "..");
  if (!ok) { antworten(a, 403, ""); return; }
  a.bl = e - s;
  a.b = a.bl ? (char *)malloc(a.bl) : nullptr;
  if (a.bl && !a.b) { antworten(a, 503, ""); return; }
  if (a.bl) memcpy(a.b, s, a.bl);
  if (xQueueSend(q, &a, 0) != pdTRUE) { free(a.b); antworten(a, 503, ""); }
}

static void ereignis(void *, esp_event_base_t, int32_t eid, void *daten) {
  auto e = (esp_mqtt_event_handle_t)daten;
  switch ((esp_mqtt_event_id_t)eid) {
    case MQTT_EVENT_CONNECTED:
      verbunden = true; fehler[0] = 0; fehlversuche = 0;
      esp_mqtt_client_subscribe(cli, tReq, 0);
      esp_mqtt_client_publish(cli, tOn, "1", 1, 1, 1);
      break;
    case MQTT_EVENT_DISCONNECTED: verbunden = false; weg = true; break;   // neu aufbauen in schritt()
    case MQTT_EVENT_ERROR:
      if (e->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED)
        snprintf(fehler, sizeof fehler, e->error_handle->connect_return_code == MQTT_CONNECTION_REFUSE_BAD_USERNAME ||
                                        e->error_handle->connect_return_code == MQTT_CONNECTION_REFUSE_NOT_AUTHORIZED
                                          ? "Benutzer oder Passwort falsch" : "Server lehnt ab (%d)", e->error_handle->connect_return_code);
      else if (e->error_handle->esp_tls_last_esp_err)
        snprintf(fehler, sizeof fehler, "Verbindung/TLS fehlgeschlagen (0x%x/-0x%x, %u kB)", (unsigned)e->error_handle->esp_tls_last_esp_err,
                 (unsigned)-e->error_handle->esp_tls_stack_err, (unsigned)(ESP.getMaxAllocHeap() / 1024));
      else snprintf(fehler, sizeof fehler, "Server nicht erreichbar");
      break;
    case MQTT_EVENT_DATA:
      // nur vollständige Nachrichten (Anfragen sind klein)
      if (e->current_data_offset == 0 && e->data_len == e->total_data_len) anfrage(e->data, e->data_len);
      break;
    default: break;
  }
}

inline void stopp() {
  if (!cli) return;
  if (verbunden) esp_mqtt_client_publish(cli, tOn, "0", 1, 1, 1);
  esp_mqtt_client_stop(cli); esp_mqtt_client_destroy(cli);
  cli = nullptr; verbunden = false; rtcLaeuft = 0;
}

inline void starten() {
  esp_mqtt_client_config_t m = {};
  bool tls = c.port != 1883;
  m.broker.address.hostname = c.host;
  m.broker.address.port = c.port;
  m.broker.address.transport = tls ? MQTT_TRANSPORT_OVER_SSL : MQTT_TRANSPORT_OVER_TCP;
  if (tls) m.broker.verification.certificate = CA;
  m.credentials.client_id = id;
  m.credentials.username = c.user[0] ? c.user : nullptr;
  m.credentials.authentication.password = c.pass[0] ? c.pass : nullptr;
  m.session.last_will.topic = tOn; m.session.last_will.msg = "0"; m.session.last_will.msg_len = 1;
  m.session.last_will.qos = 1; m.session.last_will.retain = 1;
  m.session.keepalive = 60;
  m.network.disable_auto_reconnect = true;   // selbst neu verbinden: vorher Speicher sichern
  m.network.timeout_ms = 15000;
  m.buffer.size = 4096; m.buffer.out_size = 2048;   // größere Nachrichten sendet der Client in Stücken
  m.task.stack_size = 6144;
  cli = esp_mqtt_client_init(&m);
  if (cli) { rtcLaeuft = 1; tStart = millis(); weg = false; }
  if (!cli) { snprintf(fehler, sizeof fehler, "zu wenig Speicher"); return; }
  esp_mqtt_client_register_event(cli, MQTT_EVENT_ANY, ereignis, nullptr);
  esp_mqtt_client_start(cli);
}

// typ: kurzer Gerätename für die Kennung ("ff", "pl", "mg"), port: eigener Webserver
inline void begin(const char *typ, uint16_t port = 80) {
  lokalPort = port;
  uint8_t mac[6]; WiFi.macAddress(mac);
  snprintf(id, sizeof id, "%s-%02x%02x%02x%02x", typ, mac[2], mac[3], mac[4], mac[5]);
  snprintf(tReq, sizeof tReq, "rf/%s/req", id);
  snprintf(tOn, sizeof tOn, "rf/%s/on", id);
  snprintf(tSt, sizeof tSt, "rf/%s/st", id);
  laden();
  esp_reset_reason_t rr = esp_reset_reason();
  bool absturz = rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT;
  if (rtcMagic != 0xC10DC10D || !absturz) { rtcMagic = 0xC10DC10D; rtcAbsturz = 0; }
  else if (rtcLaeuft) rtcAbsturz++;
  rtcLaeuft = 0;
  if (rtcAbsturz >= 2) { pausiert = true; snprintf(fehler, sizeof fehler, "nach Absturz pausiert (Gerät neu starten)"); }
  q = xQueueCreate(4, sizeof(Anf));
  xTaskCreate(arbeiter, "cloud", 6144, nullptr, 1, nullptr);
}

// aus loop(): startet nach dem WLAN, übernimmt neue Einstellungen, legt alle 2 min den Status ab
inline void schritt() {
  static uint32_t tSt0 = 0;
  if (neu) { neu = false; stopp(); fehler[0] = 0; pausiert = false; rtcAbsturz = 0; fehlversuche = 0; tNaechst = millis() + 3000; }
  // erst 20 s nach dem Start (Bluetooth ist dann aus, Webserver läuft)
  if (weg && cli) {                       // Verbindung verloren oder nicht zustande gekommen: sauber abbauen
    weg = false; esp_mqtt_client_destroy(cli); cli = nullptr; verbunden = false;
    if (fehlversuche < 8) fehlversuche++;
    // 15 s, 30 s, 1 min, 2 min, dann alle 5 min
    tNaechst = millis() + min(15000UL << (fehlversuche - 1), 300000UL);
  }
  bool bereit = c.an && c.host[0] && !pausiert && !(blockiert && blockiert());
  // sobald Bluetooth aus ist, einen großen Block sichern (der Speicher von Bluetooth ist dann frisch frei)
  if (bereit && !cli && !reserve && ESP.getMaxAllocHeap() >= RESERVE + 4000) reserve = malloc(RESERVE);
  if (!bereit && !cli && reserve) { free(reserve); reserve = nullptr; }
  bool soll = bereit && WiFi.status() == WL_CONNECTED && millis() > 20000;
  if (soll && !cli && (int32_t)(millis() - tNaechst) >= 0) {
    if (reserve) { free(reserve); reserve = nullptr; }   // jetzt für die Verschlüsselung freigeben
    // TLS braucht rund 45 kB, davon zwei Puffer zu je ~17 kB am Stück
    uint32_t frei = ESP.getFreeHeap(), block = ESP.getMaxAllocHeap();
    if (frei < 60000 || block < 20000) {
      snprintf(fehler, sizeof fehler, "zu wenig freier Speicher (%u kB frei, Block %u kB)", (unsigned)(frei / 1024), (unsigned)(block / 1024));
      tNaechst = millis() + 60000;
    } else {
      starten();
      if (!cli) tNaechst = millis() + 60000;
    }
  }
  if (cli && rtcLaeuft && millis() - tStart > 600000) rtcLaeuft = 0;   // 10 min stabil
  if ((!c.an || pausiert) && cli) stopp();
  if (verbunden && millis() - tSt0 > 120000) {
    tSt0 = millis();
    Anf a = {}; strcpy(a.rid, "st"); strcpy(a.m, "GET"); strcpy(a.p, "/api/status");
    xQueueSend(q, &a, 0);
  }
}

// Einstellung aus der App (nur im Heimnetz, /api/cloud ist von außen gesperrt). Leeres Passwort = bleibt.
inline bool setzen(const String &host, long port, const String &user, const String &pass, bool an) {
  if (host.length() >= sizeof c.host || user.length() >= sizeof c.user || pass.length() >= sizeof c.pass) return false;
  if (port < 1 || port > 65535 || (an && !host.length())) return false;
  for (char ch : host) if (!isalnum((unsigned char)ch) && ch != '.' && ch != '-') return false;
  strcpy(c.host, host.c_str()); strcpy(c.user, user.c_str());
  if (pass.length()) strcpy(c.pass, pass.c_str());
  c.port = port; c.an = an;
  speichern();
  return true;
}

// Objekt für /api/status ("cloud"), ohne Passwort
inline String json() {
  String h = c.host, u = c.user, f = fehler;
  for (String *s : { &h, &u, &f }) { s->replace("\\", ""); s->replace("\"", ""); }
  char b[320];
  snprintf(b, sizeof b, "{\"heap\":%u,\"block\":%u,\"id\":\"%s\",\"an\":%s,\"verbunden\":%s,\"host\":\"%s\",\"port\":%u,\"user\":\"%s\",\"pass\":%s,\"fehler\":\"%s\",\"anfragen\":%lu}",
           (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap(), id, c.an ? "true" : "false", verbunden ? "true" : "false", h.c_str(), c.port, u.c_str(), c.pass[0] ? "true" : "false", f.c_str(), (unsigned long)anfragen);
  return b;
}
}  // namespace cloud
