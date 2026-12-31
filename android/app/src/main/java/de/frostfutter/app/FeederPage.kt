package de.frostfutter.app

import android.content.Context
import android.webkit.WebResourceResponse
import org.json.JSONObject
import java.io.File

/**
 * Seite der Futterautomaten direkt aus der App liefern (statt ~140 KB vom ESP32 zu laden).
 * Die Seite muss zur Firmware des Geräts passen: mitgeliefert (assets/feeder.html) oder einmal vom Gerät geholt.
 */
object FeederPage {
    private val VER = Regex("[0-9][0-9A-Za-z.\\-]{0,15}")
    private var bundled: String? = null

    private fun bundledFw(ctx: Context): String = bundled ?: runCatching {
        JSONObject(ctx.assets.open("feeder.json").bufferedReader().use { it.readText() }).optString("fw")
    }.getOrDefault("").also { bundled = it }

    private fun file(ctx: Context, type: String, fw: String) = File(File(ctx.filesDir, "ui"), "$type-$fw.html")

    fun has(ctx: Context, type: String, fw: String): Boolean =
        VER.matches(fw) && (fw == bundledFw(ctx) || file(ctx, type, fw).length() > 10_000)

    /** Seite mit vorangestelltem Schnellstart-Skript oder null (dann lädt die WebView normal vom Gerät). */
    fun html(ctx: Context, type: String, fw: String): String? {
        if (!has(ctx, type, fw)) return null
        return runCatching {
            val f = file(ctx, type, fw)
            val h = if (fw == bundledFw(ctx)) ctx.assets.open("feeder.html").bufferedReader().use { it.readText() } else f.readText()
            val js = ctx.assets.open("feeder-shim.js").bufferedReader().use { it.readText() }
            inject(h, "window.FF_PAGE_FW=${JSONObject.quote(fw)};\n$js")
        }.getOrNull()
    }

    internal fun inject(html: String, js: String): String? {
        val i = html.indexOf("<head>")
        return if (i < 0) null else html.substring(0, i + 6) + "<script>" + js + "</script>" + html.substring(i + 6)
    }

    /** Andere Firmware-Version: Seite einmal vom Gerät holen und merken. Nicht auf dem UI-Thread. */
    fun fetch(ctx: Context, base: String, type: String, fw: String): Boolean {
        if (!VER.matches(fw) || !type.matches(Regex("[a-z]{2,16}"))) return false
        if (has(ctx, type, fw)) return true
        val b = Net.request(base, "/", timeoutMs = 8000)?.takeIf { it.code == 200 }?.body ?: return false
        // nur vollständige Seiten mit den Namen, die das Schnellstart-Skript braucht
        if (!b.contains("<head>") || !b.trimEnd().endsWith("</html>") || !b.contains("/api/status") || !b.contains("function render(")) return false
        return runCatching {
            val f = file(ctx, type, fw); f.parentFile?.mkdirs()
            f.parentFile?.listFiles()?.filter { it.name.startsWith("$type-") }?.sortedBy { it.lastModified() }?.dropLast(2)?.forEach { it.delete() }
            val t = File(f.path + ".tmp"); t.writeText(b); t.renameTo(f)
        }.getOrDefault(false)
    }

    fun response(body: ByteArray, mime: String) =
        WebResourceResponse(mime, "utf-8", 200, "OK", mapOf("Cache-Control" to "no-store"), body.inputStream())
}
