# FCP SISSY · quattro proposte di simbolo (10/12/2026) da scegliere con Feliciano. Tutte disegnate qui (niente font di
# sistema): A calligrafica a punta larga, B cammeo con perle, C filo di perle, D S con cuore. Scrive proposte-logo.html.
# uso (da VIXER): python3 -I brand/sissy/proposte-logo.py
import math, os
D = os.path.dirname(os.path.abspath(__file__))
ROSA, CELESTE, LILLA, PERLA, ORO, PRUGNA = '#F4A9C8', '#9ED3F2', '#C9B6EE', '#FFF7FA', '#F1CF86', '#3D2E4F'
DEEP = ('#E57FB0', '#A98BE0', '#6CB4E6')

def grad(i, deep):
    a, b, c = DEEP if deep else (ROSA, LILLA, CELESTE)
    return (f'<linearGradient id="{i}" gradientUnits="userSpaceOnUse" x1="30" y1="30" x2="170" y2="200"><stop offset="0" stop-color="{a}"/>'
            f'<stop offset=".55" stop-color="{b}"/><stop offset="1" stop-color="{c}"/></linearGradient>')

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
        taper = min(1, i / 10, (n - 1 - i) / 10)
        w = wmin + (w - wmin) * taper
        nx, ny = -math.sin(th), math.cos(th)
        L.append((x + nx * w / 2, y + ny * w / 2)); R.append((x - nx * w / 2, y - ny * w / 2))
    poly = L + R[::-1]
    return 'M' + ' L'.join(f'{x:.1f} {y:.1f}' for x, y in poly) + 'Z'

def star(cx, cy, r, c, k=0.36):
    p = []
    for i in range(4):
        a = -math.pi / 2 + i * math.pi / 2; b = a + math.pi / 4
        if i == 0: p.append(f'M{cx + r * math.cos(a):.1f} {cy + r * math.sin(a):.1f}')
        p.append(f'Q{cx + r * k * math.cos(b):.1f} {cy + r * k * math.sin(b):.1f} {cx + r * math.cos(a + math.pi / 2):.1f} {cy + r * math.sin(a + math.pi / 2):.1f}')
    return f'<path d="{" ".join(p)}Z" fill="{c}"/>'

def tiara(cx, by, w, gold, sw=5):  # piccolo diadema: base ad arco, tre punte, perle e stella centrale
    h = w * 0.42; x0, x1 = cx - w / 2, cx + w / 2
    s = (f'<g fill="none" stroke="{gold}" stroke-width="{sw}" stroke-linecap="round" stroke-linejoin="round">'
         f'<path d="M{x0} {by}Q{cx} {by - 6} {x1} {by}"/>'
         f'<path d="M{x0} {by}L{x0 + w*.06} {by - h*.75}L{cx - w*.2} {by - h*.35}L{cx} {by - h}L{cx + w*.2} {by - h*.35}L{x1 - w*.06} {by - h*.75}L{x1} {by}"/></g>')
    s += f'<circle cx="{x0 + w*.06}" cy="{by - h*.75 - 3}" r="{sw*.75}" fill="{gold}"/><circle cx="{x1 - w*.06}" cy="{by - h*.75 - 3}" r="{sw*.75}" fill="{gold}"/>'
    return s + star(cx, by - h - 7, sw * 1.9, gold)

def A(c, gold, pearl, deep):  # calligrafica a punta larga, diadema inclinato sulla testa della S
    return (f'<path d="{nib(SPINE)}" fill="{c}"/>'
            f'<g transform="rotate(-14 104 40)">{tiara(104, 40, 52, gold)}</g>' + star(168, 150, 9, gold) + star(34, 116, 6, gold))

def B(c, gold, pearl, deep):  # cammeo: ovale con bordo di perle, S calligrafica dentro, corona in cima
    s = f'<ellipse cx="100" cy="118" rx="74" ry="86" fill="none" stroke="{c}" stroke-width="5"/>'
    for k in range(36):
        a = k / 36 * 2 * math.pi
        s += f'<circle cx="{100 + 84 * math.cos(a):.1f}" cy="{118 + 96 * math.sin(a):.1f}" r="3.6" fill="{pearl}"/>'
    s += f'<g transform="translate(100 120) scale(.62) translate(-98 -118)"><path d="{nib(SPINE, 32, 4)}" fill="{c}"/></g>'
    return s + tiara(100, 26, 58, gold, 5.5)

def C(c, gold, pearl, deep):  # filo di perle: la S fatta di perle che crescono verso il centro
    pts = SPINE; n = len(pts); s = ''
    # campiona a distanza costante
    acc, last, seq = 0, pts[0], [pts[0]]
    for p in pts[1:]:
        acc += math.dist(p, last); last = p
        if acc >= 13: seq.append(p); acc = 0
    m = len(seq)
    for i, (x, y) in enumerate(seq):
        r = 4 + 5.5 * math.sin(math.pi * (i + .5) / m)
        s += f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="{c}"/><circle cx="{x - r*.3:.1f}" cy="{y - r*.3:.1f}" r="{r*.32:.1f}" fill="#fff" opacity=".7"/>'
    return s + f'<g transform="rotate(-14 106 34)">{tiara(106, 34, 50, gold)}</g>' + star(170, 150, 8, gold)

