#!/usr/bin/env python3
"""Packt die Weboberfläche (INDEX_HTML aus src/web_ui.h) mit gzip in src/web_ui_gz.h.
Der ESP32 schickt dann ~5x weniger Daten, und der Browser/die App kann sie per ETag
zwischenspeichern. Nach jeder Änderung an src/web_ui.h ausführen (make_demo.py ruft es mit auf)."""
import gzip, hashlib, pathlib
root = pathlib.Path(__file__).resolve().parent.parent
src = (root / 'src' / 'web_ui.h').read_text(encoding='utf-8')
html = src.split('static const char INDEX_HTML[] = R"HTML(')[1].split(')HTML"')[0].encode('utf-8')
gz = gzip.compress(html, compresslevel=9, mtime=0)
etag = hashlib.sha1(html).hexdigest()[:12]
rows = [', '.join(f'0x{b:02x}' for b in gz[i:i + 24]) for i in range(0, len(gz), 24)]
out = ('#pragma once\n// AUTOMATISCH ERZEUGT von tools/make_web_gz.py aus src/web_ui.h – nicht von Hand ändern.\n'
       f'// Original {len(html)} Bytes, gzip {len(gz)} Bytes\n#include <stdint.h>\n'
       f'static const char INDEX_ETAG[] = "\\"{etag}\\"";\n'
       f'static const uint8_t INDEX_HTML_GZ[{len(gz)}] = {{\n' + ',\n'.join(rows) + '\n};\n')
p = root / 'src' / 'web_ui_gz.h'
if not p.exists() or p.read_text(encoding='utf-8') != out:
    p.write_text(out, encoding='utf-8')
print(f'web_ui_gz.h: {len(html)} -> {len(gz)} Bytes, ETag {etag}')
