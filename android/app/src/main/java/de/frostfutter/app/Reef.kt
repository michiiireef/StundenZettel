package de.frostfutter.app

import android.content.Context
import org.json.JSONArray
import org.json.JSONObject
import java.util.Locale

/**
 * Liest Messwerte von ReefManager-DIY-Geräten über deren lokale /api/…-Schnittstelle
 * (dieselbe, die z.B. die Home-Assistant-Karte „reefmanager-diy-card“ nutzt):
 *  MultiMate:   /api/kh/status (last_kh, ph_enabled, last_ph), /api/po4/status (last_po4), /api/containers (reagent, waste)
 *  ReefManager: /api/temperature/status (controls[].currentTemp), /api/ph/live (success, ph), /api/containers (containers[])
 * Ergebnis je Gerät: {name, url, ok, kind, items:[{l, v, warn}]}
 */
object Reef {
    private fun num(o: JSONObject?, k: String): Double? =
        o?.optDouble(k, Double.NaN)?.takeIf { it.isFinite() && it > 0 }

    private fun fmt(v: Double, d: Int) = String.format(Locale.GERMANY, "%.${d}f", v)

    private fun item(a: JSONArray, label: String, value: String, warn: Boolean = false, key: String? = null, n: Double? = null) {
        val o = JSONObject().put("l", label).put("v", value).put("warn", warn)
        if (key != null && n != null) o.put("k", key).put("n", n)
        a.put(o)
    }

    private fun container(a: JSONArray, label: String, c: JSONObject?, waste: Boolean) {
        if (c == null) return
        val cur = c.optDouble("current", Double.NaN)
        val max = c.optDouble("max", Double.NaN)
        if (!cur.isFinite() || !max.isFinite() || max <= 0) return
        val pct = (cur / max * 100).coerceIn(0.0, 100.0)
        item(a, label, "${pct.toInt()} %", if (waste) pct >= 75 else pct < 25, if (waste) "waste" else "cont", pct)
    }

