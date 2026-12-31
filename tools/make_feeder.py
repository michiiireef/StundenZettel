#!/usr/bin/env python3
"""Legt die Weboberfläche der Futterautomaten in die App (assets/feeder.html), damit sie dort ohne Warten auf den
ESP32 aufgeht. Die App nimmt sie nur für Geräte mit genau der Firmware-Version aus feeder.json.
Wird von bundle_firmware.py aufgerufen; prüft, dass die Seite wirklich in der mitgelieferten Firmware steckt."""
import gzip, json, pathlib, sys
root = pathlib.Path(__file__).resolve().parent.parent
assets = root / 'android/app/src/main/assets'
src = (root / 'src/web_ui.h').read_text(encoding='utf-8')
html = src.split('static const char INDEX_HTML[] = R"HTML(')[1].split(')HTML"')[0]
gz = gzip.compress(html.encode('utf-8'), compresslevel=9, mtime=0)
vers = {json.loads((assets / f).read_text())['version'] for f in ('firmware.json', 'firmware-plankton.json')}
if len(vers) != 1 or any(gz not in (assets / f).read_bytes() for f in ('firmware.bin', 'firmware-plankton.bin')):
    sys.exit('feeder.html: Seite aus src/web_ui.h passt nicht zu beiden mitgelieferten Firmwares, nicht erzeugt')
icons = [m.split(')SVG"')[0] for m in src.split('R"SVG(')[1:3]]
(assets / 'feeder.html').write_text(html, encoding='utf-8')
(assets / 'feeder.json').write_text(json.dumps({'fw': vers.pop()}), encoding='utf-8')
(assets / 'icon-frostfutter.svg').write_text(icons[0], encoding='utf-8')
(assets / 'icon-plankton.svg').write_text(icons[1], encoding='utf-8')
(assets / 'feeder-shim.js').write_text((root / 'tools/feeder_shim.js').read_text(encoding='utf-8'), encoding='utf-8')
print('feeder.html geschrieben')
