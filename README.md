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

**Als App auf dem Handy:** Seite öffnen, dann im Browsermenü „Zum Startbildschirm hinzufügen“ wählen.

## Standard-Pinbelegung (ESP32 DevKit)

Alle Pins kannst du unter **GPIO** in der Oberfläche ändern.

| Funktion | GPIO |
|---|---|
| WS2812B DIN (2 Panels in Reihe) | **23** |
| Rührer IN1 / IN2 / EN | 25 / 26 / 27 |
| Pumpe IN1 / IN2 / EN | 18 / 19 / 13 |
| NTC 1 / NTC 2 / NTC 3 | 34 / 35 / 32 (nur ADC1-Pins 32–39!) |
| Peltier (MOSFET-Gate oder Relais) | 16 |
| Lüfter PWM | 17 |
| Taster | – |

### H-Brücke L293D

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

- **NTC 1** sitzt am Futterbecher, **NTC 2** am Kühlkörper der heißen Seite. Die Zuordnung kannst du in der Oberfläche ändern.
- **Peltier per PWM:** Einen Logic-Level-N-MOSFET verwenden, z.B. IRLZ44N oder IRLB8721. Gate über 100 Ω an GPIO 16, 10 kΩ vom Gate nach GND. Drain an den Minuspol des Peltiers, Source an GND, Pluspol des Peltiers an 12 V. Eine Freilaufdiode über das Peltier setzen. Für die PWM-Frequenz eignen sich etwa 1 kHz.
- **Peltier per Relais:** Unter **Ansteuerung** „Ein/Aus (Relais)“ wählen. Die Hysterese verhindert ständiges Klicken.
- **Lüfter:** Bei einem 4-Pin-PC-Lüfter geht der PWM-Pin (blau) direkt an GPIO 17, die Frequenz ist 25 kHz und die Versorgung 12 V. Einen 2- oder 3-Pin-Lüfter steuerst du über einen Logic-Level-MOSFET mit Freilaufdiode.
- **Schutz:** Wird die heiße Seite heißer als der eingestellte Wert (Standard 75 °C) oder fällt ihr Fühler aus, schaltet das Peltier ab und der Lüfter läuft auf 100 %.
- **Nie ohne Lüfter:** Ein Peltier ohne Kühlung der heißen Seite überhitzt in Sekunden.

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
