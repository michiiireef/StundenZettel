package de.frostfutter.app

import org.json.JSONObject
import org.junit.Assert.assertEquals
import org.junit.Assert.assertArrayEquals
import org.junit.Test
import java.io.File

class JebaoTest {
    private val sc = Jebao.parseSchema(JSONObject(File("src/main/assets/jebao/54114ccdac1e41c0bb17e222887c07ba.json").readText()))
    private fun b(vararg x: Int) = ByteArray(x.size) { x[it].toByte() }

    @Test fun discoveryFrame() = assertArrayEquals(b(0, 0, 0, 3, 3, 0, 0, 3), Jebao.frame(0x0003))

    @Test fun loginFrame() = assertArrayEquals(b(0, 0, 0, 3, 7, 0, 0, 8, 0, 2, 0x41, 0x42), Jebao.frame(0x0008, b(0, 2, 0x41, 0x42)))

    @Test fun flow() {
        val p = Jebao.buildControl(sc, JSONObject().put("Flow", 60))
        assertEquals(1 + 8 + 400, p.size)
        assertEquals(1, p[0].toInt())
        assertEquals(1, p[1 + 6].toInt())   // Flag id 8 -> flags[1] bit0, umgedreht Index 6
        assertEquals(60, p[9 + 2].toInt())
    }

    @Test fun switchAndModeAndLinkage() {
        val p = Jebao.buildControl(sc, JSONObject().put("SwitchON", true).put("Mode", 3).put("Linkage", 2))
        assertEquals(0x61, p[1 + 7].toInt() and 0xFF) // ids 0,5,6
        assertEquals(0x61, p[9 + 1].toInt() and 0xFF) // SwitchON bit0, Mode bits 5..6 im Byte 1
        assertEquals(0x01, p[9 + 0].toInt() and 0xFF) // Linkage-Bit 1 springt in Byte 0
    }

    /** echte Aufnahme aus der Jebao-App (SwitchON = true): p0 beginnt 01 | 8 Flag-Bytes …01 | vals 00 01 */
    @Test fun capturedSwitchOn() {
        val p = Jebao.buildControl(sc, JSONObject().put("SwitchON", true))
        val cap = b(1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0)
        assertArrayEquals(cap, p.copyOfRange(0, cap.size))
        val off = Jebao.buildControl(sc, JSONObject().put("SwitchON", false))
        assertEquals(0, off[10].toInt())
    }

    @Test fun roundTrip() {
        val ch = JSONObject().put("SwitchON", true).put("Mode", 2).put("Linkage", 1).put("AutoMode", 4).put("Flow", 42)
        val p = Jebao.buildControl(sc, ch)
        val v = Jebao.decode(sc, p.copyOfRange(9, p.size) + ByteArray(1))
        assertEquals(true, v.getBoolean("SwitchON")); assertEquals(2, v.getInt("Mode")); assertEquals(1, v.getInt("Linkage"))
        assertEquals(4, v.getInt("AutoMode")); assertEquals(42, v.getInt("Flow"))
    }

    /** Wavemaker Pro: Flow hat dort id 4 (nicht 8) – Flag und Wert müssen passen */
    @Test fun proFlow() {
        val pro = Jebao.parseSchema(JSONObject(File("src/main/assets/jebao/50dbc92221fd4d33ae69a1fedd43b555.json").readText()))
        val p = Jebao.buildControl(pro, JSONObject().put("Flow", 79))
        val nf = pro.writable.maxOf { it.id } / 8 + 1
        assertEquals(1 shl 4, p[1 + nf - 1].toInt() and 0xFF)
        assertEquals(79, p[1 + nf + 2].toInt())
        val m = Jebao.buildControl(pro, JSONObject().put("Mode", 6))
        assertEquals(6, m[1 + nf + 1].toInt())
        assertEquals(9, Jebao.UINT_ENUM[pro.pk]!!["Mode"]!!.size)
    }

    /** alle mitgelieferten Modelle lassen sich lesen */
    @Test fun allSchemas() {
        for (f in File("src/main/assets/jebao").listFiles()!!.filter { it.name.endsWith(".json") }) {
            val x = Jebao.parseSchema(JSONObject(f.readText()))
            assertEquals(f.name.removeSuffix(".json"), x.pk)
            Jebao.buildControl(x, JSONObject())
        }
    }

    /** Pumpe zum Testen: meldet vor jeder Antwort eine alte Statusmeldung (0x04), zählt Verbindungen. */
    @Test fun fakePump() {
        val srv = java.net.ServerSocket(0)
        var conns = 0
        val st = ByteArray(401).also { it[2] = 30 }
        Thread {
            while (!srv.isClosed) {
                val c = runCatching { srv.accept() }.getOrNull() ?: break
                conns++
                Thread {
                    c.use { k ->
                        val i = k.getInputStream(); val o = k.getOutputStream()
                        try {
                            while (true) {
                                val m = ByteArray(4); var n = 0; while (n < 4) { val r = i.read(m, n, 4 - n); if (r < 0) throw java.io.EOFException(); n += r }
                                var len = 0; var sh = 0; while (true) { val x = i.read(); len = len or ((x and 0x7F) shl sh); if (x and 0x80 == 0) break; sh += 7 }; val d = ByteArray(len); n = 0; while (n < len) n += i.read(d, n, len - n)
                                val cmd = ((d[1].toInt() and 0xFF) shl 8) or (d[2].toInt() and 0xFF); val pl = d.copyOfRange(3, d.size)
                                fun out(c2: Int, p: ByteArray) { o.write(Jebao.frame(c2, p)); o.flush() }
                                when (cmd) {
                                    0x06 -> out(0x07, b(0, 2, 0x41, 0x42))
                                    0x08 -> out(0x09, b(0))
                                    0x90 -> { out(0x91, b(4) + ByteArray(401)); out(0x91, b(3) + st) }   // alte Meldung zuerst
                                    0x93 -> { val p0 = pl.copyOfRange(4, pl.size); st[2] = p0[1 + 8 + 2]; out(0x94, pl.copyOfRange(0, 4)) }
                                }
                            }
                        } catch (_: Exception) {}
                    }
                }.start()
            }
        }.start()
        Jebao.tcpPort = srv.localPort
        try {
            val r0 = Jebao.read(sc, "127.0.0.1") {}
            assertEquals(30, r0.getJSONObject("v").getInt("Flow"))
            val t = System.currentTimeMillis()
            val w = Jebao.write(sc, "127.0.0.1", JSONObject().put("Flow", 79)) {}
            assertEquals(w.toString(), 0, w.getJSONArray("miss").length())
            assertEquals(79, w.getJSONObject("v").getInt("Flow"))
            assert(System.currentTimeMillis() - t < 1500)
            assertEquals(1, conns)   // Verbindung wurde wiederverwendet
        } finally { Jebao.forget("127.0.0.1"); Jebao.tcpPort = Jebao.TCP_PORT; srv.close() }
    }

    @Test fun decode() {
        val raw = ByteArray(401)
        raw[1] = 0b01100001; raw[0] = 0b00001010  // Bit-Gruppe Big-Endian: Bit 0 in Byte 1
        raw[2] = 55; raw[400] = 0b10000
        val v = Jebao.decode(sc, raw)
        assertEquals(true, v.getBoolean("SwitchON"))
        assertEquals(3, v.getInt("Mode"))
        assertEquals(5, v.getInt("AutoMode"))
        assertEquals(55, v.getInt("Flow"))
        assertEquals(true, v.getBoolean("Fault_Lockedrotor"))
        assertEquals(false, v.getBoolean("Fault_UART"))
    }
}
