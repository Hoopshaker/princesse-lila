#!/usr/bin/env python3
"""Dessine toutes les images du jeu, en pixel art (pycairo + Pillow).

Un pixel dessiné = 2 pixels de l'écran de la Vita. Les dessins sont décrits en
pixels d'écran (960x544) puis tracés à l'échelle 1/2, sans lissage.
Sorties : images/atlas.bmp et src/images.h (personnages, sols, objets),
images/fond<monde>_<plan>.bmp (ciel, lointain, proche), sce_sys/ (LiveArea).

    python3 tools/gen_images.py            tout régénérer
    python3 tools/gen_images.py --planche planche.png   aperçu de l'atlas
"""
import math, os, random, sys
import cairo
from PIL import Image
RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
pi = math.pi
INK = '#3c2340'

# ------------------------------------------------------------------ outils
def rgb(h): return tuple(int(h[i:i+2], 16)/255 for i in (1, 3, 5)) if isinstance(h, str) else h
def mix(a, b, k): return tuple(x+(y-x)*k for x, y in zip(rgb(a), rgb(b)))
def dark(c, k=.42): return mix(c, '#3a1f4d', k)
def light(c, k=.3): return mix(c, '#ffffff', k)
def lin(y0, y1, *cs, n=5, horiz=False):
    """Dégradé en n bandes franches (pas de fondu : c'est du pixel art)."""
    g = cairo.LinearGradient(y0, 0, y1, 0) if horiz else cairo.LinearGradient(0, y0, 0, y1)
    for i in range(n):
        p = i/(n-1)*(len(cs)-1); j = min(int(p), len(cs)-2); k = mix(cs[j], cs[j+1], p-j)
        g.add_color_stop_rgb(i/n, *k); g.add_color_stop_rgb((i+1)/n, *k)
    return g
def paint(c, fill, line=None, lw=2.4, a=1):
    if isinstance(fill, cairo.Pattern): c.set_source(fill)
    else: c.set_source_rgba(*rgb(fill), a)
    if line is None: c.fill(); return
    c.fill_preserve(); c.set_source_rgb(*rgb(line)); c.set_line_width(lw); c.set_line_join(cairo.LINE_JOIN_ROUND); c.stroke()
def px(c, x, y, w, h, col, a=1): c.new_path(); c.rectangle(x, y, w, h); paint(c, col, a=a)
def ell(c, x, y, rx, ry, rot=0): c.new_path(); c.save(); c.translate(x, y); c.rotate(rot); c.scale(rx, ry); c.arc(0, 0, 1, 0, 2*pi); c.restore()
def rr(c, x, y, w, h, r):
    c.new_path(); c.arc(x+w-r, y+r, r, -pi/2, 0); c.arc(x+w-r, y+h-r, r, 0, pi/2); c.arc(x+r, y+h-r, r, pi/2, pi); c.arc(x+r, y+r, r, pi, 1.5*pi); c.close_path()
def tri(c, *p):
    c.new_path(); c.move_to(*p[0])
    for q in p[1:]: c.line_to(*q)
    c.close_path()
def line(c, pts, col, w):
    c.new_path(); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_ROUND); c.move_to(*pts[0])
    if len(pts) == 4: c.curve_to(*pts[1], *pts[2], *pts[3])
    else:
        for p in pts[1:]: c.line_to(*p)
    c.set_source_rgb(*rgb(col)); c.set_line_width(w); c.stroke()
def limb(c, pts, col, w): line(c, pts, dark(col, .4), w+3.2); line(c, pts, col, w)

# ------------------------------------------------------------- personnages
def lila(c, pieds=((-7, 0), (7, 0)), mains=((-20, -27), (20, -27)), vent=0, up=0, bouche='sourire', yeux='ouverts', bob=0):
    """La princesse ; l'origine est au milieu des pieds, elle regarde à droite."""
    peau, hair, pink = '#ffd9bd', '#7d4a2e', '#f573b0'; hl = dark(hair, .5); v = vent
    for i, (fx, fy) in enumerate(pieds):
        limb(c, [((-6, 6)[i], -14+bob), (fx, fy-5)], '#fff4fa', 5.5)
        ell(c, fx+2, fy-3.2, 7, 4.3); paint(c, '#c23a86', dark('#c23a86', .5), 2)
    c.save(); c.translate(0, bob)
    c.new_path(); c.move_to(12, -82); c.curve_to(-14, -96, -27, -78, -22-v*.3, -62)
    c.curve_to(-22-v, -50, -34-v, -46+up, -28-v*1.6, -32+up); c.curve_to(-20-v, -24+up, -10, -32+up, -8, -44)
    c.line_to(12, -44); c.curve_to(22, -50, 22, -76, 12, -82); c.close_path(); paint(c, lin(-90, -28, '#8f5737', '#6b3c26', n=3), hl)
    line(c, [(-20, -62), (-20, -54), (-27-v, -48+up), (-24-v, -38+up)], '#a86c47', 2)
    limb(c, [(-10, -42), mains[0]], peau, 5)
    c.new_path(); c.move_to(-8.5, -48); c.curve_to(-10, -34, -24, -24, -28, -11); n = 6; w = 56/n
    for i in range(n): x0 = -28+w*i; c.curve_to(x0+1, -5, x0+w-1, -5, x0+w, -11)
    c.curve_to(24, -24, 10, -34, 8.5, -48); c.close_path(); paint(c, lin(-48, -6, '#ff95c8', pink, '#e0529a'), dark(pink, .45))
    px(c, -24, -14, 48, 4, '#ffd3e8'); px(c, -26, -10, 52, 2, '#ffd3e8')
    for sx, sy in ((-14, -20), (0, -22), (12, -20)): px(c, sx, sy, 2, 2, '#fff0a8')
    px(c, -8, -38, 16, 2, '#c23a86'); px(c, -2, -40, 4, 4, '#ffe27a')
    limb(c, [(10, -42), mains[1]], peau, 5)
    for sx in (-11, 11): ell(c, sx, -43.5, 6.5, 5.8); paint(c, '#ffc2df', dark(pink, .4), 2)
    ell(c, 2, -66, 17.5, 16); paint(c, '#ffdec5', dark(peau, .45), 2)
    c.new_path(); c.move_to(-17, -60); c.curve_to(-22, -84, -2, -88, 4, -86); c.curve_to(18, -86, 22, -74, 19.5, -62)
    c.curve_to(17, -68, 14, -73, 9, -76); c.curve_to(3, -71, -6, -70, -11, -71); c.curve_to(-14, -68, -16, -64, -17, -60); c.close_path()
    paint(c, lin(-88, -62, '#9a6040', '#7d4a2e', n=3), hl, 2); px(c, -10, -80, 8, 2, '#c08660')
    px(c, -12, -70, 28, 14, '#ffdec5'); px(c, -10, -56, 24, 4, '#ffdec5'); px(c, -8, -72, 8, 2, '#ffdec5'); px(c, 10, -72, 6, 2, '#ffdec5')
    for ex in (-6, 8):
        if yeux == 'heureux': px(c, ex-2, -64, 2, 2, INK); px(c, ex, -66, 4, 2, INK); px(c, ex+4, -64, 2, 2, INK)
        elif yeux == 'fermes': px(c, ex-2, -64, 6, 2, INK)
        else: px(c, ex, -70, 4, 10, INK); px(c, ex, -70, 2, 4, '#ffffff'); px(c, ex+2, -62, 2, 2, '#9a62a8')
    px(c, -12, -60, 4, 2, '#ff9db0'); px(c, 12, -60, 4, 2, '#ff9db0'); r = '#b8405c'
    if bouche == 'rire': px(c, -2, -60, 8, 4, r); px(c, 0, -56, 4, 2, '#ff8fa3')
    elif bouche == 'oh': px(c, 0, -58, 4, 4, r)
    else: px(c, -2, -58, 2, 2, r); px(c, 0, -56, 4, 2, r); px(c, 4, -58, 2, 2, r)
    couronne(c, 2, -82); c.restore()
def couronne(c, x, y):
    c.save(); c.translate(x, y); o = '#a8641c'
    tri(c, (-11, 0), (-14, -14), (-6, -8), (0, -18), (6, -8), (14, -14), (11, 0)); paint(c, lin(-18, 0, '#fff09a', '#ffc933', '#f0a020', n=3), o, 2)
    px(c, -2, -8, 4, 6, '#ef3f86'); px(c, -2, -20, 4, 4, '#7fd4ff'); px(c, -16, -16, 4, 4, '#ff8ac2'); px(c, 12, -16, 4, 4, '#ff8ac2'); c.restore()
def chat(c, f=0, joie=False):
    o = '#ffb45e'; d = dark(o, .5); q = 4 if f else 0
    limb(c, [(-15, -12), (-30, -14), (-20, -32-q), (-30, -36-q)], o, 5)
    for i, lx in enumerate((-11, -4, 7, 13)): s = (4 if (i+f) % 2 else -2) if not joie else 0; limb(c, [(lx, -8), (lx+s, -2)], o, 4.5)
    ell(c, 0, -14, 17, 10); paint(c, lin(-24, -4, '#ffc983', '#f79b43', n=3), d, 2)
    for a in (-6, 0): px(c, a, -24, 2, 8, '#de7b2c')
    tri(c, (4, -32), (5, -47), (14, -38)); paint(c, o, d, 2); tri(c, (19, -38), (28, -47), (28, -31)); paint(c, o, d, 2)
    ell(c, 16, -28, 14, 12); paint(c, '#ffc07a', d, 2)
    for e in (10, 20):
        if joie: px(c, e-2, -28, 2, 2, INK); px(c, e, -30, 2, 2, INK); px(c, e+2, -28, 2, 2, INK)
        else: px(c, e, -32, 2, 6, INK)
    px(c, 14, -26, 4, 2, '#e2607a'); px(c, 12, -22, 2, 2, d); px(c, 14, -24, 4, 2, d); px(c, 18, -22, 2, 2, d)
