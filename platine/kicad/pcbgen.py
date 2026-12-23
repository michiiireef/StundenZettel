# Erzeugt Hauptplatine und Pumpen-Erweiterung des Reef Analysers (nur THT) als KiCad-7-Platine.
import pcbnew, sys, os
from pcbnew import VECTOR2I, FromMM

FP = '/usr/share/kicad/footprints/'
HERE = os.path.dirname(os.path.abspath(__file__))
LIB = os.path.join(HERE, 'lib.pretty')

FOOT = {
    'pololu': ('Module', 'Pololu_Breakout-16_15.2x20.3mm'),
    'term4': ('TerminalBlock_Phoenix', 'TerminalBlock_Phoenix_PT-1,5-4-3.5-H_1x04_P3.50mm_Horizontal'),
    'term3': ('TerminalBlock_Phoenix', 'TerminalBlock_Phoenix_PT-1,5-3-3.5-H_1x03_P3.50mm_Horizontal'),
    'term2': ('TerminalBlock_Phoenix', 'TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal'),
    'hdr2x3': ('Connector_PinHeader_2.54mm', 'PinHeader_2x03_P2.54mm_Vertical'),
    'hdr1x3': ('Connector_PinHeader_2.54mm', 'PinHeader_1x03_P2.54mm_Vertical'),
    'hdr1x4': ('Connector_PinHeader_2.54mm', 'PinHeader_1x04_P2.54mm_Vertical'),
    'hdr1x6': ('Connector_PinHeader_2.54mm', 'PinHeader_1x06_P2.54mm_Vertical'),
    'hdr1x10': ('Connector_PinHeader_2.54mm', 'PinHeader_1x10_P2.54mm_Vertical'),
    'sock1x10': ('Connector_PinSocket_2.54mm', 'PinSocket_1x10_P2.54mm_Vertical'),
    'idc': ('Connector_IDC', 'IDC-Header_2x05_P2.54mm_Vertical'),
    'idc20': ('Connector_IDC', 'IDC-Header_2x10_P2.54mm_Vertical'),
    'cp8': ('Capacitor_THT', 'CP_Radial_D8.0mm_P3.50mm'),
    'cp10': ('Capacitor_THT', 'CP_Radial_D10.0mm_P5.00mm'),
    'c': ('Capacitor_THT', 'C_Disc_D5.0mm_W2.5mm_P5.00mm'),
    'r': ('Resistor_THT', 'R_Axial_DIN0207_L6.3mm_D2.5mm_P7.62mm_Horizontal'),
    'sip9': ('Resistor_THT', 'R_Array_SIP9'),
    'sip4': ('Resistor_THT', 'R_Array_SIP4'),
    'dip14': ('Package_DIP', 'DIP-14_W7.62mm_Socket'),
    'dip28': ('Package_DIP', 'DIP-28_W7.62mm_Socket'),
    'tsr': ('Converter_DCDC', 'Converter_DCDC_TRACO_TSR-1_THT'),
    'to220': ('Package_TO_SOT_THT', 'TO-220-3_Vertical'),
    'to92': ('Package_TO_SOT_THT', 'TO-92_Inline_Wide'),
    'do201': ('Diode_THT', 'D_DO-201AD_P15.24mm_Horizontal'),
    'do41': ('Diode_THT', 'D_DO-41_SOD81_P10.16mm_Horizontal'),
    'ptc': ('Fuse', 'Fuse_Bourns_MF-RG300'),
    'buzz': ('Buzzer_Beeper', 'Buzzer_12x9.5RM7.6'),
    'led': ('LED_THT', 'LED_D3.0mm'),
    'hole': ('MountingHole', 'MountingHole_3.2mm_M3_Pad'),
    'esp': (None, 'ESP32_DevKit_30'),
    'jst2': ('Connector_JST', 'JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical'),
    'jst3': ('Connector_JST', 'JST_XH_B3B-XH-A_1x03_P2.50mm_Vertical'),
    'jst4': ('Connector_JST', 'JST_XH_B4B-XH-A_1x04_P2.50mm_Vertical'),
    'hdr2x10': ('Connector_PinHeader_2.54mm', 'PinHeader_2x10_P2.54mm_Vertical'),
    'hdr2x8': ('Connector_PinHeader_2.54mm', 'PinHeader_2x08_P2.54mm_Vertical'),
    'cp6': ('Capacitor_THT', 'CP_Radial_D6.3mm_P2.50mm'),
    'do201v': ('Diode_THT', 'D_DO-201AD_P5.08mm_Vertical_KathodeUp'),
    'do41v': ('Diode_THT', 'D_DO-41_SOD81_P3.81mm_Vertical_AnodeUp'),
}


class Board:
    def __init__(self, w, h, title):
        self.b = pcbnew.CreateEmptyBoard()
        self.w, self.h = w, h
        self.nets = {}
        self.bom = []
        self.refc = {}
        ds = self.b.GetDesignSettings()
        nc = ds.m_NetSettings.m_DefaultNetClass
        nc.SetClearance(FromMM(0.25)); nc.SetTrackWidth(FromMM(0.3)); nc.SetViaDiameter(FromMM(0.9)); nc.SetViaDrill(FromMM(0.45))
        ds.m_MinClearance = FromMM(0.2); ds.m_TrackMinWidth = FromMM(0.25); ds.m_CopperEdgeClearance = FromMM(0.3)
        # Platinenumriss mit runden Ecken
        r = 3
        self.line(r, 0, w - r, 0); self.line(w, r, w, h - r); self.line(w - r, h, r, h); self.line(0, h - r, 0, r)
        for cx, cy, a in ((r, r, 180), (w - r, r, 270), (w - r, h - r, 0), (r, h - r, 90)):
            s = pcbnew.PCB_SHAPE(self.b); s.SetShape(pcbnew.SHAPE_T_ARC); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(FromMM(0.1))
            s.SetCenter(VECTOR2I(FromMM(cx), FromMM(cy)))
            import math
            sx = cx + r * math.cos(math.radians(a)); sy = cy + r * math.sin(math.radians(a))
            s.SetStart(VECTOR2I(FromMM(sx), FromMM(sy))); s.SetArcAngleAndEnd(pcbnew.EDA_ANGLE(90, pcbnew.DEGREES_T))
            self.b.Add(s)
        self.title = title

    def line(self, x1, y1, x2, y2, layer=pcbnew.Edge_Cuts, w=0.1):
        s = pcbnew.PCB_SHAPE(self.b); s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetLayer(layer); s.SetWidth(FromMM(w))
        s.SetStart(VECTOR2I(FromMM(x1), FromMM(y1))); s.SetEnd(VECTOR2I(FromMM(x2), FromMM(y2))); self.b.Add(s)

    def text(self, t, x, y, size=1.2, layer=pcbnew.F_SilkS, bold=False, rot=0):
        s = pcbnew.PCB_TEXT(self.b); s.SetText(t); s.SetLayer(layer)
        s.SetPosition(VECTOR2I(FromMM(x), FromMM(y))); s.SetTextSize(VECTOR2I(FromMM(size), FromMM(size)))
        s.SetTextThickness(FromMM(size * (0.2 if bold else 0.15))); s.SetTextAngleDegrees(rot); self.b.Add(s)

    def net(self, n):
        if n is None: return None
        if n not in self.nets:
            ni = pcbnew.NETINFO_ITEM(self.b, n); self.b.Add(ni); self.nets[n] = ni
        return self.nets[n]

    def add(self, kind, ref, val, x, y, rot=0, pads=None, bom=None):
        lib, name = FOOT[kind]
        fp = pcbnew.FootprintLoad(LIB if lib is None else FP + lib + '.pretty', name)
        assert fp, (kind, name)
        if ref[-1] == '#':
            p = ref[:-1]; self.refc[p] = self.refc.get(p, 0) + 1; ref = p + str(self.refc[p])
        fp.SetReference(ref); fp.SetValue(val)
        fp.SetPosition(VECTOR2I(FromMM(x), FromMM(y))); fp.SetOrientationDegrees(rot)
        self.b.Add(fp)
        for pad in fp.Pads():
            n = (pads or {}).get(pad.GetNumber())
            if n: pad.SetNet(self.net(n))
        self.bom.append((ref, val, bom or name))
        if kind in ('term2', 'term3', 'hdr1x4', 'hdr1x3', 'hdr1x6', 'sock1x10', 'idc', 'idc20', 'hdr1x10', 'jst2', 'jst3', 'jst4', 'hdr2x10'): fp.Reference().SetVisible(False)
        return fp

    def hole(self, x, y):
        fp = self.add('hole', 'H#', 'M3', x, y, bom='Befestigungsloch M3'); fp.Reference().SetVisible(False)

    def zone(self, net, layer, keepout=False, pts=None):
        z = pcbnew.ZONE(self.b)
        if keepout:
            z.SetIsRuleArea(True); z.SetDoNotAllowCopperPour(True); z.SetDoNotAllowTracks(True); z.SetDoNotAllowVias(True)
            ls = pcbnew.LSET(); ls.AddLayer(pcbnew.F_Cu); ls.AddLayer(pcbnew.B_Cu); z.SetLayerSet(ls)
        else:
            z.SetLayer(layer); z.SetNet(self.net(net)); z.SetLocalClearance(FromMM(0.4)); z.SetMinThickness(FromMM(0.3))
            z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL); z.SetThermalReliefGap(FromMM(0.5)); z.SetThermalReliefSpokeWidth(FromMM(0.6))
            z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
        o = z.Outline(); o.NewOutline()
        for (x, y) in (pts or [(0.5, 0.5), (self.w - 0.5, 0.5), (self.w - 0.5, self.h - 0.5), (0.5, self.h - 0.5)]):
            o.Append(FromMM(x), FromMM(y))
        self.b.Add(z)