    /** Ein Gerät abfragen. Nicht auf dem Haupt-Thread aufrufen. */
    fun read(name: String, url: String, rk: String = ""): JSONObject {
        val out = JSONObject().put("name", name).put("url", url)
        // Eigenes KH/Ca/Mg-Messgerät (nur prüfen, wenn das Gerät nicht schon als ReefManager bekannt ist)
        // Bekanntes Messgerät: nur dessen Status zählt. Antwortet es nicht, ist es nicht erreichbar
        // (früher ging es dann weiter zur ReefManager-Erkennung, und die Startseite galt als „Verbunden“).
        if (rk == "messgeraet") return Net.meter(url, 8000)?.let { readMeter(it, out) }
            ?: out.put("kind", "messgeraet").put("ok", false).put("items", JSONArray())
        if (rk !in setOf("reefmanager", "multimate")) Net.meter(url, 3000)?.let { return readMeter(it, out) }
        val items = JSONArray()
        val kh = Net.getJson(url, "/api/kh/status", 3000)
        if (kh != null && kh.has("last_kh")) {
            out.put("kind", "multimate")
            num(kh, "last_kh")?.let { item(items, "KH", "${fmt(it, 2)} dKH", key = "kh", n = it) }
            if (kh.optBoolean("ph_enabled")) num(kh, "last_ph")?.let { item(items, "pH", fmt(it, 2), key = "ph", n = it) }
            num(Net.getJson(url, "/api/po4/status", 3000), "last_po4")?.let { item(items, "PO₄", "${fmt(it, 3)} mg/l", key = "po4", n = it) }
            Net.getJson(url, "/api/containers", 3000)?.let {
                container(items, "Reagenz", it.optJSONObject("reagent"), false)
                container(items, "Abwasser", it.optJSONObject("waste"), true)
            }
        } else {
            val t = Net.getJson(url, "/api/temperature/status", 3000)
            val controls = t?.optJSONArray("controls")
            if (controls != null) {
                out.put("kind", "reefmanager")
                for (i in 0 until controls.length()) {
                    val c = controls.optJSONObject(i) ?: continue
                    num(c, "currentTemp")?.let { item(items, c.optString("name").ifEmpty { "Temperatur" }, "${fmt(it, 1)} °C", key = "temp", n = it) }
                }
                Net.getJson(url, "/api/ph/live", 3000)?.let { p ->
                    if (p.optBoolean("success")) num(p, "ph")?.let { item(items, "pH", fmt(it, 2), key = "ph", n = it) }
                }
                Net.getJson(url, "/api/containers", 3000)?.optJSONArray("containers")?.let { a ->
                    for (i in 0 until a.length()) {
                        val c = a.optJSONObject(i) ?: continue
                        container(items, c.optString("name").ifEmpty { "Behälter ${c.optInt("port")}" }, c, false)
                    }
                }
            } else if (readLed(url, out, items)) {
                out.put("kind", "reefmanager")
            } else {
                // Andere ReefManager-Geräte (FlowManager, LED, …) haben keine dieser Schnittstellen:
                // an einer der übrigen ReefManager-APIs oder an der Startseite erkennen
                val po = Net.getJson(url, "/api/po4/status", 2500)
                val ph = if (po == null) Net.getJson(url, "/api/ph/live", 2500) else null
                val ct = if (po == null && ph == null) Net.getJson(url, "/api/containers", 2500) else null
                val rm = po != null || ph != null || ct != null || isReefManagerPage(Net.getText(url, "/", 3000))
                // nur der KH-/PO4-Messer hat /api/po4/status
                out.put("kind", if (po != null) "multimate" else if (rm) "reefmanager" else "web")
                po?.let { num(it, "last_po4")?.let { v -> item(items, "PO₄", "${fmt(v, 3)} mg/l", key = "po4", n = v) } }
                if (ph?.optBoolean("success") == true) num(ph, "ph")?.let { item(items, "pH", fmt(it, 2), key = "ph", n = it) }
            }
        }
        // erreichbar, wenn eine API geantwortet hat, sonst Webserver prüfen
        out.put("ok", out.optString("kind") != "web" || Net.probe(url, 2500))
        out.put("items", items)
        return out
    }

    private val METER = listOf("kh" to "KH", "ca" to "Ca", "mg" to "Mg")

