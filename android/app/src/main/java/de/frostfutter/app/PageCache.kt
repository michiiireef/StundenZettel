package de.frostfutter.app

import android.content.Context
import java.io.File

/** Weboberfläche eines Automaten für unterwegs speichern (die Seite selbst geht nicht über die Cloud). */
object PageCache {
    private fun file(ctx: Context, base: String) = File(ctx.filesDir, "page-" + base.hashCode().toUInt().toString(16) + ".html")

    fun save(ctx: Context, base: String, html: String) = runCatching { file(ctx, base).writeText(html) }

    fun load(ctx: Context, base: String): String? = file(ctx, base).takeIf { it.exists() }?.readText()

    /**
     * Unterwegs: fetch() mit Inhalt schickt diesen zusätzlich als Kopfzeile, weil die App den Inhalt
     * einer POST-Anfrage sonst nicht sieht. Dazu ein kleiner Hinweis "über Cloud".
     */
    private const val SHIM = "<script>(function(){var F=window.fetch;window.fetch=function(u,o){o=Object.assign({},o||{});" +
        "if(typeof o.body==='string'){var h=new Headers(o.headers||{});h.set('X-RF-Body',btoa(unescape(encodeURIComponent(o.body))));" +
        "h.set('X-RF-Method',(o.method||'POST').toUpperCase());o.headers=h}return F.call(this,u,o)};window.RF_REMOTE=1;" +
        "document.addEventListener('DOMContentLoaded',function(){var d=document.createElement('div');d.textContent='\u2601 \u00fcber Cloud';" +
        "d.style.cssText='position:fixed;left:50%;bottom:6px;transform:translateX(-50%);z-index:99999;font:600 11px sans-serif;color:#cfe9ff;background:rgba(0,40,70,.75);padding:3px 10px;border-radius:10px;pointer-events:none';" +
        "document.body.appendChild(d)})})()</script>"

    fun withShim(html: String): String {
        val i = html.indexOf("<head", ignoreCase = true).let { if (it >= 0) html.indexOf('>', it) + 1 else 0 }
        return html.substring(0, i) + SHIM + html.substring(i)
    }
}
