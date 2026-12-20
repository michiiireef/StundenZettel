package de.frostfutter.app

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BlurMaskFilter
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Matrix
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.SweepGradient
import android.graphics.Typeface
import kotlin.math.roundToInt

/** Kreis-Anzeigen fürs Widget (Vorrat, Temperatur, Kühlung, Lüfter), scharf in Bildschirmauflösung gezeichnet. */
object WidgetRings {
    /**
     * @param frac  Füllgrad 0..1 (NaN = kein Wert, nur leerer Ring)
     * @param c1,c2 Farbverlauf des Bogens
     * @param value großer Text in der Mitte, @param unit kleiner Text darunter
     */
    data class Ring(val frac: Float, val c1: Int, val c2: Int, val value: String, val unit: String)

    fun render(ctx: Context, r: Ring, sizeDp: Int = 68): Bitmap {
        val d = ctx.resources.displayMetrics.density
        val s = (sizeDp * d).roundToInt().coerceIn(96, 400)
        val bmp = Bitmap.createBitmap(s, s, Bitmap.Config.ARGB_8888)
        val c = Canvas(bmp)
        val stroke = s * 0.095f
        val pad = stroke * 1.2f
        val box = RectF(pad, pad, s - pad, s - pad)
        val p = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.STROKE; strokeWidth = stroke; strokeCap = Paint.Cap.ROUND }

        // dunkle Scheibe hinter dem Ring, damit er auf jedem Foto lesbar ist
        val disc = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = Color.argb(110, 2, 13, 22) }
        c.drawCircle(s / 2f, s / 2f, s / 2f - pad / 2, disc)

        // Spur
        p.color = Color.argb(55, 255, 255, 255)
        c.drawArc(box, 135f, 270f, false, p)

        // Bogen mit Verlauf und Leuchten (270°-Tacho, unten offen)
        val f = if (r.frac.isNaN()) 0f else r.frac.coerceIn(0f, 1f)
        if (f > 0.005f) {
            val sweep = 270f * f
            val g = SweepGradient(s / 2f, s / 2f, intArrayOf(r.c1, r.c2, r.c2), floatArrayOf(0f, 0.75f, 1f))
            g.setLocalMatrix(Matrix().apply { setRotate(130f, s / 2f, s / 2f) })
            val glow = Paint(p).apply { shader = g; maskFilter = BlurMaskFilter(stroke * 0.9f, BlurMaskFilter.Blur.NORMAL); alpha = 150 }
            c.drawArc(box, 135f, sweep, false, glow)
            p.shader = g
            c.drawArc(box, 135f, sweep, false, p)
            p.shader = null
            // Endpunkt hervorheben
            val a = Math.toRadians((135f + sweep).toDouble())
            val rad = box.width() / 2
            val dot = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = Color.WHITE }
            c.drawCircle(s / 2f + (rad * Math.cos(a)).toFloat(), s / 2f + (rad * Math.sin(a)).toFloat(), stroke * 0.28f, dot)
        }

        // Texte
        val tv = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            color = Color.WHITE; textAlign = Paint.Align.CENTER; typeface = Typeface.create(Typeface.DEFAULT, Typeface.BOLD)
            textSize = s * (if (r.value.length > 4) 0.22f else 0.27f)
            setShadowLayer(s * 0.02f, 0f, s * 0.01f, Color.argb(160, 0, 0, 0))
        }
        val tu = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            color = Color.parseColor("#B5D4E6"); textAlign = Paint.Align.CENTER; textSize = s * 0.13f
        }
        val cy = s / 2f + tv.textSize * 0.33f - (if (r.unit.isNotEmpty()) s * 0.04f else 0f)
        c.drawText(r.value, s / 2f, cy, tv)
        if (r.unit.isNotEmpty()) c.drawText(r.unit, s / 2f, cy + tu.textSize * 1.25f, tu)
        return bmp
    }

    // Farben passend zur App
    val CYAN = Color.parseColor("#35D6FF")
    val TEAL = Color.parseColor("#3FE0A0")
    val ICE = Color.parseColor("#7FE8FF")
    val BLUE = Color.parseColor("#2F7BFF")
    val ORANGE = Color.parseColor("#FFB347")
    val RED = Color.parseColor("#FF5C6C")
    val CORAL = Color.parseColor("#FF7A5C")
    val GREY = Color.parseColor("#6F8796")
}
