package de.frostfutter.app

import android.content.Context
import android.net.wifi.WifiManager
import org.json.JSONArray
import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.io.InputStream
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.HttpURLConnection
import java.net.InetAddress
import java.net.InetSocketAddress
import java.net.Socket
import java.net.SocketTimeoutException
import java.net.URL

/**
 * Jebao-Pumpen (WLAN, Gizwits-Modul) direkt im Heimnetz steuern – ohne Jebao-Cloud.
 *
 * Das Protokoll (Gizwits "GAgent" LAN) folgt der Beschreibung aus dem Projekt
 * ha-jebao-pumps von markosharknz1 (MIT-Lizenz, Copyright (c) 2026 markosharknz1).
 *
 *  - Suche:   UDP-Broadcast an Port 12414, Antwort Befehl 0x0004 (enthält den product_key)
 *  - Steuern: TCP 12416 – Passcode holen (0x0006/0x0007), anmelden (0x0008/0x0009),
 *             Status lesen (0x0090 [0x02] -> 0x0091), schreiben (0x0093 seq+p0 -> 0x0094)
 *  - Rahmen:  00 00 00 03 | Länge (Varint) | 00 | Befehl (2 Byte) | Nutzdaten
 *
 * Welche Werte eine Pumpe hat, beschreibt ein Datenpunkt-Schema je Modell (product_key).
 * Das Schema der "Local Wavemaker (WiFi+BLE)" liegt in der App, andere werden einmal
 * vom Gizwits-Server geladen und gespeichert.
 */
object Jebao {
    const val UDP_PORT = 12414
    const val TCP_PORT = 12416
    internal var tcpPort = TCP_PORT  // nur für Tests änderbar
    private val MAGIC = byteArrayOf(0, 0, 0, 3)
    const val DEFAULT_PK = "54114ccdac1e41c0bb17e222887c07ba"

    // ------------------------------------------------------------------ Schema
    class Attr(
        val id: Int, val name: String, val display: String, val type: String, val writable: Boolean, val fault: Boolean,
        val bitUnit: Boolean, val byteOff: Int, val bitOff: Int, val len: Int,
        val enums: List<String>?, val min: Int, val max: Int, val ratio: Double, val add: Double,
    )

    class Schema(val pk: String, val name: String, val attrs: List<Attr>) {
        val writable = attrs.filter { it.writable }
        fun byName(n: String) = attrs.firstOrNull { it.name == n }
        // Bit-Gruppe am Anfang: reichen die Bits ab Byte 0 über Bit 7 hinaus, bilden die ersten
        // [groupWidth] Bytes EINE große Zahl (Big-Endian) – Bit 0 liegt dann im LETZTEN Byte der Gruppe.
        private val groupEnd = attrs.filter { it.bitUnit && it.byteOff == 0 }.maxOfOrNull { it.bitOff + it.len } ?: 0
        val swapped = groupEnd > 7
        val groupWidth = if (groupEnd == 0) 0 else if (groupEnd <= 7) 1 else maxOf(2, (groupEnd + 7) / 8)
    }

    fun parseSchema(j: JSONObject): Schema {
        val ent = j.getJSONArray("entities").getJSONObject(0).getJSONArray("attrs")
        val l = ArrayList<Attr>()
        for (i in 0 until ent.length()) {
            val a = ent.getJSONObject(i)
            val p = a.getJSONObject("position")
            val us = a.optJSONObject("uint_spec")
            val en = a.optJSONArray("enum")
            l += Attr(
                a.getInt("id"), a.getString("name"), a.optString("display_name"), a.getString("data_type"),
                a.optString("type") == "status_writable", a.optString("type") == "fault",
                p.optString("unit") == "bit", p.getInt("byte_offset"), p.optInt("bit_offset"), p.getInt("len"),
                en?.let { e -> (0 until e.length()).map { e.getString(it) } },
                us?.optInt("min") ?: 0, us?.optInt("max") ?: 255, us?.optDouble("ratio", 1.0) ?: 1.0, us?.optDouble("addition", 0.0) ?: 0.0,
            )
        }
        l.sortBy { it.id }
        return Schema(j.optString("product_key"), j.optString("name_en", j.optString("name")), l)
    }

