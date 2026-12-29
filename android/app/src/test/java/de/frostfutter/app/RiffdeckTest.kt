package de.frostfutter.app

import org.json.JSONArray
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class RiffdeckTest {
    @Test fun address() {
        assertEquals("http://192.168.178.50:8080", Riffdeck.base(" 192.168.178.50 "))
        assertEquals("http://pi.x.ts.net:8080", Riffdeck.base("http://pi.x.ts.net:8080/#reef"))
        assertEquals("https://pi.x.ts.net", Riffdeck.base("https://pi.x.ts.net/"))
        assertNull(Riffdeck.base("ftp://x"))
        assertNull(Riffdeck.base(""))
    }

    @Test fun devicesForRiffdeck() {
        val saved = JSONArray("""[{"url":"http://192.168.1.2","kind":"ff"},{"url":"http://192.168.1.3","kind":"web"},{"url":"http://192.168.1.4","kind":"web"},
            {"url":"plug://192.168.1.5/1","kind":"plug","ip":"192.168.1.5","type":1},{"url":"plug://192.168.1.6/1","kind":"plug","ip":"192.168.1.6","type":3},
            {"url":"http://192.168.1.9","kind":"ff"}]""")
        val known = JSONArray("""[{"url":"http://192.168.1.3","kind":"reefmanager"},{"url":"http://192.168.1.4","kind":"web"}]""")
        val aq = setOf("http://192.168.1.2", "http://192.168.1.3", "http://192.168.1.4", "plug://192.168.1.5/1", "plug://192.168.1.6/1")
        val d = Riffdeck.devices(saved, aq, known)
        assertEquals("[\"192.168.1.2\",\"192.168.1.3\"]", d.getJSONArray("reef").toString())
        assertEquals("[\"192.168.1.5\"]", d.getJSONArray("shelly").toString())
    }
}
