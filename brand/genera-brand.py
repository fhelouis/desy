# FCP DESY · brand kit (10/12/2026; fino alla 1.0.0 il plugin si chiamava SISSY, rinominato l'11/12/2026), nello stile dei plugin FCP:
# simbolo disegnato a sinistra, logotipo a tratto continuo arrotondato, riga di famiglia "FELICIANO CHIRIACO PLUGINS".
# Simbolo (proposta A, scelta da Feliciano il 10/12/2026): la S, cioe' la esse che il de-esser doma, calligrafica a penna
# larga, pieni e fili come una firma da fiaba (disegnata qui, niente font), con un diadema inclinato sulla testa della S
# e due stelline; una stellina anche sul braccio della Y del logotipo.
# Palette pastello: Rosa e Celeste (sfumatura), Lilla, Perla, Oro chiaro per diadema e stelle, Prugna per le scritte.
# uso (da VIXER): python3 -I brand/desy/genera-brand.py ; PNG: Electron ../brand/desy/genera-png.js (da FCP-VIXER-app)
import math, os, sys; D = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(D)); from _kit import svg, icon, build, CREAM
ROSA, CELESTE, LILLA, PERLA, ORO, PRUGNA, MIST = '#F4A9C8', '#9ED3F2', '#C9B6EE', '#FFF7FA', '#F1CF86', '#3D2E4F', '#A898BC'
def GR(i='ssg', x1=40, y1=40, x2=170, y2=190, deep=False):  # deep: piu' carica, per i fondi chiari (pannello, logo su chiaro)
    a, b, c = ('#E57FB0', '#A98BE0', '#6CB4E6') if deep else (ROSA, LILLA, CELESTE)
    return (f'<linearGradient id="{i}" gradientUnits="userSpaceOnUse" x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}"><stop offset="0" stop-color="{a}"/>'
            f'<stop offset=".55" stop-color="{b}"/><stop offset="1" stop-color="{c}"/></linearGradient>')
def star(cx, cy, r, c, k=0.36):  # stellina a quattro punte, lati incurvati
    p = []
    for i in range(4):
        a = -math.pi / 2 + i * math.pi / 2; b = a + math.pi / 4
        if i == 0: p.append(f'M{cx + r * math.cos(a):.1f} {cy + r * math.sin(a):.1f}')
        p.append(f'Q{cx + r * k * math.cos(b):.1f} {cy + r * k * math.sin(b):.1f} {cx + r * math.cos(a + math.pi / 2):.1f} {cy + r * math.sin(a + math.pi / 2):.1f}')
    return f'<path d="{" ".join(p)}Z" fill="{c}"/>'
def bez(p0, p1, p2, p3, n=60):
    out = []
    for k in range(n + 1):
        t = k / n; u = 1 - t
        out.append((u**3*p0[0] + 3*u*u*t*p1[0] + 3*u*t*t*p2[0] + t**3*p3[0], u**3*p0[1] + 3*u*u*t*p1[1] + 3*u*t*t*p2[1] + t**3*p3[1]))
    return out
# linea centrale della S (tre curve), dall'alto a destra al basso a sinistra
SPINE = bez((150, 62), (128, 34), (66, 36), (62, 78)) + bez((62, 78), (58, 120), (146, 112), (142, 158))[1:] + bez((142, 158), (138, 200), (66, 204), (48, 168))[1:]
def nib(pts, wmax=30, wmin=3.5, pen=math.radians(-40)):
    # penna a punta larga: lo spessore dipende dall'angolo del tratto rispetto alla penna; estremita' assottigliate
    L, R = [], []
    n = len(pts)
    for i, (x, y) in enumerate(pts):
        a, b = pts[max(0, i - 1)], pts[min(n - 1, i + 1)]
        th = math.atan2(b[1] - a[1], b[0] - a[0])
        w = wmin + (wmax - wmin) * abs(math.sin(th - pen))
        w = wmin + (w - wmin) * min(1, i / 10, (n - 1 - i) / 10)
        nx, ny = -math.sin(th), math.cos(th)
        L.append((x + nx * w / 2, y + ny * w / 2)); R.append((x - nx * w / 2, y - ny * w / 2))
    return 'M' + ' L'.join(f'{x:.1f} {y:.1f}' for x, y in L + R[::-1]) + 'Z'
S_PATH = nib(SPINE)
def tiara(cx, by, w, gold, sw=5):  # diadema: base ad arco, tre punte, perle e stella centrale
    h = w * 0.42; x0, x1 = cx - w / 2, cx + w / 2
    s = (f'<g fill="none" stroke="{gold}" stroke-width="{sw}" stroke-linecap="round" stroke-linejoin="round">'
         f'<path d="M{x0} {by}Q{cx} {by - 6} {x1} {by}"/>'
         f'<path d="M{x0} {by}L{x0 + w*.06:.1f} {by - h*.75:.1f}L{cx - w*.2:.1f} {by - h*.35:.1f}L{cx} {by - h:.1f}L{cx + w*.2:.1f} {by - h*.35:.1f}L{x1 - w*.06:.1f} {by - h*.75:.1f}L{x1} {by}"/></g>')
    s += f'<circle cx="{x0 + w*.06:.1f}" cy="{by - h*.75 - 3:.1f}" r="{sw*.75}" fill="{gold}"/><circle cx="{x1 - w*.06:.1f}" cy="{by - h*.75 - 3:.1f}" r="{sw*.75}" fill="{gold}"/>'
    return s + star(cx, by - h - 7, sw * 1.9, gold)
