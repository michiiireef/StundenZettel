package de.frostfutter.app

import android.content.ContentProvider
import android.content.ContentValues
import android.content.Context
import android.content.Intent
import android.database.Cursor
import android.graphics.Bitmap
import android.net.Uri
import android.os.ParcelFileDescriptor
import java.io.File
import java.io.FileNotFoundException

/**
 * Liefert die Widget-Bilder (Hintergrund, Kreise) in voller Auflösung an den Startbildschirm.
 * Bilder direkt im Widget mitzuschicken ist auf ca. 1 MB begrenzt, deshalb wurden sie vorher stark verkleinert
 * (unscharf). Über diesen Provider lädt der Startbildschirm sie selbst. Nur Apps, denen wir die Leserechte
 * geben (die Startbildschirm-Apps), dürfen lesen.
 */
class WidgetImages : ContentProvider() {
    override fun onCreate() = true

    override fun openFile(uri: Uri, mode: String): ParcelFileDescriptor {
        val name = uri.lastPathSegment ?: throw FileNotFoundException()
        if (!NAME.matches(name)) throw FileNotFoundException()
        val f = File(dir(context!!), name)
        if (!f.exists()) throw FileNotFoundException()
        return ParcelFileDescriptor.open(f, ParcelFileDescriptor.MODE_READ_ONLY)
    }

    override fun getType(uri: Uri) = if (uri.toString().endsWith(".jpg")) "image/jpeg" else "image/png"
    override fun query(u: Uri, p: Array<out String>?, s: String?, a: Array<out String>?, o: String?): Cursor? = null
    override fun insert(uri: Uri, values: ContentValues?): Uri? = null
    override fun delete(uri: Uri, s: String?, a: Array<out String>?) = 0
    override fun update(uri: Uri, v: ContentValues?, s: String?, a: Array<out String>?) = 0

    companion object {
        private val NAME = Regex("^[a-z0-9_]+\\.(png|jpg)$")
        private fun dir(ctx: Context) = File(ctx.filesDir, "wimg").apply { mkdirs() }

        /** Startbildschirm-Apps, die die Bilder laden dürfen */
        private fun homePackages(ctx: Context): List<String> {
            val i = Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_HOME)
            return runCatching {
                @Suppress("DEPRECATION")
                ctx.packageManager.queryIntentActivities(i, 0).map { it.activityInfo.packageName }.distinct()
            }.getOrDefault(emptyList())
        }

        fun has(ctx: Context, name: String) = File(dir(ctx), name).exists()

        /** URI für ein vorhandenes Bild (Leserechte für den Startbildschirm erneuern). */
        fun uri(ctx: Context, name: String): Uri? {
            val homes = homePackages(ctx)
            if (homes.isEmpty()) return null
            val uri = Uri.parse("content://${ctx.packageName}.widgetimg/$name")
            for (pkg in homes) runCatching { ctx.grantUriPermission(pkg, uri, Intent.FLAG_GRANT_READ_URI_PERMISSION) }
            return uri
        }

        /** Bild speichern (falls noch nicht vorhanden) und eine URI dafür liefern; null, wenn kein Startbildschirm Leserechte bekommt. */
        fun put(ctx: Context, name: String, bmp: Bitmap, jpeg: Boolean): Uri? {
            val homes = homePackages(ctx)
            if (homes.isEmpty()) return null
            val f = File(dir(ctx), name)
            if (!f.exists()) {
                val tmp = File(f.path + ".tmp")
                tmp.outputStream().use {
                    if (jpeg) bmp.compress(Bitmap.CompressFormat.JPEG, 92, it) else bmp.compress(Bitmap.CompressFormat.PNG, 100, it)
                }
                tmp.renameTo(f)
            }
            val uri = Uri.parse("content://${ctx.packageName}.widgetimg/$name")
            for (pkg in homes) runCatching { ctx.grantUriPermission(pkg, uri, Intent.FLAG_GRANT_READ_URI_PERMISSION) }
            return uri
        }

        /** Alte Bilder eines Widgets löschen (alles mit dem Präfix, was nicht mehr benutzt wird). */
        fun cleanup(ctx: Context, prefix: String, keep: Set<String>) {
            dir(ctx).listFiles()?.forEach { if (it.name.startsWith(prefix) && it.name !in keep) it.delete() }
        }
    }
}