def edge_keepout(B, w=0.6):
    # Randstreifen: keine Bahnen/Vias, Massefläche bleibt erlaubt
    for pts in ([(0, 0), (B.w, 0), (B.w, w), (0, w)], [(0, B.h - w), (B.w, B.h - w), (B.w, B.h), (0, B.h)],
                [(0, 0), (w, 0), (w, B.h), (0, B.h)], [(B.w - w, 0), (B.w, 0), (B.w, B.h), (B.w - w, B.h)]):
        z = pcbnew.ZONE(B.b); z.SetIsRuleArea(True); z.SetDoNotAllowCopperPour(False); z.SetDoNotAllowTracks(True); z.SetDoNotAllowVias(True)
        ls = pcbnew.LSET(); ls.AddLayer(pcbnew.F_Cu); ls.AddLayer(pcbnew.B_Cu); z.SetLayerSet(ls)
        o = z.Outline(); o.NewOutline()
        for x, y in pts: o.Append(FromMM(x), FromMM(y))
        B.b.Add(z)


SLOT_W = 19.5


def pump_slot(B, i, x0, label, en_net, prefix):
    """Ein Pumpen-Steckplatz: Schraubklemme oben, DRV8825/A4988-Modul, Mikroschritt-Jumper, Elko."""
    n = f'{prefix}{i + 1}'
    # Klemme 180 Grad gedreht: Drahteinführung zur oberen Kante. Pads von rechts nach links 1..4, gelesen von links: A1 A2 B1 B2
    B.add('term4', 'J#', 'Motor', x0 + 15.5, 6.2, 180, {'4': n + '_A1', '3': n + '_A2', '2': n + '_B1', '1': n + '_B2'},
          bom='Schraubklemme 4-pol. RM 3,5 (Phoenix PT 1,5/4-3,5-H)')
    for k, t in enumerate(('A1', 'A2', 'B1', 'B2')):
        B.text(t, x0 + 5 + k * 3.5, 11.6, 0.9)
    # Treiber: links EN M0 M1 M2 RST SLP STEP DIR, rechts VMOT GND B2 B1 A1 A2 FAULT/VDD GND
    B.add('pololu', 'U#', 'DRV8825', x0 + 3.2, 15.5, 0, {
        '1': en_net, '2': n + '_M0', '3': n + '_M1', '4': n + '_M2', '5': 'RST', '6': '+3V3', '7': 'STEP', '8': 'DIR',
        '16': '+12V', '15': 'GND', '14': n + '_B2', '13': n + '_B1', '12': n + '_A1', '11': n + '_A2', '10': '+3V3', '9': 'GND'},
        bom='2x Buchsenleiste 1x8 RM 2,54 für DRV8825/A4988-Modul')
    B.text('EN', x0 + 1.0, 15.5, 0.8); B.text('VM', x0 + 18.4, 15.5, 0.8)
    # Mikroschritt: Jumper setzt M0/M1/M2 auf 3,3 V. DRV8825 1/16 = nur M2
    B.add('hdr2x3', 'JP#', 'M0 M1 M2', x0 + 3.6, 38.5, 0, {'1': n + '_M0', '3': n + '_M1', '5': n + '_M2', '2': '+3V3', '4': '+3V3', '6': '+3V3'},
          bom='Stiftleiste 2x3 RM 2,54 + Jumper')
    B.text('M0', x0 + 1.4, 38.5, 0.7); B.text('M2', x0 + 1.4, 43.6, 0.7)
    B.add('cp8', 'C#', '100µF 25V', x0 + 11.8, 40.5, 0, {'1': '+12V', '2': 'GND'}, bom='Elko 100 µF 25 V, D8 RM 3,5')
    B.text(label, x0 + SLOT_W / 2 - 0.5, 47.6, 1.0, bold=True)


