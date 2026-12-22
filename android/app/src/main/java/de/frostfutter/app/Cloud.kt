package de.frostfutter.app

import android.content.Context
import android.net.ConnectivityManager
import android.net.NetworkCapabilities
import org.eclipse.paho.client.mqttv3.IMqttDeliveryToken
import org.eclipse.paho.client.mqttv3.MqttAsyncClient
import org.eclipse.paho.client.mqttv3.MqttCallback
import org.eclipse.paho.client.mqttv3.MqttConnectOptions
import org.eclipse.paho.client.mqttv3.MqttMessage
import org.eclipse.paho.client.mqttv3.persist.MemoryPersistence
import org.json.JSONObject
import java.util.concurrent.CompletableFuture
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicInteger

/**
 * Fernzugriff über einen MQTT-Server, wenn das Handy nicht im Heimnetz ist.
 * Anfrage an  rf/<gerät>/req :  id \n app \n Methode \n Pfad \n Content-Type \n Inhalt
 * Antwort von rf/<gerät>/res/<app> :  id \n HTTP-Code \n Inhalt
 * rf/<gerät>/on  (gespeichert): "1" verbunden, "0" getrennt.
 */
object Cloud {
    class Resp(val code: Int, val body: String)

    private var app: Context? = null
    private var client: MqttAsyncClient? = null
    private var clientKey = ""
    private val pending = ConcurrentHashMap<String, CompletableFuture<Resp>>()
    val online = ConcurrentHashMap<String, Boolean>()
    private val seq = AtomicInteger(1)
    private val timer = Executors.newSingleThreadScheduledExecutor()
    @Volatile private var lastUse = 0L
    @Volatile var lastError: String = ""
        private set

    fun init(ctx: Context) { if (app == null) app = ctx.applicationContext }

    /** Einstellungen (aus den Prefs; in Unit-Tests direkt gesetzt) */
    class Cfg(val on: Boolean, val host: String, val port: Int, val user: String, val pass: String, val appId: String)
    @Volatile internal var testCfg: Cfg? = null
    internal val testIds = ConcurrentHashMap<String, String>()

    private fun cfg(): Cfg? = testCfg ?: app?.let { Prefs(it) }?.let { Cfg(it.cloudOn, it.cloudHost, it.cloudPort, it.cloudUser, it.cloudPass, it.cloudAppId) }

    fun enabled(): Boolean = cfg()?.let { it.on && it.host.isNotBlank() } ?: false

    fun idFor(base: String): String? {
        if (testCfg != null) return testIds[base.trimEnd('/')]
        val p = app?.let { Prefs(it) } ?: return null
        return runCatching { JSONObject(p.cloudIds).optString(base.trimEnd('/')).takeIf { it.isNotEmpty() } }.getOrNull()
    }

    fun remember(base: String, id: String) {
        if (!id.matches(Regex("[a-z]{2}-[0-9a-f]{8}"))) return
        if (testCfg != null) { testIds[base.trimEnd('/')] = id; return }
        val p = app?.let { Prefs(it) } ?: return
        synchronized(this) {
            val o = runCatching { JSONObject(p.cloudIds) }.getOrDefault(JSONObject())
            if (o.optString(base.trimEnd('/')) != id) { o.put(base.trimEnd('/'), id); p.cloudIds = o.toString() }
        }
    }

