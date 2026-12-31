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
 * App-Update aus dem GitHub-Repository des Projekts.
 * app-update.json im Repository ({code, name, notes, apk}) beschreibt die neueste Version; die APK liegt daneben.
 * Gesucht wird zuerst im Entwicklungszweig, dann in main.
 */
object AppUpdate {
    // Repository heißt jetzt StundenZettel; der alte Name bleibt als Ersatz (GitHub leitet um)
    private val REPOS = listOf("https://raw.githubusercontent.com/michiiireef/StundenZettel/", "https://raw.githubusercontent.com/michiiireef/Multi-Display-mate/")
    private val BRANCHES = listOf("claude/tender-ride-jpdy5d", "main")
    private fun bases() = REPOS.flatMap { r -> BRANCHES.map { r + it + "/" } }
    fun trusted(url: String) = REPOS.any { url.startsWith(it) }

    /** JSON-Datei aus dem Repository: (Inhalt, Basisadresse des Fundorts) */
    fun fetchJson(name: String): Pair<JSONObject, String>? {
        for (b in bases()) try {
            val c = open(b + name + "?t=" + System.currentTimeMillis() / 60000, 8000)
            val j = JSONObject(c.inputStream.bufferedReader().use { it.readText() }); c.disconnect()
            return j to b
        } catch (_: Exception) {}
        return null
    }

    fun fetchBytes(url: String, expect: Int): ByteArray {
        require(trusted(url)) { "Unerwartete Adresse" }
        val c = open(url, 20000)
        val bytes = c.inputStream.use { it.readBytes() }; c.disconnect()
        if (expect > 0 && bytes.size != expect) throw java.io.IOException("unvollständig")
        return bytes
    }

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
            c.setRequestProperty("Cache-Control", "no-cache")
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
        val (j, base) = fetchJson("app-update.json") ?: return r.put("ok", false).put("neu", false).put("err", "app-update.json nicht erreichbar")
        val code = j.optLong("code"); val apk = j.optString("apk")
        if (code <= 0 || !Regex("^[A-Za-z0-9_.-]+\\.apk$").matches(apk)) return r.put("ok", false).put("neu", false).put("err", "app-update.json unvollständig")
        return r.put("ok", true).put("code", code).put("name", j.optString("name")).put("notes", j.optString("notes"))
            .put("url", base + apk).put("size", j.optLong("size")).put("neu", code > installedCode(ctx))
    }

    fun file(ctx: Context) = File(File(ctx.cacheDir, "update").apply { mkdirs() }, "app.apk")

    /** APK laden; progress(0..100). Wirft bei Fehlern. */
    fun download(ctx: Context, url: String, progress: (Int) -> Unit): File {
        require(trusted(url)) { "Unerwartete Adresse" }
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
