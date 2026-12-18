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
    private lateinit var bleSetup: BleSetup

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)
        window.statusBarColor = Color.parseColor("#020D16")
        window.navigationBarColor = Color.parseColor("#020D16")
        prefs = Prefs(this)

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
        if (saved != null) {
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
            fun fwVersion(): String = Firmware.bundledVersion(this@MainActivity)

            @android.webkit.JavascriptInterface
            fun fwInstall() {
                ui.post { offerFirmware(force = true) }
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
            val bundled = Firmware.bundledVersion(this)
            ui.post {
                if (s == null || currentBase != base) return@post
                if (force || Firmware.newer(bundled, fw)) {
                    Firmware.install(this, base, fw, busy) {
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
            val ok = Net.status(url, 4000, net) != null
            ui.post {
                loading.visibility = View.GONE
                if (ok) {
                    if (remember) prefs.url = url
                    openDevice(url)
                } else {
                    if (ap) Net.bindToWifi(this, false)
                    showSetup(
                        if (ap) "Setup-WLAN nicht erreichbar. Verbinde das Handy zuerst in den WLAN-Einstellungen mit „Frostfutter-XXXX“ (Passwort frostfutter). Android fragt evtl., ob du ohne Internet verbunden bleiben willst – „Ja“ wählen."
                        else "Unter $url antwortet kein Frostfutter-Automat."
                    )
                }
            }
        }
    }

    private fun openDevice(url: String) {
        stopSearch()
        currentBase = url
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
    }

    private fun restartSearch() {
        stopSearch()
        found.clear()
        devices.removeAllViews()
        searching.visibility = View.VISIBLE
        searchText.text = "Suche Automaten im WLAN …"
        val d = Discovery(this) { name, url ->
            ui.post { addDevice(name, url) }
        }
        discovery = d
        d.start()
        ui.postDelayed({
            if (discovery === d) {
                searching.visibility = View.GONE
                searchText.text = if (found.isEmpty())
                    "Kein Automat gefunden. Gleiches WLAN? Sonst Adresse unten eingeben."
                else "${found.size} gefunden"
            }
        }, 12000)
    }

    private fun stopSearch() {
        discovery?.stop()
        discovery = null
    }

    private fun addDevice(name: String, url: String) {
        if (discovery == null || !found.add(url)) return
        val b = Button(this, null, 0, 0).apply {
            text = "🐟  $name\n$url"
            isAllCaps = false
            setTextColor(Color.WHITE)
            textSize = 16f
            gravity = android.view.Gravity.START or android.view.Gravity.CENTER_VERTICAL
            setBackgroundResource(R.drawable.bg_button_primary)
            val p = (14 * resources.displayMetrics.density).toInt()
            setPadding(p, p, p, p)
            layoutParams = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply { bottomMargin = p / 2 }
            setOnClickListener {
                prefs.url = url
                Net.bindToWifi(this@MainActivity, false)
                openDevice(url)
            }
        }
        devices.addView(b)
        searchText.text = "${found.size} gefunden – antippen zum Verbinden"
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
