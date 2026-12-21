package de.frostfutter.app

import org.json.JSONObject
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Test

/**
 * Läuft nur, wenn eine nachgebaute Tapo-Steckdose bereitsteht:
 * TAPO_TEST=127.0.0.1:18090 (Konto me@example.com / geheim123), sonst übersprungen.
 */
class TapoTest {
    private val ip: String? = System.getenv("TAPO_TEST")

    @Test
    fun schaltenUndLesen() {
        assumeTrue(ip != null)
        val d = JSONObject().put("type", 3).put("ip", ip).put("user", "me@example.com").put("pass", "geheim123")
        assertTrue(Tapo.probe(ip!!))
        assertTrue(Tapo.set(d, true))
        val s = Tapo.status(d, JSONObject().put("ok", false).put("on", -1))
        assertEquals(1, s.getInt("on"))
        assertEquals(23.45, s.getDouble("w"), 0.001)
        assertTrue(Tapo.set(d, false))
        assertEquals(0, Tapo.status(d, JSONObject()).getInt("on"))
    }

    @Test
    fun falschesPasswort() {
        assumeTrue(ip != null)
        val d = JSONObject().put("type", 3).put("ip", ip).put("user", "me@example.com").put("pass", "falsch")
        assertEquals("Anmeldung abgelehnt", Tapo.status(d, JSONObject()).optString("err"))
    }
}