    /** Schema aus der App, aus dem Speicher oder (einmalig) vom Gizwits-Server. */
    fun schema(ctx: Context, pk: String?): Schema? {
        val key = (pk ?: DEFAULT_PK).ifEmpty { DEFAULT_PK }
        if (!key.matches(Regex("[0-9a-f]{32}"))) return null
        runCatching { ctx.assets.open("jebao/$key.json").use { return parseSchema(JSONObject(it.readBytes().toString(Charsets.UTF_8))) } }
        val sp = ctx.getSharedPreferences("jebao", Context.MODE_PRIVATE)
        sp.getString("schema_$key", null)?.let { s -> runCatching { return parseSchema(JSONObject(s)) } }
        return runCatching {
            val c = URL("http://usapi.gizwits.com/app/datapoint?product_key=$key").openConnection() as HttpURLConnection
            c.connectTimeout = 8000; c.readTimeout = 15000
            c.setRequestProperty("x-gizwits-application-id", "c3703c4888ec4736a3a0d9425c321604")
            val txt = c.inputStream.use { it.readBytes().toString(Charsets.UTF_8) }
            c.disconnect()
            val s = parseSchema(JSONObject(txt))
            sp.edit().putString("schema_$key", txt).apply()
            s
        }.getOrNull()
    }

    // ------------------------------------------------------------------ Rahmen
    private fun varint(n0: Int): ByteArray {
        var n = n0
        val o = ByteArrayOutputStream()
        while (true) {
            val b = n and 0x7F
            n = n ushr 7
            if (n != 0) o.write(b or 0x80) else { o.write(b); return o.toByteArray() }
        }
    }

    fun frame(cmd: Int, payload: ByteArray = ByteArray(0)): ByteArray {
        val data = byteArrayOf(0, (cmd shr 8).toByte(), cmd.toByte()) + payload
        return MAGIC + varint(data.size) + data
    }

    class Frame(val cmd: Int, val payload: ByteArray)

    /** Rahmen aus einem Puffer (UDP) */
    private fun decode(buf: ByteArray, len: Int): Frame? {
        if (len < 8 || buf[0].toInt() != 0 || buf[1].toInt() != 0 || buf[2].toInt() != 0 || buf[3].toInt() != 3) return null
        var pos = 4; var n = 0; var sh = 0
        while (pos < len) { val b = buf[pos++].toInt() and 0xFF; n = n or ((b and 0x7F) shl sh); if (b and 0x80 == 0) break; sh += 7 }
        if (pos + n > len || n < 3) return null
        val cmd = ((buf[pos + 1].toInt() and 0xFF) shl 8) or (buf[pos + 2].toInt() and 0xFF)
        return Frame(cmd, buf.copyOfRange(pos + 3, pos + n))
    }

    private fun readFully(inp: InputStream, n: Int): ByteArray {
        val b = ByteArray(n); var o = 0
        while (o < n) { val r = inp.read(b, o, n - o); if (r < 0) throw java.io.EOFException(); o += r }
        return b
    }

    private fun readFrame(inp: InputStream): Frame {
        val m = readFully(inp, 4)
        if (!m.contentEquals(MAGIC)) throw java.io.IOException("Falsche Antwort")
        var n = 0; var sh = 0
        while (true) { val b = inp.read(); if (b < 0) throw java.io.EOFException(); n = n or ((b and 0x7F) shl sh); if (b and 0x80 == 0) break; sh += 7 }
        val d = readFully(inp, n)
        return Frame(((d[1].toInt() and 0xFF) shl 8) or (d[2].toInt() and 0xFF), d.copyOfRange(3, d.size))
    }

