// TPAP (Tapo ab Firmware 1.4). Nachgebaut nach der freien Bibliothek „tapo“ (MIT-Lizenz):
//  1. POST / {"method":"login","params":{"sub_method":"discover"}}       -> result.tpap
//  2. sub_method "pake_register" mit Zufallswert                         -> dev_random, dev_salt, dev_share, iterations
//  3. SPAKE2+ (RFC 9383, P-256): w0/w1 = PBKDF2-SHA256(SHA1-hex(Passwort), salt)
//  4. sub_method "pake_share" mit unserem Anteil und Nachweis            -> dev_confirm, stok, start_seq
//  5. Anfragen an /stok=<stok>/ds: 4 Byte Folgenummer + AES-128-CCM (Tag 16 Byte)
#include "tpap.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <mbedtls/sha1.h>
#include <mbedtls/sha256.h>
#include <mbedtls/md.h>
#include <mbedtls/md5.h>
#include <mbedtls/hkdf.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/ecp.h>
#include <mbedtls/ccm.h>
#include <mbedtls/base64.h>
#include <esp_random.h>

const char* tpLastErr = "";
#define FAIL(msg, rc) do { tpLastErr = msg; return rc; } while (0)

int tpHttpPost(const char* hostPort, const String& path, const uint8_t* body, size_t len, const char* cookie,
               std::vector<uint8_t>& out, String* ck, const char* ctype) {
  String host = hostPort;
  uint16_t port = 80;
  int c = host.indexOf(':');
  if (c > 0) { port = host.substring(c + 1).toInt(); host = host.substring(0, c); }
  WiFiClient cl;
  cl.setTimeout(4000);  // Millisekunden (Arduino-Core 3.x)
  if (!cl.connect(host.c_str(), port, 2500)) return -1;
  String h = "POST " + path + " HTTP/1.1\r\nHost: " + host + "\r\nContent-Type: " + ctype + "\r\nContent-Length: " + String((unsigned)len) + "\r\n";
  if (cookie && *cookie) h += String("Cookie: ") + cookie + "\r\n";
  h += "Connection: close\r\n\r\n";
  cl.print(h);
  if (len) cl.write(body, len);
  int code = -1;
  long clen = -1;
  bool chunked = false;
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
    else if (lo.startsWith("transfer-encoding:") && lo.indexOf("chunked") > 0) chunked = true;
    else if (ck && lo.startsWith("set-cookie:") && l.indexOf("TP_SESSIONID") >= 0) {
      int s = l.indexOf("TP_SESSIONID"), e = l.indexOf(';', s);
      *ck = l.substring(s, e < 0 ? l.length() : e);
    }
    if (millis() - t0 > 4000) { cl.stop(); return -1; }
  }
  out.clear();
  while (millis() - t0 < 6000 && (clen < 0 || (long)out.size() < clen) && (cl.connected() || cl.available())) {
    while (cl.available() && out.size() < 6144 && (clen < 0 || (long)out.size() < clen)) out.push_back(cl.read());
    if (out.size() >= 6144) break;
    delay(2);
  }
  cl.stop();
  if (chunked) {  // "Transfer-Encoding: chunked": Längenzeilen entfernen
    std::vector<uint8_t> d;
    size_t i = 0;
    while (i < out.size()) {
      size_t e = i;
      while (e + 1 < out.size() && !(out[e] == '\r' && out[e + 1] == '\n')) e++;
      if (e + 1 >= out.size()) break;
      unsigned long n = strtoul(String((const char*)&out[i]).substring(0, e - i).c_str(), nullptr, 16);
      i = e + 2;
      if (n == 0 || i + n > out.size()) break;
      d.insert(d.end(), out.begin() + i, out.begin() + i + n);
      i += n + 2;
    }
    out.swap(d);
  }
  return code;
}

