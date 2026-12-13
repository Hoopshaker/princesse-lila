#!/usr/bin/env python3
"""Génère les voix (espeak-ng + mbrola fr4), les bruitages et les images LiveArea."""
import math, os, struct, subprocess, wave, random
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.abspath(__file__))
VOIX = os.path.join(ROOT, "voix")
SYS = os.path.join(ROOT, "sce_sys")
os.makedirs(VOIX, exist_ok=True)
os.makedirs(os.path.join(SYS, "livearea", "contents"), exist_ok=True)
RATE = 22050

PHRASES = {
    "bonjour":   "Bonjour ! Je suis la princesse Lila. Aide-moi à ramasser les étoiles !",
    "choisis":   "Choisis un niveau avec la flèche, puis appuie sur un bouton !",
    "niveau1":   "Niveau un.",
    "niveau2":   "Niveau deux.",
    "niveau3":   "Niveau trois.",
    "niveau4":   "Niveau quatre.",
    "niveau5":   "Niveau cinq.",
    "niveau6":   "Niveau six.",
    "debut4":    "Attention aux trous ! Saute par-dessus !",
    "debut5":    "Voici les escargots ! Saute par-dessus, ou saute dessus !",
    "debut6":    "Monte sur les nuages ! Attends que le nuage arrive, puis avance dessus !",
    "trou":      "Un trou ! Saute au-dessus du trou !",
    "escargot":  "Saute par-dessus l'escargot !",
    "aie":       "Oh, un escargot ! Saute par-dessus !",
    "attends":   "Attends que le nuage arrive tout près, puis avance dessus !",
    "boing":     "Boing !",
    "debut1":    "Appuie sur la flèche pour marcher vers la droite. Va jusqu'au château !",
    "debut2":    "Attention, des blocs ! Appuie sur un bouton pour sauter !",
    "debut3":    "Saute sur les marches pour monter tout en haut !",
    "avance":    "Avance vers la droite, avec la flèche !",
    "saute":     "Appuie sur un bouton pour sauter !",
    "plushaut":  "Celui-là est grand ! Reste appuyé sur le bouton pour sauter plus haut !",
    "monte":     "Saute sur la marche !",
    "etoile1":   "Une étoile !",
    "etoile2":   "Bravo !",
    "etoile3":   "Super !",
    "etoile4":   "Encore une !",
    "bienjoue":  "Bien sauté !",
    "gagne":     "Bravo ! Tu es arrivée au château ! Tu as réussi !",
    "championne":"Tu as fini tous les niveaux ! Tu es une championne !",
    "oups":      "Oups ! On recommence ici.",
    # carte du monde
    "carte":     "Choisis un monde avec la flèche, puis appuie sur un bouton !",
    "monde_fini":"Bravo ! Tu as fini tout ce monde ! Tu gagnes un drapeau !",
    "monde1":    "La prairie !",
    "monde2":    "Le jardin magique !",
    "monde3":    "La plage !",
    "monde4":    "La forêt !",
    "monde5":    "La montagne de neige !",
    "monde6":    "Le ciel des étoiles !",
    "monde7":    "Le château de la nuit !",
    # monde 3 : la plage
    "debut13":   "Bienvenue à la plage ! Ramasse les coquillages, et saute par-dessus l'eau !",
    "debut14":   "Voici des crabes ! Ils marchent vite, de côté. Saute par-dessus, ou saute dessus !",
    "debut15":   "Des radeaux ! Saute dessus, mais ne reste pas trop longtemps : ils s'enfoncent dans l'eau !",
    "debut16":   "Plein de radeaux ! Saute de l'un à l'autre, sans t'arrêter !",
    "debut17":   "Des crabes et des radeaux ! Fais bien attention !",
    "debut18":   "La grande traversée ! Saute de radeau en radeau jusqu'au château !",
    "eau":       "Attention à l'eau ! Saute par-dessus !",
    "radeau":    "Saute sur le radeau !",
    "vite":      "Vite, saute ! Le radeau s'enfonce !",
    "crabe":     "Saute par-dessus le crabe !",
    "plouf":     "Plouf ! On recommence ici.",
    # monde 4 : la forêt
    "debut19":   "Bienvenue dans la forêt ! Saute par-dessus les souches et les trous !",
    "debut20":   "Attention, des troncs roulent vers toi ! Saute par-dessus au bon moment !",
    "debut21":   "Des feuilles au-dessus des trous ! Marche vite dessus, sans t'arrêter : elles tombent !",
    "debut22":   "Les feuilles font un escalier ! Saute de feuille en feuille, sans t'arrêter !",
    "debut23":   "Des feuilles et des troncs ! Tu vas y arriver !",
    "debut24":   "Le cœur de la forêt ! Montre tout ce que tu sais faire !",
    "tronc":     "Un tronc arrive ! Saute par-dessus !",
    "feuille":   "Marche vite sur les feuilles !",
    "vite_feuille": "Vite, avance ! La feuille va tomber !",
    # monde 5 : la montagne de neige
    "debut25":   "Bienvenue à la montagne ! Il neige ! Saute par-dessus les trous !",
    "debut26":   "Attention, de la glace ! Ça glisse ! Lâche la flèche avant le trou, ou saute !",
    "debut27":   "Le bonhomme de neige lance des boules ! Saute par-dessus au bon moment !",
    "debut28":   "Des pingouins glissent sur la glace ! Saute par-dessus, ou saute dessus !",
    "debut29":   "Des îles de glace au-dessus des trous ! Saute de l'une à l'autre, doucement !",
    "debut30":   "Le sommet de la montagne ! Tu es presque une grande championne !",
    "glace":     "Ça glisse ! Lâche la flèche, ou saute !",
    "boule":     "Une boule de neige arrive ! Saute par-dessus !",
    "pingouin":  "Saute par-dessus le pingouin !",
    # monde 6 : le ciel des étoiles
    "debut31":   "Bienvenue dans le ciel ! Ici, tu sautes très haut et très loin, tout doucement !",
    "debut32":   "Des planètes ! Saute dessus, elles te font rebondir jusqu'aux étoiles !",
    "debut33":   "Des étoiles filantes ! Attends qu'elle arrive, monte dessus, et descends de l'autre côté !",
    "debut34":   "Une très grande tour ! Rebondis sur la planète pour monter tout en haut !",
    "debut35":   "Des étoiles filantes et des planètes ! Tu sais tout faire !",
    "debut36":   "La voie lactée ! Le plus beau voyage du ciel !",
    "planete":   "Saute sur la planète !",
    "etoile_filante": "Attends l'étoile filante, puis monte dessus !",
    # monde 7 : le château de la nuit
    "debut37":   "Bienvenue au château de la nuit ! Monte les marches de pierre !",
    "debut38":   "Une porte fermée ! Saute sur le gros bouton rouge pour l'ouvrir !",
    "debut39":   "Il n'y a pas de pont ! Saute sur le bouton rouge, et le pont magique va apparaître !",
    "debut40":   "Des chauves-souris ! Attends qu'elles montent, puis passe dessous !",
    "debut41":   "Des boutons et des chauves-souris ! Tu sais tout faire !",
    "debut42":   "Le grand final ! Tous tes amis t'attendent au château !",
    "bouton":    "Saute sur le gros bouton rouge !",
    "clic":      "Clic ! Regarde, c'est ouvert !",
    "chauve":    "Attends que la chauve-souris monte, puis passe dessous !",
    "fin":       "Bravo ! Tous tes amis sont au château avec toi ! Tu as fini tout le jeu ! Tu es la plus grande des championnes !",
    # monde 2
    "niveau7":   "Niveau sept.",
    "niveau8":   "Niveau huit.",
    "niveau9":   "Niveau neuf.",
    "niveau10":  "Niveau dix.",
    "niveau11":  "Niveau onze.",
    "niveau12":  "Niveau douze.",
    "debut7":    "Voici des champignons rouges ! Marche dessus, ils te font sauter très très haut !",
    "debut8":    "Des blocs surprise ! Saute sous un bloc jaune, et tape-le avec ta tête !",
    "debut9":    "Un petit chat s'est perdu. Va le chercher, et ramène-le au château !",
    "debut10":   "La porte du château est fermée. Il faut trouver la clé. Elle est cachée à gauche !",
    "debut11":   "Voici des nuages ascenseurs ! Attends que le nuage descende, saute dessus, et il te monte tout en haut !",
    "debut12":   "Un gros escargot dort devant le château. Saute sur sa coquille pour le réveiller !",
    "champignon":"Marche sur le champignon rouge !",
    "surprise":  "Saute sous le bloc jaune !",
    "chaton":    "Oh, le petit chat ! Il te suit. Allez, au château !",
    "cle_gauche":"La clé est à gauche. Va vers la gauche !",
    "cle":       "Bravo, tu as trouvé la clé ! Maintenant, va au château !",
    "porte":     "La porte est fermée. Il faut d'abord trouver la clé !",
    "ascenseur": "Attends que le nuage descende, puis saute dessus !",
    "gros_escargot": "Saute sur la coquille du gros escargot !",
    "un":        "Un !",
    "deux":      "Deux !",
    "trois":     "Trois ! Il est réveillé ! Il te laisse passer !",
}

