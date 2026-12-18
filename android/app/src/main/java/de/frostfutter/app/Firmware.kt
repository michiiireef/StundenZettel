package de.frostfutter.app

import android.app.Activity
import android.app.AlertDialog
import android.os.Handler
import android.os.Looper
import android.widget.LinearLayout
import android.widget.ProgressBar
import android.widget.TextView
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

/** In der App enthaltene Firmware (assets/firmware.bin) kabellos auf den Automaten spielen. */
object Firmware {
    private val ui = Handler(Looper.getMainLooper())

    /** Version der mitgelieferten Firmware, "" wenn keine enthalten ist. */
    fun bundledVersion(act: Activity): String = runCatching {
        JSONObject(act.assets.open("firmware.json").bufferedReader().use { it.readText() }).optString("version")
    }.getOrDefault("")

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
    fun install(act: Activity, base: String, installed: String?, busy: Boolean, onDone: () -> Unit) {
        val ver = bundledVersion(act)
        if (ver.isEmpty()) return
        val theme = android.R.style.Theme_Material_Dialog_Alert
        val msg = buildString {
            append("Firmware $ver auf den Automaten spielen")
            if (!installed.isNullOrEmpty()) append(" (installiert: $installed)")
            append("?\n\nEinstellungen und Kalibrierungen bleiben erhalten. Der Automat startet danach neu (ca. 15 s).")
            if (busy) append("\n\n⚠ Der Automat arbeitet gerade – Pumpe und Rührer werden gestoppt.")
        }
        AlertDialog.Builder(act, theme).setTitle("Firmware-Update").setMessage(msg)
            .setPositiveButton("Installieren") { _, _ -> upload(act, base, ver, onDone) }
            .setNegativeButton("Abbrechen", null).show()
    }

    private fun upload(act: Activity, base: String, ver: String, onDone: () -> Unit) {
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
            val (ok, answer) = send(act, base) { pct ->
                ui.post {
                    bar.progress = pct
                    txt.text = if (pct < 100) "Übertrage … $pct %" else "Wird geprüft und gespeichert …"
                }
            }
            ui.post {
                act.window.clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
                dlg.dismiss()
                AlertDialog.Builder(act, android.R.style.Theme_Material_Dialog_Alert)
                    .setTitle(if (ok) "✓ Update erfolgreich" else "✗ Update fehlgeschlagen")
                    .setMessage(
                        if (ok) "Der Automat startet jetzt mit Firmware $ver neu. Die Seite lädt in ca. 15 s neu."
                        else "$answer\n\nDie bisherige Firmware läuft unverändert weiter. Bitte WLAN prüfen und nochmal versuchen."
                    )
                    .setPositiveButton("OK", null).show()
                if (ok) onDone()
            }
        }.start()
    }

    /** Multipart-Upload an /update wie das Formular der Weboberfläche. */
    private fun send(act: Activity, base: String, progress: (Int) -> Unit): Pair<Boolean, String> = try {
        val data = act.assets.open("firmware.bin").use { it.readBytes() }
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