def build_main(path):
    B = Board(168, 115, 'Reef Analyser CTRL v1')
    ports = [('1 Probe', 'EN1', 32), ('2 Abwasser', 'EN2', 4), ('3 HCl', 'EN3', 25), ('4 EDTA', 'EN4', 26),
             ('5 NaOH', 'EN5', 33), ('6 Ca-Ind', 'EN6', 23), ('7 Puffer', 'EN7', 14), ('8 Mg-Ind', 'EN8', 15)]
    for i, (lab, en, g) in enumerate(ports):
        pump_slot(B, i, 6.0 + i * SLOT_W, lab, en, 'P')
    # ---- ESP32 DevKit 30 Pin
    esp = {'1': None, '2': 'GPIO36', '3': 'GPIO39', '4': 'GPIO34', '5': 'GPIO35', '6': 'EN1', '7': 'EN5', '8': 'EN3', '9': 'EN4',
           '10': 'STIR_PWM', '11': 'EN7', '12': None, '13': 'BUZ_PWM', '14': 'GND', '15': '+5V',
           '16': 'EN6', '17': 'SCL', '18': None, '19': None, '20': 'SDA', '21': 'DIR', '22': 'STEP', '23': 'RST',
           '24': 'LED3_IN', '25': 'LED2_IN', '26': 'EN2', '27': 'LED1_IN', '28': 'EN8', '29': 'GND', '30': '+3V3'}
    B.add('esp', 'U#', 'ESP32 DevKit V1 (30 Pin)', 50, 64, 0, esp, bom='ESP32 DevKit V1 30 Pin + 2x Buchsenleiste 1x15')
    B.zone(None, None, keepout=True, pts=[(47, 51.5), (78.5, 51.5), (78.5, 58.5), (47, 58.5)])  # Antenne frei
    # Freigabe-Pullups (Treiber aus, solange der ESP32 bootet) und RST-Pulldown
    B.add('sip9', 'RN#', '10k', 82, 58, 0, {'1': '+3V3', **{str(k + 2): f'EN{k + 1}' for k in range(8)}}, bom='Widerstandsnetzwerk 8x 10 kΩ SIP-9 (gemeinsamer Pin 1)')
    B.add('r', 'R#', '10k', 104, 62, 0, {'1': 'RST', '2': 'GND'}, bom='Widerstand 10 kΩ')
    B.add('r', 'R#', '4k7', 104, 66, 0, {'1': 'SDA', '2': '+3V3'}, bom='Widerstand 4,7 kΩ')
    B.add('r', 'R#', '4k7', 104, 70, 0, {'1': 'SCL', '2': '+3V3'}, bom='Widerstand 4,7 kΩ')
    # ---- Versorgung 12 V -> PTC -> Schottky -> +12V, 5 V über TSR
    B.add('term2', 'J#', '12V IN', 11.5, 106.5, 0, {'1': '+12V_IN', '2': 'GND'}, bom='Schraubklemme 2-pol. RM 5,08')
    B.text('+12V  GND', 14, 100.6, 1.0, bold=True)
    B.add('ptc', 'F#', 'PTC 3A', 6, 93, 0, {'1': '+12V_IN', '2': '+12V_F'}, bom='PTC-Sicherung 3 A (Bourns MF-RG300 o.ä.)')
    B.add('do201', 'D#', '1N5822', 5, 86, 0, {'2': '+12V_F', '1': '+12V'}, bom='Schottky-Diode 1N5822 (3 A, Verpolschutz)')
    B.add('cp10', 'C#', '470µF 25V', 6, 76, 0, {'1': '+12V', '2': 'GND'}, bom='Elko 470 µF 25 V, D10 RM 5')
    B.add('tsr', 'U#', 'TSR 2-2450', 18, 77.5, 0, {'1': '+12V', '2': 'GND', '3': '+5V'}, bom='DC/DC-Wandler TRACO TSR 2-2450 (5 V, 2 A)')
    B.add('cp8', 'C#', '100µF 25V', 30, 77, 0, {'1': '+5V', '2': 'GND'}, bom='Elko 100 µF 25 V, D8 RM 3,5')
    B.add('led', 'D#', 'grün', 12, 62, 0, {'1': 'GND', '2': 'PWR_LED'}, bom='LED 3 mm grün')
    B.add('r', 'R#', '1k', 17, 62, 0, {'1': 'PWR_LED', '2': '+3V3'}, bom='Widerstand 1 kΩ')
    # ---- Rührer: Logic-Level-MOSFET low side
    B.add('to220', 'Q#', 'IRLZ44N', 24, 96, 0, {'1': 'STIR_G', '2': 'MOT-', '3': 'GND'}, bom='MOSFET IRLZ44N (Logic Level) TO-220')
    B.add('term2', 'J#', 'Rührer', 26, 106.5, 0, {'1': '+12V', '2': 'MOT-'}, bom='Schraubklemme 2-pol. RM 5,08')
    B.text('Rührer +  -', 28.5, 100.6, 1.0, bold=True)
    B.add('do41', 'D#', '1N5819', 24, 87.5, 0, {'1': '+12V', '2': 'MOT-'}, bom='Schottky-Diode 1N5819 (Freilauf)')
    B.add('r', 'R#', '100', 34, 92, 0, {'1': 'STIR_PWM', '2': 'STIR_G'}, bom='Widerstand 100 Ω')
    B.add('r', 'R#', '10k', 34, 96, 0, {'1': 'STIR_G', '2': 'GND'}, bom='Widerstand 10 kΩ')
    # ---- WS2812B: 74AHCT125 als Pegelwandler 3,3 -> 5 V, 330 Ohm, Schraubklemmen +5V/GND/DIN
    B.add('dip14', 'U#', '74AHCT125', 84, 70, 0, {'1': 'GND', '2': 'LED1_IN', '3': 'LED1_Y', '4': 'GND', '5': 'LED2_IN', '6': 'LED2_Y',
                                                  '7': 'GND', '8': 'LED3_Y', '9': 'LED3_IN', '10': 'GND', '11': None, '12': 'GND', '13': 'GND', '14': '+5V'},
          bom='74AHCT125 (DIP-14) + IC-Fassung 14-pol.')
    B.add('c', 'C#', '100nF', 84, 90, 0, {'1': '+5V', '2': 'GND'}, bom='Keramikkondensator 100 nF RM 5')
    for k in range(3):
        B.add('r', 'R#', '330', 96, 74 + k * 4, 0, {'1': f'LED{k + 1}_Y', '2': f'LED{k + 1}_DIN'}, bom='Widerstand 330 Ω')
        B.add('term3', 'J#', f'LED{k + 1}', 84 + k * 13, 106.5, 0, {'1': '+5V', '2': 'GND', '3': f'LED{k + 1}_DIN'},
              bom='Schraubklemme 3-pol. RM 3,5 (Phoenix PT 1,5/3-3,5-H)')
        B.text(f'LED{k + 1}', 87.5 + k * 13, 99.4, 1.0, bold=True)
        B.text('5V G DIN', 87.5 + k * 13, 101.2, 0.8)
    B.add('cp10', 'C#', '470µF 10V', 98, 90, 0, {'1': '+5V', '2': 'GND'}, bom='Elko 470 µF 10 V, D10 RM 5 (LED-Puffer)')
    # ---- Summer an GPIO13
    B.add('buzz', 'BZ#', 'Summer 5V', 113, 91, 0, {'1': '+5V', '2': 'BUZ-'}, bom='Aktiver Summer 5 V, 12 mm RM 7,6')
    B.add('to92', 'Q#', 'BC337', 128, 96, 0, {'1': 'BUZ-', '2': 'BUZ_B', '3': 'GND'}, bom='NPN-Transistor BC337 (C-B-E)')
    B.add('r', 'R#', '1k', 137, 90, 0, {'1': 'BUZ_PWM', '2': 'BUZ_B'}, bom='Widerstand 1 kΩ')
    B.add('r', 'R#', '10k', 137, 96, 0, {'1': 'BUZ_B', '2': 'GND'}, bom='Widerstand 10 kΩ')
    # ---- ADS1115-Modul (Buchsenleiste) + 4 Analogeingänge für pH/ORP
    B.add('sock1x10', 'J#', 'ADS1115', 145, 54, 0, {'1': '+3V3', '2': 'GND', '3': 'SCL', '4': 'SDA', '5': 'GND', '6': None,
                                                     '7': 'A0', '8': 'A1', '9': 'A2', '10': 'A3'}, bom='Buchsenleiste 1x10 für ADS1115-Modul')
    for k, t in enumerate(('VDD', 'GND', 'SCL', 'SDA', 'ADDR', 'ALRT', 'A0', 'A1', 'A2', 'A3')):
        B.text(t, 140.6, 54 + k * 2.54, 0.75)
    B.text('ADS1115', 134, 51.5, 1.0, bold=True)
    for k in range(4):
        B.add('hdr1x3', 'J#', f'A{k}', 156, 54 + k * 8.8, 0, {'1': '+3V3', '2': 'GND', '3': f'A{k}'}, bom='Stiftleiste 1x3 (pH-/Analogsensor)')
        B.text(f'A{k}', 159.6, 56.5 + k * 8.8, 0.9, bold=True)
    B.text('3V3 G S', 151, 51.5, 0.7)
    # Farbsensor AS7343 (I2C) und freie Eingänge
    B.add('hdr1x4', 'J#', 'Sensor I2C', 127, 79, 0, {'1': '+3V3', '2': 'GND', '3': 'SDA', '4': 'SCL'}, bom='Stiftleiste 1x4 (AS7343 Farbsensor)')
    B.text('AS7343', 127, 76.6, 0.9, bold=True); B.text('3V3 G SDA SCL', 130.6, 82.8, 0.6, rot=90)
    B.add('hdr1x6', 'J#', 'IO', 120, 55, 0, {'1': '+3V3', '2': 'GND', '3': 'GPIO34', '4': 'GPIO35', '5': 'GPIO36', '6': 'GPIO39'},
          bom='Stiftleiste 1x6 (freie Eingänge 34/35/36/39)')
    for k, t in enumerate(('3V3', 'GND', 'IO34', 'IO35', 'IO36', 'IO39')):
        B.text(t, 124, 55 + k * 2.54, 0.75)
    # ---- Erweiterung: 2x5 Wannenstecker
    exp = {'1': '+12V', '2': '+12V', '3': 'GND', '4': 'GND', '5': '+3V3', '6': 'SDA', '7': 'SCL', '8': 'STEP', '9': 'DIR', '10': 'RST'}
    B.add('idc', 'J#', 'Erweiterung', 152, 93, 0, exp, bom='Wannenstecker 2x5 RM 2,54')
    B.text('ERWEITERUNG', 153.3, 111.2, 0.9, bold=True)
    for p in ((4, 4), (164, 4), (4, 111), (164, 111)):
        B.hole(*p)
    B.text('Reef Analyser CTRL v1.0', 60, 53.5 + 56, 1.3, bold=True, layer=pcbnew.B_SilkS)
    B.text('REEF ANALYSER CTRL v1.0  (nur THT)', 38, 54.6, 1.1, bold=True)
    return B