def tts(name, text):
    raw = f"/tmp/{name}_raw.wav"
    subprocess.run(["espeak-ng", "-v", "mb-fr4", "-s", "128", "-p", "60", "-w", raw, text], check=True)
    out = os.path.join(VOIX, name + ".wav")
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", raw, "-af",
                    "loudnorm=I=-16:TP=-2,apad=pad_dur=0.15", "-ar", str(RATE), "-ac", "1",
                    "-sample_fmt", "s16", out], check=True)

def write_wav(name, samples):
    with wave.open(os.path.join(VOIX, name + ".wav"), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", max(-32767, min(32767, int(s * 32767)))) for s in samples))

def env(i, n, a=0.01, r=0.3):
    t = i / RATE; d = n / RATE
    return min(1, t / a) * max(0, min(1, (d - t) / r))

def sfx():
    # saut : glissando montant
    n = int(RATE * 0.22); ph = 0; s = []
    for i in range(n):
        f = 300 + 600 * i / n; ph += 2 * math.pi * f / RATE
        s.append(0.35 * (1 if math.sin(ph) > 0 else -1) * 0.5 * env(i, n, 0.005, 0.1))
    write_wav("sfx_saut", s)
    # étoile : arpège cristallin
    s = []
    for f in (1318, 1568, 2093, 2637):
        n = int(RATE * 0.08)
        s += [0.4 * math.sin(2 * math.pi * f * i / RATE) * env(i, n, 0.002, 0.06) for i in range(n)]
    n = int(RATE * 0.3)
    s += [0.3 * math.sin(2 * math.pi * 2637 * i / RATE) * env(i, n, 0.002, 0.3) for i in range(n)]
    write_wav("sfx_etoile", s)
    # victoire : petite fanfare
    notes = [(523, .15), (659, .15), (784, .15), (1047, .45), (784, .15), (1047, .6)]
    s = []
    for f, d in notes:
        n = int(RATE * d)
        s += [0.3 * (math.sin(2*math.pi*f*i/RATE) + 0.4*math.sin(4*math.pi*f*i/RATE)) * env(i, n, 0.01, 0.1) for i in range(n)]
    write_wav("sfx_victoire", s)
    # menu : bip doux
    n = int(RATE * 0.1)
    write_wav("sfx_menu", [0.3 * math.sin(2*math.pi*880*i/RATE) * env(i, n, 0.005, 0.08) for i in range(n)])
    # musique de fond : comptine en boucle (8 s)
    mel = [67,69,71,67, 67,69,71,67, 71,72,74,0, 71,72,74,0, 74,76,74,72,71,67, 74,76,74,72,71,67, 67,62,67,0, 67,62,67,0]
    durs= [1,1,1,1, 1,1,1,1, 1,1,2,0, 1,1,2,0, .5,.5,.5,.5,1,1, .5,.5,.5,.5,1,1, 1,1,2,0, 1,1,2,0]
    beat = 0.28; s = []
    for m, d in zip(mel, durs):
        if d == 0: continue
        n = int(RATE * beat * d)
        if m == 0: s += [0]*n; continue
        f = 440 * 2 ** ((m - 69) / 12)
        s += [0.12 * (math.sin(2*math.pi*f*i/RATE) + 0.3*math.sin(2*math.pi*2*f*i/RATE)) * env(i, n, 0.01, 0.12) for i in range(n)]
    write_wav("musique", s)

def princess(draw, cx, base, scale):
    # princesse simple en formes : robe rose, cheveux bruns, couronne dorée
    s = scale
    draw.polygon([(cx-22*s, base), (cx+22*s, base), (cx+10*s, base-40*s), (cx-10*s, base-40*s)], fill=(240,110,170))
    draw.rectangle([cx-9*s, base-52*s, cx+9*s, base-38*s], fill=(240,110,170))
    draw.ellipse([cx-13*s, base-80*s, cx+13*s, base-52*s], fill=(120,70,40))
    draw.ellipse([cx-10*s, base-76*s, cx+10*s, base-54*s], fill=(255,214,180))
    draw.ellipse([cx-6*s, base-68*s, cx-2*s, base-63*s], fill=(40,40,60))
    draw.ellipse([cx+2*s, base-68*s, cx+6*s, base-63*s], fill=(40,40,60))
    draw.polygon([(cx-10*s, base-80*s), (cx-10*s, base-92*s), (cx-5*s, base-85*s), (cx, base-94*s),
                  (cx+5*s, base-85*s), (cx+10*s, base-92*s), (cx+10*s, base-80*s)], fill=(255,200,40))

def star(draw, cx, cy, r, col=(255,220,60)):
    pts = []
    for k in range(10):
        a = -math.pi/2 + k*math.pi/5; rr = r if k % 2 == 0 else r*0.45
        pts.append((cx + rr*math.cos(a), cy + rr*math.sin(a)))
    draw.polygon(pts, fill=col)

def save8(im, path):
    q = im.convert("RGB").quantize(colors=256)
    pal = q.getpalette()[:768]; pal += [0] * (768 - len(pal)); q.putpalette(pal)
    q.save(path, bits=8, optimize=False)

def images():
    # icon0 128x128
    im = Image.new("RGB", (128,128), (150,210,255)); d = ImageDraw.Draw(im)
    d.rectangle([0,104,128,128], fill=(90,190,90))
    princess(d, 64, 110, 1.05); star(d, 22, 24, 14); star(d, 108, 30, 10)
    save8(im, os.path.join(SYS, "icon0.png"))
    # bg0 840x500
    im = Image.new("RGB", (840,500), (150,210,255)); d = ImageDraw.Draw(im)
    for y in range(500):
        c = (int(150+60*y/500), int(210+30*y/500), 255); d.line([(0,y),(840,y)], fill=c)
    d.ellipse([-100,330,400,700], fill=(120,210,110)); d.ellipse([350,350,950,750], fill=(100,195,100))
    d.rectangle([0,430,840,500], fill=(90,190,90))
    d.rectangle([620,250,760,430], fill=(250,230,240))
    for x in (620,660,700,740): d.rectangle([x,230,x+20,250], fill=(250,230,240))
    d.rectangle([670,350,710,430], fill=(170,90,140)); d.polygon([(690,150),(650,230),(730,230)], fill=(240,110,170))
    princess(d, 300, 440, 3.2)
    for (x,y,r) in ((90,90,30),(500,70,22),(560,180,16),(150,230,18)): star(d, x, y, r)
    save8(im, os.path.join(SYS, "livearea", "contents", "bg.png"))
    # startup 280x158
    im = Image.new("RGB", (280,158), (255,190,220)); d = ImageDraw.Draw(im)
    princess(d, 140, 150, 1.4); star(d, 40, 40, 20); star(d, 240, 50, 16)
    save8(im, os.path.join(SYS, "livearea", "contents", "startup.png"))
    with open(os.path.join(SYS, "livearea", "contents", "template.xml"), "w") as f:
        f.write("""<?xml version="1.0" encoding="utf-8"?>
<livearea style="a1" format-ver="01.00" content-rev="1">
  <livearea-background>
    <image>bg.png</image>
  </livearea-background>
  <gate>
    <startup-image>startup.png</startup-image>
  </gate>
</livearea>
""")

if __name__ == "__main__":
    import sys
    if len(sys.argv) > 1:  # python3 gen_assets.py debut7 cle ... : seulement ces voix
        for k in sys.argv[1:]: tts(k, PHRASES[k])
        print("ok", len(sys.argv) - 1, "voix"); sys.exit()
    for k, v in PHRASES.items(): tts(k, v)
    sfx(); images()
    print("ok", len(os.listdir(VOIX)), "sons")
