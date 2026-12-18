#!/usr/bin/env python3
"""Legt die fertige Firmware in die Android-App (assets/firmware.bin + firmware.json),
damit die App den Automaten kabellos aktualisieren kann.
Aufruf: python3 tools/bundle_firmware.py <Pfad zu Frostfutter.ino.bin bzw. firmware.bin>"""
import json, pathlib, re, shutil, sys

root = pathlib.Path(__file__).resolve().parent.parent
src = pathlib.Path(sys.argv[1])
data = src.read_bytes()
if not data or data[0] != 0xE9:
    sys.exit("Keine ESP32-App-Firmware (erstes Byte muss 0xE9 sein, nicht die merged-Datei nehmen)")
ver = re.search(r'#define FW_VERSION "([^"]+)"', (root / 'src/main.cpp').read_text(encoding='utf-8')).group(1)
assets = root / 'android/app/src/main/assets'
shutil.copyfile(src, assets / 'firmware.bin')
(assets / 'firmware.json').write_text(json.dumps({"version": ver, "size": len(data)}), encoding='utf-8')
shutil.copyfile(src, root / f'Frostfutter-Firmware-{ver}.bin')
print(f"Firmware {ver} ({len(data)} Bytes) in die App gelegt")
