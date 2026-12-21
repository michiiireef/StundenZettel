package de.frostfutter.app

import android.app.AlarmManager
import android.app.PendingIntent
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import org.json.JSONObject
import java.util.concurrent.Executors

/**
 * Wartung („Aquarium sauber machen“) für ein ganzes Aquarium:
 *  - Futterautomaten: deren Steckdosen mit „Bei Wartung ausschalten“ (der Automat schaltet sie selbst wieder ein)
 *  - Jebao-Pumpen: bis 60 min über den Futter-Modus der Pumpe (sie läuft danach von selbst wieder an),
 *    länger: ausschalten und zur Endzeit von der App wieder einschalten (Wecker im Hintergrund).
 * Nicht auf dem Haupt-Thread aufrufen.
 */
object Maint {
    private const val SP = "maint"

    private fun sp(ctx: Context) = ctx.getSharedPreferences(SP, Context.MODE_PRIVATE)

    /** Laufende Wartungen: {aqId: Endzeit (ms)} */
    fun state(ctx: Context): JSONObject {
        val o = runCatching { JSONObject(sp(ctx).getString("st", "{}")!!) }.getOrDefault(JSONObject())
        val now = System.currentTimeMillis()
        for (k in o.keys().asSequence().toList()) if (o.optJSONObject(k)?.optLong("end", 0) ?: 0 < now) o.remove(k)
        return o
    }

    private fun save(ctx: Context, o: JSONObject) = sp(ctx).edit().putString("st", o.toString()).apply()

    private fun devices(ctx: Context, aqId: String): List<JSONObject> {
        val p = Prefs(ctx)
        val aqs = p.aquariums
        val aq = (0 until aqs.length()).map { aqs.getJSONObject(it) }.firstOrNull { it.optString("id") == aqId } ?: return emptyList()
        val urls = Aquariums.urls(aq).toSet()
        val a = p.savedDevices
        return (0 until a.length()).map { a.getJSONObject(it) }.filter { it.optString("url") in urls }
    }

    private fun jebao(ctx: Context, d: JSONObject, ch: JSONObject): Boolean {
        val url = d.optString("url")
        return Jebao.write(ctx, Jebao.ipOf(url), d.optString("pk").takeIf { it.length == 32 }, ch).optBoolean("ok")
    }

    /** Wartung starten (min > 0) oder beenden (min = 0). Ergebnis: {ok, fail:[Namen]} */
    fun run(ctx: Context, aqId: String, min: Int): JSONObject {
        val m = min.coerceIn(0, 1440)
        val devs = devices(ctx, aqId)
        val fail = org.json.JSONArray()
        val pool = Executors.newFixedThreadPool(4)
        val st = state(ctx)
        val long = m > 60
        val tasks = devs.mapNotNull { d ->
            when (d.optString("kind")) {
                "ff" -> pool.submit {
                    if (!Net.post(d.optString("url"), "/api/cmd", JSONObject().put("cmd", "maint").put("min", m).toString(), 5000))
                        synchronized(fail) { fail.put(d.optString("name")) }
                }
                "jebao" -> pool.submit {
                    val sc = Jebao.schema(ctx, d.optString("pk").takeIf { it.length == 32 })
                    val feed = sc?.byName("FeedSwitch") != null && sc.byName("FeedTime") != null
                    val ch = when {
                        m == 0 -> JSONObject().put("SwitchON", true).also { if (feed) it.put("FeedSwitch", false) }
                        feed && !long -> JSONObject().put("FeedTime", m).put("FeedSwitch", true)
                        else -> JSONObject().put("SwitchON", false)
                    }
                    if (!jebao(ctx, d, ch)) synchronized(fail) { fail.put(d.optString("name")) }
                }
                Plug.KIND -> if (d.optString("feed").isNotEmpty() && devs.any { it.optString("url") == d.optString("feed") }) null  // macht der Automat
                    else if (!d.optBoolean("maint", true)) null
                    else pool.submit {
                        // ohne Automat: Shelly schaltet sich selbst wieder ein, Tasmota schaltet der Wecker der App
                        val ok = if (m == 0) Plug.set(d, true) else Plug.set(d, false, if (d.optInt("type") in 1..2) m * 60 else 0)
                        if (!ok) synchronized(fail) { fail.put(d.optString("name")) }
                    }
                else -> null
            }
        }
        tasks.forEach { runCatching { it.get() } }
        pool.shutdown()
        if (m == 0) { st.remove(aqId); cancelAlarm(ctx, aqId) }
        else {
            val end = System.currentTimeMillis() + m * 60_000L
            st.put(aqId, JSONObject().put("end", end).put("min", m))
            setAlarm(ctx, aqId, end)
        }
        save(ctx, st)
        return JSONObject().put("ok", fail.length() == 0).put("fail", fail)
            .put("n", devs.count { it.optString("kind") in setOf("ff", "jebao", Plug.KIND) })
    }

    private fun pi(ctx: Context, aqId: String) = PendingIntent.getBroadcast(
        ctx, aqId.hashCode(), Intent(ctx, MaintReceiver::class.java).putExtra("aq", aqId),
        PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
    )

    private fun setAlarm(ctx: Context, aqId: String, at: Long) {
        val am = ctx.getSystemService(AlarmManager::class.java) ?: return
        am.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, at, pi(ctx, aqId))
    }

    private fun cancelAlarm(ctx: Context, aqId: String) {
        ctx.getSystemService(AlarmManager::class.java)?.cancel(pi(ctx, aqId))
    }
}

/** Ende der Wartung: Jebao-Pumpen wieder einschalten (Steckdosen schaltet der Automat selbst). */
class MaintReceiver : BroadcastReceiver() {
    override fun onReceive(ctx: Context, intent: Intent) {
        val aq = intent.getStringExtra("aq") ?: return
        val pending = goAsync()
        Thread {
            try {
                val app = ctx.applicationContext
                val p = Prefs(app)
                val aqs = p.aquariums
                val a = (0 until aqs.length()).map { aqs.getJSONObject(it) }.firstOrNull { it.optString("id") == aq }
                val urls = Aquariums.urls(a).toSet()
                val d = p.savedDevices
                for (i in 0 until d.length()) {
                    val o = d.getJSONObject(i)
                    if (o.optString("url") !in urls) continue
                    if (o.optString("kind") == Plug.KIND) {
                        // Tasmota ohne Automat: hier wieder einschalten
                        val ff = o.optString("feed")
                        val byFeeder = ff.isNotEmpty() && urls.contains(ff)
                        if (!byFeeder && o.optBoolean("maint", true) && o.optInt("type").let { it == 0 || it == 3 }) Plug.set(o, true)
                        continue
                    }
                    if (o.optString("kind") != "jebao") continue
                    // zweimal versuchen
                    repeat(2) {
                        val r = Jebao.write(app, Jebao.ipOf(o.optString("url")), o.optString("pk").takeIf { it.length == 32 },
                            JSONObject().put("SwitchON", true))
                        if (r.optBoolean("ok")) return@repeat
                        Thread.sleep(5000)
                    }
                }
                val sp = app.getSharedPreferences("maint", Context.MODE_PRIVATE)
                val st = runCatching { JSONObject(sp.getString("st", "{}")!!) }.getOrDefault(JSONObject())
                st.remove(aq)
                sp.edit().putString("st", st.toString()).apply()
            } finally { pending.finish() }
        }.start()
    }
}
