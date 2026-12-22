package de.frostfutter.app

import android.app.Application

/** Startet vor jeder Activity, jedem Widget und jedem Hintergrundjob. */
class App : Application() {
    override fun onCreate() {
        super.onCreate()
        // Fernzugriff (Cloud) gibt es nicht mehr: alte Zugangsdaten vom Handy löschen
        Prefs(this).dropCloud()
    }
}