namespace {

// Punkte M und N aus RFC 9383 (unkomprimiert)
const char* M_HEX = "04886e2f97ace46e55ba9dd7242579f2993b64e16ef3dcab95afd497333d8fa12f5ff355163e43ce224e0b0e65ff02ac8e5c7be09419c785e0ca547d55a12e2d20";
const char* N_HEX = "04d8bbd6c639c62937b04d997f38c3770719c629d7014d49a24b4f98baa1292b4907d60aa6bfade45008a636337f5168c64d9bd36034808cd564490b1e656edbe7";

int rng(void*, unsigned char* b, size_t n) { esp_fill_random(b, n); return 0; }

void unhex(const char* h, uint8_t* o, size_t n) {
  auto v = [](char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; };
  for (size_t i = 0; i < n; i++) o[i] = (v(h[2 * i]) << 4) | v(h[2 * i + 1]);
}
void tohex(const uint8_t* b, size_t n, char* o) {
  static const char* d = "0123456789abcdef";
  for (size_t i = 0; i < n; i++) { o[2 * i] = d[b[i] >> 4]; o[2 * i + 1] = d[b[i] & 15]; }
  o[2 * n] = 0;
}
const mbedtls_md_info_t* sha256md() { return mbedtls_md_info_from_type(MBEDTLS_MD_SHA256); }

String b64(const uint8_t* b, size_t n) {
  std::vector<uint8_t> o(4 * ((n + 2) / 3) + 1);
  size_t ol = 0;
  mbedtls_base64_encode(o.data(), o.size(), &ol, b, n);
  return String((const char*)o.data()).substring(0, ol);
}
bool d64(const char* s, std::vector<uint8_t>& o) {
  if (!s) return false;
  size_t n = strlen(s), ol = 0;
  o.assign(n, 0);
  if (mbedtls_base64_decode(o.data(), o.size(), &ol, (const uint8_t*)s, n) != 0) return false;
  o.resize(ol);
  return true;
}

// POST / mit {"method":"login","params":{...}}. -1 = nicht erreichbar, sonst error_code (0 = ok)
int login(const char* host, const String& params, JsonDocument& doc) {
  String body = "{\"method\":\"login\",\"params\":" + params + "}";
  std::vector<uint8_t> r;
  int code = tpHttpPost(host, "/", (const uint8_t*)body.c_str(), body.length(), nullptr, r, nullptr, "application/json");
  if (code < 0) FAIL("keine Verbindung", -1);
  if (code != 200 || r.empty()) { static char m[24]; snprintf(m, sizeof m, "HTTP %d", code); FAIL(m, -1); }
  if (deserializeJson(doc, (const char*)r.data(), r.size())) FAIL("Antwort unlesbar", -1);
  return doc["error_code"] | -1;
}

// Transkript-Eintrag: Länge als 8 Byte little-endian, dann die Daten
struct Tt {
  mbedtls_sha256_context c;
  Tt() { mbedtls_sha256_init(&c); mbedtls_sha256_starts(&c, 0); }
  ~Tt() { mbedtls_sha256_free(&c); }
  void add(const uint8_t* d, size_t n) {
    uint8_t l[8] = {0};
    for (int i = 0; i < 8; i++) l[i] = (uint64_t)n >> (8 * i);
    mbedtls_sha256_update(&c, l, 8);
    if (n) mbedtls_sha256_update(&c, d, n);
  }
  void pt(const mbedtls_ecp_group& g, const mbedtls_ecp_point& p) {
    uint8_t b[65]; size_t n = 0;
    mbedtls_ecp_point_write_binary(&g, &p, MBEDTLS_ECP_PF_UNCOMPRESSED, &n, b, sizeof b);
    add(b, n);
  }
  void out(uint8_t o[32]) { mbedtls_sha256_finish(&c, o); }
};

// SPAKE2+-Beweis. share = X (65 Byte), confirm = HMAC(KcA, Y), ke = gemeinsamer Schlüssel, kcb = Schlüssel zum Prüfen des Geräts
bool prove(const uint8_t* wbuf /*80*/, const uint8_t* ctx /*32*/, const std::vector<uint8_t>& devShare,
           uint8_t share[65], uint8_t confirm[32], uint8_t ke[32], uint8_t kcb[32]) {
  mbedtls_ecp_group g;
  mbedtls_ecp_point M, N, X, Y, Yn, Z, V;
  mbedtls_mpi w0, w1, x, one, nw0;
  mbedtls_ecp_group_init(&g);
  for (auto* p : {&M, &N, &X, &Y, &Yn, &Z, &V}) mbedtls_ecp_point_init(p);
  for (auto* m : {&w0, &w1, &x, &one, &nw0}) mbedtls_mpi_init(m);
  bool ok = false;
  uint8_t b[65];
  do {
    if (mbedtls_ecp_group_load(&g, MBEDTLS_ECP_DP_SECP256R1)) break;
    unhex(M_HEX, b, 65);
    if (mbedtls_ecp_point_read_binary(&g, &M, b, 65)) break;
    unhex(N_HEX, b, 65);
    if (mbedtls_ecp_point_read_binary(&g, &N, b, 65)) break;
    if (mbedtls_ecp_point_read_binary(&g, &Y, devShare.data(), devShare.size())) break;
    if (mbedtls_ecp_check_pubkey(&g, &Y)) break;
    if (mbedtls_mpi_read_binary(&w0, wbuf, 40) || mbedtls_mpi_mod_mpi(&w0, &w0, &g.N)) break;
    if (mbedtls_mpi_read_binary(&w1, wbuf + 40, 40) || mbedtls_mpi_mod_mpi(&w1, &w1, &g.N)) break;
    if (mbedtls_ecp_gen_privkey(&g, &x, rng, nullptr)) break;
    if (mbedtls_mpi_lset(&one, 1) || mbedtls_mpi_sub_mpi(&nw0, &g.N, &w0) || mbedtls_mpi_mod_mpi(&nw0, &nw0, &g.N)) break;
    if (mbedtls_ecp_muladd(&g, &X, &x, &g.G, &w0, &M)) break;      // X  = x·G + w0·M
    if (mbedtls_ecp_muladd(&g, &Yn, &one, &Y, &nw0, &N)) break;    // Y' = Y − w0·N
    if (mbedtls_ecp_mul(&g, &Z, &x, &Yn, rng, nullptr)) break;     // Z  = x·Y'
    if (mbedtls_ecp_mul(&g, &V, &w1, &Yn, rng, nullptr)) break;    // V  = w1·Y'
    Tt t;
    t.add(ctx, 32); t.add(nullptr, 0); t.add(nullptr, 0);
    t.pt(g, M); t.pt(g, N); t.pt(g, X); t.pt(g, Y); t.pt(g, Z); t.pt(g, V);
    uint8_t w0b[32];
    mbedtls_mpi_write_binary(&w0, w0b, 32);
    t.add(w0b, 32);
    uint8_t k[32], conf[64];
    t.out(k);
    if (mbedtls_hkdf(sha256md(), nullptr, 0, k, 32, (const uint8_t*)"ConfirmationKeys", 16, conf, 64)) break;
    if (mbedtls_hkdf(sha256md(), nullptr, 0, k, 32, (const uint8_t*)"SharedKey", 9, ke, 32)) break;
    size_t n = 0;
    mbedtls_ecp_point_write_binary(&g, &X, MBEDTLS_ECP_PF_UNCOMPRESSED, &n, share, 65);
    size_t yn = 0;
    mbedtls_ecp_point_write_binary(&g, &Y, MBEDTLS_ECP_PF_UNCOMPRESSED, &yn, b, 65);
    if (mbedtls_md_hmac(sha256md(), conf, 32, b, yn, confirm)) break;
    memcpy(kcb, conf + 32, 32);
    ok = n == 65;
  } while (false);
  mbedtls_ecp_group_free(&g);
  for (auto* p : {&M, &N, &X, &Y, &Yn, &Z, &V}) mbedtls_ecp_point_free(p);
  for (auto* m : {&w0, &w1, &x, &one, &nw0}) mbedtls_mpi_free(m);
  return ok;
}

}  // namespace

