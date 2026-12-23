#!/bin/bash
# Veröffentlicht Frostfutter-App.apk als GitHub-Release "app-<versionCode>".
# Die App findet es beim Start (oder ☰ → „Nach App-Update suchen“) und bietet es zum Installieren an.
# Aufruf: tools/release_app.sh "Was ist neu (optional)"
set -e
cd "$(dirname "$0")/.."
REPO=michiiireef/Multi-Display-mate
CODE=$(grep -oP 'versionCode = \K\d+' android/app/build.gradle.kts)
NAME=$(grep -oP 'versionName = "\K[^"]+' android/app/build.gradle.kts)
TAG=app-$CODE
NOTES=${1:-"App $NAME"}
[ -f Frostfutter-App.apk ] || { echo "Frostfutter-App.apk fehlt"; exit 1; }
if gh api repos/$REPO/releases/tags/$TAG >/dev/null 2>&1; then echo "Release $TAG gibt es schon – erst versionCode erhöhen"; exit 1; fi
BR=$(gh api repos/$REPO --jq .default_branch)
ID=$(gh api repos/$REPO/releases -f tag_name=$TAG -f target_commitish=$BR -f name="App $NAME" -f body="$NOTES" --jq .id)
gh api -X POST "https://uploads.github.com/repos/$REPO/releases/$ID/assets?name=Frostfutter-App-$NAME.apk" \
  -H "Content-Type: application/vnd.android.package-archive" --input Frostfutter-App.apk --jq .browser_download_url
echo "Release $TAG veröffentlicht"
