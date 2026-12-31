#!/usr/bin/env python3
"""Trägt eine Firmware in firmware.json ein, damit die App sie online findet (☰ → „Nach neuer Firmware suchen“).
Aufruf: python3 tools/publish_firmware.py <Datei.bin> <frostfutter|plankton|messgeraet> <Version>
Die .bin wird als <Name>-Firmware-<Version>.bin ins Hauptverzeichnis gelegt; danach firmware.json und die .bin committen und pushen.
Geprüft: erstes Byte 0xE9 (App-Abbild, nicht merged) und die Kennung @@DEVTYPE=<typ>@@."""
import hashlib, json, pathlib, re, shutil, sys

root = pathlib.Path(__file__).resolve().parent.parent
src, typ, ver = pathlib.Path(sys.argv[1]), sys.argv[2], sys.argv[3]
data = src.read_bytes()
if not data or data[0] != 0xE9:
    sys.exit('Keine ESP32-App-Firmware (erstes Byte muss 0xE9 sein, nicht die merged-Datei nehmen)')
m = re.search(rb'@@DEVTYPE=([a-z]{2,16})@@', data)
if not m or m.group(1).decode() != typ:
    sys.exit(f'Gerätekennung passt nicht: erwartet {typ}, gefunden {m.group(1).decode() if m else "keine"}')
name = {'frostfutter': 'Frostfutter', 'messgeraet': 'Messgeraet', 'plankton': 'Plankton'}[typ] + f'-Firmware-{ver}.bin'
dst = root / name
if src.resolve() != dst.resolve():
    shutil.copyfile(src, dst)
p = root / 'firmware.json'
idx = json.loads(p.read_text(encoding='utf-8')) if p.exists() else {}
idx[typ] = {'version': ver, 'file': name, 'size': len(data), 'sha256': hashlib.sha256(data).hexdigest()}
p.write_text(json.dumps(idx, ensure_ascii=False, indent=1) + '\n', encoding='utf-8')
print(f'{name}: {len(data)} Bytes, SHA-256 {idx[typ]["sha256"]} in firmware.json eingetragen')
