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
    /** Eigene Threads fürs Messgerät: nicht hinter Bluetooth-Suche oder anderen Geräten warten */
    private val meterIo = Executors.newFixedThreadPool(3)
    private val meterBusy = java.util.concurrent.ConcurrentHashMap.newKeySet<String>()
    private var discovery: Discovery? = null
    private val found = HashSet<String>()
    private var fileCallback: ValueCallback<Array<Uri>>? = null
    private var currentBase: String? = null
    /** Gerät wird gerade über die Cloud bedient (Seite aus dem Speicher, Daten über MQTT) */
    @Volatile private var remoteBase: String? = null
    // Tatsächlich geladene Adresse (z.B. IP statt name.local, das bei jeder Anfrage langsam aufgelöst wird)
    private var loadBase: String? = null
    private var loadFor: String? = null
    private val netBase: String? get() = if (loadFor != null && loadFor == currentBase) loadBase else currentBase
    private var openT0 = 0L
    private var currentType: String = "frostfutter"
    /** Geöffnetes Aquarium (id) oder null = Übersicht aller Aquarien */
    private var aqView: String? = null
    private val devStatus = HashMap<String, org.json.JSONObject?>()
    private val devStatusAt = HashMap<String, Long>()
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
        val dev = intent.getStringExtra("dev")?.takeIf { savedKind(it) != null }
        val g = intent.getStringExtra("goto")
        if (dev != null && (savedKind(dev) != "ff" || dev != prefs.url || web.visibility != View.VISIBLE)) {
            // Kreis eines anderen Geräts im Widget angetippt: dieses Gerät öffnen
            pendingGoto = g
            openFromWidget(dev)
            return
        }
        g?.let { pendingGoto = it; runGoto() }
    }

    /** Aus dem Widget: Futterautomat (mit Sprung zur Einstellung) bzw. ReefManager-Gerät öffnen. */
    private fun openFromWidget(dev: String) {
        Net.bindToWifi(this, false)
        if (savedKind(dev) == "ff") { prefs.url = dev; tryConnect(dev, remember = true, ap = false) }
        else openWeb(dev)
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
            Net.bindToWifi(this, false)
            address.setText(url.removePrefix("http://"))
            tryConnect(url, remember = true, ap = false)
        }
        findViewById<Button>(R.id.bleSetup).setOnClickListener { bleSetup.start() }
        findViewById<Button>(R.id.widgetCfg).setOnClickListener { openWidgetSettings() }
        findViewById<TextView>(R.id.addDevice).setOnClickListener { pickDevices() }
        findViewById<TextView>(R.id.aqName).setOnClickListener { Aquariums.current(prefs)?.let { aqOptions(it) } }
        findViewById<TextView>(R.id.aqBack).setOnClickListener { showHub(null) }
        findViewById<TextView>(R.id.addAq).setOnClickListener { newAquarium() }
        Aquariums.migrate(prefs)
        loadReefCache(prefs.reefJson)
        renderSaved()

        val notify = findViewById<Switch>(R.id.notify)
        notify.isChecked = prefs.notify
        notify.setOnCheckedChangeListener { _, on -> setNotify(on) }
        AlarmJob.reschedule(this)

        if (savedInstanceState != null && web.restoreState(savedInstanceState) != null) {
            currentBase = savedInstanceState.getString("base")
            showWeb()
            return
        }

        intent?.getStringExtra("dev")?.takeIf { savedKind(it) != null }?.let { dev ->
            if (savedKind(dev) == "ff") prefs.url = dev
            else { showHub(null); openFromWidget(dev); return }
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
            showHub(null)
        }
    }

    private fun setNotify(on: Boolean) {
        prefs.notify = on
        findViewById<Switch>(R.id.notify).isChecked = on
        if (on && Build.VERSION.SDK_INT >= 33 &&
            checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
        ) requestPermissions(arrayOf(Manifest.permission.POST_NOTIFICATIONS), 1)
        AlarmJob.schedule(this, on)
    }

    private fun savedKind(url: String): String? {
        val a = prefs.savedDevices
        for (i in 0 until a.length()) if (a.getJSONObject(i).optString("url") == url) return a.getJSONObject(i).optString("kind")
        return null
    }

    /** Startseite: Aquarien als Karten (assets/hub.html). */
    private fun showHub(msg: String?) {
        stopSearch()
        pendingToast = msg
        currentBase = "file:///android_asset/"
        loading.visibility = View.GONE
        web.clearHistory()
        web.loadUrl("file:///android_asset/hub.html")
        showWeb()
    }

    /** Automaten suchen und einrichten (WLAN-Suche, Bluetooth, Setup-WLAN, Adresse) für das gewählte Aquarium. */
    private fun showDeviceSetup() {
        val id = Aquariums.current(prefs)?.optString("id") ?: return
        web.visibility = View.GONE
        setup.visibility = View.VISIBLE
        message.visibility = View.GONE
        currentBase = null
        openAquarium(id)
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
            override fun shouldInterceptRequest(view: WebView, req: WebResourceRequest): android.webkit.WebResourceResponse? {
                Recorder.note(req.method ?: "GET", req.url.toString())
                val rb = remoteBase
                if (rb != null && req.url.toString().startsWith("$rb/")) return remoteResponse(rb, req)
                return null
            }

            override fun shouldOverrideUrlLoading(view: WebView, req: WebResourceRequest): Boolean {
                val u = req.url
                val base = currentBase ?: return false
                // Links zu anderen Seiten (z.B. Hilfe) im normalen Browser öffnen
                if (u.scheme == "file" || u.toString().startsWith(base) || netBase?.let { u.toString().startsWith(it) } == true) return false
                runCatching { startActivity(Intent(Intent.ACTION_VIEW, u)) }
                return true
            }

            override fun onPageCommitVisible(view: WebView, url: String) {
                applyTheme(url)
                loading.visibility = View.GONE  // sobald etwas zu sehen ist, nicht erst wenn alles geladen ist
            }

            override fun onPageFinished(view: WebView, url: String) {
                applyTheme(url)
                loading.visibility = View.GONE
                if (openT0 > 0 && url.startsWith("http")) {
                    val dt = android.os.SystemClock.elapsedRealtime() - openT0
                    openT0 = 0
                    if (dt > 2500) android.widget.Toast.makeText(this@MainActivity,
                        "Laden dauerte " + String.format(java.util.Locale.GERMANY, "%.1f", dt / 1000.0) + " s (" + url.removePrefix("http://").trimEnd('/') + ")",
                        android.widget.Toast.LENGTH_LONG).show()
                }
                runGoto()
                // Einmal pro App-Start nachsehen, ob die App eine neuere Firmware mitbringt
                if (url.startsWith("http") && currentBase != null && fwAsked.add(currentBase!!)) offerFirmware(force = false)
                if (url.startsWith("file:///android_asset/hub.html")) pendingToast?.let { t ->
                    pendingToast = null
                    web.evaluateJavascript("window.hubToast&&hubToast(" + org.json.JSONObject.quote(t) + ")", null)
                }
            }

            override fun onReceivedError(view: WebView, req: WebResourceRequest, err: WebResourceError) {
                if (req.isForMainFrame && !req.url.toString().startsWith("file:")) {
                    if (android.os.SystemClock.elapsedRealtime() < otaUntil) {  // Automat startet nach dem Update neu
                        ui.postDelayed({ if (currentBase != null) view.reload() }, 3000)
                        return
                    }
                    showHub("Verbindung verloren: ${err.description}")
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

            // ---------------- Aquarien-Seite (assets/hub.html)
            @android.webkit.JavascriptInterface
            fun hubGet(): String {
                val st = org.json.JSONObject()
                synchronized(devStatus) { for ((u, j) in devStatus) st.put(u, j ?: org.json.JSONObject.NULL) }
                return org.json.JSONObject()
                    .put("aqs", prefs.aquariums)
                    .put("devices", prefs.savedDevices)
                    .put("status", st)
                    .put("reef", prefs.reefJson?.let { runCatching { org.json.JSONObject(it) }.getOrNull() } ?: org.json.JSONObject.NULL)
                    .put("range", prefs.rangeJson?.let { runCatching { org.json.JSONObject(it) }.getOrNull() } ?: org.json.JSONObject.NULL)
                    .put("notify", prefs.notify)
                    .put("maint", Maint.state(this@MainActivity))
                    .toString()
            }

            // ---------------------------------------------------------------- WLAN-Steckdosen
            private fun plugDev(url: String) = Plug.all(prefs).firstOrNull { it.optString("url") == url }
            private var plugImported = false

            /** Steckdosen-Seite geöffnet: alte Einträge aus den Automaten übernehmen (einmal), dann Zustand lesen. */
            @android.webkit.JavascriptInterface
            fun plugInit() {
                io.execute {
                    if (!plugImported) {
                        val n = runCatching { Plug.importFromFeeders(this@MainActivity) }.getOrDefault(0)
                        plugImported = true
                        if (n > 0) ui.post { web.evaluateJavascript("window.hubReload&&hubReload()", null) }
                    }
                    plugReadAllNow()
                }
            }

            private fun plugReadAllNow() {
                val list = Plug.all(prefs)
                val pool = java.util.concurrent.Executors.newFixedThreadPool(6)
                val res = org.json.JSONObject()
                list.map { d -> pool.submit { val r = Plug.status(d); synchronized(res) { res.put(d.optString("url"), r) } } }.forEach { runCatching { it.get() } }
                pool.shutdown()
                jsCall("plugUpdate", res.toString())
            }

            @android.webkit.JavascriptInterface
            fun plugReadAll() { io.execute { plugReadAllNow() } }

            @android.webkit.JavascriptInterface
            fun plugScan() { io.execute { jsCall("plugFound", Plug.scan(this@MainActivity).toString()) } }

            @android.webkit.JavascriptInterface
            fun plugProbe(ip: String) {
                if (!ip.matches(Regex("\\d{1,3}(\\.\\d{1,3}){3}(:\\d+)?"))) return
                io.execute { jsCall("plugFound", org.json.JSONArray().apply { Plug.identify(ip, 3000)?.let { put(it) } }.put(org.json.JSONObject().put("probe", ip)).toString()) }
            }

            /** Steckdose anlegen oder ändern (json: name, type, ip, ch, pass, feed, feedOn, pauseMin, maint). */
            @android.webkit.JavascriptInterface
            fun plugSave(aq: String?, oldUrl: String?, json: String) {
                val o = runCatching { org.json.JSONObject(json) }.getOrNull() ?: return
                val ip = o.optString("ip").trim().removePrefix("http://").trimEnd('/')
                if (!ip.matches(Regex("[0-9A-Za-z.\\-]{3,60}(:\\d+)?"))) return
                val ch = o.optInt("ch", 1).coerceIn(0, 8)
                val url = Plug.url(ip, ch)
                val a = prefs.savedDevices
                var idx = (0 until a.length()).firstOrNull { a.getJSONObject(it).optString("url") == (oldUrl ?: url) }
                val prev = idx?.let { a.getJSONObject(it) }
                val d = org.json.JSONObject().put("name", o.optString("name").take(30).ifEmpty { "Steckdose" }).put("url", url).put("kind", Plug.KIND)
                    .put("type", o.optInt("type").coerceIn(0, 3)).put("ip", ip).put("ch", ch)
                    .put("user", if (o.has("user")) o.optString("user").trim().take(80) else prev?.optString("user") ?: "")
                    .put("pass", if (o.has("pass") && o.optString("pass").isNotEmpty()) o.optString("pass").take(64) else prev?.optString("pass") ?: "")
                    .put("feed", o.optString("feed")).put("feedOn", o.optBoolean("feedOn")).put("pauseMin", o.optInt("pauseMin", 30).coerceIn(1, 720))
                    .put("maint", o.optBoolean("maint", true))
                if (idx == null && (0 until a.length()).any { a.getJSONObject(it).optString("url") == url }) idx = (0 until a.length()).first { a.getJSONObject(it).optString("url") == url }
                if (idx != null) a.put(idx, d) else a.put(d)
                prefs.savedDevices = a
                if (oldUrl != null && oldUrl != url) {
                    val aqs = prefs.aquariums
                    for (k in 0 until aqs.length()) aqs.getJSONObject(k).optJSONArray("devs")?.let { ds -> for (j in 0 until ds.length()) if (ds.optString(j) == oldUrl) ds.put(j, url) }
                    prefs.aquariums = aqs
                }
                aq?.let { prefs.curAq = it; Aquariums.addDevice(prefs, url) }
                io.execute {
                    val f = Plug.sync(this@MainActivity)
                    ui.post { web.evaluateJavascript("window.hubReload&&hubReload()", null) }
                    if (f.length() > 0) ui.post { web.evaluateJavascript("window.hubToast&&hubToast(" + org.json.JSONObject.quote("Automat nicht erreichbar: " + (0 until f.length()).joinToString { f.optString(it) } + " – Futterpause dort noch nicht übernommen") + ")", null) }
                    plugReadAllNow()
                }
            }

            @android.webkit.JavascriptInterface
            fun plugRemove(url: String) {
                val a = prefs.savedDevices
                for (i in a.length() - 1 downTo 0) if (a.getJSONObject(i).optString("url") == url && a.getJSONObject(i).optString("kind") == Plug.KIND) a.remove(i)
                prefs.savedDevices = a
                Aquariums.removeDevice(prefs, url)
                io.execute { Plug.sync(this@MainActivity); ui.post { web.evaluateJavascript("window.hubReload&&hubReload()", null) } }
            }

            @android.webkit.JavascriptInterface
            fun plugSet(url: String, on: Boolean) {
                val d = plugDev(url) ?: return
                io.execute {
                    val ok = Plug.set(d, on)
                    // eine laufende Futterpause/Wartung im Automaten aufheben, damit er nicht später umschaltet
                    d.optString("feed").takeIf { it.isNotEmpty() }?.let { ff ->
                        Net.getJson(ff, "/api/status", 3000)?.optJSONArray("plugs")?.let { ps ->
                            for (i in 0 until ps.length()) {
                                val x = ps.optJSONObject(i) ?: continue
                                if (x.optString("host") == d.optString("ip") && x.optInt("ch", 1) == d.optInt("ch", 1) && (x.optBoolean("paused") || x.optBoolean("maint")))
                                    Net.post(ff, "/api/cmd", org.json.JSONObject().put("cmd", "plug").put("i", i).put("a", if (on) 1 else 0).toString(), 3000)
                            }
                        }
                    }
                    if (!ok) ui.post { web.evaluateJavascript("window.hubToast&&hubToast(" + org.json.JSONObject.quote(d.optString("name") + " nicht erreichbar") + ")", null) }
                    Thread.sleep(400)
                    val r = Plug.status(d)
                    jsCall("plugUpdate", org.json.JSONObject().put(url, r).toString())
                }
            }

            /** Wartung für ein Aquarium starten (min > 0) oder beenden (0). */
            @android.webkit.JavascriptInterface
            fun hubMaint(aq: String, min: Int) {
                io.execute {
                    val r = runCatching { Maint.run(this@MainActivity, aq, min) }.getOrElse { org.json.JSONObject().put("ok", false).put("fail", org.json.JSONArray()) }
                    r.put("aq", aq).put("min", min).put("st", Maint.state(this@MainActivity))
                    jsCall("maintDone", r.toString())
                    refreshDeviceStatus()
                }
            }

            @android.webkit.JavascriptInterface
            fun hubSave(json: String) {
                runCatching { org.json.JSONArray(json) }.getOrNull()?.let { prefs.aquariums = it }
            }

            @android.webkit.JavascriptInterface
            fun hubCur(id: String) { prefs.curAq = id }

            @android.webkit.JavascriptInterface
            fun hubOpen(url: String) {
                if (!url.startsWith("http://") && !url.startsWith("https://")) return
                ui.post {
                    Net.bindToWifi(this@MainActivity, false)
                    if (savedKind(url) == "ff") {
                        prefs.url = url
                        // Gerade erst erreichbar gewesen (Status der Aquarien-Seite < 30 s alt)? Dann ohne erneute Prüfung sofort öffnen.
                        val fresh = synchronized(devStatus) { devStatus[url] != null && System.currentTimeMillis() - (devStatusAt[url] ?: 0) < 60_000 }
                        if (fresh) openDevice(url) else tryConnect(url, remember = true, ap = false)
                    } else openWeb(url)
                }
            }

            @android.webkit.JavascriptInterface
            fun hubRefresh() { refreshDeviceStatus() }

            @android.webkit.JavascriptInterface
            fun hubSetup(id: String?) { ui.post { id?.let { prefs.curAq = it }; showDeviceSetup() } }

            @android.webkit.JavascriptInterface
            fun hubAddr(id: String?) { ui.post { id?.let { prefs.curAq = it }; editDevice(-1, "", "") } }

            @android.webkit.JavascriptInterface
            fun hubRename(url: String, name: String) {
                ui.post {
                    val a = prefs.savedDevices
                    for (i in 0 until a.length()) if (a.getJSONObject(i).optString("url") == url) a.getJSONObject(i).put("name", name.take(40))
                    prefs.savedDevices = a
                    prefs.reefJson?.let { s -> runCatching {
                        val j = org.json.JSONObject(s)
                        val ds = j.optJSONArray("devices")
                        if (ds != null) for (i in 0 until ds.length()) ds.optJSONObject(i)?.takeIf { it.optString("url") == url }?.put("name", name.take(40))
                        prefs.reefJson = j.toString()
                    } }
                }
            }

            @android.webkit.JavascriptInterface
            fun hubDemo() { ui.post { openDemo() } }

            // ---------------- Jebao-Pumpen (Jebao.kt)
            private fun jbDev(url: String): org.json.JSONObject? {
                val a = prefs.savedDevices
                return (0 until a.length()).map { a.getJSONObject(it) }.firstOrNull { it.optString("url") == url && it.optString("kind") == "jebao" }
            }
            /** product_key der Pumpe (Modell). Fehlt er (per IP hinzugefügt), die Pumpe direkt fragen und merken. Nicht auf dem UI-Thread. */
            private fun jbPk(d: org.json.JSONObject): String {
                d.optString("pk").takeIf { it.length == 32 }?.let { return it }
                val url = d.optString("url")
                val pk = Jebao.probe(this@MainActivity, Jebao.ipOf(url))?.optString("pk")?.takeIf { it.length == 32 } ?: return ""
                ui.post {
                    val a = prefs.savedDevices
                    for (i in 0 until a.length()) if (a.getJSONObject(i).optString("url") == url) a.getJSONObject(i).put("pk", pk)
                    prefs.savedDevices = a
                }
                d.put("pk", pk)
                return pk
            }

            private fun jsCall(fn: String, arg: String) = ui.post { web.evaluateJavascript("window.$fn&&$fn($arg)", null) }

            @android.webkit.JavascriptInterface
            fun jebaoScan() { io.execute { jsCall("jebaoFound", Jebao.discover(this@MainActivity).toString()) } }

            @android.webkit.JavascriptInterface
            fun jebaoAdd(aq: String?, ip: String, pk: String, mac: String, name: String) {
                if (!ip.matches(Regex("\\d{1,3}(\\.\\d{1,3}){3}"))) return
                val url = "jebao://$ip"
                val a = prefs.savedDevices
                if ((0 until a.length()).none { a.getJSONObject(it).optString("url") == url })
                    a.put(org.json.JSONObject().put("name", name.take(40)).put("url", url).put("kind", "jebao").put("pk", pk).put("mac", mac))
                prefs.savedDevices = a
                aq?.let { prefs.curAq = it }
                Aquariums.addDevice(prefs, url)
            }

            @android.webkit.JavascriptInterface
            fun jebaoRemove(url: String) {
                val a = prefs.savedDevices
                val n = org.json.JSONArray()
                for (i in 0 until a.length()) if (a.getJSONObject(i).optString("url") != url) n.put(a.getJSONObject(i))
                prefs.savedDevices = n
                Aquariums.removeDevice(prefs, url)
            }

            @android.webkit.JavascriptInterface
            fun jebaoDescribe(url: String) {
                val d = jbDev(url) ?: return
                io.execute { jsCall("jebaoDesc", org.json.JSONObject.quote(url) + "," + Jebao.describe(this@MainActivity, jbPk(d)).put("pk", d.optString("pk")).toString()) }
            }

            @android.webkit.JavascriptInterface
            fun jebaoRead(url: String) {
                val d = jbDev(url) ?: return
                io.execute {
                    val r = Jebao.read(this@MainActivity, Jebao.ipOf(url), jbPk(d))
                    jsCall("jebaoUpdate", org.json.JSONObject().put(url, r).toString())
                }
            }

            @android.webkit.JavascriptInterface
            fun jebaoReadAll() {
                val a = prefs.savedDevices
                val l = (0 until a.length()).map { a.getJSONObject(it) }.filter { it.optString("kind") == "jebao" }
                if (l.isEmpty()) return
                io.execute {
                    val pool = Executors.newFixedThreadPool(minOf(4, l.size))
                    val f = l.map { d -> d.optString("url") to pool.submit<org.json.JSONObject> { Jebao.read(this@MainActivity, Jebao.ipOf(d.optString("url")), jbPk(d)) } }
                    val o = org.json.JSONObject()
                    for ((u, x) in f) o.put(u, runCatching { x.get() }.getOrElse { org.json.JSONObject().put("ok", false) })
                    pool.shutdown()
                    jsCall("jebaoUpdate", o.toString())
                }
            }

            @android.webkit.JavascriptInterface
            fun jebaoSet(url: String, json: String) {
                val d = jbDev(url) ?: return
                val ch = runCatching { org.json.JSONObject(json) }.getOrNull() ?: return
                io.execute {
                    val r = Jebao.write(this@MainActivity, Jebao.ipOf(url), jbPk(d), ch)
                    jsCall("jebaoUpdate", org.json.JSONObject().put(url, r).toString())
                    if (r.optBoolean("ok") && (r.optJSONArray("miss")?.length() ?: 0) > 0) ui.post {
                        val t = if (r.optBoolean("timer")) "Das Zeitprogramm der Pumpe ist an und gibt die Werte vor. Schalte es auf der Pumpen-Seite aus."
                            else "Die Pumpe hat den Wert nicht übernommen. Details stehen ganz unten auf der Pumpen-Seite."
                        web.evaluateJavascript("window.hubToast&&hubToast(" + org.json.JSONObject.quote(t) + ")", null)
                    }
                    if (!r.optBoolean("ok")) ui.post { web.evaluateJavascript("window.hubToast&&hubToast(" + org.json.JSONObject.quote("Pumpe: " + r.optString("err")) + ")", null) }
                }
            }

            @android.webkit.JavascriptInterface
            fun hubNotify(on: Boolean) { ui.post { setNotify(on) } }

            @android.webkit.JavascriptInterface
            fun themeGet(): String = prefs.theme

            @android.webkit.JavascriptInterface
            fun themeSet(json: String) {
                prefs.theme = runCatching { org.json.JSONObject(json).toString() }.getOrDefault("{}")
            }

            /** Aus der Steuerung eines Automaten zurück zu den Aquarien */
            @android.webkit.JavascriptInterface
            fun home() { ui.post { showHub(null) } }

            /** Name des geöffneten Automaten, sein Aquarium und die Geräte dieses Aquariums (für die Weboberfläche) */
            @android.webkit.JavascriptInterface
            fun devCtx(): String {
                val base = currentBase ?: return "{}"
                val a = prefs.savedDevices
                val name = (0 until a.length()).map { a.getJSONObject(it) }.firstOrNull { it.optString("url") == base }?.optString("name")
                val aqs = prefs.aquariums
                val aq = (0 until aqs.length()).map { aqs.getJSONObject(it) }.firstOrNull { base in Aquariums.urls(it) }
                val o = org.json.JSONObject()
                if (name != null) o.put("name", name)
                if (aq != null) o.put("aq", aq.optString("name")).put("reef", org.json.JSONArray(Aquariums.urls(aq)))
                return o.toString()
            }

            @android.webkit.JavascriptInterface
            fun devices(): String {
                val a = org.json.JSONArray()
                val d = prefs.savedDevices
                for (i in 0 until d.length()) d.getJSONObject(i).takeIf { it.optString("kind") !in setOf("ff", "jebao", Plug.KIND) }?.let {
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

            /** Farbbereiche KH/PO4/pH aus der App speichern; die Futterautomaten bekommen sie zur Sicherheit mit */
            @android.webkit.JavascriptInterface
            fun rangeSet(json: String) {
                val r = runCatching { org.json.JSONObject(json) }.getOrNull() ?: return
                val keys = listOf("kh", "po", "ph").flatMap { p -> listOf("RL", "L", "H", "RH").map { p + it } }
                val o = org.json.JSONObject()
                for (k in keys) r.optDouble(k).takeIf { it.isFinite() && it >= 0 && it <= 30 }?.let { o.put(k, it) }
                if (o.length() == 0) return
                val old = prefs.rangeJson?.let { runCatching { org.json.JSONObject(it) }.getOrNull() } ?: org.json.JSONObject()
                for (k in o.keys()) old.put(k, o.get(k))
                prefs.rangeJson = old.toString(); prefs.rangeOwn = true
                val a = prefs.savedDevices
                val ff = (0 until a.length()).map { a.getJSONObject(it) }.filter { it.optString("kind") == "ff" }.map { it.optString("url") }
                io.execute { val body = org.json.JSONObject().put("range", old).toString(); for (u in ff) runCatching { Net.post(u, "/api/config", body, 4000) } }
            }

            /** Reef Analyser (KH/Ca/Mg-Messgerät): vollständiger Status für seine Seite in der App */
            // ---- Fernzugriff über die Cloud (MQTT)
            @android.webkit.JavascriptInterface
            fun cloudInfo(): String = Cloud.info().toString()

            @android.webkit.JavascriptInterface
            fun cloudSave(json: String) {
                val o = runCatching { org.json.JSONObject(json) }.getOrNull() ?: return
                val host = o.optString("host").trim()
                if (host.isNotEmpty() && !host.matches(Regex("[A-Za-z0-9.-]{1,79}"))) { jsCall("cloudState", Cloud.info().put("fehler", "Server-Adresse ungültig").toString()); return }
                prefs.cloudHost = host
                prefs.cloudPort = o.optInt("port", 8883).coerceIn(1, 65535)
                prefs.cloudUser = o.optString("user").trim().take(47)
                o.optString("pass").takeIf { it.isNotEmpty() }?.let { prefs.cloudPass = it.take(79) }
                prefs.cloudOn = o.optBoolean("an")
                meterIo.execute {
                    Cloud.disconnect()
                    if (Cloud.enabled()) Cloud.connect()
                    jsCall("cloudState", Cloud.info().toString())
                }
            }

            /** Zugangsdaten an die Geräte (nur direkt im Heimnetz) */
            @android.webkit.JavascriptInterface
            fun cloudPush(urlsJson: String) {
                val urls = runCatching { org.json.JSONArray(urlsJson) }.getOrNull() ?: return
                meterIo.execute {
                    val form = mapOf("host" to prefs.cloudHost, "port" to prefs.cloudPort.toString(), "user" to prefs.cloudUser,
                        "pass" to prefs.cloudPass, "an" to if (prefs.cloudOn) "1" else "0")
                    val out = org.json.JSONArray()
                    for (i in 0 until urls.length()) {
                        val u = urls.optString(i)
                        if (!u.startsWith("http")) continue
                        // erst über die bekannte IP (schneller als name.local), sonst über die gespeicherte Adresse
                        val ip = synchronized(devStatus) { devStatus[u] }?.optJSONObject("wifi")?.optString("ip")
                            ?.takeIf { it.matches(Regex("\\d{1,3}(\\.\\d{1,3}){3}")) && it != "0.0.0.0" }
                        val viaIp = if (ip != null) Net.postFormLocal("http://$ip", "/api/cloud", form, 6000) else null
                        var res = viaIp ?: (-1 to "")
                        if (!res.second.contains("\"ok\":true")) res = Net.postFormLocal(u, "/api/cloud", form, 8000)
                        if (res.first == -1 && viaIp != null && viaIp.first != -1) res = viaIp
                        val (code, txt) = res
                        // nur echte Zustimmung zählt (alte Firmware leitet unbekannte Adressen auf die Startseite um)
                        val ok = code == 200 && txt.contains("\"ok\":true")
                        val why = when {
                            ok -> ""
                            code == -1 -> "nicht erreichbar (" + (ip ?: u.removePrefix("http://")) + " – " + txt + ")"
                            code == 400 -> "Gerät lehnt die Daten ab"
                            code in 200..399 || code == 404 -> "Firmware zu alt – erst Update installieren"
                            else -> "Fehler $code"
                        }
                        val r = org.json.JSONObject().put("url", u).put("ok", ok).put("why", why)
                        if (ok) {
                            Thread.sleep(300)
                            Net.getJson(u, "/api/status", 4000)?.let { r.put("s", it) }   // lernt dabei die Kennung
                        }
                        out.put(r)
                    }
                    jsCall("cloudPushed", out.toString())
                }
            }

            @android.webkit.JavascriptInterface
            fun meterStatus(url: String) {
                if (!url.startsWith("http") || !meterBusy.add(url)) return   // läuft schon eine Abfrage, nicht stapeln
                meterIo.execute {
                    try {
                        val s = Net.meter(url, 4000) ?: Net.meter(url, 8000)
                        val o = org.json.JSONObject().put("url", url).put("ok", s != null)
                        if (s != null) o.put("s", s)
                        jsCall("meterStatus", o.toString())
                    } finally { meterBusy.remove(url) }
                }
            }

            /** Befehl an das Messgerät, nur auf ausdrückliches Antippen (Messungen bewegen Pumpen und Chemie) */
            @android.webkit.JavascriptInterface
            fun meterCmd(url: String, cmd: String, id: Int, w: String, extra: String) {
                val ok = setOf("alle", "test", "stopp", "weiter", "leeren", "abfallleer", "beckennull", "wechsel", "einmessen", "schlauch",
                    "dran", "umkehr", "sanft", "kallauf", "kalwert", "entlueften", "ref", "max", "intervall", "warn", "abfallmax",
                    "sensor", "wlan", "voll", "groesse", "tempo", "enpol", "port", "testml", "manuell", "mess", "messreset", "plan",
                    "ledpin", "ledn", "ledhell", "ledan", "ledpanel", "ledfarbe", "ledtest")
                if (!url.startsWith("http") || cmd !in ok) return
                meterIo.execute {
                    val form = linkedMapOf("cmd" to cmd, "id" to id.toString(), "w" to w)
                    runCatching { val e = org.json.JSONObject(extra); for (k in listOf("ssid", "pass", "n", "smin", "smax", "vorlauf", "umschlag", "puffer", "indikator", "probe", "spuelv", "spueln", "misch", "ruhe", "pruehr")) if (e.has(k)) form[k] = e.optString(k) }
                    val (code, txt) = Net.postForm(url, "/api/befehl", form, 8000)
                    jsCall("meterCmdDone", org.json.JSONObject().put("url", url).put("cmd", cmd).put("ok", code == 200).put("msg", txt.take(200)).toString())
                    val s = Net.meter(url, 5000)
                    jsCall("meterStatus", org.json.JSONObject().put("url", url).put("ok", s != null).apply { if (s != null) put("s", s) }.toString())
                }
            }

            /** Titrationskurve eines Tests (0 = KH, 1 = Ca, 2 = Mg) */
            @android.webkit.JavascriptInterface
            fun meterCurve(url: String, id: Int) {
                if (!url.startsWith("http")) return
                io.execute {
                    val k = Net.getJson(url, "/api/kurve?id=$id", 8000)
                    jsCall("meterCurve", org.json.JSONObject().put("url", url).put("id", id).put("ok", k != null).apply { if (k != null) put("k", k) }.toString())
                }
            }

            /** Live-Spektrum: ein Bild anfordern (live = 1 hält den Sensor kurz bereit), dann auf das neue Bild warten */
            @android.webkit.JavascriptInterface
            fun meterSpectrum(url: String, live: Int, led: Int) {
                if (!url.startsWith("http")) return
                io.execute {
                    val o = org.json.JSONObject().put("url", url)
                    val vor = Net.getJson(url, "/api/spektrum", 5000)?.optLong("nr", -1) ?: -1L
                    val (code, txt) = Net.postForm(url, "/api/befehl",
                        linkedMapOf("cmd" to "live", "id" to (if (live == 1) "1" else "0"), "w" to (if (led == 1) "1" else "0")), 6000)
                    if (code != 200) {
                        o.put("ok", false).put("msg", if (code == 409) "Gerät arbeitet gerade (Messung läuft)" else if (code == -1) "Keine Verbindung" else txt.take(120).ifBlank { "Fehler $code" })
                    } else {
                        var d: org.json.JSONObject? = null
                        for (i in 0 until 16) {
                            Thread.sleep(250)
                            val x = Net.getJson(url, "/api/spektrum", 4000) ?: continue
                            if (x.optLong("nr", -1) != vor) { d = x; break }
                        }
                        if (d != null) o.put("ok", true).put("d", d) else o.put("ok", false).put("msg", "Kein neues Bild vom Sensor")
                    }
                    jsCall("meterSpec", o.toString())
                }
            }

            @android.webkit.JavascriptInterface
            fun meterFwBundled(): String = Firmware.bundledVersion(this@MainActivity, "messgeraet")

            /** Mitgelieferte Firmware auf das Messgerät spielen (fragt vorher nach) */
            @android.webkit.JavascriptInterface
            fun meterFirmware(url: String) {
                if (!url.startsWith("http")) return
                io.execute {
                    val s = Net.meter(url, 5000)
                    ui.post {
                        if (s == null) android.widget.Toast.makeText(this@MainActivity, "Messgerät antwortet nicht", android.widget.Toast.LENGTH_SHORT).show()
                        else if (Net.viaCloud[url.trimEnd('/')] == true) android.widget.Toast.makeText(this@MainActivity, "Firmware-Update geht nur im Heimnetz", android.widget.Toast.LENGTH_LONG).show()
                        else Firmware.install(this@MainActivity, url, s.optString("fw"), s.optBoolean("laeuft"), "messgeraet") {
                            io.execute { Thread.sleep(10_000); meterStatus(url) }
                        }
                    }
                }
            }

            /** Detailseite eines Messgeräts (KH/PO4): Werte, Verlauf, Behälter */
            @android.webkit.JavascriptInterface
            fun reefDetail(url: String) {
                if (!url.startsWith("http")) return
                io.execute {
                    val j = runCatching { Reef.detail(url) }.getOrElse { org.json.JSONObject().put("url", url).put("ok", false) }
                    jsCall("reefDetail", j.toString())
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

            /** Schnittstelle eines Geräts aufzeichnen: Seite öffnen, 30 s mitschreiben, Bericht teilen. */
            @android.webkit.JavascriptInterface
            fun recordDevice(url: String) {
                ui.post { startRecording(url.trimEnd('/')) }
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

    private val themeJs by lazy { runCatching { assets.open("theme.js").bufferedReader().use { it.readText() } }.getOrDefault("") }

    /** Gewählte Farben auch auf den Seiten der Automaten (und der Demo) anwenden. Die Startseite macht das selbst. */
    private fun applyTheme(url: String) {
        if (url.contains("hub.html") || themeJs.isEmpty()) return
        web.evaluateJavascript("(function(){$themeJs;ffTheme(${prefs.theme})})()", null)
    }

    private val fwAsked = HashSet<String>()
    @Volatile private var otaUntil = 0L  // nach einem Update: Verbindungsfehler beim Neustart nicht als „verloren“ werten
    private var pendingToast: String? = null

    /** Prüft die Firmware des Automaten und bietet die in der App enthaltene neuere Version an. */
    private fun offerFirmware(force: Boolean) {
        val base = currentBase ?: return
        if (!base.startsWith("http")) {
            android.widget.Toast.makeText(this, "In der Demo nicht möglich", android.widget.Toast.LENGTH_SHORT).show()
            return
        }
        val nb = netBase ?: base
        if (remoteBase != null) {
            if (force) android.widget.Toast.makeText(this, "Firmware-Update geht nur im Heimnetz", android.widget.Toast.LENGTH_LONG).show()
            return
        }
        io.execute {
            val s = Net.getJson(nb, "/api/status", 4000)?.takeIf { it.has("phase") || it.optString("type") == "messgeraet" }
            val fw = s?.optString("fw") ?: ""
            val type = s?.optString("type")?.ifEmpty { null } ?: "frostfutter"
            val busy = s != null && if (type == "messgeraet") s.optBoolean("laeuft") else s.optString("phase", "idle") != "idle"
            val bundled = Firmware.bundledVersion(this, type)
            ui.post {
                if (s == null || currentBase != base) return@post
                currentType = type
                if (bundled.isEmpty()) {
                    if (force) android.widget.Toast.makeText(this, "Für dieses Gerät ist keine Firmware in der App enthalten", android.widget.Toast.LENGTH_LONG).show()
                    return@post
                }
                if (force || Firmware.newer(bundled, fw)) {
                    Firmware.install(this, nb, fw, busy, type) {
                        // Neustart abwarten: erst neu laden, wenn der Automat wieder antwortet
                        otaUntil = android.os.SystemClock.elapsedRealtime() + 120_000
                        io.execute {
                            Thread.sleep(6000)
                            while (android.os.SystemClock.elapsedRealtime() < otaUntil && Net.status(nb, 3000) == null && Net.meter(nb, 3000) == null) Thread.sleep(2000)
                            ui.post { otaUntil = 0; if (currentBase == base) web.reload() }
                        }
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
            val f = if (ap) url else fastUrl(url)
            val st = Net.status(f, 4000, net) ?: if (f != url) Net.status(url, 4000, net) else null
            val ok = st != null
            val type = st?.optString("type")?.ifEmpty { null } ?: "frostfutter"
            val meter = if (ok || ap) null else Net.meter(f, 4000) ?: if (f != url) Net.meter(url, 4000) else null
            ui.post {
                loading.visibility = View.GONE
                if (meter != null) {
                    // KH/Ca/Mg-Messgerät: kein Futterautomat, als eigenes Gerät speichern und seine Weboberfläche öffnen
                    if (remember) rememberDevice("KH/Ca/Mg-Messgerät", url, "web", rk = "messgeraet")
                    openDevice(url)
                } else if (ok) {
                    currentType = type
                    if (remember) {
                        prefs.url = url
                        rememberDevice(if (type == "plankton") "Plankton" else "Frostfutter", url, "ff", type)
                    }
                    openDevice(url)
                } else {
                    if (ap) Net.bindToWifi(this, false)
                    if (!ap && !remember) { showHub("Unter $url antwortet kein Automat."); return@post }
                    if (!ap) { showHub("${url.removePrefix("http://")} ist gerade nicht erreichbar."); return@post }
                    showSetup(
                        if (ap) "Setup-WLAN nicht erreichbar. Verbinde das Handy zuerst in den WLAN-Einstellungen mit „Frostfutter-XXXX“ (Passwort frostfutter). Android fragt evtl., ob du ohne Internet verbunden bleiben willst – „Ja“ wählen."
                        else "Unter $url antwortet kein Frostfutter- oder Plankton-Automat."
                    )
                }
            }
        }
    }

    /** Antwort für die WebView im Fernmodus: Seite aus dem Speicher, /api/... über die Cloud */
    private fun remoteResponse(base: String, req: WebResourceRequest): android.webkit.WebResourceResponse {
        fun resp(code: Int, mime: String, body: String) = android.webkit.WebResourceResponse(mime, "utf-8", code,
            if (code == 200) "OK" else "Fehler", mapOf("Cache-Control" to "no-store"), body.byteInputStream())
        val path = req.url.encodedPath ?: "/"
        if (path == "/" || path == "/index.html") {
            val html = PageCache.load(this, base)
                ?: return resp(200, "text/html", "<meta name=viewport content='width=device-width'><body style='background:#020D16;color:#cde;font:16px sans-serif;padding:24px'>" +
                    "<h3>Seite noch nicht gespeichert</h3>Öffne den Automaten einmal im Heimnetz. Danach geht es auch unterwegs über die Cloud.</body>")
            return resp(200, "text/html", PageCache.withShim(html))
        }
        if (!path.startsWith("/api/")) return resp(404, "text/plain", "")
        val h = req.requestHeaders.entries.associate { it.key.lowercase() to it.value }
        val method = h["x-rf-method"] ?: req.method ?: "GET"
        val body = h["x-rf-body"]?.let { runCatching { String(android.util.Base64.decode(it, android.util.Base64.DEFAULT), Charsets.UTF_8) }.getOrNull() }
        val q = req.url.encodedQuery?.let { "?$it" } ?: ""
        val id = Cloud.idFor(base) ?: return resp(503, "application/json", "{\"ok\":false}")
        val r = Cloud.request(id, method, path + q, body, h["content-type"], 15000)
            ?: return resp(504, "application/json", "{\"ok\":false,\"msg\":\"Cloud: keine Antwort\"}")
        return resp(r.code, if (r.body.trimStart().startsWith("{") || r.body.trimStart().startsWith("[")) "application/json" else "text/plain", r.body)
    }

    private fun openDevice(url: String) {
        stopSearch()
        currentBase = url
        val key = url.trimEnd('/')
        remoteBase = if (Cloud.enabled() && Cloud.idFor(key) != null && (Net.viaCloud[key] == true || !Cloud.localPossible())) key else null
        // im Heimnetz die Seite für unterwegs speichern
        if (remoteBase == null && url.startsWith("http")) meterIo.execute { Net.getText(url, "/", 6000, 900_000)?.takeIf { it.length > 2000 }?.let { PageCache.save(this, key, it) } }
        savedType(url)?.let { currentType = it }
        loading.visibility = View.VISIBLE
        web.clearHistory()
        // Seite bewusst unter der gespeicherten Adresse laden: Hintergrundbild und Darstellung
        // sind im Browser-Speicher je Adresse abgelegt und gingen sonst verloren.
        val nb = url
        loadBase = nb
        loadFor = url
        openT0 = android.os.SystemClock.elapsedRealtime()
        web.loadUrl("$nb/")
        showWeb()
    }

    /**
     * Name.local wird bei jeder Anfrage per Multicast neu gesucht und ist dadurch oft sehr langsam.
     * Kennt die App die IP des Automaten (aus der letzten Statusabfrage), fragt sie den Status direkt über die IP ab.
     */
    private fun fastUrl(url: String): String {
        val uri = runCatching { Uri.parse(url) }.getOrNull() ?: return url
        if (uri.host?.endsWith(".local", true) != true) return url
        val ip = synchronized(devStatus) { devStatus[url] }?.optJSONObject("wifi")?.optString("ip")
            ?.takeIf { it.matches(Regex("\\d{1,3}(\\.\\d{1,3}){3}")) && it != "0.0.0.0" } ?: return url
        return "http://" + ip + (if (uri.port > 0 && uri.port != 80) ":" + uri.port else "")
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
        val v = aqView
        if (v != null && (0 until prefs.aquariums.length()).any { prefs.aquariums.getJSONObject(it).optString("id") == v }) openAquarium(v)
        else showAqHome()
        refreshReefList()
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
    private fun rememberDevice(name: String, url: String, kind: String, type: String? = null, rk: String? = null) {
        Aquariums.addDevice(prefs, url)
        val a = prefs.savedDevices
        for (i in 0 until a.length()) if (a.getJSONObject(i).optString("url") == url) {
            a.getJSONObject(i).put("kind", kind)
            if (type != null) a.getJSONObject(i).put("type", type)
            if (rk != null) a.getJSONObject(i).put("rk", rk)
            prefs.savedDevices = a
            renderSaved()
            return
        }
        a.put(org.json.JSONObject().put("name", name).put("url", url).put("kind", kind).apply { if (type != null) put("type", type); if (rk != null) put("rk", rk) })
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
                val aq = Aquariums.create(prefs, e.text.toString().trim().ifEmpty { "Mein Aquarium" })
                openAquarium(aq.optString("id"))
                ui.postDelayed({ pickDevices() }, 250)
            }
            .setNegativeButton("Abbrechen", null).show()
    }

    /** Übersicht: alle Aquarien als Karten. */
    private fun showAqHome() {
        aqView = null
        stopSearch()
        findViewById<View>(R.id.aqHome).visibility = View.VISIBLE
        findViewById<View>(R.id.aqDetail).visibility = View.GONE
        findViewById<View>(R.id.aqGlobal).visibility = View.VISIBLE
        renderAqCards()
        refreshDeviceStatus()
        findViewById<android.widget.ScrollView>(R.id.setup).scrollTo(0, 0)
    }

    /** Ein Aquarium öffnen: seine Geräte als Karten, dazu Suche und Hinzufügen. */
    private fun openAquarium(id: String) {
        prefs.curAq = id
        aqView = id
        findViewById<View>(R.id.aqHome).visibility = View.GONE
        findViewById<View>(R.id.aqDetail).visibility = View.VISIBLE
        findViewById<View>(R.id.aqGlobal).visibility = View.GONE
        renderSaved()
        restartSearch()
        refreshDeviceStatus()
        findViewById<android.widget.ScrollView>(R.id.setup).scrollTo(0, 0)
    }

    /** Umbenennen oder Löschen (lange auf die Karte drücken bzw. auf den Namen tippen). */
    private fun aqOptions(aq: org.json.JSONObject) {
        val id = aq.optString("id")
        val name = aq.optString("name")
        dialog().setTitle(name).setItems(arrayOf("Öffnen", "Geräte auswählen", "Umbenennen", "Löschen")) { _, w ->
            when (w) {
                0 -> openAquarium(id)
                1 -> { openAquarium(id); pickDevices() }
                2 -> {
                    val e = EditText(this).apply { setText(name); isSingleLine = true }
                    val box = LinearLayout(this).apply { setPadding(dp(22), dp(8), dp(22), 0); addView(e, LinearLayout.LayoutParams(-1, -2)) }
                    dialog().setTitle("Umbenennen").setView(box)
                        .setPositiveButton("Speichern") { _, _ -> Aquariums.rename(prefs, id, e.text.toString().trim().ifEmpty { name }); renderSaved() }
                        .setNegativeButton("Abbrechen", null).show()
                }
                else -> dialog().setTitle("Aquarium löschen?")
                    .setMessage("„$name“ wird gelöscht. Die Geräte selbst bleiben unverändert und können einem anderen Aquarium zugeordnet werden.")
                    .setPositiveButton("Löschen") { _, _ -> Aquariums.delete(prefs, id); showAqHome() }
                    .setNegativeButton("Abbrechen", null).show()
            }
        }.show()
    }

    private fun tv(text: String, size: Float, color: Int, bold: Boolean = false) = TextView(this).apply {
        this.text = text
        textSize = size
        setTextColor(color)
        if (bold) setTypeface(typeface, android.graphics.Typeface.BOLD)
    }

    /** Eine Zeile je Gerät für die Aquarium-Karte; second = Problem (wenig Vorrat, Alarm, offline). */
    private fun deviceLine(d: org.json.JSONObject): Pair<String, Boolean> {
        val url = d.optString("url")
        val head = icon(d) + "  " + d.optString("name")
        if (d.optString("kind") == "ff") {
            if (!devStatus.containsKey(url)) return head to false
            val s = devStatus[url] ?: return "$head  ·  offline" to true
            val res = s.optJSONObject("res")
            val parts = ArrayList<String>()
            var warn = s.optBoolean("alarm") || s.optBoolean("emerg")
            if (res != null && res.optDouble("capacity", 0.0) > 0) {
                parts.add("${(res.optDouble("remaining", 0.0) / res.optDouble("capacity") * 100).toInt().coerceIn(0, 100)} %")
                if (res.optBoolean("low")) warn = true
            }
            parts.add(if (s.optString("phase", "idle") == "idle") (if (s.optBoolean("alarm")) "⚠ Alarm" else "Bereit") else s.optString("phaseText"))
            return "$head  ·  ${parts.joinToString(" · ")}" to warn
        }
        val v = reefCache[url] ?: return head to false
        if (!v.optBoolean("ok")) return "$head  ·  offline" to true
        val sum = Reef.summary(v, 3)
        val items = v.optJSONArray("items")
        val warn = items != null && (0 until items.length()).any { items.optJSONObject(it)?.optBoolean("warn") == true }
        return (if (sum.isEmpty()) head else "$head  ·  $sum") to warn
    }

    private fun renderAqCards() {
        val box = findViewById<LinearLayout>(R.id.aqCards)
        box.removeAllViews()
        val a = prefs.aquariums
        findViewById<View>(R.id.aqEmpty).visibility = if (a.length() == 0) View.VISIBLE else View.GONE
        val all = prefs.savedDevices
        val byUrl = (0 until all.length()).associate { all.getJSONObject(it).optString("url") to all.getJSONObject(it) }
        val text = Color.parseColor("#E8F6FF")
        val muted = Color.parseColor("#84A8BC")
        val warnC = Color.parseColor("#FFC65C")
        for (i in 0 until a.length()) {
            val aq = a.getJSONObject(i)
            val devs = Aquariums.urls(aq).mapNotNull { byUrl[it] }
            val lines = devs.map { deviceLine(it) }
            val warn = lines.any { it.second }
            val card = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                setBackgroundResource(if (warn) R.drawable.bg_aq_card_warn else R.drawable.bg_aq_card)
                setPadding(dp(18), dp(16), dp(18), dp(16))
                layoutParams = LinearLayout.LayoutParams(-1, -2).apply { bottomMargin = dp(12) }
                isClickable = true
                setOnClickListener { openAquarium(aq.optString("id")) }
                setOnLongClickListener { aqOptions(aq); true }
            }
            val head = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = android.view.Gravity.CENTER_VERTICAL }
            head.addView(tv("🐠", 26f, text).apply { setPadding(0, 0, dp(10), 0) })
            head.addView(tv(aq.optString("name"), 20f, text, true).apply { maxLines = 2 }, LinearLayout.LayoutParams(0, -2, 1f))
            head.addView(tv(if (devs.size == 1) "1 Gerät" else "${devs.size} Geräte", 12f, Color.parseColor("#35D6FF")).apply {
                setBackgroundResource(R.drawable.bg_chip)
                setPadding(dp(10), dp(4), dp(10), dp(4))
            })
            card.addView(head)
            if (lines.isEmpty()) card.addView(tv("Noch keine Geräte – antippen zum Auswählen", 14f, muted).apply { setPadding(0, dp(10), 0, 0) })
            for ((l, w) in lines) card.addView(tv(l + if (w) "  ⚠" else "", 14f, if (w) warnC else muted).apply {
                setPadding(0, dp(8), 0, 0); maxLines = 2; ellipsize = android.text.TextUtils.TruncateAt.END
            })
            box.addView(card)
        }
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
        val aqs = prefs.aquariums
        val urls = (0 until aqs.length()).flatMap { Aquariums.urls(aqs.getJSONObject(it)) }.distinct().filter { u ->
            (0 until all.length()).any { all.getJSONObject(it).optString("url") == u && all.getJSONObject(it).optString("kind") == "ff" }
        }
        if (urls.isEmpty()) return
        statusLoading = true
        io.execute {
            val pool = Executors.newFixedThreadPool(minOf(4, urls.size))
            val futures = urls.associateWith { u -> pool.submit<org.json.JSONObject?> { val f = fastUrl(u); Net.status(f, 2500) ?: if (f != u) Net.status(u, 2500) else null } }
            val res = futures.mapValues { runCatching { it.value.get() }.getOrNull() }
            pool.shutdown()
            ui.post {
                statusLoading = false
                synchronized(devStatus) {
                    devStatus.putAll(res)
                    val now = System.currentTimeMillis()
                    for ((u, v) in res) if (v != null) devStatusAt[u] = now else devStatusAt.remove(u)
                }
                if ((web.url ?: "").startsWith("file:///android_asset/hub.html")) {
                    val j = org.json.JSONObject()
                    for ((u, v) in res) j.put(u, v ?: org.json.JSONObject.NULL)
                    web.evaluateJavascript("window.hubUpdate&&hubUpdate($j)", null)
                }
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
                if (j != null && (web.url ?: "").startsWith("file:///android_asset/hub.html"))
                    web.evaluateJavascript("window.hubReload&&hubReload();window.reefUpdate&&reefUpdate($j)", null)
            }
        }
    }

    private fun renderSaved() {
        val box = findViewById<LinearLayout>(R.id.saved)
        box.removeAllViews()
        val aq = Aquariums.current(prefs)
        findViewById<TextView>(R.id.aqName).text = aq?.optString("name") ?: "Aquarium"
        if (aqView == null) renderAqCards()
        val inAq = Aquariums.urls(aq)
        val a = prefs.savedDevices
        val shown = (0 until a.length()).filter { a.getJSONObject(it).let { d -> d.optString("url") in inAq && d.optString("kind") != "jebao" && d.optString("kind") != Plug.KIND } }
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
                            if ((web.url ?: "").startsWith("file:///android_asset/hub.html")) web.evaluateJavascript("window.hubReload&&hubReload()", null)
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

    private fun startRecording(base: String) {
        if (!base.startsWith("http")) return
        val set = Recorder.newSet()
        Recorder.seen = set
        android.widget.Toast.makeText(this, "Aufzeichnung läuft (30 s) – Seite bitte offen lassen, ruhig auch ein paar Unterseiten antippen", android.widget.Toast.LENGTH_LONG).show()
        openWeb(base)
        ui.postDelayed({
            Recorder.seen = null
            android.widget.Toast.makeText(this, "Aufzeichnung fertig – Bericht wird erstellt …", android.widget.Toast.LENGTH_LONG).show()
            io.execute {
                val text = runCatching { Recorder.report(base, set.toList()) }.getOrElse { "Fehler beim Erstellen: $it" }
                val name = "Schnittstelle-" + (Uri.parse(base).host ?: "geraet").replace(Regex("[^A-Za-z0-9.-]"), "_") + ".txt"
                val ok = runCatching { Recorder.file(this, name).writeText(text) }.isSuccess
                ui.post {
                    if (!ok) { android.widget.Toast.makeText(this, "Bericht konnte nicht gespeichert werden", android.widget.Toast.LENGTH_LONG).show(); return@post }
                    val u = Recorder.uri(this, name)
                    val i = Intent(Intent.ACTION_SEND).apply {
                        type = "text/plain"
                        putExtra(Intent.EXTRA_STREAM, u)
                        putExtra(Intent.EXTRA_SUBJECT, name)
                        clipData = android.content.ClipData.newRawUri(name, u)
                        addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
                    }
                    runCatching { startActivity(Intent.createChooser(i, "Bericht teilen")) }
                }
            }
        }, 30_000)
    }

    /** Weboberfläche eines anderen Geräts (z.B. ReefManager) in der App öffnen. */
    /** Hat das Gerät bei der letzten Abfrage (höchstens 2 min alt) geantwortet? */
    private fun reefFresh(url: String): Boolean = runCatching {
        val j = org.json.JSONObject(prefs.reefJson ?: return false)
        if (System.currentTimeMillis() - j.optLong("time") > 120_000) return false
        val ds = j.optJSONArray("devices") ?: return false
        (0 until ds.length()).any { ds.optJSONObject(it)?.let { d -> d.optString("url") == url && d.optBoolean("ok") } == true }
    }.getOrDefault(false)

    private fun openWeb(url: String) {
        if (reefFresh(url)) { openDevice(url); return }
        loading.visibility = View.VISIBLE
        io.execute {
            val ok = Net.probe(url, 4000)
            ui.post {
                loading.visibility = View.GONE
                if (ok) openDevice(url) else showHub("${url.removePrefix("http://")} ist gerade nicht erreichbar.")
            }
        }
    }

    @Deprecated("Activity-API")
    override fun onBackPressed() {
        if (web.visibility == View.VISIBLE) {
            if (web.canGoBack() && !(web.url ?: "").startsWith(currentBase ?: "-") && !(web.url ?: "").startsWith(netBase ?: "-")) web.goBack()
            else if ((web.url ?: "").startsWith("file:///android_asset/hub.html")) {
                web.evaluateJavascript("window.hubBack?hubBack():0") { r ->
                    @Suppress("DEPRECATION")
                    if (r != "1") super.onBackPressed()
                }
            } else {
                web.evaluateJavascript("window.backStep?backStep():0") { r ->
                    if (r != "1") showHub(null)
                }
            }
            return
        }
        if (setup.visibility == View.VISIBLE) { showHub(null); return }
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