    /**
     * KH/Ca/Mg-Messgerät (eigene Firmware, /api/status mit "type":"messgeraet"):
     * tests[] immer KH, Ca, Mg; ok=false heißt noch kein Wert, dann fehlt der Test in items. Dazu eine Warnzeile in out.alert
     * (Fehler, Reagenzflasche niedrig/leer, Abfall fast voll/voll) und out.busy, solange es misst.
     */
    fun readMeter(s: JSONObject, out: JSONObject): JSONObject {
        out.put("kind", "messgeraet").put("fw", s.optString("fw"))
        val items = JSONArray()
        val tests = s.optJSONArray("tests")
        for ((i, kl) in METER.withIndex()) {
            val (k, l) = kl
            val t = tests?.optJSONObject(i)
            val unit = t?.optString("einheit")?.takeIf { it.isNotBlank() } ?: if (k == "kh") "dKH" else "mg/l"
            val o = JSONObject().put("l", t?.optString("name")?.takeIf { it.isNotBlank() } ?: l).put("warn", false).put("k", k)
            val w = t?.optDouble("wert", Double.NaN) ?: Double.NaN
            // Nur Tests, die schon einmal gemessen haben, kommen auf Karte und Widget
            if (t?.optBoolean("ok") != true || !w.isFinite()) continue
            o.put("v", "${fmt(w, if (k == "kh") 2 else 0)} $unit").put("n", w)
            t.optLong("zeit").takeIf { it > 0 }?.let { o.put("ts", it) }
            items.put(o)
        }
        val warn0 = ArrayList<String>()
        // Becken-pH (ADS1115), live
        s.optJSONObject("ph")?.let { ph ->
            val v = ph.optDouble("v", Double.NaN)
            if (ph.optBoolean("an") && ph.optBoolean("da") && v.isFinite())
                items.put(JSONObject().put("l", "pH").put("k", "ph").put("warn", false).put("v", fmt(v, 2)).put("n", v))
            if (ph.optBoolean("faellig")) warn0 += "pH-Sonde kalibrieren"
        }
        out.put("tested", items.length() > 0)
        val warn = ArrayList<String>()
        s.optString("fehler").takeIf { it.isNotBlank() }?.let { warn += it }
        val wp = s.optDouble("warn", 20.0).takeIf { it.isFinite() } ?: 20.0
        val mn = s.optDouble("min", 0.0).takeIf { it.isFinite() } ?: 0.0
        s.optJSONArray("pumpen")?.let { a ->
            for (i in 0 until a.length()) {
                val p = a.optJSONObject(i) ?: continue
                if (!p.optBoolean("reagenz") || !p.optBoolean("da")) continue
                val rest = p.optDouble("rest", Double.NaN)
                val gr = p.optDouble("gr", Double.NaN)
                val n = p.optString("name").ifBlank { "Flasche ${i + 1}" }
                if (p.optBoolean("leer") || (rest.isFinite() && rest < mn)) warn += "$n leer"
                else if (rest.isFinite() && gr.isFinite() && gr > 0 && rest / gr * 100 < wp) warn += "$n niedrig (${(rest / gr * 100).toInt()} %)"
            }
        }
        val ab = s.optDouble("abfall", Double.NaN)
        val abMax = s.optDouble("abfallMax", Double.NaN)
        val abT = s.optDouble("testAbfall", 0.0).takeIf { it.isFinite() } ?: 0.0
        if (ab.isFinite() && abMax.isFinite() && abMax > 0) {
            if (ab + abT > abMax) warn += "Abfall voll"
            else if (100 - ab / abMax * 100 < wp) warn += "Abfall fast voll"
        }
        warn += warn0
        if (warn.isNotEmpty()) out.put("alert", warn.joinToString(" · "))
        if (s.optBoolean("laeuft")) out.put("busy", s.optString("status").ifBlank { "misst" })
        return out.put("ok", true).put("items", items)
    }

