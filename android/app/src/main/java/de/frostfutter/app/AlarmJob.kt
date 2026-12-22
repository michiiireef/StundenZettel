package de.frostfutter.app

import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.job.JobInfo
import android.app.job.JobParameters
import android.app.job.JobScheduler
import android.app.job.JobService
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.app.Notification
import org.json.JSONObject

/**
 * Prüft im Hintergrund (ca. alle 15 Minuten, nur im WLAN) den Status des Automaten
 * und meldet neue Probleme als Benachrichtigung.
 */
class AlarmJob : JobService() {

    override fun onStartJob(params: JobParameters): Boolean {
        Thread {
            runCatching {
                val net = if (android.os.Build.VERSION.SDK_INT >= 28) params.network else null
                val url = Prefs(this).url
                val s = url?.let { Net.statusRobust(this, it, net) }
                if (Prefs(this).notify) check(this, s, onWifi(this, net))
                if (StatusWidget.hasWidgets(this)) {
                    val w = Prefs(this).widgetDevice
                    StatusWidget.refresh(this, net, if (w == url) s else null)
                }
                if (Prefs(this).notify) checkReef(this, url)
                // Bei Notfall schneller erneut prüfen
                if (s?.optJSONObject("emerg")?.optBoolean("on") == true) scheduleQuick(this)
            }
            jobFinished(params, false)
        }.start()
        return true
    }

    override fun onStopJob(params: JobParameters) = true

