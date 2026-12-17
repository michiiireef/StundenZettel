package de.frostfutter.app

import android.content.Context

/** Einstellungen der App (zuletzt verbundenes Gerät, Benachrichtigungen). */
class Prefs(ctx: Context) {
    private val p = ctx.getSharedPreferences("frostfutter", Context.MODE_PRIVATE)

    var url: String?
        get() = p.getString("url", null)
        set(v) = p.edit().putString("url", v).apply()

    var notify: Boolean
        get() = p.getBoolean("notify", false)
        set(v) = p.edit().putBoolean("notify", v).apply()

    /** Bereits gemeldete Probleme, damit nicht bei jeder Prüfung erneut benachrichtigt wird. */
    var reported: Set<String>
        get() = p.getStringSet("reported", emptySet()) ?: emptySet()
        set(v) = p.edit().putStringSet("reported", v).apply()

    var failCount: Int
        get() = p.getInt("fails", 0)
        set(v) = p.edit().putInt("fails", v).apply()
}
