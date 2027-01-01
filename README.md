# Princesse Lila

Site du jeu : https://hoopshaker.github.io/princesse-lila/ (fichiers dans `docs/`, publié par GitHub Pages depuis le miroir).

Jeu homebrew PS Vita pour apprendre les jeux de plateforme à un enfant de 4 ans,
en 7 mondes de 6 niveaux
qui ne sait pas encore lire. Toutes les consignes sont vocales. Le jeu n'a ni
mort, ni chrono, ni game over, et tous les boutons font sauter.

![Carte du monde](docs/captures/carte.png)
![Champignons](docs/captures/champignons.png)
![Radeaux](docs/captures/radeaux.png)
![Grand final](docs/captures/final.png)

## Niveaux

| # | Thème | Ce qu'on apprend |
|---|-------|------------------|
| 1 | Avancer | marcher vers la droite |
| 2 | Blocs | sauter ; rester appuyé pour sauter plus haut |
| 3 | Marches | monter sur des plateformes |
| 4 | Trous | sauter au-dessus du vide (on revient juste avant si on tombe) |
| 5 | Escargots | sauter par-dessus ou dessus |
| 6 | Nuages mobiles | attendre le bon moment |
| 7 | Champignons | marcher sur un champignon pour sauter par-dessus un mur trop haut |
| 8 | Blocs surprise | sauter *sous* un bloc et le taper avec la tête |
| 9 | Le petit chat | finir un parcours avec un ami qui suit (il refait les mêmes sauts) |
| 10 | La clé | revenir en arrière (à gauche) chercher la clé avant le château |
| 11 | Nuages ascenseurs | attendre que le nuage descende, monter dessus, descendre en haut |
| 12 | Le gros escargot | rebondir trois fois sur sa coquille pour le réveiller |
| 13 | La plage | sauter les trous d'eau, ramasser les coquillages |
| 14 | Les crabes | des ennemis plus rapides, qui vont plus loin |
| 15 | Les radeaux | ne pas s'attarder : un radeau coule au bout de 2,4 s |
| 16 | Radeaux en série | enchaîner les sauts sans s'arrêter |
| 17 | Crabes et radeaux | combiner |
| 18 | La grande traversée | longue traversée de radeau en radeau |
| 19 | La forêt | souches et petits trous |
| 20 | Les troncs qui roulent | sauter au bon moment devant ce qui arrive |
| 21 | Les feuilles qui tombent | marcher sans s'arrêter sur un pont de feuilles |
| 22 | Feuilles en escalier | sauter de feuille en feuille, en montant puis en descendant |
| 23 | Troncs et feuilles | combiner |
| 24 | Le cœur de la forêt | tout ce qui précède |
| 25 | La neige | sauter les trous dans la neige |
| 26 | La glace | on glisse : lâcher la flèche avant le trou, ou sauter |
| 27 | Les boules de neige | sauter au bon moment (lancées par un bonhomme de neige) |
| 28 | Les pingouins | ennemis rapides qui glissent sur la glace |
| 29 | Les îles de glace | sauter d'une petite île glissante à l'autre |
| 30 | Le sommet | tout ce qui précède |
| 31 | Le ciel | gravité légère : sauts plus hauts, plus longs, plus lents |
| 32 | Les planètes rebondissantes | rebondir sur une planète pour traverser un grand vide |
| 33 | Les étoiles filantes | monter sur une plateforme qui traverse le vide |
| 34 | La grande tour | rebondir sur la planète pour monter tout en haut |
| 35 | Étoiles et planètes | combiner |
| 36 | La voie lactée | tout ce qui précède |
| 37 | Le château de la nuit | marches de pierre et petits trous |
| 38 | Les boutons | sauter sur un gros bouton rouge ouvre la porte |
| 39 | Les ponts magiques | le bouton fait apparaître un pont (visible en transparence) |
| 40 | Les chauves-souris | attendre qu'elles remontent pour passer dessous |
| 41 | Boutons et chauves-souris | combiner |
| 42 | Le grand final | tous les amis rencontrés attendent la princesse au château |

