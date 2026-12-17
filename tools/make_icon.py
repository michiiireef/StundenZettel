#!/usr/bin/env python3
"""Erzeugt das Logo (Schneeflocke + Fisch, der an einem Mysis-Frostwürfel knabbert)
als Android-Vektor (App-Icon) und als SVG für die Weboberfläche. Nur Pfade, damit beides identisch ist."""
import math, pathlib, re

root = pathlib.Path(__file__).resolve().parent.parent

def f(v): return ('%.2f' % v).rstrip('0').rstrip('.')

def circle(cx, cy, r):
    return f"M{f(cx-r)},{f(cy)} a{f(r)},{f(r)} 0 1,0 {f(2*r)},0 a{f(r)},{f(r)} 0 1,0 {f(-2*r)},0 Z"

def ellipse(cx, cy, rx, ry):
    return f"M{f(cx-rx)},{f(cy)} a{f(rx)},{f(ry)} 0 1,0 {f(2*rx)},0 a{f(rx)},{f(ry)} 0 1,0 {f(-2*rx)},0 Z"

# ---- Schneeflocke ----
CX, CY, R = 54, 45, 27
arms, branches = [], []
for k in range(6):
    a = math.radians(90 + 60 * k)
    dx, dy = math.cos(a), -math.sin(a)
    arms.append(f"M{f(CX)},{f(CY)} L{f(CX+dx*R)},{f(CY+dy*R)}")
    for t, L in ((0.45, 8), (0.72, 6.5)):
        px, py = CX + dx*R*t, CY + dy*R*t
        for s in (-1, 1):
            b = a + s * math.radians(45)
            branches.append(f"M{f(px)},{f(py)} L{f(px+math.cos(b)*L)},{f(py-math.sin(b)*L)}")
# Sechseck in der Mitte
hexa = "M" + " L".join(f"{f(CX+4.2*math.cos(math.radians(30+60*i)))},{f(CY-4.2*math.sin(math.radians(30+60*i)))}" for i in range(6)) + " Z"

# ---- Mysis-Frostwürfel (isometrisch) ----
x0, y0, s, d = 27, 60, 19, 6          # Vorderseite x0..x0+s, y0..y0+s; Tiefe d
front = f"M{x0},{y0} L{x0+s},{y0} L{x0+s},{y0+s} L{x0},{y0+s} Z"
top   = f"M{x0},{y0} L{x0+d},{y0-d} L{x0+s+d},{y0-d} L{x0+s},{y0} Z"
side  = f"M{x0+s},{y0} L{x0+s+d},{y0-d} L{x0+s+d},{y0+s-d} L{x0+s},{y0+s} Z"
shine = f"M{x0+2.5},{y0+s-3} L{x0+2.5},{y0+3} L{x0+6},{y0+3}"

def mysis(x, y, rot, sc=1.0):
    """Kleine gebogene Garnele: Körperbogen + Schwanzfächer + Auge."""
    c, sn = math.cos(math.radians(rot)), math.sin(math.radians(rot))
    def P(px, py):
        px, py = px*sc, py*sc
        return f"{f(x+px*c-py*sn)},{f(y+px*sn+py*c)}"
    body = f"M{P(-4,0.5)} C{P(-3,-3)} {P(2,-3.2)} {P(4.2,0.3)}"
    tail = f"M{P(4.2,0.3)} L{P(6,-1.1)} M{P(4.2,0.3)} L{P(6.1,1.4)}"
    ant = f"M{P(-4,0.5)} L{P(-6.2,-1.6)} M{P(-4,0.5)} L{P(-6.4,0.6)}"
    eye = circle(*[float(v) for v in P(-4,0.5).split(',')], 1.0*sc)
    return body, tail + " " + ant, eye
mys = [mysis(34.5, 65, -8, .62), mysis(41.5, 69, 25, .58), mysis(33, 72.5, 15, .6), mysis(41, 76, 170, .55), mysis(35, 78, -5, .5), mysis(42, 63.5, 190, .5)]

# ---- Fisch (schaut nach links, Maul am Würfel) ----
body = "M53,64 C55,55.5 64,52 72,54.5 C77,56 80,59.5 81,63.5 C80,67.5 77,71 72,72.5 C64,75 55,72.5 53,64 Z"
tail = "M79.5,63.5 L87,56.5 C85.6,61 85.6,66 87,70.5 Z"
fin_top = "M62,54.5 C65,49.5 71,49 75,52 L72,54.5 C69,53.5 65,53.6 62,54.5 Z"
fin_side = "M66,65.5 C68.5,64 72,64.5 73.5,67 C71,68.5 68,68.3 66,65.5 Z"
stripe = "M60.5,56.6 C62.5,60 62.5,68 60.5,71.4 L63.8,72.6 C66,68 66,60 63.8,55.2 Z"
stripe2 = "M71,54.4 C72.6,58 72.6,69 71,72.7 L73.6,71.9 C75.2,68 75.2,59 73.6,55.2 Z"
mouth = ellipse(54.3, 64.6, 1.5, 1.9)
eye_w = circle(58.2, 60.4, 2.6)
eye_b = circle(58.6, 60.6, 1.5)
eye_h = circle(58.0, 60.0, 0.55)
crumbs = [circle(50.2, 61.2, 0.9), circle(51.2, 68.2, 0.7)]
bubbles = [circle(52, 52.5, 1.6), circle(49.3, 48.3, 1.1)]

