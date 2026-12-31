package de.frostfutter.app

import android.app.Activity
import android.app.AlertDialog
import android.content.Context
import java.io.File
import android.os.Handler
import android.os.Looper
import android.widget.LinearLayout
import android.widget.ProgressBar
import android.widget.TextView
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

/**
 * Firmware kabellos auf den Automaten spielen: die in der App enthaltene oder eine neuere, online gefundene
 * (firmware.json im Repository, geprüft auf Größe, SHA-256 und Gerätekennung, gespeichert in filesDir/fw).
 * Je Gerätetyp eine eigene Datei: assets/firmware.bin (Frostfutter), assets/firmware-plankton.bin (Plankton).
 * Es wird immer nur die Firmware angeboten, die zum Typ passt, den das Gerät selbst meldet (status.type).
 */
object Firmware {
    private val ui by lazy { Handler(Looper.getMainLooper()) }

    private fun asset(type: String) = when (type) {
        "plankton" -> "firmware-plankton"
        "messgeraet" -> "firmware-messgeraet"
        else -> "firmware"
    }

    fun label(type: String) = when (type) {
        "plankton" -> "Plankton-Automat"
        "messgeraet" -> "KH/Ca/Mg-Messgerät"
        else -> "Frostfutter-Automat"
    }

    private fun assetVersion(ctx: Context, type: String): String = runCatching {
        JSONObject(ctx.assets.open(asset(type) + ".json").bufferedReader().use { it.readText() }).optString("version")
    }.getOrDefault("")

    private fun dlDir(ctx: Context) = File(ctx.filesDir, "fw").apply { mkdirs() }
    private fun dlBin(ctx: Context, type: String) = File(dlDir(ctx), asset(type) + ".bin")
    private fun dlVersion(ctx: Context, type: String): String = runCatching {
        if (!dlBin(ctx, type).exists()) "" else JSONObject(File(dlDir(ctx), asset(type) + ".json").readText()).optString("version")
    }.getOrDefault("")
    /** true: die online geladene Datei ist neuer als die in der App */
    private fun useDl(ctx: Context, type: String): Boolean { val d = dlVersion(ctx, type); return d.isNotEmpty() && newer(d, assetVersion(ctx, type)) }

    /** Neueste verfügbare Firmware für diesen Gerätetyp (App oder online geladen), "" wenn keine. */
    fun bundledVersion(ctx: Context, type: String = "frostfutter"): String = if (useDl(ctx, type)) dlVersion(ctx, type) else assetVersion(ctx, type)
    fun source(ctx: Context, type: String) = if (useDl(ctx, type)) "online geladen" else "in der App enthalten"

    private val TYPES = listOf("frostfutter", "plankton", "messgeraet")

    /**
     * Online nach neuerer Firmware suchen und sie geprüft speichern.
     * Ergebnis: {ok, err?, list:[{type,label,version,neu,err?}]} (neu = neuer als bisher verfügbar und geladen)
     */
    fun checkOnline(ctx: Context): JSONObject {
        val out = JSONObject(); val list = org.json.JSONArray(); out.put("list", list)
        val (idx, base) = AppUpdate.fetchJson("firmware.json") ?: return out.put("ok", false).put("err", "firmware.json nicht erreichbar")
        out.put("ok", true)
        for (t in TYPES) {
            val o = idx.optJSONObject(t) ?: continue
            val ver = o.optString("version"); val file = o.optString("file")
            val e = JSONObject().put("type", t).put("label", label(t)).put("version", ver).put("neu", false)
            list.put(e)
            if (ver.isEmpty() || !Regex("^[A-Za-z0-9_.-]+\\.bin$").matches(file)) { e.put("err", "Eintrag unvollständig"); continue }
            if (!newer(ver, bundledVersion(ctx, t))) continue
            try {
                val data = AppUpdate.fetchBytes(base + file, o.optLong("size").toInt().coerceAtLeast(0))
                val err = verify(data, t, o.optLong("size"), o.optString("sha256"))
                if (err != null) { e.put("err", err); continue }
                val tmp = File(dlDir(ctx), asset(t) + ".part"); tmp.writeBytes(data)
                if (!tmp.renameTo(dlBin(ctx, t))) { e.put("err", "Speichern fehlgeschlagen"); continue }
                File(dlDir(ctx), asset(t) + ".json").writeText(JSONObject().put("version", ver).put("size", data.size).put("type", t).toString())
                e.put("neu", true)
            } catch (x: Exception) { e.put("err", "Download fehlgeschlagen (${x.message ?: x.javaClass.simpleName})") }
        }
        return out
    }

    /** null = in Ordnung, sonst Grund */
    internal fun verify(d: ByteArray, type: String, size: Long, sha: String): String? {
        if (size <= 0 || d.size.toLong() != size) return "Größe passt nicht (${d.size} statt $size Bytes)"
        if (d.isEmpty() || d[0] != 0xE9.toByte()) return "Keine ESP32-Firmware"
        val h = java.security.MessageDigest.getInstance("SHA-256").digest(d).joinToString("") { "%02x".format(it) }
        if (sha.length != 64 || !h.equals(sha, true)) return "Prüfsumme (SHA-256) passt nicht"
        val m = Regex("@@DEVTYPE=([a-z]{2,16})@@").find(String(d, Charsets.ISO_8859_1))?.groupValues?.get(1)
        if (m != type) return "Firmware ist für ein anderes Gerät (${m ?: "ohne Kennung"})"
        return null
    }