def escargot(c, f=0, coquille=False):
    """Regarde à droite."""
    b = '#bfe58a'; c.save(); c.scale(-1, 1); q = 2*f
    if not coquille:
        for e in (-30, -20): limb(c, [(e+4, -14), (e+2, -32-q)], b, 2.5); px(c, e-2, -40-q, 8, 8, '#ffffff'); px(c, e, -38-q, 2, 6, INK)
        c.new_path(); c.move_to(-30, -4); c.curve_to(-34, -22, -14, -26, -10, -11); c.line_to(18, -9); c.curve_to(26, -8, 30-q, -2, 32-q, 0); c.line_to(-26, 0); c.close_path(); paint(c, lin(-24, 0, '#d9f5a6', '#9fce6c', n=3), dark(b, .5), 2)
        px(c, -28, -10, 2, 2, '#4c7a35'); px(c, -26, -8, 4, 2, '#4c7a35'); px(c, -22, -10, 2, 2, '#4c7a35')
    ell(c, 6, -22, 20, 19); paint(c, lin(-42, -3, '#ffc078', '#f08a4b', n=4), dark('#f08a4b', .5), 2.2)
    line(c, [(6+(15-i*.42)*math.cos(i*.42+2.5), -22+(14-i*.4)*math.sin(i*.42+2.5)) for i in range(33)], '#b85a34', 2.6); c.restore()
def crabe(c, f=0, ko=False):
    r = '#ff7f6b'; d = dark(r, .5); q = 2 if f else -2
    for k in (-1, 1):
        for i, a in enumerate((10, 17, 23)): limb(c, [(k*a*.7, -10), (k*(a+5)+(q if i % 2 else -q), -1)], r, 3)
        limb(c, [(k*18, -16), (k*30, -26-q*k)], r, 4); ell(c, k*32, -32-q*k, 9, 8); paint(c, r, d, 2); px(c, k*32-2, -42-q*k, 4, 8, d)
        limb(c, [(k*7, -24), (k*8, -34)], r, 2.6)
    for e in (-12, 4):
        px(c, e-2, -42, 12, 12, d); px(c, e, -40, 8, 8, '#ffffff')
        if ko: px(c, e, -38, 8, 2, INK)
        else: px(c, e+4, -40, 2, 6, INK)
    ell(c, 0, -15, 23, 14); paint(c, lin(-30, -2, '#ffa08c', '#ef5f55', n=3), d, 2.2)
    px(c, -6, -14, 2, 2, INK); px(c, -4, -12, 8, 2, INK); px(c, 4, -14, 2, 2, INK); px(c, -16, -14, 4, 2, '#ffc9b8'); px(c, 12, -14, 4, 2, '#ffc9b8')
def pingouin(c, f=0, ko=False):
    """Glisse sur le ventre, vers la droite."""
    n = '#4b5a8f'; d = '#262b55'; q = 2*f
    tri(c, (-20, -12), (-36, -20), (-32, -4)); paint(c, '#ffb13d', dark('#ffb13d'), 2)
    ell(c, -2, -16, 26, 15); paint(c, lin(-31, -1, '#6a7cb8', n, n=3), d, 2.2)
    ell(c, 2, -9, 20, 8); paint(c, '#ffffff'); line(c, [(-6, -18), (-16, -26-q)], d, 9); line(c, [(-6, -18), (-16, -26-q)], n, 5)
    ell(c, 24, -25-q, 14, 13); paint(c, n, d, 2.2); ell(c, 28, -23-q, 9, 9); paint(c, '#ffffff')
    if ko: px(c, 26, -26-q, 8, 2, INK)
    else: px(c, 28, -30-q, 4, 8, INK); px(c, 28, -30-q, 2, 2, '#ffffff')
    tri(c, (36, -26-q), (48, -21-q), (36, -17-q)); paint(c, '#ffb13d', dark('#ffb13d'), 2); px(c, 22, -20-q, 4, 2, '#ffa9b8')
def chauve(c, f=0):
    p = '#a77bdb'; d = '#47307a'; u = (-12, 0, 12)[f]
    for k in (-1, 1):
        c.new_path(); c.move_to(k*8, -4); c.curve_to(k*18, -14+u, k*30, -16+u, k*40, -6+u); c.curve_to(k*33, -6+u, k*32, -2+u*.7, k*30, 5+u*.6); c.curve_to(k*26, 0+u*.3, k*20, 0, k*18, 7); c.curve_to(k*14, 2, k*10, 4, k*8, 6); c.close_path(); paint(c, '#8257bd', d, 2)
        tri(c, (k*3, -12), (k*11, -24), (k*13, -8)); paint(c, p, d, 2)
    ell(c, 0, 0, 15, 14); paint(c, lin(-14, 14, '#c3a0ee', p, n=3), d, 2)
    for e in (-8, 4): px(c, e, -6, 4, 8, INK); px(c, e, -6, 2, 2, '#ffffff')
    px(c, -4, 4, 2, 2, INK); px(c, -2, 6, 4, 2, INK); px(c, 2, 4, 2, 2, INK); px(c, -12, 2, 2, 2, '#ff9ec4'); px(c, 10, 2, 2, 2, '#ff9ec4')
def gros(c, reveil=False, f=0):
    """Gros escargot : origine au milieu du bas de sa boîte, tête à droite."""
    b = '#bfe58a'; d = dark(b, .5); q = 2*f
    for e in (92, 110): limb(c, [(e-2, -44), (e, -64)], b, 4)
    c.new_path(); c.move_to(-108, 0); c.curve_to(-100, -16, -70, -26, -40, -28); c.line_to(66, -30); c.curve_to(70, -66, 128, -66, 128, -28); c.curve_to(128, -8, 122, 0, 112, 0); c.close_path(); paint(c, lin(-56, 0, '#d9f5a6', '#9fce6c', n=4), d, 2.6)
    ell(c, -6, -62-q, 66, 60+q); paint(c, lin(-122, -4, '#ffd08a', '#ffb066', '#f08a4b', n=6), dark('#f08a4b', .5), 3)
    line(c, [(-6+(54-i*.95)*math.cos(i*.3+2.6), -60-q+(50-i*.9)*math.sin(i*.3+2.6)) for i in range(54)], '#b85a34', 5)
    for x, y in ((-36, -104), (-24, -110)): px(c, x, y-q, 10, 4, '#fff0cc')
    for e in (88, 106):
        if reveil: px(c, e-2, -74, 14, 16, d); px(c, e, -72, 10, 12, '#ffffff'); px(c, e+4, -70, 4, 8, INK)
        else: ell(c, e+4, -66, 7, 7); paint(c, b, d, 2); px(c, e, -66, 8, 2, INK)
    if reveil: px(c, 96, -28, 4, 2, INK); px(c, 100, -26, 10, 2, INK); px(c, 110, -28, 4, 2, INK)
    else: px(c, 102, -28, 6, 4, '#4c7a35')
    px(c, 84, -34, 8, 4, '#ffb0a8'); px(c, 116, -34, 8, 4, '#ffb0a8')
def etoile(c, r, fill='#ffd93b', edge='#d9821a', visage=False, clin=False):
    c.new_path(); pts = [((r if i % 2 == 0 else r*.56)*math.sin(i*pi/5), -(r if i % 2 == 0 else r*.56)*math.cos(i*pi/5)) for i in range(10)]
    m = [((pts[i][0]+pts[i-9][0])/2, (pts[i][1]+pts[i-9][1])/2) for i in range(10)]; c.move_to(*m[-1])
    for i in range(10): p, q, s = pts[i], m[i], m[i-1]; k = .8; c.curve_to(s[0]+(p[0]-s[0])*k, s[1]+(p[1]-s[1])*k, q[0]+(p[0]-q[0])*k, q[1]+(p[1]-q[1])*k, *q)
    c.close_path(); paint(c, lin(-r, r, '#fff3a0', fill, '#ffb52e', n=4) if edge else fill, edge, 2.4)
    if visage:
        b = '#5b3420'
        for e in (-8, 6): px(c, e, 0 if clin else -4, 2, 2 if clin else 6, b)
        px(c, -4, 4, 2, 2, b); px(c, -2, 6, 4, 2, b); px(c, 2, 4, 2, 2, b); px(c, -12, 2, 2, 2, '#ff9a5c'); px(c, 10, 2, 2, 2, '#ff9a5c')
def coquillage(c):
    k = '#ffb0c8'; d = dark(k, .45); c.new_path(); c.move_to(0, 20); c.curve_to(-38, 2, -22, -22, 0, -21); c.curve_to(22, -22, 38, 2, 0, 20); c.close_path(); paint(c, lin(-21, 20, '#ffd6e2', k, n=4), d, 2.4)
    for a in (-16, -8, 0, 8, 16): line(c, [(a*.15, 13), (a, -14)], '#e87fa4', 2)
    rr(c, -8, 14, 16, 8, 3); paint(c, '#ffd6e2', d, 2)

