package de.frostfutter.app

import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.net.HttpURLConnection
import java.net.URL
import java.nio.ByteBuffer
import java.security.MessageDigest
import java.security.SecureRandom
import javax.crypto.Cipher
import javax.crypto.spec.IvParameterSpec
import javax.crypto.spec.SecretKeySpec

/**
 * TP-Link Tapo (P100/P110/P115 …) lokal im Heimnetz über das KLAP-Protokoll.
 * Anmeldung mit den Daten des TP-Link-Kontos (wie in der Tapo-App). Keine Cloud nötig.
 * Ablauf: handshake1 (Zufallswerte austauschen) -> handshake2 (Nachweis) -> verschlüsselte Anfragen (AES-128-CBC).
 */
object Tapo {
    private class Sess(val cookie: String, val key: ByteArray, val iv: ByteArray, var seq: Int, val sig: ByteArray, val at: Long)

    private val sessions = HashMap<String, Sess>()
    private val tpap = HashMap<String, Tpap.Session>()
    private val proto = HashMap<String, Boolean>()  // true = TPAP (Firmware ab 1.4), false = KLAP

    private fun sha1(b: ByteArray) = MessageDigest.getInstance("SHA-1").digest(b)
    private fun sha256(vararg parts: ByteArray): ByteArray {
        val md = MessageDigest.getInstance("SHA-256")
        parts.forEach { md.update(it) }
        return md.digest()
    }

    fun authHash(user: String, pass: String) = sha256(sha1(user.toByteArray()), sha1(pass.toByteArray()))

    private class Resp(val code: Int, val body: ByteArray, val cookie: String?)

    private fun post(ip: String, path: String, body: ByteArray, cookie: String?, timeout: Int): Resp? = try {
        val c = URL("http://$ip$path").openConnection() as HttpURLConnection
        c.connectTimeout = timeout
        c.readTimeout = timeout
        c.requestMethod = "POST"
        c.doOutput = true
        c.setRequestProperty("Content-Type", "application/octet-stream")
        if (cookie != null) c.setRequestProperty("Cookie", cookie)
        try {
            c.outputStream.use { it.write(body) }
            val code = c.responseCode
            val bytes = if (code == 200) c.inputStream.use { s -> ByteArrayOutputStream().also { s.copyTo(it) }.toByteArray() } else ByteArray(0)
            val ck = c.headerFields.entries.firstOrNull { it.key.equals("Set-Cookie", true) }?.value
                ?.firstOrNull { it.contains("TP_SESSIONID") }?.substringBefore(';')
            Resp(code, bytes, ck)
        } finally { c.disconnect() }
    } catch (e: Exception) { null }

    /** Antwortet unter dieser Adresse eine Tapo-Steckdose? (TPAP: discover, KLAP: handshake1 liefert genau 48 Bytes) */
    fun probe(ip: String, timeout: Int = 1200): Boolean {
        if (Tpap.discover(ip, timeout) != null) return true
        val seed = ByteArray(16).also { SecureRandom().nextBytes(it) }
        val r = post(ip, "/app/handshake1", seed, null, timeout) ?: return false
        return r.code == 200 && r.body.size == 48
    }

    private fun login(ip: String, user: String, pass: String): Sess? {
        val auth = authHash(user, pass)
        val local = ByteArray(16).also { SecureRandom().nextBytes(it) }
        val r1 = post(ip, "/app/handshake1", local, null, 3000) ?: return null
        if (r1.code != 200 || r1.body.size != 48) return null
        val remote = r1.body.copyOfRange(0, 16)
        val server = r1.body.copyOfRange(16, 48)
        if (!sha256(local, remote, auth).contentEquals(server)) throw SecurityException("Anmeldung abgelehnt")
        val cookie = r1.cookie ?: return null
        val r2 = post(ip, "/app/handshake2", sha256(remote, local, auth), cookie, 3000) ?: return null
        if (r2.code != 200) return null
        val lh = local + remote + auth
        val ivFull = sha256("iv".toByteArray(), lh)
        return Sess(cookie, sha256("lsk".toByteArray(), lh).copyOf(16), ivFull.copyOf(12),
            ByteBuffer.wrap(ivFull, 28, 4).int, sha256("ldk".toByteArray(), lh).copyOf(28), System.currentTimeMillis())
    }

