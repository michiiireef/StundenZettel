package de.frostfutter.app

import org.json.JSONArray
import org.json.JSONObject

/**
 * Aquarien: jedes hat einen Namen und eine Liste von Geräte-Adressen (aus Prefs.savedDevices).
 * Gespeichert als [{"id","name","devs":[url,…]}].
 */
object Aquariums {
    fun all(p: Prefs): JSONArray = p.aquariums

    /** Beim ersten Start mit gespeicherten Geräten: alles in „Mein Aquarium“ übernehmen. */
    fun migrate(p: Prefs) {
        if (p.aquariums.length() > 0) return
        val d = p.savedDevices
        if (d.length() == 0) return
        val urls = JSONArray()
        for (i in 0 until d.length()) urls.put(d.getJSONObject(i).optString("url"))
        create(p, "Mein Aquarium", urls)
    }

    fun create(p: Prefs, name: String, urls: JSONArray = JSONArray()): JSONObject {
        val a = p.aquariums
        val o = JSONObject().put("id", "aq" + System.currentTimeMillis()).put("name", name).put("devs", urls)
        a.put(o)
        p.aquariums = a
        p.curAq = o.optString("id")
        return o
    }

    fun current(p: Prefs): JSONObject? {
        val a = p.aquariums
        if (a.length() == 0) return null
        for (i in 0 until a.length()) if (a.getJSONObject(i).optString("id") == p.curAq) return a.getJSONObject(i)
        return a.getJSONObject(0).also { p.curAq = it.optString("id") }
    }

    private fun edit(p: Prefs, id: String, f: (JSONObject) -> Unit) {
        val a = p.aquariums
        for (i in 0 until a.length()) if (a.getJSONObject(i).optString("id") == id) f(a.getJSONObject(i))
        p.aquariums = a
    }

    fun rename(p: Prefs, id: String, name: String) = edit(p, id) { it.put("name", name) }

    fun delete(p: Prefs, id: String) {
        val a = p.aquariums
        for (i in a.length() - 1 downTo 0) if (a.getJSONObject(i).optString("id") == id) a.remove(i)
        p.aquariums = a
        if (p.curAq == id) p.curAq = if (a.length() > 0) a.getJSONObject(0).optString("id") else null
    }

    fun urls(aq: JSONObject?): List<String> {
        val d = aq?.optJSONArray("devs") ?: return emptyList()
        return (0 until d.length()).map { d.optString(it) }
    }

    fun addDevice(p: Prefs, url: String) {
        val aq = current(p) ?: create(p, "Mein Aquarium")
        if (url in urls(aq)) return
        edit(p, aq.optString("id")) { it.optJSONArray("devs")?.put(url) ?: it.put("devs", JSONArray().put(url)) }
    }

    fun removeDevice(p: Prefs, url: String) {
        val aq = current(p) ?: return
        edit(p, aq.optString("id")) { o ->
            val d = o.optJSONArray("devs") ?: return@edit
            for (i in d.length() - 1 downTo 0) if (d.optString(i) == url) d.remove(i)
        }
    }

    /** Steht das Gerät noch in irgendeinem Aquarium? */
    fun inAny(p: Prefs, url: String): Boolean {
        val a = p.aquariums
        return (0 until a.length()).any { url in urls(a.getJSONObject(it)) }
    }
}
