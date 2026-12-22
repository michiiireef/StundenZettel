package de.frostfutter.app

import android.content.Context
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

object Net {
    /** Ging die letzte Anfrage an dieses Gerät über die Cloud? */
    val viaCloud = java.util.concurrent.ConcurrentHashMap<String, Boolean>()
    /** Zeitpunkt, zu dem das Gerät lokal zuletzt nicht (oder als fremdes Gerät) antwortete */
    private val notLocal = java.util.concurrent.ConcurrentHashMap<String, Long>()

    /** true, wenn die letzte lokale POST-Anfrage dieses Threads schon gesendet war (dann nicht wiederholen) */
    private val sent = ThreadLocal<Boolean>()

    /** true, wenn die letzte lokale Anfrage dieses Threads das Gerät erreicht hat (Verbindung stand) */
    private val connected = ThreadLocal<Boolean>()

    private fun local(base: String, path: String, method: String, body: String?, ctype: String?, timeoutMs: Int, network: Network?,
                      connectMs: Int = timeoutMs): Cloud.Resp? = try {
        sent.set(false); connected.set(false)
        val u = URL("$base$path")
        val c = (network?.openConnection(u) ?: u.openConnection()) as HttpURLConnection
        c.connectTimeout = connectMs          // kurz: ist das Gerät im Netz?
        c.readTimeout = timeoutMs             // lang genug: große Antworten (Messgerät) brauchen Zeit
        c.useCaches = false
        if (method == "POST") {
            c.requestMethod = "POST"
            c.doOutput = true
            if (ctype != null) c.setRequestProperty("Content-Type", ctype)
            c.connect(); connected.set(true)
            c.outputStream.use { it.write((body ?: "").toByteArray()) }
            sent.set(true)
        } else { c.connect(); connected.set(true) }
        try {
            val code = c.responseCode
            Cloud.Resp(code, runCatching { (if (code < 400) c.inputStream else c.errorStream).bufferedReader().use { it.readText() } }.getOrDefault(""))
        } finally { c.disconnect() }
    } catch (e: Exception) { lastErr.set(e.javaClass.simpleName + (e.message?.let { ": " + it.take(80) } ?: "")); null }
    val lastErr = ThreadLocal<String>()

    /**
     * Eine Anfrage an ein Gerät: im Heimnetz direkt, sonst über den Cloud-Server (wenn eingerichtet
     * und die Kennung des Geräts bekannt ist). null = nicht erreichbar.
     */
    fun request(base: String, path: String, method: String = "GET", body: String? = null, ctype: String? = null,
                timeoutMs: Int = 4000, network: Network? = null): Cloud.Resp? {
        val key = base.trimEnd('/')
        val id = if (Cloud.enabled()) Cloud.idFor(key) else null
        val recentMiss = (notLocal[key] ?: 0L) > System.currentTimeMillis() - 60_000
        if (id != null && (!Cloud.localPossible() || recentMiss))
            return Cloud.request(id, method, path, body, ctype, maxOf(timeoutMs, 12000))?.also { viaCloud[key] = true }
        // mit Cloud als Ersatz nicht lange auf eine lokale Adresse warten (z.B. fremdes WLAN)
        // nur der Verbindungsaufbau ist begrenzt, das Lesen bekommt die volle Zeit
        var r = local(base, path, method, body, ctype, timeoutMs, network, if (id != null) minOf(timeoutMs, 2500) else timeoutMs)
        // Gerät war erreichbar, hat aber zu langsam geantwortet: kein Wechsel auf die Cloud, kein „nicht lokal“
        if (r == null && connected.get() == true) return null
        // in einem fremden Netz antwortet unter der Adresse evtl. ein anderes Gerät: dann zählt das nicht
        val foreign = r != null && id != null && (r.code >= 500 || r.code == 404 || (path.startsWith("/api/status") && !r.body.contains(id)))
        if (foreign) r = null
        if (r == null && id != null) notLocal[key] = System.currentTimeMillis()
        if (r != null) {
            viaCloud[key] = false; notLocal.remove(key)
            if (r.code == 200 && path.startsWith("/api/status") && r.body.contains("\"cloud\""))
                runCatching { JSONObject(r.body).optJSONObject("cloud")?.optString("id") }.getOrNull()?.takeIf { it.isNotEmpty() }?.let { Cloud.remember(key, it) }
            return r
        }
        // ein Befehl, der lokal schon gesendet war, nicht noch einmal über die Cloud (z.B. doppelt füttern)
        if (method == "POST" && sent.get() == true && !foreign) return null
        if (id != null) return Cloud.request(id, method, path, body, ctype, maxOf(timeoutMs, 12000))?.also { viaCloud[key] = true }
        return null
    }

    /** Normalisiert Eingaben wie "192.168.1.50" oder "frostfutter.local" zu "http://…". */
    fun normalize(input: String): String {
        var s = input.trim().trimEnd('/')
        if (!s.startsWith("http://") && !s.startsWith("https://")) s = "http://$s"
        return s
    }

    /** Liest /api/status. Gibt null zurück, wenn das Gerät nicht erreichbar oder kein Frostfutter-Automat ist. */
    fun status(base: String, timeoutMs: Int = 3000, network: Network? = null): JSONObject? =
        request(base, "/api/status", timeoutMs = timeoutMs, network = network)?.takeIf { it.code == 200 }
            ?.let { runCatching { JSONObject(it.body) }.getOrNull() }?.takeIf { it.has("phase") }

