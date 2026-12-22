package de.frostfutter.app

import org.junit.Assert.assertEquals
import org.junit.Test
import java.net.ServerSocket
import kotlin.concurrent.thread

/** Erkennung von ReefManager-Geräten ohne KH-/Temperatur-Schnittstelle (z.B. FlowManager, LED). */
class ReefDetectTest {
    /** Mini-Webserver: "/" liefert page, weitere Pfade aus extra, alles andere 404. */
    private fun serve(page: String, extra: Map<String, String> = emptyMap(), block: (String) -> Unit) {
        val ss = ServerSocket(0)
        val t = thread(isDaemon = true) {
            while (!ss.isClosed) {
                val c = runCatching { ss.accept() }.getOrNull() ?: break
                runCatching {
                    val line = c.getInputStream().bufferedReader().readLine() ?: ""
                    val path = line.split(" ").getOrNull(1)
                    val found = if (path == "/") page else extra[path]
                    val body = found ?: ""
                    val head = if (found != null) "HTTP/1.1 200 OK" else "HTTP/1.1 404 Not Found"
                    c.getOutputStream().write("$head\r\nContent-Length: ${body.toByteArray().size}\r\nConnection: close\r\n\r\n$body".toByteArray())
                    c.getOutputStream().flush()
                }
                c.close()
            }
        }
        try { block("http://127.0.0.1:${ss.localPort}") } finally { ss.close(); t.join(1000) }
    }

    @Test fun flowManagerPage() = serve("<html><title>FlowManager</title></html>") {
        assertEquals("reefmanager", Reef.read("Flow", it).optString("kind"))
    }

    @Test fun otherPage() = serve("<html><title>Tasmota</title></html>") {
        assertEquals("web", Reef.read("Steckdose", it).optString("kind"))
    }

    @Test fun ledSpektrum() = serve("<html>LED</html>", mapOf("/api/leds/status" to
        "{\"mode\":\"schedule\",\"leds\":[{\"name\":\"Royal Blue\",\"color\":\"#0000FF\",\"brightness\":50.13,\"peaks\":[{\"nm\":460,\"fwhm\":25,\"rel\":1}]}," +
        "{\"name\":\"White\",\"color\":\"#FFFFFF\",\"brightness\":0,\"peaks\":[{\"nm\":590,\"fwhm\":135,\"rel\":0.6}]}],\"power\":[{\"currentPowerW\":112.79}]}")) {
        val r = Reef.read("LED", it)
        assertEquals("reefmanager", r.optString("kind"))
        val led = r.getJSONObject("led")
        assertEquals(2, led.getJSONArray("ch").length())
        assertEquals(1, led.getJSONArray("pk").length())  // Kanal mit 0 % liefert keine Spitze
        assertEquals(112.8, led.getDouble("w"), 0.01)
        assertEquals("25 %", r.getJSONArray("items").getJSONObject(0).getString("v"))
    }

    /** Beim Dimmen: Kanäle melden 0 %, es fließt aber Strom -> nicht "aus" */
    @Test fun ledGedimmt() = serve("<html>LED</html>", mapOf("/api/leds/status" to
        "{\"mode\":\"schedule\",\"leds\":[{\"name\":\"Royal Blue\",\"brightness\":0,\"peaks\":[]}],\"power\":[{\"currentPowerW\":9.6,\"utilization\":4}]}")) {
        assertEquals("4,0 %", Reef.read("LED", it).getJSONArray("items").getJSONObject(0).getString("v"))
    }

    @Test fun ledAus() = serve("<html>LED</html>", mapOf("/api/leds/status" to
        "{\"mode\":\"schedule\",\"leds\":[{\"name\":\"Royal Blue\",\"brightness\":0,\"peaks\":[]}],\"power\":[{\"currentPowerW\":0}]}")) {
        assertEquals("aus", Reef.read("LED", it).getJSONArray("items").getJSONObject(0).getString("v"))
    }

    /** Verlauf: nur letzte 7 Tage, ungültige Punkte raus, sortiert, letzter Punkt immer dabei */
    @Test fun verlauf() {
        val a = org.json.JSONArray()
        for (k in 0 until 1000) a.put(org.json.JSONObject().put("t", 1_700_000_000L + k * 3600L).put("v", 7.0 + k % 5 / 10.0))
        a.put(org.json.JSONObject().put("t", 0).put("v", 7.0)); a.put(org.json.JSONObject().put("t", 1_700_000_000L).put("v", 0))
        val s = Reef.series(a, "v")
        assert(s.length() in 160..242)
        val last = s.getJSONArray(s.length() - 1)
        assertEquals(1_700_000_000L + 999 * 3600L, last.getLong(0))
        assert(s.getJSONArray(0).getLong(0) >= last.getLong(0) - 7 * 86400L)
    }

    /** Temperatur-/pH-Verlauf des ReefManagers: 8-Byte-Datensätze, Little-Endian */
    @Test fun binVerlauf() {
        val bb = java.nio.ByteBuffer.allocate(8 * 3).order(java.nio.ByteOrder.LITTLE_ENDIAN)
        bb.putInt(1_700_000_000).putShort(812).putShort(2540.toShort())
        bb.putInt(1_700_000_600).putShort(0).putShort(0x8000.toShort())      // ungültig
        bb.putInt(1_700_001_200).putShort(815).putShort(2552.toShort())
        val t = Reef.binSeries(bb.array(), 6) { it != 0 && it != 0x8000 }
        assertEquals(2, t.length())
        assertEquals(25.52, t.getJSONArray(1).getDouble(1), 0.001)
        val p = Reef.binSeries(bb.array(), 4) { it in 1..1400 }
        assertEquals(8.12, p.getJSONArray(0).getDouble(1), 0.001)
        assertEquals(0, Reef.binSeries(ByteArray(5), 6) { true }.length())
    }

    @Test fun messgeraet() {
        val st = """{"status":"KH = 7.42 dKH","fehler":"","laeuft":false,"tests":[{"name":"KH","einheit":"dKH","ok":true,"wert":7.416,"zeit":1797897750},{"name":"Ca","einheit":"mg/l","ok":false,"wert":0.0,"zeit":0},{"name":"Mg","einheit":"mg/l","ok":false,"wert":0.0,"zeit":0}],"pumpen":[{"name":"HCl","kal":true,"da":true,"reagenz":true,"rest":16.0,"gr":120,"leer":false}],"fw":"1.6.0","type":"messgeraet","abfall":700.0,"abfallMax":750,"testAbfall":65,"warn":20,"min":12}"""
        serve("<html>KH</html>", mapOf("/api/status" to st)) { url ->
            val r = Reef.read("Mess", url)
            assertEquals("messgeraet", r.optString("kind"))
            val it = r.getJSONArray("items")
            assertEquals("7,42 dKH", it.getJSONObject(0).optString("v"))
            assertEquals(1797897750L, it.getJSONObject(0).optLong("ts"))
            assertEquals("– mg/l", it.getJSONObject(1).optString("v"))
            assertEquals(false, it.getJSONObject(1).has("n"))
            assertEquals("HCl niedrig (13 %) · Abfall voll", r.optString("alert"))
        }
    }
}