ICE, ICE_D = "#9FE3FF", "#5BC6F2"
shapes = [
    # (pfad, fill, stroke, strokeWidth, alpha)
    (" ".join(arms), None, ICE, 3.4, 1),
    (" ".join(branches), None, ICE, 2.4, 1),
    (hexa, "#0B2A40", ICE, 2, 1),
    (top, "#E4F7FF", None, 0, 0.95),
    (side, "#7FCFF0", None, 0, 0.95),
    (front, "#B9ECFF", None, 0, 0.95),
]
for b, t, e in mys:
    shapes += [(b, None, "#F2A08A", 1.5, 1), (t, None, "#F2A08A", 0.8, 1), (e, "#2B1B17", None, 0, 1)]
shapes += [
    (front, None, "#FFFFFF", 1.2, 0.9),
    (shine, None, "#FFFFFF", 1.3, 0.9),
    (tail, "#FF7A2F", None, 0, 1),
    (fin_top, "#FF7A2F", None, 0, 1),
    (body, "#FF9A3D", None, 0, 1),
    (stripe, "#FFFFFF", None, 0, 1),
    (stripe2, "#FFFFFF", None, 0, 1),
    (fin_side, "#FF7A2F", None, 0, 1),
    (body, None, "#7A2E0C", 1.1, 0.55),
    (mouth, "#7A2E0C", None, 0, 1),
    (eye_w, "#FFFFFF", None, 0, 1),
    (eye_b, "#14202A", None, 0, 1),
    (eye_h, "#FFFFFF", None, 0, 1),
] + [(c, "#E4F7FF", None, 0, 1) for c in crumbs] + [(c, None, "#BFEFFF", 0.9, 0.9) for c in bubbles]

SC = 0.86
DY = 3
BG_TOP, BG_BOT = "#1B5A80", "#06223A"

# ---- SVG (Web) ----
def svg(rounded=True):
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="18 18 72 72">',
           f'<defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{BG_TOP}"/><stop offset="1" stop-color="{BG_BOT}"/></linearGradient></defs>',
           f'<rect x="18" y="18" width="72" height="72" rx="{16 if rounded else 0}" fill="url(#g)"/>',
           f'<g transform="translate(54 {54+DY}) scale({SC}) translate(-54 -54)">']
    for d, fill, stroke, sw, a in shapes:
        attrs = f'd="{d}" fill="{fill or "none"}"'
        if stroke: attrs += f' stroke="{stroke}" stroke-width="{sw}" stroke-linecap="round" stroke-linejoin="round"'
        if a != 1: attrs += f' opacity="{a}"'
        out.append(f'<path {attrs}/>')
    out.append('</g></svg>')
    return "".join(out)

# ---- Android-Vektor ----
def vector(mono=False):
    L = ['<?xml version="1.0" encoding="utf-8"?>',
         '<!-- Erzeugt von tools/make_icon.py: Schneeflocke + Fisch am Mysis-Frostwürfel -->',
         '<vector xmlns:android="http://schemas.android.com/apk/res/android"',
         '    android:width="108dp" android:height="108dp"',
         '    android:viewportWidth="108" android:viewportHeight="108">',
         f'  <group android:pivotX="54" android:pivotY="54" android:scaleX="{SC}" android:scaleY="{SC}" android:translateY="{DY}">']
    for d, fill, stroke, sw, a in shapes:
        if mono and fill and fill.startswith("#FFF") and not stroke:
            continue
        at = [f'android:pathData="{d}"']
        if fill: at.append(f'android:fillColor="{"#FFFFFFFF" if mono else fill}"')
        if stroke:
            at += [f'android:strokeColor="{"#FFFFFFFF" if mono else stroke}"', f'android:strokeWidth="{sw}"',
                   'android:strokeLineCap="round"', 'android:strokeLineJoin="round"']
        if a != 1:
            at.append(f'android:fillAlpha="{a}"' if fill else f'android:strokeAlpha="{a}"')
        L.append('    <path ' + '\n        '.join(at) + ' />')
    L.append('  </group>')
    L.append('</vector>')
    return "\n".join(L) + "\n"

res = root / 'android/app/src/main/res'
(res / 'drawable/ic_launcher_foreground.xml').write_text(vector(), encoding='utf-8')
(res / 'drawable/ic_launcher_mono.xml').write_text(vector(mono=True), encoding='utf-8')
(res / 'drawable/ic_launcher_bg.xml').write_text(f'''<?xml version="1.0" encoding="utf-8"?>
<shape xmlns:android="http://schemas.android.com/apk/res/android">
    <gradient android:angle="270" android:startColor="{BG_TOP}" android:endColor="{BG_BOT}" />
</shape>
''', encoding='utf-8')
(root / 'tools/icon.svg').write_text(svg(), encoding='utf-8')

ui = root / 'src/web_ui.h'
s = ui.read_text(encoding='utf-8')
s = re.sub(r'static const char ICON_SVG\[\] = R"SVG\(.*?\)SVG";',
           lambda m: 'static const char ICON_SVG[] = R"SVG(' + svg() + ')SVG";', s, count=1, flags=re.S)
ui.write_text(s, encoding='utf-8')
print("Icon geschrieben")