    companion object {
        private const val JOB_ID = 1
        private const val CHANNEL = "alarm"

        private const val JOB_QUICK = 2

        @Suppress("UNUSED_PARAMETER")
        fun schedule(ctx: Context, on: Boolean) = reschedule(ctx)

        /** Regelmäßige Prüfung (ca. alle 15 min), wenn Benachrichtigungen an sind oder ein Widget existiert. */
        fun reschedule(ctx: Context) {
            val js = ctx.getSystemService(JobScheduler::class.java)
            if (!Prefs(ctx).notify && !StatusWidget.hasWidgets(ctx)) {
                js.cancel(JOB_ID)
                return
            }
            val job = JobInfo.Builder(JOB_ID, ComponentName(ctx, AlarmJob::class.java))
                .setPeriodic(15 * 60 * 1000L)
                .setRequiredNetworkType(JobInfo.NETWORK_TYPE_ANY)
                .setPersisted(true)
                .build()
            js.schedule(job)
        }

        /** Einmalige schnelle Aktualisierung (während einer Dosierung). */
        fun scheduleQuick(ctx: Context) {
            val js = ctx.getSystemService(JobScheduler::class.java)
            if (js.getPendingJob(JOB_QUICK) != null) return
            js.schedule(
                JobInfo.Builder(JOB_QUICK, ComponentName(ctx, AlarmJob::class.java))
                    .setMinimumLatency(15_000)
                    .setOverrideDeadline(60_000)
                    .setRequiredNetworkType(JobInfo.NETWORK_TYPE_ANY)
                    .build()
            )
        }

        private fun onWifi(ctx: Context, net: android.net.Network?): Boolean {
            val cm = ctx.getSystemService(android.net.ConnectivityManager::class.java)
            val caps = cm.getNetworkCapabilities(net ?: cm.activeNetwork) ?: return false
            return caps.hasTransport(android.net.NetworkCapabilities.TRANSPORT_WIFI) &&
                !caps.hasTransport(android.net.NetworkCapabilities.TRANSPORT_VPN)
        }

        fun check(ctx: Context, s: JSONObject?, wifi: Boolean) {
            val prefs = Prefs(ctx)
            val url = prefs.url ?: return
            if (s == null) {
                // unterwegs ohne VPN ist "nicht erreichbar" normal, außer das Gerät ist über die Cloud erreichbar
                if (!wifi && !(Cloud.enabled() && Cloud.idFor(url) != null)) return
                val n = prefs.failCount + 1
                prefs.failCount = n
                if (n == 3) notify(ctx, "offline", "Automat nicht erreichbar", "Seit ca. 45 Minuten keine Verbindung zu $url")
                return
            }
            prefs.failCount = 0
            val problems = problems(s)
            val old = prefs.reported
            problems.filterKeys { it !in old }.forEach { (key, text) ->
                notify(ctx, key, text.first, text.second)
            }
            prefs.reported = problems.keys
        }

        /** Schlüssel -> (Titel, Text) aller aktuellen Probleme. */
        fun problems(s: JSONObject): Map<String, Pair<String, String>> {
            val out = LinkedHashMap<String, Pair<String, String>>()
            s.optJSONObject("emerg")?.let { e ->
                if (e.optBoolean("on")) out["emerg"] = "NOTFALL Frostfutter-Automat" to e.optString("text")
            }
            s.optJSONArray("ntc")?.let { arr ->
                for (i in 0 until arr.length()) {
                    val n = arr.getJSONObject(i)
                    if (!n.optBoolean("enabled") || !n.optBoolean("alarm")) continue
                    val name = n.optString("name", "Fühler ${i + 1}")
                    val txt = if (n.optBoolean("fault")) "Fühlerfehler" else "%.1f °C".format(n.optDouble("t"))
                    out["ntc$i"] = "Temperaturalarm: $name" to txt
                }
            }
            s.optJSONObject("cool")?.let { c ->
                val st = c.optString("state")
                if (c.optBoolean("enabled") && (c.optBoolean("hotTrip") || st.contains("Fehler") ||
                        st.contains("Übertemperatur") || st.contains("gesperrt"))
                ) out["cool"] = "Kühlung gestört" to st
            }
            s.optJSONObject("res")?.let { r ->
                if (r.optBoolean("low")) out["res"] = "Futtervorrat niedrig" to "Noch %.0f ml – bitte nachfüllen".format(r.optDouble("remaining"))
            }
            return out
        }

        private const val CHANNEL_EMERG = "notfall"

        /** Notfall: eigener Kanal mit Alarmton (Wecker-Lautstärke), Ton wiederholt sich bis zum Öffnen/Wegwischen. */
        private fun notifyEmergency(ctx: Context, title: String, text: String) {
            val nm = ctx.getSystemService(NotificationManager::class.java)
            val ch = NotificationChannel(CHANNEL_EMERG, "Notfall (Alarmton)", NotificationManager.IMPORTANCE_HIGH).apply {
                description = "Futter zu warm oder Peltier kühlt nicht"
                setSound(
                    android.media.RingtoneManager.getDefaultUri(android.media.RingtoneManager.TYPE_ALARM),
                    android.media.AudioAttributes.Builder()
                        .setUsage(android.media.AudioAttributes.USAGE_ALARM)
                        .setContentType(android.media.AudioAttributes.CONTENT_TYPE_SONIFICATION)
                        .build()
                )
                enableVibration(true)
                vibrationPattern = longArrayOf(0, 800, 400, 800, 400, 800)
                setBypassDnd(true)
            }
            nm.createNotificationChannel(ch)
            val open = PendingIntent.getActivity(
                ctx, 0, Intent(ctx, MainActivity::class.java),
                PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
            )
            val n = Notification.Builder(ctx, CHANNEL_EMERG)
                .setSmallIcon(R.drawable.ic_stat)
                .setContentTitle(title)
                .setContentText(text)
                .setColor(0xFFFF3B4E.toInt())
                .setCategory(Notification.CATEGORY_ALARM)
                .setContentIntent(open)
                .setAutoCancel(true)
                .build()
            n.flags = n.flags or Notification.FLAG_INSISTENT
            runCatching { nm.notify("emerg".hashCode(), n) }
        }

        /** KH/PO4/pH der anderen Geräte: Benachrichtigung, wenn ein Wert im roten Bereich liegt. */
        fun checkReef(ctx: Context, url: String?) {
            val p = Prefs(ctx)
            val devs = p.savedDevices
            if ((0 until devs.length()).none { devs.getJSONObject(it).optString("kind") != "ff" }) return
            if (!p.rangeOwn) url?.let { Net.getJson(it, "/api/config", 5000)?.optJSONObject("range")?.let { r -> p.rangeJson = r.toString() } }
            val range = p.rangeJson?.let { runCatching { JSONObject(it) }.getOrNull() } ?: return
            val data = runCatching { JSONObject(Reef.readAll(ctx)).optJSONArray("devices") }.getOrNull() ?: return
            val now = HashSet<String>()
            val names = mapOf("kh" to ("kh" to "KH"), "po4" to ("po" to "PO₄"), "ph" to ("ph" to "pH"))
            for (i in 0 until data.length()) {
                val d = data.getJSONObject(i)
                val items = d.optJSONArray("items") ?: continue
                for (j in 0 until items.length()) {
                    val it = items.getJSONObject(j)
                    val (pre, label) = names[it.optString("k")] ?: continue
                    if (!it.has("n") || !range.has(pre + "RL")) continue
                    val v = it.optDouble("n")
                    val lo = range.optDouble(pre + "RL")
                    val hi = range.optDouble(pre + "RH")
                    if (v >= lo && v <= hi) continue
                    val key = "${d.optString("url")}|${it.optString("k")}"
                    now += key
                    if (key !in p.reefReported) notify(
                        ctx, "reef$key", "$label außerhalb des Bereichs",
                        "${d.optString("name")}: ${it.optString("v")} – " + if (v < lo) "unter ${fmtN(lo)}" else "über ${fmtN(hi)}"
                    )
                }
            }
            p.reefReported = now
        }

        private fun fmtN(v: Double) = v.toString().replace('.', ',').removeSuffix(",0")

        private fun notify(ctx: Context, key: String, title: String, text: String) {
            if (key == "emerg") return notifyEmergency(ctx, title, text)
            val nm = ctx.getSystemService(NotificationManager::class.java)
            nm.createNotificationChannel(
                NotificationChannel(CHANNEL, "Alarme", NotificationManager.IMPORTANCE_HIGH)
            )
            val open = PendingIntent.getActivity(
                ctx, 0, Intent(ctx, MainActivity::class.java),
                PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
            )
            val n = Notification.Builder(ctx, CHANNEL)
                .setSmallIcon(R.drawable.ic_stat)
                .setContentTitle(title)
                .setContentText(text)
                .setColor(0xFF35D6FF.toInt())
                .setContentIntent(open)
                .setAutoCancel(true)
                .build()
            runCatching { nm.notify(key.hashCode(), n) }
        }
    }
}
