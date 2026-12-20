#!/usr/bin/env python3
"""Baut die Aquarien-Startseite der App (android/app/src/main/assets/hub.html) aus tools/hub_template.html.
CSS, Meeres-Hintergrund und die Logos von Frostfutter- und Plankton-Automat kommen aus src/web_ui.h,
damit App und Weboberfläche gleich aussehen."""
import base64, pathlib, re
root = pathlib.Path(__file__).resolve().parent.parent
src = (root / 'src' / 'web_ui.h').read_text(encoding='utf-8')
html = src.split('R"HTML(')[1].split(')HTML"')[0]
css = html.split('<style>\n', 1)[1].split('</style>', 1)[0].rstrip('\n')
sea = re.search(r'<div id="sea">.*?</div>', html, re.S).group(0)
icons = [m.split(')SVG"')[0] for m in src.split('R"SVG(')[1:3]]
uri = lambda s: 'data:image/svg+xml;base64,' + base64.b64encode(s.encode()).decode()
t = (root / 'tools' / 'hub_template.html').read_text(encoding='utf-8')
t = t.replace('{{CSS}}', css).replace('{{SEA}}', sea).replace('{{ICON_FF}}', uri(icons[0])).replace('{{ICON_PL}}', uri(icons[1]))
rm = 'data:image/jpeg;base64,' + base64.b64encode((root / 'tools' / 'reefmanager_icon.jpg').read_bytes()).decode()
t = t.replace('{{ICON_RM}}', rm)
assert '{{' not in t
(root / 'android' / 'app' / 'src' / 'main' / 'assets' / 'hub.html').write_text(t, encoding='utf-8')
print('hub.html geschrieben,', len(t), 'Bytes')