    /** a > b ? (Versionsnummern wie 1.10.2) */
    fun newer(a: String, b: String): Boolean {
        val x = a.split('.').map { it.filter(Char::isDigit).toIntOrNull() ?: 0 }
        val y = b.split('.').map { it.filter(Char::isDigit).toIntOrNull() ?: 0 }
        for (i in 0 until maxOf(x.size, y.size)) {
            val d = x.getOrElse(i) { 0 } - y.getOrElse(i) { 0 }
            if (d != 0) return d > 0
        }
        return false
    }

    /** Fragt nach, lädt hoch und zeigt den Fortschritt. [onDone] nach erfolgreichem Update. */
    fun install(act: Activity, base: String, installed: String?, busy: Boolean, type: String, onDone: () -> Unit) {
        val ver = bundledVersion(act, type)
        if (ver.isEmpty()) return
        val theme = android.R.style.Theme_Material_Dialog_Alert
        val msg = buildString {
            append("${label(type)}-Firmware $ver auf dieses Gerät spielen")
            if (!installed.isNullOrEmpty()) append(" (installiert: $installed)")
            if (type == "messgeraet") {
                append("?\n\nDas Messgerät startet danach neu (ca. 15 s).")
                if (busy) append("\n\n⚠ Das Messgerät misst gerade. Es nimmt das Update erst nach der Messung an.")
            } else {
                append("?\n\nEinstellungen und Kalibrierungen bleiben erhalten. Der Automat startet danach neu (ca. 15 s).")
                if (busy) append("\n\n⚠ Der Automat arbeitet gerade – Pumpe und Rührer werden gestoppt.")
            }
        }
        AlertDialog.Builder(act, theme).setTitle("Firmware-Update").setMessage(msg)
            .setPositiveButton("Installieren") { _, _ -> upload(act, base, ver, type, onDone) }
            .setNegativeButton("Abbrechen", null).show()
    }

    private fun upload(act: Activity, base: String, ver: String, type: String, onDone: () -> Unit) {
        val dp = act.resources.displayMetrics.density
        val bar = ProgressBar(act, null, android.R.attr.progressBarStyleHorizontal).apply { max = 100 }
        val txt = TextView(act).apply { text = "Übertrage …"; textSize = 15f }
        val box = LinearLayout(act).apply {
            orientation = LinearLayout.VERTICAL
            val p = (22 * dp).toInt()
            setPadding(p, p / 2, p, 0)
            addView(txt); addView(bar)
        }
        val dlg = AlertDialog.Builder(act, android.R.style.Theme_Material_Dialog_Alert)
            .setTitle("Firmware $ver").setView(box).setCancelable(false).create()
        dlg.show()
        act.window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        Thread {
            val (ok, answer) = send(act, base, type) { pct ->
                ui.post {
                    bar.progress = pct
                    txt.text = if (pct < 100) "Übertrage … $pct %" else "Wird geprüft und gespeichert …"
                }
            }
            ui.post {
                if (act.isFinishing || act.isDestroyed) return@post
                act.window.clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
                runCatching { dlg.dismiss() }
                if (ok) onDone()
                runCatching { AlertDialog.Builder(act, android.R.style.Theme_Material_Dialog_Alert)
                    .setTitle(if (ok) "✓ Update erfolgreich" else "✗ Update fehlgeschlagen")
                    .setMessage(
                        if (ok) "Das Gerät startet jetzt mit Firmware $ver neu. Die Seite lädt von selbst neu, sobald er wieder antwortet."
                        else "$answer\n\nDie bisherige Firmware läuft unverändert weiter. Bitte WLAN prüfen und nochmal versuchen."
                    )
                    .setPositiveButton("OK", null).show() }
            }
        }.start()
    }

    /** Multipart-Upload an /update wie das Formular der Weboberfläche. */
    private fun send(act: Activity, base: String, type: String, progress: (Int) -> Unit): Pair<Boolean, String> = try {
        val data = if (useDl(act, type)) dlBin(act, type).readBytes() else act.assets.open(asset(type) + ".bin").use { it.readBytes() }
        val b = "----frostfutter" + System.currentTimeMillis()
        val head = "--$b\r\nContent-Disposition: form-data; name=\"firmware\"; filename=\"firmware.bin\"\r\n" +
            "Content-Type: application/octet-stream\r\n\r\n"
        val tail = "\r\n--$b--\r\n"
        val total = head.length + data.size + tail.length
        val c = URL("$base/update").openConnection() as HttpURLConnection
        c.connectTimeout = 6000
        c.readTimeout = 60000
        c.requestMethod = "POST"
        c.doOutput = true
        c.setFixedLengthStreamingMode(total)
        c.setRequestProperty("Content-Type", "multipart/form-data; boundary=$b")
        c.outputStream.use { out ->
            out.write(head.toByteArray())
            var off = 0
            var last = -1
            while (off < data.size) {
                val n = minOf(8192, data.size - off)
                out.write(data, off, n)
                off += n
                val pct = off * 100 / data.size
                if (pct != last) { last = pct; progress(pct) }
            }
            out.write(tail.toByteArray())
        }
        val code = c.responseCode
        val answer = runCatching {
            (if (code == 200) c.inputStream else c.errorStream).bufferedReader().use { it.readText() }
        }.getOrDefault("")
        c.disconnect()
        (code == 200) to answer.ifEmpty { "HTTP $code" }
    } catch (e: Exception) {
        false to "Verbindung unterbrochen (${e.javaClass.simpleName})"
    }
}
