// WLAN-Steckdosen: Tasmota (HTTP /cm), Shelly Plus/Gen2 (RPC), Shelly Gen1 (/relay), Tapo (KLAP, verschlüsselt).
// Alle HTTP-Abfragen laufen in einem eigenen Task, damit Dosierung und Webserver nicht warten.
#include "plugs.h"
#include "config.h"
#include <WiFi.h>
#include <Preferences.h>
#include <vector>
#include <mbedtls/sha1.h>
#include <mbedtls/sha256.h>
#include <mbedtls/aes.h>
#include <esp_random.h>

namespace {

struct Job {
  uint8_t idx;
  uint8_t action;   // 0 aus, 1 an, 9 abfragen
  uint32_t secs;    // Shelly: automatisch wieder an nach (Sicherheit, falls der Automat ausfällt)
  uint8_t type;
  uint8_t ch;
  char host[64];
  char user[80];
  char pass[64];
};

struct PlugRt {
  volatile int8_t on = -1;        // -1 unbekannt / nicht erreichbar
  volatile float watt = NAN;
  volatile bool paused = false;   // durch Fütterung ausgeschaltet
  volatile bool maint = false;    // durch Wartung ausgeschaltet
  volatile uint32_t resumeAt = 0; // millis(), 0 = Fütterung läuft noch
  volatile uint32_t lastOk = 0;
  volatile uint8_t fails = 0;
  volatile bool authErr = false; // Tapo: Zugangsdaten falsch
};

PlugRt rt[MAX_PLUG];
QueueHandle_t q = nullptr;
Preferences nvs;
uint8_t bootResume = 0;  // Bitmaske: nach Neustart wieder einschalten
uint32_t maintUntil = 0; // millis(), 0 = keine Wartung

String urlEnc(const char* s) {
  String o;
  for (; *s; s++) {
    char c = *s;
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' || c == '~') o += c;
    else { char b[4]; snprintf(b, sizeof b, "%%%02X", (uint8_t)c); o += b; }
  }
  return o;
}

// Einfaches HTTP-GET (ohne Bibliothek, spart Flash). Liefert den Body oder "" bei Fehler.
bool httpGet(const char* hostPort, const String& path, String& body) {
  String host = hostPort;
  uint16_t port = 80;
  int c = host.indexOf(':');
  if (c > 0) { port = host.substring(c + 1).toInt(); host = host.substring(0, c); }
  WiFiClient cl;
  cl.setTimeout(3);
  if (!cl.connect(host.c_str(), port, 2500)) return false;
  cl.print(String("GET ") + path + " HTTP/1.0\r\nHost: " + host + "\r\nConnection: close\r\n\r\n");
  uint32_t t0 = millis();
  String resp;
  while (millis() - t0 < 3000 && (cl.connected() || cl.available())) {
    while (cl.available()) {
      char ch = cl.read();
      if (resp.length() < 3000) resp += ch;
    }
    delay(5);
  }
  cl.stop();
  if (!resp.startsWith("HTTP/1.") || resp.indexOf(" 200") != 8) return false;
  int b = resp.indexOf("\r\n\r\n");
  body = b >= 0 ? resp.substring(b + 4) : "";
  return true;
}

// Wert nach "key": lesen (Zahl oder true/false/"ON"/"OFF")
String jsonVal(const String& s, const char* key) {
  String k = String("\"") + key + "\"";
  int i = s.indexOf(k);
  if (i < 0) return "";
  i = s.indexOf(':', i + k.length());
  if (i < 0) return "";
  i++;
  while (i < (int)s.length() && (s[i] == ' ' || s[i] == '"')) i++;
  int e = i;
  while (e < (int)s.length() && s[e] != ',' && s[e] != '}' && s[e] != '"') e++;
  return s.substring(i, e);
}

// ---------------------------------------------------------------- Tapo (KLAP)
// Anmeldung: auth = SHA256(SHA1(E-Mail) + SHA1(Passwort)). handshake1/2 tauschen Zufallswerte aus,
// danach sind Anfragen AES-128-CBC-verschlüsselt und mit SHA256 signiert. Sitzung gilt ca. 24 h.
struct TapoSess {
  bool ok = false;
  char cookie[64];
  uint8_t key[16], iv[12], sig[28];
  int32_t seq;
  uint32_t at;
  uint32_t id;  // Prüfsumme aus Adresse+Konto: bei Änderung neu anmelden
};
TapoSess tsess[MAX_PLUG];

struct Sha {
  mbedtls_sha256_context c;
  Sha() { mbedtls_sha256_init(&c); mbedtls_sha256_starts(&c, 0); }
  ~Sha() { mbedtls_sha256_free(&c); }
  Sha& add(const void* d, size_t n) { mbedtls_sha256_update(&c, (const uint8_t*)d, n); return *this; }
  void out(uint8_t o[32]) { mbedtls_sha256_finish(&c, o); }
};

void be32(uint8_t* o, int32_t v) { o[0] = (uint32_t)v >> 24; o[1] = (uint32_t)v >> 16; o[2] = (uint32_t)v >> 8; o[3] = (uint32_t)v; }

// HTTP-POST mit Binärdaten. out bekommt den Body, ck das Cookie TP_SESSIONID=...
int httpPostBin(const char* hostPort, const String& path, const uint8_t* body, size_t len, const char* cookie,
                std::vector<uint8_t>& out, String* ck) {
  String host = hostPort;
  uint16_t port = 80;
  int c = host.indexOf(':');
  if (c > 0) { port = host.substring(c + 1).toInt(); host = host.substring(0, c); }
  WiFiClient cl;
  cl.setTimeout(3);
  if (!cl.connect(host.c_str(), port, 2500)) return -1;
  String h = "POST " + path + " HTTP/1.1\r\nHost: " + host + "\r\nContent-Type: application/octet-stream\r\nContent-Length: " + String((unsigned)len) + "\r\n";
  if (cookie && *cookie) h += String("Cookie: ") + cookie + "\r\n";
  h += "Connection: close\r\n\r\n";
  cl.print(h);
  if (len) cl.write(body, len);
  int code = -1;
  long clen = -1;
  uint32_t t0 = millis();
  for (;;) {
    String l = cl.readStringUntil('\n');
    l.trim();
    if (code < 0) {
      if (!l.startsWith("HTTP/1.")) { cl.stop(); return -1; }
      code = l.substring(9, 12).toInt();
      continue;
    }
    if (!l.length()) break;
    String lo = l; lo.toLowerCase();
    if (lo.startsWith("content-length:")) clen = l.substring(15).toInt();
    else if (ck && lo.startsWith("set-cookie:") && l.indexOf("TP_SESSIONID") >= 0) {
      int s = l.indexOf("TP_SESSIONID"), e = l.indexOf(';', s);
      *ck = l.substring(s, e < 0 ? l.length() : e);
    }
    if (millis() - t0 > 4000) { cl.stop(); return -1; }
  }
  out.clear();
  while (millis() - t0 < 5000 && (clen < 0 || (long)out.size() < clen) && (cl.connected() || cl.available())) {
    while (cl.available() && out.size() < 4096 && (clen < 0 || (long)out.size() < clen)) out.push_back(cl.read());
    if (out.size() >= 4096) break;
    delay(2);
  }
  cl.stop();
  return code;
}

uint32_t tapoId(const Job& j) {
  uint32_t h = 2166136261u;
  for (const char* s : {j.host, j.user, j.pass}) for (; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
  return h;
}

// 1 = angemeldet, 0 = nicht erreichbar, -1 = Zugangsdaten falsch
int tapoLogin(const Job& j, TapoSess& s) {
  s.ok = false;
  uint8_t h1[20], h2[20], auth[32], local[16];
  mbedtls_sha1((const uint8_t*)j.user, strlen(j.user), h1);
  mbedtls_sha1((const uint8_t*)j.pass, strlen(j.pass), h2);
  Sha().add(h1, 20).add(h2, 20).out(auth);
  esp_fill_random(local, 16);
  std::vector<uint8_t> r;
  String ck;
  if (httpPostBin(j.host, "/app/handshake1", local, 16, nullptr, r, &ck) != 200 || r.size() != 48 || !ck.length()) return 0;
  const uint8_t* remote = r.data();
  uint8_t chk[32];
  Sha().add(local, 16).add(remote, 16).add(auth, 32).out(chk);
  if (memcmp(chk, remote + 16, 32) != 0) return -1;
  uint8_t rem[16];
  memcpy(rem, remote, 16);
  uint8_t p2[32];
  Sha().add(rem, 16).add(local, 16).add(auth, 32).out(p2);
  std::vector<uint8_t> r2;
  if (httpPostBin(j.host, "/app/handshake2", p2, 32, ck.c_str(), r2, nullptr) != 200) return 0;
  uint8_t t[32];
  Sha().add("lsk", 3).add(local, 16).add(rem, 16).add(auth, 32).out(t);
  memcpy(s.key, t, 16);
  Sha().add("iv", 2).add(local, 16).add(rem, 16).add(auth, 32).out(t);
  memcpy(s.iv, t, 12);
  s.seq = (int32_t)(((uint32_t)t[28] << 24) | ((uint32_t)t[29] << 16) | ((uint32_t)t[30] << 8) | t[31]);
  Sha().add("ldk", 3).add(local, 16).add(rem, 16).add(auth, 32).out(t);
  memcpy(s.sig, t, 28);
  strlcpy(s.cookie, ck.c_str(), sizeof s.cookie);
  s.at = millis();
  s.id = tapoId(j);
  s.ok = true;
  return 1;
}

bool tapoSend(const Job& j, TapoSess& s, const String& req, String& resp) {
  s.seq++;
  uint8_t ivf[16];
  memcpy(ivf, s.iv, 12);
  be32(ivf + 12, s.seq);
  size_t n = req.length(), pl = 16 - n % 16, cl = n + pl;
  std::vector<uint8_t> buf(32 + cl);
  uint8_t* ct = buf.data() + 32;
  memcpy(ct, req.c_str(), n);
  memset(ct + n, (int)pl, pl);
  mbedtls_aes_context a;
  mbedtls_aes_init(&a);
  mbedtls_aes_setkey_enc(&a, s.key, 128);
  uint8_t iv[16];
  memcpy(iv, ivf, 16);
  mbedtls_aes_crypt_cbc(&a, MBEDTLS_AES_ENCRYPT, cl, iv, ct, ct);
  uint8_t sb[4];
  be32(sb, s.seq);
  Sha().add(s.sig, 28).add(sb, 4).add(ct, cl).out(buf.data());
  std::vector<uint8_t> r;
  int code = httpPostBin(j.host, "/app/request?seq=" + String((long)s.seq), buf.data(), buf.size(), s.cookie, r, nullptr);
  if (code != 200 || r.size() <= 32 || (r.size() - 32) % 16) { mbedtls_aes_free(&a); return false; }
  size_t rl = r.size() - 32;
  mbedtls_aes_setkey_dec(&a, s.key, 128);
  memcpy(iv, ivf, 16);
  mbedtls_aes_crypt_cbc(&a, MBEDTLS_AES_DECRYPT, rl, iv, r.data() + 32, r.data() + 32);
  mbedtls_aes_free(&a);
  uint8_t p = r[r.size() - 1];
  if (p == 0 || p > 16 || p > rl) return false;
  resp = "";
  resp.reserve(rl - p);
  for (size_t i = 0; i < rl - p; i++) resp += (char)r[32 + i];
  return true;
}

// Anfrage an eine Tapo-Steckdose. 1 = Antwort in resp, 0 = nicht erreichbar, -1 = Anmeldung abgelehnt
int tapoCall(const Job& j, const char* method, const char* params, String& resp) {
  TapoSess& s = tsess[j.idx];
  char req[160];
  time_t now = time(nullptr);
  if (now > 1700000000)
    snprintf(req, sizeof req, "{\"method\":\"%s\",%s%s\"requestTimeMils\":%llu}", method, params ? params : "", params ? "," : "",
             (unsigned long long)now * 1000ULL);
  else
    snprintf(req, sizeof req, "{\"method\":\"%s\"%s%s}", method, params ? "," : "", params ? params : "");
  for (int attempt = 0; attempt < 2; attempt++) {
    if (!s.ok || s.id != tapoId(j) || millis() - s.at > 20UL * 3600000UL) {
      int l = tapoLogin(j, s);
      if (l <= 0) return l;
    }
    if (tapoSend(j, s, req, resp)) return 1;
    s.ok = false;  // Sitzung abgelaufen -> einmal neu anmelden
  }
  return 0;
}

int8_t parseOn(const String& v) {
  if (v.equalsIgnoreCase("ON") || v == "true" || v == "1") return 1;
  if (v.equalsIgnoreCase("OFF") || v == "false" || v == "0") return 0;
  return -1;
}

void doJob(const Job& j) {
  PlugRt& r = rt[j.idx];
  String body, path;
  bool ok = false;
  int8_t on = -1;
  float watt = NAN;
  if (j.type == 0) {  // Tasmota
    String pw = j.pass[0] ? String("&user=admin&password=") + urlEnc(j.pass) : String("");
    String pwr = String("Power") + (j.ch > 0 ? String(j.ch) : String(""));
    path = "/cm?cmnd=" + pwr + (j.action == 1 ? "%20On" : j.action == 0 ? "%20Off" : "") + pw;
    ok = httpGet(j.host, path, body);
    if (ok) {
      on = parseOn(jsonVal(body, pwr.c_str()));
      if (on < 0) on = parseOn(jsonVal(body, "POWER"));
      if (on < 0) on = parseOn(jsonVal(body, (String("POWER") + j.ch).c_str()));
      if (j.action == 9 && httpGet(j.host, "/cm?cmnd=Status%208" + pw, body)) {
        String w = jsonVal(body, "Power");
        if (w.length() && isDigit(w[0])) watt = w.toFloat();
      }
    }
  } else if (j.type == 1) {  // Shelly Plus / Gen2+ (RPC)
    int id = j.ch > 0 ? j.ch - 1 : 0;
    if (j.action == 9) path = "/rpc/Switch.GetStatus?id=" + String(id);
    else {
      path = "/rpc/Switch.Set?id=" + String(id) + "&on=" + (j.action == 1 ? "true" : "false");
      if (j.secs) path += "&toggle_after=" + String(j.secs);
    }
    ok = httpGet(j.host, path, body);
    if (ok && j.action == 9) {
      on = parseOn(jsonVal(body, "output"));
      String w = jsonVal(body, "apower");
      if (w.length()) watt = w.toFloat();
    } else if (ok) on = j.action;
  } else if (j.type == 3) {  // Tapo
    String resp;
    int rc = j.action == 9 ? tapoCall(j, "get_device_info", nullptr, resp)
                           : tapoCall(j, "set_device_info", j.action == 1 ? "\"params\":{\"device_on\":true}" : "\"params\":{\"device_on\":false}", resp);
    r.authErr = rc < 0;
    ok = rc > 0 && jsonVal(resp, "error_code") == "0";
    if (ok && j.action == 9) {
      on = parseOn(jsonVal(resp, "device_on"));
      if (tapoCall(j, "get_energy_usage", nullptr, resp) > 0 && jsonVal(resp, "error_code") == "0") {
        String w = jsonVal(resp, "current_power");  // Milliwatt
        if (w.length()) watt = w.toFloat() / 1000.0f;
      }
    } else if (ok) on = j.action;
  } else {  // Shelly Gen1
    int id = j.ch > 0 ? j.ch - 1 : 0;
    path = "/relay/" + String(id);
    if (j.action != 9) {
      path += String("?turn=") + (j.action == 1 ? "on" : "off");
      if (j.secs) path += "&timer=" + String(j.secs);
    }
    ok = httpGet(j.host, path, body);
    if (ok) on = parseOn(jsonVal(body, "ison"));
    if (ok && j.action == 9 && httpGet(j.host, "/meter/" + String(id), body)) {
      String w = jsonVal(body, "power");
      if (w.length()) watt = w.toFloat();
    }
  }
  if (ok) {
    r.fails = 0;
    r.lastOk = millis();
    if (on >= 0) r.on = on;
    if (!isnan(watt)) r.watt = watt;
  } else if (++r.fails >= 2) {
    r.on = -1;
    r.watt = NAN;
  }
  // Schaltbefehl fehlgeschlagen: später erneut versuchen
  if (!ok && j.action != 9) {
    Job again = j;
    vTaskDelay(pdMS_TO_TICKS(5000));
    if (r.fails < 6) xQueueSend(q, &again, 0);
  }
}

void task(void*) {
  Job j;
  for (;;) {
    if (xQueueReceive(q, &j, portMAX_DELAY) == pdTRUE) {
      while (WiFi.status() != WL_CONNECTED) vTaskDelay(pdMS_TO_TICKS(1000));
      doJob(j);
    }
  }
}

void enqueue(int i, uint8_t action, uint32_t secs = 0) {
  const PlugCfg& p = cfg.plugs[i];
  if (!q || !p.enabled || !p.host.length()) return;
  Job j{};
  j.idx = i;
  j.action = action;
  j.secs = secs;
  j.type = p.type;
  j.ch = p.ch;
  strlcpy(j.host, p.host.c_str(), sizeof j.host);
  strlcpy(j.pass, p.pass.c_str(), sizeof j.pass);
  strlcpy(j.user, p.user.c_str(), sizeof j.user);
  xQueueSend(q, &j, pdMS_TO_TICKS(50));
}

void saveMask() {
  uint8_t m = 0;
  for (int i = 0; i < MAX_PLUG; i++) if (rt[i].paused || rt[i].maint) m |= 1 << i;
  nvs.putUChar("pause", m);
}

void pause(int i) {
  const PlugCfg& p = cfg.plugs[i];
  // Shelly schaltet sich zur Sicherheit selbst wieder ein (Pause + 15 min), falls der Automat ausfällt
  uint32_t safety = (p.type == 1 || p.type == 2) ? (uint32_t)p.pauseMin * 60 + 900 : 0;
  bool wasOff = rt[i].maint;
  rt[i].paused = true;
  rt[i].resumeAt = 0;
  saveMask();
  if (!wasOff) enqueue(i, 0, safety);
}

void resume(int i) {
  rt[i].paused = false;
  rt[i].resumeAt = 0;
  saveMask();
  if (!rt[i].maint) enqueue(i, 1);  // während der Wartung bleibt sie aus
}

void maintEnd() {
  maintUntil = 0;
  for (int i = 0; i < MAX_PLUG; i++) {
    if (!rt[i].maint) continue;
    rt[i].maint = false;
    if (!rt[i].paused) enqueue(i, 1);
  }
  saveMask();
}

}  // namespace

void plugsBegin() {
  nvs.begin("plugs", false);
  bootResume = nvs.getUChar("pause", 0);
  q = xQueueCreate(12, sizeof(Job));
  xTaskCreatePinnedToCore(task, "plugs", 8192, nullptr, 1, nullptr, 0);
}

void plugsFeedStart() {
  for (int i = 0; i < MAX_PLUG; i++) {
    const PlugCfg& p = cfg.plugs[i];
    if (!p.enabled || !p.feedPause) continue;
    if (rt[i].paused) { rt[i].resumeAt = 0; continue; }  // schon pausiert: Pause verlängern
    pause(i);
  }
}

void plugsCmd(int i, int action) {
  if (i < 0 || i >= MAX_PLUG) return;
  if (action == 2) { pause(i); return; }
  if (action == 3 || action == 1) { if (rt[i].paused) { resume(i); return; } }
  if (action == 0 || action == 1) {
    rt[i].paused = false;
    rt[i].maint = false;
    rt[i].resumeAt = 0;
    saveMask();
    enqueue(i, action);
  }
}

void plugsLoop(bool feeding) {
  uint32_t now = millis();
  // nach einem Neustart: Steckdosen, die gerade pausiert waren, wieder einschalten
  if (bootResume && WiFi.status() == WL_CONNECTED) {
    for (int i = 0; i < MAX_PLUG; i++) if (bootResume & (1 << i)) { rt[i].paused = false; enqueue(i, 1); }
    bootResume = 0;
    saveMask();
  }
  if (maintUntil && (int32_t)(now - maintUntil) >= 0) maintEnd();
  for (int i = 0; i < MAX_PLUG; i++) {
    PlugRt& r = rt[i];
    if (r.maint && !cfg.plugs[i].enabled) { r.maint = false; saveMask(); }
    if (!r.paused) continue;
    if (!cfg.plugs[i].enabled) { r.paused = false; saveMask(); continue; }
    if (feeding) { r.resumeAt = 0; continue; }
    if (r.resumeAt == 0) r.resumeAt = now + (uint32_t)cfg.plugs[i].pauseMin * 60000UL + 1;
    else if ((int32_t)(now - r.resumeAt) >= 0) resume(i);
  }
  // Zustand regelmäßig abfragen
  static uint32_t tPoll = 0;
  if (now - tPoll >= 30000 || tPoll == 0) {
    tPoll = now ? now : 1;
    for (int i = 0; i < MAX_PLUG; i++) if (cfg.plugs[i].enabled) enqueue(i, 9);
  }
}

void plugsMaint(uint16_t minutes) {
  if (!minutes) { maintEnd(); return; }
  maintUntil = millis() + (uint32_t)minutes * 60000UL;
  if (!maintUntil) maintUntil = 1;
  for (int i = 0; i < MAX_PLUG; i++) {
    const PlugCfg& p = cfg.plugs[i];
    if (!p.enabled || !p.maint) continue;
    bool wasOff = rt[i].maint || rt[i].paused;
    rt[i].maint = true;
    // Shelly schaltet sich zur Sicherheit selbst wieder ein (Wartung + 15 min)
    bool shelly = p.type == 1 || p.type == 2;
    if (!wasOff || shelly) enqueue(i, 0, shelly ? (uint32_t)minutes * 60 + 900 : 0);
  }
  saveMask();
}

int32_t plugsMaintLeft() {
  return maintUntil ? max<int32_t>(0, (int32_t)(maintUntil - millis())) / 1000 : 0;
}

void plugsStatus(JsonArray a) {
  uint32_t now = millis();
  for (int i = 0; i < MAX_PLUG; i++) {
    JsonObject o = a.add<JsonObject>();
    o["name"] = cfg.plugs[i].name;
    o["enabled"] = cfg.plugs[i].enabled;
    o["host"] = cfg.plugs[i].host;
    o["ch"] = cfg.plugs[i].ch;
    o["on"] = rt[i].on;
    if (rt[i].authErr) o["err"] = "Anmeldung abgelehnt";
    if (!isnan(rt[i].watt)) o["w"] = roundf(rt[i].watt * 10) / 10;
    o["paused"] = rt[i].paused;
    o["maint"] = rt[i].maint;
    if (rt[i].paused) o["left"] = rt[i].resumeAt ? max<int32_t>(0, (int32_t)(rt[i].resumeAt - now)) / 1000 : -1;
  }
}
