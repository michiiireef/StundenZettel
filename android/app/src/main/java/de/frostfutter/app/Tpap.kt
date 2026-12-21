package de.frostfutter.app

import org.json.JSONArray
import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.math.BigInteger
import java.net.HttpURLConnection
import java.net.URL
import java.nio.ByteBuffer
import java.security.MessageDigest
import java.security.SecureRandom
import javax.crypto.Cipher
import javax.crypto.Mac
import javax.crypto.SecretKeyFactory
import javax.crypto.spec.PBEKeySpec
import javax.crypto.spec.SecretKeySpec

/**
 * TPAP: das Protokoll der Tapo-Geräte ab Firmware 1.4 (wenn „Drittanbieter-Kompatibilität“ aus ist).
 * Anmeldung per SPAKE2+ (RFC 9383, P-256, SHA-256) mit dem Passwort des TP-Link-Kontos,
 * danach AES-128-CCM. Nachgebaut nach der freien Bibliothek „tapo“ (MIT-Lizenz).
 */
object Tpap {
    // ---------------------------------------------------------------- P-256
    private val P = BigInteger("FFFFFFFF00000001000000000000000000000000FFFFFFFFFFFFFFFFFFFFFFFF", 16)
    private val A = P - BigInteger.valueOf(3)
    val N = BigInteger("FFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551", 16)
    private val TWO = BigInteger.valueOf(2)
    private val THREE = BigInteger.valueOf(3)

    data class Pt(val x: BigInteger, val y: BigInteger)

    val G = Pt(BigInteger("6B17D1F2E12C4247F8BCE6E563A440F277037D812DEB33A0F4A13945D898C296", 16),
        BigInteger("4FE342E2FE1A7F9B8EE7EB4A7C0F9E162BCE33576B315ECECBB6406837BF51F5", 16))
    // Die Punkte M und N aus RFC 9383 (unkomprimiert)
    val M = dec(hex("04886e2f97ace46e55ba9dd7242579f2993b64e16ef3dcab95afd497333d8fa12f5ff355163e43ce224e0b0e65ff02ac8e5c7be09419c785e0ca547d55a12e2d20"))!!
    val NP = dec(hex("04d8bbd6c639c62937b04d997f38c3770719c629d7014d49a24b4f98baa1292b4907d60aa6bfade45008a636337f5168c64d9bd36034808cd564490b1e656edbe7"))!!

    fun hex(s: String) = ByteArray(s.length / 2) { s.substring(it * 2, it * 2 + 2).toInt(16).toByte() }

    private fun add(p: Pt?, q: Pt?): Pt? {
        if (p == null) return q
        if (q == null) return p
        if (p.x == q.x && (p.y + q.y).mod(P).signum() == 0) return null
        val m = if (p == q) (THREE * p.x * p.x + A).multiply((TWO * p.y).modInverse(P)).mod(P)
                else (q.y - p.y).multiply((q.x - p.x).mod(P).modInverse(P)).mod(P)
        val x = (m * m - p.x - q.x).mod(P)
        return Pt(x, (m * (p.x - x) - p.y).mod(P))
    }
    private fun neg(p: Pt) = Pt(p.x, p.y.negate().mod(P))
    fun mul(p: Pt, k0: BigInteger): Pt? {
        val k = k0.mod(N)
        var r: Pt? = null
        for (i in k.bitLength() - 1 downTo 0) {
            r = add(r, r)
            if (k.testBit(i)) r = add(r, p)
        }
        return r
    }
    private fun be32(v: BigInteger): ByteArray {
        val b = v.toByteArray()
        return when {
            b.size == 32 -> b
            b.size > 32 -> b.copyOfRange(b.size - 32, b.size)
            else -> ByteArray(32 - b.size) + b
        }
    }
    fun enc(p: Pt) = byteArrayOf(4) + be32(p.x) + be32(p.y)
    fun dec(b: ByteArray): Pt? {
        if (b.size != 65 || b[0] != 4.toByte()) return null
        val p = Pt(BigInteger(1, b.copyOfRange(1, 33)), BigInteger(1, b.copyOfRange(33, 65)))
        // liegt der Punkt auf der Kurve?
        val b0 = BigInteger("5AC635D8AA3A93E7B3EBBD55769886BC651D06B0CC53B0F63BCE3C3E27D2604B", 16)
        return if ((p.y * p.y - (p.x * p.x * p.x + A * p.x + b0)).mod(P).signum() == 0) p else null
    }

