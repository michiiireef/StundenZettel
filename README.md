# Frostfutter-Automat (ESP32)

Firmware für einen Frostfutter-Dosierautomaten mit Weboberfläche. Die Oberfläche läuft direkt auf dem ESP32 und lässt sich auf dem Handy wie eine App auf den Startbildschirm legen.

## Funktionen

- **Dosierpumpe** an einer H-Brücke: vorwärts und rückwärts, **beide Richtungen getrennt kalibrierbar** (ml/s)
- **Rührer** an einer H-Brücke: Geschwindigkeit per **PWM**, **beide Drehrichtungen** oder wechselnd, **unabhängig von der Pumpe** (manuell, Dauerbetrieb, Intervall)
- **Rühren vor jeder Dosierung**: Dauer (s), Geschwindigkeit und Richtung einstellbar, optional Pause danach und Weiterrühren während des Pumpens
- **Zeitplan** mit bis zu 8 Fütterungen (Uhrzeit, Menge, Wochentage), Uhrzeit per NTP
- **Füllstand** des Futterbehälters wird mitgerechnet, mit Warnung bei wenig Vorrat
- **Rücksaugen** nach dem Dosieren (Schlauch wird geleert). Diese Menge wird bei der nächsten Dosierung automatisch wieder vorgepumpt.
- **NTC-Fühler** (bis zu 3): R25, B-Wert, **Festwiderstand**, Schaltungsart, Offset. Kalibrierung über einen Punkt (Offset) oder zwei Punkte (B-Wert und R25 werden berechnet). Alarmgrenzen einstellbar.
- **Kühlung mit Peltier-Element** für den Futterbecher: Solltemperatur (z.B. −1 °C), Hysterese, Leistung per PWM geregelt oder Ein/Aus über ein Relais, Abschaltung bei Übertemperatur der heißen Seite
- **Lüfter der heißen Seite** mit einstellbarer Lüfterkurve (z.B. 40 °C → 30 %, 70 °C → 100 %), Mindestdrehzahl während der Kühlung, Anlaufhilfe, Lüfter-Test
- **2× WS2812B 8×8 Panels** (128 LEDs) an **GPIO 23**: Farbe, Regenbogen, Atmen, Statusanzeige, Temperaturfarbe, Fortschrittsbalken beim Dosieren, Alarm-Blinken, Zeitsteuerung, LED-Test
- **Alle GPIOs frei einstellbar**, mit Warnung bei doppelt belegten Pins und Boot-Pins
- Optionaler **Taster**: drücken = Standardmenge dosieren bzw. Abbruch
- WLAN-Setup über einen eigenen Access-Point, **Firmware-Update (OTA)** über den Browser, Export und Import der Einstellungen

## Installation

