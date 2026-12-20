package de.frostfutter.app

import android.content.Context
import android.net.nsd.NsdManager
import android.net.nsd.NsdServiceInfo
import android.net.wifi.WifiManager
import java.util.concurrent.Executors

/**
 * Findet Frostfutter-Automaten im WLAN über mDNS/DNS-SD (Dienst _http._tcp, den die Firmware anmeldet).
 * Frostfutter-Automaten werden über /api/status erkannt, andere Geräte mit Weboberfläche (z.B. ReefManager) gesondert gemeldet.
 */
class Discovery(private val ctx: Context, private val onFound: (name: String, url: String, frostfutter: Boolean) -> Unit) {
    private val nsd = ctx.getSystemService(NsdManager::class.java)
    private val io = Executors.newSingleThreadExecutor()
    private val queue = ArrayDeque<NsdServiceInfo>()
    private var resolving = false
    private var listener: NsdManager.DiscoveryListener? = null
    private var lock: WifiManager.MulticastLock? = null

    fun start() {
        if (listener != null) return
        lock = ctx.applicationContext.getSystemService(WifiManager::class.java)
            .createMulticastLock("frostfutter").apply { setReferenceCounted(false); acquire() }
        val l = object : NsdManager.DiscoveryListener {
            override fun onDiscoveryStarted(type: String) {}
            override fun onDiscoveryStopped(type: String) {}
            override fun onStartDiscoveryFailed(type: String, code: Int) {}
            override fun onStopDiscoveryFailed(type: String, code: Int) {}
            override fun onServiceLost(info: NsdServiceInfo) {}
            override fun onServiceFound(info: NsdServiceInfo) {
                synchronized(queue) { queue.addLast(info) }
                resolveNext()
            }
        }
        listener = l
        try {
            nsd.discoverServices("_http._tcp.", NsdManager.PROTOCOL_DNS_SD, l)
        } catch (e: Exception) {
            listener = null
        }
        // Zusätzlich den Standardnamen direkt probieren
        io.execute { check("frostfutter", "http://frostfutter.local") }
        io.execute { check("plankton", "http://plankton.local") }
    }

    fun stop() {
        listener?.let { runCatching { nsd.stopServiceDiscovery(it) } }
        listener = null
        runCatching { lock?.release() }
        synchronized(queue) { queue.clear() }
    }

    private fun resolveNext() {
        val next: NsdServiceInfo
        synchronized(queue) {
            if (resolving || queue.isEmpty()) return
            resolving = true
            next = queue.removeFirst()
        }
        @Suppress("DEPRECATION")
        nsd.resolveService(next, object : NsdManager.ResolveListener {
            override fun onResolveFailed(info: NsdServiceInfo, code: Int) = done()
            override fun onServiceResolved(info: NsdServiceInfo) {
                @Suppress("DEPRECATION")
                val host = info.host?.hostAddress
                if (host != null && !host.contains(':')) {
                    val port = if (info.port == 80 || info.port == 0) "" else ":${info.port}"
                    io.execute { check(info.serviceName, "http://$host$port") }
                }
                done()
            }
            private fun done() {
                synchronized(queue) { resolving = false }
                resolveNext()
            }
        })
    }

    private fun check(name: String, url: String) {
        when {
            Net.status(url, 2500) != null -> onFound(name, url, true)
            Net.probe(url) -> onFound(name, url, false)  // anderes Gerät mit Weboberfläche (z.B. ReefManager)
        }
    }
}
