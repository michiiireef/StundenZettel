package de.frostfutter.app

import android.content.ContentProvider
import android.content.ContentValues
import android.content.Context
import android.database.Cursor
import android.database.MatrixCursor
import android.net.Uri
import android.os.ParcelFileDescriptor
import android.provider.OpenableColumns
import java.io.ByteArrayOutputStream
import java.io.File
import java.io.FileNotFoundException
import java.net.HttpURLConnection
import java.net.URL
import java.util.Collections

/**
 * „Schnittstelle aufzeichnen“: Während die Weboberfläche eines fremden Geräts (z.B. ReefManager-LED) offen ist,
 * merkt sich die App, welche Adressen die Seite abfragt. Danach entsteht ein Textbericht mit der Startseite,
 * ihren Skripten und den Antworten dieser Adressen. Nur lesende Abfragen (GET), nichts wird verändert.
 */
object Recorder {
    @Volatile var seen: MutableSet<String>? = null

    private fun hostOf(u: String) = runCatching { java.net.URI(u).host }.getOrNull() ?: ""
    private fun pathOf(u: String) = runCatching { java.net.URI(u).path }.getOrNull() ?: ""

    fun note(method: String, url: String) {
        seen?.add("$method $url")
    }

    private val STATIC = Regex("\\.(png|jpe?g|gif|svg|ico|webp|woff2?|ttf|css)(\\?.*)?$", RegexOption.IGNORE_CASE)
    // Diese Adressen nie abfragen: könnten etwas verändern oder Zugangsdaten enthalten
    private val UNSAFE = Regex("set|save|write|reboot|restart|reset|update|upload|delete|remove|factory|ota|wifi|wlan|pass|cred|token|config|scan|calib|start|stop|toggle|feed|dose|test", RegexOption.IGNORE_CASE)
    private val GUESS = listOf("/api/status", "/api/led", "/api/led/status", "/api/led/live", "/api/led/state", "/api/led/channels",
        "/api/spectrum", "/api/led/spectrum", "/api/channels", "/api/light", "/api/light/status", "/api/info", "/status", "/json", "/data.json")

    private fun get(url: String, limit: Int): Pair<Int, String>? = try {
        val c = URL(url).openConnection() as HttpURLConnection
        c.connectTimeout = 3000; c.readTimeout = 4000
        try {
            val code = c.responseCode
            val s = (if (code < 400) c.inputStream else c.errorStream) ?: return code to ""
            val o = ByteArrayOutputStream()
            s.use { st -> val b = ByteArray(8192); while (o.size() < limit) { val n = st.read(b); if (n < 0) break; o.write(b, 0, n) } }
            val t = String(o.toByteArray(), Charsets.UTF_8)
            code to (if (o.size() >= limit) t.take(limit) + "\n…(gekürzt)" else t)
        } finally { c.disconnect() }
    } catch (e: Exception) { null }

    /** Bericht erstellen (im Hintergrund aufrufen). */
    fun report(base: String, recorded: Collection<String>): String {
        val host = hostOf(base)
        val sb = StringBuilder()
        sb.append("Schnittstellen-Bericht für ").append(base).append("\n(erstellt von der Frostfutter-App)\n\n")
        sb.append("=== Von der Seite abgefragte Adressen ===\n")
        recorded.sorted().forEach { sb.append(it).append('\n') }
        val texts = ArrayList<String>()
        sb.append("\n=== Startseite ===\n")
        val home = get("$base/", 400_000)
        sb.append(home?.second ?: "(nicht erreichbar)").append('\n')
        home?.second?.let { texts.add(it) }
        // Skripte der Seite
        val scripts = LinkedHashSet<String>()
        Regex("<script[^>]+src=[\"']([^\"']+)[\"']", RegexOption.IGNORE_CASE).findAll(home?.second ?: "").forEach { scripts.add(it.groupValues[1]) }
        recorded.map { it.substringAfter(' ') }.filter { it.substringBefore('?').endsWith(".js") }.forEach { scripts.add(it) }
        for (s in scripts.take(12)) {
            val u = if (s.startsWith("http")) s else base + (if (s.startsWith("/")) s else "/$s")
            if (hostOf(u) != host) continue
            sb.append("\n=== Skript ").append(u).append(" ===\n")
            val r = get(u, 400_000)
            sb.append(r?.second ?: "(nicht erreichbar)").append('\n')
            r?.second?.let { texts.add(it) }
        }
        // Datenadressen: abgefragte GETs, in den Skripten genannte /api/-Pfade, übliche Namen
        val eps = LinkedHashSet<String>()
        recorded.filter { it.startsWith("GET ") }.map { it.substring(4) }
            .filter { hostOf(it) == host && !STATIC.containsMatchIn(it) && !it.substringBefore('?').endsWith(".js") && it.trimEnd('/') != base.trimEnd('/') }
            .forEach { eps.add(it) }
        val apiRe = Regex("[\"'`](/(?:api|json|data|status|led|light)[A-Za-z0-9_./-]*)")
        texts.forEach { t -> apiRe.findAll(t).forEach { eps.add(base + it.groupValues[1]) } }
        GUESS.forEach { eps.add(base + it) }
        sb.append("\n=== Antworten der Datenadressen (nur lesend) ===\n")
        var n = 0
        for (u in eps) {
            val path = pathOf(u)
            if (UNSAFE.containsMatchIn(path)) { sb.append("\n--- ").append(u).append(" (übersprungen)\n"); continue }
            if (++n > 40) break
            val r = get(u, 12_000)
            sb.append("\n--- GET ").append(u).append(" → ").append(r?.first ?: "keine Antwort").append('\n')
            if (r != null && r.first in 200..299) sb.append(r.second).append('\n')
        }
        return sb.toString()
    }

    fun newSet(): MutableSet<String> = Collections.synchronizedSet(LinkedHashSet())

    fun file(ctx: Context, name: String) = File(File(ctx.cacheDir, "share").apply { mkdirs() }, name)
    fun uri(ctx: Context, name: String): Uri = Uri.parse("content://${ctx.packageName}.share/$name")
}

/** Gibt Berichte aus cacheDir/share zum Teilen frei (nur mit erteiltem Leserecht). */
class ShareFiles : ContentProvider() {
    private val NAME = Regex("^[A-Za-z0-9_.-]+\\.txt$")
    override fun onCreate() = true
    private fun f(uri: Uri): File {
        val name = uri.lastPathSegment ?: throw FileNotFoundException()
        if (!NAME.matches(name)) throw FileNotFoundException()
        return Recorder.file(context!!, name).takeIf { it.exists() } ?: throw FileNotFoundException()
    }
    override fun openFile(uri: Uri, mode: String): ParcelFileDescriptor = ParcelFileDescriptor.open(f(uri), ParcelFileDescriptor.MODE_READ_ONLY)
    override fun getType(uri: Uri) = "text/plain"
    override fun query(u: Uri, p: Array<out String>?, s: String?, a: Array<out String>?, o: String?): Cursor {
        val file = f(u)
        return MatrixCursor(arrayOf(OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE)).apply { addRow(arrayOf<Any>(file.name, file.length())) }
    }
    override fun insert(uri: Uri, values: ContentValues?): Uri? = null
    override fun delete(uri: Uri, s: String?, a: Array<out String>?) = 0
    override fun update(uri: Uri, v: ContentValues?, s: String?, a: Array<out String>?) = 0
}