# ------------------------------------------------------------------ objets
def radeau(c, fonce=False):
    a, b = ('#b5824f', '#8f5d35') if fonce else ('#e0a86c', '#b87843')
    for i in range(5): rr(c, 3+i*24.5, 1, 24, 22, 8); paint(c, lin(1, 23, a, b, n=3), '#6b3c20', 2.2)
    for o in (20, 98): px(c, o, 0, 8, 24, '#a5834e'); px(c, o+2, 0, 4, 24, '#f7e3b0')
def feuille(c):
    g = '#6fcf57'; c.new_path(); c.move_to(2, 8); c.curve_to(30, -14, 98, -14, 126, 8); c.curve_to(98, 30, 30, 30, 2, 8); c.close_path(); paint(c, lin(-8, 24, '#a5ec7c', g, '#46a94a', n=4), '#256b3a', 2.4)
    line(c, [(8, 8), (120, 8)], '#2f8443', 2.4)
    for k in range(4): line(c, [(26+k*22, 8), (36+k*22, 0)], '#2f8443', 2); line(c, [(26+k*22, 8), (36+k*22, 17)], '#2f8443', 2)
def rondin(c, a):
    ell(c, 0, -22, 21, 21); paint(c, '#9a6240', '#55301f', 2.4); ell(c, 0, -22, 15, 15); paint(c, '#e8bd86'); ell(c, 0, -22, 10, 10); paint(c, '#cf9a63'); ell(c, 0, -22, 6, 6); paint(c, '#e8bd86')
    line(c, [(0, -22), (14*math.cos(a), -22+14*math.sin(a))], '#9a6240', 3); ell(c, 18*math.cos(a+2), -22+18*math.sin(a+2), 3, 3); paint(c, '#7fc45c')
def boule(c, a):
    ell(c, 0, -24, 23, 23); paint(c, '#c9daf5', '#7f93c4', 2.4); ell(c, -2, -27, 18, 17); paint(c, '#ffffff')
    for k in (0, 2.2, 4.1): ell(c, 13*math.cos(a+k), -24+13*math.sin(a+k), 4, 3); paint(c, '#d7e4f8')
def bonhomme(c):
    o = '#7f93c4'; ell(c, 0, -30, 32, 29); paint(c, lin(-60, 0, '#ffffff', '#ffffff', '#d3e1f7', n=5), o, 2.6); ell(c, 0, -80, 24, 23); paint(c, lin(-104, -56, '#ffffff', '#ffffff', '#dfe9fa', n=4), o, 2.6)
    for e in (-12, 6): px(c, e, -90, 4, 8, INK); px(c, e, -90, 2, 2, '#ffffff')
    tri(c, (-2, -82), (-22, -77), (-2, -74)); paint(c, '#ff9a3d', dark('#ff9a3d'), 2)
    for i, (x, y) in enumerate(((-8, -68), (-4, -66), (2, -66), (6, -68))): px(c, x, y, 4, 2, INK)
    rr(c, -24, -62, 48, 10, 4); paint(c, '#ef5f78', dark('#ef5f78'), 2); rr(c, 8, -58, 11, 24, 3); paint(c, '#ef5f78', dark('#ef5f78'), 2)
    rr(c, -16, -128, 32, 28, 3); paint(c, '#5a4a8a', '#2f2560', 2.4); rr(c, -24, -104, 48, 7, 3); paint(c, '#5a4a8a', '#2f2560', 2.4); px(c, -14, -110, 28, 4, '#ef5f78')
    for y in (-42, -30): px(c, -2, y, 4, 4, INK)
def terrier(c):
    ell(c, 0, -28, 42, 36); paint(c, lin(-64, 0, '#a9744f', '#7f5036', n=4), '#4a2a1e', 2.6); ell(c, -2, -22, 27, 24); paint(c, '#3a211c')
    px(c, -48, 0, 96, 10, (0, 0, 0)); c.save(); c.set_operator(cairo.OPERATOR_CLEAR); c.rectangle(-60, 0, 120, 30); c.fill(); c.restore()
    for x in range(-44, 44, 12): tri(c, (x, 0), (x+4, -12), (x+10, 0)); paint(c, '#58b052')
def planete(c):
    k = '#f58ab4'; d = dark(k, .5)
    c.save(); c.translate(64, 44); c.rotate(-.1); ell(c, 0, 0, 74, 13); c.set_source_rgb(*rgb('#8a5a2a')); c.set_line_width(10); c.stroke(); ell(c, 0, 0, 74, 13); c.set_source_rgb(*rgb('#ffd88a')); c.set_line_width(6); c.stroke(); c.restore()
    c.save(); c.rectangle(-20, -6, 168, 52); c.clip(); ell(c, 64, 44, 44, 43); paint(c, lin(0, 88, '#ffc3da', k, '#d9588f', n=6), d, 2.6); c.restore()
    c.save(); c.rectangle(-20, 46, 168, 60); c.clip(); ell(c, 64, 44, 44, 43); paint(c, lin(0, 88, '#ffc3da', k, '#d9588f', n=6), d, 2.6); c.restore()
    for x, y, r in ((40, 22, 7), (92, 26, 5), (62, 72, 6), (88, 60, 4)): ell(c, x, y, r*1.3, r); paint(c, '#d9588f')
    c.save(); c.translate(64, 44); c.rotate(-.1); c.new_path(); c.save(); c.scale(74, 13); c.arc(0, 0, 1, .12, pi-.12); c.restore(); c.set_source_rgb(*rgb('#8a5a2a')); c.set_line_width(10); c.stroke_preserve(); c.set_source_rgb(*rgb('#ffd88a')); c.set_line_width(6); c.stroke(); c.restore()
    for e in (50, 72): px(c, e, 32, 4, 8, INK); px(c, e, 32, 2, 2, '#ffffff')
def etoile_plat(c):
    rr(c, 10, 1, 108, 18, 8); paint(c, lin(1, 19, '#fff3a0', '#ffd93b', '#ffb52e', n=3), '#d9821a', 2.4)
    for x in (30, 98): c.save(); c.translate(x, 9); etoile(c, 20); c.restore()
def nuage_plat(c):
    o = '#8fa8d8'; B = ((20, 16, 17), (44, 8, 21), (82, 9, 20), (108, 16, 17))
    for g, k in ((2.4, o), (0, '#ffffff')):
        for x, y, r in B: ell(c, x, y, r+g, r+g); paint(c, k)
        rr(c, 6-g, 8-g, 116+2*g, 24+2*g, 12); paint(c, k)
    for x in range(14, 112, 20): ell(c, x+6, 30, 11, 4); paint(c, '#d9e6fb')
    for e in (48, 76): px(c, e, 8, 4, 8, INK); px(c, e, 8, 2, 2, '#ffffff')
    px(c, 60, 18, 2, 2, '#e0708c'); px(c, 62, 20, 4, 2, '#e0708c'); px(c, 66, 18, 2, 2, '#e0708c'); px(c, 40, 18, 6, 2, '#ffb5c8'); px(c, 82, 18, 6, 2, '#ffb5c8')
def bouton(c, on):
    if on: rr(c, -20, -16, 40, 10, 4); paint(c, '#7fdc86', dark('#4fae5b'), 2.4)
    else: ell(c, 0, -12, 20, 20); paint(c, lin(-32, -8, '#ff9a9a', '#ef4a5c', '#c92f4c', n=4), dark('#c92f4c', .5), 2.4); px(c, -12, -26, 8, 4, '#ffd6d6')
    rr(c, -27, -10, 54, 10, 3); paint(c, lin(-10, 0, '#a9a4cf', '#77709f', n=2), '#372f59', 2.4)
def cle(c):
    o = '#a8641c'; ell(c, -12, 0, 12, 12); paint(c, lin(-12, 12, '#fff09a', '#ffc933', '#f0a020', n=3), o, 2.4); ell(c, -12, 0, 5, 5); paint(c, '#a8641c')
    for g, k in ((2, o), (0, '#ffc933')): px(c, 0-g, -4-g, 28+2*g, 6+2*g, k); px(c, 20-g, 0-g, 6+2*g, 12+2*g, k); px(c, 10-g, 0-g, 6+2*g, 9+2*g, k)
    px(c, 0, -4, 28, 2, '#fff09a')
def chateau(c):
    """Origine : coin haut-gauche de la porte du niveau (192 x 320)."""
    mur, o = '#fbe9f4', '#a06a9a'
    c.rectangle(0, 66, 192, 254); paint(c, lin(0, 192, '#fff6fb', mur, '#ecd0e6', n=5, horiz=True), o, 2.6)
    for i in range(5): px(c, 6+i*38, 44, 26, 24, o); px(c, 8+i*38, 46, 22, 24, '#fff6fb')
    R = random.Random(3)
    for _ in range(16): x, y = R.randrange(30, 156, 2), R.randrange(84, 300, 2); px(c, x, y, 14, 2, '#e6c6df')
    for tx in (-16, 160):
        c.rectangle(tx, 20, 48, 300); paint(c, lin(tx, tx+48, '#fff3fa', '#f6dcec', '#dfbcd8', n=4, horiz=True), o, 2.6); px(c, tx-4, 24, 56, 8, o); px(c, tx-2, 26, 52, 4, '#ffffff')
        c.new_path(); c.move_to(tx-9, 24); c.curve_to(tx+8, 4, tx+18, -20, tx+24, -44); c.curve_to(tx+30, -20, tx+40, 4, tx+57, 24); c.close_path(); paint(c, lin(-44, 24, '#ffaed3', '#f573b0', '#d94f95', n=5), dark('#f573b0', .5), 2.6)
        for wy in (76, 160): c.new_path(); c.arc(tx+24, wy, 9, pi, 2*pi); c.line_to(tx+33, wy+20); c.line_to(tx+15, wy+20); c.close_path(); paint(c, '#ffe08a', o, 2.6)
    ell(c, 96, 120, 20, 20); paint(c, '#9fdcff', o, 3); px(c, 94, 102, 4, 36, o); px(c, 78, 118, 36, 4, o)
    c.new_path(); c.arc(96, 224, 34, pi, 2*pi); c.line_to(130, 320); c.line_to(62, 320); c.close_path(); paint(c, '#d99ac4', o, 2.6)
    c.new_path(); c.arc(96, 224, 28, pi, 2*pi); c.line_to(124, 320); c.line_to(68, 320); c.close_path(); paint(c, lin(196, 320, '#6b3a72', '#8f4f8c', n=4))
