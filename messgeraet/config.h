#pragma once
#include <stdint.h>
// ============================================================================
//  HIER ANPASSEN: Pins, Pumpen, Reagenzien
// ============================================================================

// --- Name, App und WLAN-Einrichtung ------------------------------------------
//     Einrichten: Frostfutter-App (Bluetooth) oder das Setup-WLAN des Geraets.
#define FW_VERSION      "1.14.29"
#define GERAET_NAME     "KH-Tester"       // + 4 Zeichen, z.B. KH-Tester-1A2B
#define GERAET_TYP      "messgeraet"      // nur a-z; wird beim WLAN-Update geprueft
#define HOSTNAME        "messgeraet"      // -> http://messgeraet.local
#define SETUP_PASSWORT  "frostfutter"     // traegt die App von selbst ein; mind. 8 Zeichen
#define BLE_MIT_WLAN_S  10                // so lange bleibt Bluetooth nach dem Start an
#define BLE_OHNE_WLAN_S 60

// --- Pins der KHfix4U (aus der ReefManager-App) ------------------------------
//     Alle Treiber teilen sich STEP, DIR und RST. Welche Pumpe laeuft, bestimmt nur ihr EN-Pin.
#define PIN_SDA     21
#define PIN_SCL     22
#define PIN_RUEHRER 27    // PWM, Startwert; umstellen geht auf der Weboberflaeche
#define PIN_STEP    18    // gemeinsam
#define PIN_DIR     19    // gemeinsam
#define PIN_RST      5    // gemeinsam, HIGH = Treiber aktiv, im Stillstand LOW (alle Motoren stromlos)
#define PIN_LED     -1    // -1 = LED auf der Sensorplatine; sonst Pin einer eigenen LED (HIGH = an)
#define LED_MA      20    // Strom der LED auf der Sensorplatine, 4 bis 258 mA

// EN-Pin je Pumpe, LOW = Motor an. Platine 1 fest, weitere ueber Kabel von J15 (Aux).
#define EN_PROBE    32    // Port "Tank -> Reagent"
#define EN_ABWASSER  4    // Port "Reagent -> Waste"
#define EN_HCL      25    // Port "Titrationspumpe (KH)"
#define EN_EDTA     26    // EN_EXT3, Port "PO4 Reagenz A"
#define EN_NAOH     33    // EN_EXT4, Port "PO4 Reagenz B"
#define EN_CAIND    23    // EN_EXT5
#define EN_PUFFER10 14    // EN_EXT6
#define EN_MGIND    15    // EN_EXT1
// EN_EXT2 = GPIO 12: wird nie angesteuert (beim Einschalten HIGH startet der ESP32 nicht, als Ausgang stoerte er die Zusatzplatinen)
//       EN_EXT7_BUZZ = GPIO 13 (haengt am Summer)

// Fuer den Ruehrer waehlbar, dazu jeder Pumpen-Ausgang ohne angeschlossene Pumpe.
// Nicht dabei: 34 bis 39 (nur Eingang), 1 und 3 (USB), 6 bis 11 (Flash).
static const uint8_t RUEHR_PINS[] = { 27, 13, 16, 17, 2, 0 };

struct PumpeCfg {
  const char *name;
  int8_t   step, dir, en;
  bool     invertieren;     // Startwert; umstellen geht auf der Weboberflaeche
  uint16_t schritteProSek;  // Startwert, max. 36000; in der App als ml/min einstellbar
  bool     reagenz;         // hat eine Vorratsflasche (Fuellstand wird gezaehlt)
};

enum PumpeId : uint8_t { P_PROBE, P_ABWASSER, P_HCL, P_EDTA,
                         P_NAOH, P_CAIND, P_PUFFER10, P_MGIND, PUMPEN };

#define ERSTE_PUMPEN 5     // so viele gelten anfangs als angeschlossen, Rest per Schalter im Web

static const PumpeCfg PUMPE[PUMPEN] = {         // Mikroschritte der Treiber: 1/16
  // Name                    STEP      DIR      EN           inv    Schritte/s Reagenz
  { "Probe (Beckenwasser)",  PIN_STEP, PIN_DIR, EN_PROBE,    true,   6000, false },  // Kamoer
  { "Abwasser",              PIN_STEP, PIN_DIR, EN_ABWASSER, false,  6000, false },  // Kamoer
  { "HCl + Bromkresolgruen", PIN_STEP, PIN_DIR, EN_HCL,      false,  2000, true  },  // Mini
  { "EDTA",                  PIN_STEP, PIN_DIR, EN_EDTA,     true,   2000, true  },  // Mini
  { "NaOH (Ca-Puffer)",      PIN_STEP, PIN_DIR, EN_NAOH,     true,   2000, true  },  // Mini
  { "Ca-Indikator",          PIN_STEP, PIN_DIR, EN_CAIND,    false,  2000, true  },  // Mini
  { "Puffer pH 10 (Mg)",     PIN_STEP, PIN_DIR, EN_PUFFER10, false,  2000, true  },  // Mini
  { "Mg-Indikator (Erio T)", PIN_STEP, PIN_DIR, EN_MGIND,    false,  2000, true  },  // Mini
};