    // ---------------------------------------------------------------- Hilfsfunktionen
    fun sha256(vararg parts: ByteArray): ByteArray = MessageDigest.getInstance("SHA-256").run { parts.forEach { update(it) }; digest() }
    fun hmac(key: ByteArray, data: ByteArray): ByteArray = Mac.getInstance("HmacSHA256").run { init(SecretKeySpec(key, "HmacSHA256")); doFinal(data) }
    fun hkdf(ikm: ByteArray, salt: ByteArray?, info: ByteArray, len: Int): ByteArray {
        val prk = hmac(if (salt == null || salt.isEmpty()) ByteArray(32) else salt, ikm)
        val out = ByteArrayOutputStream()
        var t = ByteArray(0)
        var i = 1
        while (out.size() < len) { t = hmac(prk, t + info + byteArrayOf(i.toByte())); out.write(t); i++ }
        return out.toByteArray().copyOf(len)
    }
    private fun lp(b: ByteArray) = ByteBuffer.allocate(8).order(java.nio.ByteOrder.LITTLE_ENDIAN).putLong(b.size.toLong()).array() + b
    private fun hexLower(b: ByteArray) = b.joinToString("") { "%02x".format(it) }
    private fun b64(b: ByteArray) = java.util.Base64.getEncoder().encodeToString(b)
    private fun d64(s: String) = java.util.Base64.getMimeDecoder().decode(s)

    class Proof(val share: ByteArray, val confirm: ByteArray, val sharedKey: ByteArray, val devConfirmKey: ByteArray)

    /** SPAKE2+ Beweis (Client-Seite). Öffentlich für den Test mit den Werten aus RFC 9383. */
    fun proveWith(w0: BigInteger, w1: BigInteger, x: BigInteger, context: ByteArray, idP: ByteArray, idV: ByteArray, devShare: ByteArray): Proof? {
        val Y = dec(devShare) ?: return null
        val X = add(mul(G, x), mul(M, w0)) ?: return null
        val yn = add(Y, mul(NP, w0)?.let { neg(it) }) ?: return null
        val Z = mul(yn, x) ?: return null
        val V = mul(yn, w1) ?: return null
        val tt = listOf(context, idP, idV, enc(M), enc(NP), enc(X), enc(Y), enc(Z), enc(V), be32(w0)).fold(ByteArray(0)) { a, b -> a + lp(b) }
        val k = sha256(tt)
        val conf = hkdf(k, null, "ConfirmationKeys".toByteArray(), 64)
        return Proof(enc(X), hmac(conf.copyOf(32), enc(Y)), hkdf(k, null, "SharedKey".toByteArray(), 32), conf.copyOfRange(32, 64))
    }

    fun w0w1(credential: String, salt: ByteArray, iterations: Int): Pair<BigInteger, BigInteger> {
        val k = SecretKeyFactory.getInstance("PBKDF2WithHmacSHA256")
            .generateSecret(PBEKeySpec(credential.toCharArray(), salt, iterations, 640)).encoded
        return BigInteger(1, k.copyOf(40)).mod(N) to BigInteger(1, k.copyOfRange(40, 80)).mod(N)
    }