    /**
     * ReefManager-LED: /api/leds/status liefert je Kanal Name, Farbe, Helligkeit (%) und die Spitzen des Spektrums
     * (nm, Breite, Anteil), dazu die aktuelle Leistung. Ergebnis in out.led: {ch:[{n,c,b}], w, pk:[{nm,f,i}]}.
     */
    private fun readLed(url: String, out: JSONObject, items: JSONArray): Boolean {
        val j = Net.getJson(url, "/api/leds/status", 3000) ?: return false
        val leds = j.optJSONArray("leds") ?: return false
        var w = 0.0; var util = 0.0; var nu = 0; var mw = 0.0
        j.optJSONArray("power")?.let { a ->
            for (i in 0 until a.length()) {
                val o = a.optJSONObject(i) ?: continue
                w += o.optDouble("currentPowerW", 0.0).takeIf { it.isFinite() } ?: 0.0
                mw += o.optDouble("maxPowerW", 0.0).takeIf { it.isFinite() } ?: 0.0
                o.optDouble("utilization").takeIf { it.isFinite() }?.let { util += it; nu++ }
            }
        }
        val bs = (0 until leds.length()).map { leds.optJSONObject(it)?.optDouble("brightness", 0.0)?.takeIf { v -> v.isFinite() } ?: 0.0 }
        var avg = if (bs.isNotEmpty()) bs.sum() / bs.size else 0.0
        // Beim Dimmen melden manche Lampen die Kanal-Helligkeit nicht (alle 0), die Leistung aber schon.
        // Dann gilt das Licht nicht als aus, und das Spektrum wird mit der Auslastung geschätzt.
        val est = avg < 0.05 && w >= 0.5
        val eb = if (nu > 0) util / nu else if (mw > 0) w / mw * 100 else 50.0
        if (est) avg = eb
        val ch = JSONArray(); val pk = JSONArray()
        for (i in 0 until leds.length()) {
            val l = leds.optJSONObject(i) ?: continue
            val b = if (est) eb else bs[i]
            ch.put(JSONObject().put("n", l.optString("name")).put("c", l.optString("color", "#ffffff")).put("b", Math.round(b * 10) / 10.0))
            val ps = l.optJSONArray("peaks") ?: continue
            for (k in 0 until ps.length()) {
                val q = ps.optJSONObject(k) ?: continue
                if (b > 0.05) pk.put(JSONObject().put("nm", q.optDouble("nm")).put("f", q.optDouble("fwhm", 25.0)).put("i", q.optDouble("rel", 1.0) * b / 100.0))
            }
        }
        val led = JSONObject().put("ch", ch).put("pk", pk).put("mode", j.optString("mode"))
        if (w > 0) led.put("w", Math.round(w * 10) / 10.0)
        if (mw > 0) led.put("mw", Math.round(mw))
        if (est) led.put("est", true)
        j.optJSONObject("activeProfileInfo")?.optString("modelName")?.takeIf { it.isNotBlank() }?.let { led.put("model", it.take(80)) }
        out.put("led", led)
        val txt = when {
            avg < 0.05 && w < 0.5 -> "aus"
            avg < 10 -> "${fmt(avg, 1)} %"
            else -> "${fmt(avg, 0)} %"
        }
        item(items, "Licht", txt, key = "light", n = avg)
        if (w > 0) item(items, "Leistung", "${fmt(w, 0)} W", key = "power", n = w)
        return true
    }

    /** Verlauf als [[Zeit (s), Wert], …] der letzten [days] Tage, höchstens [maxN] Punkte (gleichmäßig ausgedünnt). */
    internal fun series(arr: JSONArray?, field: String, days: Int = 7, maxN: Int = 240): JSONArray {
        val pts = ArrayList<Pair<Long, Double>>()
        if (arr != null) for (i in 0 until arr.length()) {
            val o = arr.optJSONObject(i) ?: continue
            val t = o.optLong("t", 0); val v = o.optDouble(field, Double.NaN)
            if (t > 0 && v.isFinite() && v > 0) pts += t to v
        }
        pts.sortBy { it.first }
        val from = (pts.lastOrNull()?.first ?: 0) - days * 86400L
        val l = pts.filter { it.first >= from }
        val step = maxOf(1.0, l.size / maxN.toDouble())
        val out = JSONArray()
        var x = 0.0
        while (x < l.size) { val p = l[x.toInt()]; out.put(JSONArray().put(p.first).put(Math.round(p.second * 1000) / 1000.0)); x += step }
        if (l.isNotEmpty() && (out.length() == 0 || out.getJSONArray(out.length() - 1).getLong(0) != l.last().first))
            out.put(JSONArray().put(l.last().first).put(Math.round(l.last().second * 1000) / 1000.0))
        return out
    }

    private fun arr(url: String, path: String): JSONArray? =
        Net.getText(url, path, 5000, 2_000_000)?.let { runCatching { JSONArray(it) }.getOrNull() }

    /**
     * Verlauf aus einer .bin-Datei des ReefManagers: Datensätze zu 8 Byte (Little-Endian),
     * Zeit (u32, s) bei 0, pH×100 (u16) bei 4, Temperatur×100 (u16) bei 6.
     */
    internal fun binSeries(b: ByteArray?, off: Int, ok: (Int) -> Boolean): JSONArray {
        val a = JSONArray()
        if (b == null || b.size % 8 != 0) return series(a, "v")
        val bb = java.nio.ByteBuffer.wrap(b).order(java.nio.ByteOrder.LITTLE_ENDIAN)
        for (i in 0 until b.size / 8) {
            val t = bb.getInt(i * 8).toLong() and 0xFFFFFFFFL
            val v = bb.getShort(i * 8 + off).toInt() and 0xFFFF
            if (t > 0 && ok(v)) a.put(JSONObject().put("t", t).put("v", v / 100.0))
        }
        return series(a, "v")
    }

