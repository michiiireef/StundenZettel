package de.frostfutter.app

import android.app.PendingIntent
import android.appwidget.AppWidgetManager
import android.appwidget.AppWidgetProvider
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.graphics.Color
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

    override fun onAppWidgetOptionsChanged(ctx: Context, mgr: AppWidgetManager, id: Int, opts: android.os.Bundle) {
        render(ctx, mgr, id)  // Größe geändert -> Hintergrund passend neu zeichnen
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
            if ("reef" in p.widgetItems) runCatching { Reef.readAll(ctx) }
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
            val v = RemoteViews(ctx.packageName, R.layout.widget)
            fill(ctx, v)
            // Hintergrund in Widget-Größe (Hochformat: min. Breite, max. Höhe)
            runCatching {
                val o = mgr.getAppWidgetOptions(id)
                val w = o.getInt(AppWidgetManager.OPTION_APPWIDGET_MIN_WIDTH, 0).takeIf { it > 0 } ?: 250
                val h = o.getInt(AppWidgetManager.OPTION_APPWIDGET_MAX_HEIGHT, 0).takeIf { it > 0 } ?: 180
                v.setImageViewBitmap(R.id.bg, WidgetBg.render(ctx, w, h))
                v.setInt(R.id.root, "setBackgroundColor", Color.TRANSPARENT)
            }
            val flags = PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
            v.setOnClickPendingIntent(R.id.root, PendingIntent.getActivity(ctx, 0, Intent(ctx, MainActivity::class.java), flags))
            v.setOnClickPendingIntent(
                R.id.refresh,
                PendingIntent.getBroadcast(ctx, 1, Intent(ctx, StatusWidget::class.java).setAction(ACTION_REFRESH), flags)
            )
            v.setOnClickPendingIntent(
                R.id.feed,
                PendingIntent.getActivity(ctx, 2, Intent(ctx, FeedActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK), flags)
            )
            mgr.updateAppWidget(id, v)
        }

        // Standardnamen der Firmware (ohne Umlaute gespeichert) schöner anzeigen
        private val NAMES = mapOf("Kaeltekammer" to "Kältekammer", "Kuehlkoerper warm" to "Kühlkörper warm")

        private val ROWS = mapOf(
            "t1" to (R.id.rowT1 to R.id.valT1), "t2" to (R.id.rowT2 to R.id.valT2),
            "cool" to (R.id.rowCool to R.id.valCool), "fan" to (R.id.rowFan to R.id.valFan),
            "next" to (R.id.rowNext to R.id.valNext), "today" to (R.id.rowToday to R.id.valToday),
            "last" to (R.id.rowLast to R.id.valLast), "total" to (R.id.rowTotal to R.id.valTotal),
        )

        private fun fill(ctx: Context, v: RemoteViews) {
            val p = Prefs(ctx)
            val on = p.widgetItems
            v.setTextViewText(R.id.title, p.widgetTitle)
            v.setViewVisibility(R.id.phase, if ("phase" in on) View.VISIBLE else View.GONE)
            v.setViewVisibility(R.id.rowRes, if ("res" in on) View.VISIBLE else View.GONE)
            v.setViewVisibility(R.id.stamp, if ("stamp" in on) View.VISIBLE else View.GONE)
            v.setViewVisibility(R.id.feed, if ("feed" in on && p.url != null) View.VISIBLE else View.GONE)
            v.setViewVisibility(R.id.runBar, View.GONE)
            for ((_, r) in ROWS) v.setViewVisibility(r.first, View.GONE)
            fillReef(p, v)
            val panelKeys = setOf("res", "t1", "t2", "cool", "fan", "next", "today", "last", "total", "reef")
            v.setViewVisibility(R.id.panel, if (on.any { it in panelKeys }) View.VISIBLE else View.GONE)

            val json = p.widgetJson
            if (p.url == null || json == null) {
                v.setViewVisibility(R.id.phase, View.VISIBLE)
                v.setTextViewText(R.id.phase, if (p.url == null) "App öffnen" else "Lade …")
                v.setTextViewText(R.id.res, "–")
                v.setTextViewText(R.id.stamp, "")
                v.setInt(R.id.dot, "setColorFilter", Color.GRAY)
                v.setProgressBar(R.id.bar, 100, 0, false)
                return
            }
            val s = JSONObject(json)
            val phase = s.optString("phase", "idle")
            val alarm = s.optBoolean("alarm")
            val res = s.optJSONObject("res") ?: JSONObject()
            val low = res.optBoolean("low")
            val row = { key: String, value: String ->
                ROWS[key]?.let { (r, t) ->
                    if (key in on && value.isNotEmpty()) {
                        v.setViewVisibility(r, View.VISIBLE)
                        v.setTextViewText(t, value)
                    }
                }
            }

            // Phase
            val prog = (s.optDouble("progress", 0.0) * 100).roundToInt().coerceIn(0, 100)
            var text = s.optString("phaseText", "Bereit")
            if (phase != "idle" && prog > 0) text += " · $prog %"
            if (phase == "idle" && alarm) text = "⚠ Alarm"
            v.setTextViewText(R.id.phase, text)
            if ("phase" in on && phase != "idle") v.setViewVisibility(R.id.runBar, View.VISIBLE)
            v.setProgressBar(R.id.runBar, 100, prog, false)

            // Vorrat
            val rem = res.optDouble("remaining", 0.0)
            val cap = res.optDouble("capacity", 0.0)
            val pct = if (cap > 0) (rem / cap * 100).roundToInt().coerceIn(0, 100) else -1
            v.setTextViewText(R.id.res, fmtMl(rem) + (if (pct >= 0) " · $pct %" else "") + if (low) "  ⚠" else "")
            v.setViewVisibility(R.id.bar, if (low) View.GONE else View.VISIBLE)
            v.setViewVisibility(R.id.barLow, if (low) View.VISIBLE else View.GONE)
            v.setProgressBar(R.id.bar, 100, pct.coerceAtLeast(0), false)
            v.setProgressBar(R.id.barLow, 100, pct.coerceAtLeast(0), false)

            // Temperaturen (Fühler 1 und 2, Namen aus dem Gerät)
            s.optJSONArray("ntc")?.let { a ->
                for ((idx, key) in listOf(0 to "t1", 1 to "t2")) {
                    if (idx >= a.length()) continue
                    val n = a.getJSONObject(idx)
                    if (!n.optBoolean("enabled")) continue
                    val lab = if (key == "t1") R.id.labT1 else R.id.labT2
                    v.setTextViewText(lab, n.optString("name", "Fühler ${idx + 1}").let { NAMES[it] ?: it })
                    row(key, if (n.optBoolean("fault") || !n.has("t")) "Fehler" else String.format(Locale.GERMANY, "%.1f °C", n.optDouble("t")))
                }
            }
            s.optJSONObject("cool")?.let { c ->
                row("cool", if (!c.optBoolean("enabled")) "aus" else "${c.optDouble("pwr", 0.0).roundToInt()} %" +
                    if (c.optBoolean("hotTrip")) " ⚠" else "")
            }
            val fp = s.optDouble("fan", -1.0)
            val rpm = s.optInt("fanRpm", -1)
            if (fp >= 0) row("fan", "${fp.roundToInt()} %" + if (rpm >= 0) " · $rpm U/min" else "")
            val next = s.optString("nextDose")
            row("next", if (next.isEmpty()) "–" else next)
            row("today", fmtMl(s.optDouble("todayMl", 0.0)))
            val last = s.optString("lastDose")
            row("last", if (last.isEmpty() || last == "–") "–" else last + if (s.has("lastMl")) " (${fmtMl(s.optDouble("lastMl"))})" else "")
            row("total", s.optInt("total", 0).toString())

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

        private val REEF_ROWS = listOf(
            Triple(R.id.rowR1, R.id.labR1, R.id.valR1),
            Triple(R.id.rowR2, R.id.labR2, R.id.valR2),
            Triple(R.id.rowR3, R.id.labR3, R.id.valR3),
        )

        private fun fillReef(p: Prefs, v: RemoteViews) {
            val devs = if ("reef" in p.widgetItems) p.reefJson?.let {
                runCatching { JSONObject(it).optJSONArray("devices") }.getOrNull()
            } else null
            for ((k, ids) in REEF_ROWS.withIndex()) {
                val d = devs?.optJSONObject(k)
                if (d == null) { v.setViewVisibility(ids.first, View.GONE); continue }
                val sum = Reef.summary(d)
                v.setViewVisibility(ids.first, View.VISIBLE)
                v.setTextViewText(ids.second, d.optString("name"))
                v.setTextViewText(ids.third, if (!d.optBoolean("ok")) "offline" else sum.ifEmpty { "–" })
            }
        }

        private fun fmtMl(ml: Double) =
            if (ml >= 100) "${ml.roundToInt()} ml" else String.format(Locale.GERMANY, "%.1f ml", ml)
    }
}
