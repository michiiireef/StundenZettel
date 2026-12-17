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
                val s = url?.let { Net.status(it, 5000, net) }
                if (Prefs(this).notify) check(this, s, onWifi(this, net))
                if (StatusWidget.hasWidgets(this)) StatusWidget.refresh(this, net, s)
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
                if (!wifi) return  // unterwegs ohne VPN ist "nicht erreichbar" normal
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

        private fun notify(ctx: Context, key: String, title: String, text: String) {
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
