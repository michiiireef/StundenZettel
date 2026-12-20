package de.frostfutter.app

import android.app.Activity
import android.app.AlertDialog
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.text.InputType
import android.widget.EditText
import android.widget.Toast
import java.util.Locale

/** "Jetzt füttern" vom Widget: fragt die Menge nach und schickt den Befehl an den Automaten. */
class FeedActivity : Activity() {
    private val ui = Handler(Looper.getMainLooper())

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val url = Prefs(this).widgetDevice
        if (url == null) {
            Toast.makeText(this, "Kein Automat verbunden – bitte die App öffnen", Toast.LENGTH_LONG).show()
            finish()
            return
        }
        val input = EditText(this).apply {
            inputType = InputType.TYPE_CLASS_NUMBER or InputType.TYPE_NUMBER_FLAG_DECIMAL
            hint = "Menge in ml"
        }
        val dlg = AlertDialog.Builder(this, android.R.style.Theme_Material_Dialog_Alert)
            .setTitle("Jetzt füttern?")
            .setMessage("Menge in ml (vorher wird wie eingestellt gerührt):")
            .setView(input)
            .setPositiveButton("Füttern") { _, _ -> send(url, input.text.toString()) }
            .setNegativeButton("Abbrechen") { _, _ -> finish() }
            .setOnCancelListener { finish() }
            .create()
        dlg.show()
        val pad = (20 * resources.displayMetrics.density).toInt()
        (input.parent as? android.view.ViewGroup)?.setPadding(pad, 0, pad, 0)
        // Standardmenge vom Gerät holen
        Thread {
            val ml = Net.getJson(url, "/api/config")?.optJSONObject("dose")?.optDouble("defaultMl", Double.NaN) ?: Double.NaN
            ui.post {
                if (input.text.isEmpty()) input.setText(if (ml.isNaN()) "" else String.format(Locale.US, "%.1f", ml))
                input.setSelection(input.text.length)
            }
        }.start()
    }

    private fun send(url: String, mlText: String) {
        val ml = mlText.replace(',', '.').toDoubleOrNull()
        if (ml == null || ml <= 0) {
            Toast.makeText(this, "Ungültige Menge", Toast.LENGTH_SHORT).show()
            finish()
            return
        }
        val ctx = applicationContext
        Thread {
            val ok = Net.post(url, "/api/cmd", """{"cmd":"dose","ml":$ml}""")
            ui.post {
                Toast.makeText(ctx, if (ok) "Fütterung gestartet (${String.format(Locale.GERMANY, "%.1f", ml)} ml)" else "Automat nicht erreichbar", Toast.LENGTH_LONG).show()
            }
            if (ok) runCatching { StatusWidget.refresh(ctx, null) }
        }.start()
        finish()
    }
}
