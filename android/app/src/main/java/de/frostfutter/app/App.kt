package de.frostfutter.app

import android.app.Application

/** Startet vor jeder Activity, jedem Widget und jedem Hintergrundjob: Fernzugriff vorbereiten. */
class App : Application() {
    override fun onCreate() {
        super.onCreate()
        Cloud.init(this)
    }
}
