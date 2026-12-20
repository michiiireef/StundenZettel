package de.frostfutter.app

import android.Manifest
import android.annotation.SuppressLint
import android.app.Activity
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Color
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.View
import android.view.inputmethod.EditorInfo
import android.webkit.ValueCallback
import android.webkit.WebChromeClient
import android.webkit.WebResourceError
import android.webkit.WebResourceRequest
import android.webkit.WebView
import android.webkit.WebViewClient
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ProgressBar
import android.widget.Switch
import android.widget.TextView
import java.util.concurrent.Executors

class MainActivity : Activity() {
    private lateinit var prefs: Prefs
    private lateinit var web: WebView
    private lateinit var setup: View
    private lateinit var loading: ProgressBar
    private lateinit var message: TextView
    private lateinit var devices: LinearLayout
    private lateinit var searching: ProgressBar
    private lateinit var searchText: TextView
    private lateinit var address: EditText

    private val ui = Handler(Looper.getMainLooper())
    private val io = Executors.newSingleThreadExecutor()
    private var discovery: Discovery? = null
    private val found = HashSet<String>()
    private var fileCallback: ValueCallback<Array<Uri>>? = null
    private var currentBase: String? = null
    private var currentType: String = "frostfutter"
    private val devStatus = HashMap<String, org.json.JSONObject?>()
    private lateinit var bleSetup: BleSetup

    /** Sprungziel aus dem Widget (z.B. "res" = Futtervorrat-Einstellungen) */
    private var pendingGoto: String? = null

    private fun runGoto() {
        val g = pendingGoto ?: return
        if (!Regex("^[a-z0-9]{1,12}$").matches(g)) { pendingGoto = null; return }
        val u = web.url ?: return
        if (!u.startsWith("http") && !u.startsWith("file")) return
        pendingGoto = null
        web.evaluateJavascript("setTimeout(function(){window.goTo&&goTo('$g')},700)", null)
    }

    override fun onNewIntent(intent: Intent) {
        super.onNewIntent(intent)
        setIntent(intent)
        intent.getStringExtra("goto")?.let { pendingGoto = it; runGoto() }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)
        window.statusBarColor = Color.parseColor("#020D16")
        window.navigationBarColor = Color.parseColor("#020D16")
        prefs = Prefs(this)
        pendingGoto = intent?.getStringExtra("goto")

        web = findViewById(R.id.web)
        setup = findViewById(R.id.setup)
        loading = findViewById(R.id.loading)
        message = findViewById(R.id.message)
        devices = findViewById(R.id.devices)
        searching = findViewById(R.id.searching)
        searchText = findViewById(R.id.searchText)
        address = findViewById(R.id.address)

        initWebView()

        findViewById<Button>(R.id.connect).setOnClickListener { connectManual() }
        address.setOnEditorActionListener { _, id, _ ->
            if (id == EditorInfo.IME_ACTION_GO) { connectManual(); true } else false
        }
        findViewById<TextView>(R.id.rescan).setOnClickListener { restartSearch() }
        findViewById<Button>(R.id.apMode).setOnClickListener {
            Net.bindToWifi(this, true)
            tryConnect("http://192.168.4.1", remember = false, ap = true)
        }
        findViewById<Button>(R.id.demo).setOnClickListener { openDemo() }
        bleSetup = BleSetup(this) { url ->
            prefs.url = url
            Net.bindToWifi(this, false)
            address.setText(url.removePrefix("http://"))
            tryConnect(url, remember = true, ap = false)
        }
        findViewById<Button>(R.id.bleSetup).setOnClickListener { bleSetup.start() }
        findViewById<Button>(R.id.widgetCfg).setOnClickListener { openWidgetSettings() }
        findViewById<TextView>(R.id.addDevice).setOnClickListener { pickDevices() }
        findViewById<TextView>(R.id.aqName).setOnClickListener { aquariumMenu() }
        Aquariums.migrate(prefs)
        loadReefCache(prefs.reefJson)
        renderSaved()

        val notify = findViewById<Switch>(R.id.notify)
        notify.isChecked = prefs.notify
        notify.setOnCheckedChangeListener { _, on ->
            prefs.notify = on
            if (on && Build.VERSION.SDK_INT >= 33 &&
                checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
            ) requestPermissions(arrayOf(Manifest.permission.POST_NOTIFICATIONS), 1)
            AlarmJob.schedule(this, on)
        }
        AlarmJob.reschedule(this)

