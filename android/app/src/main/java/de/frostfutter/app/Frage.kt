package de.frostfutter.app

/** Rückfrage der Oberfläche in Überschrift (kurze erste Frage oder Zeile) und Text teilen */
fun frageTeile(s: String): Pair<String?, String> {
    val zeile = s.indexOf("\n\n")
    val frage = s.indexOf("? ").let { if (it >= 0) it + 1 else -1 }
    val ende = listOf(zeile, frage).filter { it in 1..70 }.minOrNull() ?: return null to s
    val rest = s.substring(ende).trim()
    return if (rest.isEmpty()) null to s else s.substring(0, ende).trim() to rest
}
