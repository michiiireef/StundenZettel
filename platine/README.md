# Reef Analyser – Platinen (nur THT, 70 × 100 mm, stapelbar)

Zwei Platinen, beide 70 × 100 mm, 2 Lagen, Massefläche oben und unten.
Befestigung: 4 × M3, Lochabstand 61 mm (quer) × 62,5 mm (längs), längs mittig (18,75 mm von vorn/hinten).
Bestellen: die `*_Gerber.zip` direkt bei JLCPCB, Aisler o.ä. hochladen (1,6 mm, HASL, 1 oz reicht).

## Steuerplatine
- ESP32 DevKit V1 (30 Pin) gesteckt, USB zeigt zur Hinterkante.
- 12 V über JST-XH 2-pol. (**Pin 1 = GND, Pin 2 = +12 V**, Aufdruck „GND 12V“), PTC 3 A, Verpolschutz 1N5822, Wandler TSR 2-2450 (5 V).
- Rührer: IRLZ44N an GPIO 27 (PWM), Freilaufdiode 1N5819, JST-XH 2-pol.
- Summer an GPIO 13 über BC337.
- LEDs: **eine** Datenleitung an GPIO 2 → 74AHCT125 (3,3 V → 5 V) → 330 Ω → JST-XH 3-pol. (5V, GND, DIN).
  Zweites Panel: DOUT von Panel 1 an DIN von Panel 2. Welche LEDs bei KH/Ca/Mg leuchten, stellt die App ein (Firmware ab 1.13.0).
- ADS1115-Modul auf Buchsenleiste (ADDR auf GND = 0x48). pH-Platine an JST-XH 3-pol. (V, GND, Po → A0).
  Jumper JP1 wählt die Versorgung der pH-Platine: 3,3 V oder 5 V. **Das Signal Po darf 3,3 V nicht überschreiten.**
- Farbsensor AS7343: JST-XH 4-pol. (3V3, GND, SDA, SCL), I²C-Pull-ups 4,7 kΩ auf der Platine.
- Bus 2×10 zur Treiberplatine.

## Treiberplatine
- 8 × DRV8825 gesteckt, Mikroschritt fest 1/16 (M2 = 3,3 V, M0/M1 = GND).
- Je Pumpe JST-XH 4-pol. (A1 A2 B1 B2) und Elko 100 µF.
- **Erste Treiberplatine:** 8 Jumper auf JP1 stecken (Freigabe kommt direkt vom ESP32), MCP23017 **nicht** einsetzen.
- **Weitere Treiberplatinen (mehr Pumpen):** keine Jumper, dafür MCP23017 in die Fassung, Adresse mit JP2 einstellen (jede Platine eine andere). Dafür braucht die Firmware noch eine Erweiterung.

## Bus (2×10, Flachbandkabel mit Schneidklemm-Buchsen, ein Kabel für alle Platinen)
| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | +12 V | 2 | +12 V |
| 3 | GND | 4 | GND |
| 5 | +3,3 V | 6 | GND |
| 7 | SDA | 8 | SCL |
| 9 | STEP | 10 | DIR |
| 11 | RST | 12 | GND |
| 13–20 | EN1 … EN8 | | |

12 V laufen über 2 Adern des Flachbandkabels (ca. 2 A) – reicht, weil immer nur eine Pumpe läuft.

## Pins (wie in der Firmware)
STEP 18 · DIR 19 · RST 5 · Rührer 27 · Summer 13 · LEDs 2 · I²C SDA 21 / SCL 22 ·
EN: Probe 32, Abwasser 4, HCl 25, EDTA 26, NaOH 33, Ca-Ind 23, Puffer 14, Mg-Ind 15.

## Prüfung
Automatisch geroutet (Freerouting), DRC in KiCad 7: keine Abstands- oder Verbindungsfehler.
Übrig sind nur Hinweise zum Bestückungsdruck (Text überlappt, Textgröße) und Wärmefallen mit nur einem Steg an einigen Masse-Pads.
Noch nicht als echte Platine gefertigt und getestet. Es gibt keinen KiCad-Schaltplan; die Platine wird von `pcbgen.py` erzeugt.
