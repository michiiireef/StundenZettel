package de.frostfutter.app

import org.json.JSONObject
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Test
import java.math.BigInteger

class TpapTest {
    private fun h(s: String) = Tpap.hex(s)
    private fun hx(b: ByteArray) = b.joinToString("") { "%02x".format(it) }

    /** SPAKE2+ mit den Testwerten aus RFC 9383 (P-256, SHA-256). */
    @Test
    fun rfc9383() {
        val n = BigInteger("ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551", 16)
        val p = Tpap.proveWith(
            BigInteger("bb8e1bbcf3c48f62c08db243652ae55d3e5586053fca77102994f23ad95491b3", 16).mod(n),
            BigInteger("7e945f34d78785b8a3ef44d0df5a1a97d6b3b460409a345ca7830387a74b1dba", 16).mod(n),
            BigInteger("d1232c8e8693d02368976c174e2088851b8365d0d79a9eee709c6a05a2fad539", 16).mod(n),
            "SPAKE2+-P256-SHA256-HKDF-SHA256-HMAC-SHA256 Test Vectors".toByteArray(), "client".toByteArray(), "server".toByteArray(),
            h("04c0f65da0d11927bdf5d560c69e1d7d939a05b0e88291887d679fcadea75810fb5cc1ca7494db39e82ff2f50665255d76173e09986ab46742c798a9a68437b048"))!!
        assertEquals("04ef3bd051bf78a2234ec0df197f7828060fe9856503579bb1733009042c15c0c1de127727f418b5966afadfdd95a6e4591d171056b333dab97a79c7193e341727", hx(p.share))
        assertEquals("926cc713504b9b4d76c9162ded04b5493e89109f6d89462cd33adc46fda27527", hx(p.confirm))
        assertEquals("0c5f8ccd1413423a54f6c1fb26ff01534a87f893779c6e68666d772bfd91f3e7", hx(p.sharedKey))
        assertEquals("ccd53c7c1fa37b64a462b40db8be101cedcf838950162902054e644b400f1680", hx(p.devConfirmKey))
    }

    /** AES-CCM gegen den Testvektor aus RFC 3610 ist hier nicht passend (8-Byte-Tag), daher Hin und Zurück. */
    @Test
    fun ccmHinUndZurueck() {
        val k = ByteArray(16) { it.toByte() }; val nn = ByteArray(12) { (it + 1).toByte() }
        val plain = "{\"method\":\"get_device_info\"}".toByteArray()
        val blob = Tpap.ccmEncrypt(k, nn, plain)
        assertEquals(plain.size + 16, blob.size)
        assertEquals(String(plain), String(Tpap.ccmDecrypt(k, nn, blob)))
    }

    /** Nur mit nachgebauter Steckdose: TPAP_TEST=127.0.0.1:18091 (Passwort Geheim!42). */
    @Test
    fun nachgebauteSteckdose() {
        val ip = System.getenv("TPAP_TEST"); assumeTrue(ip != null)
        val d = JSONObject().put("type", 3).put("ip", ip).put("user", "").put("pass", "Geheim!42")
        assertTrue(Tapo.probe(ip!!))
        assertTrue(Tapo.set(d, true))
        assertEquals(1, Tapo.status(d, JSONObject()).getInt("on"))
        assertTrue(Tapo.set(d, false))
        assertEquals(0, Tapo.status(d, JSONObject()).getInt("on"))
        val bad = JSONObject(d.toString()).put("pass", "falsch")
        assertEquals("Anmeldung abgelehnt", Tapo.status(bad, JSONObject()).optString("err"))
    }
}
