package de.frostfutter.app

import android.content.ContentProvider
import android.content.ContentValues
import android.content.Context
import android.content.Intent
import android.database.Cursor
import android.net.Uri
import android.os.Build
import android.os.ParcelFileDescriptor
import android.provider.Settings
import org.json.JSONObject
import java.io.File
import java.io.FileNotFoundException
import java.net.HttpURLConnection
import java.net.URL

/**
 * App-Update aus den GitHub-Releases des Projekts.
 * Ein Release mit Tag "app-<versionCode>" und einer .apk als Anhang gilt als neue Version,
 * wenn <versionCode> größer ist als der der installierten App.
 */
object AppUpdate {
    private const val LATEST = "https://api.github.com/repos/michiiireef/Multi-Display-mate/releases/latest"

    fun installedCode(ctx: Context): Long {
        val pi = ctx.packageManager.getPackageInfo(ctx.packageName, 0)
        return if (Build.VERSION.SDK_INT >= 28) pi.longVersionCode else @Suppress("DEPRECATION") pi.versionCode.toLong()
    }
    fun installedName(ctx: Context): String = ctx.packageManager.getPackageInfo(ctx.packageName, 0).versionName ?: ""

    private fun open(url: String, timeout: Int): HttpURLConnection {
        var u = url
        repeat(5) {
            val c = URL(u).openConnection() as HttpURLConnection
            c.connectTimeout = timeout; c.readTimeout = timeout; c.instanceFollowRedirects = false
            c.setRequestProperty("User-Agent", "Frostfutter-App")
            c.setRequestProperty("Accept", if (u.contains("api.github.com")) "application/vnd.github+json" else "application/octet-stream")
            val code = c.responseCode
            if (code in 300..399) { u = c.getHeaderField("Location") ?: throw java.io.IOException("Weiterleitung ohne Ziel"); c.disconnect(); return@repeat }
            if (code != 200) { c.disconnect(); throw java.io.IOException("HTTP $code") }
            return c
        }
        throw java.io.IOException("Zu viele Weiterleitungen")
    }

    /** Neueste Version prüfen. Ergebnis für die Oberfläche: {ok, neu, code, name, notes, url, size, installed} */
    fun check(ctx: Context): JSONObject {
        val r = JSONObject().put("installed", installedName(ctx)).put("installedCode", installedCode(ctx))
        return try {
            val c = open(LATEST, 8000)
            val j = JSONObject(c.inputStream.bufferedReader().use { it.readText() }); c.disconnect()
            val tag = j.optString("tag_name")
            val code = Regex("^app-(\\d+)$").find(tag)?.groupValues?.get(1)?.toLongOrNull() ?: 0L
            val a = j.optJSONArray("assets")
            var url = ""; var size = 0L
            if (a != null) for (i in 0 until a.length()) {
                val o = a.getJSONObject(i)
                if (o.optString("name").endsWith(".apk")) { url = o.optString("browser_download_url"); size = o.optLong("size"); break }
            }
            r.put("ok", true).put("code", code).put("name", j.optString("name").ifBlank { tag })
                .put("notes", j.optString("body")).put("url", url).put("size", size)
                .put("neu", code > installedCode(ctx) && url.startsWith("https://github.com/"))
        } catch (e: Exception) {
            r.put("ok", false).put("neu", false).put("err", e.message ?: "Fehler")
        }
    }

    fun file(ctx: Context) = File(File(ctx.cacheDir, "update").apply { mkdirs() }, "app.apk")

    /** APK laden; progress(0..100). Wirft bei Fehlern. */
    fun download(ctx: Context, url: String, progress: (Int) -> Unit): File {
        require(url.startsWith("https://github.com/")) { "Unerwartete Adresse" }
        val c = open(url, 20000)
        val len = c.contentLengthLong
        val tmp = File(file(ctx).path + ".part")
        c.inputStream.use { inp ->
            tmp.outputStream().use { out ->
                val buf = ByteArray(64 * 1024); var n: Int; var got = 0L; var last = -1
                while (inp.read(buf).also { n = it } > 0) {
                    out.write(buf, 0, n); got += n
                    val p = if (len > 0) (got * 100 / len).toInt() else -1
                    if (p != last) { last = p; progress(p) }
                }
            }
        }
        c.disconnect()
        val f = file(ctx); f.delete(); if (!tmp.renameTo(f)) throw java.io.IOException("Speichern fehlgeschlagen")
        return f
    }

    /** Darf die App Pakete installieren? Sonst Einstellungsseite öffnen und false. */
    fun canInstall(ctx: Context): Boolean {
        if (Build.VERSION.SDK_INT < 26 || ctx.packageManager.canRequestPackageInstalls()) return true
        ctx.startActivity(Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:" + ctx.packageName)).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))
        return false
    }

    fun install(ctx: Context) {
        val uri = Uri.parse("content://${ctx.packageName}.update/app.apk")
        ctx.startActivity(Intent(Intent.ACTION_VIEW).setDataAndType(uri, "application/vnd.android.package-archive")
            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_ACTIVITY_NEW_TASK))
    }
}

/** Gibt nur die geladene Update-APK an den Paketinstaller frei. */
class UpdateFiles : ContentProvider() {
    override fun onCreate() = true
    private fun f(uri: Uri): File {
        if (uri.lastPathSegment != "app.apk") throw FileNotFoundException()
        return AppUpdate.file(context!!).takeIf { it.exists() } ?: throw FileNotFoundException()
    }
    override fun openFile(uri: Uri, mode: String): ParcelFileDescriptor = ParcelFileDescriptor.open(f(uri), ParcelFileDescriptor.MODE_READ_ONLY)
    override fun getType(uri: Uri) = "application/vnd.android.package-archive"
    override fun query(u: Uri, p: Array<out String>?, s: String?, a: Array<out String>?, o: String?): Cursor? = null
    override fun insert(uri: Uri, values: ContentValues?): Uri? = null
    override fun delete(uri: Uri, s: String?, a: Array<out String>?) = 0
    override fun update(uri: Uri, v: ContentValues?, s: String?, a: Array<out String>?) = 0
}