    private fun ivFor(s: Sess, seq: Int) = IvParameterSpec(s.iv + ByteBuffer.allocate(4).putInt(seq).array())

    private fun send(ip: String, s: Sess, req: JSONObject): JSONObject? {
        s.seq++
        val seq = s.seq
        val enc = Cipher.getInstance("AES/CBC/PKCS5Padding").apply { init(Cipher.ENCRYPT_MODE, SecretKeySpec(s.key, "AES"), ivFor(s, seq)) }
            .doFinal(req.toString().toByteArray())
        val sig = sha256(s.sig, ByteBuffer.allocate(4).putInt(seq).array(), enc)
        val r = post(ip, "/app/request?seq=$seq", sig + enc, s.cookie, 3000) ?: return null
        if (r.code != 200 || r.body.size <= 32) return null
        val dec = Cipher.getInstance("AES/CBC/PKCS5Padding").apply { init(Cipher.DECRYPT_MODE, SecretKeySpec(s.key, "AES"), ivFor(s, seq)) }
            .doFinal(r.body, 32, r.body.size - 32)
        return JSONObject(String(dec))
    }

    /**
     * Eine Anfrage senden (mit Anmeldung, falls nötig). Ergebnis: Antwort-JSON (error_code 0 = ok),
     * null = nicht erreichbar. Wirft SecurityException bei falschen Zugangsdaten.
     */
    @Synchronized
    fun call(ip: String, user: String, pass: String, method: String, params: JSONObject? = null): JSONObject? {
        val req = JSONObject().put("method", method).put("requestTimeMils", System.currentTimeMillis())
        if (params != null) req.put("params", params)
        val key = "$ip|$user|" + pass.hashCode()  // neues Passwort -> neu anmelden
        // Firmware ab 1.4 spricht TPAP (außer „Drittanbieter-Kompatibilität“ ist an), ältere KLAP
        val isTpap = proto[key] ?: (Tpap.discover(ip, 2500) != null).also { proto[key] = it }
        if (isTpap) {
            for (attempt in 0..1) {
                var t = tpap[key]
                if (t == null || System.currentTimeMillis() - t.at > 20 * 3600_000L) {
                    t = try { Tpap.connect(ip, pass) } catch (e: IllegalStateException) { null }
                    if (t == null) { proto.remove(key); return null }
                    tpap[key] = t
                }
                Tpap.send(t, req)?.let { return it }
                tpap.remove(key)
            }
            proto.remove(key)
            return null
        }
        for (attempt in 0..1) {
            var s = sessions[key]
            if (s == null || System.currentTimeMillis() - s.at > 20 * 3600_000L) {
                s = login(ip, user, pass) ?: run { proto.remove(key); return null }
                sessions[key] = s
            }
            val r = runCatching { send(ip, s, req) }.getOrNull()
            if (r != null) return r
            sessions.remove(key)  // Sitzung abgelaufen o.ä. -> einmal neu anmelden
            if (attempt == 1) { proto.remove(key); return null }
        }
        return null
    }

    fun status(d: JSONObject, out: JSONObject): JSONObject {
        val ip = d.optString("ip"); val u = d.optString("user"); val p = d.optString("pass")
        val info = try { call(ip, u, p, "get_device_info") } catch (e: SecurityException) { return out.put("err", "Anmeldung abgelehnt") } ?: return out
        if (info.optInt("error_code", -1) != 0) return out.put("err", "Fehler " + info.optInt("error_code"))
        val r = info.optJSONObject("result") ?: return out
        out.put("ok", true).put("on", if (r.optBoolean("device_on")) 1 else 0)
        runCatching { call(ip, u, p, "get_energy_usage") }.getOrNull()?.optJSONObject("result")?.let {
            if (it.has("current_power")) out.put("w", it.optDouble("current_power") / 1000.0)
        }
        return out
    }

    fun set(d: JSONObject, on: Boolean): Boolean = try {
        call(d.optString("ip"), d.optString("user"), d.optString("pass"), "set_device_info", JSONObject().put("device_on", on))
            ?.optInt("error_code", -1) == 0
    } catch (e: SecurityException) { false }
}
