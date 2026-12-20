package de.frostfutter.app

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RadialGradient
import android.graphics.Rect
import android.graphics.RectF
import android.graphics.Shader
import android.util.Base64
import java.io.File
import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToInt

/**
 * Hintergrund des Startbildschirm-Widgets: dasselbe Bild wie in der App (aus der Galerie gewählt),
 * mit Abdunkeln/Weichzeichnen wie in der App, abgerundeten Ecken und einem Verlauf für gute Lesbarkeit.
 * Ohne eigenes Bild: das Meeres-Design der App.
 */
object WidgetBg {
    private fun file(ctx: Context) = File(ctx.filesDir, "widget_bg.jpg")

    /** Bild aus der App übernehmen (data:image/...;base64,...). Leer = eigenes Bild entfernen. */
    fun save(ctx: Context, dataUrl: String?, dim: Int, blur: Int) {
        val p = ctx.getSharedPreferences("frostfutter", Context.MODE_PRIVATE)
        p.edit().putInt("wbgDim", dim.coerceIn(0, 90)).putInt("wbgBlur", blur.coerceIn(0, 20)).apply()
        if (dataUrl == null) return  // nur Einstellungen geändert
        val f = file(ctx)
        if (dataUrl.isEmpty()) { f.delete(); return }
        val b64 = dataUrl.substringAfter(",", "")
        val bytes = runCatching { Base64.decode(b64, Base64.DEFAULT) }.getOrNull() ?: return
        // auf max. 1200 px verkleinern, damit das Widget schnell zeichnet
        val o = BitmapFactory.Options().apply { inJustDecodeBounds = true }
        BitmapFactory.decodeByteArray(bytes, 0, bytes.size, o)
        var sample = 1
        while (max(o.outWidth, o.outHeight) / (sample * 2) >= 1600) sample *= 2
        val bmp = BitmapFactory.decodeByteArray(bytes, 0, bytes.size, BitmapFactory.Options().apply { inSampleSize = sample }) ?: return
        f.outputStream().use { bmp.compress(Bitmap.CompressFormat.JPEG, 92, it) }
        bmp.recycle()
    }

    /** Fertiges Hintergrundbild in Widget-Größe (dp) zeichnen. */
    /** Kennung für den aktuellen Hintergrund (Bild + Einstellungen), um unnötiges Neuzeichnen zu sparen. */
    fun signature(ctx: Context, wDp: Int, hDp: Int): String {
        val p = ctx.getSharedPreferences("frostfutter", Context.MODE_PRIVATE)
        val f = file(ctx)
        val k = "$wDp/$hDp/${if (f.exists()) f.lastModified() else 0}/${p.getInt("wbgDim", 55)}/${p.getInt("wbgBlur", 0)}/v2"
        return Integer.toHexString(k.hashCode())
    }

    fun render(ctx: Context, wDp: Int, hDp: Int, maxPx: Int = 720): Bitmap {
        val dm = ctx.resources.displayMetrics
        // Pixelgröße begrenzen (RemoteViews-Grenze, Speicher)
        var w = (wDp * dm.density).roundToInt().coerceAtLeast(100)
        var h = (hDp * dm.density).roundToInt().coerceAtLeast(100)
        val k = min(1f, maxPx.toFloat() / max(w, h))
        w = (w * k).roundToInt(); h = (h * k).roundToInt()
        val radius = 22 * dm.density * k

        val out = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888)
        val c = Canvas(out)
        val clip = Path().apply { addRoundRect(RectF(0f, 0f, w.toFloat(), h.toFloat()), radius, radius, Path.Direction.CW) }
        c.clipPath(clip)

        val p = ctx.getSharedPreferences("frostfutter", Context.MODE_PRIVATE)
        val dim = p.getInt("wbgDim", 55)
        val blur = p.getInt("wbgBlur", 0)
        val src = file(ctx).takeIf { it.exists() }?.let { BitmapFactory.decodeFile(it.absolutePath) }
        val paint = Paint(Paint.ANTI_ALIAS_FLAG or Paint.FILTER_BITMAP_FLAG)

        if (src != null) {
            // wie in der App: Bild füllt die Fläche (center crop)
            val s = max(w / src.width.toFloat(), h / src.height.toFloat())
            val cw = (w / s).roundToInt(); val ch = (h / s).roundToInt()
            val sx = (src.width - cw) / 2; val sy = (src.height - ch) / 2
            var img = src
            if (blur > 0) {  // Weichzeichnen: stark verkleinern und wieder vergrößern
                val f = 1f / (1 + blur * 0.6f)
                val small = Bitmap.createScaledBitmap(src, max(8, (src.width * f).roundToInt()), max(8, (src.height * f).roundToInt()), true)
                img = Bitmap.createScaledBitmap(small, src.width, src.height, true)
                small.recycle()
            }
            c.drawBitmap(img, Rect(sx, sy, sx + cw, sy + ch), Rect(0, 0, w, h), paint)
            if (img !== src) img.recycle()
            src.recycle()
            c.drawColor(Color.argb((dim * 2.55f).roundToInt(), 2, 13, 22))
        } else {
            // Meeres-Design der App: Tiefenverlauf mit Lichtschein von oben
            paint.shader = LinearGradient(0f, 0f, 0f, h.toFloat(), Color.parseColor("#0B3A55"), Color.parseColor("#020D16"), Shader.TileMode.CLAMP)
            c.drawRect(0f, 0f, w.toFloat(), h.toFloat(), paint)
            paint.shader = RadialGradient(w * 0.25f, -h * 0.1f, max(w, h) * 0.8f,
                Color.argb(70, 53, 214, 255), Color.TRANSPARENT, Shader.TileMode.CLAMP)
            c.drawRect(0f, 0f, w.toFloat(), h.toFloat(), paint)
            paint.shader = RadialGradient(w * 0.9f, h * 1.1f, max(w, h) * 0.6f,
                Color.argb(45, 255, 122, 92), Color.TRANSPARENT, Shader.TileMode.CLAMP)
            c.drawRect(0f, 0f, w.toFloat(), h.toFloat(), paint)
            // ein paar Luftblasen
            paint.shader = null
            paint.style = Paint.Style.STROKE
            paint.strokeWidth = 1.2f * dm.density * k
            val rnd = java.util.Random(7)
            repeat(9) {
                paint.color = Color.argb(40 + rnd.nextInt(50), 180, 235, 255)
                c.drawCircle(w * rnd.nextFloat(), h * rnd.nextFloat(), (3 + rnd.nextInt(7)) * dm.density * k, paint)
            }
            paint.style = Paint.Style.FILL
        }
        // Lesbarkeit: oben und unten leicht abdunkeln
        paint.shader = LinearGradient(0f, 0f, 0f, h.toFloat(),
            intArrayOf(Color.argb(90, 0, 0, 0), Color.TRANSPARENT, Color.argb(110, 0, 0, 0)), floatArrayOf(0f, 0.45f, 1f), Shader.TileMode.CLAMP)
        c.drawRect(0f, 0f, w.toFloat(), h.toFloat(), paint)
        paint.shader = null
        // feiner Leuchtrand wie die Karten der App
        paint.style = Paint.Style.STROKE
        paint.strokeWidth = 1.5f * dm.density * k
        paint.color = Color.argb(70, 53, 214, 255)
        val inset = paint.strokeWidth / 2
        c.drawRoundRect(RectF(inset, inset, w - inset, h - inset), radius, radius, paint)
        return out
    }
}