    private fun m(k: String, l: String, v: Double, u: String, d: Int, h: JSONArray?) =
        JSONObject().put("k", k).put("l", l).put("v", v).put("u", u).put("d", d).also { if (h != null && h.length() > 0) it.put("h", h) }

    private fun cont(cs: JSONArray, n: String, x: JSONObject?, waste: Boolean) {
        if (x == null) return
        val cur = x.optDouble("current", Double.NaN); val max = x.optDouble("max", Double.NaN)
        if (!cur.isFinite() || !max.isFinite() || max <= 0) return
        val o = JSONObject().put("n", n).put("cur", cur).put("max", max).put("waste", waste)
        x.optDouble("days").takeIf { it.isFinite() && it >= 0 }?.let { o.put("days", it) }
        cs.put(o)
    }

    /**
     * Detailansicht: Messwerte mit 7-Tage-Verlauf und Behälter.
     * KH-/PO4-Messgerät (MultiMate) oder ReefManager-Steuerung (Temperatur, pH).
     * Ergebnis: {ok, m:[{k,l,v,u,d,h:[[t,v]…]}], cont:[{n,cur,max,waste,days?}]}. Nicht auf dem Haupt-Thread.
     */
    fun detail(url: String): JSONObject {
        val o = JSONObject().put("url", url)
        val ms = JSONArray(); val cs = JSONArray()
        val kh = Net.getJson(url, "/api/kh/status", 3000)
        val po = Net.getJson(url, "/api/po4/status", 3000)
        if (kh != null || po != null) {
            val ha = if (kh != null) arr(url, "/api/kh/history") else null
            kh?.let {
                num(it, "last_kh")?.let { v -> ms.put(m("kh", "KH", v, "dKH", 2, ha?.let { a -> series(a, "v") })) }
                if (it.optBoolean("ph_enabled")) num(it, "last_ph")?.let { v -> ms.put(m("ph", "pH", v, "", 2, ha?.let { a -> series(a, "p") })) }
            }
            po?.let { num(it, "last_po4")?.let { v -> ms.put(m("po4", "PO₄", v, "mg/l", 3, arr(url, "/api/po4/history")?.let { a -> series(a, "po4") })) } }
            Net.getJson(url, "/api/containers", 3000)?.let { c -> cont(cs, "Reagenz", c.optJSONObject("reagent"), false); cont(cs, "Abwasser", c.optJSONObject("waste"), true) }
        } else {
            val t = Net.getJson(url, "/api/temperature/status", 3000)
            val controls = t?.optJSONArray("controls") ?: return o.put("ok", false)
            val th = binSeries(Net.getBytes(url, "/api/temperature/history.bin"), 6) { it != 0 && it != 0x8000 }
            for (i in 0 until controls.length()) {
                val c = controls.optJSONObject(i) ?: continue
                val v = num(c, "currentTemp") ?: continue
                val x = m("temp", c.optString("name").ifEmpty { "Temperatur" }, v, "°C", 2, if (i == 0) th else null)
                for (key in listOf("targetTemp", "target", "setpoint", "setTemp")) num(c, key)?.let { x.put("set", it) }
                ms.put(x)
            }
            Net.getJson(url, "/api/ph/live", 3000)?.let { p ->
                if (p.optBoolean("success")) num(p, "ph")?.let { v ->
                    ms.put(m("ph", "pH", v, "", 2, binSeries(Net.getBytes(url, "/api/ph/history.bin"), 4) { it in 1..1400 }))
                }
            }
            Net.getJson(url, "/api/containers", 3000)?.optJSONArray("containers")?.let { a ->
                for (i in 0 until a.length()) { val c = a.optJSONObject(i) ?: continue; cont(cs, c.optString("name").ifEmpty { "Behälter ${c.optInt("port")}" }, c, false) }
            }
        }
        return o.put("ok", true).put("m", ms).put("cont", cs)
    }

