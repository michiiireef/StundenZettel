package de.frostfutter.app

import android.content.Context
import org.json.JSONArray
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.Inet4Address
import java.net.URL
import java.net.URLEncoder
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit

/**
 * WLAN-Steckdosen als eigene Geräte der App (Tasmota, Shelly Plus/Gen2+, Shelly Gen1, Tapo).
 * Gespeichert in Prefs.savedDevices mit kind = "plug":
 *  {name, url:"plug://IP/Relais", kind:"plug", type:0|1|2|3, ip, ch, user (nur Tapo), pass, feed:<Automat-URL oder "">, feedOn, pauseMin, maint}
 * Die Automatik (Futterpause, Wartung) läuft im zugeordneten Futterautomaten; die App überträgt ihm dazu die Liste.
 */
object Plug {
    const val KIND = "plug"
    private const val FF_MAX = 8  // so viele Steckdosen kann ein Automat verwalten (Firmware MAX_PLUG)

    fun url(ip: String, ch: Int) = "plug://$ip/$ch"

    private fun get(ip: String, path: String, timeout: Int = 2500): String? = try {
        val c = URL("http://$ip$path").openConnection() as HttpURLConnection
        c.connectTimeout = timeout
        c.readTimeout = timeout
        try { if (c.responseCode == 200) c.inputStream.bufferedReader().use { it.readText() } else null } finally { c.disconnect() }
    } catch (e: Exception) { null }

    private fun js(s: String?) = s?.let { runCatching { JSONObject(it) }.getOrNull() }

    private fun pw(d: JSONObject) = d.optString("pass").takeIf { it.isNotEmpty() }
        ?.let { "&user=admin&password=" + URLEncoder.encode(it, "UTF-8") } ?: ""

    private fun onOf(v: Any?): Int = when (v) {
        is Boolean -> if (v) 1 else 0
        is String -> when (v.uppercase()) { "ON" -> 1; "OFF" -> 0; else -> -1 }
        else -> -1
    }

    /** Zustand lesen: {ok, on (1/0/-1), w (Watt, falls messbar)} */
    fun status(d: JSONObject): JSONObject {
        val ip = d.optString("ip"); val ch = d.optInt("ch", 1)
        val out = JSONObject().put("ok", false).put("on", -1)
        when (d.optInt("type")) {
            0 -> {
                val key = if (ch > 0) "POWER$ch" else "POWER"
                val r = js(get(ip, "/cm?cmnd=" + (if (ch > 0) "Power$ch" else "Power") + pw(d))) ?: return out
                var on = onOf(r.opt(key)); if (on < 0) on = onOf(r.opt("POWER")); if (on < 0 && ch == 1) on = onOf(r.opt("POWER1"))
                out.put("ok", true).put("on", on)
                js(get(ip, "/cm?cmnd=Status%208" + pw(d)))?.optJSONObject("StatusSNS")?.optJSONObject("ENERGY")?.let { e ->
                    if (e.has("Power")) out.put("w", e.optDouble("Power"))
                }
            }
            3 -> return Tapo.status(d, out)
            1 -> {
                val r = js(get(ip, "/rpc/Switch.GetStatus?id=${(ch - 1).coerceAtLeast(0)}")) ?: return out
                out.put("ok", true).put("on", onOf(r.opt("output")))
                if (r.has("apower")) out.put("w", r.optDouble("apower"))
            }
            else -> {
                val id = (ch - 1).coerceAtLeast(0)
                val r = js(get(ip, "/relay/$id")) ?: return out
                out.put("ok", true).put("on", onOf(r.opt("ison")))
                js(get(ip, "/meter/$id"))?.let { if (it.has("power")) out.put("w", it.optDouble("power")) }
            }
        }
        return out
    }

    /** Schalten. secs > 0: Shelly schaltet nach secs Sekunden von selbst um (wieder an). */
    fun set(d: JSONObject, on: Boolean, secs: Int = 0): Boolean {
        val ip = d.optString("ip"); val ch = d.optInt("ch", 1)
        return when (d.optInt("type")) {
            0 -> get(ip, "/cm?cmnd=" + (if (ch > 0) "Power$ch" else "Power") + (if (on) "%20On" else "%20Off") + pw(d)) != null
            3 -> Tapo.set(d, on)
            1 -> get(ip, "/rpc/Switch.Set?id=${(ch - 1).coerceAtLeast(0)}&on=$on" + (if (secs > 0) "&toggle_after=$secs" else "")) != null
            else -> get(ip, "/relay/${(ch - 1).coerceAtLeast(0)}?turn=" + (if (on) "on" else "off") + (if (secs > 0) "&timer=$secs" else "")) != null
        }
    }

    /** Eine Adresse prüfen: Shelly (Gen1/Gen2+) oder Tasmota? {ip, type, name, n (Anzahl Relais)} oder null */
    fun identify(ip: String, timeout: Int = 1200): JSONObject? {
        js(get(ip, "/shelly", timeout))?.let { s ->
            val gen = s.optInt("gen", 1)
            val name = s.optString("name").takeIf { it.isNotEmpty() && it != "null" } ?: s.optString("model").ifEmpty { s.optString("type") }
            var n = 1
            if (gen >= 2) js(get(ip, "/rpc/Shelly.GetStatus", timeout))?.let { st -> n = st.keys().asSequence().count { it.startsWith("switch:") }.coerceAtLeast(1) }
            else s.optInt("num_outputs", 1).let { n = it.coerceAtLeast(1) }
            return JSONObject().put("ip", ip).put("type", if (gen >= 2) 1 else 2).put("name", name.ifEmpty { "Shelly" }).put("n", n)
        }
        js(get(ip, "/cm?cmnd=Status", timeout))?.optJSONObject("Status")?.let { st ->
            val fn = st.optJSONArray("FriendlyName")
            val name = st.optString("DeviceName").ifEmpty { fn?.optString(0) ?: "Tasmota" }
            return JSONObject().put("ip", ip).put("type", 0).put("name", name).put("n", (fn?.length() ?: 1).coerceAtLeast(1))
        }
        if (Tapo.probe(ip, timeout)) return JSONObject().put("ip", ip).put("type", 3).put("name", "Tapo").put("n", 1)
        return null
    }