    // ---------------------------------------------------------------- AES-128-CCM (Nonce 12, Tag 16)
    private fun aes(key: ByteArray) = Cipher.getInstance("AES/ECB/NoPadding").apply { init(Cipher.ENCRYPT_MODE, SecretKeySpec(key, "AES")) }
    private fun ccmCore(key: ByteArray, nonce: ByteArray, data: ByteArray, encrypt: Boolean, tagIn: ByteArray?): Pair<ByteArray, ByteArray> {
        val c = aes(key)
        fun ctr(i: Int) = byteArrayOf(2) + nonce + byteArrayOf((i shr 16).toByte(), (i shr 8).toByte(), i.toByte())
        val out = ByteArray(data.size)
        var i = 0
        while (i < data.size) {
            val s = c.doFinal(ctr(i / 16 + 1))
            for (j in 0 until minOf(16, data.size - i)) out[i + j] = (data[i + j].toInt() xor s[j].toInt()).toByte()
            i += 16
        }
        val plain = if (encrypt) data else out
        // CBC-MAC über B0 und den Klartext
        var mac = c.doFinal(byteArrayOf(0x3A) + nonce + byteArrayOf((plain.size shr 16).toByte(), (plain.size shr 8).toByte(), plain.size.toByte()))
        i = 0
        while (i < plain.size) {
            val blk = ByteArray(16)
            System.arraycopy(plain, i, blk, 0, minOf(16, plain.size - i))
            for (j in 0 until 16) blk[j] = (blk[j].toInt() xor mac[j].toInt()).toByte()
            mac = c.doFinal(blk)
            i += 16
        }
        val s0 = c.doFinal(ctr(0))
        val tag = ByteArray(16) { (mac[it].toInt() xor s0[it].toInt()).toByte() }
        if (tagIn != null && !MessageDigest.isEqual(tag, tagIn)) throw SecurityException("CCM-Prüfsumme falsch")
        return out to tag
    }
    fun ccmEncrypt(key: ByteArray, nonce: ByteArray, plain: ByteArray): ByteArray = ccmCore(key, nonce, plain, true, null).let { it.first + it.second }
    fun ccmDecrypt(key: ByteArray, nonce: ByteArray, blob: ByteArray): ByteArray =
        ccmCore(key, nonce, blob.copyOf(blob.size - 16), false, blob.copyOfRange(blob.size - 16, blob.size)).first

    // ---------------------------------------------------------------- HTTP
    private class Resp(val code: Int, val body: ByteArray)
    private fun post(url: String, body: ByteArray, ct: String, timeout: Int): Resp? = try {
        val c = URL(url).openConnection() as HttpURLConnection
        c.connectTimeout = timeout; c.readTimeout = timeout
        c.requestMethod = "POST"; c.doOutput = true
        c.setRequestProperty("Content-Type", ct)
        try {
            c.outputStream.use { it.write(body) }
            val code = c.responseCode
            val s = if (code < 400) c.inputStream else c.errorStream
            Resp(code, s?.use { st -> ByteArrayOutputStream().also { st.copyTo(it) }.toByteArray() } ?: ByteArray(0))
        } finally { c.disconnect() }
    } catch (e: Exception) { null }

    private fun login(ip: String, params: JSONObject, timeout: Int = 4000): JSONObject? {
        val r = post("http://$ip/", JSONObject().put("method", "login").put("params", params).toString().toByteArray(), "application/json", timeout) ?: return null
        if (r.code != 200) return null
        return runCatching { JSONObject(String(r.body)) }.getOrNull()
    }

    /** Spricht das Gerät TPAP? Liefert die Antwort auf „discover“ (mit result.tpap) oder null. */
    fun discover(ip: String, timeout: Int = 1500): JSONObject? =
        login(ip, JSONObject().put("sub_method", "discover"), timeout)?.takeIf { it.optInt("error_code", -1) == 0 && it.optJSONObject("result")?.optJSONObject("tpap") != null }

    class Session(val base: String, val stok: String, val key: ByteArray, val nonce: ByteArray, var seq: Int, val at: Long)

