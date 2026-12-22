package de.frostfutter.app

import android.content.Context

/** Einstellungen der App (zuletzt verbundenes Gerät, Benachrichtigungen). */
class Prefs(ctx: Context) {
    private val p = ctx.getSharedPreferences("frostfutter", Context.MODE_PRIVATE)

    var url: String?
        get() = p.getString("url", null)
        set(v) = p.edit().putString("url", v).apply()

    /** Automat, den das Widget anzeigt (unabhängig davon, welcher zuletzt in der App geöffnet war) */
    var widgetUrl: String?
        get() = p.getString("wurl", null)
        set(v) = p.edit().putString("wurl", v).apply()

    /** Gewählter Widget-Automat; sonst der erste Frostfutter-Automat, sonst der erste Automat, sonst der zuletzt geöffnete */
    val widgetDevice: String?
        get() {
            val a = savedDevices
            val ff = (0 until a.length()).map { a.getJSONObject(it) }.filter { it.optString("kind") == "ff" }
            widgetUrl?.let { w -> if (ff.any { it.optString("url") == w }) return w }
            return ff.firstOrNull { it.optString("type", "frostfutter") != "plankton" }?.optString("url")
                ?: ff.firstOrNull()?.optString("url") ?: url
        }

    /** Darstellung der App (JSON: acc, txt, shadow) */
    var theme: String
        get() = p.getString("theme", "{}") ?: "{}"
        set(v) = p.edit().putString("theme", v).apply()

    var notify: Boolean
        get() = p.getBoolean("notify", false)
        set(v) = p.edit().putBoolean("notify", v).apply()

    /** Bereits gemeldete Probleme, damit nicht bei jeder Prüfung erneut benachrichtigt wird. */
    var reported: Set<String>
        get() = p.getStringSet("reported", emptySet()) ?: emptySet()
        set(v) = p.edit().putStringSet("reported", v).apply()

    /** Zuletzt bekannte IP des Automaten (Rückfall, wenn der Name im Hintergrund nicht aufgelöst wird) */
    var lastIp: String?
        get() = p.getString("lastIp", null)
        set(v) = p.edit().putString("lastIp", v).apply()

    var failCount: Int
        get() = p.getInt("fails", 0)
        set(v) = p.edit().putInt("fails", v).apply()

    // Letzter Status für das Widget
    /** Großes Widget: der zweite Futterautomat (der andere als widgetDevice) */
    val widgetDevice2: String?
        get() {
            val a = savedDevices
            val main = widgetDevice
            return (0 until a.length()).map { a.getJSONObject(it) }
                .firstOrNull { it.optString("kind") == "ff" && it.optString("url") != main }?.optString("url")
        }

    var widget2Json: String?
        get() = p.getString("w2json", null)
        set(v) = p.edit().putString("w2json", v).apply()

    var widget2Url: String?
        get() = p.getString("w2url", null)
        set(v) = p.edit().putString("w2url", v).apply()

    var widget2Ok: Boolean
        get() = p.getBoolean("w2ok", true)
        set(v) = p.edit().putBoolean("w2ok", v).apply()

    var widgetJson: String?
        get() = p.getString("wjson", null)
        set(v) = p.edit().putString("wjson", v).apply()

    var widgetTime: Long
        get() = p.getLong("wtime", 0)
        set(v) = p.edit().putLong("wtime", v).apply()

    var widgetOk: Boolean
        get() = p.getBoolean("wok", true)
        set(v) = p.edit().putBoolean("wok", v).apply()

    var widgetBusy: Boolean
        get() = p.getBoolean("wbusy", false)
        set(v) = p.edit().putBoolean("wbusy", v).apply()

    /** Was im Widget angezeigt wird (Schlüssel aus WidgetItems). */
    var widgetItems: Set<String>
        get() = p.getStringSet("witems", null) ?: WidgetItems.DEFAULT
        set(v) = p.edit().putStringSet("witems", v).apply()

    var widgetTitle: String
        get() = p.getString("wtitle", "Frostfutter") ?: "Frostfutter"
        set(v) = p.edit().putString("wtitle", v).apply()

    /** Gespeicherte Geräte: [{"name","url","kind":"ff"|"web"}] */
    var savedDevices: org.json.JSONArray
        get() = runCatching { org.json.JSONArray(p.getString("devs", "[]")) }.getOrDefault(org.json.JSONArray())
        set(v) = p.edit().putString("devs", v.toString()).apply()

    /** Letzte Messwerte der ReefManager-/Web-Geräte (JSON von Reef.readAll) */
    var reefJson: String?
        get() = p.getString("reef", null)
        set(v) = p.edit().putString("reef", v).apply()

    /** Farbbereiche (range) aus der Frostfutter-Konfiguration, für Benachrichtigungen im Hintergrund */
    var rangeJson: String?
        get() = p.getString("range", null)
        set(v) = p.edit().putString("range", v).apply()

    /** true: Farbbereiche werden in der App eingestellt (nicht mehr vom Futterautomaten übernehmen) */
    var rangeOwn: Boolean
        get() = p.getBoolean("rangeOwn", false)
        set(v) = p.edit().putBoolean("rangeOwn", v).apply()

    /** Aquarien: [{"id","name","devs":[url,…]}] */
    var aquariums: org.json.JSONArray
        get() = runCatching { org.json.JSONArray(p.getString("aqs", "[]")) }.getOrDefault(org.json.JSONArray())
        set(v) = p.edit().putString("aqs", v.toString()).apply()

    var curAq: String?
        get() = p.getString("curAq", null)
        set(v) = p.edit().putString("curAq", v).apply()

    var reefReported: Set<String>
        get() = p.getStringSet("reefRep", emptySet()) ?: emptySet()
        set(v) = p.edit().putStringSet("reefRep", v).apply()

    // Fernzugriff über MQTT (z.B. HiveMQ Cloud)
    var cloudOn: Boolean
        get() = p.getBoolean("cloudOn", false)
        set(v) = p.edit().putBoolean("cloudOn", v).apply()
    var cloudHost: String
        get() = p.getString("cloudHost", "") ?: ""
        set(v) = p.edit().putString("cloudHost", v).apply()
    var cloudPort: Int
        get() = p.getInt("cloudPort", 8883)
        set(v) = p.edit().putInt("cloudPort", v).apply()
    var cloudUser: String
        get() = p.getString("cloudUser", "") ?: ""
        set(v) = p.edit().putString("cloudUser", v).apply()
    var cloudPass: String
        get() = p.getString("cloudPass", "") ?: ""
        set(v) = p.edit().putString("cloudPass", v).apply()
    /** Adresse im Heimnetz -> Cloud-Kennung des Geräts (lernt die App aus /api/status) */
    var cloudIds: String
        get() = p.getString("cloudIds", "{}") ?: "{}"
        set(v) = p.edit().putString("cloudIds", v).apply()
    /** zufällige Kennung dieser App beim MQTT-Server */
    val cloudAppId: String
        get() = p.getString("cloudApp", null) ?: ("app" + java.util.UUID.randomUUID().toString().replace("-", "").take(10)).also { p.edit().putString("cloudApp", it).apply() }
}
