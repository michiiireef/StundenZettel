package de.frostfutter.app

import android.app.Activity
import android.appwidget.AppWidgetManager
import android.content.Intent
import android.graphics.Color
import android.os.Bundle
import android.view.Gravity
import android.widget.Button
import android.widget.CheckBox
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView

/**
 * Auswahl, was im Widget angezeigt wird. Öffnet sich beim Hinzufügen des Widgets,
 * über "Widget anpassen" in der App und (Android 12+) durch langes Drücken auf das Widget.
 * Die Auswahl gilt für alle Frostfutter-Widgets.
 */
class WidgetConfigActivity : Activity() {
    private var widgetId = AppWidgetManager.INVALID_APPWIDGET_ID

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        widgetId = intent?.extras?.getInt(AppWidgetManager.EXTRA_APPWIDGET_ID, AppWidgetManager.INVALID_APPWIDGET_ID)
            ?: AppWidgetManager.INVALID_APPWIDGET_ID
        // Abbrechen beim Hinzufügen = Widget trotzdem mit bisheriger Auswahl anlegen
        setResult(RESULT_OK, Intent().putExtra(AppWidgetManager.EXTRA_APPWIDGET_ID, widgetId))
        window.statusBarColor = Color.parseColor("#020D16")
        window.navigationBarColor = Color.parseColor("#020D16")

        val prefs = Prefs(this)
        val dp = resources.displayMetrics.density
        val pad = (20 * dp).toInt()
        val box = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(pad, pad, pad, pad)
        }
        box.addView(TextView(this).apply {
            text = "Widget anpassen"
            textSize = 24f
            setTextColor(Color.WHITE)
        })
        box.addView(TextView(this).apply {
            text = "Wähle aus, was auf dem Startbildschirm angezeigt wird. Bei kleinen Widgets lieber wenige Punkte wählen.\n\nZiehst du das Widget groß (ca. 4 Reihen hoch), zeigt es zusätzlich den zweiten Automaten und die Werte der ReefManager-Geräte als Kreise."
            textSize = 14f
            setTextColor(Color.parseColor("#9FC3D9"))
            setPadding(0, (6 * dp).toInt(), 0, (14 * dp).toInt())
        })
        box.addView(TextView(this).apply { text = "Titel"; setTextColor(Color.parseColor("#9FC3D9")); textSize = 13f })
        val title = EditText(this).apply {
            setText(prefs.widgetTitle)
            setTextColor(Color.WHITE)
            isSingleLine = true
            setBackgroundResource(R.drawable.bg_input)
            setPadding(pad / 2, pad / 2, pad / 2, pad / 2)
        }
        box.addView(title)
        // Welcher Automat?
        val devs = prefs.savedDevices.let { a -> (0 until a.length()).map { a.getJSONObject(it) }.filter { it.optString("kind") == "ff" } }
        val group = android.widget.RadioGroup(this)
        if (devs.size > 1) {
            box.addView(TextView(this).apply { text = "Automat"; setTextColor(Color.parseColor("#9FC3D9")); textSize = 13f; setPadding(0, (14 * dp).toInt(), 0, 0) })
            val cur = prefs.widgetDevice
            devs.forEachIndexed { i, d ->
                group.addView(android.widget.RadioButton(this).apply {
                    id = 1000 + i
                    text = d.optString("name") + if (d.optString("type") == "plankton") "  (Plankton)" else ""
                    textSize = 16f
                    setTextColor(Color.WHITE)
                    buttonTintList = android.content.res.ColorStateList.valueOf(Color.parseColor("#35D6FF"))
                    isChecked = d.optString("url") == cur
                    tag = d.optString("url")
                    setPadding((8 * dp).toInt(), (10 * dp).toInt(), 0, (10 * dp).toInt())
                })
            }
            box.addView(group)
            box.addView(TextView(this).apply { text = "Anzeigen"; setTextColor(Color.parseColor("#9FC3D9")); textSize = 13f; setPadding(0, (14 * dp).toInt(), 0, 0) })
        }
        val sel = prefs.widgetItems
        val checks = WidgetItems.ALL.map { (key, label) ->
            CheckBox(this).apply {
                text = label
                textSize = 16f
                setTextColor(Color.WHITE)
                buttonTintList = android.content.res.ColorStateList.valueOf(Color.parseColor("#35D6FF"))
                isChecked = key in sel
                setPadding((8 * dp).toInt(), (10 * dp).toInt(), 0, (10 * dp).toInt())
                tag = key
            }.also { box.addView(it) }
        }
        box.addView(Button(this, null, 0, 0).apply {
            text = "Fertig"
            isAllCaps = false
            textSize = 16f
            setTextColor(Color.parseColor("#03202E"))
            setBackgroundResource(R.drawable.bg_button_primary)
            gravity = Gravity.CENTER
            layoutParams = LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, (54 * dp).toInt())
                .apply { topMargin = pad }
            setOnClickListener {
                group.findViewById<android.widget.RadioButton>(group.checkedRadioButtonId)?.let { rb ->
                    val nu = rb.tag as String
                    if (nu != prefs.widgetDevice) prefs.widgetJson = null  // alte Werte des anderen Automaten nicht zeigen
                    prefs.widgetUrl = nu
                }
                prefs.widgetItems = checks.filter { it.isChecked }.map { it.tag as String }.toSet()
                prefs.widgetTitle = title.text.toString().trim().ifEmpty { "Frostfutter" }
                StatusWidget.renderAll(this@WidgetConfigActivity)
                val ctx = applicationContext
                Thread { runCatching { StatusWidget.refresh(ctx, null) } }.start()
                finish()
            }
        })
        setContentView(ScrollView(this).apply {
            setBackgroundResource(R.drawable.bg_screen)
            fitsSystemWindows = true
            addView(box)
        })
    }
}