    /**
     * Status im Hintergrund möglichst zuverlässig holen: erst über das übergebene/Standard-Netz,
     * dann ausdrücklich über das WLAN (lokale Adresse!), zuletzt über die zuletzt bekannte IP
     * (falls z.B. "frostfutter.local" im Hintergrund nicht aufgelöst wird). Merkt sich die IP.
     */
    fun statusRobust(ctx: Context, base: String, network: Network? = null): JSONObject? {
        val wifi = runCatching { wifiNetwork(ctx) }.getOrNull()
        val p = Prefs(ctx)
        val tries = buildList {
            add(base to network)
            if (wifi != null && wifi != network) add(base to wifi)
            p.lastIp?.let { ip -> "http://$ip".takeIf { it != base }?.let { add(it to (wifi ?: network)) } }
        }
        for ((u, n) in tries) {
            val s = status(u, 5000, n) ?: continue
            s.optJSONObject("wifi")?.optString("ip")?.takeIf { it.isNotEmpty() && it != "0.0.0.0" }?.let { p.lastIp = it }
            return s
        }
        return null
    }

    /** Antwortet unter der Adresse überhaupt ein Webserver? (für ReefManager- und andere Geräte) */
    fun probe(base: String, timeoutMs: Int = 2500): Boolean = try {
        val c = URL("$base/").openConnection() as HttpURLConnection
        c.connectTimeout = timeoutMs
        c.readTimeout = timeoutMs
        c.instanceFollowRedirects = true
        try { c.responseCode in 200..499 } finally { c.disconnect() }
    } catch (e: Exception) { false }

    /** Text einer Seite lesen (höchstens maxChars Zeichen), z.B. die Startseite eines Geräts. */
    fun getText(base: String, path: String, timeoutMs: Int = 3000, maxChars: Int = 20000): String? = try {
        val c = URL("$base$path").openConnection() as HttpURLConnection
        c.connectTimeout = timeoutMs
        c.readTimeout = timeoutMs
        c.instanceFollowRedirects = true
        try {
            if (c.responseCode != 200) null else c.inputStream.bufferedReader().use { r ->
                val buf = CharArray(maxChars); var n = 0
                while (n < maxChars) { val k = r.read(buf, n, maxChars - n); if (k < 0) break; n += k }
                String(buf, 0, n)
            }
        } finally { c.disconnect() }
    } catch (e: Exception) { null }

    /** Binärdaten lesen (z.B. /api/temperature/history.bin), höchstens maxBytes. */
    fun getBytes(base: String, path: String, timeoutMs: Int = 5000, maxBytes: Int = 4_000_000): ByteArray? = try {
        val c = URL("$base$path").openConnection() as HttpURLConnection
        c.connectTimeout = timeoutMs
        c.readTimeout = timeoutMs
        try {
            if (c.responseCode != 200) null else c.inputStream.use { i ->
                val o = java.io.ByteArrayOutputStream(); val b = ByteArray(8192)
                while (o.size() < maxBytes) { val n = i.read(b); if (n < 0) break; o.write(b, 0, n) }
                o.toByteArray()
            }
        } finally { c.disconnect() }
    } catch (e: Exception) { null }

    /** KH/Ca/Mg-Messgerät: /api/status mit "type":"messgeraet" (ohne "phase"), sonst null. */
    fun meter(base: String, timeoutMs: Int = 3000): JSONObject? =
        getJson(base, "/api/status", timeoutMs)?.takeIf { it.optString("type") == "messgeraet" }

    /** Beliebiges JSON lesen (z.B. /api/config). */
    fun getJson(base: String, path: String, timeoutMs: Int = 4000): JSONObject? =
        request(base, path, timeoutMs = timeoutMs)?.takeIf { it.code == 200 }?.let { runCatching { JSONObject(it.body) }.getOrNull() }

    /** JSON senden, true bei HTTP 200. */
    fun post(base: String, path: String, body: String, timeoutMs: Int = 4000): Boolean =
        request(base, path, "POST", body, "application/json", timeoutMs)?.code == 200

    /** Formular senden (application/x-www-form-urlencoded). Ergebnis: HTTP-Code (-1 = keine Verbindung) und Antworttext. */
    fun postForm(base: String, path: String, form: Map<String, String>, timeoutMs: Int = 5000): Pair<Int, String> {
        val body = form.entries.joinToString("&") { java.net.URLEncoder.encode(it.key, "UTF-8") + "=" + java.net.URLEncoder.encode(it.value, "UTF-8") }
        return request(base, path, "POST", body, "application/x-www-form-urlencoded", timeoutMs)?.let { it.code to it.body } ?: (-1 to "Keine Verbindung")
    }

    /** Nur im Heimnetz (z.B. Zugangsdaten an ein Gerät schicken) */
    fun postFormLocal(base: String, path: String, form: Map<String, String>, timeoutMs: Int = 5000): Pair<Int, String> {
        val body = form.entries.joinToString("&") { java.net.URLEncoder.encode(it.key, "UTF-8") + "=" + java.net.URLEncoder.encode(it.value, "UTF-8") }
        return local(base, path, "POST", body, "application/x-www-form-urlencoded", timeoutMs, null)?.let { it.code to it.body } ?: (-1 to (lastErr.get() ?: "Keine Verbindung"))
    }

    /** WLAN-Netz suchen (wichtig im Setup-WLAN ohne Internet: sonst nimmt Android die mobilen Daten). */
    fun wifiNetwork(ctx: Context): Network? {
        val cm = ctx.getSystemService(ConnectivityManager::class.java)
        @Suppress("DEPRECATION")
        return cm.allNetworks.firstOrNull {
            cm.getNetworkCapabilities(it)?.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) == true
        }
    }

    /** Bindet die ganze App (auch die WebView) an das WLAN. */
    fun bindToWifi(ctx: Context, on: Boolean) {
        val cm = ctx.getSystemService(ConnectivityManager::class.java)
        cm.bindProcessToNetwork(if (on) wifiNetwork(ctx) else null)
    }
}