def Dh(c, gold, pearl, deep):  # S calligrafica con un cuore al posto della coda
    sp = SPINE[:-14]
    x, y = sp[-1]
    heart = (f'<path transform="translate({x - 2:.1f} {y + 2:.1f}) rotate(-35) scale(.9)" d="M0 6C-6 -4 -20 -2 -20 9C-20 19 -8 25 0 33C8 25 20 19 20 9C20 -2 6 -4 0 6Z" fill="{c}"/>')
    return f'<path d="{nib(sp)}" fill="{c}"/>' + heart + f'<g transform="rotate(-14 104 40)">{tiara(104, 40, 52, gold)}</g>' + star(168, 140, 8, gold)

def word(c, st):
    S = 'M98 30C88 18 72 12 56 12C30 12 14 26 14 46C14 92 104 70 104 112C104 134 86 148 58 148C38 148 20 140 10 126'
    return (f'<g fill="none" stroke="{c}" stroke-width="24" stroke-linecap="round" stroke-linejoin="round">'
            f'<path d="{S}"/><path d="M156 62V148"/><path d="{S}" transform="translate(196 0)"/><path d="{S}" transform="translate(330 0)"/>'
            '<path d="M466 12L516 80L566 12M516 80V148"/></g>' + star(156, 24, 20, st))

def card(fn, key, dark):
    gid = f'g{key}{int(dark)}'
    c = f'url(#{gid})'
    gold = ORO if dark else '#E2A93B'
    bg = PRUGNA if dark else '#FDF3F8'
    sym = fn(c, gold, PERLA if dark else '#FFFFFF', not dark)
    w = PERLA if dark else PRUGNA
    fam = '#A898BC' if dark else '#7A6A8E'
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 900 250" width="450" height="125"><defs>{grad(gid, not dark)}</defs>'
            f'<rect width="900" height="250" rx="24" fill="{bg}"/><g transform="translate(30 14)">{sym}</g>'
            f'<g transform="translate(270 34)">{word(w, gold)}<text x="14" y="200" fill="{fam}" font-family="Raleway, Inter, Helvetica, Arial, sans-serif" '
            f'font-weight="700" font-size="18" letter-spacing="5">FELICIANO CHIRIACO PLUGINS</text></g></svg>')

def icon(fn, key):
    gid = f'i{key}'
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 220 220" width="96" height="96"><defs><linearGradient id="{gid}" x1="0" y1="0" x2="1" y2="1">'
            f'<stop offset="0" stop-color="{ROSA}"/><stop offset=".55" stop-color="{LILLA}"/><stop offset="1" stop-color="{CELESTE}"/></linearGradient></defs>'
            f'<rect x="4" y="4" width="212" height="212" rx="48" fill="url(#{gid})"/><g transform="translate(14 6)">{fn("#FFFFFF", "#F6D58E", "#FFFFFF", False)}</g></svg>')

P = [('A', 'Calligrafica', 'S a penna larga, pieni e fili come una firma da fiaba; diadema inclinato sulla testa della S, due stelline.', A),
     ('B', 'Cammeo', 'S calligrafica dentro un cammeo ovale con il bordo di perle, corona in cima: come una spilla da principessa.', B),
     ('C', 'Filo di perle', 'La S fatta di perle che crescono verso il centro; diadema sopra. Leggera e preziosa.', C),
     ('D', 'Cuore', 'S calligrafica con la coda che finisce in un cuore; diadema sopra.', Dh)]
def big(fn, key):
    gid = f'b{key}'
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 200 220" width="160" height="176"><defs>{grad(gid, False)}</defs>'
            f'<rect width="200" height="220" rx="18" fill="{PRUGNA}"/><g transform="translate(0 8)">{fn(f"url(#{gid})", ORO, PERLA, False)}</g></svg>')
bigrow = '<div class="r" style="margin-bottom:22px">' + ''.join(f'<div style="text-align:center">{big(f, k)}<div>{k}</div></div>' for k, t, d, f in P) + '</div>'
rows = bigrow + ''.join(f'<div class="p"><h2>{k} · {t}</h2><p>{d}</p><div class="r">{card(f, k, True)}{card(f, k, False)}{icon(f, k)}</div></div>' for k, t, d, f in P)
html = ('<!doctype html><meta charset="utf-8"><title>FCP SISSY · proposte di logo</title><style>body{margin:0;background:#241a30;color:#F3EFE8;font:15px Inter,Helvetica,Arial,sans-serif}'
        '.w{padding:24px 30px}h1{font:700 13px Raleway,Helvetica;letter-spacing:.3em;color:#C9B6EE;margin:0 0 14px}h2{font:700 15px Helvetica;margin:0;color:#F4A9C8}'
        'p{margin:4px 0 10px;color:#d8d0e4;font-size:13px}.p{margin-bottom:18px}.r{display:flex;flex-wrap:wrap;gap:16px;align-items:center}</style>'
        f'<div class="w"><h1>FCP SISSY — PROPOSTE DI LOGO</h1>{rows}</div>')
open(os.path.join(D, 'proposte-logo.html'), 'w', encoding='utf-8').write(html)
print('proposte-logo.html')