def build_ext(path):
    B = Board(168, 80, 'Reef Analyser Pumpen-Erweiterung v1')
    for i in range(8):
        pump_slot(B, i, 6.0 + i * SLOT_W, f'Pumpe {i + 1}', f'XEN{i + 1}', 'E')
    exp = {'1': '+12V', '2': '+12V', '3': 'GND', '4': 'GND', '5': '+3V3', '6': 'SDA', '7': 'SCL', '8': 'STEP', '9': 'DIR', '10': 'RST'}
    B.add('idc', 'J#', 'Eingang', 10, 57, 0, exp, bom='Wannenstecker 2x5 RM 2,54')
    B.add('idc', 'J#', 'Weiter', 154, 57, 0, exp, bom='Wannenstecker 2x5 RM 2,54')
    B.text('EINGANG', 11.3, 75.2, 0.9, bold=True); B.text('WEITER', 155.3, 75.2, 0.9, bold=True)
    # MCP23017: GPA0..7 -> EN der 8 Treiber, GPB0..7 frei
    mcp = {'9': '+3V3', '10': 'GND', '12': 'SCL', '13': 'SDA', '15': 'ADR0', '16': 'ADR1', '17': 'ADR2', '18': 'MCP_RST',
           **{str(21 + k): f'XEN{k + 1}' for k in range(8)}, **{str(1 + k): f'GPB{k}' for k in range(8)}}
    B.add('dip28', 'U#', 'MCP23017-E/SP', 25, 72, 90, mcp, bom='MCP23017-E/SP (DIP-28) + IC-Fassung 28-pol.')
    B.add('c', 'C#', '100nF', 64, 62, 0, {'1': '+3V3', '2': 'GND'}, bom='Keramikkondensator 100 nF RM 5')
    B.add('r', 'R#', '10k', 64, 66, 0, {'1': 'MCP_RST', '2': '+3V3'}, bom='Widerstand 10 kΩ')
    B.add('sip9', 'RN#', '10k', 22, 54, 0, {'1': '+3V3', **{str(k + 2): f'XEN{k + 1}' for k in range(8)}}, bom='Widerstandsnetzwerk 8x 10 kΩ SIP-9')
    B.add('sip4', 'RN#', '10k', 80, 58, 0, {'1': 'GND', '2': 'ADR0', '3': 'ADR1', '4': 'ADR2'}, bom='Widerstandsnetzwerk 3x 10 kΩ SIP-4')
    B.add('hdr2x3', 'JP#', 'Adresse', 80, 63, 0, {'1': 'ADR0', '3': 'ADR1', '5': 'ADR2', '2': '+3V3', '4': '+3V3', '6': '+3V3'},
          bom='Stiftleiste 2x3 + Jumper (Adresse)')
    B.text('ADR A0-A2', 81.3, 71.0, 0.8)
    B.add('hdr1x10', 'J#', 'GPB', 92, 60, 90, {'1': '+3V3', '2': 'GND', **{str(3 + k): f'GPB{k}' for k in range(8)}},
          bom='Stiftleiste 1x10 (GPB0-7 frei)')
    B.text('3V3 GND GPB0 ... GPB7', 103.5, 63.4, 0.8)
    B.add('cp10', 'C#', '470µF 25V', 128, 66, 0, {'1': '+12V', '2': 'GND'}, bom='Elko 470 µF 25 V, D10 RM 5')
    B.add('led', 'D#', 'grün', 64, 72, 0, {'1': 'GND', '2': 'PWR_LED'}, bom='LED 3 mm grün')
    B.add('r', 'R#', '1k', 64, 76, 0, {'1': 'PWR_LED', '2': '+3V3'}, bom='Widerstand 1 kΩ')
    for p in ((4, 4), (164, 4), (4, 76), (164, 76)):
        B.hole(*p)
    B.text('REEF ANALYSER PUMPEN-ERWEITERUNG v1.0', 112, 76.5, 1.0, bold=True)
    return B


# ======================= Stapel-Version 150 x 70 mm =======================
# Bus (2x10 Flachband): 1,2 +12V | 3,4 GND | 5 +3V3 | 6 GND | 7 SDA | 8 SCL | 9 STEP | 10 DIR | 11 RST | 12 GND | 13..20 EN1..EN8
def bus(pre):
    d = {'1': '+12V', '2': '+12V', '3': 'GND', '4': 'GND', '5': '+3V3', '6': 'GND', '7': 'SDA', '8': 'SCL', '9': 'STEP', '10': 'DIR',
         '11': 'RST', '12': 'GND'}
    for k in range(8): d[str(13 + k)] = f'{pre}{k + 1}'
    return d

