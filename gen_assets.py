#!/usr/bin/env python3
"""Génère les voix (espeak-ng + mbrola fr4), et les bruitages (les images : tools/gen_images.py)."""
import math, os, struct, subprocess, wave, random

ROOT = os.path.dirname(os.path.abspath(__file__))
VOIX = os.path.join(ROOT, "voix")
os.makedirs(VOIX, exist_ok=True)
RATE = 22050

from phrases import LANGUES  # textes dits par le jeu, en français, anglais et espagnol

def tts(name, text, langue="fr"):
    """Une phrase -> voix/<langue>/<name>.wav (mono 22 050 Hz, volume normalisé).
    Français : espeak-ng + mbrola fr4 (voix d'origine). Anglais et espagnol :
    SVOX Pico (voix féminines ; en espagnol, les voix mbrola ont des trous)."""
    raw = f"/tmp/{langue}_{name}_raw.wav"
    if langue == "fr":
        subprocess.run(["espeak-ng", "-v", "mb-fr4", "-s", "128", "-p", "60", "-w", raw, text], check=True)
    else:
        loc = {"en": "en-US", "es": "es-ES"}[langue]
        subprocess.run(["pico2wave", "-l", loc, "-w", raw,
                        f"<pitch level='115'><speed level='88'>{text}</speed></pitch>"], check=True)
    os.makedirs(os.path.join(VOIX, langue), exist_ok=True)
    out = os.path.join(VOIX, langue, name + ".wav")
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", raw, "-af",
                    "loudnorm=I=-16:TP=-2,apad=pad_dur=0.15",
                    "-ar", str(RATE if langue == "fr" else 16000), "-ac", "1",  # Pico parle en 16 kHz : inutile de grossir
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

if __name__ == "__main__":
    import sys
    # python3 gen_assets.py                      : tout (voix des 3 langues, bruitages)
    # python3 gen_assets.py en                    : toutes les voix anglaises
    # python3 gen_assets.py fr debut7 cle ...      : seulement ces voix françaises
    args = sys.argv[1:]
    if args and args[0] in LANGUES:
        langue, noms = args[0], args[1:] or list(LANGUES[args[0]])
        for k in noms: tts(k, LANGUES[langue][k], langue)
        print("ok", len(noms), "voix", langue); sys.exit()
    for langue, phrases in LANGUES.items():
        for k, v in phrases.items(): tts(k, v, langue)
    sfx()
    print("ok")
