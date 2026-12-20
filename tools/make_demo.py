#!/usr/bin/env python3
"""Erzeugt demo.html: die Weboberfläche mit simuliertem ESP32 (ohne Hardware testbar)."""
import base64, pathlib
root = pathlib.Path(__file__).resolve().parent.parent
src = (root / 'src' / 'web_ui.h').read_text(encoding='utf-8')
html = src.split('R"HTML(')[1].split(')HTML"')[0]
icon = src.split('R"SVG(')[1].split(')SVG"')[0]
icon_pl = src.split('R"SVG(')[2].split(')SVG"')[0]
icon_pl_uri = 'data:image/svg+xml;base64,' + base64.b64encode(icon_pl.encode()).decode()
icon_uri = 'data:image/svg+xml;base64,' + base64.b64encode(icon.encode()).decode()
html = html.replace('src="/icon.svg"', f'src="{icon_uri}"').replace('href="/icon.svg"', f'href="{icon_uri}"')
html = html.replace('<link rel="manifest" href="/manifest.json">\n', '')
html = html.replace('<title>Frostfutter-Automat</title>',
  '<title>Frostfutter-Automat Demo</title>\n<meta name="claude:search" content="Interaktive Demo der Steuer-App für einen Frostfutter-Dosierautomaten im dunklen Aquarium-Look. Man kann füttern, Rührer und Dosierpumpe steuern, die Pumpe kalibrieren, NTC-Temperaturfühler einstellen und LEDs sowie GPIOs konfigurieren. Alle Werte kommen von einem simulierten ESP32.">')
sim = (root / 'tools' / 'demo_sim.js').read_text(encoding='utf-8')
html = html.replace('<script>\nconst $=', '<script>\n' + sim + '\nwindow.DEMO_ICONS={frostfutter:"' + icon_uri + '",plankton:"' + icon_pl_uri + '"};\n</script>\n<script>\nconst $=', 1)
html = html.replace('<main>', '<main>\n<div class="info" style="text-align:center">Demo-Modus – alle Werte sind simuliert, kein ESP32 verbunden.<br>Gerät: <button class="b" style="padding:4px 10px;margin:4px" onclick="demoSetType(\'frostfutter\')">Frostfutter</button><button class="b" style="padding:4px 10px;margin:4px" onclick="demoSetType(\'plankton\')">Plankton</button></div>', 1)
(root / 'demo.html').write_text(html, encoding='utf-8')
assets = root / 'android' / 'app' / 'src' / 'main' / 'assets'
if assets.parent.is_dir():
    assets.mkdir(exist_ok=True)
    (assets / 'demo.html').write_text(html, encoding='utf-8')
print('demo.html geschrieben,', len(html), 'Bytes')
# gepackte Weboberfläche für die Firmware mit aktualisieren
import runpy
runpy.run_path(str(root / 'tools' / 'make_web_gz.py'))