    // ------------------------------------------------------------------ Suche
    /** Pumpen im WLAN suchen: [{ip, mac, pk, did}] */
    fun discover(ctx: Context, ms: Int = 3000): JSONArray {
        val out = JSONArray()
        val seen = HashSet<String>()
        val wm = ctx.applicationContext.getSystemService(Context.WIFI_SERVICE) as WifiManager
        val lock = wm.createMulticastLock("jebao").apply { setReferenceCounted(false); runCatching { acquire() } }
        try {
            DatagramSocket(null).use { s ->
                s.reuseAddress = true
                s.broadcast = true
                runCatching { Net.wifiNetwork(ctx)?.bindSocket(s) }
                s.bind(InetSocketAddress(0))
                s.soTimeout = 400
                val req = frame(0x0003)
                val targets = mutableListOf(InetAddress.getByName("255.255.255.255"))
                @Suppress("DEPRECATION")
                runCatching {
                    val d = wm.dhcpInfo
                    if (d != null && d.ipAddress != 0) {
                        val bc = (d.ipAddress and d.netmask) or d.netmask.inv()
                        targets += InetAddress.getByAddress(byteArrayOf(bc.toByte(), (bc shr 8).toByte(), (bc shr 16).toByte(), (bc shr 24).toByte()))
                    }
                }
                val end = System.currentTimeMillis() + ms
                var nextSend = 0L
                val buf = ByteArray(1024)
                while (System.currentTimeMillis() < end) {
                    if (System.currentTimeMillis() >= nextSend) {
                        for (t in targets) runCatching { s.send(DatagramPacket(req, req.size, t, UDP_PORT)) }
                        nextSend = System.currentTimeMillis() + 1000
                    }
                    val p = DatagramPacket(buf, buf.size)
                    try { s.receive(p) } catch (e: SocketTimeoutException) { continue }
                    val f = decode(p.data, p.length) ?: continue
                    if (f.cmd != 0x0004) continue
                    val ip = p.address.hostAddress ?: continue
                    if (!seen.add(ip)) continue
                    out.put(parseDiscovery(f.payload).put("ip", ip))
                }
            }
        } catch (_: Exception) {
        } finally { runCatching { lock.release() } }
        return out
    }

    /** Eine bekannte IP direkt fragen (für per IP hinzugefügte Pumpen): {ip, pk, mac, did} oder null */
    fun probe(ctx: Context, ip: String, ms: Int = 2500): JSONObject? = try {
        DatagramSocket().use { s ->
            runCatching { Net.wifiNetwork(ctx)?.bindSocket(s) }
            s.soTimeout = 500
            val req = frame(0x0003)
            val end = System.currentTimeMillis() + ms
            val buf = ByteArray(1024)
            var res: JSONObject? = null
            while (res == null && System.currentTimeMillis() < end) {
                s.send(DatagramPacket(req, req.size, InetAddress.getByName(ip), UDP_PORT))
                val p = DatagramPacket(buf, buf.size)
                try { s.receive(p) } catch (e: SocketTimeoutException) { continue }
                val f = decode(p.data, p.length) ?: continue
                if (f.cmd == 0x0004) res = parseDiscovery(f.payload).put("ip", ip)
            }
            res
        }
    } catch (_: Exception) { null }

    /** Antwort der Suche: Felder mit 2-Byte-Länge (did, mac, wifi-Version, product_key, …). */
    private fun parseDiscovery(p: ByteArray): JSONObject {
        val o = JSONObject()
        val fields = ArrayList<ByteArray>()
        var i = 0
        while (i + 2 <= p.size) {
            val n = ((p[i].toInt() and 0xFF) shl 8) or (p[i + 1].toInt() and 0xFF)
            if (n == 0 || i + 2 + n > p.size) break
            fields += p.copyOfRange(i + 2, i + 2 + n); i += 2 + n
        }
        val txt = String(p, Charsets.ISO_8859_1)
        Regex("[0-9a-f]{32}").find(txt)?.let { o.put("pk", it.value) }
        fields.firstOrNull()?.let { if (it.all { b -> b in 0x20..0x7E }) o.put("did", String(it, Charsets.US_ASCII)) }
        fields.firstOrNull { it.size == 6 }?.let { m -> o.put("mac", m.joinToString(":") { "%02X".format(it) }) }
            ?: fields.firstOrNull { it.size == 12 && it.all { b -> b in 0x30..0x7A } }?.let { o.put("mac", String(it, Charsets.US_ASCII).uppercase()) }
        return o
    }