def oriflamme(c, f):
    px(c, 94, -60, 4, 104, '#8a5a3a'); q = (0, 5, -5)[f]; tri(c, (98, -60), (142, -48+q), (98, -36)); paint(c, '#ffc933', '#a8641c', 2.4)
def porte_cle(c):
    c.new_path(); c.arc(96, 224, 28, pi, 2*pi); c.line_to(124, 320); c.line_to(68, 320); c.close_path(); paint(c, '#a9693f', '#55301f', 2.6)
    for x in (80, 94, 108): px(c, x, 202, 2, 118, '#7f4a30')
    px(c, 70, 232, 52, 6, '#77709f'); px(c, 70, 296, 52, 6, '#77709f'); ell(c, 96, 266, 12, 12); paint(c, '#ffc933', '#a8641c', 2.4); px(c, 94, 260, 4, 6, INK); px(c, 94, 266, 4, 8, INK)

# -------------------------------------------------------------------- sols
# monde : herbe claire, herbe, terre, terre foncée, cailloux, contour
SOLS = [('#93df62', '#56b548', '#c98a5b', '#a9693f', '#e0aa78', '#7f4a30'), ('#b5e88a', '#6cc07a', '#b98092', '#94607a', '#d9a9b4', '#69405c'),
        ('#fff0b8', '#f3cf7e', '#f0c98a', '#d9a766', '#ffe6b0', '#a8743f'), ('#7fce5c', '#3f9a50', '#9a7050', '#755039', '#b98f68', '#4d3226'),
        ('#ffffff', '#d3e6fb', '#b5cbee', '#92abdb', '#dbe8fb', '#5f78b0'), ('#d3b5ff', '#a37fe6', '#7a66c0', '#5c4a9c', '#a592e0', '#3a2d6e'),
        ('#b9abe8', '#8878c4', '#7b7199', '#5c537f', '#978db5', '#372f59')]
def sol(c, w, v):
    """Intérieur d'une case de sol (64 x 64)."""
    g1, g2, d1, d2, sp, ol = SOLS[w]; R = random.Random(w*10+v); px(c, 0, 0, 64, 64, d1)
    if w == 6:
        for r in range(2):
            px(c, 0, r*32+30, 64, 2, ol); x = 30 if r else 62; px(c, x, r*32, 2, 32, ol); px(c, x-62 if not r else 0, r*32, 62 if not r else 30, 2, mix(d1, sp, .6)); px(c, 0, r*32+28, 64, 2, d2)
        if v: px(c, 8*v, 14, 12, 2, d2); px(c, 40-8*v, 46, 8, 2, d2)
        return
    for _ in range(5): x, y = R.randrange(2, 50, 2), R.randrange(2, 58, 2); px(c, x, y, R.choice((4, 8, 12)), 2, mix(d1, d2, .6))
    for _ in range(2+v % 2):
        x, y, r = R.randint(10, 52), R.randint(10, 54), R.choice((4, 6)); ell(c, x, y, r*1.3, r); paint(c, mix(sp, d2, R.choice((.1, .8)))); px(c, x-4, y-4, 4, 2, light(sp, .4))
def bord(c, w, droite):
    ol, d2 = SOLS[w][5], SOLS[w][3]
    if droite: px(c, 58, 0, 4, 64, d2); px(c, 62, 0, 2, 64, ol)
    else: px(c, 2, 0, 4, 64, mix(SOLS[w][2], SOLS[w][4], .7)); px(c, 0, 0, 2, 64, ol)
def herbe(c, w, v):
    g1, g2, d1, d2, sp, ol = SOLS[w]; R = random.Random(w*7+v); o = dark(g2, .4)
    if w == 6: px(c, 0, 0, 64, 12, g2); px(c, 0, 0, 64, 4, g1); px(c, 0, 12, 64, 2, o); px(c, 32, 4, 2, 8, o); return
    c.rectangle(0, 0, 64, 40); c.clip()  # rien ne déborde sur la case voisine
    for g in (1, 0):
        px(c, 0, 0, 64, 12, g2)
        for i in range(4):
            h = (10, 16, 8, 14, 12, 6)[(i*(v+1)+v) % 6]+6; rr(c, i*16-g*2, 0, 16+g*4, h+6+g*2, 7); paint(c, o if g else g2)
    px(c, 0, 0, 64, 8, g1); px(c, 0, 0, 64, 2, light(g1, .55))
    for i in range(4): px(c, i*16+4, 8, 8, 2, g1)