HOLES = ((4, 4), (146, 4), (4, 66), (146, 66))
NAMES = ['Probe', 'Abwasser', 'HCl', 'EDTA', 'NaOH', 'Ca-Ind', 'Puffer', 'Mg-Ind']


def build_ctrl(path):
    B = Board(150, 70, 'Reef Analyser Steuerplatine v1')
    esp = {'2': 'GPIO36', '3': 'GPIO39', '4': 'GPIO34', '5': 'GPIO35', '6': 'EN1', '7': 'EN5', '8': 'EN3', '9': 'EN4',
           '10': 'STIR_PWM', '11': 'EN7', '13': 'BUZ_PWM', '14': 'GND', '15': '+5V',
           '16': 'EN6', '17': 'SCL', '20': 'SDA', '21': 'DIR', '22': 'STEP', '23': 'RST',
           '24': 'LED3_IN', '25': 'LED2_IN', '26': 'EN2', '27': 'LED1_IN', '28': 'EN8', '29': 'GND', '30': '+3V3'}
    B.add('esp', 'U#', 'ESP32 DevKit V1 (30 Pin)', 9, 17, 0, esp, bom='ESP32 DevKit V1 30 Pin + 2x Buchsenleiste 1x15')
    B.zone(None, None, keepout=True, pts=[(8, 9), (36, 9), (36, 15), (8, 15)])
    # Versorgung
    B.add('term2', 'J#', '12V IN', 40, 64, 0, {'1': '+12V_IN', '2': 'GND'}, bom='Schraubklemme 2-pol. RM 5,08')
    B.text('+12V GND', 42.5, 57.6, 0.9, bold=True)
    B.add('ptc', 'F#', 'PTC 3A', 39, 51, 0, {'1': '+12V_IN', '2': '+12V_F'}, bom='PTC-Sicherung 3 A (Bourns MF-RG300 o.ä.)')
    B.add('do201', 'D#', '1N5822', 48, 50, 0, {'2': '+12V_F', '1': '+12V'}, bom='Schottky-Diode 1N5822 (Verpolschutz)')
    B.add('cp10', 'C#', '470µF 25V', 40, 38, 0, {'1': '+12V', '2': 'GND'}, bom='Elko 470 µF 25 V, D10 RM 5')
    B.add('tsr', 'U#', 'TSR 2-2450', 52, 40, 0, {'1': '+12V', '2': 'GND', '3': '+5V'}, bom='DC/DC-Wandler TRACO TSR 2-2450 (5 V, 2 A)')
    B.add('cp8', 'C#', '100µF 25V', 63.5, 40, 0, {'1': '+5V', '2': 'GND'}, bom='Elko 100 µF 25 V, D8 RM 3,5')
    B.add('led', 'D#', 'grün', 61, 13, 0, {'1': 'GND', '2': 'PWR_LED'}, bom='LED 3 mm grün')
    B.add('r', 'R#', '1k', 61, 17.5, 0, {'1': 'PWR_LED', '2': '+3V3'}, bom='Widerstand 1 kΩ')
    # Rührer
    B.add('to220', 'Q#', 'IRLZ44N', 40, 27, 0, {'1': 'STIR_G', '2': 'MOT-', '3': 'GND'}, bom='MOSFET IRLZ44N (Logic Level) TO-220')
    B.add('do41', 'D#', '1N5819', 40, 18, 0, {'1': '+12V', '2': 'MOT-'}, bom='Schottky-Diode 1N5819 (Freilauf)')
    B.add('r', 'R#', '100', 50, 25, 0, {'1': 'STIR_PWM', '2': 'STIR_G'}, bom='Widerstand 100 Ω')
    B.add('r', 'R#', '10k', 50, 29, 0, {'1': 'STIR_G', '2': 'GND'}, bom='Widerstand 10 kΩ')
    B.add('term2', 'J#', 'Rührer', 52.5, 64, 0, {'1': '+12V', '2': 'MOT-'}, bom='Schraubklemme 2-pol. RM 5,08')
    B.text('Rührer+ -', 55, 57.6, 0.9, bold=True)
    # WS2812B
    B.add('dip14', 'U#', '74AHCT125', 71.5, 24, 0, {'1': 'GND', '2': 'LED1_IN', '3': 'LED1_Y', '4': 'GND', '5': 'LED2_IN', '6': 'LED2_Y',
                                                  '7': 'GND', '8': 'LED3_Y', '9': 'LED3_IN', '10': 'GND', '12': 'GND', '13': 'GND', '14': '+5V'},
          bom='74AHCT125 (DIP-14) + IC-Fassung 14-pol.')
    B.add('c', 'C#', '100nF', 71.5, 44, 0, {'1': '+5V', '2': 'GND'}, bom='Keramikkondensator 100 nF RM 5')
    for k in range(3):
        B.add('r', 'R#', '330', 83.5, 26 + k * 4, 0, {'1': f'LED{k + 1}_Y', '2': f'LED{k + 1}_DIN'}, bom='Widerstand 330 Ω')
        B.add('term3', 'J#', f'LED{k + 1}', 65 + k * 12, 64.4, 0, {'1': '+5V', '2': 'GND', '3': f'LED{k + 1}_DIN'},
              bom='Schraubklemme 3-pol. RM 3,5 (Phoenix PT 1,5/3-3,5-H)')
        B.text(f'LED{k + 1}  5V G DIN', 68.5 + k * 12, 59.6, 0.7, bold=True)
    B.add('cp10', 'C#', '470µF 10V', 82, 47, 0, {'1': '+5V', '2': 'GND'}, bom='Elko 470 µF 10 V, D10 RM 5 (LED-Puffer)')
    # Summer
    B.add('buzz', 'BZ#', 'Summer 5V', 96, 48, 0, {'1': '+5V', '2': 'BUZ-'}, bom='Aktiver Summer 5 V, 12 mm RM 7,6')
    B.add('to92', 'Q#', 'BC337', 110, 52, 0, {'1': 'BUZ-', '2': 'BUZ_B', '3': 'GND'}, bom='NPN-Transistor BC337 (C-B-E)')
    B.add('r', 'R#', '1k', 110, 46, 0, {'1': 'BUZ_PWM', '2': 'BUZ_B'}, bom='Widerstand 1 kΩ')
    B.add('r', 'R#', '10k', 110, 57, 0, {'1': 'BUZ_B', '2': 'GND'}, bom='Widerstand 10 kΩ')
    # ADS1115 (Modul liegt nach unten über den Widerständen) + 4 Analogeingänge
    B.add('sock1x10', 'J#', 'ADS1115', 96, 12, 90, {'1': '+3V3', '2': 'GND', '3': 'SCL', '4': 'SDA', '5': 'GND', '6': None,
                                                     '7': 'A0', '8': 'A1', '9': 'A2', '10': 'A3'}, bom='Buchsenleiste 1x10 für ADS1115-Modul')
    for k, t in enumerate(('VDD', 'GND', 'SCL', 'SDA', 'ADR', 'ALR', 'A0', 'A1', 'A2', 'A3')):
        B.text(t, 96 + k * 2.54, 9.0, 0.6)
    B.text('ADS1115', 108, 6.6, 0.9, bold=True)
    B.add('r', 'R#', '10k', 97, 20, 0, {'1': 'RST', '2': 'GND'}, bom='Widerstand 10 kΩ (Treiber aus beim Start)')
    B.add('r', 'R#', '4k7', 97, 24, 0, {'1': 'SDA', '2': '+3V3'}, bom='Widerstand 4,7 kΩ')
    B.add('r', 'R#', '4k7', 97, 28, 0, {'1': 'SCL', '2': '+3V3'}, bom='Widerstand 4,7 kΩ')
    for k in range(4):
        B.add('hdr1x3', 'J#', f'A{k}', 101 + k * 9, 66, 90, {'1': '+3V3', '2': 'GND', '3': f'A{k}'}, bom='Stiftleiste 1x3 (pH-/Analogsensor)')
        B.text(f'A{k}', 103.5 + k * 9, 63.2, 0.8, bold=True)
    B.text('3V3 G S', 103.5, 61.4, 0.6)
    B.add('hdr1x4', 'J#', 'Sensor I2C', 128, 29, 0, {'1': '+3V3', '2': 'GND', '3': 'SDA', '4': 'SCL'}, bom='Stiftleiste 1x4 (AS7343 Farbsensor)')
    B.text('AS7343', 128, 26.6, 0.8, bold=True)
    B.add('hdr1x6', 'J#', 'IO', 128, 41, 0, {'1': '+3V3', '2': 'GND', '3': 'GPIO34', '4': 'GPIO35', '5': 'GPIO36', '6': 'GPIO39'},
          bom='Stiftleiste 1x6 (freie Eingänge 34/35/36/39)')
    B.text('IO 34-39', 128, 38.6, 0.8, bold=True)
    B.add('idc20', 'J#', 'Bus', 139, 20, 0, bus('EN'), bom='Wannenstecker 2x10 RM 2,54')
    B.text('BUS', 140.3, 53.5, 1.0, bold=True)
    for p in HOLES: B.hole(*p)
    B.text('REEF ANALYSER STEUERPLATINE v1.0', 75, 3.4, 1.0, bold=True)
    return B