Après le titre, une **carte du monde** : une île par monde, reliées par un
chemin. Flèche gauche/droite : la princesse saute d'île en île et la voix dit
le nom du monde ; un bouton (ou toucher l'île) : on entre et on choisit l'une
des six portes. Start ou la maison en haut à gauche : retour à la carte. Rien
n'est bloqué. Une couronne marque chaque niveau fini, un drapeau chaque monde
fini ; la progression est enregistrée dans `ux0:data/princesse/progres.txt`.

Chaque monde a son thème (`THEMES` dans `src/main.c` : ciel, collines, sol).

Les niveaux sont décrits en ASCII dans `src/main.c` (tableau `LEVELS`) :
`#` sol, `B` bloc, `*` étoile, `P` départ, `C` château, `E` escargot,
`M`/`N` nuage mobile (amplitude de 2 ou 3 cases), `J` champignon (dans le sol),
`Q` bloc surprise, `K` chaton, `Y` clé, `V` nuage ascenseur (le dessus du nuage
arrive au ras de cette case en haut, un petit saut au-dessus du sol en bas),
`G` gros escargot, `X` crabe, `R` radeau (dans l'eau, 2 cases), `O` lanceur
de troncs (ils roulent vers la gauche ; boules de neige dans la neige), `L` feuille
qui tombe (2 cases), `I` glace, `Z` pingouin, `W` étoile filante (glisse sur 4 cases), `H` planète
qui fait rebondir, `T` gros bouton (ouvre les portes `D` et fait apparaître les
ponts `A` jusqu'au bouton suivant), `v` chauve-souris.

Test PC : `TRACE=n ./host_test` affiche le trajet du robot dans le niveau n
(position, hauteur des pieds, plate-forme) pour comprendre un échec.

Pour ajouter une voix : l'écrire dans `PHRASES` (`gen_assets.py`), l'ajouter à
`SNAMES` (`src/main.c`) puis `python3 gen_assets.py <nom>` (seulement elle).

## Langues

Le jeu parle français, anglais et espagnol. Au premier lancement, il prend la
langue de la console (anglais si ce n'est ni le français ni l'espagnol). Sur la
carte du monde, la roue dentée en haut à droite (ou Select) ouvre l'écran des
paramètres : trois drapeaux, chaque langue se présente dans sa propre voix ; le
choix est enregistré dans `ux0:data/princesse/langue.txt` (supprimer ce fichier
pour revenir à la langue de la console).

Textes : `phrases.py` (même clé dans les trois langues). Voix : français avec
espeak-ng + mbrola fr4, anglais et espagnol avec SVOX Pico (`pico2wave`, voix
féminines ; les voix mbrola espagnoles ont des trous). Fichiers dans
`voix/fr`, `voix/en`, `voix/es` ; bruitages et musique dans `voix/`.

## Commandes

- Croix directionnelle ou stick gauche : avancer et reculer
- N'importe quel bouton (croix, rond, carré, triangle, L, R) : sauter
- Start : revenir au menu
- Menu : choisir une porte à la flèche ou en touchant l'écran avant (le pavé arrière est ignoré)

## Remplacer les voix

Un fichier `.wav` posé dans `ux0:data/princesse/voix/<langue>/` (`fr`, `en` ou
`es` ; pour le français, aussi directement dans `ux0:data/princesse/voix/`)
remplace la voix d'origine du même nom (par exemple `saute.wav` ou `gagne.wav`). La liste des
noms se trouve dans `voix/` et dans `SNAMES` (`src/main.c`). Les fichiers
doivent être en WAV PCM ; ils sont convertis automatiquement au chargement.

## Arborescence

```
src/main.c        tout le jeu (C + SDL2), avec un mode test PC (-DHOST)
gen_assets.py     génère les voix (espeak-ng + mbrola fr4) et les bruitages
tools/gen_images.py  dessine toutes les images en pixel art (pycairo, Pillow) : images/, src/images.h, LiveArea
voix/             fichiers WAV générés (versionnés pour compiler sans espeak)
sce_sys/          icône, fond et écran de démarrage LiveArea, template.xml
CMakeLists.txt    compilation VitaSDK et création du .vpk
```

## Compiler pour la Vita

Prérequis : [VitaSDK](https://vitasdk.org) installé, `$VITASDK` défini et
`$VITASDK/bin` ajouté au `PATH`.

```sh
vdpm sdl2                # SDL2 pour Vita
mkdir build && cd build
cmake ..
make                     # produit princesse.vpk
```

On installe ensuite `princesse.vpk` avec VitaShell. Le Title ID est `PRLA00001`.

## Tester sur la Vita sans VitaShell

Avec [vitacompanion](https://github.com/devnoname120/vitacompanion) installé sur
la console (`vitacompanion.suprx` sous `*main` et `vitacompanion_kernel.skprx`
sous `*KERNEL` dans le `config.txt` de taiHEN), depuis le réseau local :

```sh
tools/deployer-vita.sh <ip-vita>            # compile, remplace eboot.bin et les voix, relance
tools/deployer-vita.sh <ip-vita> mesurer    # images par seconde, ligne par seconde
tools/deployer-vita.sh <ip-vita> installer-vpk   # première installation
```

Si `ux0:data/princesse/mesure.txt` existe, le jeu écrit chaque seconde
`ux0:data/princesse/perf.txt` (120 dernières secondes ; l'écriture coûte ~20 ms,
d'où ce fichier témoin). Select affiche la mesure à l'écran (barre verte = 60
images/s).

**Mode robot sur console** : poser `ux0:data/princesse/robot.txt` contenant
« premier dernier » (ex. `13 18`) puis lancer le jeu. Le robot du test PC joue
ces niveaux avec le vrai rendu et écrit `robot_log.txt` (fini ou non, temps,
étoiles, images/s minimum). Le fichier est effacé au lancement et la
progression de l'enfant n'est pas touchée.

## Régénérer les sons et les images (facultatif)

```sh
sudo apt install espeak-ng mbrola mbrola-fr4 libttspico-utils ffmpeg
pip install pillow
python3 gen_assets.py            # tout
python3 gen_assets.py en         # toutes les voix anglaises
python3 gen_assets.py fr cle     # une seule voix
```

⚠️ Les PNG de `sce_sys/` doivent être des PNG **8 bits avec palette**.
Un PNG 4 bits ou RGB fait échouer l'installation avec l'erreur
**0x8010113D**. `gen_assets.py` gère déjà ce point avec sa fonction `save8`.
Si tu retouches les images à la main, vérifie que l'octet 24 du fichier vaut 8
et l'octet 25 vaut 3.

## Tester sur PC

```sh
gcc -O2 -DHOST src/main.c -o host_test $(sdl2-config --cflags --libs) -lm
SDL_AUDIODRIVER=dummy ./host_test
```

Le test mesure la hauteur des sauts. Un robot joue ensuite les 6 niveaux et
vérifie qu'ils sont faisables. Le programme enregistre enfin des captures
`shot_*.bmp`.

## CI

`.forgejo/workflows/ci.yml`, à chaque push sur `main` : test PC (le robot doit
finir les 6 niveaux), compilation du `.vpk` dans l'image VitaSDK épinglée, puis
release Forgejo `v<VITA_VERSION>` avec le `.vpk` si cette version n'existe pas
encore. La même étape pousse `main` vers le miroir public
https://github.com/Hoopshaker/princesse-lila et y crée la release (secret
`GH_MIRROR_TOKEN`, variable `MIRROR_REPO`) : c'est elle que lisent les catalogues
NeoVitaDB et VitaForge. Pour publier une nouvelle version, monter `VITA_VERSION`
dans `CMakeLists.txt`.

Le SDL2 actuel de VitaSDK embarque un rendu OpenGL (vitaGL) : le jeu impose le
rendu natif `VITA gxm` (`main.c`) et lie vitaGL avec un stub faible de
`libshacccg`, pour démarrer sans ce module sur la console.