    /** Anmelden. Wirft SecurityException bei falschem Passwort. null = nicht erreichbar / anderes Protokoll. */
    fun connect(ip: String, pass: String): Session? {
        val info = discover(ip, 3000)?.getJSONObject("result")?.getJSONObject("tpap") ?: return null
        val port = info.optInt("port", 80)
        if (info.optInt("tls", 0) != 0) throw IllegalStateException("TPAP über TLS wird nicht unterstützt")
        val base = if (ip.contains(':') || port == 80) ip else "$ip:$port"
        val ur = ByteArray(32).also { SecureRandom().nextBytes(it) }
        val reg = login(base, JSONObject().put("sub_method", "pake_register").put("username", hexLower(MessageDigest.getInstance("MD5").digest("admin".toByteArray())))
            .put("user_random", b64(ur)).put("cipher_suites", JSONArray().put(1)).put("encryption", JSONArray().put("aes_128_ccm"))
            .put("passcode_type", "userpw")) ?: return null
        if (reg.optInt("error_code", -1) != 0) throw SecurityException("Anmeldung abgelehnt (" + reg.optInt("error_code") + ")")
        val r = reg.getJSONObject("result")
        val ec = r.optJSONObject("extra_crypt")
        val credential = when (ec?.optJSONObject("params")?.optInt("passwd_id", -1)) {
            2 -> hexLower(MessageDigest.getInstance("SHA-1").digest(pass.toByteArray()))
            4 -> pass
            else -> throw IllegalStateException("Unbekannte Passwort-Art: $ec")
        }
        val iters = r.getInt("iterations").coerceIn(1, 100_000)
        val (w0, w1) = w0w1(credential, d64(r.getString("dev_salt")), iters)
        val x = BigInteger(256, SecureRandom()).mod(N - BigInteger.ONE) + BigInteger.ONE
        val ctx = sha256("PAKE V1".toByteArray(), ur, d64(r.getString("dev_random")))
        val pf = proveWith(w0, w1, x, ctx, ByteArray(0), ByteArray(0), d64(r.getString("dev_share"))) ?: return null
        val sh = login(base, JSONObject().put("sub_method", "pake_share").put("user_share", b64(pf.share)).put("user_confirm", b64(pf.confirm))) ?: return null
        if (sh.optInt("error_code", -1) != 0) throw SecurityException("Anmeldung abgelehnt")
        val sr = sh.getJSONObject("result")
        if (!MessageDigest.isEqual(hmac(pf.devConfirmKey, pf.share), d64(sr.getString("dev_confirm")))) throw SecurityException("Gerät nicht bestätigt")
        return Session(base, sr.getString("stok"), hkdf(pf.sharedKey, "tp-kdf-salt-aes128-key".toByteArray(), "tp-kdf-info-aes128-key".toByteArray(), 16),
            hkdf(pf.sharedKey, "tp-kdf-salt-aes128-iv".toByteArray(), "tp-kdf-info-aes128-iv".toByteArray(), 12), sr.optInt("start_seq", 0), System.currentTimeMillis())
    }

    /** Verschlüsselte Anfrage. null = Sitzung ungültig oder nicht erreichbar. */
    fun send(s: Session, req: JSONObject): JSONObject? {
        val seq = s.seq++
        val sb = ByteBuffer.allocate(4).putInt(seq).array()
        val nonce = s.nonce.copyOf(8) + sb
        val r = post("http://${s.base}/stok=${s.stok}/ds", sb + ccmEncrypt(s.key, nonce, req.toString().toByteArray()), "application/octet-stream", 4000) ?: return null
        if (r.code != 200 || r.body.size < 20 || !r.body.copyOf(4).contentEquals(sb)) return null
        return runCatching { JSONObject(String(ccmDecrypt(s.key, nonce, r.body.copyOfRange(4, r.body.size)))) }.getOrNull()
    }
}
