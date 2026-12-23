# Routet eine platzierte Platine mit Freerouting und übernimmt das Ergebnis.
# python3 route.py main  -> main_place.kicad_pcb -> main.kicad_pcb
import pcbnew, re, subprocess, sys, os
from pcbnew import VECTOR2I, FromMM

name = sys.argv[1]
passes = sys.argv[2] if len(sys.argv) > 2 else '30'
here = os.path.dirname(os.path.abspath(__file__))
os.chdir(here)
b = pcbnew.LoadBoard(f'{name}_place.kicad_pcb')
pcbnew.ExportSpecctraDSN(b, f'{name}.dsn')
d = open(f'{name}.dsn').read()

m = re.search(r'\(class kicad_default "" (.*?)\n\s*\(circuit', d, re.S)
nets = re.findall(r'"[^"]*"|\S+', m.group(1))
plain = lambda n: n.strip('"')
def cls(n):
    p = plain(n)
    if p in ('+12V', '+12V_F', '+12V_IN', 'GND'): return 'p12'
    if p in ('+5V', 'MOT-') or re.match(r'[PE]\d_[AB][12]$', p): return 'pmot'
    if p == '+3V3': return 'p3'
    return 'sig'
W = {'p12': (1200, 300), 'pmot': (800, 300), 'p3': (500, 255), 'sig': (300, 255)}
groups = {}
for n in nets: groups.setdefault(cls(n), []).append(n)
via = re.search(r'\(use_via (\S+)\)', d).group(1)
txt = ''
for c, ns in groups.items():
    w, cl = W[c]
    txt += f'    (class {c} {" ".join(ns)}\n      (circuit\n        (use_via {via})\n      )\n      (rule\n        (width {w})\n        (clearance {cl})\n      )\n    )\n'
s0 = d.index('    (class kicad_default')
e0 = d.index('  (wiring')
# Ende der class-Klammer suchen: letzte "  )\n" vor (wiring gehört zu (network
d = d[:s0] + txt + '  )\n' + d[e0:]
open(f'{name}_r.dsn', 'w').write(d)

if not os.path.exists(f'{name}.ses') or '--neu' in sys.argv:
    r = subprocess.run(['xvfb-run', '-a', 'java', '-jar', 'tools/fr.jar', '-de', f'{name}_r.dsn', '-do', f'{name}.ses',
                        '-mp', passes, '-mt', '1', '-oit', '0.1'], capture_output=True, text=True, timeout=3000)
    print(r.stdout[-1500:], r.stderr[-1500:])

# ---- SES einlesen
ses = open(f'{name}.ses').read()
res = float(re.search(r'\(resolution um (\d+)\)', ses).group(1))
k = 1.0 / res / 1000.0  # -> mm
layer = {'F.Cu': pcbnew.F_Cu, 'B.Cu': pcbnew.B_Cu}
netmap = {n: b.FindNet(n) for n in [x.GetNetname() for x in b.GetNetInfo().NetsByNetcode().values()]}
cnt = [0, 0]
part = ses.split('(network_out', 1)[1]
ms = list(re.finditer(r'\(net ("[^"]*"|\S+)', part))
for j, nm in enumerate(ms):
    net = b.FindNet(plain(nm.group(1)))
    body = part[nm.end(): ms[j + 1].start() if j + 1 < len(ms) else len(part)]
    for w in re.finditer(r'\(path (\S+) (\d+)((?:\s+-?\d+)+)\s*\)', body):
        L, wd = layer[w.group(1)], int(w.group(2)) * k
        c = list(map(int, w.group(3).split()))
        pts = [(c[i] * k, -c[i + 1] * k) for i in range(0, len(c), 2)]
        for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
            t = pcbnew.PCB_TRACK(b); t.SetStart(VECTOR2I(FromMM(x1), FromMM(y1))); t.SetEnd(VECTOR2I(FromMM(x2), FromMM(y2)))
            t.SetWidth(FromMM(wd)); t.SetLayer(L); t.SetNet(net); b.Add(t); cnt[0] += 1
    for v in re.finditer(r'\(via \S+ (-?\d+) (-?\d+)', body):
        x, y = int(v.group(1)) * k, -int(v.group(2)) * k
        t = pcbnew.PCB_VIA(b); t.SetPosition(VECTOR2I(FromMM(x), FromMM(y))); t.SetWidth(FromMM(0.9)); t.SetDrill(FromMM(0.45))
        t.SetLayerPair(pcbnew.F_Cu, pcbnew.B_Cu); t.SetNet(net); b.Add(t); cnt[1] += 1
print('Bahnen', cnt[0], 'Vias', cnt[1])

# ---- GND-Flächen beidseitig
W_, H_ = b.GetBoardEdgesBoundingBox().GetWidth() / 1e6, b.GetBoardEdgesBoundingBox().GetHeight() / 1e6
for L in (pcbnew.F_Cu, pcbnew.B_Cu):
    z = pcbnew.ZONE(b); z.SetLayer(L); z.SetNet(b.FindNet('GND')); z.SetLocalClearance(FromMM(0.4)); z.SetMinThickness(FromMM(0.3))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL); z.SetThermalReliefGap(FromMM(0.5)); z.SetThermalReliefSpokeWidth(FromMM(0.6))
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS); z.SetAssignedPriority(0)
    o = z.Outline(); o.NewOutline()
    for x, y in ((0.3, 0.3), (W_ - 0.3, 0.3), (W_ - 0.3, H_ - 0.3), (0.3, H_ - 0.3)): o.Append(FromMM(x), FromMM(y))
    b.Add(z)
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
pcbnew.SaveBoard(f'{name}.kicad_pcb', b)
print('gespeichert', f'{name}.kicad_pcb')