int tpapDiscover(const char* host) {
  JsonDocument doc;
  int e = login(host, "{\"sub_method\":\"discover\"}", doc);
  if (e == -1 && doc.isNull()) return -1;
  return e == 0 && doc["result"]["tpap"].is<JsonObject>() ? 1 : 0;
}

int tpapLogin(const char* host, const char* pass, TpapSess& s) {
  s.ok = false;
  JsonDocument doc;
  if (login(host, "{\"sub_method\":\"discover\"}", doc) != 0) return 0;
  JsonObject tp = doc["result"]["tpap"];
  if (tp.isNull()) FAIL("kein TPAP", 0);
  if ((tp["tls"] | 0) != 0) FAIL("TPAP über TLS nicht unterstützt", 0);
  {
    String h = host;
    int port = tp["port"] | 80;
    if (port != 80) {  // anderer Port als gemeldet: Adresse ohne Port + gemeldeter Port
      int c = h.indexOf(':');
      if (c > 0) h = h.substring(0, c);
      h += ":" + String(port);
    }
    strlcpy(s.host, h.c_str(), sizeof s.host);
  }
  uint8_t ur[32], md5[16];
  esp_fill_random(ur, 32);
  char uhex[33];
  mbedtls_md5((const uint8_t*)"admin", 5, md5);
  tohex(md5, 16, uhex);
  doc.clear();
  int e = login(s.host, String("{\"sub_method\":\"pake_register\",\"username\":\"") + uhex + "\",\"user_random\":\"" + b64(ur, 32) +
                "\",\"cipher_suites\":[1],\"encryption\":[\"aes_128_ccm\"],\"passcode_type\":\"userpw\"}", doc);
  if (e < 0 && doc.isNull()) return 0;
  if (e != 0) { static char m[32]; snprintf(m, sizeof m, "Anmeldung: Fehler %d", e); FAIL(m, -1); }
  JsonObject r = doc["result"];
  int pid = r["extra_crypt"]["params"]["passwd_id"] | -1;
  char cred[64];
  if (pid == 2) {  // SHA1 des Passworts als Hex
    uint8_t h[20];
    mbedtls_sha1((const uint8_t*)pass, strlen(pass), h);
    tohex(h, 20, cred);
  } else if (pid == 4) strlcpy(cred, pass, sizeof cred);
  else FAIL("unbekannte Passwort-Art", 0);
  std::vector<uint8_t> devRandom, salt, devShare;
  if (!d64(r["dev_random"].as<const char*>(), devRandom) || !d64(r["dev_salt"].as<const char*>(), salt) || !d64(r["dev_share"].as<const char*>(), devShare)) FAIL("Anmeldedaten unvollständig", 0);
  int iters = r["iterations"] | 0;
  if (iters < 1 || iters > 100000) FAIL("Anmeldedaten unvollständig", 0);
  uint8_t w[80];
  if (mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256, (const uint8_t*)cred, strlen(cred), salt.data(), salt.size(), iters, 80, w)) FAIL("PBKDF2 fehlgeschlagen", 0);
  uint8_t ctx[32];
  {
    mbedtls_sha256_context c;
    mbedtls_sha256_init(&c); mbedtls_sha256_starts(&c, 0);
    mbedtls_sha256_update(&c, (const uint8_t*)"PAKE V1", 7);
    mbedtls_sha256_update(&c, ur, 32);
    mbedtls_sha256_update(&c, devRandom.data(), devRandom.size());
    mbedtls_sha256_finish(&c, ctx);
    mbedtls_sha256_free(&c);
  }
  uint8_t share[65], confirm[32], ke[32], kcb[32];
  if (!prove(w, ctx, devShare, share, confirm, ke, kcb)) FAIL("SPAKE2+ fehlgeschlagen", 0);
  doc.clear();
  e = login(s.host, "{\"sub_method\":\"pake_share\",\"user_share\":\"" + b64(share, 65) + "\",\"user_confirm\":\"" + b64(confirm, 32) + "\"}", doc);
  if (e < 0 && doc.isNull()) return 0;
  if (e != 0) { static char m[32]; snprintf(m, sizeof m, "Passwort falsch (%d)", e); FAIL(m, -1); }
  JsonObject sr = doc["result"];
  std::vector<uint8_t> dc;
  uint8_t expect[32];
  mbedtls_md_hmac(sha256md(), kcb, 32, share, 65, expect);
  if (!d64(sr["dev_confirm"].as<const char*>(), dc) || dc.size() != 32 || memcmp(dc.data(), expect, 32) != 0) FAIL("Gerät nicht bestätigt", -1);
  const char* stok = sr["stok"];
  if (!stok || strlen(stok) >= sizeof s.stok) FAIL("kein stok", 0);
  strlcpy(s.stok, stok, sizeof s.stok);
  mbedtls_hkdf(sha256md(), (const uint8_t*)"tp-kdf-salt-aes128-key", 22, ke, 32, (const uint8_t*)"tp-kdf-info-aes128-key", 22, s.key, 16);
  mbedtls_hkdf(sha256md(), (const uint8_t*)"tp-kdf-salt-aes128-iv", 21, ke, 32, (const uint8_t*)"tp-kdf-info-aes128-iv", 21, s.nonce, 12);
  s.seq = sr["start_seq"] | 0;
  s.at = millis();
  s.ok = true;
  tpLastErr = "";
  return 1;
}

