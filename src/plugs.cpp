// WLAN-Steckdosen: Tasmota (HTTP /cm), Shelly Plus/Gen2 (RPC), Shelly Gen1 (/relay).
// Alle HTTP-Abfragen laufen in einem eigenen Task, damit Dosierung und Webserver nicht warten.
#include "plugs.h"
#include "config.h"
#include <WiFi.h>
#include <Preferences.h>

namespace {

struct Job {
  uint8_t idx;
  uint8_t action;   // 0 aus, 1 an, 9 abfragen
  uint32_t secs;    // Shelly: automatisch wieder an nach (Sicherheit, falls der Automat ausfällt)
  uint8_t type;
  uint8_t ch;
  char host[64];
  char pass[40];
};

struct PlugRt {
  volatile int8_t on = -1;        // -1 unbekannt / nicht erreichbar
  volatile float watt = NAN;
  volatile bool paused = false;   // durch Fütterung ausgeschaltet
  volatile bool maint = false;    // durch Wartung ausgeschaltet
  volatile uint32_t resumeAt = 0; // millis(), 0 = Fütterung läuft noch
  volatile uint32_t lastOk = 0;
  volatile uint8_t fails = 0;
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
  uint32_t safety = p.type != 0 ? (uint32_t)p.pauseMin * 60 + 900 : 0;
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
  xTaskCreatePinnedToCore(task, "plugs", 5120, nullptr, 1, nullptr, 0);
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
    if (!wasOff || p.type != 0) enqueue(i, 0, p.type != 0 ? (uint32_t)minutes * 60 + 900 : 0);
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
    if (!isnan(rt[i].watt)) o["w"] = roundf(rt[i].watt * 10) / 10;
    o["paused"] = rt[i].paused;
    o["maint"] = rt[i].maint;
    if (rt[i].paused) o["left"] = rt[i].resumeAt ? max<int32_t>(0, (int32_t)(rt[i].resumeAt - now)) / 1000 : -1;
  }
}
