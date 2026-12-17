package de.frostfutter.app

import android.app.PendingIntent
import android.appwidget.AppWidgetManager
import android.appwidget.AppWidgetProvider
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.graphics.Color
import android.os.Bundle
import android.view.View
import android.widget.RemoteViews
import org.json.JSONObject
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import kotlin.math.roundToInt

/** Startbildschirm-Widget: was der Automat gerade macht, Futtervorrat, Temperatur, nächste Fütterung. */
class StatusWidget : AppWidgetProvider() {

    override fun onUpdate(ctx: Context, mgr: AppWidgetManager, ids: IntArray) {
        renderAll(ctx)
        refreshAsync(ctx)
    }

    override fun onAppWidgetOptionsChanged(ctx: Context, mgr: AppWidgetManager, id: Int, opts: Bundle) {
        render(ctx, mgr, id)
    }

    override fun onEnabled(ctx: Context) = AlarmJob.reschedule(ctx)
    override fun onDisabled(ctx: Context) = AlarmJob.reschedule(ctx)

    override fun onReceive(ctx: Context, intent: Intent) {
        super.onReceive(ctx, intent)
        if (intent.action == ACTION_REFRESH) {
            Prefs(ctx).widgetBusy = true
            renderAll(ctx)
            refreshAsync(ctx)
        }
    }

    private fun refreshAsync(ctx: Context) {
        val pending = goAsync()
        Thread {
            try { refresh(ctx.applicationContext, null) } finally { pending.finish() }
        }.start()
    }