def sym(c, gold=ORO, pearl=PERLA):  # simbolo 200 x 210: S calligrafica, diadema inclinato, due stelline
    return (f'<path d="{S_PATH}" fill="{c}"/><g transform="rotate(-14 104 40)">{tiara(104, 40, 52, gold)}</g>'
            + star(168, 150, 9, gold) + star(34, 116, 6, gold))
def word(c, st):  # DESY, tratto 24, altezza 12..148 (stesso tratto e stessa S del logotipo della 1.0.0); stellina sul braccio della Y
    S = 'M98 30C88 18 72 12 56 12C30 12 14 26 14 46C14 92 104 70 104 112C104 134 86 148 58 148C38 148 20 140 10 126'
    return (f'<g fill="none" stroke="{c}" stroke-width="24" stroke-linecap="round" stroke-linejoin="round">'
            '<path d="M14 12V148H50C100 148 128 118 128 80C128 42 100 12 50 12Z"/>'
            '<path d="M252 12H172V148H252M172 80H238"/>'
            f'<path d="{S}" transform="translate(282 0)"/>'
            '<path d="M424 12L474 80L524 12M474 80V148"/></g>' + star(556, 22, 16, st))
FAM = '<text x="14" y="200" fill="{c}" font-family="Raleway, Inter, Helvetica, Arial, sans-serif" font-weight="700" font-size="18" letter-spacing="5">FELICIANO CHIRIACO PLUGINS</text>'
def logo(c, w, st, fam, bg=None, gold=ORO, pearl=PERLA, deep=False):
    return svg(900, 250, f'<g transform="translate(24 22)">{sym(c, gold, pearl)}</g><g transform="translate(270 30)">{word(w, st)}{FAM.format(c=fam)}</g>', bg, GR(deep=deep))
def panel(w, st, deep):  # titolo del pannello: simbolo + scritta, senza riga di famiglia
    return svg(830, 210, f'<g>{sym("url(#ssgP)", "#E2A93B" if deep else ORO, "#FFFFFF")}</g><g transform="translate(232 26)">{word(w, st)}</g>', None, GR('ssgP', deep=deep))
ICO = (f'<linearGradient id="ib" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="{ROSA}"/><stop offset=".55" stop-color="{LILLA}"/>'
       f'<stop offset="1" stop-color="{CELESTE}"/></linearGradient>')
files = {
 'desy-logo-dark.svg': logo('url(#ssg)', PERLA, ORO, MIST, PRUGNA), 'desy-logo-light.svg': logo('url(#ssg)', PRUGNA, '#E2A93B', '#7A6A8E', PERLA, '#E2A93B', '#FFFFFF', True),
 'desy-logo-mono-light.svg': logo(CREAM, CREAM, CREAM, CREAM, None, CREAM, PRUGNA), 'desy-logo-mono-dark.svg': logo(PRUGNA, PRUGNA, PRUGNA, PRUGNA, None, PRUGNA, '#FFFFFF'),
 'desy-symbol.svg': svg(200, 210, sym('url(#ssg)'), None, GR()),
 'desy-logo-panel.svg': panel(PERLA, ORO, False),
 'desy-logo-panel-engraved.svg': panel(PRUGNA, '#E2A93B', True),   # sul pannello pastello della grafica
 'desy-icon.svg': svg(1024, 1024, '<filter id="ks" x="-10%" y="-10%" width="120%" height="130%"><feDropShadow dx="0" dy="10" stdDeviation="14" flood-color="#000" flood-opacity=".3"/></filter>'
                   '<filter id="ss" x="-20%" y="-20%" width="140%" height="140%"><feDropShadow dx="0" dy="6" stdDeviation="8" flood-color="#6B4E8A" flood-opacity=".35"/></filter>'
                   '<rect x="100" y="100" width="824" height="824" rx="185" fill="url(#ib)" filter="url(#ks)"/>'
                   f'<g transform="translate(222 200) scale(2.9)" filter="url(#ss)">{sym("#FFFFFF", "#F6D58E", "#FFFFFF")}</g>', None, ICO),
}
build(D, 'desy', 'FCP DESY', files, [('Rosa', ROSA, 'inizio della sfumatura, LED, accento'), ('Lilla', LILLA, 'centro della sfumatura, orecchie del rack'),
  ('Celeste', CELESTE, 'fine della sfumatura, LED della T'), ('Perla', PERLA, 'perle, manopole, pannello'), ('Oro chiaro', ORO, 'diadema, stelle'),
  ('Prugna', PRUGNA, 'scritte, display, fondo scuro'), ('Mist', MIST, 'testo secondario')],
 'Simbolo: la S, la esse che il de-esser doma, calligrafica a penna larga (pieni e fili, come una firma), con un diadema '
 'd\'oro chiaro inclinato sulla testa della S e due stelline; una stellina anche sul braccio della Y. '
 'Logotipo DESY a tratto continuo arrotondato come gli altri plugin FCP; '
 'riga di famiglia Raleway 700 maiuscola. Palette pastello: Rosa -> Lilla -> Celeste, Perla, Oro chiaro, Prugna per le scritte. '
 'Grafica: pannello pastello rosa e celeste laccato, orecchie lilla, manopole perla con gonna rosa-celeste, scritte prugna, '
 'LED rosa (S) e celeste (T), display prugna. Icona macOS: fondo sfumato rosa-lilla-celeste, S calligrafica bianca con diadema.', ink=PRUGNA)
