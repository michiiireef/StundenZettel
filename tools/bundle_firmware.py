#!/usr/bin/env python3
"""Legt die fertige Firmware in die Android-App (assets/firmware.bin + firmware.json),
damit die App den Automaten kabellos aktualisieren kann.
Aufruf: python3 tools/bundle_firmware.py <Pfad zu Frostfutter.ino.bin> [frostfutter|plankton|messgeraet <Version>]
Der Gerätetyp wird zusätzlich an der Kennung @@DEVTYPE=…@@ im Abbild geprüft."""
import json, pathlib, re, shutil, sys

root = pathlib.Path(__file__).resolve().parent.parent
src = pathlib.Path(sys.argv[1])
data = src.read_bytes()
if not data or data[0] != 0xE9:
    sys.exit("Keine ESP32-App-Firmware (erstes Byte muss 0xE9 sein, nicht die merged-Datei nehmen)")
typ = sys.argv[2] if len(sys.argv) > 2 else 'frostfutter'
m = re.search(rb'@@DEVTYPE=([a-z]{2,16})@@', data)
if not m or m.group(1).decode() != typ:
    sys.exit(f"Gerätekennung im Abbild passt nicht: erwartet {typ}, gefunden {m.group(1).decode() if m else 'keine'}")
# Messgerät: eigene Firmware, Version als drittes Argument (z.B. 1.6.0)
ver = sys.argv[3] if len(sys.argv) > 3 else re.search(r'#define FW_VERSION "([^"]+)"', (root / 'src/main.cpp').read_text(encoding='utf-8')).group(1)
assets = root / 'android/app/src/main/assets'
base = 'firmware' if typ == 'frostfutter' else f'firmware-{typ}'
shutil.copyfile(src, assets / f'{base}.bin')
(assets / f'{base}.json').write_text(json.dumps({"version": ver, "size": len(data), "type": typ}), encoding='utf-8')
name = {'frostfutter': 'Frostfutter', 'messgeraet': 'Messgeraet'}.get(typ, typ.capitalize())
dst = root / f'{name}-Firmware-{ver}.bin'
if src.resolve() != dst.resolve(): shutil.copyfile(src, dst)
print(f"{name}-Firmware {ver} ({len(data)} Bytes) in die App gelegt")
if typ in ('frostfutter', 'plankton'):
    # Seite für den Schnellstart in der App; passt sie noch nicht zu beiden Firmwares, alte nicht weiterverwenden
    import subprocess
    if subprocess.run([sys.executable, str(root / 'tools/make_feeder.py')]).returncode:
        for f in ('feeder.html', 'feeder.json'): (assets / f).unlink(missing_ok=True)
        print('Hinweis: erst beide Firmwares einlegen, dann entsteht feeder.html')