    // ------------------------------------------------------------------ Sitzung
    private class Session(ip: String, bind: (Socket) -> Unit) : AutoCloseable {
        val s = Socket()
        private var seq = 0
        var used = System.currentTimeMillis()
        init {
            runCatching { bind(s) }
            s.connect(InetSocketAddress(ip, tcpPort), 4000)
            s.soTimeout = 4000
        }
        private val inp = s.getInputStream()
        private val out = s.getOutputStream()
        fun send(cmd: Int, p: ByteArray = ByteArray(0)) { out.write(frame(cmd, p)); out.flush() }
        fun expect(cmd: Int): Frame { repeat(6) { val f = readFrame(inp); if (f.cmd == cmd) return f }; throw java.io.IOException("Keine Antwort") }

        fun login() {
            send(0x0006)
            val pc = expect(0x0007).payload
            if (pc.size < 2) throw java.io.IOException("Pumpe nicht im Kopplungsmodus")
            val n = ((pc[0].toInt() and 0xFF) shl 8) or (pc[1].toInt() and 0xFF)
            if (n == 0 || pc.size < 2 + n) throw java.io.IOException("Pumpe nicht im Kopplungsmodus")
            val code = pc.copyOfRange(2, 2 + n)
            send(0x0008, byteArrayOf((n shr 8).toByte(), n.toByte()) + code)
            val r = expect(0x0009).payload
            if (r.isEmpty() || r.last().toInt() != 0) throw java.io.IOException("Anmeldung abgelehnt")
        }

        /** Alles verwerfen, was die Pumpe von sich aus geschickt hat (alte Statusmeldungen, Quittungen). */
        fun drain() {
            s.soTimeout = 150
            try { while (true) readFrame(inp) } catch (_: Exception) {} finally { s.soTimeout = 4000 }
        }

        /**
         * Status lesen. Die Pumpe schickt zwischendurch von sich aus Meldungen (0x04), die älter
         * sein können als die Antwort auf unsere Frage. Darum: vorher leeren und die direkte
         * Antwort (0x03) bevorzugen; nur wenn keine kommt, die letzte Meldung nehmen.
         */
        fun status(): ByteArray {
            drain()
            send(0x0090, byteArrayOf(0x02))
            var last: ByteArray? = null
            repeat(6) {
                val f = try { readFrame(inp) } catch (e: java.net.SocketTimeoutException) { return last ?: throw java.io.IOException("Keine Antwort") }
                if (f.cmd != 0x0091 || f.payload.isEmpty()) return@repeat
                val a = f.payload[0].toInt()
                if (a == 3) return f.payload.copyOfRange(1, f.payload.size)
                if (a == 4) last = f.payload.copyOfRange(1, f.payload.size)
            }
            return last ?: throw java.io.IOException("Unerwarteter Status")
        }

        fun control(p0: ByteArray): ByteArray {
            seq++
            send(0x0093, byteArrayOf((seq shr 24).toByte(), (seq shr 16).toByte(), (seq shr 8).toByte(), seq.toByte()) + p0)
            return expect(0x0094).payload
        }

        override fun close() { runCatching { s.close() } }
    }

    // ------------------------------------------------------------------ Werte
    fun decode(sc: Schema, raw: ByteArray): JSONObject {
        val o = JSONObject()
        for (a in sc.attrs) {
            if (a.bitUnit) {
                var v = 0
                if (a.byteOff == 0 && sc.swapped) {
                    var g = 0L
                    for (i in 0 until sc.groupWidth) g = (g shl 8) or ((raw.getOrNull(i)?.toLong() ?: 0L) and 0xFF)
                    v = ((g shr a.bitOff) and ((1L shl a.len) - 1)).toInt()
                } else for (i in 0 until a.len) {
                    val lb = a.bitOff + i
                    val idx = a.byteOff + (lb shr 3)
                    if (idx >= raw.size) continue
                    v = v or (((raw[idx].toInt() shr (lb and 7)) and 1) shl i)
                }
                if (a.type == "bool") o.put(a.name, v != 0) else o.put(a.name, v)
            } else if (a.type == "uint8" && a.byteOff < raw.size) {
                val v = (raw[a.byteOff].toInt() and 0xFF) * a.ratio + a.add
                o.put(a.name, if (v == Math.floor(v)) v.toLong() else v)
            }
        }
        return o
    }

