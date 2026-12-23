package de.frostfutter.app

import android.app.Application
import android.os.Build
import android.os.Looper
import java.io.File
import java.io.PrintWriter
import java.io.StringWriter

/** Startet vor jeder Activity, jedem Widget und jedem Hintergrundjob. */
class App : Application() {
    override fun onCreate() {
        super.onCreate()
        installCrashGuard()
        // Fernzugriff (Cloud) gibt es nicht mehr: alte Zugangsdaten vom Handy löschen
        runCatching { Prefs(this).dropCloud() }
    }

    /**
     * Fehler in Hintergrund-Threads (Widget, Abfragen) beenden nicht mehr die ganze App, sondern werden nur
     * protokolliert. Fehler auf dem Haupt-Thread werden protokolliert und dann wie bisher behandelt.
     * Der letzte Fehlerbericht wird beim nächsten Start angezeigt.
     */
    private fun installCrashGuard() {
        val prev = Thread.getDefaultUncaughtExceptionHandler()
        Thread.setDefaultUncaughtExceptionHandler { t, e ->
            val main = t === Looper.getMainLooper().thread
            runCatching { write(this, t.name, e, !main) }
            if (main) prev?.uncaughtException(t, e)
        }
    }

    companion object {
        fun crashFile(ctx: android.content.Context) = File(ctx.filesDir, "last_crash.txt")

        fun write(ctx: android.content.Context, thread: String, e: Throwable, caught: Boolean) {
            val sw = StringWriter(); e.printStackTrace(PrintWriter(sw))
            val v = runCatching { ctx.packageManager.getPackageInfo(ctx.packageName, 0).versionName }.getOrNull()
            crashFile(ctx).writeText(
                "App $v · Android ${Build.VERSION.RELEASE} (SDK ${Build.VERSION.SDK_INT}) · ${Build.MANUFACTURER} ${Build.MODEL}\n" +
                "Zeit: ${java.text.SimpleDateFormat("dd.MM.yyyy HH:mm:ss", java.util.Locale.GERMANY).format(java.util.Date())}\n" +
                "Thread: $thread${if (caught) " (abgefangen, App lief weiter)" else ""}\n\n" + sw.toString().take(12000)
            )
        }
    }
}