    private fun isReefManagerPage(html: String?): Boolean {
        val t = html?.lowercase(Locale.ROOT) ?: return false
        return listOf("reefmanager", "reef manager", "reef-manager", "multimate", "flowmanager", "flow manager").any { it in t }
    }

    /** Alle gespeicherten Nicht-Frostfutter-Geräte abfragen und das Ergebnis speichern. */
    fun readAll(ctx: Context): String {
        val p = Prefs(ctx)
        val devs = p.savedDevices
        val res = JSONArray()
        var changed = false
        val list = (0 until devs.length()).map { devs.getJSONObject(it) }.filter { it.optString("kind") !in setOf("ff", "jebao", Plug.KIND) }
        // alle Geräte gleichzeitig abfragen: ein ausgeschaltetes hält die anderen nicht auf
        val pool = java.util.concurrent.Executors.newFixedThreadPool(list.size.coerceIn(1, 6))
        val jobs = list.map { d -> pool.submit<JSONObject> { read(d.optString("name"), d.optString("url"), d.optString("rk")) } }
        pool.shutdown()
        for ((i, d) in list.withIndex()) {
            val r = jobs[i].get()
            res.put(r)
            // erkannte Geräteart merken (Logo in der App auch, wenn das Gerät offline ist)
            var k = r.optString("kind")
            // Ein KH-Messgerät bleibt eins, auch wenn es gerade misst und /api/kh/status zu spät antwortet
            if (k == "reefmanager" && d.optString("rk") == "multimate" && !r.has("led")) { k = "multimate"; r.put("kind", k) }
            if (k != "web" && d.optString("rk") != k) { d.put("rk", k); changed = true }
            else if (k == "web" && d.optString("rk").isNotEmpty()) r.put("kind", d.optString("rk"))
            // LED-Lampe merken, damit die App gleich nach dem Start ihre Übersicht öffnet
            if (r.has("led") && !d.optBoolean("rl")) { d.put("rl", true); changed = true }
            // Messgerät/Steuerung mit Werten (Temperatur, KH, pH, PO4) -> eigene Übersicht in der App
            val its = r.optJSONArray("items")
            if (k != "messgeraet" && !d.optBoolean("rd") && its != null && (0 until its.length()).any { its.optJSONObject(it)?.optString("k") in setOf("temp", "kh", "ph", "po4") }) { d.put("rd", true); changed = true }
        }
        // nur die erkannten Merkmale übernehmen: inzwischen umbenannte oder gelöschte Geräte nicht zurückholen
        val now = p.savedDevices
        if (changed) {
            for (i in 0 until now.length()) { val n = now.getJSONObject(i)
                list.firstOrNull { it.optString("url") == n.optString("url") }?.let { d -> for (k in listOf("rk", "rl", "rd")) if (d.has(k)) n.put(k, d.get(k)) } }
            p.savedDevices = now
        }
        val s = JSONObject().put("time", System.currentTimeMillis()).put("devices", res).toString()
        p.reefJson = s
        return s
    }

    /** Kurztext für Liste/Widget, z.B. „KH 8,10 dKH · pH 8,21“. */
    fun summary(d: JSONObject, max: Int = 3): String {
        val a = d.optJSONArray("items") ?: return ""
        val parts = (0 until minOf(a.length(), max)).map {
            val o = a.getJSONObject(it)
            val v = o.optString("v")
            (if (o.optString("l").length <= 4) o.optString("l") + " " else "") + v + if (o.optBoolean("warn")) " ⚠" else ""
        }
        return parts.joinToString(" · ") + if (d.has("alert")) " ⚠" else ""
    }
}
