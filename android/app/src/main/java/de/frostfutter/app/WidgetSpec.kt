package de.frostfutter.app

import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.Path
import android.graphics.Shader
import org.json.JSONObject
import kotlin.math.exp
import kotlin.math.max
import kotlin.math.roundToInt

/** Lichtspektrum einer ReefManager-LED als Bild fürs Widget (gleiche Berechnung wie auf der Aquarium-Karte). */
object WidgetSpec {
    private const val X0 = 380.0
    private const val X1 = 780.0

    fun nmColor(l: Double): Int {
        var r = 0.0; var g = 0.0; var b = 0.0
        when {
            l < 440 -> { r = -(l - 440) / 60; b = 1.0 }
            l < 490 -> { g = (l - 440) / 50; b = 1.0 }
            l < 510 -> { g = 1.0; b = -(l - 510) / 20 }
            l < 580 -> { r = (l - 510) / 70; g = 1.0 }
            l < 645 -> { r = 1.0; g = -(l - 645) / 65 }
            else -> r = 1.0
        }
        val f = if (l < 420) .3 + .7 * (l - 380) / 40 else if (l > 700) .3 + .7 * (780 - l) / 80 else 1.0
        fun c(v: Double) = (255 * (v * f).coerceIn(0.0, 1.0)).roundToInt()
        return Color.rgb(c(r), c(g), c(b))
    }

    /** Kurve (0..1) in 4-nm-Schritten, null wenn das Licht aus ist. */
    fun curve(led: JSONObject): DoubleArray? {
        val pk = led.optJSONArray("pk") ?: return null
        val n = ((X1 - X0) / 4).toInt() + 1
        val y = DoubleArray(n)
        var mx = 0.0
        for (i in 0 until n) {
            val l = X0 + i * 4
            var v = 0.0
            for (k in 0 until pk.length()) {
                val p = pk.optJSONObject(k) ?: continue
                val s = p.optDouble("f", 25.0) / 2.3548
                val d = l - p.optDouble("nm")
                v += p.optDouble("i") * exp(-(d * d) / (2 * s * s))
            }
            y[i] = max(0.0, v); mx = max(mx, y[i])
        }
        if (mx <= 0) return null
        for (i in 0 until n) y[i] /= mx
        return y
    }

    fun signature(led: JSONObject, w: Int, h: Int) = (led.optJSONArray("pk")?.toString() + led.optJSONArray("ch")?.toString() + "$w.$h").hashCode()

    /** Bild: Kurve mit Regenbogenverlauf, darunter die Kanäle mit Helligkeit. */
    fun render(name: String, led: JSONObject, w: Int, h: Int, density: Float): Bitmap {
        val bmp = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888)
        val c = Canvas(bmp)
        val dp = density
        val txt = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = Color.WHITE; textSize = 12 * dp; setShadowLayer(3 * dp, 0f, dp, Color.argb(180, 0, 0, 0)) }
        val mut = Paint(txt).apply { color = Color.parseColor("#B5D4E6"); textSize = 11 * dp }
        val head = 16 * dp
        c.drawText(name, 0f, 12 * dp, mut)
        led.optDouble("w", Double.NaN).takeIf { it.isFinite() }?.let {
            val t = "${it.roundToInt()} W"
            c.drawText(t, w - txt.measureText(t), 12 * dp, txt)
        }
        // Kanäle (eine Zeile, Rest abschneiden)
        val ch = led.optJSONArray("ch")
        val legendH = 16 * dp
        val chartTop = head + 2 * dp
        val chartBot = h - legendH - 12 * dp
        val y = curve(led)
        if (y == null) {
            c.drawText("Licht aus", 0f, (chartTop + chartBot) / 2 + 4 * dp, txt)
        } else {
            val grad = LinearGradient(0f, 0f, w.toFloat(), 0f, IntArray(21) { nmColor(X0 + it * 20) }, null, Shader.TileMode.CLAMP)
            val path = Path()
            for (i in y.indices) {
                val x = (i * 4 / (X1 - X0) * w).toFloat()
                val yy = (chartBot - y[i] * (chartBot - chartTop)).toFloat()
                if (i == 0) path.moveTo(x, yy) else path.lineTo(x, yy)
            }
            val fill = Path(path).apply { lineTo(w.toFloat(), chartBot); lineTo(0f, chartBot); close() }
            c.drawPath(fill, Paint(Paint.ANTI_ALIAS_FLAG).apply { shader = grad; alpha = 95 })
            c.drawPath(path, Paint(Paint.ANTI_ALIAS_FLAG).apply { shader = grad; style = Paint.Style.STROKE; strokeWidth = 2.4f * dp; strokeJoin = Paint.Join.ROUND })
            for (l in listOf(400, 500, 600, 700)) {
                val t = l.toString(); val x = ((l - X0) / (X1 - X0) * w).toFloat() - mut.measureText(t) / 2
                c.drawText(t, x, chartBot + 11 * dp, mut.apply { textSize = 9 * dp })
            }
            mut.textSize = 11 * dp
        }
        if (ch != null) {
            var x = 0f
            val yb = h - 3 * dp
            val dot = Paint(Paint.ANTI_ALIAS_FLAG)
            for (i in 0 until ch.length()) {
                val o = ch.optJSONObject(i) ?: continue
                val label = o.optString("n") + " "
                val pct = "${o.optDouble("b").roundToInt()} %"
                val need = 12 * dp + mut.measureText(label) + txt.measureText(pct) + 10 * dp
                if (x + need > w) break
                dot.color = runCatching { Color.parseColor(o.optString("c")) }.getOrDefault(Color.WHITE)
                c.drawCircle(x + 4 * dp, yb - 4 * dp, 4 * dp, dot)
                x += 12 * dp
                c.drawText(label, x, yb, mut); x += mut.measureText(label)
                c.drawText(pct, x, yb, txt); x += txt.measureText(pct) + 10 * dp
            }
        }
        return bmp
    }
}
