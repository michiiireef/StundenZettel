// Darstellung der App: Farbe für Zahlen/Akzente, Schriftfarbe, Schrift-Schatten.
// Wird auf der Startseite und (von der App eingefügt) auf den Seiten der Automaten angewendet.
window.ffTheme = function (t) {
  t = t || {};
  var r = document.documentElement, st = document.getElementById('ffTheme');
  if (!st) { st = document.createElement('style'); st.id = 'ffTheme'; (document.head || r).appendChild(st); }
  function hx(h) { h = String(h).replace('#', ''); return [0, 2, 4].map(function (i) { return parseInt(h.substr(i, 2), 16) || 0; }); }
  function lum(h) { var c = hx(h).map(function (v) { v /= 255; return v <= .03928 ? v / 12.92 : Math.pow((v + .055) / 1.055, 2.4); }); return .2126 * c[0] + .7152 * c[1] + .0722 * c[2]; }
  var css = '', ok = /^#[0-9a-fA-F]{6}$/;
  if (ok.test(t.acc || '')) {
    var a = hx(t.acc), d = 'rgb(' + a.map(function (v) { return Math.round(v * .72); }).join(',') + ')';
    css += ':root{--acc:' + t.acc + ';--acc2:' + d + '}';
    css += 'button.p,.seg label:has(input:checked),.feedbtn{color:' + (lum(t.acc) < .3 ? '#fff' : '#02202e') + '}';
  }
  if (ok.test(t.txt || '')) {
    var c = hx(t.txt).join(',');
    css += ':root{--txt:' + t.txt + ';--mut:rgba(' + c + ',.72)}body{color:' + t.txt + '}';
  }
  if (t.shadow) css += 'body{text-shadow:0 1px 2px rgba(0,0,0,.9),0 0 10px rgba(0,0,0,.5)}input,select,textarea{text-shadow:none}';
  st.textContent = css;
};