def deco(c, w, v):
    """Petites plantes posées sur le sol (rien qui ressemble à un objet à ramasser)."""
    g1, g2 = SOLS[w][:2]; R = random.Random(w*5+v)
    if w in (0, 1, 3) and v < 2:
        k = (('#ff9ccb', '#ffffff'), ('#ffb3e0', '#c9a2ff'), ('#ffe07a', '#ffffff'))[(0, 1, 9, 2)[w]][v]
        h = 20+v*6; px(c, 0, -h, 2, h, '#3f8f45'); px(c, 2, -h//4*2, 6, 2, '#63bb55')
        for x, y in ((-4, 0), (4, 0), (0, -4), (0, 4)): px(c, x, -h+y, 4, 4, k)
        px(c, 0, -h, 4, 4, '#ffc93d')
    elif w in (0, 1, 3):
        for x, h in ((-10, 8), (-6, 14), (0, 10), (4, 16), (8, 8)): px(c, x, -h, 2, h, g2)
        if w == 3 and v == 3:
            for s in (-1, 1): line(c, [(0, 0), (s*6, -20), (s*16, -22), (s*20, -10)], '#3f9a50', 4)
    elif w == 2:
        if v % 2: 
            for s, h in ((-8, 16), (-2, 24), (4, 18)): line(c, [(0, 0), (s, -h)], '#7fb86a', 2.4)
        else: ell(c, 0, -2, 11, 6); paint(c, '#c9b79c', '#8f7a5c', 2); px(c, -6, -6, 6, 2, '#eadfca')
    elif w == 4:
        if v % 2: tri(c, (-14, 0), (0, -30), (14, 0)); paint(c, '#4f9a86', '#2c5f63', 2); tri(c, (-7, -16), (0, -32), (7, -16)); paint(c, '#ffffff')
        else: ell(c, 0, 0, 16, 7); paint(c, '#ffffff'); c.save(); c.set_operator(cairo.OPERATOR_CLEAR); c.rectangle(-30, 0, 60, 20); c.fill(); c.restore()
    elif w == 5:
        for x, h, k in ((-8, 14, '#8fe0ff'), (0, 24, '#c9f0ff'), (8, 12, '#8fe0ff')): tri(c, (x-5, 0), (x-5, -h+6), (x, -h), (x+5, -h+6), (x+5, 0)); paint(c, k, '#4f6fc4', 2)
    elif w == 6:
        if v == 1:
            px(c, -2, -40, 4, 40, '#2f2560'); rr(c, -9, -62, 18, 22, 4); paint(c, '#ffe59a', '#2f2560', 2.6); px(c, -12, -66, 24, 4, '#2f2560')
        else:
            for x, h in ((-8, 10), (-2, 16), (4, 8)): px(c, x, -h, 2, h, '#6a5aa8')
def bloc(c, k):
    col = ('#f2777b', '#6aaef2', '#ffd061', '#86d67c')[k]; rr(c, 1, 1, 62, 62, 10); paint(c, lin(0, 64, light(col, .25), col, mix(col, '#3a1f4d', .18), n=4), dark(col, .45), 2.6)
    rr(c, 9, 9, 46, 46, 7); paint(c, light(col, .18)); px(c, 12, 6, 40, 2, light(col, .75)); m = light(col, .74); c.save(); c.translate(32, 33)
    if k == 0: c.new_path(); c.move_to(0, 13); c.curve_to(-26, -4, -9, -20, 0, -7); c.curve_to(9, -20, 26, -4, 0, 13); paint(c, m)
    elif k == 1: etoile(c, 14, m, None)
    elif k == 2:
        for i in range(5): a = i*2*pi/5; ell(c, 8*math.sin(a), -8*math.cos(a), 6, 6); paint(c, m)
        ell(c, 0, 0, 4.5, 4.5); paint(c, col)
    else: ell(c, 0, 0, 12, 12); paint(c, m); ell(c, 0, 0, 6, 6); paint(c, col)
    c.restore()
def champignon(c):
    rr(c, 20, -20, 24, 22, 5); paint(c, '#fff0d8', '#b08a6a', 2.4)
    c.new_path(); c.move_to(0, -12); c.curve_to(0, -56, 64, -56, 64, -12); c.curve_to(50, -4, 14, -4, 0, -12); c.close_path(); paint(c, lin(-46, -6, '#ff8a86', '#ef4452', '#c92f4c', n=4), dark('#c92f4c', .5), 2.6)
    for x, y, r in ((17, -24, 6), (40, -32, 7), (52, -16, 4)): ell(c, x, y, r, r*.85); paint(c, '#ffffff')
def glace(c, v=0):
    px(c, 0, 0, 64, 64, '#6fa8dc'); px(c, 2, 2, 60, 60, '#a5dcf7'); px(c, 2, 2, 60, 6, '#ffffff'); px(c, 2, 56, 60, 6, '#85c3ec')
    for i in range(4): px(c, 12+i*4, 32-i*4, 6, 4, '#e6f8ff'); px(c, 32+i*4, 44-i*4, 4, 4, '#cdeefd')
def porte_bois(c):
    px(c, 4, 0, 56, 64, '#55301f'); px(c, 6, 0, 52, 64, '#b0713f')
    for x in (18, 32, 46): px(c, x, 0, 2, 64, '#7f4a30')
    for x in (8, 22, 36, 50): px(c, x, 0, 2, 64, '#cf9057')
    for y in (10, 46): px(c, 4, y, 56, 8, '#372f59'); px(c, 4, y+2, 56, 4, '#9a94c4'); [px(c, x, y+2, 4, 4, '#e0dcf5') for x in (10, 30, 50)]
def pont(c, fantome):
    if fantome:
        for x in range(0, 64, 16):
            for a in (px(c, x+2, 0, 8, 2, '#e9dcff'), px(c, x+2, 20, 8, 2, '#e9dcff'), px(c, x+2, 8, 2, 6, '#c3a8f0')): pass
        return
    px(c, 0, 0, 64, 22, '#6b3c20')
    for x in range(0, 64, 16): px(c, x+1, 2, 14, 18, '#c98d55'); px(c, x+1, 2, 14, 4, '#f0c080'); px(c, x+6, 14, 4, 2, '#6b3c20')
def bloc_q(c, plein):
    k = '#ffc933' if plein else '#b89a84'; rr(c, 1, 1, 62, 62, 10); paint(c, lin(0, 64, light(k, .4), k, mix(k, '#a85a10', .3), n=4), dark(k, .5), 2.6)
    for x in (8, 52):
        for y in (8, 52): px(c, x, y, 4, 4, dark(k, .3))
    c.save(); c.translate(32, 34)
    if plein: etoile(c, 19, '#ffffff', '#d9821a') if 0 else etoile(c, 18, '#ffffff', None)
    else: px(c, -6, -6, 12, 12, dark(k, .25))
    c.restore()
def vague(c, f):
    for i in range(2):
        x = i*32+f*8; 
        for dx in (-64, 0, 64): line(c, [(x+dx, 4), (x+dx+8, -6), (x+dx+24, -6), (x+dx+32, 4)], '#e9fbff', 4); line(c, [(x+dx+12, 22), (x+dx+20, 15), (x+dx+32, 15), (x+dx+40, 22)], '#8fe0f5', 2.4)

# ------------------------------------------------------------------- menus
def cadre_porte(c, sel):
    k, o = ('#ffd93b', '#a8641c') if sel else ('#d9d3ee', '#5f5590')
    for g, q in ((0, o), (-2.4, k), (-9, o)):
        c.new_path(); c.arc(0, -178, 72+g, pi, 2*pi); c.line_to(72+g, 0); c.line_to(-72-g, 0); c.close_path(); paint(c, q)
    c.save(); c.set_operator(cairo.OPERATOR_CLEAR); c.new_path(); c.arc(0, -178, 61, pi, 2*pi); c.line_to(61, 0); c.line_to(-61, 0); c.close_path(); c.fill(); c.restore()
def panneau_porte(c):
    c.new_path(); c.arc(0, -178, 62, pi, 2*pi); c.line_to(62, 0); c.line_to(-62, 0); c.close_path(); c.save(); c.clip()
    px(c, -62, -242, 124, 242, '#f2f2f2')
    for x in range(-62, 62, 24): px(c, x, -242, 2, 242, '#c6c6c6'); px(c, x+2, -242, 4, 242, '#ffffff')
    c.restore()
def ile(c, w, sel):
    """Petite île de la carte ; origine au centre."""
    if sel:
        for g, k in ((6, '#ffffff'),): _ile_forme(c, g, k, k)
    g1, g2, d1, d2, sp, ol = SOLS[w]; _ile_forme(c, 0, lin(0, 52, d1, d2, n=4), ol)
    ell(c, 0, 2, 54, 17); paint(c, g2, ol, 2.4); ell(c, 0, -1, 51, 14); paint(c, g1); c.save(); c.translate(0, 4)
    if w == 0: 
        for x, y, s in ((-28, 2, .5), (26, 0, .6)): arbre(c, x, y, s)
        c.save(); c.translate(0, 6); fleur_geante(c, 0, 0, .55, '#ff9ccb'); c.restore()
    elif w == 1: c.save(); c.translate(-32, 2); champignon(c); c.restore(); fleur_geante(c, -34, 4, .4, '#c9a2ff'); fleur_geante(c, 38, 4, .45, '#ffffff')
    elif w == 2: palmier(c, -14, 4, .5); c.save(); c.translate(26, -4); c.scale(.6, .6); coquillage(c); c.restore()
    elif w == 3: [arbre(c, x, y, s, '#6fc060', '#2f8a4c') for x, y, s in ((-30, 0, .6), (28, 0, .65), (0, 8, .75))]
    elif w == 4: [sapin(c, x, y, s) for x, y, s in ((-28, 0, .55), (28, 2, .6), (0, 8, .85))]
    elif w == 5: c.save(); c.translate(-32, -58); c.scale(.5, .5); planete(c); c.restore(); c.save(); c.translate(32, -32); etoile(c, 12); c.restore()
    else: tour(c, -24, 6, 24, 30, '#b04f96', '#8a7cc4', o='#372f59'); tour(c, 24, 6, 24, 30, '#5d6fc4', '#8a7cc4', o='#372f59'); tour(c, 0, 8, 30, 44, '#7a4fb0', '#9a8cd4', o='#372f59')
    c.restore()
def _ile_forme(c, g, fill, o):
    c.new_path(); c.move_to(-54-g, 2); c.curve_to(-50-g, 30+g, -30, 34+g, -18, 48+g); c.curve_to(-6, 56+g, 10, 54+g, 18, 46+g); c.curve_to(30, 34+g, 50+g, 30+g, 54+g, 2); c.curve_to(50+g, -18-g, -50-g, -18-g, -54-g, 2); c.close_path(); paint(c, fill, o, 2.4)
def rond_blanc(c): ell(c, 0, 0, 42, 42); paint(c, '#ffffff', '#8fa8d8', 3)
def engrenage(c):
    rond_blanc(c)
    for k in range(8): c.save(); c.rotate(k*pi/4); rr(c, -5, -29, 10, 14, 2); paint(c, '#77709f'); c.restore()
    ell(c, 0, 0, 21, 21); paint(c, lin(-21, 21, '#a9a4cf', '#77709f', n=3)); ell(c, 0, 0, 8, 8); paint(c, '#ffffff')
def maison(c):
    rond_blanc(c); px(c, -18, -2, 36, 26, '#a8641c'); px(c, -16, -2, 32, 24, '#ffdf9a'); tri(c, (-28, 0), (0, -28), (28, 0)); paint(c, '#f573b0', dark('#f573b0'), 2.6); px(c, -6, 8, 12, 14, '#a9693f'); px(c, 2, 14, 2, 2, '#ffdf9a')
def appuie(c, f):
    q = 4*f; ell(c, 0, 4, 36, 34); paint(c, '#2f5fa8'); ell(c, 0, -4+q, 36, 34); paint(c, '#ffffff', '#2f5fa8', 2.6); ell(c, 0, -4+q, 28, 26); paint(c, lin(-30, 24, '#8fc8ff', '#4a90ef', n=4)); px(c, -6, -20+q, 12, 32, '#ffffff'); px(c, -16, -10+q, 32, 12, '#ffffff')
def drapeau(c, l, sel):
    k = '#ffc933' if sel else '#ffffff'; rr(c, -100, -66, 200, 132, 8); paint(c, k, '#a8641c' if sel else '#8fa8d8', 3); c.save(); c.rectangle(-90, -56, 180, 112); c.clip()
    if l == 0: px(c, -90, -56, 60, 112, '#0055a4'); px(c, -30, -56, 60, 112, '#ffffff'); px(c, 30, -56, 60, 112, '#ef4135')
    elif l == 1:
        px(c, -90, -56, 180, 112, '#012169')
        for s in (-1, 1): line(c, [(-90, -56*s), (90, 56*s)], '#ffffff', 22)
        for s in (-1, 1): line(c, [(-90, -56*s), (90, 56*s)], '#c8102e', 8)
        px(c, -90, -18, 180, 36, '#ffffff'); px(c, -18, -56, 36, 112, '#ffffff'); px(c, -90, -10, 180, 20, '#c8102e'); px(c, -10, -56, 20, 112, '#c8102e')
    else: px(c, -90, -56, 180, 112, '#c60b1e'); px(c, -90, -28, 180, 56, '#ffc400')
    c.restore()
def fleche(c): tri(c, (-22, -8), (2, -8), (2, -24), (30, 0), (2, 24), (2, 8), (-22, 8)); paint(c, '#ffffff', '#5f5590', 2.6)
def pique(c): tri(c, (-13, 11), (0, -12), (13, 11)); paint(c, '#ffffff', '#5f5590', 2.4)
def fanion(c, f): px(c, 0, 0, 4, 46, '#8a5a3a'); q = (0, 4)[f]; tri(c, (4, 0), (36, 10+q), (4, 20)); paint(c, '#ffc933', '#a8641c', 2.4)

# ------------------------------------------------------------------- fonds
LF = 1280  # largeur d'un plan, en pixels d'écran (il se répète)
BAY = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
def ciel(c, *cs, bas=420):
    N = 9; ramp = []
    for i in range(N): p = i/(N-1)*(len(cs)-1); j = min(int(p), len(cs)-2); ramp.append(mix(cs[j], cs[j+1], p-j))
    for y in range(272):
        p = min(y*2/bas, 1)*(N-1); j = min(int(p), N-2); f = max(0, min(1, (p-j-.5)*2.2+.5)); px(c, 0, y*2, 960, 2, ramp[j]); c.new_path()
        for k in range(4):
            if f > (BAY[y % 4][k]+.5)/16:
                for x in range(k, 480, 4): c.rectangle(x*2, y*2, 2, 2)
        paint(c, ramp[j+1])
def halo(c, x, y, r, col, a=.6, op=.45):
    c.new_path(); x0, y0, R = int(x//2), int(y//2), int(r//2)
    for j in range(-R, R+1):
        for i in range(-R, R+1):
            d = math.hypot(i, j)/R
            if d < 1 and (1-d)*a*1.1 > (BAY[(y0+j) % 4][(x0+i) % 4]+1)/16: c.rectangle((x0+i)*2, (y0+j)*2, 2, 2)
    paint(c, col, a=op)
def soleil(c, x, y): halo(c, x, y, 180, '#fff6b8', .9); ell(c, x, y, 40, 40); paint(c, '#fff2a0'); ell(c, x-4, y-4, 30, 30); paint(c, '#fffbd0')
def lune(c, x, y, r=46):
    halo(c, x, y, 160, '#ffeeb0', .6, .3); e = 25*r/46; r2 = 40*r/46; M = math.acos((r*r+e*e-r2*r2)/(2*r*e)); N = math.acos((r2*r2+e*e-r*r)/(2*r2*e)); A = math.atan2(-15, 20)
    c.new_path(); c.arc(x, y, r, A+M, A-M+2*pi); c.arc_negative(x+e*.8, y-e*.6, r2, A+pi+N, A+pi-N); c.close_path(); paint(c, '#fff3b8')
def semis(c, n, graine):
    R = random.Random(graine)
    for _ in range(n): s = R.choice((2, 2, 2, 4)); px(c, R.randrange(0, 960, 2), R.randrange(0, 380, 2), s, 2, mix('#8f85d0', '#fff7d6', R.random()))
def collines(c, base, amp, k, ph, cs, rim=None):
    f = lambda x: base-amp*(.5+.5*math.sin(2*pi*k*x/LF+ph))-amp*.22*math.sin(2*pi*(2*k+1)*x/LF+ph*2)
    c.new_path(); c.move_to(-4, 560)
    for x in range(-4, LF+8, 4): c.line_to(x, f(x))
    c.line_to(LF+8, 560); c.close_path(); paint(c, lin(base-amp*1.2, 540, *cs, n=6))
    if rim: line(c, [(x, f(x)+2) for x in range(-4, LF+8, 4)], rim, 4)
    return f
def rep(c, f):
    """Dessine f trois fois pour que le plan se raccorde à lui-même."""
    for d in (-LF, 0, LF): c.save(); c.translate(d, 0); f(); c.restore()
def arbre(c, x, y, s, a='#7fcf6b', b='#4fae5b', tr='#a9744f'):
    line(c, [(x, y), (x, y-46*s)], tr, 11*s); line(c, [(x, y-30*s), (x+13*s, y-48*s)], tr, 5*s)
    for dx, dy, r in ((-22, -58, 24), (22, -60, 25), (0, -82, 29)): ell(c, x+dx*s, y+dy*s, r*s, r*s); paint(c, lin(y-112*s, y-35*s, a, b, n=4))
    for dx, dy, r in ((-27, -66, 6), (-6, -94, 8), (17, -69, 6)): ell(c, x+dx*s, y+dy*s, r*s*1.3, r*s*.8, -.4); paint(c, light(a, .3))
def sapin(c, x, y, s, a='#5fae9a', b='#3a7f82'):
    line(c, [(x, y), (x, y-16*s)], '#7a5a58', 9*s)
    for i, (w, h) in enumerate(((34, 14), (27, 38), (19, 62))): tri(c, (x-w*s, y-h*s), (x, y-(h+40)*s), (x+w*s, y-h*s)); paint(c, mix(b, a, i/2)); tri(c, (x-w*.45*s, y-(h+22)*s), (x, y-(h+41)*s), (x+w*.45*s, y-(h+22)*s), (x+w*.15*s, y-(h+16)*s), (x-w*.1*s, y-(h+20)*s)); paint(c, '#ffffff')
def palmier(c, x, y, s):
    tx, ty = x+50*s, y-168*s; line(c, [(x, y), (x+6*s, y-60*s), (x+30*s, y-110*s), (x+50*s, y-165*s)], '#c8935f', 13*s)
    for a, L in ((-2.9, 82), (-2.35, 74), (-.8, 76), (-.15, 86), (.55, 66), (2.6, 66)):
        L *= s; ex, ey = tx+L*math.cos(a), ty+L*math.sin(a)*.7+22*s; nx = -math.sin(a)*17*s
        c.new_path(); c.move_to(tx, ty); c.curve_to(tx+L*.3*math.cos(a)+nx*.3, ty-26*s, ex-10*s*math.cos(a), ey-30*s, ex, ey); c.curve_to(ex-L*.35*math.cos(a), ey-12*s, tx+L*.3*math.cos(a), ty+6*s, tx, ty+5*s); c.close_path(); paint(c, lin(ty-40*s, ty+50*s, '#8ee07a', '#45ab62', n=4))
    for d in (-7, 6): ell(c, tx+d*s, ty+9*s, 8*s, 8*s); paint(c, '#9a6240')
def fleur_geante(c, x, y, s, col, tige='#58a862'):
    h = 90*s; line(c, [(x, y), (x+6*s, y-h*.3), (x-4*s, y-h*.7), (x, y-h)], tige, 7*s)
    for k in (-1, 1): ell(c, x+k*16*s, y-h*.35, 16*s, 7*s, -k*.5); paint(c, tige)
    for i in range(6): a = i*pi/3; ell(c, x+19*s*math.sin(a), y-h-19*s*math.cos(a), 15*s, 15*s); paint(c, col); ell(c, x+19*s*math.sin(a), y-h-22*s*math.cos(a), 8*s, 8*s); paint(c, light(col, .4))
    ell(c, x, y-h, 14*s, 14*s); paint(c, '#ffe07a'); ell(c, x-2*s, y-h-3*s, 8*s, 7*s); paint(c, '#fff3b8')
def parasol(c, x, y):
    line(c, [(x, y), (x+8, y-78)], '#f7f0e0', 5); c.new_path(); c.move_to(x-44, y-62); c.curve_to(x-34, y-116, x+46, y-120, x+60, y-72); c.close_path(); paint(c, '#ff8a9a')
    for a, b in ((-20, -4), (14, 32)): c.new_path(); c.move_to(x+a, y-65); c.curve_to(x+a+2, y-94, x+2, y-106, x+6, y-107); c.curve_to(x+8, y-100, x+b, y-90, x+b, y-69); c.close_path(); paint(c, '#fff4ee')
def tour(c, x, base, w, h, toit, mur='#4a3c82', o=None):
    y = base-h; s = w/78; c.rectangle(x-w/2, y, w, h); paint(c, lin(x-w/2, x+w/2, light(mur, .14), mur, mix(mur, '#1d1850', .2), n=4, horiz=True), o)
    c.rectangle(x-w/2-6*s, y-4*s, w+12*s, 12*s); paint(c, light(mur, .25), o)
    c.new_path(); c.move_to(x-w/2-12*s, y-3*s); c.curve_to(x-w*.25, y-30*s, x-4*s, y-60*s, x, y-88*s); c.curve_to(x+4*s, y-60*s, x+w*.25, y-30*s, x+w/2+12*s, y-3*s); c.close_path(); paint(c, lin(y-88*s, y, light(toit, .25), toit, n=4), o)
    for wy in range(int(y+30*s), int(base-34*s), int(56*s)):
        if w > 50: halo(c, x, wy, 42, '#ffc95e', .6)
        c.new_path(); c.arc(x, wy, 10*s, pi, 2*pi); c.line_to(x+10*s, wy+20*s); c.line_to(x-10*s, wy+20*s); c.close_path(); paint(c, '#ffdf85')
def nuage(c, col='#ffffff', sh='#d5e6fb'):
    for dy, k in ((0, sh), (-6, col)):
        for bx, by, r in ((0, 0, 26), (30, -16, 34), (68, -8, 29), (96, 4, 20)): ell(c, bx, by+dy, r-(2 if dy else 0), r-(2 if dy else 0)); paint(c, k)
        px(c, -2, dy, 98, 22+dy/3, k)

def fond(w, plan):
    """Renvoie la fonction de dessin du plan (0 ciel, 1 lointain, 2 proche)."""
    def f(c):
        R = random.Random(w*3+plan)
        if plan == 0:
            ciel(c, *(('#6fc3ff', '#b5e3ff', '#fff3d6'), ('#a79bf2', '#dcb8f2', '#ffe3ee'), ('#5cc4f5', '#b4ebf5', '#ffedc9'), ('#6fc9b8', '#b5e8c4', '#f2f7cf'),
                      ('#7fb4ee', '#c3defa', '#fbeef5'), ('#12124a', '#3a2c86', '#8a55b8'), ('#1d1850', '#4a3a91', '#a675c4'))[w])
            if w in (0, 2): soleil(c, 800 if w == 0 else 700, 96)
            elif w == 1: halo(c, 480, 430, 300, '#fff0f6', .8)
            elif w == 3:
                for x in (260, 420, 640): tri(c, (x, 0), (x+70, 0), (x-60, 544), (x-190, 544)); paint(c, '#f8ffd8', a=.16)
            elif w == 4: soleil(c, 180, 120)
            else: semis(c, 130 if w == 5 else 80, w); lune(c, 790, 110)
            return
        if plan == 1:
            if w == 0: collines(c, 400, 110, 2, 1, ('#b9e6c4', '#96d6a2')); g = collines(c, 420, 70, 3, 2.4, ('#a3dfa0', '#84cd88')); rep(c, lambda: [arbre(c, x, g(x)+6, s, '#96d892', '#74c27c', '#9a8a6a') for x, s in ((120, .5), (190, .38), (610, .45), (980, .5), (1060, .36))])
            elif w == 1:
                rep(c, lambda: [fleur_geante(c, x, 440, s, k, '#a5c9b4') for x, s, k in ((90, 2.3, '#f2b8dc'), (400, 1.8, '#d3bdf5'), (720, 2.5, '#f9cfe0'), (1060, 1.9, '#c9c4fa'))]); collines(c, 430, 60, 3, .6, ('#b5dcc0', '#98ccae'))
            elif w == 2:
                px(c, 0, 320, LF, 230, '#7fd8e6'); [px(c, 0, 320+i*18, LF, 18, mix('#9fe6ec', '#48b4dc', i/8)) for i in range(9)]; px(c, 0, 320, LF, 2, '#d6f7fa')
                for i in range(44): px(c, R.randrange(0, 1240, 2), 328+R.randrange(0, 90, 2), R.choice((12, 20, 28)), 2, '#d6f7fa')
                for x0, w0 in ((180, 230), (860, 160)): c.new_path(); c.move_to(x0, 322); c.curve_to(x0+w0*.2, 270, x0+w0*.7, 262, x0+w0, 322); c.close_path(); paint(c, lin(270, 322, '#9adf9a', '#6fbf8a', n=3))
                for x, k in ((560, '#ff8f7d'), (1130, '#6aaef2')): tri(c, (x, 332), (x+60, 332), (x+48, 346), (x+10, 346)); paint(c, k); tri(c, (x+32, 274), (x+32, 328), (x, 328)); paint(c, '#ffffff'); tri(c, (x+37, 284), (x+37, 328), (x+58, 328)); paint(c, '#ffd3e8')
            elif w == 3:
                for i in range(15): x = i*85+R.randrange(0, 30); q = R.choice((20, 28, 36)); px(c, x, 0, q, 544, '#a5d8b4'); px(c, x, 0, 6, 544, '#b9e6c4')
                [(ell(c, x, y, r, r*.7), paint(c, '#98d0aa')) for d in (-LF, 0, LF) for x, y, r in ((d+i*80, (18, 44, 26, 56)[i % 4], (70, 62, 80, 58)[i % 4]) for i in range(16))]
                [(ell(c, x, y, r, r*.7), paint(c, '#aadcb4')) for d in (-LF, 0, LF) for x, y, r in ((d+i*80-10, (0, 22, 6, 34)[i % 4], (56, 44, 62, 40)[i % 4]) for i in range(16))]
                collines(c, 420, 60, 3, 1, ('#8fcca0', '#74b98c'))
            elif w == 4:
                def m():
                    for x, h, q in ((130, 250, 230), (430, 180, 190), (760, 290, 260), (1120, 200, 210)):
                        b = 440; tri(c, (x-q, b), (x, b-h), (x+q, b)); paint(c, '#b3c8ec'); tri(c, (x, b-h), (x+q, b), (x+q*.25, b)); paint(c, '#98b1de')
                        t = h*.34; z = q*.34; tri(c, (x, b-h), (x+z, b-h+t), (x+z*.5, b-h+t*.8), (x+z*.15, b-h+t*1.15), (x-z*.3, b-h+t*.85), (x-z*.6, b-h+t*1.1), (x-z, b-h+t)); paint(c, '#ffffff')
                rep(c, m); collines(c, 430, 50, 3, .3, ('#d9e6fa', '#bdd0f0'))
            elif w == 5:
                def p():
                    for x, y, r, k in ((260, 200, 70, '#7a5ccf'), (900, 260, 46, '#4f7fd0')):
                        ell(c, x, y, r, r); paint(c, lin(y-r, y+r, light(k, .3), k, mix(k, '#12124a', .4), n=6)); ell(c, x-r*.3, y-r*.2, r*.24, r*.16); paint(c, mix(k, '#12124a', .25)); ell(c, x+r*.35, y+r*.3, r*.18, r*.12); paint(c, mix(k, '#12124a', .35))
                    c.save(); c.translate(260, 200); c.rotate(-.25); c.new_path(); c.save(); c.scale(118, 22); c.arc(0, 0, 1, 0, pi); c.restore(); c.set_source_rgb(*rgb('#e0b8f0')); c.set_line_width(7); c.stroke(); c.restore()
                rep(c, p); collines(c, 430, 80, 3, 1.3, ('#4f3f9c', '#3a2d7c'))
            else:
                rep(c, lambda: [tour(c, x, 450, q, h, k) for x, q, h, k in ((110, 78, 200, '#7a4fb0'), (205, 60, 130, '#5d6fc4'), (560, 84, 250, '#7a4fb0'), (655, 62, 160, '#b04f96'), (960, 70, 180, '#5d6fc4'), (1050, 80, 230, '#b04f96'))]); collines(c, 440, 40, 4, .5, ('#4f3f8f', '#3d3078'))
            return
        C = (('#a5e07f', '#6cc35f'), ('#a9e0a0', '#74c38c'), ('#ffe9b0', '#eccb88'), ('#68b86a', '#3f8f58'), ('#f2f8ff', '#cfdff6'), ('#5f4cae', '#43348a'), ('#4b3b87', '#352966'))[w]
        g = collines(c, 470, 90 if w not in (2,) else 46, 3, (.4, 2, 1, .9, 2.2, 0, 1.4)[w], C, ('#c6f09c', '#d3f2c4', '#fff6d6', '#8fd488', '#ffffff', '#8a72da', '#6a57ad')[w])
        def o():
            if w == 0: [arbre(c, x, g(x)+8, s) for x, s in ((90, 1), (230, .7), (540, .9), (830, 1.05), (910, .65), (1170, .8))]
            elif w == 1: [fleur_geante(c, x, g(x)+8, s, k) for x, s, k in ((80, .9, '#ff9ccb'), (150, .6, '#ffffff'), (420, 1, '#c9a2ff'), (700, .8, '#ffb0a0'), (770, .55, '#ffffff'), (1010, 1, '#ff9ccb'), (1100, .65, '#c9a2ff'))]
            elif w == 2: [palmier(c, x, g(x)+10, s) for x, s in ((110, .95), (690, 1.1), (1130, .8))]; parasol(c, 400, g(400)+10); parasol(c, 930, g(930)+10)
            elif w == 3: [arbre(c, x, g(x)+10, s, '#5fb35c', '#2f7f4a', '#7a5540') for x, s in ((70, 1.5), (300, 1.15), (560, 1.6), (820, 1.2), (1080, 1.5))]
            elif w == 4: [sapin(c, x, g(x)+8, s) for x, s in ((90, 1.1), (160, .8), (460, 1), (770, 1.2), (850, .8), (1120, 1))]
            elif w == 5: [(ell(c, x, g(x)+34, r, r*.36), paint(c, '#3a2d7c'), px(c, x-r*.6, g(x)+34+r*.36, r*1.2, 2, '#7d68cc')) for x, r in ((100, 30), (330, 18), (610, 34), (840, 20), (1120, 28))]
        rep(c, o)
    return f

# ------------------------------------------------------------ assemblage
def trace(f, w, h, ox=0, oy=0, fondu=False):
    """Trace f sur w x h pixels dessinés ; (ox, oy) = origine, en pixels dessinés."""
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h); c = cairo.Context(s); c.set_antialias(cairo.ANTIALIAS_NONE); c.translate(ox, oy); c.scale(.5, .5); f(c); s.flush()
    im = Image.frombuffer('RGBA', (w, h), bytes(s.get_data()), 'raw', 'BGRA', s.get_stride(), 1)
    return Image.composite(im, Image.new('RGBA', (w, h)), im.getchannel('A').point(lambda a: 255 if a == 255 else 0))

def liste():
    L = {}
    def add(n, f, *a, **k): L[n] = lambda c: f(c, *a, **k)
    add('LILA_ATTENTE', lila); add('LILA_CLIN', lila, yeux='fermes')
    for i in range(6):
        s, k = math.sin(i*pi/3), math.cos(i*pi/3)
        add(f'LILA_MARCHE{i}', lila, pieds=((round(-12*s), -6*max(0, -k)), (round(12*s), -6*max(0, k))), mains=((-21+5*s, -30), (21-5*s, -32)), vent=4+2*abs(s), up=2*k, bob=-2 if abs(s) < .5 else 0)
    add('LILA_SAUT', lila, pieds=((-12, -5), (9, -9)), mains=((-24, -57), (25, -59)), vent=-5, up=6, bouche='rire')
    add('LILA_CHUTE', lila, pieds=((-9, 1), (8, -2)), mains=((-28, -49), (28, -49)), vent=3, up=-12, bouche='oh')
    add('LILA_JOIE0', lila, mains=((-24, -60), (25, -62)), bouche='rire', yeux='heureux'); add('LILA_JOIE1', lila, mains=((-28, -52), (29, -54)), bouche='rire', yeux='heureux', vent=3, bob=-2)
    # les images d'une même animation se suivent : le jeu fait I_CHAT0 + n
    for n, f in (('CHAT', chat), ('ESCARGOT', escargot), ('CRABE', crabe), ('PINGOUIN', pingouin)): add(n+'0', f, 0); add(n+'1', f, 1)
    for i in (0, 1): add(f'GROS_DORT{i}', gros, False, i)
    add('CHAT_JOIE', chat, 0, True); add('COQUILLE', escargot, 0, True); add('CRABE_KO', crabe, 0, True); add('PINGOUIN_KO', pingouin, 0, True); add('GROS_REVEIL', gros, True)
    for i in range(3): add(f'CHAUVE{i}', chauve, i)
    for i in range(3): add(f'ORIFLAMME{i}', oriflamme, i)
    add('ETOILE', etoile, 25, visage=True); add('ETOILE_CLIN', etoile, 25, visage=True, clin=True); add('ETOILE_BARRE', etoile, 19); add('COQUILLAGE', coquillage)
    for r in range(1, 21): add(f'EB{r}', etoile, r*2, '#ffffff', None)
    for r in range(1, 31): add(f'ROND{r}', lambda c, r: (ell(c, 0, 0, 2*r, 2*r), paint(c, '#ffffff')), r)
    add('RADEAU', radeau); add('RADEAU_COULE', radeau, True); add('FEUILLE', feuille); add('PLANETE', planete); add('ETOILE_PLAT', etoile_plat); add('NUAGE_PLAT', nuage_plat)
    for i in range(8): add(f'RONDIN{i}', rondin, i*pi/4)
    for i in range(8): add(f'BOULE{i}', boule, i*pi/4)
    add('CHATEAU', chateau); add('BONHOMME', bonhomme); add('TERRIER', terrier); add('BOUTON', bouton, False); add('BOUTON_ON', bouton, True); add('CLE', cle); add('PORTE_CLE', porte_cle); add('COURONNE', couronne, 0, 0)
    for w in range(7):
        for v in range(3): add(f'SOL{w}_{v}', sol, w, v)
        for v in range(3): add(f'HERBE{w}_{v}', herbe, w, v)
        add(f'BORD{w}_G', bord, w, False); add(f'BORD{w}_D', bord, w, True)
        for v in range(4): add(f'DECO{w}_{v}', deco, w, v)
    for w in range(7): add(f'ILE{w}', ile, w, False); add(f'ILE{w}_SEL', ile, w, True)
    for k in range(4): add(f'BLOC{k}', bloc, k)
    add('CHAMPIGNON', champignon); add('GLACE', glace); add('PORTE_BOIS', porte_bois); add('PONT', pont, False); add('PONT_FANTOME', pont, True); add('BLOC_Q', bloc_q, True); add('BLOC_U', bloc_q, False)
    for i in range(4): L[f'VAGUE{i}'] = (lambda i: lambda c: (c.rectangle(0, -20, 64, 50), c.clip(), vague(c, i)))(i)
    add('CADRE', cadre_porte, False); add('CADRE_SEL', cadre_porte, True); add('PANNEAU', panneau_porte); add('ENGRENAGE', engrenage); add('MAISON', maison); add('APPUIE0', appuie, 0); add('APPUIE1', appuie, 1)
    for l in range(3): add(f'DRAPEAU{l}', drapeau, l, False); add(f'DRAPEAU{l}_SEL', drapeau, l, True)
    add('FLECHE', fleche); add('PIQUE', pique); add('FANION0', fanion, 0); add('FANION1', fanion, 1)
    add('NUAGE', nuage); add('NUAGE_ROSE', nuage, '#fff6fb', '#ecc8ee'); add('NUAGE_NUIT', nuage, '#8a70c8', '#654fa8'); add('SAPIN', sapin, 0, 0, .8); add('ARBRE', arbre, 0, 0, .75, '#7fcf6b', '#3f9a50')
    return L

def atlas():
    T, lot = 200, []
    for n, f in liste().items():
        im = trace(f, 2*T, 2*T, T, T); b = im.getbbox()
        if not b: raise SystemExit(f'image vide : {n}')
        lot.append((n, im.crop(b), b[0]-T, b[1]-T))
    A = Image.new('RGBA', (1024, 1024)); x = y = h = 0; pos = {}
    for n, im, ox, oy in sorted(lot, key=lambda e: -e[1].height):
        if x+im.width+1 > 1024: x, y, h = 0, y+h+1, 0
        if y+im.height > 1024: raise SystemExit('atlas plein')
        A.paste(im, (x, y)); pos[n] = (x, y, im.width, im.height, ox, oy); x += im.width+1; h = max(h, im.height)
    H = 64
    while H < y+h: H *= 2
    noms = [e[0] for e in lot]
    with open(os.path.join(RACINE, 'src', 'images.h'), 'w') as o:
        o.write('/* Fichier produit par tools/gen_images.py : ne pas modifier à la main. */\nenum {\n'+''.join(f'  I_{n},\n' for n in noms)+'  I_TOTAL\n};\n')
        o.write('/* x, y, largeur, hauteur dans l atlas ; décalage du coin par rapport à l origine */\nstatic const short IMAGES[I_TOTAL][6] = {\n'+''.join('  { %s }, /* %s */\n' % (', '.join(map(str, pos[n])), n) for n in noms)+'};\n')
    return A.crop((0, 0, 1024, H))

def palette(im, n=255):
    """8 bits avec l'indice 0 (magenta) pour la transparence : 4 fois plus léger qu'en 32 bits."""
    q = im.convert('RGB').quantize(n, method=Image.Quantize.MAXCOVERAGE, dither=Image.Dither.NONE); p = q.getpalette()[:3*n]; p += [0]*(3*n-len(p))
    out = q.point(lambda i: i+1); out.putpalette([255, 0, 255]+p); out.paste(0, mask=im.getchannel('A').point(lambda a: 0 if a else 255)); return out

def scene(c):
    """Petite scène pour la LiveArea, l'icône et la bannière."""
    fond(0, 0)(c); fond(0, 1)(c); fond(0, 2)(c)
def livearea():
    d = os.path.join(RACINE, 'sce_sys'); la = os.path.join(d, 'livearea', 'contents')
    def pose(c, f, x, y, s=1, *a, **k): c.save(); c.translate(x, y); c.scale(s, s); f(c, *a, **k); c.restore()
    def sols(c, y, n=16):
        for i in range(n):
            for r in range(3): pose(c, sol, i*64, y+r*64, 1, 0, (i+r) % 3)
            pose(c, herbe, i*64, y, 1, 0, i % 3)
            if i % 2: pose(c, deco, i*64+30, y, 1, 0, i//2 % 4)
    def bg(c): c.translate(-60, -20); scene(c); sols(c, 430); pose(c, chateau, 660, 110); pose(c, oriflamme, 660, 110, 1, 0); pose(c, bloc, 128, 366, 1, 0); pose(c, bloc, 192, 366, 1, 1); pose(c, escargot, 560, 430); pose(c, chat, 330, 430); pose(c, lila, 400, 430); [pose(c, etoile, 200+i*90, 230-abs(1.5-i)*-20, 1, 25, visage=True) for i in range(4)]
    def up(im, k): return im.resize((im.width*k, im.height*k), Image.NEAREST).convert('RGB')
    def save8(im, p): im.quantize(255, method=Image.Quantize.MAXCOVERAGE, dither=Image.Dither.NONE).save(p)
    save8(up(trace(bg, 420, 250), 2), os.path.join(la, 'bg.png'))
    def st(c): c.translate(-300, -240); scene(c); sols(c, 366); pose(c, lila, 370, 366, 1, **dict(pieds=((-12, -5), (9, -9)), mains=((-24, -57), (25, -59)), bouche='rire')); pose(c, etoile, 470, 300, 1, 25, visage=True); pose(c, chat, 520, 366, 1, 0, True)
    save8(up(trace(st, 140, 79), 2), os.path.join(la, 'startup.png'))
    def ic(c): ciel(c, '#6fc3ff', '#b5e3ff', '#ffd9ec', bas=128); ell(c, 64, 140, 90, 34); paint(c, '#86d468'); pose(c, lila, 62, 120, 1, bouche='rire', mains=((-24, -60), (25, -62))); pose(c, etoile, 106, 34, .8, 20); pose(c, etoile, 18, 42, .6, 20)
    i = up(trace(ic, 64, 64), 2); save8(i, os.path.join(d, 'icon0.png'))

if __name__ == '__main__':
    os.makedirs(os.path.join(RACINE, 'images'), exist_ok=True)
    A = atlas(); A.save(os.path.join(RACINE, 'images', 'atlas.bmp')); print('atlas', A.size)
    if '--planche' in sys.argv: P = Image.new('RGBA', A.size, '#7f8fb0'); P.alpha_composite(A); P.convert('RGB').save(sys.argv[sys.argv.index('--planche')+1]); 
    for w in range(7):
        for p in range(3): palette(trace(fond(w, p), LF//2 if p else 480, 272)).save(os.path.join(RACINE, 'images', f'fond{w}_{p}.bmp'))
    livearea()
