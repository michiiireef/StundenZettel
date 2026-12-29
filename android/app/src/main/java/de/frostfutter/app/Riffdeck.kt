package de.frostfutter.app

import org.json.JSONArray
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

/**
 * Verbindung zum Homeserver "Riffdeck" (Raspberry Pi). Die App schickt von Hand eingetragene Messwerte und ICP-Berichte dorthin.
 * Das Passwort wird nur einmal beim Verbinden benutzt und nicht gespeichert, danach gilt der Schlüssel aus der Antwort.
 */
object Riffdeck {
    class Resp(val code: Int, val body: String)

    /** "192.168.1.5" → "http://192.168.1.5:8080"; null, wenn das keine Adresse ist */
    fun base(input: String): String? {
        val s = input.trim().trimEnd('/').let { if ("://" in it) it else "http://$it" }
        val u = runCatching { URL(s) }.getOrNull() ?: return null
        if (u.protocol != "http" && u.protocol != "https" || u.host.isNullOrEmpty() || !Regex("[A-Za-z0-9.-]+").matches(u.host)) return null
        val port = if (u.port > 0) ":${u.port}" else if (u.protocol == "http") ":8080" else ""
        return "${u.protocol}://${u.host}$port"
    }

    /** code 0 = nicht erreichbar */
    fun call(base: String, path: String, token: String?, body: ByteArray?, timeoutMs: Int = 8000): Resp {
        var c: HttpURLConnection? = null
        return try {
            c = URL(base + path).openConnection() as HttpURLConnection
            c.connectTimeout = 5000
            c.readTimeout = timeoutMs
            c.useCaches = false
            c.instanceFollowRedirects = false      // der Schlüssel geht nur an diese eine Adresse
            if (token != null) c.setRequestProperty("X-Token", token)
            if (body != null) {
                c.requestMethod = "POST"
                c.doOutput = true
                c.setFixedLengthStreamingMode(body.size)
                c.outputStream.use { it.write(body) }
            }
            val code = c.responseCode
            Resp(code, (if (code < 400) c.inputStream else c.errorStream)?.bufferedReader()?.use { it.readText() } ?: "")
        } catch (e: Exception) {
            Resp(0, "")
        } finally { c?.disconnect() }
    }

    /** Geräte der App, die Riffdeck auch direkt abfragen kann: {reef:[host], shelly:[ip]} */
    fun devices(saved: JSONArray, aqDevs: Set<String>?, known: JSONArray?): JSONObject {
        val reef = LinkedHashSet<String>(); val shelly = LinkedHashSet<String>()
        val kinds = HashMap<String, String>()
        if (known != null) for (i in 0 until known.length()) known.optJSONObject(i)?.let { kinds[it.optString("url")] = it.optString("kind") }
        for (i in 0 until saved.length()) {
            val d = saved.optJSONObject(i) ?: continue
            val url = d.optString("url")
            if (aqDevs != null && url !in aqDevs) continue
            val kind = d.optString("kind")
            if (kind == "plug") { if (d.optInt("type", -1) in 1..2) shelly += d.optString("ip") }
            else if (kind == "ff" || kind in REEF || kinds[url] in REEF)
                runCatching { URL(url) }.getOrNull()?.let { reef += it.host + if (it.port > 0) ":${it.port}" else "" }
        }
        return JSONObject().put("reef", JSONArray(reef.filter { it.isNotEmpty() })).put("shelly", JSONArray(shelly.filter { it.isNotEmpty() }))
    }
    private val REEF = setOf("reefmanager", "multimate", "messgeraet")
}
