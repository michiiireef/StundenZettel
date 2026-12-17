package de.frostfutter.app

import android.content.Context
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

object Net {
    /** Normalisiert Eingaben wie "192.168.1.50" oder "frostfutter.local" zu "http://…". */
    fun normalize(input: String): String {
        var s = input.trim().trimEnd('/')
        if (!s.startsWith("http://") && !s.startsWith("https://")) s = "http://$s"
        return s
    }

    /** Liest /api/status. Gibt null zurück, wenn das Gerät nicht erreichbar oder kein Frostfutter-Automat ist. */
    fun status(base: String, timeoutMs: Int = 3000, network: Network? = null): JSONObject? = try {
        val u = URL("$base/api/status")
        val c = (network?.openConnection(u) ?: u.openConnection()) as HttpURLConnection
        c.connectTimeout = timeoutMs
        c.readTimeout = timeoutMs
        c.useCaches = false
        try {
            if (c.responseCode != 200) null
            else JSONObject(c.inputStream.bufferedReader().use { it.readText() }).takeIf { it.has("phase") }
        } finally {
            c.disconnect()
        }
    } catch (e: Exception) {
        null
    }

    /** WLAN-Netz suchen (wichtig im Setup-WLAN ohne Internet: sonst nimmt Android die mobilen Daten). */
    fun wifiNetwork(ctx: Context): Network? {
        val cm = ctx.getSystemService(ConnectivityManager::class.java)
        @Suppress("DEPRECATION")
        return cm.allNetworks.firstOrNull {
            cm.getNetworkCapabilities(it)?.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) == true
        }
    }

    /** Bindet die ganze App (auch die WebView) an das WLAN. */
    fun bindToWifi(ctx: Context, on: Boolean) {
        val cm = ctx.getSystemService(ConnectivityManager::class.java)
        cm.bindProcessToNetwork(if (on) wifiNetwork(ctx) else null)
    }
}