// --- Messzelle ---------------------------------------------------------------
#define PROBE_ML          5.0f
#define ROEHRCHEN_MAX_ML 14.0f   // Ueberlaufschutz (Salifert-Roehrchen ca. 15 ml)
#define SPUEL_ML         12.0f   // je Spuelgang; hoeher als der hoechste Fuellstand. Startwert, in der App einstellbar
#define SPUELEN_VORHER    2
#define SPUELEN_NACHHER   2
#define ABPUMP_FAKTOR     1.5f   // laenger abpumpen, damit sicher leer; Startwert, in der App einstellbar
#define VORLEER_ML        4.5f   // vor der Messung mindestens so lange abpumpen; Startwert, in der App einstellbar
#define ENDLEER_ML        5.0f   // nach der Messung zusaetzlich leersaugen; Startwert, in der App einstellbar
#define FLASCHE_ML      100.0f   // Startwert, je Flasche auf der Weboberflaeche einstellbar
#define ABFALL_MAX_ML   750.0f   // Startwert, ebenso
#define TEST_ABFALL_ML   65.0f   // so viel Platz muss vor jedem Test im Abfall frei sein
#define SCHLAUCH_ML      0.25f   // Flasche bis Schlauchende, solange nicht eingemessen
#define EINMESS_MAX_ML   5.0f
#define EINMESS_LEITUNG_ML 50.0f  // Probenleitung vom Becken
#define FLASCHE_WARN_ML  12.0f   // darunter wird keine Messung mehr gestartet

// --- Titrierleitung ----------------------------------------------------------
#define RUECKZUG_ML       1.0f   // nach dem Test zurueckziehen
#define VORFUELL_EXTRA_ML 0.3f   // vor dem Test zusaetzlich, drueckt Luft heraus

// --- Ruehrer -----------------------------------------------------------------
#define RUEHR_PROZENT   55       // Startwert, auf der Weboberflaeche einstellbar
#define RUEHR_ANLAUF_MS 150      // kurz Vollgas zum Anlaufen; Startwert, in der App einstellbar
#define RUEHR_ANLAUF_MAX_MS 2000
#define RUEHR_ANLAUF_PROZENT 100
#define RUEHR_HZ        20000    // PWM-Frequenz des Ruehrers, in der App einstellbar (leiser je nach Motor)
#define RUEHR_HZ_MIN    100
#define RUEHR_HZ_MAX    40000
#define MISCH_MS       2500      // nach jeder Dosis
#define BERUHIG_MS      900      // Ruehrer aus, Wirbel/Blaeschen weg, dann messen

// --- Luftblasen-Erkennung am Lichtstrahl ------------------------------------
#define BLASE_PROZENT   10.0f    // Lichtsprung waehrend der Dosierung
#define BLASEN_MAX       2       // so viele -> Test ungueltig, neu entlueften

// --- Tests -------------------------------------------------------------------
enum TestId : uint8_t { T_KH, T_CA, T_MG, TESTS };

struct TestCfg {
  const char *name, *einheit;
  uint8_t titrierPumpe;
  int8_t  pufferPumpe;    float pufferMl;     // -1 = keiner
  int8_t  indikatorPumpe; float indikatorMl;  // -1 = im Titriermittel enthalten
  float   mol;            // mol/l des Titriermittels
  float   schrittMl;      // Feinschritt
  float   maxMl;          // Startwert max. Titriervolumen (im Web aenderbar)
  float   erwartetMl;     // Startwert, danach gilt die letzte Messung
  float   vorlauf;        // Anteil von erwartetMl, der zuegig dosiert wird
  float   minAenderung;   // so stark muss das Farbverhaeltnis umschlagen
};

static const TestCfg TEST[TESTS] = {
  // KH: 7,5 dKH  -> ca. 1,34 ml HCl 0,01 M
  { "KH", "dKH",  P_HCL,  -1,         0.0f, -1,      0.0f,  0.010f, 0.02f, 3.0f, 1.34f, 0.75f, 0.20f },
  // Ca: 420 mg/l -> ca. 1,05 ml EDTA 0,05 M
  { "Ca", "mg/l", P_EDTA, P_NAOH,     0.5f, P_CAIND, 0.10f, 0.050f, 0.02f, 2.5f, 1.05f, 0.75f, 0.15f },
  // Mg: titriert Ca+Mg zusammen -> ca. 6,4 ml EDTA 0,05 M, Ca wird abgezogen
  { "Mg", "mg/l", P_EDTA, P_PUFFER10, 0.5f, P_MGIND, 0.10f, 0.050f, 0.04f, 8.0f, 6.40f, 0.85f, 0.15f },
};