bool tpapSend(TpapSess& s, const String& req, String& resp) {
  uint32_t seq = s.seq++;
  uint8_t sb[4] = {(uint8_t)(seq >> 24), (uint8_t)(seq >> 16), (uint8_t)(seq >> 8), (uint8_t)seq};
  uint8_t nonce[12];
  memcpy(nonce, s.nonce, 8);
  memcpy(nonce + 8, sb, 4);
  size_t n = req.length();
  std::vector<uint8_t> buf(4 + n + 16);
  memcpy(buf.data(), sb, 4);
  mbedtls_ccm_context c;
  mbedtls_ccm_init(&c);
  bool ok = mbedtls_ccm_setkey(&c, MBEDTLS_CIPHER_ID_AES, s.key, 128) == 0 &&
            mbedtls_ccm_encrypt_and_tag(&c, n, nonce, 12, nullptr, 0, (const uint8_t*)req.c_str(), buf.data() + 4, buf.data() + 4 + n, 16) == 0;
  std::vector<uint8_t> r;
  if (ok) {
    int code = tpHttpPost(s.host, String("/stok=") + s.stok + "/ds", buf.data(), buf.size(), nullptr, r, nullptr);
    ok = code == 200 && r.size() >= 20 && memcmp(r.data(), sb, 4) == 0;
    if (!ok) { static char m[40]; snprintf(m, sizeof m, "Anfrage: HTTP %d, %u Byte", code, (unsigned)r.size()); tpLastErr = m; }
  }
  if (ok) {
    size_t pl = r.size() - 20;
    std::vector<uint8_t> p(pl + 1, 0);
    ok = mbedtls_ccm_auth_decrypt(&c, pl, nonce, 12, nullptr, 0, r.data() + 4, p.data(), r.data() + 4 + pl, 16) == 0;
    if (ok) resp = String((const char*)p.data());
    else tpLastErr = "Antwort nicht entschlüsselbar";
  }
  mbedtls_ccm_free(&c);
  return ok;
}