    /** Heimnetz (/24) nach Shelly-, Tasmota- und Tapo-Geräten durchsuchen. */
    fun scan(ctx: Context): JSONArray {
        val out = JSONArray()
        val net = Net.wifiNetwork(ctx)
        val cm = ctx.getSystemService(android.net.ConnectivityManager::class.java)
        val ip = net?.let { cm.getLinkProperties(it) }?.linkAddresses?.map { it.address }?.firstOrNull { it is Inet4Address }?.hostAddress
            ?: return out
        val base = ip.substringBeforeLast('.')
        val pool = Executors.newFixedThreadPool(48)
        for (i in 1..254) {
            val a = "$base.$i"
            if (a == ip) continue
            pool.submit { identify(a, 900)?.let { synchronized(out) { out.put(it) } } }
        }
        pool.shutdown()
        pool.awaitTermination(40, TimeUnit.SECONDS)
        return out
    }

    fun all(p: Prefs): List<JSONObject> {
        val a = p.savedDevices
        return (0 until a.length()).map { a.getJSONObject(it) }.filter { it.optString("kind") == KIND }
    }

    /**
     * Den Futterautomaten ihre Steckdosen übertragen (Futterpause, Wartung).
     * Jeder Automat bekommt genau die Steckdosen, die ihm zugeordnet sind (höchstens 8), der Rest wird abgeschaltet.
     * Ergebnis: Namen der Automaten, die nicht erreichbar waren.
     */
    fun sync(ctx: Context): JSONArray {
        val p = Prefs(ctx)
        val plugs = all(p)
        val a = p.savedDevices
        val ffs = (0 until a.length()).map { a.getJSONObject(it) }.filter { it.optString("kind") == "ff" }
        val fail = JSONArray()
        for (ff in ffs) {
            val u = ff.optString("url")
            val mine = plugs.filter { it.optString("feed") == u }.take(FF_MAX)
            val arr = JSONArray()
            for (i in 0 until FF_MAX) {
                val d = mine.getOrNull(i)
                if (d == null) { arr.put(JSONObject().put("enabled", false)); continue }
                val o = JSONObject().put("enabled", true).put("name", d.optString("name").take(24)).put("type", d.optInt("type"))
                    .put("host", d.optString("ip")).put("ch", d.optInt("ch", 1)).put("feedPause", d.optBoolean("feedOn"))
                    .put("pauseMin", d.optInt("pauseMin", 30)).put("maint", d.optBoolean("maint", true))
                if (d.optString("pass").isNotEmpty()) o.put("pass", d.optString("pass"))
                if (d.optString("user").isNotEmpty()) o.put("user", d.optString("user"))
                arr.put(o)
            }
            if (!Net.post(u, "/api/config", JSONObject().put("plugs", arr).toString(), 5000)) fail.put(ff.optString("name"))
        }
        return fail
    }

    /**
     * Steckdosen, die bisher direkt im Automaten eingetragen waren, als eigene Geräte übernehmen
     * (einmalig, bevor die App die Liste der Automaten verwaltet).
     */
    fun importFromFeeders(ctx: Context): Int {
        val p = Prefs(ctx)
        var n = 0
        val a = p.savedDevices
        val ffs = (0 until a.length()).map { a.getJSONObject(it) }.filter { it.optString("kind") == "ff" }
        for (ff in ffs) {
            val arr = Net.getJson(ff.optString("url"), "/api/config", 4000)?.optJSONArray("plugs") ?: continue
            for (i in 0 until arr.length()) {
                val e = arr.optJSONObject(i) ?: continue
                if (!e.optBoolean("enabled") || e.optString("host").isEmpty()) continue
                val ip = e.optString("host")
                val ch = e.optInt("ch", 1)
                val url = url(ip, ch)
                val cur = p.savedDevices
                if ((0 until cur.length()).any { cur.getJSONObject(it).optString("url") == url }) continue
                cur.put(JSONObject().put("name", e.optString("name").ifEmpty { "Steckdose" }).put("url", url).put("kind", KIND)
                    .put("type", e.optInt("type")).put("ip", ip).put("ch", ch).put("pass", "")
                    .put("feed", ff.optString("url")).put("feedOn", e.optBoolean("feedPause")).put("pauseMin", e.optInt("pauseMin", 30))
                    .put("maint", e.optBoolean("maint", true)))
                p.savedDevices = cur
                // gleiches Aquarium wie der Automat
                val aqs = p.aquariums
                for (k in 0 until aqs.length()) {
                    val aq = aqs.getJSONObject(k)
                    val devs = aq.optJSONArray("devs") ?: continue
                    if ((0 until devs.length()).any { devs.optString(it) == ff.optString("url") }) { devs.put(url); break }
                }
                p.aquariums = aqs
                n++
            }
        }
        return n
    }
}
