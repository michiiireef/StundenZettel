package de.frostfutter.app

/** Alles, was im Widget angezeigt werden kann (Schlüssel, Bezeichnung in der Auswahl). */
object WidgetItems {
    val ALL = listOf(
        "phase" to "Was der Automat gerade macht (mit Fortschritt)",
        "res" to "Futtervorrat (ml, % und Balken)",
        "t1" to "Temperatur Fühler 1 (Kältekammer)",
        "t2" to "Temperatur Fühler 2 (Kühlkörper)",
        "cool" to "Kühlleistung Peltier",
        "fan" to "Lüfter (% bzw. U/min)",
        "next" to "Nächste Fütterung",
        "today" to "Heute gefüttert",
        "last" to "Letzte Fütterung",
        "total" to "Anzahl Fütterungen gesamt",
        "reef" to "Werte der ReefManager-Geräte (KH, pH, Temperatur …)",
        "stamp" to "Uhrzeit der letzten Aktualisierung",
        "feed" to "Knopf „Jetzt füttern“ (mit Rückfrage)",
    )
    val DEFAULT = setOf("phase", "res", "t1", "cool", "next", "stamp")
}
