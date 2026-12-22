package de.frostfutter.app

import org.eclipse.paho.client.mqttv3.MqttClient
import org.eclipse.paho.client.mqttv3.MqttConnectOptions
import org.eclipse.paho.client.mqttv3.persist.MemoryPersistence
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Before
import org.junit.Test
import java.net.Socket

/** Fernzugriff gegen einen lokalen MQTT-Server (mosquitto auf 127.0.0.1:1883); ohne Server übersprungen. */
class CloudTest {
    private var dev: MqttClient? = null
    private val id = "mg-0a1b2c3d"
    private val seen = mutableListOf<String>()

    private fun brokerUp() = runCatching { Socket("127.0.0.1", 1883).use { true } }.getOrDefault(false)

    /** Gerät wie in cloud.h: Anfrage zerlegen, Antwort an rf/<id>/res/<app> */
    private fun startDevice(online: Boolean = true) {
        val c = MqttClient("tcp://127.0.0.1:1883", id, MemoryPersistence())
        val o = MqttConnectOptions().apply { isCleanSession = true; setWill("rf/$id/on", "0".toByteArray(), 1, true) }
        c.connect(o)
        c.subscribe("rf/$id/req", 0) { _, m ->
            val s = String(m.payload, Charsets.UTF_8)
            val f = s.split('\n', limit = 6)
            seen += "${f[2]} ${f[3]} ${f[4]} ${f[5]}"
            val body = when {
                !f[3].startsWith("/api/") || f[3].startsWith("/api/cloud") -> null
                f[3] == "/api/status" -> """{"type":"messgeraet","fw":"1.12.0","tests":[{"name":"KH","wert":7.45}],"cloud":{"id":"$id"}}"""
                f[3] == "/api/befehl" -> "OK"
                else -> "{}"
            }
            val code = if (body == null) 403 else 200
            // nicht im Empfangs-Thread senden (Paho blockiert sonst)
            Thread { c.publish("rf/$id/res/${f[1]}", "${f[0]}\n$code\n${body ?: ""}".toByteArray(), 0, false) }.start()
        }
        c.publish("rf/$id/on", (if (online) "1" else "0").toByteArray(), 1, true)
        dev = c
    }

    @Before fun setUp() {
        assumeTrue("kein MQTT-Server auf 127.0.0.1:1883", brokerUp())
        Cloud.disconnect()
        Cloud.testCfg = Cloud.Cfg(true, "127.0.0.1", 1883, "", "", "apptest01")
        Cloud.testIds.clear()
    }

    @After fun tearDown() {
        runCatching { dev?.publish("rf/$id/on", "0".toByteArray(), 1, true); dev?.disconnect(); dev?.close() }
        Cloud.disconnect(); Cloud.testCfg = null
    }

    @Test fun anfrageUndAntwort() {
        startDevice()
        val r = Cloud.request(id, "GET", "/api/status", null, null, 5000)
        assertNotNull(r); assertEquals(200, r!!.code)
        assertTrue(r.body.contains("\"KH\""))
        val p = Cloud.request(id, "POST", "/api/befehl", "cmd=test&id=0&w=0", "application/x-www-form-urlencoded", 5000)
        assertEquals("OK", p!!.body)
        assertTrue(seen.contains("POST /api/befehl application/x-www-form-urlencoded cmd=test&id=0&w=0"))
        assertEquals(403, Cloud.request(id, "POST", "/api/cloud", "host=x", null, 5000)!!.code)
        // Inhalt mit Zeilenumbrüchen und Umlauten bleibt ganz
        Cloud.request(id, "POST", "/api/cmd", "{\"a\":\"ä\nb\"}", "application/json", 5000)
        assertTrue(seen.last().endsWith("{\"a\":\"ä\nb\"}"))
    }

    @Test fun netNimmtCloudWennLokalNichtGeht() {
        startDevice()
        Cloud.remember("http://10.255.255.1", id)                // lokal nicht erreichbar
        val t0 = System.currentTimeMillis()
        val s = Net.meter("http://10.255.255.1", 4000)
        assertNotNull("fehler=${Cloud.lastError} online=${Cloud.online} via=${Net.viaCloud} id=${Cloud.idFor("http://10.255.255.1")}", s); assertEquals("1.12.0", s!!.optString("fw"))
        assertEquals(true, Net.viaCloud["http://10.255.255.1"])
        assertTrue("zu langsam: ${System.currentTimeMillis() - t0} ms", System.currentTimeMillis() - t0 < 8000)
        val (code, txt) = Net.postForm("http://10.255.255.1", "/api/befehl", mapOf("cmd" to "stopp", "id" to "0", "w" to "0"))
        assertEquals(200, code); assertEquals("OK", txt)
    }

    @Test fun geraetOfflineAntwortetSchnellNull() {
        startDevice(online = false)
        Thread.sleep(300)
        assertTrue(Cloud.connect())
        Thread.sleep(500)                                         // gespeicherte "0" kommt an
        val t0 = System.currentTimeMillis()
        assertNull(Cloud.request(id, "GET", "/api/status", null, null, 5000))
        assertTrue(System.currentTimeMillis() - t0 < 1000)
    }

    @Test fun falscherServer() {
        Cloud.testCfg = Cloud.Cfg(true, "127.0.0.1", 1, "", "", "apptest01")
        assertEquals(false, Cloud.connect(3000))
        assertTrue(Cloud.lastError.isNotEmpty())
    }
}