1. [VS Code](https://code.visualstudio.com/) mit der Erweiterung **PlatformIO** installieren.
2. Diesen Ordner öffnen, den ESP32 per USB anschließen.
3. **Upload** (Pfeil unten in der Statusleiste) oder `pio run -t upload`.
4. Beim ersten Start öffnet der ESP32 das WLAN **„Frostfutter-XXXX“** (Passwort `frostfutter`). Damit verbinden und im Browser **http://192.168.4.1** öffnen.
5. Unter **System → WLAN** dein WLAN eintragen, speichern und neu starten.
6. Danach erreichst du die Oberfläche unter **http://frostfutter.local** oder unter der IP-Adresse (steht im seriellen Monitor bzw. im Router).

**Arduino IDE:** Ordner `Frostfutter` aus `Frostfutter-ArduinoIDE.zip` öffnen. Board „ESP32 Dev Module“, Partition Scheme „Minimal SPIFFS (1.9MB APP with OTA)“. Bibliotheken über den Bibliotheksverwalter: **ArduinoJson** (Benoit Blanchon), **Adafruit NeoPixel**, **ESP Async WebServer** und **Async TCP** (beide ESP32Async), **NimBLE-Arduino** (h2zero). Getestet: Kompilieren mit ESP32-Core 3.3.4 und 4.0.0.

**Als App auf dem Handy:** Seite öffnen, dann im Browsermenü „Zum Startbildschirm hinzufügen“ wählen.

## Platine Frostfutter CTRL v2.2 – Pinbelegung (Standard)

Die Signale gehen mit 3,3-V-Pegel vom ESP32 auf die Stiftleiste J10. Alle Pins kannst du unter **GPIO** in der Oberfläche ändern.

| J10 | Signal | Funktion | ESP32 GPIO |
|---|---|---|---|
| 1 | S_PELT | Peltier über TC4420 (U1) → IRLZ44N (Q1), PWM 20 kHz | **16** |
| 2 | S_FAN | Lüfter-PWM 4-Pin (blau), 25 kHz | **17** |
| 3 | S_LED | Ausgang L+/L− über Q3 (dimmbar) | **4** |
| 4 / 5 | S_P1 / S_P2 | Dosierpumpe (Kamoer NKP) über L293D | **18 / 19** |
| 6 / 7 | S_R1 / S_R2 | Rührmotor N20 über L293D | **25 / 26** |
| 8 | NTC1 | Kältekammer | **34** |
| 9 | NTC2 | Kühlkörper Warmseite | **35** |
| J3 | DIN | WS2812-Panels (über R12 330 Ω) | **23** |

- Beim L293D liegen die EN-Pins fest auf 5 V. Unter **GPIO** steht EN deshalb auf „nicht verwendet“. Die PWM läuft mit 2 kHz direkt auf die IN-Pins.
- NTC: 3,3 V – NTC – GPIO – 10 kΩ – GND. Das ist in der Oberfläche **Schaltung B**, die Standardeinstellung. NTC-Nennwert (R25) und Festwiderstand stellst du getrennt ein, beide 10000. Die ADC-Dämpfung steht fest auf 11 dB. Minustemperaturen werden normal angezeigt. Ein Fehler erscheint als „Fühlerfehler“, nie als Messwert −1.
- Der Tacho (grünes Kabel) ist optional. Schließt du ihn an einen freien GPIO mit 10-kΩ-Pull-up auf 3,3 V an, prüft die Firmware die echte Drehzahl, bevor das Peltier läuft.
- Empfehlung: 10 kΩ Pull-down von S_PELT nach GND (falls nicht vorhanden). Dann bleibt das Peltier beim Booten sicher aus, solange der ESP32-Pin noch nicht angesteuert ist.

### H-Brücke L293D (allgemein, ohne CTRL-Platine)

| L293D-Pin | Anschluss |
|---|---|
| 1 (EN1,2) | GPIO 27 (Rührer PWM) |
| 2 (1A) / 7 (2A) | GPIO 25 / 26 (Rührer IN1/IN2) |
| 3 / 6 (1Y/2Y) | Rührmotor |
| 9 (EN3,4) | GPIO 13 (Pumpe PWM) |
| 10 (3A) / 15 (4A) | GPIO 18 / 19 (Pumpe IN1/IN2) |
| 11 / 14 (3Y/4Y) | Pumpenmotor |
| 16 (VCC1) | 5 V (Logik) |
| 8 (VCC2) | Motorspannung (4,5–36 V) |
| 4, 5, 12, 13 | GND (zusammen mit ESP32-GND) |

PWM-Frequenz 1–5 kHz (Standard 2 kHz). Max. 600 mA pro Motor. Der L293D verliert ca. 1,5–3 V, Motorspannung ggf. etwas höher wählen.

### Andere H-Brücken

- **EN leer lassen**: Die PWM liegt dann direkt auf IN1/IN2. Das gilt für DRV8833, MX1508, BTS7960 (R_EN und L_EN fest auf 3,3 V) und für L298N mit gestecktem ENA/ENB-Jumper.
- **EN belegen**: IN1/IN2 bestimmen die Richtung, EN die Geschwindigkeit. Das gilt für TB6612FNG (PWMA/PWMB) und für L298N ohne Jumper.
- GND von ESP32, H-Brücke und Motornetzteil verbinden.

### NTC

```
A (Standard):  3,3V ─ Festwiderstand ─┬─ GPIO        B:  3,3V ─ NTC ─┬─ GPIO
                                      └─ NTC ─ GND                   └─ Festwiderstand ─ GND
```

Für Messungen im Gefrierbereich mit einem 10k-NTC liefert ein Festwiderstand von 22k–33k mehr Auflösung. Den Wert, den du einsetzt, trägst du in der Oberfläche ein. Ein 100-nF-Kondensator vom GPIO nach GND reduziert Rauschen.

### LEDs

- 128 LEDs ziehen bei vollem Weiß bis zu ca. **7,7 A**. Netzteil entsprechend wählen oder die Helligkeit begrenzen (Standard 40/255).
- Einen 330-Ω-Widerstand in die Datenleitung setzen und einen 1000-µF-Elko an die 5-V-Versorgung der Panels.
- 3,3-V-Daten funktionieren meistens. Falls nicht, einen Pegelwandler einsetzen (z.B. 74AHCT125).

## Kühlung (Peltier) und Lüfter

- **Regelziel:** 0 °C in der Kältekammer (NTC 1). Standard ist eine **PID-Regelung mit Teillast-PWM** (Kp 30 %/K, Ki 0,05 %/K·s). Alternativ gibt es PWM proportional oder **Ein/Aus mit Hysterese**. Dort gilt eine Mindestzeit von 60 s je Schaltzustand, mit Hysterese 2 K schaltet das Peltier über +1 °C ein und unter −1 °C aus.
- **Sicherheit:**
  - Das Peltier läuft nur bei laufendem Lüfter. Ohne Tacho heißt das: Der Lüfter ist angesteuert. Mit Tacho wird geprüft, dass die Drehzahl über der Mindestdrehzahl liegt.
  - Bei einer Warmseite über 60 °C (NTC 2) oder einem Fühlerfehler schaltet das Peltier ab und der Lüfter läuft auf 100 %. Das Peltier geht wieder an, wenn die Warmseite 10 K abgekühlt ist.
- **Lüfter (4-Pin, 25 kHz):** Dauerbetrieb mit einer Grunddrehzahl von 60 %. Darüber gilt die Lüfterkurve nach der Temperatur der Warmseite (Standard 40 °C → 70 %, 50 °C → 85 %, 60 °C → 100 %). Während der Kühlung läuft er mindestens mit 60 %.
- **Nie ohne Lüfter:** Ein Peltier ohne Kühlung der Warmseite überhitzt in Sekunden.

## Pumpe kalibrieren

1. Schlauch mit „Pumpe manuell“ füllen.
2. **Pumpe → Kalibrierung vorwärts**: Laufzeit eingeben (z.B. 30 s) und den Kalibrierlauf starten.
3. Die gepumpte Menge messen (Waage: 1 g ≈ 1 ml), eintragen und speichern.
4. Für das Rücksaugen genauso **rückwärts** kalibrieren.

Die Kalibrierung gilt für die eingestellte Pumpengeschwindigkeit. Wenn du die Geschwindigkeit änderst, musst du neu kalibrieren.

## HTTP-API

- `GET /api/status`: aktueller Zustand
- `GET /api/config` / `POST /api/config`: Einstellungen (Teil-Updates möglich)
- `POST /api/cmd`: Befehle, z.B. `{"cmd":"dose","ml":2}`, `{"cmd":"stir","speed":60,"dir":1,"sec":10}`, `{"cmd":"pump","dir":0,"sec":5}`, `{"cmd":"abort"}`

## Ohne ESP32 testen (Demo)

`demo.html` mit einem Doppelklick im Browser öffnen. Die Oberfläche läuft dann mit einem simulierten ESP32. Nach Änderungen an `src/web_ui.h` erzeugst du die Demo neu mit `python3 tools/make_demo.py`.

## Firmware-Update ohne Kabel

- **Mit der App (am einfachsten):** Die App enthält immer die passende Firmware. Ist sie neuer als die auf dem Automaten, fragt die App nach dem Verbinden „Firmware-Update“ → *Installieren*. Jederzeit auch unter **System → Firmware-Update → Aus der App installieren**.
- **Mit Datei:** `Frostfutter-Firmware-x.y.z.bin` (oder aus der Arduino IDE *Sketch → Kompilierte Binärdatei exportieren* → `Frostfutter.ino.bin`, nicht die „merged“-Datei) unter **System → Firmware-Update** hochladen.
- Einstellungen und Kalibrierungen bleiben erhalten. Schlägt die Übertragung fehl, läuft die alte Firmware weiter.
- Für Entwickler: neue Firmware in die App legen mit `python3 tools/bundle_firmware.py <Frostfutter.ino.bin>`, danach APK bauen.

## Bluetooth

Nach dem Einschalten ist Bluetooth (BLE) kurz an, damit die Android-App den Automaten findet und das WLAN einrichten kann („Über Bluetooth einrichten“):

- **mit WLAN-Verbindung:** aus 10 s nachdem das WLAN verbunden ist
- **ohne WLAN:** aus 60 s nach dem Start
- **App verbunden oder WLAN-Test läuft:** wartet, höchstens 5 min nach dem Start

Danach wird Bluetooth komplett abgeschaltet und sein Speicher freigegeben, damit WLAN und Webserver stabil laufen. Zeiten und Ein/Aus unter **System → Bluetooth**. Neue WLAN-Daten werden erst getestet und nur bei Erfolg gespeichert; das Senden erfordert das Setup-Passwort (Standard `frostfutter`).

## Android-App

`Frostfutter-App.apk` aufs Handy kopieren und öffnen (einmalig „Installation aus unbekannten Quellen“ erlauben). Ab Android 8.

- **Gerät finden:** Die App sucht den Automaten automatisch im WLAN (mDNS). Alternativ IP-Adresse von Hand eingeben. Das zuletzt benutzte Gerät wird beim nächsten Start direkt geöffnet.
- **Ersteinrichtung:** Handy mit dem WLAN „Frostfutter-XXXX“ verbinden, in der App „Ersteinrichtung über Setup-WLAN“ tippen.
- **Benachrichtigungen:** Schalter in der App. Etwa alle 15 Minuten (nur im WLAN) wird geprüft auf Temperaturalarm, Fühlerfehler, Kühlungsstörung, wenig Futter und „Gerät nicht erreichbar“.
- **Widget:** Startbildschirm lange drücken → Widgets → Frostfutter. Beim Hinzufügen (und später über „Widget anpassen“ in der App oder durch langes Drücken auf das Widget) wählst du per Häkchen, was angezeigt wird: Phase mit Fortschritt, Futtervorrat, Fühler 1 und 2, Kühlleistung, Lüfter, nächste/letzte Fütterung, heute gefüttert, Anzahl Fütterungen, Uhrzeit, Knopf „Jetzt füttern“ (mit Mengen-Rückfrage), dazu ein eigener Titel. Antippen öffnet die App, ↻ aktualisiert. Aktualisiert sich etwa alle 15 min, während einer Dosierung alle 15–60 s und beim Verlassen der App. Statuspunkt: grün = ok, blau = läuft, orange = Vorrat niedrig, rot = Alarm, grau = nicht erreichbar.
- **Demo:** funktioniert ohne Gerät.
- **Zurück-Taste:** schließt das Mehr-Menü, springt zur Übersicht und von dort zur Geräteauswahl.

Selbst bauen: Ordner `android/` in Android Studio öffnen, oder `cd android && ./gradlew assembleRelease` (Android-SDK nötig). Die Oberfläche kommt immer vom ESP32, die App muss bei Firmware-Änderungen also nicht neu gebaut werden.

## ReefManager- und andere Geräte in der App

Auf dem Startbildschirm der App gibt es „Meine Geräte“. Mit „+ Hinzufügen“ trägst du Name und IP-Adresse ein (z.B. ReefManager, MultiMate, FlowManager, LED-Firmware). Geräte mit Weboberfläche, die die WLAN-Suche findet, erscheinen unter der Suche und lassen sich antippen und speichern. Antippen öffnet die Weboberfläche des Geräts in der App, lange drücken = bearbeiten/entfernen.
Bei MultiMate (z.B. KH-Messgerät) und ReefManager liest die App außerdem die Messwerte über die lokale Geräte-API (`/api/kh/status`, `/api/po4/status`, `/api/temperature/status`, `/api/ph/live`, `/api/containers`; dieselben Adressen nutzt die Home-Assistant-Karte „reefmanager-diy-card“) und zeigt sie in der Geräteliste, in der Übersicht unter „Weitere Geräte“ und auf Wunsch im Widget. Die LED-Firmware hat dafür keine bekannte Schnittstelle, sie wird nur als Weboberfläche angeboten.

## Notfall-Alarm

Unter Temperatur → „Notfall-Alarm“: Notfall, wenn die Kältekammer die eingestellte Temperatur erreicht, die Warmseite überhitzt, ein Fühler ausfällt, das Peltier gesperrt ist (Lüfter steht) oder es lange auf Volllast läuft, ohne dass die Kammer kalt wird. Dann: rotes Banner mit Sirene in App/Weboberfläche, Benachrichtigung mit Alarmton (Kanal „Notfall“) und optional ein aktiver Summer an einem freien GPIO (GPIO-Tabelle, „Summer Notfall“).