    /** p0 für Schreiben: 0x01 + attrFlags (umgedreht) + attrVals; nur markierte Werte gelten. */
    fun buildControl(sc: Schema, ch: JSONObject): ByteArray {
        val w = sc.writable
        val maxId = w.maxOf { it.id }
        val flags = ByteArray(maxId / 8 + 1)
        val vals = ByteArray(maxOf(sc.groupWidth, w.maxOf { it.byteOff + if (it.bitUnit) 1 else it.len }))
        for (k in ch.keys()) {
            val a = sc.byName(k) ?: continue
            if (!a.writable) continue
            flags[a.id / 8] = (flags[a.id / 8].toInt() or (1 shl (a.id % 8))).toByte()
            if (a.bitUnit) {
                val raw = when (val v = ch.get(k)) { is Boolean -> if (v) 1 else 0; is Number -> v.toInt(); else -> v.toString().toIntOrNull() ?: 0 }
                    .coerceIn(0, (1 shl a.len) - 1)
                if (a.byteOff == 0 && sc.swapped) {
                    var g = 0L
                    for (i in 0 until sc.groupWidth) g = (g shl 8) or (vals[i].toLong() and 0xFF)
                    val mask = (1L shl a.len) - 1
                    g = (g and (mask shl a.bitOff).inv()) or ((raw.toLong() and mask) shl a.bitOff)
                    for (i in sc.groupWidth - 1 downTo 0) { vals[i] = (g and 0xFF).toByte(); g = g shr 8 }
                } else for (i in 0 until a.len) {
                    val lb = a.bitOff + i
                    val db = a.byteOff + (lb shr 3)
                    val bit = 1 shl (lb and 7)
                    vals[db] = (if ((raw shr i) and 1 == 1) vals[db].toInt() or bit else vals[db].toInt() and bit.inv()).toByte()
                }
            } else if (a.type == "uint8") {
                val raw = Math.round((ch.getDouble(k) - a.add) / a.ratio).toInt().coerceIn(a.min, a.max)
                vals[a.byteOff] = raw.toByte()
            }
        }
        flags.reverse()
        return byteArrayOf(1) + flags + vals
    }

    /** Je Pumpe nur eine Verbindung gleichzeitig – das kleine WLAN-Modul verkraftet keine zwei. */
    private val locks = java.util.concurrent.ConcurrentHashMap<String, Any>()
    private inline fun <T> one(ip: String, f: () -> T): T = synchronized(locks.getOrPut(ip) { Any() }) { f() }

    /**
     * Verbindung offen halten: Aufbau + Anmeldung kosten bei jedem Befehl spürbar Zeit.
     * Eine Verbindung wird wiederverwendet, solange sie in den letzten 20 s benutzt wurde.
     * Geht etwas schief, einmal mit frischer Verbindung neu versuchen.
     */
    private val conns = java.util.concurrent.ConcurrentHashMap<String, Session>()
    private fun wifiBind(ctx: Context): (Socket) -> Unit = { s -> Net.wifiNetwork(ctx)?.bindSocket(s) }
    internal fun forget(ip: String) { conns.remove(ip)?.close() }
    private fun <T> session(bind: (Socket) -> Unit, ip: String, f: (Session) -> T): T = one(ip) {
        var old = conns.remove(ip)
        if (old != null && (old.s.isClosed || System.currentTimeMillis() - old.used > 20_000)) { old.close(); old = null }
        val first = old != null
        val s = old ?: Session(ip, bind).let { n -> try { n.login(); n } catch (e: Exception) { n.close(); throw e } }
        try { f(s).also { s.used = System.currentTimeMillis(); conns[ip] = s } }
        catch (e: Exception) {
            s.close()
            if (!first) throw e
            Session(ip, bind).let { n -> try { n.login(); f(n).also { n.used = System.currentTimeMillis(); conns[ip] = n } } catch (e2: Exception) { n.close(); throw e2 } }
        }
    }

    /** Status lesen: {ok, v:{Name:Wert}} oder {ok:false, err} */
    fun read(ctx: Context, ip: String, pk: String?): JSONObject =
        schema(ctx, pk)?.let { read(it, ip, wifiBind(ctx)) } ?: JSONObject().put("ok", false).put("err", "Pumpenmodell unbekannt (Schema nicht geladen)")

