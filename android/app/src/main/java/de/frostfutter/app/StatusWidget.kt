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
        // kommt u. a. direkt nach jedem App-Update: darf nie die App mitreißen
        safe(ctx) { renderAll(ctx) }
        refreshAsync(ctx)
    }

    override fun onAppWidgetOptionsChanged(ctx: Context, mgr: AppWidgetManager, id: Int, opts: android.os.Bundle) {
        safe(ctx) { render(ctx, mgr, id) }  // Größe geändert -> Hintergrund passend neu zeichnen
    }

    override fun onEnabled(ctx: Context) = AlarmJob.reschedule(ctx)
    override fun onDisabled(ctx: Context) = AlarmJob.reschedule(ctx)

    override fun onReceive(ctx: Context, intent: Intent) {
        super.onReceive(ctx, intent)
        if (intent.action == ACTION_REFRESH) {
            Prefs(ctx).widgetBusy = true
            safe(ctx) { renderAll(ctx) }
            refreshAsync(ctx)
        }
    }

    private fun refreshAsync(ctx: Context) {
        val pending = goAsync()
        Thread {
            try { safe(ctx) { refresh(ctx.applicationContext, null) } } finally { pending.finish() }
        }.start()
    }

    companion object {
        const val ACTION_REFRESH = "de.frostfutter.app.WIDGET_REFRESH"

        fun hasWidgets(ctx: Context): Boolean =
            AppWidgetManager.getInstance(ctx).getAppWidgetIds(ComponentName(ctx, StatusWidget::class.java)).isNotEmpty()

        /** Status holen, speichern und alle Widgets neu zeichnen. Nicht auf dem Haupt-Thread aufrufen. */
        fun refresh(ctx: Context, network: android.net.Network?, status: JSONObject? = null) {
            val p = Prefs(ctx)
            val url = p.widgetDevice
            val s = status ?: url?.let { Net.statusRobust(ctx, it, network) }
            if (s != null) {
                p.widgetJson = s.toString()
                p.widgetTime = System.currentTimeMillis()
                p.widgetOk = true
            } else if (url != null) p.widgetOk = false
            // Großes Widget: zweiten Automaten und die Farbbereiche (KH/PO4/pH) mit abfragen
            if (anyBig(ctx)) {
                val u2 = p.widgetDevice2
                if (u2 != null) {
                    val s2 = Net.statusRobust(ctx, u2, network)
                    if (s2 != null) { p.widget2Json = s2.toString(); p.widget2Url = u2; p.widget2Ok = true }
                    else { if (p.widget2Url != u2) p.widget2Json = null; p.widget2Url = u2; p.widget2Ok = false }
                }
                if (s != null && url != null && "reef" in p.widgetItems && !p.rangeOwn)
                    runCatching { Net.getJson(url, "/api/config", 5000)?.optJSONObject("range")?.let { p.rangeJson = it.toString() } }
            }
            if ("reef" in p.widgetItems) runCatching { Reef.readAll(ctx) }
            p.widgetBusy = false
            renderAll(ctx)
            // Während einer Dosierung öfter aktualisieren
            if (s != null && s.optString("phase", "idle") != "idle" && hasWidgets(ctx)) AlarmJob.scheduleQuick(ctx)
        }

        fun renderAll(ctx: Context) {
            val mgr = AppWidgetManager.getInstance(ctx)
            for (id in mgr.getAppWidgetIds(ComponentName(ctx, StatusWidget::class.java))) {
                try { render(ctx, mgr, id) } catch (e: Throwable) {
                    App.write(ctx, "Widget $id", e, true)
                    // Notlösung: ohne Bilder zeichnen (z. B. wenn das Widget-Bild zu groß war)
                    runCatching { mgr.updateAppWidget(id, RemoteViews(ctx.packageName, R.layout.widget)) }
                }
            }
        }

        /** Fehler protokollieren statt die App abstürzen zu lassen. */
        fun safe(ctx: Context, f: () -> Unit) { try { f() } catch (e: Throwable) { runCatching { App.write(ctx, "Widget", e, true) } } }

        private fun render(ctx: Context, mgr: AppWidgetManager, id: Int) {
            val v = RemoteViews(ctx.packageName, R.layout.widget)
            val keep = HashSet<String>()
            val big = isBig(mgr, id)
            fill(ctx, v, id, keep, big)
            // ab ca. 470 dp Höhe passen zwei Reihen Aquarium-Werte (8 Kreise), sonst eine (4)
            if (big) runCatching { fillBig(ctx, v, id, keep, if (heightDp(mgr, id) >= 470) 8 else 4) }
            // Hintergrund in Widget-Größe (Hochformat: min. Breite, max. Höhe), in voller Auflösung über WidgetImages
            runCatching {
                val o = mgr.getAppWidgetOptions(id)
                val w = o.getInt(AppWidgetManager.OPTION_APPWIDGET_MIN_WIDTH, 0).takeIf { it > 0 } ?: 250
                val h = o.getInt(AppWidgetManager.OPTION_APPWIDGET_MAX_HEIGHT, 0).takeIf { it > 0 } ?: 180
                val name = "bg_${id}_${WidgetBg.signature(ctx, w, h)}.jpg"
                val uri = if (WidgetImages.has(ctx, name)) WidgetImages.uri(ctx, name)
                else WidgetImages.put(ctx, name, WidgetBg.render(ctx, w, h, 1600), jpeg = true)
                if (uri != null) { v.setImageViewUri(R.id.bg, uri); keep += name }
                else v.setImageViewBitmap(R.id.bg, WidgetBg.render(ctx, w, h, 600))
                v.setInt(R.id.root, "setBackgroundColor", Color.TRANSPARENT)
            }
            runCatching { WidgetImages.cleanup(ctx, "bg_${id}_", keep); WidgetImages.cleanup(ctx, "r${id}_", keep); WidgetImages.cleanup(ctx, "spec${id}_", keep) }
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

        /** Ab dieser Höhe (dp, Hochformat) gilt das Widget als „groß“: zweiter Automat und Aquarium-Werte als Kreise. */
        private const val BIG_DP = 340

        private fun heightDp(mgr: AppWidgetManager, id: Int): Int = runCatching {
            mgr.getAppWidgetOptions(id).getInt(AppWidgetManager.OPTION_APPWIDGET_MAX_HEIGHT, 0)
        }.getOrDefault(0)

        private fun isBig(mgr: AppWidgetManager, id: Int) = heightDp(mgr, id) >= BIG_DP

        private fun anyBig(ctx: Context): Boolean {
            val mgr = AppWidgetManager.getInstance(ctx)
            return mgr.getAppWidgetIds(ComponentName(ctx, StatusWidget::class.java)).any { isBig(mgr, it) }
        }

        // Slots 0-3: Hauptautomat, 4-7: zweiter Automat, 8-15: Aquarium-Werte
        private val RING_IDS = listOf(
            Triple(R.id.ring0, R.id.ringImg0, R.id.ringLab0), Triple(R.id.ring1, R.id.ringImg1, R.id.ringLab1),
            Triple(R.id.ring2, R.id.ringImg2, R.id.ringLab2), Triple(R.id.ring3, R.id.ringImg3, R.id.ringLab3),
            Triple(R.id.ring4, R.id.ringImg4, R.id.ringLab4), Triple(R.id.ring5, R.id.ringImg5, R.id.ringLab5),
            Triple(R.id.ring6, R.id.ringImg6, R.id.ringLab6), Triple(R.id.ring7, R.id.ringImg7, R.id.ringLab7),
            Triple(R.id.ring8, R.id.ringImg8, R.id.ringLab8), Triple(R.id.ring9, R.id.ringImg9, R.id.ringLab9),
            Triple(R.id.ring10, R.id.ringImg10, R.id.ringLab10), Triple(R.id.ring11, R.id.ringImg11, R.id.ringLab11),
            Triple(R.id.ring12, R.id.ringImg12, R.id.ringLab12), Triple(R.id.ring13, R.id.ringImg13, R.id.ringLab13),
            Triple(R.id.ring14, R.id.ringImg14, R.id.ringLab14), Triple(R.id.ring15, R.id.ringImg15, R.id.ringLab15),
        )
        private val RING_KEYS = listOf("res", "t1", "t2", "cool", "fan")

        /** Kreis in Slot i setzen (als Bild in voller Auflösung). */
        private fun setRing(ctx: Context, v: RemoteViews, id: Int, i: Int, rkey: String, label: String, ring: WidgetRings.Ring, keep: MutableSet<String>,
                            dev: String? = Prefs(ctx).widgetDevice) {
            val (box, img, lab) = RING_IDS[i]
            v.setViewVisibility(box, View.VISIBLE)
            // Antippen: App öffnen und zu den passenden Einstellungen springen
            val key = rkey
            run {
                val open = Intent(ctx, MainActivity::class.java)
                    .addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP or Intent.FLAG_ACTIVITY_CLEAR_TOP)
                if (key.isNotEmpty()) open.putExtra("goto", key)
                if (dev != null) open.putExtra("dev", dev)
                v.setOnClickPendingIntent(box, PendingIntent.getActivity(ctx, 1000 + (id % 100000) * 16 + i, open,
                    PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT))
            }
            v.setTextViewText(lab, label)
            val name = "r${id}_${i}_${Integer.toHexString((ring.toString() + ctx.resources.displayMetrics.density).hashCode())}.png"
            val uri = runCatching {
                if (WidgetImages.has(ctx, name)) WidgetImages.uri(ctx, name) else WidgetImages.put(ctx, name, WidgetRings.render(ctx, ring), jpeg = false)
            }.getOrNull()
            if (uri != null) { v.setImageViewUri(img, uri); keep += name }
            else v.setImageViewBitmap(img, WidgetRings.render(ctx, ring, 56))
        }

        private fun fill(ctx: Context, v: RemoteViews, id: Int, keep: MutableSet<String>, big: Boolean = false) {
            val p = Prefs(ctx)
            // Plankton-Automat: keine Kühlung/Fühler -> Temperatur-Anzeigen weglassen
            val pl = p.widgetJson?.let { runCatching { JSONObject(it).optString("type") }.getOrNull() } == "plankton"
            val on = if (pl) p.widgetItems - setOf("t1", "t2", "cool", "fan") else p.widgetItems
            val ringKeys = RING_KEYS.filter { it in on }.take(4)
            for (t in RING_IDS.take(4)) v.setViewVisibility(t.first, View.GONE)
            v.setViewVisibility(R.id.rings, if (ringKeys.isEmpty()) View.GONE else View.VISIBLE)
            v.setTextViewText(R.id.title, if (pl && p.widgetTitle == "Frostfutter") "Plankton" else p.widgetTitle)
            v.setViewVisibility(R.id.phase, if ("phase" in on) View.VISIBLE else View.GONE)
            v.setViewVisibility(R.id.rowRes, if ("res" in on && "res" !in ringKeys) View.VISIBLE else View.GONE)
            v.setViewVisibility(R.id.stamp, if ("stamp" in on) View.VISIBLE else View.GONE)
            v.setViewVisibility(R.id.feed, if ("feed" in on && p.widgetDevice != null) View.VISIBLE else View.GONE)
            v.setViewVisibility(R.id.runBar, View.GONE)
            for ((_, r) in ROWS) v.setViewVisibility(r.first, View.GONE)
            // Groß: Aquarium-Werte als Kreise statt als Textzeilen
            val reefRings = big && "reef" in on && reefDevs(p) != null
            if (reefRings) for (t in REEF_ROWS) v.setViewVisibility(t.first, View.GONE) else fillReef(p, v)
            val panelKeys = setOf("res", "t1", "t2", "cool", "fan", "next", "today", "last", "total") +
                (if (reefRings) emptySet() else setOf("reef")) - ringKeys.toSet()
            v.setViewVisibility(R.id.panel, if (on.any { it in panelKeys }) View.VISIBLE else View.GONE)

            val json = p.widgetJson
            if (p.widgetDevice == null || json == null) {
                v.setViewVisibility(R.id.phase, View.VISIBLE)
                v.setTextViewText(R.id.phase, if (p.widgetDevice == null) "App öffnen" else "Lade …")
                v.setTextViewText(R.id.res, "–")
                v.setTextViewText(R.id.stamp, "")
                v.setInt(R.id.dot, "setColorFilter", Color.GRAY)
                v.setProgressBar(R.id.bar, 100, 0, false)
                val labels = mapOf("res" to "Vorrat", "t1" to "Kältekammer", "t2" to "Warmseite", "cool" to "Kühlung", "fan" to "Lüfter")
                ringKeys.forEachIndexed { i, k ->
                    setRing(ctx, v, id, i, k, labels[k] ?: k, WidgetRings.Ring(Float.NaN, WidgetRings.GREY, WidgetRings.GREY, "–", ""), keep)
                }
                return
            }
            val s = JSONObject(json)
            val phase = s.optString("phase", "idle")
            val alarm = s.optBoolean("alarm")
            val res = s.optJSONObject("res") ?: JSONObject()
            val low = res.optBoolean("low")
            val row = { key: String, value: String ->
                ROWS[key]?.let { (r, t) ->
                    if (key in on && key !in ringKeys && value.isNotEmpty()) {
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
                for ((idx, key) in listOf(sensIdx(s, "t1") to "t1", sensIdx(s, "t2") to "t2")) {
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

            // Kreise
            ringKeys.forEachIndexed { i, k ->
                val (label, ring) = feederRing(s, k)
                setRing(ctx, v, id, i, k, label, ring, keep)
            }

            // Zeitstempel und Statuspunkt
            val time = SimpleDateFormat("HH:mm", Locale.GERMANY).format(Date(p.widgetTime))
            // "offline" nur, wenn die letzte Abfrage wirklich fehlgeschlagen ist. Ist der Stand nur älter
            // (Android lässt Hintergrund-Abfragen oft seltener zu), steht dort "Stand hh:mm".
            val stale = !p.widgetOk
            val old = System.currentTimeMillis() - p.widgetTime > 45 * 60_000L
            v.setTextViewText(R.id.stamp, when {
                p.widgetBusy -> "…"
                stale -> "offline · $time"
                old -> "Stand $time"
                else -> time
            })
            v.setTextColor(R.id.stamp, if (stale) Color.parseColor("#FFB347") else Color.parseColor("#9FC3D9"))
            val dot = when {
                stale -> Color.GRAY
                alarm -> Color.parseColor("#FF5C6C")
                low -> Color.parseColor("#FFB347")
                phase != "idle" -> Color.parseColor("#35D6FF")
                else -> Color.parseColor("#7CF0B5")
            }
            v.setInt(R.id.dot, "setColorFilter", dot)
        }

        /** Kreis für einen Wert eines Futterautomaten (Status-JSON s). Ergebnis: Beschriftung und Kreis. */
        private fun feederRing(s: JSONObject, k: String): Pair<String, WidgetRings.Ring> {
            val de = Locale.GERMANY
            val cool = s.optJSONObject("cool") ?: JSONObject()
            val ntc = s.optJSONArray("ntc")
            val res = s.optJSONObject("res") ?: JSONObject()
            val low = res.optBoolean("low")
            val rem = res.optDouble("remaining", 0.0)
            val cap = res.optDouble("capacity", 0.0)
            val pct = if (cap > 0) (rem / cap * 100).roundToInt().coerceIn(0, 100) else -1
            val fp = s.optDouble("fan", -1.0)
            val rpm = s.optInt("fanRpm", -1)
            return when (k) {
                    "res" -> {
                        val ring = if (pct >= 0) WidgetRings.Ring(pct / 100f,
                            if (low) WidgetRings.CORAL else WidgetRings.CYAN, if (low) WidgetRings.ORANGE else WidgetRings.TEAL, "$pct%", fmtMl(rem))
                        else WidgetRings.Ring(Float.NaN, WidgetRings.GREY, WidgetRings.GREY, fmtMl(rem), "")
                        (if (low) "Vorrat ⚠" else "Vorrat") to ring
                    }
                    "t1", "t2" -> {
                        val idx = sensIdx(s, k)
                        val n = ntc?.optJSONObject(idx)
                        val name = n?.optString("name", "Fühler ${idx + 1}")?.let { NAMES[it] ?: it } ?: "Fühler ${idx + 1}"
                        val bad = n == null || !n.optBoolean("enabled") || n.optBoolean("fault") || !n.has("t")
                        val ring = if (bad) WidgetRings.Ring(Float.NaN, WidgetRings.RED, WidgetRings.RED, "!", "Fehler")
                        else {
                            val t = n!!.optDouble("t").toFloat()
                            if (k == "t1") {  // Kältekammer: -10 … +30 °C, Farbe je nach Abstand zum Soll
                                val set = cool.optDouble("set", -1.0).toFloat()
                                val (a, b) = when {
                                    t <= set + 1.5f -> WidgetRings.BLUE to WidgetRings.ICE
                                    t <= set + 6f -> WidgetRings.CYAN to WidgetRings.TEAL
                                    else -> WidgetRings.ORANGE to WidgetRings.CORAL
                                }
                                WidgetRings.Ring(((t + 10f) / 40f), a, b, String.format(de, "%.1f", t), "°C")
                            } else {  // Warmseite: 20 °C … Abschaltgrenze + 10
                                val hot = cool.optDouble("hotMax", 60.0).toFloat()
                                val (a, b) = when {
                                    t < hot - 15 -> WidgetRings.TEAL to WidgetRings.CYAN
                                    t < hot - 5 -> WidgetRings.ORANGE to WidgetRings.CORAL
                                    else -> WidgetRings.CORAL to WidgetRings.RED
                                }
                                WidgetRings.Ring(((t - 20f) / (hot - 10f)), a, b, String.format(de, "%.1f", t), "°C")
                            }
                        }
                        name to ring
                    }
                    "cool" -> {
                        val ring = if (!cool.optBoolean("enabled")) WidgetRings.Ring(0f, WidgetRings.GREY, WidgetRings.GREY, "aus", "")
                        else if (cool.optBoolean("hotTrip")) WidgetRings.Ring(1f, WidgetRings.CORAL, WidgetRings.RED, "!", "zu heiß")
                        else {
                            val pw = cool.optDouble("pwr", 0.0).roundToInt()
                            WidgetRings.Ring(pw / 100f, WidgetRings.BLUE, WidgetRings.ICE, "$pw%", "Leistung")
                        }
                        "Kühlung" to ring
                    }
                    "fan" -> {
                        val ring = if (fp < 0) WidgetRings.Ring(Float.NaN, WidgetRings.GREY, WidgetRings.GREY, "–", "")
                        else WidgetRings.Ring(fp.toFloat() / 100f, WidgetRings.TEAL, WidgetRings.CYAN, "${fp.roundToInt()}%",
                            if (rpm >= 0) "$rpm U/min" else "")
                        "Lüfter" to ring
                    }
                    else -> k to WidgetRings.Ring(Float.NaN, WidgetRings.GREY, WidgetRings.GREY, "–", "")
                }
        }

        private val GREEN = Color.parseColor("#4CE38A")

        /** Großes Widget: zweiten Automaten und die Aquarium-Werte als Kreise zeigen. */
        private fun fillBig(ctx: Context, v: RemoteViews, id: Int, keep: MutableSet<String>, maxReef: Int) {
            val p = Prefs(ctx)
            // --- zweiter Automat ---
            val u2 = p.widgetDevice2
            val j2 = if (u2 != null && p.widget2Url == u2) p.widget2Json else null
            if (u2 != null) {
                v.setViewVisibility(R.id.dev2, View.VISIBLE)
                val a = p.savedDevices
                val name = (0 until a.length()).map { a.getJSONObject(it) }.firstOrNull { it.optString("url") == u2 }
                    ?.optString("name")?.ifEmpty { null } ?: u2.removePrefix("http://")
                v.setTextViewText(R.id.title2, name)
                val s2 = j2?.let { runCatching { JSONObject(it) }.getOrNull() }
                if (s2 == null) {
                    v.setTextViewText(R.id.phase2, if (p.widget2Ok) "Lade …" else "offline")
                    v.setInt(R.id.dot2, "setColorFilter", Color.GRAY)
                } else {
                    val ph = s2.optString("phase", "idle")
                    val al = s2.optBoolean("alarm")
                    val low = s2.optJSONObject("res")?.optBoolean("low") == true
                    val prog = (s2.optDouble("progress", 0.0) * 100).roundToInt().coerceIn(0, 100)
                    var t = s2.optString("phaseText", "Bereit")
                    if (ph != "idle" && prog > 0) t += " · $prog %"
                    if (ph == "idle" && al) t = "⚠ Alarm"
                    if (!p.widget2Ok) t = "offline · $t"
                    v.setTextViewText(R.id.phase2, t)
                    v.setInt(R.id.dot2, "setColorFilter", when {
                        !p.widget2Ok -> Color.GRAY
                        al -> Color.parseColor("#FF5C6C")
                        low -> Color.parseColor("#FFB347")
                        ph != "idle" -> Color.parseColor("#35D6FF")
                        else -> Color.parseColor("#7CF0B5")
                    })
                    // dieselben Kreise wie oben ausgewählt; Plankton hat keine Temperaturen
                    val pl = s2.optString("type") == "plankton"
                    var keys = RING_KEYS.filter { it in p.widgetItems && !(pl && it != "res") }.take(4)
                    if (keys.isEmpty()) keys = listOf("res")
                    v.setViewVisibility(R.id.rings2, View.VISIBLE)
                    keys.forEachIndexed { i, k ->
                        val (label, ring) = feederRing(s2, k)
                        setRing(ctx, v, id, 4 + i, k, label, ring, keep, u2)
                    }
                    for (i in keys.size until 4) v.setViewVisibility(RING_IDS[4 + i].first, View.INVISIBLE)
                }
            }

            // --- Aquarium-Werte (ReefManager, KHFicker …) ---
            if ("reef" !in p.widgetItems) return
            val devs = reefDevs(p) ?: return
            val range = p.rangeJson?.let { runCatching { JSONObject(it) }.getOrNull() } ?: JSONObject()
            val rings = ArrayList<Triple<String, WidgetRings.Ring, String>>()
            var specLed: Pair<String, JSONObject>? = null
            for (k in 0 until devs.length()) {
                val d = devs.optJSONObject(k) ?: continue
                val url = d.optString("url")
                if (!d.optBoolean("ok")) {
                    rings += Triple(d.optString("name"), WidgetRings.Ring(Float.NaN, WidgetRings.GREY, WidgetRings.GREY, "off", "line"), url)
                    continue
                }
                d.optJSONObject("led")?.let { led -> if (specLed == null) specLed = d.optString("name") to led }
                val items = d.optJSONArray("items") ?: continue
                for (j in 0 until items.length()) {
                    val it = items.optJSONObject(j) ?: continue
                    if (it.optString("k") in setOf("light", "power")) continue  // steht im Spektrum-Bild
                    rings += Triple(it.optString("l"), reefRing(it, range), url)
                }
            }
            specLed?.let { (name, led) ->
                runCatching {
                    val mgr = AppWidgetManager.getInstance(ctx)
                    val dens = ctx.resources.displayMetrics.density
                    val wDp = mgr.getAppWidgetOptions(id).getInt(AppWidgetManager.OPTION_APPWIDGET_MIN_WIDTH, 0).takeIf { it > 0 } ?: 300
                    val w = ((wDp - 28) * dens).toInt().coerceAtLeast(200); val h = (96 * dens).toInt()
                    val fn = "spec${id}_" + Integer.toHexString(WidgetSpec.signature(led, w, h)) + ".png"
                    val uri = if (WidgetImages.has(ctx, fn)) WidgetImages.uri(ctx, fn) else WidgetImages.put(ctx, fn, WidgetSpec.render(name, led, w, h, dens), jpeg = false)
                    if (uri != null) { v.setImageViewUri(R.id.spec, uri); keep += fn } else v.setImageViewBitmap(R.id.spec, WidgetSpec.render(name, led, w / 2, h / 2, dens / 2))
                    v.setViewVisibility(R.id.reefBox, View.VISIBLE)
                    v.setViewVisibility(R.id.spec, View.VISIBLE)
                }
            }
            if (rings.isEmpty()) return
            v.setViewVisibility(R.id.reefBox, View.VISIBLE)
            v.setViewVisibility(R.id.reefRow0, View.VISIBLE)
            if (rings.size > 4 && maxReef > 4) v.setViewVisibility(R.id.reefRow1, View.VISIBLE)
            rings.take(maxReef).forEachIndexed { i, (label, ring, url) ->
                setRing(ctx, v, id, 8 + i, "", label, ring, keep, url)
            }
        }

        private fun reefDevs(p: Prefs) = p.reefJson?.let { runCatching { JSONObject(it).optJSONArray("devices") }.getOrNull() }
            ?.takeIf { it.length() > 0 }

        // Standardbereiche wie in der Firmware (falls die App sie noch nicht vom Automaten hat)
        private val RANGE_DEF = mapOf(
            "kh" to doubleArrayOf(6.3, 7.3, 7.6, 8.6),
            "po" to doubleArrayOf(0.01, 0.03, 0.08, 0.15),
            "ph" to doubleArrayOf(7.8, 8.0, 8.3, 8.5),
        )

        /** Kreis für einen Messwert eines ReefManager-Geräts: grün im optimalen, orange im erlaubten, rot außerhalb. */
        private fun reefRing(it: JSONObject, range: JSONObject): WidgetRings.Ring {
            val de = Locale.GERMANY
            val k = it.optString("k")
            val n = it.optDouble("n", Double.NaN)
            if (!it.has("n") || !n.isFinite()) return WidgetRings.Ring(Float.NaN, WidgetRings.GREY, WidgetRings.GREY, it.optString("v"), "")
            return when (k) {
                "kh", "po4", "ph" -> {
                    val pre = if (k == "po4") "po" else k
                    val d = RANGE_DEF.getValue(pre)
                    val rl = range.optDouble(pre + "RL", d[0]); val l = range.optDouble(pre + "L", d[1])
                    val h = range.optDouble(pre + "H", d[2]); val rh = range.optDouble(pre + "RH", d[3])
                    val span = (rh - rl).coerceAtLeast(1e-6)
                    val lo = rl - span * 0.2; val hi = rh + span * 0.2
                    val (c1, c2) = when {
                        n in l..h -> WidgetRings.TEAL to GREEN
                        n in rl..rh -> WidgetRings.ORANGE to WidgetRings.ORANGE
                        else -> WidgetRings.RED to WidgetRings.RED
                    }
                    val txt = when (k) { "kh" -> String.format(de, "%.2f", n); "po4" -> String.format(de, "%.3f", n); else -> String.format(de, "%.2f", n) }
                    val unit = when (k) { "kh" -> "dKH"; "po4" -> "mg/l"; else -> "pH" }
                    WidgetRings.Ring(((n - lo) / (hi - lo)).toFloat(), c1, c2, txt, unit)
                }
                "ca" -> WidgetRings.Ring(((n - 350) / 150).toFloat(), WidgetRings.CYAN, WidgetRings.TEAL, String.format(de, "%.0f", n), "Ca mg/l")
                "mg" -> WidgetRings.Ring(((n - 1150) / 350).toFloat(), WidgetRings.CYAN, WidgetRings.TEAL, String.format(de, "%.0f", n), "Mg mg/l")
                "temp" -> WidgetRings.Ring(((n - 20) / 10).toFloat(), WidgetRings.CYAN, WidgetRings.TEAL, String.format(de, "%.1f", n), "°C")
                "cont", "waste" -> {
                    val warn = it.optBoolean("warn")
                    WidgetRings.Ring((n / 100).toFloat(), if (warn) WidgetRings.CORAL else WidgetRings.CYAN,
                        if (warn) WidgetRings.ORANGE else WidgetRings.TEAL, "${n.roundToInt()}%", if (k == "waste") "voll" else "")
                }
                else -> WidgetRings.Ring(Float.NaN, WidgetRings.GREY, WidgetRings.GREY, it.optString("v"), "")
            }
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

        /** Welcher Fühler ist Kältekammer (t1) bzw. Warmseite (t2)? Wie unter Kühlung zugeordnet. */
        private fun sensIdx(s: JSONObject, key: String): Int {
            val c = s.optJSONObject("cool")
            return if (key == "t1") c?.optInt("sensor", 0) ?: 0
            else (c?.optInt("hotSensor", 1) ?: 1).let { if (it < 0) 1 else it }
        }

        private fun fmtMl(ml: Double) =
            if (ml >= 100) "${ml.roundToInt()} ml" else String.format(Locale.GERMANY, "%.1f ml", ml)
    }
}
