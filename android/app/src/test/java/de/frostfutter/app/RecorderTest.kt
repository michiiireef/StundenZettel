package de.frostfutter.app

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.net.ServerSocket
import kotlin.concurrent.thread

class RecorderTest {
    @Test
    fun berichtMitDatenadressen() {
        val pages = mapOf(
            "/" to "<html><script src=\"/app.js\"></script></html>",
            "/app.js" to "fetch('/api/led/live').then(r=>r.json()); fetch('/api/wifi/save',{method:'POST'})",
            "/api/led/live" to "{\"ch\":[100,20,5]}")
        val hits = java.util.Collections.synchronizedList(ArrayList<String>())
        val ss = ServerSocket(0)
        val t = thread(isDaemon = true) {
            while (!ss.isClosed) {
                val c = runCatching { ss.accept() }.getOrNull() ?: break
                runCatching {
                    val path = (c.getInputStream().bufferedReader().readLine() ?: "").split(" ").getOrNull(1) ?: ""
                    hits.add(path)
                    val body = pages[path]
                    val head = if (body != null) "HTTP/1.1 200 OK" else "HTTP/1.1 404 Not Found"
                    val b = body ?: ""
                    c.getOutputStream().write("$head\r\nContent-Length: ${b.toByteArray().size}\r\nConnection: close\r\n\r\n$b".toByteArray())
                    c.getOutputStream().flush()
                }
                c.close()
            }
        }
        try {
            val base = "http://127.0.0.1:${ss.localPort}"
            val r = Recorder.report(base, listOf("GET $base/api/led/live", "GET $base/app.js"))
            assertTrue(r, r.contains("{\"ch\":[100,20,5]}"))
            assertTrue(r.contains("fetch('/api/led/live')"))
            assertTrue(r.contains("/api/wifi/save (übersprungen)"))
            assertFalse(hits.contains("/api/wifi/save"))
        } finally { ss.close(); t.join(1000) }
    }
}