    /** Kann das Gerät im Heimnetz direkt erreichbar sein? (WLAN, LAN oder VPN aktiv) */
    fun localPossible(): Boolean {
        val c = app ?: return true
        val cm = c.getSystemService(ConnectivityManager::class.java)
        @Suppress("DEPRECATION")
        return cm.allNetworks.any { n ->
            cm.getNetworkCapabilities(n)?.let {
                it.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) || it.hasTransport(NetworkCapabilities.TRANSPORT_ETHERNET) ||
                    it.hasTransport(NetworkCapabilities.TRANSPORT_VPN)
            } == true
        }
    }

    private fun key(p: Cfg) = "${p.host}|${p.port}|${p.user}|${p.pass.hashCode()}"

    /** Verbindung herstellen (falls nötig). Läuft im Hintergrund-Thread. */
    @Synchronized
    fun connect(timeoutMs: Long = 12000): Boolean {
        val p = cfg() ?: return false
        if (!enabled()) { lastError = "Fernzugriff ist aus"; return false }
        lastUse = System.currentTimeMillis()
        val k = key(p)
        client?.let { if (it.isConnected && clientKey == k) return true }
        disconnect()
        return try {
            val uri = (if (p.port == 1883) "tcp://" else "ssl://") + p.host.trim() + ":" + p.port
            val c = MqttAsyncClient(uri, p.appId, MemoryPersistence())
            c.setCallback(object : MqttCallback {
                override fun connectionLost(cause: Throwable?) { lastError = "Verbindung getrennt" }
                override fun deliveryComplete(token: IMqttDeliveryToken?) {}
                override fun messageArrived(topic: String, msg: MqttMessage) { onMessage(topic, msg.payload) }
            })
            val o = MqttConnectOptions().apply {
                isCleanSession = true
                keepAliveInterval = 60
                connectionTimeout = (timeoutMs / 1000).toInt().coerceAtLeast(5)
                isAutomaticReconnect = true
                if (p.user.isNotEmpty()) userName = p.user
                if (p.pass.isNotEmpty()) password = p.pass.toCharArray()
                if (p.port != 1883) socketFactory = tlsFactory()
            }
            c.connect(o).waitForCompletion(timeoutMs)
            c.subscribe(arrayOf("rf/+/res/${p.appId}", "rf/+/on"), intArrayOf(0, 1)).waitForCompletion(timeoutMs)
            client = c; clientKey = k; lastError = ""
            scheduleIdle()
            true
        } catch (e: Exception) {
            lastError = when {
                (e as? org.eclipse.paho.client.mqttv3.MqttException)?.reasonCode?.let { it == 4 || it == 5 } == true ->
                    "Benutzer oder Passwort falsch (Benutzer im Broker unter Access Control → Authentication anlegen)"
                e.cause is java.net.UnknownHostException -> "Server-Adresse unbekannt"
                e.cause is javax.net.ssl.SSLException -> "Verschlüsselung fehlgeschlagen (Port/Server prüfen)"
                else -> "Server nicht erreichbar" + (e.message?.let { " ($it)" } ?: "")
            }
            disconnect(); false
        }
    }

    /** Systemzertifikate plus DigiCert Global Root CA (EMQX Cloud), falls Android diese nicht mehr mitbringt */
    private fun tlsFactory(): javax.net.ssl.SSLSocketFactory {
        val extra = runCatching {
            app?.assets?.open("digicert_global_root_ca.pem")?.use {
                java.security.cert.CertificateFactory.getInstance("X.509").generateCertificate(it) as java.security.cert.X509Certificate
            }
        }.getOrNull() ?: return javax.net.ssl.SSLSocketFactory.getDefault() as javax.net.ssl.SSLSocketFactory
        val tmf = javax.net.ssl.TrustManagerFactory.getInstance(javax.net.ssl.TrustManagerFactory.getDefaultAlgorithm())
        tmf.init(null as java.security.KeyStore?)
        val sys = tmf.trustManagers.filterIsInstance<javax.net.ssl.X509TrustManager>().first()
        val tm = object : javax.net.ssl.X509TrustManager {
            override fun getAcceptedIssuers() = sys.acceptedIssuers + extra
            override fun checkClientTrusted(c: Array<java.security.cert.X509Certificate>, a: String) = sys.checkClientTrusted(c, a)
            override fun checkServerTrusted(c: Array<java.security.cert.X509Certificate>, a: String) {
                try { sys.checkServerTrusted(c, a) } catch (e: java.security.cert.CertificateException) {
                    // Kette muss bei der mitgelieferten Wurzel enden und gültig signiert sein
                    val ks = java.security.KeyStore.getInstance(java.security.KeyStore.getDefaultType()).apply { load(null); setCertificateEntry("dg", extra) }
                    val t2 = javax.net.ssl.TrustManagerFactory.getInstance(javax.net.ssl.TrustManagerFactory.getDefaultAlgorithm()).apply { init(ks) }
                    t2.trustManagers.filterIsInstance<javax.net.ssl.X509TrustManager>().first().checkServerTrusted(c, a)
                }
            }
        }
        return javax.net.ssl.SSLContext.getInstance("TLS").apply { init(null, arrayOf(tm), null) }.socketFactory
    }

    @Synchronized
    fun disconnect() {
        client?.let { c -> runCatching { if (c.isConnected) c.disconnect(0).waitForCompletion(2000) }; runCatching { c.close(true) } }
        client = null; clientKey = ""
        online.clear()
    }

    private fun scheduleIdle() {
        timer.schedule({
            // nach 3 Minuten ohne Anfrage trennen (Akku und Datenvolumen)
            if (System.currentTimeMillis() - lastUse > 170_000) disconnect() else scheduleIdle()
        }, 60, TimeUnit.SECONDS)
    }

    private fun onMessage(topic: String, payload: ByteArray) {
        val t = topic.split('/')
        if (t.size < 3 || t[0] != "rf") return
        when (t[2]) {
            "on" -> online[t[1]] = payload.size == 1 && payload[0] == '1'.code.toByte()
            "res" -> {
                val s = String(payload, Charsets.UTF_8)
                val a = s.indexOf('\n'); val b = if (a >= 0) s.indexOf('\n', a + 1) else -1
                if (a < 0 || b < 0) return
                pending.remove(s.substring(0, a))?.complete(Resp(s.substring(a + 1, b).toIntOrNull() ?: 502, s.substring(b + 1)))
            }
        }
    }

    /** Anfrage über den Server an das Gerät; null bei Zeitüberschreitung oder ohne Verbindung. */
    fun request(id: String, method: String, path: String, body: String?, ctype: String?, timeoutMs: Int): Resp? {
        if (!connect()) return null
        lastError = ""
        if (online[id] == false) { lastError = "Gerät ist nicht mit der Cloud verbunden"; return null }
        val p = cfg() ?: return null
        val c = client ?: return null
        val rid = "r" + seq.getAndIncrement()
        val f = CompletableFuture<Resp>()
        pending[rid] = f
        return try {
            val msg = "$rid\n${p.appId}\n$method\n$path\n${ctype ?: ""}\n${body ?: ""}"
            c.publish("rf/$id/req", msg.toByteArray(Charsets.UTF_8), 0, false)
            lastUse = System.currentTimeMillis()
            f.get(timeoutMs.toLong(), TimeUnit.MILLISECONDS)
        } catch (e: Exception) {
            null
        } finally { pending.remove(rid) }
    }

    /** Zustand für die Einstellungsseite */
    fun info(): JSONObject {
        val p = cfg()
        return JSONObject()
            .put("an", p?.on ?: false).put("host", p?.host ?: "").put("port", p?.port ?: 8883)
            .put("user", p?.user ?: "").put("pass", (p?.pass ?: "").isNotEmpty())
            .put("verbunden", client?.isConnected == true).put("fehler", lastError)
            .put("ids", runCatching { JSONObject(app?.let { Prefs(it) }?.cloudIds ?: "{}") }.getOrDefault(JSONObject()))
            .put("online", JSONObject(online as Map<*, *>))
            .put("lokal", localPossible())
    }
}
