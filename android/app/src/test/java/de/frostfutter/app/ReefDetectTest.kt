package de.frostfutter.app

import org.junit.Assert.assertEquals
import org.junit.Test
import java.net.ServerSocket
import kotlin.concurrent.thread

/** Erkennung von ReefManager-Geräten ohne KH-/Temperatur-Schnittstelle (z.B. FlowManager, LED). */
class ReefDetectTest {
    /** Mini-Webserver: "/" liefert page, alles andere 404. */
    private fun serve(page: String, block: (String) -> Unit) {
        val ss = ServerSocket(0)
        val t = thread(isDaemon = true) {
            while (!ss.isClosed) {
                val c = runCatching { ss.accept() }.getOrNull() ?: break
                runCatching {
                    val line = c.getInputStream().bufferedReader().readLine() ?: ""
                    val root = line.split(" ").getOrNull(1) == "/"
                    val body = if (root) page else ""
                    val head = if (root) "HTTP/1.1 200 OK" else "HTTP/1.1 404 Not Found"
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
}