        if (savedInstanceState != null && web.restoreState(savedInstanceState) != null) {
            currentBase = savedInstanceState.getString("base")
            showWeb()
            return
        }

        val saved = prefs.url
        if (saved != null && pendingGoto != null) {
            address.setText(saved.removePrefix("http://"))
            loading.visibility = View.VISIBLE
            setup.visibility = View.GONE
            io.execute {
                val ok = Net.status(saved, 3000) != null
                ui.post {
                    loading.visibility = View.GONE
                    if (ok) openDevice(saved) else showSetup("$saved ist gerade nicht erreichbar. Gerät suchen oder Adresse prüfen.")
                }
            }
        } else {
            showSetup(null)
            if (Aquariums.current(prefs) == null) ui.postDelayed({ newAquarium(first = true) }, 400)
        }
    }

    @SuppressLint("SetJavaScriptEnabled")
    private fun initWebView() {
        web.setBackgroundColor(Color.parseColor("#020D16"))
        with(web.settings) {
            javaScriptEnabled = true
            domStorageEnabled = true
            allowFileAccess = true
            mediaPlaybackRequiresUserGesture = false
        }
        web.webViewClient = object : WebViewClient() {
            override fun shouldOverrideUrlLoading(view: WebView, req: WebResourceRequest): Boolean {
                val u = req.url
                val base = currentBase ?: return false
                // Links zu anderen Seiten (z.B. Hilfe) im normalen Browser öffnen
                if (u.scheme == "file" || u.toString().startsWith(base)) return false
                runCatching { startActivity(Intent(Intent.ACTION_VIEW, u)) }
                return true
            }

            override fun onPageFinished(view: WebView, url: String) {
                loading.visibility = View.GONE
                runGoto()
                // Einmal pro App-Start nachsehen, ob die App eine neuere Firmware mitbringt
                if (!fwAsked && url.startsWith("http")) {
                    fwAsked = true
                    offerFirmware(force = false)
                }
            }

            override fun onReceivedError(view: WebView, req: WebResourceRequest, err: WebResourceError) {
                if (req.isForMainFrame) {
                    showSetup("Verbindung verloren: ${err.description}")
                }
            }
        }
        web.webChromeClient = object : WebChromeClient() {
            // Dateiauswahl für Firmware-Update und Import der Einstellungen
            override fun onShowFileChooser(
                view: WebView, cb: ValueCallback<Array<Uri>>, params: FileChooserParams
            ): Boolean {
                fileCallback?.onReceiveValue(null)
                fileCallback = cb
                // Bilder: Galerie/Fotos öffnen, sonst beliebige Datei (z.B. Firmware .bin)
                val accept = params.acceptTypes.firstOrNull { it.contains('/') } ?: "*/*"
                val i = if (accept.startsWith("image/"))
                    Intent(Intent.ACTION_PICK).apply { type = "image/*" }
                else Intent(Intent.ACTION_GET_CONTENT).apply {
                    addCategory(Intent.CATEGORY_OPENABLE)
                    type = accept
                }
                return try {
                    startActivityForResult(if (accept.startsWith("image/")) i else Intent.createChooser(i, "Datei wählen"), 2)
                    true
                } catch (e: Exception) {
                    fileCallback = null
                    false
                }
            }
        }
        // Export der Einstellungen (Blob-Download) über Teilen-Dialog anbieten
        web.addJavascriptInterface(object {
            @android.webkit.JavascriptInterface
            fun fwVersion(): String = Firmware.bundledVersion(this@MainActivity, currentType)

            @android.webkit.JavascriptInterface
            fun fwInstall() {
                ui.post { offerFirmware(force = true) }
            }

            @android.webkit.JavascriptInterface
            fun reef(): String = prefs.reefJson ?: "{}"

            @android.webkit.JavascriptInterface
            fun devices(): String {
                val a = org.json.JSONArray()
                val d = prefs.savedDevices
                for (i in 0 until d.length()) d.getJSONObject(i).takeIf { it.optString("kind") != "ff" }?.let {
                    a.put(org.json.JSONObject().put("name", it.optString("name")).put("url", it.optString("url"))
                        .put("kind", reefCache[it.optString("url")]?.optString("kind") ?: "web"))
                }
                return a.toString()
            }

            @android.webkit.JavascriptInterface
            fun reefRefresh() {
                io.execute {
                    val j = runCatching { Reef.readAll(this@MainActivity) }.getOrNull() ?: return@execute
                    ui.post { web.evaluateJavascript("window.reefUpdate&&reefUpdate($j)", null) }
                }
            }

            @android.webkit.JavascriptInterface
            fun openUrl(url: String) {
                if (url.startsWith("http://") || url.startsWith("https://")) ui.post { web.loadUrl(url) }
            }

            /** Hintergrundbild der App auch fürs Widget übernehmen. data = null: nur Abdunkeln/Weichzeichnen geändert. */
            @android.webkit.JavascriptInterface
            fun widgetBg(data: String?, dim: Int, blur: Int) {
                io.execute {
                    runCatching { WidgetBg.save(this@MainActivity, data, dim, blur) }
                    StatusWidget.renderAll(this@MainActivity)
                }
            }

            @android.webkit.JavascriptInterface
            fun widgetSettings() {
                ui.post { openWidgetSettings() }
            }

            @android.webkit.JavascriptInterface
            fun share(name: String, text: String) {
                ui.post {
                    val i = Intent(Intent.ACTION_SEND).apply {
                        type = "application/json"
                        putExtra(Intent.EXTRA_SUBJECT, name)
                        putExtra(Intent.EXTRA_TEXT, text)
                    }
                    runCatching { startActivity(Intent.createChooser(i, name)) }
                }
            }
        }, "FrostfutterApp")
    }

    @Deprecated("Activity-API")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        if (requestCode == BleSetup.REQ_PERM) {
            bleSetup.resume()
            return
        }
        if (requestCode == 2) {
            val r = if (resultCode == RESULT_OK && data?.data != null) arrayOf(data.data!!) else null
            fileCallback?.onReceiveValue(r)
            fileCallback = null
            return
        }
        @Suppress("DEPRECATION")
        super.onActivityResult(requestCode, resultCode, data)
    }

    override fun onRequestPermissionsResult(requestCode: Int, permissions: Array<out String>, grantResults: IntArray) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == BleSetup.REQ_PERM) bleSetup.resume()
    }

    private var fwAsked = false

    /** Prüft die Firmware des Automaten und bietet die in der App enthaltene neuere Version an. */
    private fun offerFirmware(force: Boolean) {
        val base = currentBase ?: return
        if (!base.startsWith("http")) {
            android.widget.Toast.makeText(this, "In der Demo nicht möglich", android.widget.Toast.LENGTH_SHORT).show()
            return
        }
        io.execute {
            val s = Net.status(base, 4000)
            val fw = s?.optString("fw") ?: ""
            val busy = s != null && s.optString("phase", "idle") != "idle"
            val type = s?.optString("type")?.ifEmpty { null } ?: "frostfutter"
            val bundled = Firmware.bundledVersion(this, type)
            ui.post {
                if (s == null || currentBase != base) return@post
                currentType = type
                if (bundled.isEmpty()) {
                    if (force) android.widget.Toast.makeText(this, "Für dieses Gerät ist keine Firmware in der App enthalten", android.widget.Toast.LENGTH_LONG).show()
                    return@post
                }
                if (force || Firmware.newer(bundled, fw)) {
                    Firmware.install(this, base, fw, busy, type) {
                        ui.postDelayed({ if (currentBase == base) web.reload() }, 15000)
                    }
                }
            }
        }
    }

    private fun openWidgetSettings() {
        startActivity(Intent(this, WidgetConfigActivity::class.java))
    }

    private fun connectManual() {
        val t = address.text.toString().trim()
        if (t.isEmpty()) {
            message.text = "Bitte IP-Adresse oder Namen eingeben, z.B. 192.168.178.50"
            message.visibility = View.VISIBLE
            return
        }
        Net.bindToWifi(this, false)
        tryConnect(Net.normalize(t), remember = true, ap = false)
    }

    private fun tryConnect(url: String, remember: Boolean, ap: Boolean) {
        loading.visibility = View.VISIBLE
        message.visibility = View.GONE
        io.execute {
            val net = if (ap) Net.wifiNetwork(this) else null
            val st = Net.status(url, 4000, net)
            val ok = st != null
            val type = st?.optString("type")?.ifEmpty { null } ?: "frostfutter"
            ui.post {
                loading.visibility = View.GONE
                if (ok) {
                    currentType = type
                    if (remember) {
                        prefs.url = url
                        rememberDevice(if (type == "plankton") "Plankton" else "Frostfutter", url, "ff", type)
                    }
                    openDevice(url)
                } else {
                    if (ap) Net.bindToWifi(this, false)
                    showSetup(
                        if (ap) "Setup-WLAN nicht erreichbar. Verbinde das Handy zuerst in den WLAN-Einstellungen mit „Frostfutter-XXXX“ (Passwort frostfutter). Android fragt evtl., ob du ohne Internet verbunden bleiben willst – „Ja“ wählen."
                        else "Unter $url antwortet kein Frostfutter- oder Plankton-Automat."
                    )
                }
            }
        }
    }

    private fun openDevice(url: String) {
        stopSearch()
        currentBase = url
        savedType(url)?.let { currentType = it }
        loading.visibility = View.VISIBLE
        web.clearHistory()
        web.loadUrl("$url/")
        showWeb()
    }

    private fun openDemo() {
        stopSearch()
        currentBase = "file:///android_asset/"
        web.loadUrl("file:///android_asset/demo.html")
        showWeb()
    }

    private fun showWeb() {
        setup.visibility = View.GONE
        web.visibility = View.VISIBLE
    }

    private fun showSetup(msg: String?) {
        web.visibility = View.GONE
        web.loadUrl("about:blank")
        currentBase = null
        setup.visibility = View.VISIBLE
        loading.visibility = View.GONE
        if (msg != null) {
            message.text = msg
            message.visibility = View.VISIBLE
        } else message.visibility = View.GONE
        restartSearch()
        renderSaved()
        refreshReefList()
        refreshDeviceStatus()
    }

    private fun restartSearch() {
        stopSearch()
        found.clear()
        newFound = 0
        devices.removeAllViews()
        searching.visibility = View.VISIBLE
        searchText.text = "Suche Geräte im WLAN …"
        val d = Discovery(this) { name, url, ff ->
            ui.post { addDevice(name, url, ff) }
        }
        discovery = d
        d.start()
        ui.postDelayed({
            if (discovery === d) {
                searching.visibility = View.GONE
                searchText.text = when {
                    newFound > 0 -> "$newFound neue gefunden"
                    found.isNotEmpty() -> "Keine neuen Geräte – alle gefundenen sind schon gespeichert."
                    else -> "Nichts gefunden. Gleiches WLAN? Sonst Adresse unten eingeben oder „+ Hinzufügen“."
                }
            }
        }, 12000)
    }

    private fun stopSearch() {
        discovery?.stop()
        discovery = null
    }

    private fun dp(v: Int) = (v * resources.displayMetrics.density).toInt()

    private fun deviceButton(text: String, primary: Boolean) = Button(this, null, 0, 0).apply {
        this.text = text
        isAllCaps = false
        setTextColor(if (primary) Color.parseColor("#03202E") else Color.WHITE)
        textSize = 15f
        gravity = android.view.Gravity.START or android.view.Gravity.CENTER_VERTICAL
        setBackgroundResource(if (primary) R.drawable.bg_button_primary else R.drawable.bg_button)
        setPadding(dp(14), dp(12), dp(14), dp(12))
        layoutParams = LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
        ).apply { bottomMargin = dp(7) }
    }

    private var newFound = 0

    private fun addDevice(name: String, url: String, ff: Boolean) {
        if (discovery == null || !found.add(url)) return
        val saved = url in Aquariums.urls(Aquariums.current(prefs))
        if (saved) return  // steht schon in diesem Aquarium
        newFound++
        val b = if (ff) deviceButton("🐟  $name\n$url  ·  Automat", true).apply {
            setOnClickListener {
                prefs.url = url
                Net.bindToWifi(this@MainActivity, false)
                tryConnect(url, remember = true, ap = false)
            }
        } else deviceButton("＋  $name\n$url  ·  Weboberfläche" + if (saved) " (gespeichert)" else "", false).apply {
            setOnClickListener { editDevice(-1, name, url) }
        }
        devices.addView(b)
        searchText.text = "$newFound neue im WLAN gefunden"
    }

    /** Gerät in "Meine Geräte" aufnehmen bzw. aktualisieren (gleiche Adresse = gleiches Gerät). */
    private fun rememberDevice(name: String, url: String, kind: String, type: String? = null) {
        Aquariums.addDevice(prefs, url)
        val a = prefs.savedDevices
        for (i in 0 until a.length()) if (a.getJSONObject(i).optString("url") == url) {
            a.getJSONObject(i).put("kind", kind)
            if (type != null) a.getJSONObject(i).put("type", type)
            prefs.savedDevices = a
            renderSaved()
            return
        }
        a.put(org.json.JSONObject().put("name", name).put("url", url).put("kind", kind).apply { if (type != null) put("type", type) })
        prefs.savedDevices = a
        renderSaved()
    }

    private fun savedType(url: String): String? {
        val a = prefs.savedDevices
        for (i in 0 until a.length()) if (a.getJSONObject(i).optString("url") == url)
            return a.getJSONObject(i).optString("type").ifEmpty { if (a.getJSONObject(i).optString("kind") == "ff") "frostfutter" else null }
        return null
    }

    // ------------------------------------------------------------------ Aquarien
    private fun dialog() = android.app.AlertDialog.Builder(this, android.R.style.Theme_Material_Dialog_Alert)

    /** Neues Aquarium anlegen; danach gleich die Geräte auswählen. */
    private fun newAquarium(first: Boolean = false) {
        val e = EditText(this).apply { hint = "z.B. Wohnzimmer 400 l"; isSingleLine = true }
        val box = LinearLayout(this).apply { setPadding(dp(22), dp(8), dp(22), 0); addView(e, LinearLayout.LayoutParams(-1, -2)) }
        dialog().setTitle(if (first) "Aquarium anlegen" else "Neues Aquarium")
            .setMessage(if (first) "Lege dein erstes Aquarium an. Danach wählst du die Geräte aus, die dazugehören." else null)
            .setView(box)
            .setPositiveButton("Anlegen") { _, _ ->
                Aquariums.create(prefs, e.text.toString().trim().ifEmpty { "Mein Aquarium" })
                renderSaved()
                ui.postDelayed({ pickDevices() }, 250)
            }
            .setNegativeButton("Abbrechen", null).show()
    }

    /** Aquarium wechseln, anlegen, umbenennen oder löschen. */
    private fun aquariumMenu() {
        val a = prefs.aquariums
        val cur = Aquariums.current(prefs)
        val names = (0 until a.length()).map { i ->
            val o = a.getJSONObject(i)
            (if (o.optString("id") == cur?.optString("id")) "✓  " else "     ") + o.optString("name") + "  (" + Aquariums.urls(o).size + " Geräte)"
        }
        val items = names + listOf("＋  Neues Aquarium") + (if (cur != null) listOf("✎  „${cur.optString("name")}“ umbenennen", "🗑  „${cur.optString("name")}“ löschen") else emptyList())
        dialog().setTitle("Aquarien").setItems(items.toTypedArray()) { _, w ->
            when {
                w < a.length() -> { prefs.curAq = a.getJSONObject(w).optString("id"); renderSaved(); refreshDeviceStatus() }
                w == a.length() -> newAquarium()
                w == a.length() + 1 && cur != null -> {
                    val e = EditText(this).apply { setText(cur.optString("name")); isSingleLine = true }
                    val box = LinearLayout(this).apply { setPadding(dp(22), dp(8), dp(22), 0); addView(e, LinearLayout.LayoutParams(-1, -2)) }
                    dialog().setTitle("Umbenennen").setView(box)
                        .setPositiveButton("Speichern") { _, _ -> Aquariums.rename(prefs, cur.optString("id"), e.text.toString().trim().ifEmpty { cur.optString("name") }); renderSaved() }
                        .setNegativeButton("Abbrechen", null).show()
                }
                cur != null -> dialog().setTitle("Aquarium löschen?")
                    .setMessage("„${cur.optString("name")}“ wird gelöscht. Die Geräte selbst bleiben unverändert und können einem anderen Aquarium zugeordnet werden.")
                    .setPositiveButton("Löschen") { _, _ -> Aquariums.delete(prefs, cur.optString("id")); renderSaved() }
                    .setNegativeButton("Abbrechen", null).show()
            }
        }.show()
    }

    /** Geräte für das aktuelle Aquarium auswählen: gespeicherte Geräte ankreuzen oder ein neues per Adresse anlegen. */
    private fun pickDevices() {
        val aq = Aquariums.current(prefs) ?: run { newAquarium(first = true); return }
        val inAq = Aquariums.urls(aq)
        val all = prefs.savedDevices
        val cand = (0 until all.length()).map { all.getJSONObject(it) }.filter { it.optString("url") !in inAq }
        val b = dialog().setTitle("Geräte für „${aq.optString("name")}“")
        if (cand.isEmpty()) {
            b.setMessage("Alle gespeicherten Geräte sind schon in diesem Aquarium.\n\nNeue Automaten und ReefManager-Geräte erscheinen unten unter der WLAN-Suche – antippen zum Hinzufügen. Oder die Adresse von Hand eingeben.")
        } else {
            val chk = BooleanArray(cand.size)
            b.setMultiChoiceItems(cand.map { icon(it) + "  " + it.optString("name") + "  ·  " + it.optString("url").removePrefix("http://") }.toTypedArray(), chk) { _, i, on -> chk[i] = on }
            b.setPositiveButton("Übernehmen") { _, _ ->
                cand.forEachIndexed { i, o -> if (chk[i]) Aquariums.addDevice(prefs, o.optString("url")) }
                renderSaved(); refreshDeviceStatus(); refreshReefList()
            }
        }
        b.setNeutralButton("Adresse eingeben") { _, _ -> editDevice(-1, "", "") }
        b.setNegativeButton("Schließen", null).show()
    }

    private fun icon(d: org.json.JSONObject) = when {
        d.optString("kind") != "ff" -> "🪸"
        d.optString("type") == "plankton" -> "🦐"
        else -> "🐟"
    }

    /** Kurzstatus der eigenen Automaten im aktuellen Aquarium holen (Vorrat, Phase, Firmware). */
    private var statusLoading = false
    private fun refreshDeviceStatus() {
        if (statusLoading) return
        val all = prefs.savedDevices
        val urls = Aquariums.urls(Aquariums.current(prefs)).filter { u ->
            (0 until all.length()).any { all.getJSONObject(it).optString("url") == u && all.getJSONObject(it).optString("kind") == "ff" }
        }
        if (urls.isEmpty()) return
        statusLoading = true
        io.execute {
            val res = urls.associateWith { Net.status(it, 2500) }
            ui.post {
                statusLoading = false
                devStatus.putAll(res)
                // Gerätetyp nachtragen (ältere Einträge haben noch keinen)
                val a = prefs.savedDevices
                var ch = false
                for (i in 0 until a.length()) {
                    val o = a.getJSONObject(i)
                    val t = res[o.optString("url")]?.optString("type")?.ifEmpty { "frostfutter" } ?: continue
                    if (o.optString("type") != t) { o.put("type", t); ch = true }
                }
                if (ch) prefs.savedDevices = a
                renderSaved()
            }
        }
    }

    private fun statusLine(s: org.json.JSONObject?): String {
        if (s == null) return "offline"
        val parts = ArrayList<String>()
        s.optJSONObject("res")?.let { r ->
            val cap = r.optDouble("capacity", 0.0)
            val rem = r.optDouble("remaining", -1.0)
            if (cap > 0 && rem >= 0) parts.add("Vorrat ${(rem / cap * 100).toInt().coerceIn(0, 100)} %" + if (r.optBoolean("low")) " ⚠" else "")
        }
        parts.add(if (s.optString("phase", "idle") == "idle") "Bereit" else (s.optString("phaseText").ifEmpty { "arbeitet" }))
        s.optString("fw").takeIf { it.isNotEmpty() }?.let { fw ->
            val t = s.optString("type").ifEmpty { "frostfutter" }
            val b = Firmware.bundledVersion(this, t)
            parts.add("FW $fw" + if (b.isNotEmpty() && Firmware.newer(b, fw)) " → $b verfügbar" else "")
        }
        return parts.joinToString(" · ")
    }

    private val reefCache = HashMap<String, org.json.JSONObject>()
    private var reefLoading = false

    private fun loadReefCache(j: String?) {
        val a = j?.let { runCatching { org.json.JSONObject(it).optJSONArray("devices") }.getOrNull() } ?: return
        for (i in 0 until a.length()) a.optJSONObject(i)?.let { reefCache[it.optString("url")] = it }
    }

    /** Messwerte der ReefManager-Geräte im Hintergrund holen und die Liste neu zeichnen. */
    private fun refreshReefList() {
        if (reefLoading || (0 until prefs.savedDevices.length()).none { prefs.savedDevices.getJSONObject(it).optString("kind") != "ff" }) return
        reefLoading = true
        io.execute {
            val j = runCatching { Reef.readAll(this) }.getOrNull()
            ui.post {
                reefLoading = false
                loadReefCache(j)
                renderSaved()
            }
        }
    }

    private fun renderSaved() {
        val box = findViewById<LinearLayout>(R.id.saved)
        box.removeAllViews()
        val aq = Aquariums.current(prefs)
        findViewById<TextView>(R.id.aqName).text = "🐠  " + (aq?.optString("name") ?: "Aquarium anlegen") + "  ▾"
        val inAq = Aquariums.urls(aq)
        val a = prefs.savedDevices
        val shown = (0 until a.length()).filter { a.getJSONObject(it).optString("url") in inAq }
        findViewById<View>(R.id.savedEmpty).visibility = if (shown.isEmpty()) View.VISIBLE else View.GONE
        for (i in shown) {
            val d = a.getJSONObject(i)
            val name = d.optString("name")
            val url = d.optString("url")
            val ff = d.optString("kind") == "ff"
            val active = ff && url == prefs.url
            val vals = if (ff) null else reefCache[url]
            val sub = when {
                ff -> if (devStatus.containsKey(url)) "\n" + statusLine(devStatus[url]) else ""
                vals == null -> ""
                !vals.optBoolean("ok") -> "\noffline"
                else -> Reef.summary(vals, 4).let { if (it.isEmpty()) "" else "\n$it" }
            }
            val kindTxt = if (!ff) "Weboberfläche" else if (d.optString("type") == "plankton") "Plankton-Automat" else "Frostfutter-Automat"
            box.addView(deviceButton(icon(d) + "  " + name + (if (active) "  ✓" else "") + sub + "\n" +
                url.removePrefix("http://") + "  ·  " + kindTxt, ff).apply {
                setOnClickListener {
                    Net.bindToWifi(this@MainActivity, false)
                    if (ff) {
                        prefs.url = url
                        tryConnect(url, remember = true, ap = false)
                    } else openWeb(url)
                }
                setOnLongClickListener { editDevice(i, name, url); true }
            })
        }
    }

    /** Hinzufügen (index = -1) oder Bearbeiten/Entfernen eines gespeicherten Geräts. */
    private fun editDevice(index: Int, name0: String, url0: String) {
        val nameE = EditText(this).apply { hint = "Name, z.B. ReefManager Technik"; setText(name0); isSingleLine = true }
        val urlE = EditText(this).apply {
            hint = "IP-Adresse, z.B. 192.168.178.60"
            setText(url0.removePrefix("http://"))
            isSingleLine = true
            inputType = android.text.InputType.TYPE_CLASS_TEXT or android.text.InputType.TYPE_TEXT_VARIATION_URI
        }
        val box = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(22), dp(8), dp(22), 0)
            addView(nameE); addView(urlE)
        }
        val b = android.app.AlertDialog.Builder(this, android.R.style.Theme_Material_Dialog_Alert)
            .setTitle(if (index < 0) "Gerät hinzufügen" else "Gerät bearbeiten")
            .setMessage(if (index < 0) "Frostfutter- oder Plankton-Automat, ReefManager (ReefManager, MultiMate, FlowManager, LED) oder ein anderes Gerät mit Weboberfläche im WLAN. Es wird dem aktuellen Aquarium zugeordnet." else null)
            .setView(box)
            .setNegativeButton("Abbrechen", null)
            .setPositiveButton(if (index < 0) "Hinzufügen" else "Speichern") { _, _ ->
                val url = Net.normalize(urlE.text.toString())
                val name = nameE.text.toString().trim().ifEmpty { url.removePrefix("http://") }
                if (urlE.text.isBlank()) return@setPositiveButton
                loading.visibility = View.VISIBLE
                io.execute {
                    val st = Net.status(url, 3000)
                    val kind = when {
                        st != null -> "ff"
                        Net.probe(url, 3000) -> "web"
                        else -> null
                    }
                    val type = st?.optString("type")?.ifEmpty { "frostfutter" }
                    ui.post {
                        loading.visibility = View.GONE
                        val save = { k: String ->
                            val a = prefs.savedDevices
                            val o = org.json.JSONObject().put("name", name).put("url", url).put("kind", k)
                            if (type != null) o.put("type", type)
                            val old = if (index in 0 until a.length()) a.getJSONObject(index).optString("url") else null
                            if (index in 0 until a.length()) a.put(index, o) else a.put(o)
                            prefs.savedDevices = a
                            if (old != null && old != url) Aquariums.removeDevice(prefs, old)
                            Aquariums.addDevice(prefs, url)
                            refreshDeviceStatus()
                            renderSaved()
                            refreshReefList()
                        }
                        if (kind != null) {
                            save(kind)
                            android.widget.Toast.makeText(this, if (kind == "ff") Firmware.label(type ?: "frostfutter") + " gespeichert" else "Gerät gespeichert", android.widget.Toast.LENGTH_SHORT).show()
                        } else android.app.AlertDialog.Builder(this, android.R.style.Theme_Material_Dialog_Alert)
                            .setTitle("Nicht erreichbar")
                            .setMessage("Unter $url antwortet gerade nichts. Trotzdem speichern?")
                            .setPositiveButton("Speichern") { _, _ -> save("web") }
                            .setNegativeButton("Abbrechen", null).show()
                    }
                }
            }
        if (index >= 0) b.setNeutralButton("Aus Aquarium entfernen") { _, _ ->
            Aquariums.removeDevice(prefs, url0)
            if (!Aquariums.inAny(prefs, url0)) {
                val a = prefs.savedDevices
                a.remove(index)
                prefs.savedDevices = a
            }
            renderSaved()
        }
        b.show()
    }

    /** Weboberfläche eines anderen Geräts (z.B. ReefManager) in der App öffnen. */
    private fun openWeb(url: String) {
        loading.visibility = View.VISIBLE
        io.execute {
            val ok = Net.probe(url, 4000)
            ui.post {
                loading.visibility = View.GONE
                if (ok) openDevice(url) else showSetup("$url ist gerade nicht erreichbar.")
            }
        }
    }

    @Deprecated("Activity-API")
    override fun onBackPressed() {
        if (web.visibility == View.VISIBLE) {
            if (web.canGoBack()) web.goBack()
            else {
                web.evaluateJavascript(
                    "(function(){var m=document.getElementById('more');if(m&&m.classList.contains('open')){m.classList.remove('open');return 1}" +
                        "var t=(location.hash||'#home').slice(1);if(t!=='home'&&typeof show==='function'){show('home');return 1}return 0})()"
                ) { r ->
                    if (r != "1") showSetup(null)
                }
            }
            return
        }
        @Suppress("DEPRECATION")
        super.onBackPressed()
    }

    override fun onSaveInstanceState(outState: Bundle) {
        super.onSaveInstanceState(outState)
        if (web.visibility == View.VISIBLE) {
            web.saveState(outState)
            outState.putString("base", currentBase)
        }
    }

    override fun onPause() {
        super.onPause()
        // Widget mit dem aktuellen Stand füttern, wenn die App verlassen wird
        if (StatusWidget.hasWidgets(this)) {
            val ctx = applicationContext
            Thread { runCatching { StatusWidget.refresh(ctx, null) } }.start()
        }
    }

    override fun onDestroy() {
        stopSearch()
        super.onDestroy()
    }
}
