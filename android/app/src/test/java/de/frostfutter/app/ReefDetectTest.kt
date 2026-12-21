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
}