    internal fun read(sc: Schema, ip: String, bind: (Socket) -> Unit): JSONObject = try {
        session(bind, ip) { s -> val raw = s.status(); JSONObject().put("ok", true).put("v", decode(sc, raw)).put("len", raw.size) }
    } catch (e: Exception) {
        JSONObject().put("ok", false).put("err", e.message ?: e.javaClass.simpleName)
    }

    private fun same(a: Any?, b: Any?): Boolean {
        if (a is Boolean || b is Boolean) return a.toString() == b.toString()
        val x = a.toString().toDoubleOrNull(); val y = b.toString().toDoubleOrNull()
        return if (x != null && y != null) Math.abs(x - y) < 0.01 else a.toString() == b.toString()
    }

    /** Werte setzen und danach neu lesen */
    fun write(ctx: Context, ip: String, pk: String?, ch: JSONObject): JSONObject =
        schema(ctx, pk)?.let { write(it, ip, ch, wifiBind(ctx)) } ?: JSONObject().put("ok", false).put("err", "Pumpenmodell unbekannt (Schema nicht geladen)")

    internal fun write(sc: Schema, ip: String, ch: JSONObject, bind: (Socket) -> Unit): JSONObject = try {
        session(bind, ip) { s ->
            val p0 = buildControl(sc, ch)
            val ack = s.control(p0)
            // übernommen? Bis zu 4-mal nachsehen – die Pumpe braucht manchmal etwas.
            // (Ein/Aus meldet sie nicht zuverlässig zurück – nicht prüfen)
            val keys = ch.keys().asSequence().filter { it != "SwitchON" && it != "Switch" && it != "switch" }.toList()
            var raw = ByteArray(0); var v = JSONObject(); var miss = keys
            for (i in 0 until 4) {
                Thread.sleep(if (i == 0) 250 else 600)
                raw = s.status(); v = decode(sc, raw)
                miss = keys.filter { v.has(it) && !same(v.get(it), ch.get(it)) }
                if (miss.isEmpty()) break
            }
            val got = JSONObject(); for (k in miss) got.put(k, v.opt(k))
            JSONObject().put("ok", true).put("v", v).put("len", raw.size).put("sent", p0.size).put("ack", ack.joinToString("") { "%02x".format(it) })
                .put("miss", JSONArray(miss)).put("got", got).put("timer", v.optBoolean("TimerON"))
        }
    } catch (e: Exception) {
        JSONObject().put("ok", false).put("err", e.message ?: e.javaClass.simpleName)
    }

    /** Schreibbare und Fehler-Werte für die Oberfläche: [{n, t, en?, min, max, w, f}] */
    fun describe(ctx: Context, pk: String?): JSONObject {
        val sc = schema(ctx, pk) ?: return JSONObject().put("ok", false)
        val a = JSONArray()
        for (x in sc.attrs) {
            if (x.type == "binary") continue
            val o = JSONObject().put("n", x.name).put("d", x.display).put("t", x.type).put("w", x.writable).put("f", x.fault)
                .put("min", x.min).put("max", x.max)
            x.enums?.let { o.put("en", JSONArray(it)) }
            if (x.enums == null && x.type == "uint8") UINT_ENUM[sc.pk]?.get(x.name)?.let { o.put("t", "enum").put("en", JSONArray(it)).put("de", true) }
            a.put(o)
        }
        return JSONObject().put("ok", true).put("model", sc.name).put("attrs", a)
    }

    /** Modelle, deren Wellenmodus eine Zahl statt einer Liste ist (Werte laut Datenpunkt-Beschreibung). */
    private val PRO_MODES = listOf("Puls-Welle", "Sinus-Welle", "Konstante Strömung", "Zufalls-Welle", "Gezeiten", "Nährstoff-Welle", "Zirkulation", "Futterpause", "Eigene Welle")
    val UINT_ENUM = mapOf("50dbc92221fd4d33ae69a1fedd43b555" to mapOf("Mode" to PRO_MODES, "AutoMode" to PRO_MODES))

    fun ipOf(url: String) = url.removePrefix("jebao://").substringBefore('/')
}
