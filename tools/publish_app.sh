#!/bin/bash
# Macht Frostfutter-App.apk als App-Update bekannt: schreibt app-update.json (Version aus build.gradle.kts).
# Danach committen und pushen; die App findet das Update beim Start (oder ☰ → „Nach App-Update suchen“).
# Aufruf: tools/publish_app.sh "Was ist neu"
set -e
cd "$(dirname "$0")/.."
CODE=$(grep -oP 'versionCode = \K\d+' android/app/build.gradle.kts)
NAME=$(grep -oP 'versionName = "\K[^"]+' android/app/build.gradle.kts)
[ -f Frostfutter-App.apk ] || { echo "Frostfutter-App.apk fehlt"; exit 1; }
python3 - "$CODE" "$NAME" "${1:-App $NAME}" <<'PY'
import json, os, sys
code, name, notes = int(sys.argv[1]), sys.argv[2], sys.argv[3]
json.dump({'code': code, 'name': name, 'notes': notes, 'apk': 'Frostfutter-App.apk', 'size': os.path.getsize('Frostfutter-App.apk')},
          open('app-update.json', 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
print('app-update.json:', name, '(', code, ')')
PY