    companion object {
        const val ACTION_REFRESH = "de.frostfutter.app.WIDGET_REFRESH"

        fun hasWidgets(ctx: Context): Boolean =
            AppWidgetManager.getInstance(ctx).getAppWidgetIds(ComponentName(ctx, StatusWidget::class.java)).isNotEmpty()

        /** Status holen, speichern und alle Widgets neu zeichnen. Nicht auf dem Haupt-Thread aufrufen. */
        fun refresh(ctx: Context, network: android.net.Network?, status: JSONObject? = null) {
            val p = Prefs(ctx)
            val url = p.url
            val s = status ?: url?.let { Net.status(it, 5000, network) }
            if (s != null) {
                p.widgetJson = s.toString()
                p.widgetTime = System.currentTimeMillis()
                p.widgetOk = true
            } else if (url != null) p.widgetOk = false
            p.widgetBusy = false
            renderAll(ctx)
            // Während einer Dosierung öfter aktualisieren
            if (s != null && s.optString("phase", "idle") != "idle" && hasWidgets(ctx)) AlarmJob.scheduleQuick(ctx)
        }

        fun renderAll(ctx: Context) {
            val mgr = AppWidgetManager.getInstance(ctx)
            for (id in mgr.getAppWidgetIds(ComponentName(ctx, StatusWidget::class.java))) render(ctx, mgr, id)
        }

        private fun render(ctx: Context, mgr: AppWidgetManager, id: Int) {
            val w = mgr.getAppWidgetOptions(id).getInt(AppWidgetManager.OPTION_APPWIDGET_MIN_WIDTH, 250)
            val small = w < 200
            val v = RemoteViews(ctx.packageName, if (small) R.layout.widget_small else R.layout.widget_wide)
            fill(ctx, v, small)
            val open = PendingIntent.getActivity(
                ctx, 0, Intent(ctx, MainActivity::class.java), PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
            )
            v.setOnClickPendingIntent(R.id.root, open)
            val ref = PendingIntent.getBroadcast(
                ctx, 1, Intent(ctx, StatusWidget::class.java).setAction(ACTION_REFRESH),
                PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
            )
            v.setOnClickPendingIntent(R.id.refresh, ref)
            mgr.updateAppWidget(id, v)
        }

        private fun fill(ctx: Context, v: RemoteViews, small: Boolean) {
            val p = Prefs(ctx)
            val json = p.widgetJson
            if (p.url == null || json == null) {
                v.setTextViewText(R.id.phase, if (p.url == null) "App öffnen" else "Lade …")
                v.setTextViewText(R.id.res, if (small) "–" else "")
                v.setTextViewText(R.id.temp, if (p.url == null) "Automat in der App verbinden" else "")
                v.setTextViewText(R.id.next, "")
                v.setTextViewText(R.id.stamp, "")
                if (small) v.setTextViewText(R.id.resSub, "")
                v.setInt(R.id.dot, "setColorFilter", Color.GRAY)
                v.setProgressBar(R.id.bar, 100, 0, false)
                return
            }
            val s = JSONObject(json)
            val phase = s.optString("phase", "idle")
            val alarm = s.optBoolean("alarm")
            val res = s.optJSONObject("res") ?: JSONObject()
            val low = res.optBoolean("low")

            // Phase
            val prog = (s.optDouble("progress", 0.0) * 100).roundToInt().coerceIn(0, 100)
            var text = s.optString("phaseText", "Bereit")
            if (phase != "idle" && prog > 0) text += " · $prog %"
            if (phase == "idle" && alarm) text = "⚠ Alarm"
            v.setTextViewText(R.id.phase, text)
            v.setViewVisibility(R.id.runBar, if (phase != "idle") View.VISIBLE else View.GONE)
            v.setProgressBar(R.id.runBar, 100, prog, false)

            // Vorrat
            val rem = res.optDouble("remaining", 0.0)
            val cap = res.optDouble("capacity", 0.0)
            val pct = if (cap > 0) (rem / cap * 100).roundToInt().coerceIn(0, 100) else -1
            if (small) {
                v.setTextViewText(R.id.res, if (pct >= 0) "$pct %" else fmtMl(rem))
                v.setTextViewText(R.id.resSub, "Vorrat · ${fmtMl(rem)}" + if (low) " · niedrig" else "")
            } else {
                v.setTextViewText(R.id.res, fmtMl(rem) + (if (pct >= 0) " · $pct %" else "") + if (low) "  ⚠" else "")
            }
            v.setViewVisibility(R.id.bar, if (low) View.GONE else View.VISIBLE)
            v.setViewVisibility(R.id.barLow, if (low) View.VISIBLE else View.GONE)
            v.setProgressBar(R.id.bar, 100, pct.coerceAtLeast(0), false)
            v.setProgressBar(R.id.barLow, 100, pct.coerceAtLeast(0), false)

            // Temperatur (erster aktiver Fühler = Kältekammer)
            var temp = ""
            s.optJSONArray("ntc")?.let { a ->
                for (i in 0 until a.length()) {
                    val n = a.getJSONObject(i)
                    if (!n.optBoolean("enabled")) continue
                    temp = if (n.optBoolean("fault") || !n.has("t")) "❄ Fühlerfehler"
                    else "❄ " + String.format(Locale.GERMANY, "%.1f °C", n.optDouble("t"))
                    break
                }
            }
            s.optJSONObject("cool")?.let { c ->
                if (c.optBoolean("enabled") && !small) {
                    val pw = c.optDouble("pwr", -1.0)
                    if (pw >= 0) temp += " · Kühlung ${pw.roundToInt()} %"
                }
            }
            v.setTextViewText(R.id.temp, temp)
            val next = s.optString("nextDose")
            v.setTextViewText(R.id.next, if (next.isNotEmpty() && next != "–") "Nächste: $next" else "Heute ${fmtMl(s.optDouble("todayMl", 0.0))}")

            // Zeitstempel und Statuspunkt
            val time = SimpleDateFormat("HH:mm", Locale.GERMANY).format(Date(p.widgetTime))
            val stale = !p.widgetOk || System.currentTimeMillis() - p.widgetTime > 45 * 60_000L
            v.setTextViewText(R.id.stamp, when {
                p.widgetBusy -> "…"
                stale -> "offline · $time"
                else -> time
            })
            v.setTextColor(R.id.stamp, if (stale) Color.parseColor("#FFB347") else Color.parseColor("#7FA3BA"))
            val dot = when {
                stale -> Color.GRAY
                alarm -> Color.parseColor("#FF5C6C")
                low -> Color.parseColor("#FFB347")
                phase != "idle" -> Color.parseColor("#35D6FF")
                else -> Color.parseColor("#7CF0B5")
            }
            v.setInt(R.id.dot, "setColorFilter", dot)
        }

        private fun fmtMl(ml: Double) =
            if (ml >= 100) "${ml.roundToInt()} ml" else String.format(Locale.GERMANY, "%.1f ml", ml)
    }
}