def drv_slot(B, x0, row, port, label):
    n = f'P{port}'
    if row == 0:
        B.add('term4', 'J#', 'Motor', x0 + 25, 5.2, 180, {'4': n + '_A1', '3': n + '_A2', '2': n + '_B1', '1': n + '_B2'},
              bom='Schraubklemme 4-pol. RM 3,5 (Phoenix PT 1,5/4-3,5-H)')
        ty, mod, rot, ms, cy, ey = 9.9, (x0 + 11, 25), 90, 11.5, 23, 13
    else:
        B.add('term4', 'J#', 'Motor', x0 + 14.5, 64.8, 0, {'1': n + '_A1', '2': n + '_A2', '3': n + '_B1', '4': n + '_B2'},
              bom='Schraubklemme 4-pol. RM 3,5 (Phoenix PT 1,5/4-3,5-H)')
        ty, mod, rot, ms, cy, ey = 60.1, (x0 + 28.78, 45), 270, 53.4, 47, 52
    for k, t in enumerate(('A1', 'A2', 'B1', 'B2')):
        B.text(t, x0 + 14.5 + k * 3.5, ty, 0.8)
    B.add('pololu', 'U#', 'DRV8825', mod[0], mod[1], rot, {
        '1': f'EN{port}', '2': n + '_M0', '3': n + '_M1', '4': n + '_M2', '5': 'RST', '6': '+3V3', '7': 'STEP', '8': 'DIR',
        '16': '+12V', '15': 'GND', '14': n + '_B2', '13': n + '_B1', '12': n + '_A1', '11': n + '_A2', '10': '+3V3', '9': 'GND'},
        bom='2x Buchsenleiste 1x8 RM 2,54 für DRV8825/A4988-Modul')
    B.text(f'{port} {label}', x0 + 20, 18.7 if row == 0 else 51.3, 1.0, bold=True)
    B.add('hdr2x3', 'JP#', 'M0 M1 M2', x0 + 2.5, ms, 0, {'1': n + '_M0', '3': n + '_M1', '5': n + '_M2', '2': '+3V3', '4': '+3V3', '6': '+3V3'},
          bom='Stiftleiste 2x3 RM 2,54 + Jumper (Mikroschritt)')
    B.add('cp8', 'C#', '100µF 25V', x0 + 2.8, cy, 0, {'1': '+12V', '2': 'GND'}, bom='Elko 100 µF 25 V, D8 RM 3,5')
    # Quelle der Freigabe: oben Bus (erste Treiberplatine), unten MCP23017 (weitere Platinen)
    B.add('hdr1x3', 'JP#', 'EN', x0 + 32.3, ey, 0, {'1': f'BEN{port}', '2': f'EN{port}', '3': f'XEN{port}'},
          bom='Stiftleiste 1x3 + Jumper (Freigabe Bus/MCP)')
    B.text('BUS', x0 + 32.3, ey - 1.9, 0.6); B.text('MCP', x0 + 32.3, ey + 7.0, 0.6)


