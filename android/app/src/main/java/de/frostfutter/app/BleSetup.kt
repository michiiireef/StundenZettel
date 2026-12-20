package de.frostfutter.app

import android.Manifest
import android.app.Activity
import android.app.AlertDialog
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.text.InputType
import android.view.View
import android.widget.ArrayAdapter
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.TextView
import org.json.JSONObject

/**
 * Ablauf "Über Bluetooth einrichten": Automat suchen, verbinden, WLAN-Daten senden.
 * Bei Erfolg wird [onOpen] mit der neuen Adresse aufgerufen.
 */
class BleSetup(private val act: Activity, private val onOpen: (String) -> Unit) {
    companion object { const val REQ_PERM = 7 }

    private val ui = Handler(Looper.getMainLooper())
    private val ble = BleClient(act)
    private var dialog: AlertDialog? = null
    private val theme = android.R.style.Theme_Material_Dialog_Alert

    private fun perms(): Array<String> =
        if (Build.VERSION.SDK_INT >= 31) arrayOf(Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT)
        else arrayOf(Manifest.permission.ACCESS_FINE_LOCATION)

    fun start() {
        if (!ble.available) {
            msg("Kein Bluetooth", "Dieses Handy unterstützt kein Bluetooth LE.")
            return
        }
        val missing = perms().filter { act.checkSelfPermission(it) != PackageManager.PERMISSION_GRANTED }
        if (missing.isNotEmpty()) {
            act.requestPermissions(missing.toTypedArray(), REQ_PERM)
            return
        }
        if (!ble.enabled) {
            runCatching {
                @Suppress("DEPRECATION")
                act.startActivityForResult(Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE), REQ_PERM)
            }
            return
        }
        scan()
    }

    /** Aus onRequestPermissionsResult / onActivityResult aufrufen. */
    fun resume() {
        if (perms().all { act.checkSelfPermission(it) == PackageManager.PERMISSION_GRANTED } && ble.enabled) scan()
        else if (perms().any { act.checkSelfPermission(it) != PackageManager.PERMISSION_GRANTED })
            msg("Bluetooth", "Ohne die Berechtigung „Geräte in der Nähe“ kann die App den Automaten nicht per Bluetooth finden.")
    }

    private fun scan() {
        val names = ArrayList<String>()
        val devs = ArrayList<BluetoothDevice>()
        val list = ArrayAdapter(act, android.R.layout.simple_list_item_1, names)
        val d = AlertDialog.Builder(act, theme)
            .setTitle("Suche per Bluetooth …")
            .setAdapter(list) { _, i -> ble.stopScan(); connect(devs[i], names[i]) }
            .setNegativeButton("Abbrechen") { _, _ -> stop() }
            .setOnCancelListener { stop() }
            .create()
        d.show()
        dialog = d
        ble.scan { dev, name ->
            if (devs.none { it.address == dev.address }) {
                devs.add(dev); names.add(name); list.notifyDataSetChanged()
                d.setTitle("Automat antippen")
            }
        }
        ui.postDelayed({
            if (dialog === d && d.isShowing) {
                ble.stopScan()
                if (devs.isEmpty()) {
                    d.dismiss()
                    msg(
                        "Nichts gefunden",
                        "Bluetooth ist am Automaten nur kurz nach dem Einschalten an (mit WLAN ca. 10 s, ohne WLAN ca. 60 s).\n\n" +
                            "Automat kurz vom Strom nehmen, wieder einstecken und sofort erneut suchen."
                    )
                }
            }
        }, 12000)
    }

    private fun connect(dev: BluetoothDevice, name: String) {
        dialog?.dismiss()
        val wait = AlertDialog.Builder(act, theme).setTitle(name).setMessage("Verbinde …")
            .setNegativeButton("Abbrechen") { _, _ -> stop() }.setCancelable(false).create()
        wait.show()
        dialog = wait
        var form: Form? = null
        ble.onState = { s ->
            if (s != "connected" && form?.done != true) {
                dialog?.dismiss()
                msg(name, "Verbindung getrennt. Ist Bluetooth am Automaten schon abgeschaltet? Dann Automat neu starten und es nochmal versuchen.")
                ble.close()
            }
        }
        ble.onInfo = { j ->
            if (form == null) {
                wait.dismiss()
                form = Form(name, j).also { it.show() }
            } else form?.update(j)
        }
        ble.connect(dev)
    }

    private fun stop() {
        ble.stopScan()
        ble.close()
        dialog?.dismiss()
        dialog = null
    }

    private fun msg(title: String, text: String) {
        AlertDialog.Builder(act, theme).setTitle(title).setMessage(text).setPositiveButton("OK", null).show()
    }

    /** Dialog mit Gerätestatus und WLAN-Formular. */
    private inner class Form(val name: String, first: JSONObject) {
        var done = false
        private val dp = act.resources.displayMetrics.density
        private val status = TextView(act).apply { textSize = 15f; setPadding(0, 0, 0, (12 * dp).toInt()) }
        private val ssid = edit("WLAN-Name (SSID)", InputType.TYPE_CLASS_TEXT)
        private val pass = edit("WLAN-Passwort", InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_VARIATION_PASSWORD)
        private val key = edit("Setup-Passwort des Automaten", InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_VARIATION_PASSWORD)
            .apply { setText(if (first.optString("type") == "plankton" || first.optString("name").startsWith("Plankton")) "plankton" else "frostfutter") }
        private var info = first
        private var sent = false
        private lateinit var dlg: AlertDialog

        private fun edit(hint: String, type: Int) = EditText(act).apply {
            this.hint = hint
            isSingleLine = true  // vor inputType setzen, sonst hebt es die Passwort-Maskierung wieder auf
            inputType = type
            if (type and InputType.TYPE_TEXT_VARIATION_PASSWORD != 0)
                transformationMethod = android.text.method.PasswordTransformationMethod.getInstance()
        }

        fun show() {
            val p = (20 * dp).toInt()
            val box = LinearLayout(act).apply {
                orientation = LinearLayout.VERTICAL
                setPadding(p, p / 2, p, 0)
                addView(status); addView(ssid); addView(pass); addView(key)
            }
            ssid.setText(info.optString("ssid"))
            dlg = AlertDialog.Builder(act, theme)
                .setTitle(info.optString("name").ifEmpty { name })  // echter Gerätename vom Automaten, z.B. Plankton-1A2B
                .setView(box)
                .setPositiveButton("WLAN speichern", null)
                .setNeutralButton("Öffnen", null)
                .setNegativeButton("Schließen") { _, _ -> done = true; stop() }
                .setCancelable(false)
                .create()
            dlg.show()
            dialog = dlg
            dlg.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener { send() }
            dlg.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener { open() }
            update(info)
        }

        private fun send() {
            if (ssid.text.isBlank()) { ssid.error = "Bitte WLAN-Namen eingeben"; return }
            if (ble.writeWifi(ssid.text.toString().trim(), pass.text.toString(), key.text.toString())) {
                sent = true
                status.text = "WLAN-Daten gesendet, Automat verbindet sich …"
            } else status.text = "Senden fehlgeschlagen – nochmal versuchen."
        }

        private fun open() {
            val ip = info.optString("ip")
            if (ip.isEmpty()) return
            done = true
            stop()
            onOpen("http://$ip")
        }

        fun update(j: JSONObject) {
            info = j
            val sta = j.optBoolean("sta")
            val left = j.optInt("left")
            val w = j.optString("wifi")
            status.text = when {
                sent && w == "connecting" -> "Automat verbindet sich mit „${ssid.text}“ …"
                sent && w == "ok" && sta -> "✓ Verbunden mit ${j.optString("ssid")}\nIP-Adresse: ${j.optString("ip")}\nGespeichert. Tippe auf „Öffnen“."
                sent && w == "fail" -> "✗ Verbindung fehlgeschlagen. WLAN-Name und Passwort prüfen (nur 2,4-GHz-WLAN)."
                sent && w == "key" -> "✗ Setup-Passwort falsch. Standard: „frostfutter“ (Plankton-Automat: „plankton“). Wurde in der Weboberfläche unter WLAN ein eigenes „Passwort Setup-WLAN“ gespeichert, gilt dieses."
                sta -> "Im WLAN „${j.optString("ssid")}“, IP ${j.optString("ip")}.\nBluetooth geht in ca. $left s aus, solange die App nicht verbunden ist."
                else -> "Noch nicht im WLAN. Bitte WLAN-Daten eingeben."
            }
            dlg.getButton(AlertDialog.BUTTON_NEUTRAL).visibility = if (sta && j.optString("ip").isNotEmpty()) View.VISIBLE else View.GONE
            if (sent && w == "ok" && sta) dlg.getButton(AlertDialog.BUTTON_POSITIVE).visibility = View.GONE
        }
    }
}