def build_drv(path):
    B = Board(150, 70, 'Reef Analyser Treiberplatine v1')
    for k in range(8):
        drv_slot(B, 5 + (k % 4) * 35, k // 4, k + 1, NAMES[k])
    B.add('idc20', 'J#', 'Bus Eingang', 10, 36.5, 90, bus('BEN'), bom='Wannenstecker 2x10 RM 2,54')
    B.add('idc20', 'J#', 'Bus Weiter', 116, 36.5, 90, bus('BEN'), bom='Wannenstecker 2x10 RM 2,54')
    B.text('BUS EIN', 22, 41.6, 0.8, bold=True); B.text('BUS WEITER', 128, 41.6, 0.8, bold=True)
    mcp = {'9': '+3V3', '10': 'GND', '12': 'SCL', '13': 'SDA', '15': 'ADR0', '16': 'ADR1', '17': 'ADR2', '18': 'MCP_RST',
           **{str(21 + k): f'XEN{k + 1}' for k in range(8)}}
    B.add('dip28', 'U#', 'MCP23017-E/SP', 44, 39, 90, mcp, bom='MCP23017-E/SP (DIP-28) + IC-Fassung 28-pol. (nur Erweiterung)')
    B.add('sip9', 'RN#', '10k', 81, 32, 0, {'1': '+3V3', **{str(k + 2): f'EN{k + 1}' for k in range(8)}}, bom='Widerstandsnetzwerk 8x 10 kΩ SIP-9')
    B.add('sip4', 'RN#', '10k', 81, 39, 0, {'1': 'GND', '2': 'ADR0', '3': 'ADR1', '4': 'ADR2'}, bom='Widerstandsnetzwerk 3x 10 kΩ SIP-4')
    B.add('hdr2x3', 'JP#', 'Adresse', 93.5, 38, 90, {'1': 'ADR0', '3': 'ADR1', '5': 'ADR2', '2': '+3V3', '4': '+3V3', '6': '+3V3'},
          bom='Stiftleiste 2x3 + Jumper (MCP-Adresse)')
    B.add('c', 'C#', '100nF', 102.5, 36.5, 0, {'1': '+3V3', '2': 'GND'}, bom='Keramikkondensator 100 nF RM 5')
    B.add('r', 'R#', '10k', 101.5, 41.3, 0, {'1': 'MCP_RST', '2': '+3V3'}, bom='Widerstand 10 kΩ')
    for p in HOLES: B.hole(*p)
    return B


# ======================= 70 x 100 mm, gestapelt, JST-XH =======================
# Bus (2x10 Stiftleiste + Flachband mit Schneidklemm-Buchsen, ein Kabel für alle Platinen):
# 1,2 +12V | 3,4 GND | 5 +3V3 | 6 GND | 7 SDA | 8 SCL | 9 STEP | 10 DIR | 11 RST | 12 GND | 13..20 EN1..EN8
H70 = ((4.5, 18.75), (65.5, 18.75), (4.5, 81.25), (65.5, 81.25))
COLS = (9.6, 26.4, 43.2, 60.0)
NAMES70 = ['PROBE', 'ABWASSER', 'HCL', 'EDTA', 'NAOH', 'CA-IND', 'PUFFER', 'MG-IND']


def build_ctrl70(path):
    B = Board(70, 100, 'Reef Analyser Steuerplatine 70x100')
    esp = {'6': 'EN1', '7': 'EN5', '8': 'EN3', '9': 'EN4', '10': 'STIR_PWM', '11': 'EN7', '13': 'BUZ_PWM', '14': 'GND', '15': '+5V',
           '16': 'EN6', '17': 'SCL', '20': 'SDA', '21': 'DIR', '22': 'STEP', '23': 'RST',
           '26': 'EN2', '27': 'LED_IN', '28': 'EN8', '29': 'GND', '30': '+3V3'}
    # um 180 Grad gedreht: USB zeigt zur Hinterkante
    B.add('esp', 'U#', 'ESP32 DevKit V1 (30 Pin)', 47, 45, 180, esp, bom='ESP32 DevKit V1 30 Pin + 2x Buchsenleiste 1x15')
    B.zone(None, None, keepout=True, pts=[(21, 46.5), (47.6, 46.5), (47.6, 53), (21, 53)])
    # Versorgung (links hinten)
    B.add('jst2', 'J#', '12V', 3.5, 4, 0, {'1': 'GND', '2': '+12V_IN'}, bom='JST-XH Buchse 2-pol. stehend (B2B-XH-A)')
    B.text('GND 12V', 7.5, 9.2, 0.7, bold=True)
    B.add('ptc', 'F#', 'PTC 3A', 12, 3.4, 0, {'1': '+12V_IN', '2': '+12V_F'}, bom='PTC-Sicherung 3 A (Bourns MF-RG300 o.ä.)')
    B.add('do201v', 'D#', '1N5822', 12, 11.5, 0, {'2': '+12V_F', '1': '+12V'}, bom='Schottky-Diode 1N5822 (Verpolschutz, stehend)')
    B.add('cp8', 'C#', '220µF 25V', 11.5, 19.5, 0, {'1': '+12V', '2': 'GND'}, bom='Elko 220 µF 25 V, D8 RM 3,5')
    B.add('tsr', 'U#', 'TSR 2-2450', 6, 31, 0, {'1': '+12V', '2': 'GND', '3': '+5V'}, bom='DC/DC-Wandler TRACO TSR 2-2450 (5 V, 2 A)')
    B.add('cp6', 'C#', '100µF 25V', 5, 39.5, 0, {'1': '+5V', '2': 'GND'}, bom='Elko 100 µF 25 V, D6,3 RM 2,5')
    B.add('led', 'D#', 'grün', 4, 47.5, 0, {'1': 'GND', '2': 'PWR_LED'}, bom='LED 3 mm grün')
    B.add('r', 'R#', '1k', 10.5, 47.5, 0, {'1': 'PWR_LED', '2': '+3V3'}, bom='Widerstand 1 kΩ')
    B.add('r', 'R#', '10k', 3.5, 52.5, 0, {'1': 'RST', '2': 'GND'}, bom='Widerstand 10 kΩ (Treiber aus beim Start)')
    # Summer (rechts hinten)
    B.add('buzz', 'BZ#', 'Summer 5V', 54.5, 8, 0, {'1': '+5V', '2': 'BUZ-'}, bom='Aktiver Summer 5 V, 12 mm RM 7,6')
    B.add('to92', 'Q#', 'BC337', 52, 18, 0, {'1': 'BUZ-', '2': 'BUZ_B', '3': 'GND'}, bom='NPN-Transistor BC337 (C-B-E)')
    B.add('r', 'R#', '1k', 51, 23, 0, {'1': 'BUZ_PWM', '2': 'BUZ_B'}, bom='Widerstand 1 kΩ')
    B.add('r', 'R#', '10k', 51, 27, 0, {'1': 'BUZ_B', '2': 'GND'}, bom='Widerstand 10 kΩ')
    # Rührer (rechts Mitte)
    B.add('to220', 'Q#', 'IRLZ44N', 52, 33, 0, {'1': 'STIR_G', '2': 'MOT-', '3': 'GND'}, bom='MOSFET IRLZ44N (Logic Level) TO-220')
    B.add('do41v', 'D#', '1N5819', 63, 28, 0, {'1': '+12V', '2': 'MOT-'}, bom='Schottky-Diode 1N5819 (Freilauf, stehend)')
    B.add('r', 'R#', '100', 51, 39, 0, {'1': 'STIR_PWM', '2': 'STIR_G'}, bom='Widerstand 100 Ω')
    B.add('r', 'R#', '10k', 51, 43, 0, {'1': 'STIR_G', '2': 'GND'}, bom='Widerstand 10 kΩ')
    B.add('jst2', 'J#', 'Rührer', 61, 48, 0, {'1': '+12V', '2': 'MOT-'}, bom='JST-XH Buchse 2-pol. stehend (B2B-XH-A)')
    B.text('RÜHRER', 62.3, 52.8, 0.8, bold=True)
    # ADS1115 als Modul auf Buchsenleiste, das Modul liegt über den Widerständen
    B.add('sock1x10', 'J#', 'ADS1115', 23, 58, 90, {'1': '+3V3', '2': 'GND', '3': 'SCL', '4': 'SDA', '5': 'GND', '6': None,
                                                    '7': 'PH_IN'}, bom='Buchsenleiste 1x10 für ADS1115-Modul')
    for k, t in enumerate(('V', 'G', 'SCL', 'SDA', 'AD', 'AL', 'A0', 'A1', 'A2', 'A3')):
        B.text(t, 23 + k * 2.54, 60.6, 0.55)
    B.text('ADS1115', 34.5, 55.3, 0.8, bold=True)
    B.add('r', 'R#', '4k7', 24, 65, 0, {'1': 'SDA', '2': '+3V3'}, bom='Widerstand 4,7 kΩ')
    B.add('r', 'R#', '4k7', 24, 69, 0, {'1': 'SCL', '2': '+3V3'}, bom='Widerstand 4,7 kΩ')
    B.add('hdr1x3', 'JP#', 'pH-Versorgung', 37, 67, 90, {'1': '+3V3', '2': 'PH_V', '3': '+5V'}, bom='Stiftleiste 1x3 + Jumper (pH-Platine 3,3 V / 5 V)')
    B.text('3V3  pH  5V', 39.5, 64.4, 0.6)
    # WS2812B: Pegelwandler 74AHCT125
    B.add('dip14', 'U#', '74AHCT125', 51, 58, 0, {'1': 'GND', '2': 'LED_IN', '3': 'LED_Y', '4': 'GND', '5': 'GND',
                                                  '7': 'GND', '9': 'GND', '10': 'GND', '12': 'GND', '13': 'GND', '14': '+5V'},
          bom='74AHCT125 (DIP-14) + IC-Fassung 14-pol.')
    B.add('c', 'C#', '100nF', 64.5, 66, 90, {'1': '+5V', '2': 'GND'}, bom='Keramikkondensator 100 nF RM 5')
    B.add('r', 'R#', '330', 4, 62, 0, {'1': 'LED_Y', '2': 'LED_DIN'}, bom='Widerstand 330 Ω')
    B.add('cp8', 'C#', '470µF 10V', 42, 80, 0, {'1': '+5V', '2': 'GND'}, bom='Elko 470 µF 10 V, D8 RM 3,5 (LED-Puffer)')
    # Bus zur Treiberplatine
    B.add('hdr2x10', 'J#', 'Bus', 11, 88.5, 90, bus('EN'), bom='Stiftleiste 2x10 RM 2,54 (für Flachbandkabel)')
    B.text('BUS', 7.6, 87.2, 0.8, bold=True); B.text('1', 11, 91.0, 0.7)
    # Anschlussreihe vorne
    x = 30.5
    B.add('jst3', 'J#', 'LED', x + 2.95, 95.4, 0, {'1': '+5V', '2': 'GND', '3': 'LED_DIN'}, bom='JST-XH Buchse 3-pol. stehend (B3B-XH-A)')
    B.text('LED 5V G DIN', x + 5.45, 91.8, 0.7, bold=True); x += 12
    B.add('jst3', 'J#', 'pH', x + 2.95, 95.4, 0, {'1': 'PH_V', '2': 'GND', '3': 'PH_IN'}, bom='JST-XH Buchse 3-pol. stehend (B3B-XH-A)')
    B.text('pH V G Po', x + 5.45, 91.8, 0.7, bold=True); x += 12
    B.add('jst4', 'J#', 'AS7343', x + 2.95, 95.4, 0, {'1': '+3V3', '2': 'GND', '3': 'SDA', '4': 'SCL'}, bom='JST-XH Buchse 4-pol. stehend (B4B-XH-A)')
    B.text('AS7343', x + 6.7, 91.8, 0.7, bold=True)
    edge_keepout(B)
    for p in H70: B.hole(*p)
    return B


def build_drv70(path):
    B = Board(70, 100, 'Reef Analyser Treiberplatine 70x100')
    for k in range(8):
        cx = COLS[k % 4]; n = f'P{k + 1}'
        if k < 4:
            B.add('pololu', 'U#', 'DRV8825', cx - 6.35, 23.8, 0, {
                '1': f'EN{k + 1}', '2': 'GND', '3': 'GND', '4': '+3V3', '5': 'RST', '6': '+3V3', '7': 'STEP', '8': 'DIR',
                '16': '+12V', '15': 'GND', '14': n + '_B2', '13': n + '_B1', '12': n + '_A1', '11': n + '_A2', '10': '+3V3', '9': 'GND'},
                bom='2x Buchsenleiste 1x8 RM 2,54 für DRV8825-Modul')
            B.add('jst4', 'J#', 'Motor', cx - 3.75, 4.2, 0, {'1': n + '_A1', '2': n + '_A2', '3': n + '_B1', '4': n + '_B2'},
                  bom='JST-XH Buchse 4-pol. stehend (B4B-XH-A)')
            B.add('cp6', 'C#', '100µF 25V', cx - 1.25 + (2.4 if k == 0 else -2.4 if k == 3 else 0), 12.2, 0, {'1': '+12V', '2': 'GND'},
                  bom='Elko 100 µF 25 V, D6,3 RM 2,5')
            B.text(f'{k + 1} {NAMES70[k]}', cx, 33, 0.8, bold=True, rot=90)
        else:
            B.add('pololu', 'U#', 'DRV8825', cx + 6.35, 76.2, 180, {
                '1': f'EN{k + 1}', '2': 'GND', '3': 'GND', '4': '+3V3', '5': 'RST', '6': '+3V3', '7': 'STEP', '8': 'DIR',
                '16': '+12V', '15': 'GND', '14': n + '_B2', '13': n + '_B1', '12': n + '_A1', '11': n + '_A2', '10': '+3V3', '9': 'GND'},
                bom='2x Buchsenleiste 1x8 RM 2,54 für DRV8825-Modul')
            B.add('jst4', 'J#', 'Motor', cx - 3.75, 95.6, 0, {'1': n + '_A1', '2': n + '_A2', '3': n + '_B1', '4': n + '_B2'},
                  bom='JST-XH Buchse 4-pol. stehend (B4B-XH-A)')
            B.text(f'{k + 1} {NAMES70[k]}', cx, 67, 0.8, bold=True, rot=90)
    # vorne: Elkos Reihe 2 und Bus
    for k, x in enumerate((3.5, 11.0, 51.5, 59.0)):
        B.add('cp6', 'C#', '100µF 25V', x, 88.4, 0, {'1': '+12V', '2': 'GND'}, bom='Elko 100 µF 25 V, D6,3 RM 2,5')
    B.add('hdr2x10', 'J#', 'Bus', 23.6, 90, 90, bus('BEN'), bom='Stiftleiste 2x10 RM 2,54 (für Flachbandkabel)')
    B.text('BUS 1', 20.6, 88.7, 0.7, bold=True)
    # Mitte: MCP23017 (nur Erweiterungsplatinen), Jumperblock (nur erste Treiberplatine), Pull-ups
    mcp = {'9': '+3V3', '10': 'GND', '12': 'SCL', '13': 'SDA', '15': 'ADR0', '16': 'ADR1', '17': 'ADR2', '18': '+3V3',
           **{str(21 + k): f'EN{k + 1}' for k in range(8)}}
    B.add('dip28', 'U#', 'MCP23017-E/SP', 3.5, 54.5, 90, mcp, bom='MCP23017-E/SP (DIP-28) + IC-Fassung 28-pol. (nur Erweiterungsplatine)')
    jb = {}
    for k in range(8): jb[str(2 * k + 1)] = f'BEN{k + 1}'; jb[str(2 * k + 2)] = f'EN{k + 1}'
    B.add('hdr2x8', 'JP#', 'Freigabe Bus', 45.5, 54.5, 90, jb, bom='Stiftleiste 2x8 + 8 Jumper (nur erste Treiberplatine)')
    B.text('JUMPER = 1. PLATINE', 54.5, 57.6, 0.6)
    B.add('sip9', 'RN#', '10k', 44.5, 47.5, 0, {'1': '+3V3', **{str(k + 2): f'EN{k + 1}' for k in range(8)}}, bom='Widerstandsnetzwerk 8x 10 kΩ SIP-9')
    # hinten zwischen den Elkos: Adresse, Abblock-C
    B.add('hdr2x3', 'JP#', 'Adresse', 17.9, 10.6, 0, {'1': 'ADR0', '3': 'ADR1', '5': 'ADR2', '2': '+3V3', '4': '+3V3', '6': '+3V3'},
          bom='Stiftleiste 2x3 + Jumper (MCP-Adresse)')
    B.add('sip4', 'RN#', '10k', 34.8, 17.8, 90, {'1': 'GND', '2': 'ADR0', '3': 'ADR1', '4': 'ADR2'}, bom='Widerstandsnetzwerk 3x 10 kΩ SIP-4')
    B.add('c', 'C#', '100nF', 49.8, 14.5, 90, {'1': '+3V3', '2': 'GND'}, bom='Keramikkondensator 100 nF RM 5')
    edge_keepout(B)
    for p in H70: B.hole(*p)
    return B
