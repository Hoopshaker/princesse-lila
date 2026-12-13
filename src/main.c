/*
 * Princesse Lila — jeu d'entraînement aux jeux de plateforme pour PS Vita.
 * Pensé pour une enfant de 4 ans qui ne lit pas : consignes vocales,
 * aucune mort, aucun chrono, tous les boutons font sauter.
 *
 * Compile pour Vita (VitaSDK + SDL2) ou pour PC avec -DHOST (tests et captures).
 */
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef HOST
#include <psp2/power.h>
#include <sys/stat.h>
#endif

#define SW 960
#define SH 544
#define TILE 64
#define ROWS 9
#define OFFY (-32)
#define MAXW 64

/* ------------------------------------------------------------------ */
/* Niveaux : '#' sol, 'B' bloc, '*' étoile, 'P' départ, 'C' château,    */
/* 'E' escargot, 'M'/'N' nuage qui glisse, 'J' champignon, 'Q' bloc     */
/* surprise, 'K' chaton, 'Y' clé, 'V' nuage ascenseur, 'G' gros escargot, */
/* 'X' crabe, 'R' radeau qui s'enfonce (posé dans l'eau, 2 cases de large), */
/* 'O' lanceur de troncs qui roulent vers la gauche, 'L' feuille qui tombe, */
/* 'I' glace (on glisse), 'Z' pingouin ; dans la neige, 'O' lance des boules, */
/* 'W' étoile filante (glisse sur 4 cases), 'H' planète qui fait rebondir     */
/* ------------------------------------------------------------------ */
static const char *LEVELS[36][ROWS] = {
  { /* 1 : avancer */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "..P......*......*......*......*......*....C.....",
    "################################################",
    "################################################",
  },
  { /* 2 : sauter (petits blocs puis grands blocs) */
    "................................................",
    "................................................",
    "................................................",
    "..................................*.....*.......",
    "..........*.......*.......*.....................",
    "..................................B.....B.......",
    "..P.......B.......B.......B.......B.....B..C....",
    "################################################",
    "################################################",
  },
  { /* 3 : monter des marches */
    "................................................",
    "................................................",
    "..................................**............",
    ".................**..............BBBB...........",
    "...............BBBBBB..........BBBBBBBB.........",
    ".......*.....BBBBBBBBBB......BBBBBBBBBBBB.C.....",
    "..P........BBBBBBBBBBBBBB..BBBBBBBBBBBBBBBB.....",
    "################################################",
    "################################################",
  },
  { /* 4 : sauter les trous */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "............*.......*.......*.......*...........",
    "..P....*..................................C.....",
    "############.######..######..######..###########",
    "############.######..######..######..###########",
  },
  { /* 5 : les escargots */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "...........*.......*.......*.......*............",
    "................................................",
    "..P....*...E.......E.......E.......E......C.....",
    "################################################",
    "################################################",
  },
  { /* 6 : les nuages qui bougent */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "..P...*.....*.........*.........*.........C.....",
    "##########M...######M...######N....#############",
    "##########....######....######.....#############",
  },
  { /* 7 : champignons */
    "................................................",
    "................................................",
    ".......................**........*..............",
    "...........*..........###..........*............",
    "..........##..........###.......................",
    "..........##..........###.......................",
    "..P..*....##....*.....###.................C.....",
    "#########J###########J###########J##############",
    "################################################",
  },
  { /* 8 : blocs surprise */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    ".......Q.....QQ.......Q.......QQQ...............",
    "................................................",
    "..P...............B.......B...............C.....",
    "################################################",
    "################################################",
  },
  { /* 9 : le petit chat */
    "................................................",
    "................................................",
    "................................................",
    ".............................*..................",
    ".............*......*........B..................",
    "............................BB..................",
    "..P....K..*..B..........*..BBB......*.....C.....",
    "###################..###########################",
    "###################..###########################",
  },
  { /* 10 : la clé */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "........*.................*......*..............",
    ".....*..........................................",
    "...Y....B..*....P.........B......B....*...C.....",
    "################################################",
    "################################################",
  },
  { /* 11 : les nuages ascenseurs */
    "................................................",
    "................................................",
    "............................*.*.*...............",
    "..............*.*.......V.########..............",
    "..........V.#######.......########..............",
    "............#######.......########..............",
    "..P..*......#######.......########....*...C.....",
    "################################################",
    "################################################",
  },
  { /* 12 : le gros escargot */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "........Q.......*......*........................",
    ".......................................*........",
    "..P..*..........E......B....*...G.........C.....",
    "################################################",
    "################################################",
  },
  { /* 13 : la plage */
    "................................................",
    "................................................",
    "................................................",
    "..........................*.....................",
    "....................*...........................",
    "............*........*....B....*................",
    "..P...*...................BB.........*....C.....",
    "############.#######..#########.################",
    "############.#######..#########.################",
  },
  { /* 14 : les crabes */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "............*.........*..........*..............",
    "................................................",
    "..P...*.....X.........X.....*....X....*...C.....",
    "################################################",
    "################################################",
  },
  { /* 15 : les radeaux */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "...............**............**.................",
    "..P....*..............*..............*....C.....",
    "##############.R..##########.R..################",
    "##############....##########....################",
  },
  { /* 16 : radeaux en série */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "............*..*..*............*..*.............",
    "..P..*...................*.............*...C....",
    "##########.R..R..R..R.#######.R..R..############",
    "##########............#######.......############",
  },
  { /* 17 : crabes et radeaux */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    ".......*............*...............*...........",
    ".............*............*..*..................",
    "..P....X............X...............X......C....",
    "############.R..#########.R..R..################",
    "############....#########.......################",
  },
  { /* 18 : la grande traversée */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    ".......................*..............*.........",
    "..........*..*..*............*..*...............",
    "..P....................X..............X....C....",
    "########.R..R..R..R.#######.R..R..##############",
    "########............#######.......##############",
  },
  { /* 19 : la forêt */
    "................................................",
    "................................................",
    "................................................",
    "...............................*................",
    ".................*......*.......................",
    "...........*...................B................",
    "..P...*..........B.............B.....*....C.....",
    "###########.############..######################",
    "###########.############..######################",
  },
  { /* 20 : les troncs qui roulent */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "..............*...........*.........*...........",
    "................................................",
    "..P...*.............*...........*.......O.C.....",
    "################################################",
    "################################################",
  },
  { /* 21 : les feuilles qui tombent */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    ".............*..*..........*..*.................",
    "..P...*..............*...............*....C.....",
    "############L.L.L.########L.L.L.################",
    "############......########......################",
  },
  { /* 22 : feuilles en escalier */
    "................................................",
    "................................................",
    "................................................",
    ".................*..............................",
    "..............*.....*...........................",
    "...........*....L......*........................",
    "..P..........L.....L.............*....*...C.....",
    "##########L...........L.L..#####################",
    "##########.................#####################",
  },
  { /* 23 : troncs et feuilles */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "......................*...........*.............",
    "...........*..*.................................",
    "..P..*......................*...........O.C.....",
    "##########L.L.L.################################",
    "##########......################################",
  },
  { /* 24 : le cœur de la forêt */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "....................*.............*.............",
    ".........*..*...................................",
    "..P.................B....*..O....L......*.C.....",
    "########L.L.L.################L.....L.##########",
    "########......################........##########",
  },
  { /* 25 : la neige */
    "................................................",
    "................................................",
    "................................................",
    "..............................*.................",
    ".................*....*.........................",
    "............*.................B.................",
    "..P...*..........B............B......*....C.....",
    "############.#########..########################",
    "############.#########..########################",
  },
  { /* 26 : la glace */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "..................*.............*...............",
    "..P.....*....*..........*.............*...C.....",
    "#######IIIIIIIIIII.######IIIIIII..##############",
    "##################.#############..##############",
  },
  { /* 27 : les boules de neige */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "..............*...........*.........*...........",
    "................................................",
    "..P...*.............*...........*.......O.C.....",
    "################IIIIIII#########################",
    "################################################",
  },
  { /* 28 : les pingouins */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "............*.........*..........*..............",
    "................................................",
    "..P...*.....Z.........Z.....*....Z....*...C.....",
    "#########IIIIIIIIIIIIIIIIIIIIIIIIIIII###########",
    "################################################",
  },
  { /* 29 : les îles de glace */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    ".................*..............................",
    ".............*..III..*..........................",
    "..P.........III.....III.......*.......*...C.....",
    "##########...............#######################",
    "##########...............#######################",
  },
  { /* 30 : le sommet */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "..........*............*........................",
    "..............*...............*.................",
    "..P.......Z............B...*........*...O.C.....",
    "#####IIIIIIIII..########IIIIII..################",
    "##############..##############..################",
  },
  { /* 31 : le ciel */
    "................................................",
    "................................................",
    "................*...............................",
    ".................*..............................",
    "...........*....##....*...........*.............",
    "................##..........*...................",
    "..P.............##.....................*..C.....",
    "##########...########...#########...############",
    "##########...########...#########...############",
  },
  { /* 32 : les planètes rebondissantes */
    "................................................",
    "...............*..............*.................",
    "................................................",
    ".............*..............*...................",
    "................................................",
    "................................................",
    "..P..*......H.......*......H.........*....C.....",
    "#########........#######........################",
    "#########........#######........################",
  },
  { /* 33 : les étoiles filantes */
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "................................................",
    "............*.*...........*.*...................",
    "..P..*.............*................*.....C.....",
    "##########W.....########W.....##################",
    "##########......########......##################",
  },
  { /* 34 : la grande tour */
    "................................................",
    "....................*.*.*.......................",
    "...................######.......................",
    "...................######.......................",
    "................*..######.......................",
    "...................######.......................",
    "..P....*..........H######.....*......*....C.....",
    "##############.....#############################",
    "##############.....#############################",
  },
  { /* 35 : étoiles et planètes */
    "................................................",
    "................................................",
    ".......................*........................",
    "................................................",
    "................................................",
    "..........*.*......................*.*..........",
    "..P..............*.....H......*...........C.....",
    "########W.....######.......######W.....#########",
    "########......######.......######......#########",
  },
  { /* 36 : la voie lactée */
    "................................................",
    "................................................",
    "....................*...........................",
    "........................*.......................",
    "........................##......................",
    ".........*..............##....*.*...............",
    "..P............*....H...##............*...C.....",
    "#######W.....####......#####W.....##############",
    "#######......####......#####......##############",
  },
};
#define NLEVELS 36
#define NWORLDS (NLEVELS / 6)

/* Un thème par monde : ciel (haut, bas), collines, sol, herbe, décor du fond. */
typedef struct {
  unsigned char sky0[3], sky1[3], hill[3], hill2[3], dirt[3], spot[3], grass[3], grass2[3];
  int deco;  /* 0 nuages, 1 nuit étoilée, 2 flocons, 3 arbres */
  int water; /* trous remplis d'eau, coquillages à la place des étoiles */
  int lowgrav; /* gravité légère : sauts plus hauts, plus longs et plus lents */
} Theme;
static const Theme THEMES[] = {
  /* 1 la prairie */
  { {140,200,255}, {230,240,255}, {130,215,120}, {150,215,120}, {170,110,70}, {150,95,60}, {110,200,90}, {90,180,70}, 0 },
  /* 2 le jardin magique */
  { {175,165,245}, {250,225,245}, {150,205,150}, {180,215,140}, {150,100,85}, {130,85,72}, {125,210,120}, {100,185,100}, 0 },
  /* 3 la plage */
  { {110,195,250}, {245,240,225}, {240,220,160}, {230,205,140}, {235,205,140}, {215,182,118}, {250,232,175}, {228,205,145}, 0, 1 },
  /* 4 la forêt */
  { {140,205,190}, {225,245,215}, {60,145,85}, {80,160,90}, {120,85,60}, {100,70,50}, {75,165,75}, {60,145,62}, 3, 0 },
  /* 5 la montagne de neige */
  { {150,190,235}, {240,246,255}, {235,242,252}, {218,230,246}, {205,218,238}, {185,200,228}, {252,253,255}, {222,232,248}, 2, 0 },
  /* 6 le ciel des étoiles */
  { {18,22,70}, {80,60,150}, {55,48,115}, {70,58,135}, {85,72,135}, {68,57,112}, {160,130,230}, {125,100,200}, 1, 0, 1 },
};
static int themeW; /* monde dont on dessine le décor */

static char grid[ROWS][MAXW + 1];
static int terrainLevel = -1; /* niveau dont le sol est en cache (-1 : à redessiner) */

/* escargots */
#define EW 52
#define EH 40
typedef struct { float x, y, x0; int dir, alive; float dead; int crab, peng; } Enemy;
static Enemy enemies[16];
static int nEnemies;
/* nuages mobiles (plateformes) */
#define PLW 128
typedef struct { float x, y, x0, range, dx, dy, top, base, sink, leafT, vy; int vert, raft, leaf, falling, star, bounce; } Plat;
static Plat plats[8];
static int nPlats, onPlat = -1;
static int LW, startC, startR, castleC;

/* ------------------------------------------------------------------ */
/* Audio : petit mixeur maison (musique, voix, 2 bruitages)            */
/* ------------------------------------------------------------------ */
typedef struct { Sint16 *data; int len; } Sound;
typedef struct { const Sound *s; int pos; int loop; float vol; } Chan;
static SDL_AudioDeviceID adev;
static Chan chans[4];

enum { S_BONJOUR, S_CHOISIS, S_NIV1, S_NIV2, S_NIV3, S_NIV4, S_NIV5, S_NIV6,
       S_NIV7, S_NIV8, S_NIV9, S_NIV10, S_NIV11, S_NIV12,
       S_DEB1, S_DEB2, S_DEB3, S_DEB4, S_DEB5, S_DEB6, S_DEB7, S_DEB8, S_DEB9, S_DEB10, S_DEB11, S_DEB12,
       S_MONDE1, S_MONDE2, S_MONDE3, S_MONDE4, S_MONDE5, S_MONDE6, S_MONDE7, S_CARTE, S_MONDE_FINI,
       S_DEB13, S_DEB14, S_DEB15, S_DEB16, S_DEB17, S_DEB18, S_EAU, S_RADEAU, S_VITE, S_CRABE, S_PLOUF,
       S_DEB19, S_DEB20, S_DEB21, S_DEB22, S_DEB23, S_DEB24, S_TRONC, S_FEUILLE, S_VITE_FEUILLE,
       S_DEB25, S_DEB26, S_DEB27, S_DEB28, S_DEB29, S_DEB30, S_GLACE, S_BOULE, S_PINGOUIN,
       S_DEB31, S_DEB32, S_DEB33, S_DEB34, S_DEB35, S_DEB36, S_PLANETE, S_ETOILE_FILANTE,
       S_CHAMPIGNON, S_SURPRISE, S_CHATON, S_CLE_GAUCHE, S_CLE, S_PORTE, S_ASCENSEUR, S_GROS, S_UN, S_DEUX, S_TROIS,
       S_TROU, S_ESCARGOT, S_AIE, S_ATTENDS, S_BOING, S_AVANCE, S_SAUTE, S_PLUSHAUT, S_MONTE, S_ET1, S_ET2, S_ET3, S_ET4,
       S_BIENJOUE, S_GAGNE, S_CHAMPIONNE, S_OUPS,
       S_SFX_SAUT, S_SFX_ETOILE, S_SFX_VICTOIRE, S_SFX_MENU, S_MUSIQUE, S_COUNT };
static const char *SNAMES[S_COUNT] = {
  "bonjour","choisis","niveau1","niveau2","niveau3","niveau4","niveau5","niveau6",
  "niveau7","niveau8","niveau9","niveau10","niveau11","niveau12",
  "debut1","debut2","debut3","debut4","debut5","debut6","debut7","debut8","debut9","debut10","debut11","debut12",
  "monde1","monde2","monde3","monde4","monde5","monde6","monde7","carte","monde_fini",
  "debut13","debut14","debut15","debut16","debut17","debut18","eau","radeau","vite","crabe","plouf",
  "debut19","debut20","debut21","debut22","debut23","debut24","tronc","feuille","vite_feuille",
  "debut25","debut26","debut27","debut28","debut29","debut30","glace","boule","pingouin",
  "debut31","debut32","debut33","debut34","debut35","debut36","planete","etoile_filante",
  "champignon","surprise","chaton","cle_gauche","cle","porte","ascenseur","gros_escargot","un","deux","trois",
  "trou","escargot","aie","attends","boing","avance","saute","plushaut","monte","etoile1","etoile2","etoile3","etoile4",
  "bienjoue","gagne","championne","oups",
  "sfx_saut","sfx_etoile","sfx_victoire","sfx_menu","musique" };
static Sound sounds[S_COUNT];

static void audio_cb(void *ud, Uint8 *stream, int bytes) {
  (void)ud;
  Sint16 *out = (Sint16 *)stream;
  int n = bytes / 2;
  int voice = chans[1].s != NULL;
  for (int i = 0; i < n; i++) {
    float acc = 0;
    for (int c = 0; c < 4; c++) {
      Chan *ch = &chans[c];
      if (!ch->s) continue;
      float v = ch->vol;
      if (c == 0 && voice) v *= 0.35f; /* la musique baisse quand la voix parle */
      acc += ch->s->data[ch->pos] * v;
      if (++ch->pos >= ch->s->len) {
        if (ch->loop) ch->pos = 0; else ch->s = NULL;
      }
    }
    if (acc > 32767) acc = 32767; if (acc < -32767) acc = -32767;
    out[i] = (Sint16)acc;
  }
}

static int __attribute__((unused)) file_exists(const char *p) {
  SDL_RWops *f = SDL_RWFromFile(p, "rb");
  if (!f) return 0;
  SDL_RWclose(f);
  return 1;
}

static void load_sound(int id) {
  char path[256];
#ifdef HOST
  snprintf(path, sizeof path, "voix/%s.wav", SNAMES[id]);
#else
  /* Un fichier dans ux0:data/princesse/voix/ remplace la voix d'origine :
     on peut y enregistrer sa propre voix. */
  snprintf(path, sizeof path, "ux0:data/princesse/voix/%s.wav", SNAMES[id]);
  if (!file_exists(path)) snprintf(path, sizeof path, "app0:voix/%s.wav", SNAMES[id]);
#endif
  SDL_AudioSpec spec; Uint8 *buf; Uint32 len;
  if (!SDL_LoadWAV(path, &spec, &buf, &len)) return;
  SDL_AudioCVT cvt;
  SDL_BuildAudioCVT(&cvt, spec.format, spec.channels, spec.freq, AUDIO_S16SYS, 1, 22050);
  cvt.len = len;
  cvt.buf = SDL_malloc(len * (cvt.len_mult > 0 ? cvt.len_mult : 1));
  memcpy(cvt.buf, buf, len);
  SDL_FreeWAV(buf);
  if (cvt.needed) SDL_ConvertAudio(&cvt); else cvt.len_cvt = len;
  sounds[id].data = (Sint16 *)cvt.buf;
  sounds[id].len = cvt.len_cvt / 2;
}

static void play(int chan, int id, int loop, float vol) {
  if (!sounds[id].data) return;
  SDL_LockAudioDevice(adev);
  chans[chan].s = &sounds[id]; chans[chan].pos = 0; chans[chan].loop = loop; chans[chan].vol = vol;
  SDL_UnlockAudioDevice(adev);
}
static int voice_busy(void) { return chans[1].s != NULL; }
static void say(int id) { play(1, id, 0, 1.0f); }
static void say_if_free(int id) { if (!voice_busy()) say(id); }
static int sfx_rr;
static void sfx(int id) { play(2 + (sfx_rr++ & 1), id, 0, 0.6f); }

/* ------------------------------------------------------------------ */
/* Dessin                                                              */
/* ------------------------------------------------------------------ */
static SDL_Renderer *R;
static SDL_Texture *texCircle, *texStar, *texSky;

static SDL_Texture *make_tex(int size, int star) {
  Uint32 *px = calloc(size * size, 4);
  float c = size / 2.0f;
  for (int y = 0; y < size; y++)
    for (int x = 0; x < size; x++) {
      float dx = x + 0.5f - c, dy = y + 0.5f - c, a = 0;
      if (!star) {
        float d = sqrtf(dx * dx + dy * dy);
        a = c - d; /* bord anticrénelé */
      } else {
        float ang = atan2f(dy, dx) + (float)M_PI / 2, d = sqrtf(dx * dx + dy * dy);
        float k = fmodf(ang + 10 * (float)M_PI, 2 * (float)M_PI / 5) / (2 * (float)M_PI / 5);
        float t = fabsf(k - 0.5f) * 2; /* 1 = pointe, 0 = creux */
        float rad = c * (0.45f + 0.55f * powf(t, 1.6f));
        a = rad - d;
      }
      if (a > 1) a = 1; if (a < 0) a = 0;
      px[y * size + x] = ((Uint32)(a * 255) << 24) | 0xFFFFFF;
    }
  SDL_Texture *t = SDL_CreateTexture(R, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, size, size);
  SDL_UpdateTexture(t, NULL, px, size * 4);
  SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
  free(px);
  return t;
}

static void col(int r, int g, int b) { SDL_SetRenderDrawColor(R, r, g, b, 255); }
static void rect(float x, float y, float w, float h) {
  SDL_FRect f = { x, y, w, h }; SDL_RenderFillRectF(R, &f);
}
static void circle_c(float x, float y, float r, int cr, int cg, int cb, int a) {
  SDL_SetTextureColorMod(texCircle, cr, cg, cb); SDL_SetTextureAlphaMod(texCircle, a);
  SDL_FRect f = { x - r, y - r, 2 * r, 2 * r }; SDL_RenderCopyF(R, texCircle, NULL, &f);
}
static void star_c(float x, float y, float r, float rot, int cr, int cg, int cb, int a) {
  SDL_SetTextureColorMod(texStar, cr, cg, cb); SDL_SetTextureAlphaMod(texStar, a);
  SDL_FRect f = { x - r, y - r, 2 * r, 2 * r };
  SDL_RenderCopyExF(R, texStar, NULL, &f, rot, NULL, SDL_FLIP_NONE);
}
static void poly(const float *xy, int n, int cr, int cg, int cb) {
  /* polygone convexe en éventail */
  SDL_Vertex v[16];
  for (int i = 0; i < n; i++) {
    v[i].position.x = xy[2 * i]; v[i].position.y = xy[2 * i + 1];
    v[i].color.r = cr; v[i].color.g = cg; v[i].color.b = cb; v[i].color.a = 255;
    v[i].tex_coord.x = v[i].tex_coord.y = 0;
  }
  int idx[42], k = 0;
  for (int i = 1; i + 1 < n; i++) { idx[k++] = 0; idx[k++] = i; idx[k++] = i + 1; }
  SDL_RenderGeometry(R, NULL, v, n, idx, k);
}

/* La princesse, dessinée depuis le milieu de ses pieds (bx, by). */
static void draw_princess(float bx, float by, int face, float walk, int air, float scale) {
  float s = scale;
  float bob = air ? 0 : fabsf(sinf(walk)) * 3 * s;
  by -= bob;
  /* pieds */
  float f1 = air ? -4 : sinf(walk) * 8, f2 = air ? 6 : -sinf(walk) * 8;
  circle_c(bx - 9 * s + f1 * s, by + bob - 3 * s, 6 * s, 150, 60, 110, 255);
  circle_c(bx + 9 * s + f2 * s, by + bob - 3 * s, 6 * s, 150, 60, 110, 255);
  /* robe */
  float dress[] = { bx - 27 * s, by - 4 * s, bx + 27 * s, by - 4 * s, bx + 11 * s, by - 46 * s, bx - 11 * s, by - 46 * s };
  poly(dress, 4, 240, 110, 170);
  float frill[] = { bx - 27 * s, by - 4 * s, bx + 27 * s, by - 4 * s, bx + 25 * s, by - 12 * s, bx - 25 * s, by - 12 * s };
  poly(frill, 4, 255, 170, 210);
  /* buste et bras */
  col(240, 110, 170); rect(bx - 10 * s, by - 58 * s, 20 * s, 16 * s);
  circle_c(bx - 13 * s, by - 50 * s, 6 * s, 255, 170, 210, 255);
  circle_c(bx + 13 * s, by - 50 * s, 6 * s, 255, 170, 210, 255);
  float armY = air ? -66 : -40;
  circle_c(bx - 16 * s, by + armY * s, 4.5f * s, 255, 214, 180, 255);
  circle_c(bx + 16 * s, by + armY * s, 4.5f * s, 255, 214, 180, 255);
  /* cheveux, queue de cheval, visage */
  circle_c(bx - face * 15 * s, by - 66 * s, 9 * s, 120, 70, 40, 255);
  circle_c(bx, by - 72 * s, 16 * s, 120, 70, 40, 255);
  circle_c(bx + face * 3 * s, by - 70 * s, 12.5f * s, 255, 214, 180, 255);
  col(120, 70, 40); rect(bx - 14 * s + face * 3 * s, by - 86 * s, 28 * s, 8 * s);
  circle_c(bx + face * 3 * s - 5 * s + face * 3 * s, by - 71 * s, 2.6f * s, 40, 40, 70, 255);
  circle_c(bx + face * 3 * s + 5 * s + face * 3 * s, by - 71 * s, 2.6f * s, 40, 40, 70, 255);
  circle_c(bx + face * 3 * s - 8 * s + face * 3 * s, by - 65 * s, 3 * s, 255, 150, 160, 160);
  circle_c(bx + face * 3 * s + 8 * s + face * 3 * s, by - 65 * s, 3 * s, 255, 150, 160, 160);
  col(200, 80, 90); rect(bx + face * 6 * s - 3 * s, by - 63 * s, 6 * s, 2 * s);
  /* couronne */
  float cr[] = { bx - 11 * s, by - 86 * s, bx + 11 * s, by - 86 * s, bx + 11 * s, by - 94 * s, bx - 11 * s, by - 94 * s };
  poly(cr, 4, 255, 200, 40);
  for (int i = -1; i <= 1; i++) {
    float t[] = { bx + i * 9 * s - 4 * s, by - 93 * s, bx + i * 9 * s + 4 * s, by - 93 * s, bx + i * 9 * s, by - 102 * s };
    poly(t, 3, 255, 200, 40);
  }
  circle_c(bx, by - 90 * s, 2.5f * s, 230, 60, 120, 255);
}

/* ------------------------------------------------------------------ */
/* Jeu                                                                 */
/* ------------------------------------------------------------------ */
typedef struct { int dir; int jumpHeld; int jumpPressed; int up, down, start; int touched; float tx, ty; } Input;
typedef struct { float x, y, vx, vy, life, r; int cr, cg, cb, kind; } Part;
#define MAXP 300
static Part parts[MAXP];

enum { ST_TITLE, ST_MAP, ST_MENU, ST_PLAY, ST_WIN };
static int state = ST_TITLE, level = 0, menuSel = 0, mapSel = 0, mapFrom = 0;
static float mapHopT = 1;
static char done[NLEVELS]; /* niveaux finis (couronne sur la porte) */

/* Progression enregistrée : une ligne de 0/1 par niveau, puis le dernier monde. */
#ifdef HOST
#define PROGRES "progres.txt"
#else
#define PROGRES "ux0:data/princesse/progres.txt"
#endif
static int noSave;              /* mode robot : rien n'est enregistré */
static char __attribute__((unused)) doneSave[NLEVELS];
static void save_progress(void) {
  if (noSave) return;
  FILE *f = fopen(PROGRES, "w");
  if (!f) return;
  for (int i = 0; i < NLEVELS; i++) fputc(done[i] ? '1' : '0', f);
  fprintf(f, "\n%d\n", mapSel);
  fclose(f);
}
static void __attribute__((unused)) load_progress(void) {
  FILE *f = fopen(PROGRES, "r");
  if (!f) return;
  char line[256] = { 0 };
  if (fgets(line, sizeof line, f))
    for (int i = 0; i < NLEVELS && line[i] >= '0'; i++) done[i] = line[i] == '1';
  int w = 0;
  if (fscanf(f, "%d", &w) == 1 && w >= 0 && w < NWORLDS) mapSel = mapFrom = w;
  fclose(f);
}
static int world_done(int w) { for (int i = 0; i < 6; i++) if (!done[w * 6 + i]) return 0; return 1; }
static float stateT;

/* joueuse */
#define PW 40
#define PH 84
static float px, py, pvx, pvy, walkPh, camX, coyote, jumpBuf, jumpT;
static int onGround, face = 1, jumpCut, starsTotal, starsGot, starVoice;
static float hintT, maxX, pushT, checkX, checkY;
static int jumpsHere, onIce;
/* « posée » : au sol, ou les pieds pile sur le bord d'une case solide. La
   collision ne voit le sol qu'une image sur deux (une sur trois en gravité
   légère) : pour l'affichage et le robot, on regarde ce drapeau. */
static int standing;
static float invul, levelT;
/* monde 2 */
static float minX, porteT, arcVx;
static int bossArc, mushOn;
static int catOn, catFound, trailI;           /* chaton qui suit la princesse */
static float catX, catY, trailX[64], trailY[64];
static int trailFace[64];
static int keyOn, hasKey, keyC, keyR;         /* clé du château */
#define BW 192
#define BH 120
static int bossOn, bossHits, bossAwake;       /* gros escargot endormi */
#define MAXLOG 8
static int nLaunch;                           /* lanceurs de troncs */
static float launchX[4], launchY[4], launchT;
static struct { float x, y, rot, dist; int on; } logs[MAXLOG];
static float bossX, bossY, bossT;

static const float GRAV = 0.85f, JUMPV = 18.0f, SPEED = 4.6f, ACC = 0.55f;

static int solid(int c, int r) {
  if (c < 0 || c >= LW) return 1;
  if (r < 0 || r >= ROWS) return 0;
  char ch = grid[r][c];
  return ch == '#' || ch == 'B' || ch == 'J' || ch == 'Q' || ch == 'U' || ch == 'I';
}

static void spawn(float x, float y, int kind) {
  for (int i = 0; i < MAXP; i++) if (parts[i].life <= 0) {
    Part *p = &parts[i];
    p->x = x; p->y = y; p->kind = kind;
    float a = (rand() % 628) / 100.0f, v = 1 + (rand() % 100) / 25.0f;
    p->vx = cosf(a) * v; p->vy = sinf(a) * v - (kind ? 3 : 1);
    p->life = kind ? 2.5f : 0.8f; p->r = kind ? 6 + rand() % 5 : 5 + rand() % 6;
    static const int pal[6][3] = { {255,90,140},{255,210,60},{120,200,255},{140,230,120},{200,140,255},{255,160,80} };
    const int *c = kind ? pal[rand() % 6] : pal[1];
    p->cr = c[0]; p->cg = c[1]; p->cb = c[2];
    return;
  }
}

static void load_level(int n) {
  level = n; LW = (int)strlen(LEVELS[n][0]); starsTotal = starsGot = 0;
  nEnemies = nPlats = 0; onPlat = -1; invul = 0; levelT = 0;
  nLaunch = 0; launchT = 2.5f; for (int i = 0; i < MAXLOG; i++) logs[i].on = 0;
  mushOn = 0; catOn = catFound = 0; keyOn = hasKey = 0; bossOn = bossHits = bossAwake = 0; bossArc = 0; porteT = 0;
  for (int r = 0; r < ROWS; r++) {
    strcpy(grid[r], LEVELS[n][r]);
    for (int c = 0; c < LW; c++) {
      char ch = grid[r][c];
      if (ch == 'P') { startC = c; startR = r; grid[r][c] = '.'; }
      if (ch == 'C') { castleC = c; grid[r][c] = '.'; }
      if (ch == '*' || ch == 'Q') starsTotal++;
      if (ch == 'J') mushOn = 1;
      if (ch == 'K') { catOn = 1; catX = c * TILE + 32; catY = (r + 1) * TILE; grid[r][c] = '.'; }
      if (ch == 'Y') { keyOn = 1; keyC = c; keyR = r; grid[r][c] = '.'; }
      if (ch == 'G') { bossOn = 1; bossX = c * TILE; bossY = (r + 1) * TILE - BH; grid[r][c] = '.'; }
      if ((ch == 'E' || ch == 'X' || ch == 'Z') && nEnemies < 16) {
        Enemy *e = &enemies[nEnemies++];
        e->x = e->x0 = c * TILE + (TILE - EW) / 2.0f; e->y = (r + 1) * TILE - EH;
        e->dir = -1; e->alive = 1; e->dead = 0; e->crab = ch == 'X'; e->peng = ch == 'Z'; grid[r][c] = '.';
      }
      if (ch == 'R' && nPlats < 8) { /* radeau : flotte au ras de l'eau, s'enfonce quand on reste dessus */
        Plat *pl = &plats[nPlats++];
        memset(pl, 0, sizeof *pl);
        pl->x = pl->x0 = c * TILE; pl->y = pl->base = r * TILE - 6; pl->dx = pl->dy = 0;
        pl->vert = 0; pl->raft = 1; pl->sink = 0; pl->leaf = 0;
        grid[r][c] = '.';
      }
      if (ch == 'H' && nPlats < 8) { /* planète : on rebondit très haut dessus */
        Plat *pl = &plats[nPlats++];
        memset(pl, 0, sizeof *pl); pl->bounce = 1; /* immobile */
        pl->x = pl->x0 = c * TILE - 32; pl->y = pl->base = r * TILE + 12;
        grid[r][c] = '.';
      }
      if (ch == 'L' && nPlats < 8) { /* feuille : tient un instant, puis tombe et revient */
        Plat *pl = &plats[nPlats++];
        memset(pl, 0, sizeof *pl);
        pl->x = pl->x0 = c * TILE; pl->y = pl->base = r * TILE; pl->dx = pl->dy = 0; /* au ras du sol : on y marche */
        pl->vert = pl->raft = 0; pl->leaf = 1; pl->leafT = 0; pl->falling = 0; pl->vy = 0;
        grid[r][c] = '.';
      }
      if (ch == 'O' && nLaunch < 4) { launchX[nLaunch] = c * TILE + 32; launchY[nLaunch] = (r + 1) * TILE; nLaunch++; grid[r][c] = '.'; }
      if ((ch == 'M' || ch == 'N' || ch == 'W') && nPlats < 8) {
        Plat *pl = &plats[nPlats++];
        memset(pl, 0, sizeof *pl); pl->star = ch == 'W';
        pl->x = pl->x0 = c * TILE; pl->y = r * TILE; pl->range = (ch == 'M' ? 2 : ch == 'N' ? 3 : 4) * TILE; pl->dx = 0;
        pl->dy = 0; pl->vert = 0; pl->raft = 0; pl->leaf = 0;
        grid[r][c] = '.';
      }
      if (ch == 'V' && nPlats < 8) {
        /* ascenseur : en haut, le dessus du nuage est au ras de la case 'V' ;
           en bas, il s'arrête un petit saut au-dessus du sol */
        Plat *pl = &plats[nPlats++];
        memset(pl, 0, sizeof *pl);
        int g = r + 1; while (g < ROWS && LEVELS[n][g][c] != '#' && LEVELS[n][g][c] != 'B') g++;
        pl->x = pl->x0 = c * TILE; pl->top = r * TILE; pl->range = g * TILE - 48 - pl->top;
        pl->y = pl->top + pl->range; pl->dx = pl->dy = 0; pl->vert = 1; pl->raft = 0; pl->leaf = 0;
        grid[r][c] = '.';
      }
    }
  }
  px = startC * TILE + (TILE - PW) / 2.0f; py = (startR + 1) * TILE - PH;
  pvx = pvy = 0; camX = 0; face = 1; onGround = 0; jumpBuf = coyote = 0;
  onIce = 0;
  hintT = 0; maxX = minX = px; pushT = 0; jumpsHere = 0; checkX = px; checkY = py;
  for (int i = 0; i < 64; i++) { trailX[i] = px; trailY[i] = py; trailFace[i] = 1; }
  camX = px + PW / 2 - SW * 0.4f;
  if (camX > LW * TILE - SW) camX = LW * TILE - SW;
  if (camX < 0) camX = 0;
  for (int i = 0; i < MAXP; i++) parts[i].life = 0;
}

/* Obstacle juste devant ? Renvoie sa hauteur en cases (0 = rien). */
static int obstacle_ahead(void) {
  int feetR = (int)((py + PH - 1) / TILE);
  int c0 = (int)((px + PW) / TILE);
  for (int c = c0; c <= c0 + 2 && c < LW; c++) {
    if (solid(c, feetR)) {
      int h = 0;
      while (h < 6 && solid(c, feetR - h)) h++;
      return h;
    }
  }
  return 0;
}

static float obstacle_dist(void) {
  int feetR = (int)((py + PH - 1) / TILE);
  for (int c = (int)((px + PW) / TILE); c < LW; c++) if (solid(c, feetR)) return c * TILE - (px + PW);
  return 9999;
}

/* distance jusqu'au bord d'un trou devant (9999 s'il n'y en a pas tout près) */
static float pit_dist(void) {
  int feetR = (int)((py + PH - 1) / TILE);
  int c0 = (int)((px + PW / 2) / TILE);
  for (int c = c0; c <= c0 + 3 && c < LW; c++) {
    if (!solid(c, feetR + 1)) {
      int covered = 0; /* un nuage est-il juste là ? */
      for (int i = 0; i < nPlats; i++) if (plats[i].x < (c + 1) * TILE && plats[i].x + PLW > c * TILE) covered = 1;
      (void)covered;
      return c * TILE - (px + PW);
    }
  }
  return 9999;
}
static float enemy_dist(void) {
  float best = 9999;
  for (int i = 0; i < nEnemies; i++) {
    Enemy *e = &enemies[i];
    if (!e->alive) continue;
    float d = e->x - (px + PW);
    if (d > -10 && d < best) best = d;
  }
  return best;
}

/* 0 en bas, 1 en haut, avec une pause de 2 s en bas et 1,5 s en haut */
static float lift_phase(float t) {
  float p = fmodf(t, 7.0f), u;
  if (p < 2) return 0;
  if (p < 3.5f) { u = (p - 2) / 1.5f; return u * u * (3 - 2 * u); }
  if (p < 5) return 1;
  if (p < 6.5f) { u = (p - 5) / 1.5f; return 1 - u * u * (3 - 2 * u); }
  return 0;
}
static int has_raft(void) { for (int i = 0; i < nPlats; i++) if (plats[i].raft) return 1; return 0; }
static int has_horiz(void) { for (int i = 0; i < nPlats; i++) if (!plats[i].vert && !plats[i].raft && !plats[i].leaf && !plats[i].bounce) return 1; return 0; }
static int has_bounce(void) { for (int i = 0; i < nPlats; i++) if (plats[i].bounce) return 1; return 0; }
static int has_leaf(void) { for (int i = 0; i < nPlats; i++) if (plats[i].leaf) return 1; return 0; }
static float log_dist(void) { /* tronc qui arrive devant (9999 sinon) */
  float best = 9999;
  for (int k = 0; k < MAXLOG; k++) if (logs[k].on) { float d = logs[k].x - 22 - (px + PW); if (d > -20 && d < best) best = d; }
  return best;
}
static int nearest_crab(void) { /* 0 escargot, 1 crabe, 2 pingouin */
  float best = 9999; int kind = 0;
  for (int i = 0; i < nEnemies; i++) {
    float d = enemies[i].x - (px + PW);
    if (enemies[i].alive && d > -10 && d < best) { best = d; kind = enemies[i].crab ? 1 : enemies[i].peng ? 2 : 0; }
  }
  return kind;
}
static int has_vert(void) { for (int i = 0; i < nPlats; i++) if (plats[i].vert) return 1; return 0; }
static int surprise_ahead(void) {
  int c0 = (int)(px / TILE);
  for (int r = 0; r < ROWS; r++) for (int c = c0 - 1; c <= c0 + 3 && c < LW; c++) if (c >= 0 && grid[r][c] == 'Q') return 1;
  return 0;
}

static void give_hint(void) {
  int h = obstacle_ahead();
  if (keyOn && !hasKey) { say(S_CLE_GAUCHE); return; }
  if (onPlat >= 0 && plats[onPlat].vert) { say(plats[onPlat].y <= plats[onPlat].top + 1 ? S_AVANCE : S_ATTENDS); return; }
  if (bossOn && !bossAwake && bossX - (px + PW) < 260) { say(S_GROS); return; }
  if (h >= 3 && has_vert()) { say(S_ASCENSEUR); return; }
  if (h >= 3 && mushOn) { say(S_CHAMPIGNON); return; }
  if (onGround && surprise_ahead() && obstacle_ahead() == 0 && pit_dist() > 200) { say(S_SURPRISE); return; }
  if (onPlat >= 0 && plats[onPlat].raft) say(S_VITE);
  else if (onPlat >= 0 && plats[onPlat].leaf) say(S_VITE_FEUILLE);
  else if (log_dist() < 300) say(THEMES[level / 6].deco == 2 ? S_BOULE : S_TRONC);
  else if (onIce && pit_dist() < 200) say(S_GLACE);
  else if (onGround && onPlat < 0 && pit_dist() < 140 && has_leaf()) say(S_FEUILLE);
  else if (onGround && onPlat < 0 && pit_dist() < 160 && has_bounce()) say(S_PLANETE);
  else if (onGround && onPlat < 0 && pit_dist() < 140 && THEMES[level / 6].deco == 1 && has_horiz()) say(S_ETOILE_FILANTE);
  else if (onGround && onPlat < 0 && pit_dist() < 140) say(has_raft() ? S_RADEAU : has_horiz() ? S_ATTENDS : THEMES[level / 6].water ? S_EAU : S_TROU);
  else if (enemy_dist() < 220) { int k = nearest_crab(); say(k == 1 ? S_CRABE : k == 2 ? S_PINGOUIN : S_ESCARGOT); }
  else if (h >= 2 && jumpsHere >= 2 && level != 2) say(S_PLUSHAUT);
  else if (h >= 1) say(level == 2 ? S_MONTE : S_SAUTE);
  else say(S_AVANCE);
}

static void update_play(const Input *in) {
  levelT += 1 / 60.0f;
  if (invul > 0) invul -= 1 / 60.0f;
  /* nuages : va-et-vient doux d'un bord à l'autre du trou */
  for (int i = 0; i < nPlats; i++) {
    Plat *pl = &plats[i];
    if (pl->vert) {
      float ny = pl->top + pl->range * (1 - lift_phase(levelT));
      pl->dy = ny - pl->y; pl->y = ny;
      continue;
    }
    if (pl->bounce) { pl->dx = pl->dy = 0; continue; }
    if (pl->leaf) {
      /* 0,7 s debout dessus : elle tremble puis tombe ; elle revient 2,5 s plus tard */
      float ny = pl->y;
      if (pl->falling) {
        pl->vy += 0.5f; ny += pl->vy; pl->leafT += 1 / 60.0f;
        if (pl->leafT > 2.5f) { ny = pl->base; pl->falling = 0; pl->leafT = 0; pl->vy = 0; }
      } else if (onPlat == i) {
        pl->leafT += 1 / 60.0f;
        if (pl->leafT > 0.35f && pl->leafT <= 0.35f + 1 / 60.0f) say_if_free(S_VITE_FEUILLE);
        if (pl->leafT > 0.7f) { pl->falling = 1; pl->leafT = 0; pl->vy = 0; }
      } else if (pl->leafT > 0) pl->leafT -= 1 / 60.0f;
      pl->dy = ny - pl->y; pl->y = ny;
      continue;
    }
    if (pl->raft) {
      /* 2,4 s debout dessus : il passe sous l'eau ; il remonte quand on le quitte */
      /* une fois sous l'eau, il descend jusqu'au fond avant de remonter */
      if (pl->sink > 50 && pl->dy >= 0 && pl->sink < 72) pl->sink += 0.6f;
      else if (onPlat == i) { pl->sink += 0.35f; if (pl->sink > 22 && pl->sink <= 22.35f) say_if_free(S_VITE); }
      else if (pl->sink > 0) pl->sink -= 0.8f;
      if (pl->sink < 0) pl->sink = 0;
      if (pl->sink > 72) pl->sink = 72;
      float ny = pl->base + pl->sink;
      pl->dy = ny - pl->y; pl->y = ny;
      continue;
    }
    float nx = pl->x0 + pl->range * (0.5f - 0.5f * cosf(levelT * 2 * (float)M_PI / 5.0f));
    pl->dx = nx - pl->x; pl->x = nx;
  }
  if (onPlat >= 0) { px += plats[onPlat].dx; py += plats[onPlat].dy; }
  /* horizontal */
  float target = in->dir * SPEED, acc = onIce ? 0.10f : ACC; /* sur la glace : on glisse */
  if (pvx < target) { pvx += acc; if (pvx > target) pvx = target; }
  if (pvx > target) { pvx -= acc; if (pvx < target) pvx = target; }
  if (!in->dir && onGround && !onIce) pvx *= 0.6f; /* s'arrête net quand on lâche : pas de glissade au bord des trous */
  if (in->dir) face = in->dir;
  if (bossArc) pvx = arcVx; /* rebond sur la coquille : retombe au milieu */

  /* saut : tampon + temps de grâce au bord + hauteur variable */
  if (in->jumpPressed) jumpBuf = 0.15f;
  if (onGround) coyote = 0.12f;
  if (jumpBuf > 0 && coyote > 0) {
    pvy = THEMES[level / 6].lowgrav ? -13.5f : -JUMPV; jumpBuf = 0; coyote = 0; jumpCut = 0; jumpT = 0; onGround = 0;
    sfx(S_SFX_SAUT);
    if (obstacle_ahead()) jumpsHere++;
  }
  jumpT += 1 / 60.0f;
  if (!in->jumpHeld && pvy < 0 && !jumpCut && jumpT > 0.07f) { pvy *= 0.45f; jumpCut = 1; }
  jumpBuf -= 1 / 60.0f; coyote -= 1 / 60.0f;
  int lg = THEMES[level / 6].lowgrav;
  pvy += lg ? 0.42f : GRAV; if (pvy > (lg ? 9 : 14)) pvy = lg ? 9 : 14;

  /* déplacement X */
  int blocked = 0;
  px += pvx;
  int r0 = (int)(py / TILE), r1 = (int)((py + PH - 1) / TILE);
  if (pvx > 0) {
    int c = (int)((px + PW - 1) / TILE);
    for (int r = r0; r <= r1; r++) if (solid(c, r)) { px = c * TILE - PW; pvx = 0; blocked = 1; break; }
  } else if (pvx < 0) {
    int c = (int)floorf(px / TILE);
    for (int r = r0; r <= r1; r++) if (solid(c, r)) { px = (c + 1) * TILE; pvx = 0; break; }
  }
  if (bossOn && !bossAwake && py + PH > bossY + 4 && py < bossY + BH && px + PW > bossX && px < bossX + BW) {
    if (px + PW / 2 < bossX + BW / 2) { px = bossX - PW; if (in->dir > 0) blocked = 1; }
    else px = bossX + BW;
    pvx = 0;
  }
  if (in->dir > 0 && !blocked) {
    int c = (int)((px + PW) / TILE);
    for (int r = r0; r <= r1; r++) if (solid(c, r) && fmodf(px + PW, TILE) < 1) blocked = 1;
  }
  /* déplacement Y */
  float prevBottom = py + PH;
  py += pvy;
  int c0 = (int)(px / TILE), c1 = (int)((px + PW - 1) / TILE);
  onGround = 0;
  if (pvy > 0) {
    int r = (int)((py + PH - 1) / TILE);
    for (int c = c0; c <= c1; c++) if (solid(c, r)) { py = r * TILE - PH; pvy = 0; onGround = 1; break; }
  } else if (pvy < 0) {
    int r = (int)floorf(py / TILE);
    for (int c = c0; c <= c1; c++) if (solid(c, r)) {
      py = (r + 1) * TILE; pvy = 0;
      int cq = grid[r][c] == 'Q' ? c : (c != c1 && grid[r][c1] == 'Q' ? c1 : -1);
      if (r >= 0 && cq >= 0) {
        /* bloc surprise : une étoile en sort */
        grid[r][cq] = 'U'; starsGot++; terrainLevel = -1;
        for (int k = 0; k < 24; k++) spawn(cq * TILE + 32, r * TILE + 20, 0);
        sfx(S_SFX_ETOILE); say_if_free(S_ET1 + (starVoice++ % 4));
      }
      break;
    }
  }
  /* atterrissage sur un nuage (traversable par en dessous) */
  int wasPlat = onPlat; onPlat = -1;
  if (!onGround && pvy >= 0) {
    for (int i = 0; i < nPlats; i++) {
      Plat *pl = &plats[i];
      if (pl->raft && pl->sink > 50) continue; /* sous l'eau : on passe au travers */
      if (pl->leaf && pl->falling) continue;
      if (px + PW > pl->x + 4 && px < pl->x + PLW - 4 && prevBottom <= pl->y + 2 + (wasPlat == i ? fabsf(pl->dx) + fabsf(pl->dy) : 0) && py + PH >= pl->y) {
        py = pl->y - PH; pvy = 0; onGround = 1; onPlat = i;
        if (pl->bounce) { /* planète : rebond très haut */
          pvy = THEMES[level / 6].lowgrav ? -17 : -22; onGround = 0; onPlat = -1; jumpCut = 1; jumpT = 0;
          for (int k = 0; k < 12; k++) spawn(px + PW / 2, pl->y, 0);
          sfx(S_SFX_SAUT); say_if_free(S_BOING);
        }
        break;
      }
    }
  }
  /* gros escargot : on rebondit sur sa coquille, trois fois pour le réveiller */
  if (bossOn && !bossAwake && !onGround && pvy > 0 && prevBottom <= bossY + 2 && py + PH >= bossY
      && px + PW > bossX + 8 && px < bossX + BW - 8) {
    py = bossY - PH; bossHits++;
    pvy = -14; jumpCut = 1; jumpT = 0;
    arcVx = (bossX + BW / 2 - (px + PW / 2)) / (2 * 14 / GRAV); bossArc = 1;
    for (int k = 0; k < 14; k++) spawn(px + PW / 2, bossY, 0);
    sfx(S_SFX_SAUT);
    if (bossHits < 3) say(bossHits == 1 ? S_UN : S_DEUX);
    else { bossAwake = 1; bossT = 0; bossArc = 0; say(S_TROIS); sfx(S_SFX_ETOILE);
           for (int k = 0; k < 40; k++) spawn(bossX + BW / 2, bossY, 1); }
  }
  if (onGround) bossArc = 0;
  if (onGround && onPlat < 0) {
    int cc = (int)((px + PW / 2) / TILE), rr = (int)((py + PH) / TILE);
    onIce = rr < ROWS && cc >= 0 && cc < LW && grid[rr][cc] == 'I';
  } else if (onGround) onIce = 0;
  /* champignon : rebond très haut dès qu'on marche dessus */
  if (onGround && onPlat < 0) {
    int cc = (int)((px + PW / 2) / TILE), rr = (int)((py + PH) / TILE);
    if (rr < ROWS && cc >= 0 && cc < LW && grid[rr][cc] == 'J') {
      pvy = -24; onGround = 0; jumpCut = 1; jumpT = 0;
      for (int k = 0; k < 10; k++) spawn(cc * TILE + 32, rr * TILE, 0);
      sfx(S_SFX_SAUT); say_if_free(S_BOING);
    }
  }
  {
    int cs = (int)((px + PW / 2) / TILE), rs = (int)((py + PH + 1) / TILE);
    standing = onGround || (pvy >= 0 && pvy < 2 && fmodf(py + PH, TILE) < 0.5f && solid(cs, rs));
  }
  if (standing && fabsf(pvx) < 0.1f) walkPh = 0; else if (standing) walkPh += fabsf(pvx) * 0.06f;
  if (onGround && onPlat < 0) {
    int cc = (int)((px + PW / 2) / TILE), rr = (int)((py + PH) / TILE);
    if (solid(cc, rr) && solid(cc - 1, rr) && solid(cc + 1, rr)) { checkX = cc * TILE + (TILE - PW) / 2.0f; checkY = py; }
  }

  /* chute dans un trou : on revient juste avant, sans punition */
  if (py > ROWS * TILE + 100) {
    px = checkX; py = checkY - 4; pvx = pvy = 0; onPlat = -1; bossArc = 0;
    say(THEMES[level / 6].water ? S_PLOUF : S_OUPS);
    for (int i = 0; i < 64; i++) { trailX[i] = px; trailY[i] = py; }
  }

  /* chaton : il attend, puis suit la princesse en refaisant ses sauts */
  trailI = (trailI + 1) & 63; trailX[trailI] = px; trailY[trailI] = py; trailFace[trailI] = face;
  if (catOn && !catFound && fabsf(px + PW / 2 - catX) < 70 && fabsf(py + PH - catY) < 90) {
    catFound = 1; say(S_CHATON); sfx(S_SFX_ETOILE);
    for (int i = 0; i < 64; i++) { trailX[i] = catX - PW / 2; trailY[i] = catY - PH; }
  }
  if (catFound) { int k = (trailI - 16) & 63; catX = trailX[k] + PW / 2 - trailFace[k] * 26; catY = trailY[k] + PH; }

  /* clé */
  if (keyOn && !hasKey) {
    float kx = keyC * TILE + 32, ky = keyR * TILE + 32;
    if (kx + 24 > px && kx - 24 < px + PW && ky + 24 > py && ky - 24 < py + PH) {
      hasKey = 1; say(S_CLE); sfx(S_SFX_ETOILE);
      for (int k = 0; k < 24; k++) spawn(kx, ky, 0);
    }
  }

  /* troncs : un toutes les 4 s par lanceur ; ils roulent vers la gauche et
     disparaissent contre un obstacle, dans un trou ou après 30 cases */
  launchT += 1 / 60.0f;
  if (nLaunch && launchT > 4) {
    launchT = 0;
    for (int l = 0; l < nLaunch; l++)
      for (int k = 0; k < MAXLOG; k++) if (!logs[k].on) {
        logs[k].on = 1; logs[k].x = launchX[l]; logs[k].y = launchY[l]; logs[k].rot = 0; logs[k].dist = 0; break;
      }
  }
  for (int k = 0; k < MAXLOG; k++) {
    if (!logs[k].on) continue;
    logs[k].x -= 2.2f; logs[k].dist += 2.2f; logs[k].rot -= 2.2f / 22 * 57.3f;
    int c = (int)((logs[k].x - 22) / TILE), r = (int)((logs[k].y - 1) / TILE);
    if (solid(c, r) || !solid((int)(logs[k].x / TILE), r + 1) || logs[k].dist > 30 * TILE) { logs[k].on = 0; continue; }
    float lx = logs[k].x, ly = logs[k].y;
    if (px + PW > lx - 20 && px < lx + 20 && py + PH > ly - 40 && py < ly) {
      if (pvy > 0 && prevBottom <= ly - 30) { pvy = -10; onGround = 0; sfx(S_SFX_SAUT); } /* rebond sur le tronc */
      else if (invul <= 0) {
        pvx = (px + PW / 2 < lx) ? -7 : 7; pvy = -7; onGround = 0; invul = 1.2f;
        say(THEMES[level / 6].deco == 2 ? S_BOULE : S_TRONC);
      }
    }
  }

  /* gros escargot réveillé : il s'en va en glissant vers la gauche */
  if (bossOn && bossAwake) { bossT += 1 / 60.0f; if (bossT > 1.5f) bossX -= 3; if (bossX < camX - 400) bossOn = 0; }

  /* escargots */
  for (int i = 0; i < nEnemies; i++) {
    Enemy *e = &enemies[i];
    if (!e->alive) { if (e->dead > 0) e->dead -= 1 / 60.0f; continue; }
    e->x += e->dir * (e->crab ? 1.3f : e->peng ? 1.8f : 0.7f);
    int ahead = (int)((e->dir > 0 ? e->x + EW : e->x) / TILE), er = (int)((e->y + EH - 1) / TILE);
    float span = e->crab ? 128 : e->peng ? 192 : 96;
    if (e->x < e->x0 - span || e->x > e->x0 + span || solid(ahead, er) || !solid(ahead, er + 1)) { e->dir = -e->dir; e->x += e->dir * 2.6f; }
    if (px + PW > e->x + 6 && px < e->x + EW - 6 && py + PH > e->y + 6 && py < e->y + EH) {
      if (pvy > 0 && prevBottom <= e->y + 18) {
        /* on saute dessus : l'escargot rentre dans sa coquille et file, rebond joyeux */
        e->alive = 0; e->dead = 0.8f; pvy = -11; onGround = 0;
        for (int k = 0; k < 14; k++) spawn(e->x + EW / 2, e->y + EH / 2, 0);
        sfx(S_SFX_ETOILE); say_if_free(S_BOING);
      } else if (invul <= 0) {
        /* on le touche de côté : petit recul, jamais de game over */
        pvx = (px + PW / 2 < e->x + EW / 2) ? -7 : 7; pvy = -7; onGround = 0; invul = 1.2f;
        say(e->crab ? S_CRABE : e->peng ? S_PINGOUIN : S_AIE);
      }
    }
  }

  /* étoiles */
  int ca = (int)(px / TILE), cb = (int)((px + PW) / TILE);
  int ra = (int)((py - 10) / TILE), rb = (int)((py + PH) / TILE);
  for (int r = ra; r <= rb; r++) for (int c = ca; c <= cb; c++) {
    if (r < 0 || r >= ROWS || c < 0 || c >= LW || grid[r][c] != '*') continue;
    float sx = c * TILE + 32, sy = r * TILE + 32;
    if (sx + 26 > px && sx - 26 < px + PW && sy + 26 > py - 10 && sy - 26 < py + PH) {
      grid[r][c] = '.'; starsGot++;
      for (int k = 0; k < 18; k++) spawn(sx, sy, 0);
      sfx(S_SFX_ETOILE);
      say_if_free(S_ET1 + (starVoice++ % 4));
    }
  }

  /* aide vocale si elle ne progresse plus */
  if (px > maxX + 24) { maxX = px; if (!keyOn || hasKey) { hintT = 0; jumpsHere = 0; pushT = 0; } }
  if (keyOn && !hasKey && px < minX - 24) { minX = px; hintT = 0; }
  if (!voice_busy()) {
    hintT += 1 / 60.0f;
    if (blocked) pushT += 1 / 60.0f;
    float lim = (onGround && onPlat < 0 && pit_dist() < 40) ? 4.5f : 7;
    if (hintT > lim || pushT > 2.5f) { give_hint(); hintT = 0; pushT = -6; }
  }

  /* arrivée au château */
  if (porteT > 0) porteT -= 1 / 60.0f;
  if (keyOn && !hasKey && px + PW / 2 > castleC * TILE + 40 && porteT <= 0) { say(S_PORTE); porteT = 6; hintT = 0; }
  if (px + PW / 2 > castleC * TILE + 96 && (!keyOn || hasKey)) {
    state = ST_WIN; stateT = 0; sfx(S_SFX_VICTOIRE); done[level] = 1; save_progress();
    say(level == NLEVELS - 1 ? S_CHAMPIONNE : S_GAGNE);
    for (int k = 0; k < 120; k++) spawn(castleC * TILE + 96, 200, 1);
  }

  /* caméra */
  float tgt = px + PW / 2 - SW * 0.4f;
  if (tgt < 0) tgt = 0;
  if (tgt > LW * TILE - SW) tgt = LW * TILE - SW;
  camX += (tgt - camX) * 0.12f;
}

static void update_parts(void) {
  for (int i = 0; i < MAXP; i++) {
    Part *p = &parts[i];
    if (p->life <= 0) continue;
    p->x += p->vx; p->y += p->vy; p->vy += p->kind ? 0.08f : 0.12f; p->vx *= 0.99f;
    p->life -= 1 / 60.0f;
  }
}

/* ---------------------------- rendu -------------------------------- */
static int skyW = -1;
static void draw_back(float cam) {
  const Theme *th = &THEMES[themeW];
  if (skyW != themeW) { /* dégradé du ciel du monde, refait seulement au changement */
    Uint32 px2[SH];
    for (int y = 0; y < SH; y++) {
      float k = y / (float)SH;
      int r = th->sky0[0] + (th->sky1[0] - th->sky0[0]) * k, g = th->sky0[1] + (th->sky1[1] - th->sky0[1]) * k,
          b = th->sky0[2] + (th->sky1[2] - th->sky0[2]) * k;
      px2[y] = 0xFF000000u | (r << 16) | (g << 8) | b;
    }
    SDL_UpdateTexture(texSky, NULL, px2, 4);
    skyW = themeW;
  }
  SDL_RenderCopy(R, texSky, NULL, NULL);
  if (th->deco == 1) { /* nuit : étoiles qui scintillent et lune */
    float tt = SDL_GetTicks() / 1000.0f;
    for (int i = 0; i < 50; i++) {
      float x = fmodf(i * 211 - cam * 0.05f + 9000, SW + 20) - 10, y = fmodf(i * 67, 330) + 10;
      circle_c(x, y, 1.5f + (i % 3), 255, 255, 230, (int)(150 + 100 * sinf(tt * 2 + i)));
    }
    circle_c(820 - cam * 0.03f, 90, 44, 255, 250, 210, 255);
    circle_c(800 - cam * 0.03f, 78, 40, th->sky0[0], th->sky0[1], th->sky0[2], 255);
  }
  /* nuages */
  for (int i = 0; i < 8 && th->deco != 1; i++) {
    float x = fmodf(i * 330 - cam * 0.15f + 4000, 2640) - 300, y = 60 + (i * 53) % 120;
    circle_c(x, y, 30, 255, 255, 255, 230); circle_c(x + 35, y - 12, 38, 255, 255, 255, 230);
    circle_c(x + 75, y, 30, 255, 255, 255, 230);
  }
  if (th->deco == 2) { /* montagnes au loin, puis flocons */
    for (int i = 0; i < 6; i++) {
      float x = fmodf(i * 520 - cam * 0.12f + 6000, 3120) - 300;
      float m[] = { x - 260, SH - 90, x + 260, SH - 90, x, SH - 380 - (i % 2) * 60 };
      poly(m, 3, 200, 212, 235);
      float c[] = { x - 70, SH - 300 - (i % 2) * 45, x + 70, SH - 300 - (i % 2) * 45, x, SH - 380 - (i % 2) * 60 };
      poly(c, 3, 255, 255, 255);
    }
  }
  if (th->deco == 3)
    for (int i = 0; i < 9; i++) {
      float x = fmodf(i * 300 - cam * 0.25f + 6000, 2700) - 150, h = 180 + (i * 37) % 90;
      col(110, 80, 60); rect(x - 14, SH - 60 - h, 28, h);
      circle_c(x, SH - 70 - h, 62, 70, 140, 80, 255);
      circle_c(x - 40, SH - 40 - h, 46, 85, 155, 85, 255);
      circle_c(x + 42, SH - 44 - h, 48, 60, 130, 75, 255);
    }
  /* collines */
  for (int i = 0; i < 8; i++) {
    float x = fmodf(i * 420 - cam * 0.35f + 6000, 3360) - 400;
    const unsigned char *h = i % 2 ? th->hill2 : th->hill;
    circle_c(x, 520, 230, h[0], h[1], h[2], 255);
  }
  if (th->deco == 2) { /* flocons */
    float tt = SDL_GetTicks() / 1000.0f;
    for (int i = 0; i < 40; i++) {
      float x = fmodf(i * 173 + sinf(tt + i) * 20 - cam * 0.5f + 9000, SW + 40) - 20;
      float y = fmodf(i * 97 + tt * (30 + i % 5 * 8), SH + 20) - 10;
      circle_c(x, y, 3 + i % 3, 255, 255, 255, 220);
    }
  }
}

static void draw_snail(float x, float y, int dir, float t, float squash);
static void draw_cloud_plat(float x, float y);

#define CHUNK 1024
#define NCHUNK ((MAXW * TILE + CHUNK - 1) / CHUNK)
static SDL_Texture *terrain[NCHUNK];

static void draw_tile(int c, int r, float x, float y) {
  char ch = grid[r][c];
  const Theme *th = &THEMES[level / 6];
  if (ch == '#') {
    col(th->dirt[0], th->dirt[1], th->dirt[2]); rect(x, y, TILE, TILE);
    col(th->spot[0], th->spot[1], th->spot[2]); rect(x + 10, y + 30, 10, 8); rect(x + 40, y + 46, 12, 8);
    if (r == 0 || !solid(c, r - 1)) {
      col(th->grass[0], th->grass[1], th->grass[2]); rect(x, y, TILE, 16);
      col(th->grass2[0], th->grass2[1], th->grass2[2]); rect(x, y + 14, TILE, 4);
    }
  } else if (ch == 'B') {
    static const int bc[4][3] = { {235,90,90},{80,150,235},{250,200,60},{110,200,110} };
    const int *k = bc[(c * 7 + r * 3) % 4];
    col(k[0] * 3 / 4, k[1] * 3 / 4, k[2] * 3 / 4); rect(x + 1, y + 1, TILE - 2, TILE - 2);
    col(k[0], k[1], k[2]); rect(x + 5, y + 5, TILE - 10, TILE - 10);
    circle_c(x + 32, y + 32, 10, 255, 255, 255, 120);
  } else if (ch == 'J') {
    /* champignon rouge à pois blancs posé dans le sol */
    col(170, 110, 70); rect(x, y, TILE, TILE);
    col(110, 200, 90); rect(x, y, TILE, 16);
    col(250, 235, 210); rect(x + 22, y - 16, 20, 24);
    circle_c(x + 32, y - 14, 30, 230, 50, 60, 255);
    col(170, 110, 70); rect(x, y + 2, TILE, 14); /* coupe le bas du chapeau */
    col(110, 200, 90); rect(x, y + 2, TILE, 4);
    circle_c(x + 18, y - 22, 6, 255, 255, 255, 255);
    circle_c(x + 40, y - 30, 7, 255, 255, 255, 255);
    circle_c(x + 48, y - 12, 5, 255, 255, 255, 255);
  } else if (ch == 'I') {
    col(170, 215, 245); rect(x, y, TILE, TILE);
    col(205, 235, 252); rect(x + 4, y + 4, TILE - 8, TILE - 8);
    col(255, 255, 255); rect(x + 10, y + 12, 22, 4); rect(x + 14, y + 22, 10, 4);
    if (r == 0 || !solid(c, r - 1)) { col(250, 253, 255); rect(x, y, TILE, 8); }
  } else if (ch == 'Q' || ch == 'U') {
    int q = ch == 'Q';
    col(q ? 200 : 150, q ? 150 : 120, q ? 20 : 90); rect(x + 1, y + 1, TILE - 2, TILE - 2);
    col(q ? 255 : 190, q ? 205 : 160, q ? 50 : 120); rect(x + 5, y + 5, TILE - 10, TILE - 10);
    if (q) star_c(x + 32, y + 32, 18, 0, 255, 255, 255, 255);
    else { col(150, 120, 90); rect(x + 26, y + 26, 12, 12); }
  }
}

/* Le sol et les blocs ne changent pas pendant un niveau (seules les étoiles
   disparaissent, elles restent dessinées à part). */
static void build_terrain(void) {
  for (int k = 0; k < NCHUNK; k++) {
    if (!terrain[k]) {
      terrain[k] = SDL_CreateTexture(R, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, CHUNK, ROWS * TILE);
      SDL_SetTextureBlendMode(terrain[k], SDL_BLENDMODE_BLEND);
      SDL_SetTextureScaleMode(terrain[k], SDL_ScaleModeNearest);
    }
    SDL_SetRenderTarget(R, terrain[k]);
    SDL_SetRenderDrawColor(R, 0, 0, 0, 0);
    SDL_RenderClear(R);
    for (int r = 0; r < ROWS; r++)
      for (int c = k * CHUNK / TILE; c < (k + 1) * CHUNK / TILE && c < LW; c++)
        draw_tile(c, r, c * TILE - k * CHUNK, r * TILE);
  }
  SDL_SetRenderTarget(R, NULL);
  terrainLevel = level;
}

static void draw_kitten(float x, float by, int dir, float t, int happy) {
  float hop = happy ? fabsf(sinf(t * 8)) * 14 : 0;
  by -= hop;
  circle_c(x - dir * 22, by - 22, 5, 240, 150, 60, 255);           /* queue */
  circle_c(x - dir * 26, by - 30, 5, 240, 150, 60, 255);
  col(240, 150, 60); rect(x - 18, by - 24, 34, 18);                /* corps */
  circle_c(x - 12, by - 4, 5, 240, 150, 60, 255); circle_c(x + 10, by - 4, 5, 240, 150, 60, 255);
  float hx = x + dir * 14, hy = by - 32;                           /* tête */
  float e1[] = { hx - 13, hy - 4, hx - 4, hy - 10, hx - 12, hy - 20 };
  float e2[] = { hx + 13, hy - 4, hx + 4, hy - 10, hx + 12, hy - 20 };
  poly(e1, 3, 240, 150, 60); poly(e2, 3, 240, 150, 60);
  circle_c(hx, hy, 13, 245, 165, 80, 255);
  circle_c(hx - 5 + dir * 2, hy - 2, 2.5f, 40, 40, 60, 255); circle_c(hx + 5 + dir * 2, hy - 2, 2.5f, 40, 40, 60, 255);
  circle_c(hx + dir * 2, hy + 4, 2, 230, 110, 130, 255);
}

static void draw_crab(float x, float y, int dir, float t, int dead) {
  /* x, y : coin haut-gauche de la boîte (EW x EH), comme l'escargot */
  float cx = x + EW / 2.0f, by = y + EH;
  float k = sinf(t * 10) * 3;
  for (int i = -1; i <= 1; i += 2)
    for (int l = 0; l < 3; l++) { col(220, 70, 60); rect(cx + i * (12 + l * 6), by - 10 + (l % 2 ? k : -k) * 0.5f, 4, 10); }
  circle_c(cx, by - 18, 22, 230, 80, 70, 255);
  col(230, 80, 70); rect(cx - 22, by - 18, 44, 8);
  circle_c(cx - 28, by - 30 - k, 9, 240, 95, 80, 255); circle_c(cx + 28, by - 30 + k, 9, 240, 95, 80, 255); /* pinces */
  col(250, 240, 240); rect(cx - 30, by - 32 - k, 6, 3); rect(cx + 26, by - 32 + k, 6, 3);
  col(200, 60, 55); rect(cx - 9, by - 46, 3, 12); rect(cx + 6, by - 46, 3, 12);
  if (dead) { col(30, 30, 50); rect(cx - 12, by - 48, 8, 3); rect(cx + 4, by - 48, 8, 3); }
  else { circle_c(cx - 8, by - 47, 5, 255, 255, 255, 255); circle_c(cx + 8, by - 47, 5, 255, 255, 255, 255);
         circle_c(cx - 8 + dir * 2, by - 47, 2.5f, 30, 30, 50, 255); circle_c(cx + 8 + dir * 2, by - 47, 2.5f, 30, 30, 50, 255); }
  col(150, 40, 50); rect(cx - 6, by - 22, 12, 3);
}

static void draw_raft(float x, float y, float sink) {
  int dark = sink > 30;
  for (int k = 0; k < 4; k++) {
    col(dark ? 150 : 175, dark ? 100 : 120, dark ? 60 : 70); rect(x + 4 + k * 30, y, 28, 18);
    col(140, 90, 55); rect(x + 4 + k * 30, y + 14, 28, 4);
  }
  col(120, 80, 50); rect(x + 10, y + 6, PLW - 20, 4);
}

static void draw_shell(float x, float y, float r, float t) {
  float w = 1 + 0.05f * sinf(t * 3);
  float fan[] = { x - r * w, y + r * 0.2f, x - r * 0.7f * w, y - r * 0.7f, x, y - r, x + r * 0.7f * w, y - r * 0.7f, x + r * w, y + r * 0.2f, x, y + r * 0.6f };
  poly(fan, 6, 255, 160, 180);
  col(235, 120, 150);
  for (int k = -2; k <= 2; k++) { float ln[] = { x, y + r * 0.55f, x + k * r * 0.32f - 2, y - r * 0.75f, x + k * r * 0.32f + 2, y - r * 0.75f }; poly(ln, 3, 235, 120, 150); }
  circle_c(x, y + r * 0.55f, r * 0.25f, 255, 190, 200, 255);
}

static void draw_leaf(float x, float y, float shake) {
  /* x, y : coin haut-gauche de la plateforme (PLW de large) */
  float sx = shake > 0 ? sinf(SDL_GetTicks() * 0.08f) * 3 * shake : 0;
  x += sx;
  float lf[] = { x + 4, y + 8, x + 30, y - 4, x + 64, y - 8, x + 98, y - 4, x + PLW - 4, y + 8, x + 98, y + 20, x + 64, y + 24, x + 30, y + 20 };
  poly(lf, 8, 90, 180, 70);
  col(60, 140, 50); rect(x + 10, y + 7, PLW - 20, 3);
  for (int k = 0; k < 3; k++) { col(60, 140, 50); rect(x + 30 + k * 30, y + 1, 3, 14); }
}

static void draw_log(float x, float y, float rot) {
  /* x : centre ; y : bas, sur le sol */
  circle_c(x, y - 22, 22, 140, 95, 60, 255);
  circle_c(x, y - 22, 15, 200, 160, 110, 255);
  circle_c(x, y - 22, 8, 170, 125, 80, 255);
  float a = rot / 57.3f;
  col(120, 80, 50); rect(x + cosf(a) * 11 - 2, y - 22 + sinf(a) * 11 - 2, 5, 5);
}

static void draw_penguin(float x, float y, int dir, float t, int dead) {
  /* x, y : coin haut-gauche de la boîte (EW x EH) ; il glisse sur le ventre */
  float cx = x + EW / 2.0f, by = y + EH;
  float tilt = dead ? 0 : sinf(t * 8) * 2;
  circle_c(cx, by - 16, 22, 40, 45, 70, 255);                 /* dos noir, couché */
  col(40, 45, 70); rect(cx - 26, by - 20, 52, 14);
  circle_c(cx + dir * 2, by - 12, 15, 250, 250, 255, 255);    /* ventre blanc */
  circle_c(cx + dir * 26, by - 22 + tilt, 13, 40, 45, 70, 255); /* tête devant */
  circle_c(cx + dir * 30, by - 24 + tilt, 4, 255, 255, 255, 255);
  circle_c(cx + dir * 31, by - 24 + tilt, 2, 20, 20, 30, 255);
  float bk[] = { cx + dir * 38, by - 22 + tilt, cx + dir * 48, by - 19 + tilt, cx + dir * 38, by - 16 + tilt };
  poly(bk, 3, 250, 170, 40);
  float ft[] = { cx - dir * 22, by - 10, cx - dir * 34, by - 16, cx - dir * 30, by - 4 };
  poly(ft, 3, 250, 170, 40);
}

static void draw_snowball(float x, float y, float rot) {
  circle_c(x, y - 24, 25, 200, 215, 240, 255);
  circle_c(x - 3, y - 27, 21, 250, 252, 255, 255);
  float a = rot / 57.3f;
  circle_c(x + cosf(a) * 12, y - 24 + sinf(a) * 12, 4, 210, 225, 245, 255);
}

static void draw_snowman(float x, float y) {
  /* x : centre ; y : bas */
  circle_c(x, y - 30, 32, 250, 252, 255, 255);
  circle_c(x, y - 82, 24, 250, 252, 255, 255);
  circle_c(x - 8, y - 88, 3, 30, 30, 40, 255); circle_c(x + 8, y - 88, 3, 30, 30, 40, 255);
  float n[] = { x, y - 82, x + 22, y - 78, x, y - 76 }; poly(n, 3, 250, 140, 40);
  col(40, 40, 60); rect(x - 20, y - 108, 40, 6); rect(x - 13, y - 132, 26, 26);
  col(220, 60, 70); rect(x - 22, y - 62, 44, 8);
}

static void draw_planet(float x, float y, float t) {
  /* x, y : coin haut-gauche de la plateforme (PLW de large), y = dessus */
  float cx = x + PLW / 2, cy = y + 44;
  float ring[] = { cx - 70, cy + 6, cx + 70, cy - 6, cx + 70, cy, cx - 70, cy + 12 };
  poly(ring, 4, 250, 200, 120);
  circle_c(cx, cy, 44, 240, 120, 160, 255);
  circle_c(cx - 12, cy - 14, 14, 255, 170, 200, 255);
  circle_c(cx + 16, cy + 10, 8, 210, 90, 140, 255);
  (void)t;
}

static void draw_star_plat(float x, float y, float t) {
  /* étoile filante : traîne derrière, étoile en plate-forme */
  for (int k = 1; k <= 4; k++) circle_c(x - k * 16 + 30, y + 14, 12 - k * 2, 255, 240, 160, 200 - k * 40);
  col(255, 215, 70); rect(x + 10, y, PLW - 20, 18);
  star_c(x + 30, y + 8, 22, t * 60, 255, 230, 90, 255);
  star_c(x + PLW - 30, y + 8, 22, -t * 60, 255, 230, 90, 255);
  col(255, 245, 190); rect(x + 14, y + 2, PLW - 28, 4);
}

static void draw_key(float x, float y, float s) {
  circle_c(x - 10 * s, y, 11 * s, 230, 170, 20, 255);
  circle_c(x - 10 * s, y, 5 * s, 255, 240, 200, 255);
  col(230, 170, 20); rect(x - 2 * s, y - 3 * s, 24 * s, 6 * s);
  rect(x + 14 * s, y, 4 * s, 9 * s); rect(x + 6 * s, y, 4 * s, 7 * s);
}

static void draw_boss(float x, float y, float t) {
  /* x, y : coin haut-gauche de la boîte (BW x BH) */
  float bx = x + BW / 2, by = y + BH;
  float breath = bossAwake ? 0 : sinf(t * 2) * 3;
  col(150, 210, 120); rect(x - 10, by - 34, BW + 20, 34);         /* corps */
  circle_c(x + BW + 4, by - 34, 26, 150, 210, 120, 255);           /* tête (côté château) */
  circle_c(bx - 6, by - 60 + breath, 64, 230, 140, 60, 255);       /* coquille */
  circle_c(bx - 10, by - 56 + breath, 44, 250, 190, 90, 255);
  circle_c(bx - 14, by - 52 + breath, 26, 230, 140, 60, 255);
  circle_c(bx - 16, by - 50 + breath, 10, 250, 190, 90, 255);
  float ex = x + BW + 12, ey = by - 40;
  if (bossAwake) {
    circle_c(ex, ey, 8, 255, 255, 255, 255); circle_c(ex + 2, ey, 4, 30, 30, 50, 255);
    col(120, 60, 60); rect(ex - 8, ey + 14, 14, 3);
  } else {
    col(60, 90, 50); rect(ex - 7, ey, 14, 3);                      /* yeux fermés */
    for (int k = 0; k < 3; k++) {                                  /* bulles de sommeil */
      float u = fmodf(t * 0.6f + k / 3.0f, 1);
      circle_c(ex + 10 + u * 30, ey - 30 - u * 70, 4 + u * 8, 255, 255, 255, (int)(200 * (1 - u)));
    }
  }
  for (int k = 0; k < bossHits && k < 3 && !bossAwake; k++) star_c(bx - 40 + k * 40, y - 40, 14, 0, 255, 225, 60, 255);
}

static void draw_world(void) {
  float t = SDL_GetTicks() / 1000.0f;
  int cFirst = (int)(camX / TILE) - 1, cLast = cFirst + SW / TILE + 3;
  /* château */
  float kx = castleC * TILE - camX, ky = 2 * TILE + OFFY;
  col(250, 232, 240); rect(kx, ky + 64, 192, 5 * TILE - 64);
  for (int i = 0; i < 2; i++) {
    float tx = kx - 16 + i * 176;
    col(245, 220, 235); rect(tx, ky + 20, 48, 5 * TILE - 20);
    float roof[] = { tx - 8, ky + 22, tx + 56, ky + 22, tx + 24, ky - 40 };
    poly(roof, 3, 240, 110, 170);
  }
  for (int i = 0; i < 5; i++) { col(250, 232, 240); rect(kx + 8 + i * 38, ky + 44, 22, 22); }
  col(170, 90, 140); rect(kx + 66, ky + 5 * TILE - 96, 60, 96);
  circle_c(kx + 96, ky + 5 * TILE - 96, 30, 170, 90, 140, 255);
  circle_c(kx + 96, ky + 120, 18, 140, 200, 255, 255);
  col(120, 80, 60); rect(kx + 95, ky - 60, 4, 60);
  float wave = sinf(t * 4) * 6;
  float flag[] = { kx + 99, ky - 60, kx + 140, ky - 50 + wave, kx + 99, ky - 36 };
  poly(flag, 3, 255, 200, 40);
  if (keyOn && !hasKey) { /* porte fermée à clé */
    col(120, 70, 50); rect(kx + 66, ky + 5 * TILE - 96, 60, 96);
    circle_c(kx + 96, ky + 5 * TILE - 96, 30, 120, 70, 50, 255);
    circle_c(kx + 96, ky + 5 * TILE - 50, 9, 255, 200, 40, 255);
    col(60, 40, 30); rect(kx + 93, ky + 5 * TILE - 50, 6, 18);
  }
  if (keyOn && !hasKey) draw_key(keyC * TILE + 32 - camX, keyR * TILE + 32 + OFFY + sinf(t * 3) * 6, 1.3f);
  if (bossOn) draw_boss(bossX - camX, bossY + OFFY, t);
  int neige = THEMES[level / 6].deco == 2;
  for (int k = 0; k < MAXLOG; k++) if (logs[k].on) {
    if (neige) draw_snowball(logs[k].x - camX, logs[k].y + OFFY, logs[k].rot);
    else draw_log(logs[k].x - camX, logs[k].y + OFFY, logs[k].rot);
  }
  for (int l = 0; l < nLaunch; l++) { /* le terrier d'où sortent les troncs */
    if (neige) { draw_snowman(launchX[l] - camX + 40, launchY[l] + OFFY); continue; }
    float x = launchX[l] - camX + 30, y = launchY[l] + OFFY;
    circle_c(x, y - 30, 40, 90, 60, 40, 255); circle_c(x, y - 26, 28, 40, 25, 20, 255);
    col(THEMES[level / 6].grass[0], THEMES[level / 6].grass[1], THEMES[level / 6].grass[2]); rect(x - 44, y - 6, 88, 6);
  }

  for (int i = 0; i < nPlats; i++) {
    float x = plats[i].x - camX;
    if (x > -160 && x < SW + 20) {
      if (plats[i].raft) draw_raft(x, plats[i].y + OFFY, plats[i].sink);
      else if (plats[i].leaf) draw_leaf(x, plats[i].y + OFFY, plats[i].falling ? 0 : plats[i].leafT / 0.7f);
      else if (plats[i].bounce) draw_planet(x, plats[i].y + OFFY, t);
      else if (plats[i].star) draw_star_plat(x, plats[i].y + OFFY, t);
      else draw_cloud_plat(x, plats[i].y + OFFY);
    }
  }
  for (int i = 0; i < nEnemies; i++) {
    Enemy *e = &enemies[i];
    if (e->peng) {
      if (e->alive) draw_penguin(e->x - camX, e->y + OFFY, e->dir, t + i, 0);
      else if (e->dead > 0) draw_penguin(e->x - camX, e->y + OFFY - (0.8f - e->dead) * 300, e->dir, t, 1);
    } else if (e->crab) {
      if (e->alive) draw_crab(e->x - camX, e->y + OFFY, e->dir, t + i, 0);
      else if (e->dead > 0) draw_crab(e->x - camX, e->y + OFFY - (0.8f - e->dead) * 300, e->dir, t, 1);
    } else if (e->alive) draw_snail(e->x - camX, e->y + OFFY, e->dir, t + i, 0);
    else if (e->dead > 0) { /* il rentre dans sa coquille et s'envole */
      float k = 0.8f - e->dead;
      draw_snail(e->x - camX, e->y + OFFY - k * 300, e->dir, t, 1);
    }
  }
  /* Sol et blocs : une texture par tranche de CHUNK pixels, dessinée une fois
     par niveau (des centaines d'appels de dessin par image sinon). */
  if (terrainLevel != level) build_terrain();
  for (int k = 0; k < NCHUNK; k++) {
    float x = k * CHUNK - camX;
    if (x >= SW || x + CHUNK <= 0) continue;
    SDL_FRect f = { x, OFFY, CHUNK, ROWS * TILE };
    SDL_RenderCopyF(R, terrain[k], NULL, &f);
  }
  for (int r = 0; r < ROWS; r++)
    for (int c = cFirst; c <= cLast; c++) {
      if (c < 0 || c >= LW) continue;
      float x = c * TILE - camX, y = r * TILE + OFFY;
      if (grid[r][c] == '*') {
        float b = sinf(t * 3 + c) * 5;
        if (THEMES[level / 6].water) { draw_shell(x + 32, y + 34 + b, 24, t + c); continue; }
        star_c(x + 32, y + 32 + b, 30, sinf(t * 2 + c) * 12, 255, 150, 0, 255);
        star_c(x + 32, y + 32 + b, 25, sinf(t * 2 + c) * 12, 255, 225, 60, 255);
      }
    }
  /* la mer dans les trous, par-dessus le bas des radeaux */
  if (THEMES[level / 6].water)
    for (int c = cFirst; c <= cLast; c++) {
      if (c < 0 || c >= LW || solid(c, ROWS - 1) || solid(c, ROWS - 2)) continue;
      float x = c * TILE - camX, y = (ROWS - 2) * TILE + OFFY + 16;
      SDL_SetRenderDrawColor(R, 70, 160, 230, 210);
      SDL_FRect f = { x, y, TILE, SH - y }; SDL_RenderFillRectF(R, &f);
      circle_c(x + 16 + 10 * sinf(t * 2 + c), y + 2, 12, 150, 210, 250, 255);
      circle_c(x + 48 + 10 * sinf(t * 2 + c + 1), y + 4, 10, 150, 210, 250, 255);
    }
}

static void draw_snail(float x, float y, int dir, float t, float squash) {
  /* x,y = coin haut-gauche de la boîte (EW x EH) */
  float cx = x + EW / 2.0f, by = y + EH;
  float wob = sinf(t * 6) * 2;
  /* corps */
  col(150, 210, 120); rect(cx - 26, by - 12, 52, 12);
  circle_c(cx + dir * 22, by - 12, 10, 150, 210, 120, 255);
  if (squash <= 0) {
    col(150, 210, 120); rect(cx + dir * 20 - 2, by - 34 + wob, 4, 18);
    rect(cx + dir * 28 - 2, by - 32 - wob, 4, 16);
    circle_c(cx + dir * 20, by - 35 + wob, 5, 255, 255, 255, 255); circle_c(cx + dir * 20 + dir, by - 35 + wob, 2.5f, 30, 30, 50, 255);
    circle_c(cx + dir * 28, by - 33 - wob, 5, 255, 255, 255, 255); circle_c(cx + dir * 28 + dir, by - 33 - wob, 2.5f, 30, 30, 50, 255);
  }
  /* coquille en spirale */
  float sx = cx - dir * 4, sy = by - 22;
  circle_c(sx, sy, 20, 230, 140, 60, 255);
  circle_c(sx - dir * 2, sy + 1, 14, 250, 190, 90, 255);
  circle_c(sx - dir * 3, sy + 2, 8, 230, 140, 60, 255);
  circle_c(sx - dir * 4, sy + 3, 3, 250, 190, 90, 255);
}

static void draw_cloud_plat(float x, float y) {
  circle_c(x + 20, y + 14, 18, 230, 240, 255, 255);
  circle_c(x + 108, y + 14, 18, 230, 240, 255, 255);
  circle_c(x + 45, y + 4, 24, 255, 255, 255, 255);
  circle_c(x + 82, y + 6, 22, 255, 255, 255, 255);
  col(255, 255, 255); rect(x + 18, y + 4, 92, 26);
  circle_c(x + 50, y + 14, 3, 120, 140, 180, 255); circle_c(x + 78, y + 14, 3, 120, 140, 180, 255);
  col(240, 150, 170); rect(x + 58, y + 20, 12, 3);
}

static void draw_parts(float cam) {
  for (int i = 0; i < MAXP; i++) {
    Part *p = &parts[i];
    if (p->life <= 0) continue;
    int a = p->life > 0.5f ? 255 : (int)(p->life * 510);
    if (p->kind) circle_c(p->x - cam, p->y, p->r, p->cr, p->cg, p->cb, a);
    else star_c(p->x - cam, p->y + OFFY, p->r, p->life * 300, p->cr, p->cg, p->cb, a);
  }
}

static void draw_hud(void) {
  for (int i = 0; i < starsTotal; i++) {
    float x = 40 + i * 50, y = 38;
    if (i < starsGot) { star_c(x, y, 22, 0, 255, 150, 0, 255); star_c(x, y, 18, 0, 255, 225, 60, 255); }
    else star_c(x, y, 20, 0, 255, 255, 255, 110);
  }
}

static void draw_menu_door(int i, float x, float y, int sel, float t) {
  static const int dc[36][3] = { {120,200,120},{90,160,240},{240,140,190},{250,170,70},{170,130,230},{90,200,210},
                                 {230,100,110},{230,180,50},{240,150,90},{150,120,200},{110,170,230},{130,190,110},
                                 {250,170,150},{90,180,220},{240,200,110},{120,200,200},{230,130,120},{110,150,230},
                                 {120,170,90},{150,110,80},{110,190,110},{90,160,120},{170,120,80},{80,140,100},
                                 {120,160,220},{110,190,230},{150,170,230},{90,120,170},{130,200,220},{170,150,220},
                                 {70,70,150},{150,80,150},{110,90,190},{90,60,140},{130,100,200},{60,90,170} };
  float w = sel ? 140 : 122, h = sel ? 200 : 178;
  float bx = x - w / 2, by = y - h;
  col(255, 255, 255); rect(bx - 5, by - 5, w + 10, h + 10);
  circle_c(x, by, w / 2 + 5, 255, 255, 255, 255);
  col(dc[i][0], dc[i][1], dc[i][2]); rect(bx, by, w, h);
  circle_c(x, by, w / 2, dc[i][0], dc[i][1], dc[i][2], 255);
  /* nombre d'étoiles = numéro du niveau dans la page (3 par ligne) */
  int ip = i % 6;
  for (int k = 0; k <= ip; k++) {
    int row = k / 3, inrow = (ip + 1) - row * 3; if (inrow > 3) inrow = 3;
    float sx = x + ((k % 3) - (inrow - 1) / 2.0f) * 34, sy = by - 10 + row * 34;
    star_c(sx, sy, 17, 0, 255, 150, 0, 255);
    star_c(sx, sy, 13, 0, 255, 225, 60, 255);
  }
  /* pictogramme du niveau */
  float py0 = by + 90;
  switch (i) {
  case 0: { col(255,255,255); rect(x - 34, py0 - 10, 38, 20); float a[] = { x + 4, py0 - 26, x + 36, py0, x + 4, py0 + 26 }; poly(a, 3, 255,255,255); } break;
  case 1: col(250, 200, 60); rect(x - 18, py0 + 6, 36, 36); circle_c(x, py0 - 20, 9, 255, 255, 255, 255); break;
  case 2: col(255,255,255); rect(x - 42, py0 + 20, 28, 20); rect(x - 14, py0, 28, 40); rect(x + 14, py0 - 20, 28, 60); break;
  case 3: col(255,255,255); rect(x - 46, py0 + 20, 34, 20); rect(x + 12, py0 + 20, 34, 20);
    for (int k = 0; k < 5; k++) circle_c(x - 26 + k * 13, py0 + 6 - sinf(k / 4.0f * (float)M_PI) * 26, 4, 255, 255, 255, 220); break;
  case 4: draw_snail(x - EW / 2.0f, py0 - 10, 1, t, 0); break;
  case 5: draw_cloud_plat(x - 64 * 0.9f, py0); break;
  case 6: circle_c(x, py0 + 10, 30, 230, 50, 60, 255); col(250, 235, 210); rect(x - 10, py0 + 10, 20, 30);
          circle_c(x - 12, py0 + 2, 6, 255, 255, 255, 255); circle_c(x + 10, py0 - 6, 7, 255, 255, 255, 255); break;
  case 7: col(200, 150, 20); rect(x - 26, py0 - 10, 52, 52); col(255, 205, 50); rect(x - 22, py0 - 6, 44, 44);
          star_c(x, py0 + 16, 16, 0, 255, 255, 255, 255); break;
  case 8: draw_kitten(x, py0 + 40, 1, t, 0); break;
  case 9: draw_key(x, py0 + 14, 1.6f); break;
  case 10: draw_cloud_plat(x - 64 * 0.9f, py0 + 20);
           { float a[] = { x - 12, py0, x + 12, py0, x, py0 - 22 }; poly(a, 3, 255, 255, 255); } break;
  case 12: draw_shell(x, py0 + 14, 28, t); break;
  case 13: draw_crab(x - EW / 2.0f, py0 - 6, 1, t, 0); break;
  case 14: col(70, 160, 230); rect(x - 44, py0 + 26, 88, 24); draw_raft(x - 64, py0 + 14, 0); break;
  case 15: col(70, 160, 230); rect(x - 44, py0 + 26, 88, 24);
           { float a[] = { x - 30, py0 + 6, x - 6, py0 + 6, x - 18, py0 - 10 }; poly(a, 3, 255, 255, 255); }
           { float a[] = { x + 6, py0 + 6, x + 30, py0 + 6, x + 18, py0 - 10 }; poly(a, 3, 255, 255, 255); } break;
  case 16: draw_crab(x - EW / 2.0f - 18, py0 - 6, 1, t, 0); draw_shell(x + 30, py0 + 20, 16, t); break;
  case 17: col(70, 160, 230); rect(x - 44, py0 + 26, 88, 24); star_c(x, py0, 26, t * 30, 255, 225, 60, 255); break;
  case 18: col(110, 80, 60); rect(x - 8, py0 + 4, 16, 40); circle_c(x, py0 - 4, 30, 60, 140, 70, 255); break;
  case 19: draw_log(x, py0 + 40, t * -120); break;
  case 20: draw_leaf(x - 64, py0 + 20, 0); break;
  case 21: draw_leaf(x - 64, py0 + 34, 0); draw_leaf(x - 50, py0 - 4, 0); break;
  case 22: draw_log(x - 24, py0 + 40, t * -120); draw_leaf(x - 40, py0 - 6, 0); break;
  case 23: col(110, 80, 60); rect(x - 8, py0 + 4, 16, 40); circle_c(x, py0 - 4, 30, 60, 140, 70, 255);
           star_c(x, py0 - 6, 18, t * 30, 255, 225, 60, 255); break;
  case 24: draw_snowman(x, py0 + 48); break;
  case 25: col(170, 215, 245); rect(x - 40, py0 + 20, 80, 22); col(255, 255, 255); rect(x - 30, py0 + 26, 26, 4);
           { float a[] = { x + 10, py0 - 4, x + 34, py0 + 6, x + 10, py0 + 16 }; poly(a, 3, 255, 255, 255); } break;
  case 26: draw_snowball(x, py0 + 44, t * -120); break;
  case 27: draw_penguin(x - EW / 2.0f, py0 + 4, 1, t, 0); break;
  case 28: col(170, 215, 245); rect(x - 44, py0 + 22, 30, 18); rect(x + 14, py0 + 2, 30, 18); break;
  case 29: { float a[] = { x - 40, py0 + 44, x + 40, py0 + 44, x, py0 - 20 }; poly(a, 3, 200, 212, 235); }
           { float a[] = { x - 16, py0 + 4, x + 16, py0 + 4, x, py0 - 20 }; poly(a, 3, 255, 255, 255); }
           star_c(x, py0 - 30, 16, t * 30, 255, 225, 60, 255); break;
  case 30: circle_c(x - 14, py0 + 4, 26, 255, 250, 210, 255); circle_c(x - 2, py0 - 4, 24, 150, 120, 220, 255);
           star_c(x + 22, py0 + 30, 12, t * 40, 255, 240, 140, 255); break;
  case 31: draw_planet(x - 64, py0 - 20, t); break;
  case 32: draw_star_plat(x - 64, py0 + 20, t); break;
  case 33: draw_planet(x - 64, py0 + 6, t); col(160, 130, 230); rect(x + 26, py0 - 26, 18, 70); break;
  case 34: draw_star_plat(x - 64, py0 + 34, t); circle_c(x + 20, py0 - 6, 18, 240, 120, 160, 255); break;
  case 35: for (int k = 0; k < 5; k++) star_c(x - 36 + k * 18, py0 + 20 - (k % 2) * 16, 9, t * 50, 255, 240, 140, 255); break;
  case 11: circle_c(x, py0 + 10, 34, 230, 140, 60, 255); circle_c(x - 2, py0 + 12, 22, 250, 190, 90, 255);
           circle_c(x - 4, py0 + 14, 10, 230, 140, 60, 255); break;
  }
  if (sel) draw_princess(x, by - w / 2 + 2 - fabsf(sinf(t * 5)) * 16, 1, 0, 1, 0.8f);
}

/* île d'un monde sur la carte, avec son dessin */
static void draw_island(int w, float x, float y, int sel, float t) {
  const Theme *th = &THEMES[w];
  float r = sel ? 70 + 3 * sinf(t * 5) : 58;
  circle_c(x, y + 16, r + 6, 70, 120, 170, 120);                       /* ombre dans l'eau */
  circle_c(x, y, r + 6, 255, 255, 255, sel ? 255 : 160);
  circle_c(x, y, r, th->grass[0], th->grass[1], th->grass[2], 255);
  circle_c(x, y + r * 0.35f, r * 0.75f, th->dirt[0], th->dirt[1], th->dirt[2], 255);
  float s = r / 58;
  switch (w) {
  case 0: /* fleur */
    for (int k = 0; k < 6; k++) circle_c(x + cosf(k * 1.047f) * 16 * s, y - 8 * s + sinf(k * 1.047f) * 16 * s, 11 * s, 255, 150, 190, 255);
    circle_c(x, y - 8 * s, 10 * s, 255, 220, 60, 255);
    break;
  case 5: /* planète et étoiles */
    circle_c(x, y - 6 * s, 22 * s, 240, 120, 160, 255);
    { float r2[] = { x - 34 * s, y - 2 * s, x + 34 * s, y - 10 * s, x + 34 * s, y - 6 * s, x - 34 * s, y + 2 * s }; poly(r2, 4, 250, 200, 120); }
    star_c(x + 22 * s, y - 30 * s, 8 * s, t * 40, 255, 240, 120, 255);
    break;
  case 4: /* sapin enneigé */
    { float a[] = { x - 26 * s, y + 6 * s, x + 26 * s, y + 6 * s, x, y - 30 * s }; poly(a, 3, 50, 120, 80); }
    { float a[] = { x - 12 * s, y - 14 * s, x + 12 * s, y - 14 * s, x, y - 30 * s }; poly(a, 3, 255, 255, 255); }
    col(110, 80, 60); rect(x - 4 * s, y + 6 * s, 8 * s, 10 * s);
    break;
  case 3: /* arbre */
    col(110, 80, 60); rect(x - 6 * s, y - 6 * s, 12 * s, 24 * s);
    circle_c(x, y - 20 * s, 22 * s, 60, 140, 70, 255); circle_c(x - 14 * s, y - 8 * s, 14 * s, 75, 155, 80, 255);
    circle_c(x + 14 * s, y - 10 * s, 15 * s, 55, 130, 65, 255);
    break;
  case 2: /* coquillage sur la plage */
    draw_shell(x, y - 6 * s, 26 * s, t);
    break;
  case 1: /* champignon */
    col(250, 235, 210); rect(x - 9 * s, y - 6 * s, 18 * s, 22 * s);
    circle_c(x, y - 8 * s, 26 * s, 230, 50, 60, 255);
    col(th->grass[0], th->grass[1], th->grass[2]); rect(x - 28 * s, y - 6 * s, 56 * s, 4 * s);
    circle_c(x - 10 * s, y - 18 * s, 5 * s, 255, 255, 255, 255); circle_c(x + 9 * s, y - 22 * s, 6 * s, 255, 255, 255, 255);
    break;
  }
  if (world_done(w)) { /* drapeau : monde fini */
    col(120, 80, 60); rect(x + r * 0.55f, y - r - 30, 4, 46);
    float fl[] = { x + r * 0.55f + 4, y - r - 30, x + r * 0.55f + 36, y - r - 20 + sinf(t * 4) * 4, x + r * 0.55f + 4, y - r - 10 };
    poly(fl, 3, 255, 200, 40);
  }
}
static float island_x(int w) { return SW * (w + 1) / (float)(NWORLDS + 1); }
static float island_y(int w) { return 300 + (w % 2 ? 50 : -30); }

static void draw_crown(float x, float y, float s) {
  float c[] = { x - 16 * s, y, x + 16 * s, y, x + 16 * s, y - 10 * s, x - 16 * s, y - 10 * s };
  poly(c, 4, 255, 200, 40);
  for (int i = -1; i <= 1; i++) { float tr[] = { x + i * 12 * s - 6 * s, y - 9 * s, x + i * 12 * s + 6 * s, y - 9 * s, x + i * 12 * s, y - 24 * s }; poly(tr, 3, 255, 200, 40); }
}
static void draw_house(float x, float y) {
  circle_c(x, y, 44, 255, 255, 255, 230);
  float roof[] = { x - 30, y - 2, x + 30, y - 2, x, y - 30 }; poly(roof, 3, 230, 90, 110);
  col(250, 200, 120); rect(x - 20, y - 2, 40, 28);
  col(150, 90, 60); rect(x - 7, y + 8, 14, 18);
}

/* voix de présentation d'un niveau */
static int debut_voice(int lv) {
  if (lv < 12) return S_DEB1 + lv;
  if (lv < 18) return S_DEB13 + lv - 12;
  if (lv < 24) return S_DEB19 + lv - 18;
  if (lv < 30) return S_DEB25 + lv - 24;
  if (lv < 36) return S_DEB31 + lv - 30;
  return S_AVANCE;
}

static void render(void) {
  float t = SDL_GetTicks() / 1000.0f;
  if (state == ST_TITLE) {
    themeW = 0;
    draw_back(t * 30);
    col(110, 200, 90); rect(0, 440, SW, 104);
    for (int i = 0; i < 7; i++) star_c(120 + i * 120, 100 + sinf(t * 2 + i) * 20, 28, t * 40 + i * 30, 255, 225, 60, 255);
    draw_princess(SW / 2, 440, 1, t * 6, 0, 2.6f);
    /* bouton qui clignote = appuie */
    float p = 0.5f + 0.5f * sinf(t * 5);
    circle_c(SW / 2 + 230, 380, 34 + p * 6, 255, 255, 255, 255);
    circle_c(SW / 2 + 230, 380, 28, 90, 160, 240, 255);
    col(255, 255, 255); rect(SW / 2 + 222, 362, 16, 36); rect(SW / 2 + 212, 372, 36, 16);
  } else if (state == ST_MAP) {
    themeW = 0;
    draw_back(t * 20);
    col(120, 190, 240); rect(0, 400, SW, SH - 400);                    /* la mer */
    for (int i = 0; i < 12; i++) circle_c(fmodf(i * 97 + t * 25, SW + 80) - 40, 405 + (i % 3) * 40, 22, 150, 210, 250, 255);
    for (int w = 0; w + 1 < NWORLDS; w++)                                 /* chemin en pointillés */
      for (int k = 1; k < 6; k++) {
        float u = k / 6.0f;
        circle_c(island_x(w) + (island_x(w + 1) - island_x(w)) * u, island_y(w) + (island_y(w + 1) - island_y(w)) * u - sinf(u * 3.14f) * 30, 6, 255, 255, 255, 220);
      }
    for (int w = 0; w < NWORLDS; w++) draw_island(w, island_x(w), island_y(w), w == mapSel, t);
    /* la princesse saute d'île en île */
    float u = mapHopT < 1 ? mapHopT : 1;
    float hx = island_x(mapFrom) + (island_x(mapSel) - island_x(mapFrom)) * u;
    float hy = island_y(mapFrom) + (island_y(mapSel) - island_y(mapFrom)) * u - sinf(u * 3.14f) * 80;
    draw_princess(hx, hy - 40, mapSel >= mapFrom ? 1 : -1, t * 6, u < 1, 0.9f);
  } else if (state == ST_MENU) {
    themeW = mapSel;
    draw_back(t * 20);
    const Theme *th = &THEMES[mapSel];
    col(th->grass[0], th->grass[1], th->grass[2]); rect(0, 490, SW, 54);
    for (int i = mapSel * 6; i < mapSel * 6 + 6; i++) {
      draw_menu_door(i, 90 + (i % 6) * 156, 490, i == menuSel, t);
      if (done[i]) draw_crown(90 + (i % 6) * 156, 528, i == menuSel ? 1.9f : 1.6f);
    }
    draw_house(60, 60);
  } else {
    themeW = level / 6;
    draw_back(camX);
    draw_world();
    if (catOn) draw_kitten(catX - camX, catY + OFFY, catFound ? trailFace[(trailI - 16) & 63] : -1, t, state == ST_WIN || !catFound);
    if (invul <= 0 || fmodf(invul, 0.2f) < 0.12f)
      draw_princess(px + PW / 2 - camX, py + PH + OFFY, face, walkPh, !standing, 1.0f);
    if (hasKey) draw_key(px + PW / 2 - camX, py + OFFY - 28, 0.8f);
    draw_parts(camX);
    draw_hud();
    if (state == ST_WIN) {
      float s = stateT < 0.5f ? stateT * 2 : 1;
      for (int i = 0; i < 5; i++) {
        float a = t * 1.5f + i * 1.2566f;
        star_c(SW / 2 + cosf(a) * 200 * s, SH / 2 - 40 + sinf(a) * 120 * s, 40 * s, t * 90, 255, 225, 60, 255);
      }
    }
  }
  if (state == ST_WIN || state == ST_PLAY) {} /* confettis dessinés dans draw_parts */
}

/* ------------------------------------------------------------------ */
static void update(const Input *in) {
  stateT += 1 / 60.0f;
  update_parts();
  switch (state) {
  case ST_TITLE:
    if (stateT > 0.6f && (in->jumpPressed || in->start || in->touched)) {
      state = ST_MAP; stateT = 0; mapHopT = 1; sfx(S_SFX_MENU); say(S_CARTE);
    }
    break;
  case ST_MAP: {
    static int prevDir;
    if (mapHopT < 1) mapHopT += 1 / 60.0f / 0.4f;
    int d = in->dir;
    if (d && d != prevDir) {
      int n = mapSel + d;
      if (n >= 0 && n < NWORLDS) { mapFrom = mapSel; mapSel = n; mapHopT = 0; sfx(S_SFX_SAUT); say(S_MONDE1 + n); }
    }
    prevDir = d;
    int go = in->jumpPressed && stateT > 0.4f;
    if (in->touched) { /* toucher une île : la choisir, la toucher encore : entrer */
      float tx = in->tx * SW, ty = in->ty * SH;
      for (int w = 0; w < NWORLDS; w++)
        if (fabsf(tx - island_x(w)) < 80 && fabsf(ty - island_y(w)) < 90) {
          if (w == mapSel) go = 1;
          else { mapFrom = mapSel; mapSel = w; mapHopT = 0; sfx(S_SFX_SAUT); say(S_MONDE1 + w); }
        }
    }
    if (go) {
      state = ST_MENU; stateT = 0; sfx(S_SFX_MENU); say(S_CHOISIS);
      menuSel = mapSel * 6; /* première porte pas encore finie */
      while (menuSel < mapSel * 6 + 5 && done[menuSel]) menuSel++;
      if (world_done(mapSel)) menuSel = mapSel * 6;
      save_progress();
    }
    break;
  }
  case ST_MENU: {
    static int prevDir;
    int d = in->dir, w0 = mapSel * 6;
    if (d && d != prevDir) {
      int n = menuSel + d;
      if (n >= w0 && n < w0 + 6) { menuSel = n; sfx(S_SFX_MENU); say(S_NIV1 + n % 6); }
    }
    prevDir = d;
    int go = in->jumpPressed && stateT > 0.4f;
    int back = in->start && stateT > 0.4f;
    if (in->touched && in->tx < 0.13f && in->ty < 0.22f) back = 1;      /* la maison : retour à la carte */
    else if (in->touched && in->ty > 0.3f) {
      int n = w0 + (int)(in->tx * 6); if (n > w0 + 5) n = w0 + 5;
      if (n == menuSel) go = 1; else { menuSel = n; sfx(S_SFX_MENU); say(S_NIV1 + n % 6); }
    }
    if (back) { state = ST_MAP; stateT = 0; mapFrom = mapSel; mapHopT = 1; sfx(S_SFX_MENU); say(S_CARTE); }
    else if (go) { load_level(menuSel); state = ST_PLAY; stateT = 0; say(debut_voice(menuSel)); }
    break;
  }
  case ST_PLAY:
    update_play(in);
    if (in->start) { state = ST_MENU; stateT = 0; say(S_CHOISIS); }
    break;
  case ST_WIN:
    if (fmodf(stateT, 0.4f) < 1 / 60.0f && stateT < 3) for (int k = 0; k < 15; k++) spawn(camX + 100 + rand() % 760, -20, 1);
    if (stateT > 5 && !voice_busy()) {
      if (level % 6 == 5) { /* monde fini : retour à la carte, sur l'île suivante */
        mapFrom = level / 6; mapSel = level / 6 + 1 < NWORLDS ? level / 6 + 1 : level / 6; mapHopT = 0;
        state = ST_MAP; stateT = 0; say(S_MONDE_FINI);
      } else {
        menuSel = level + 1; state = ST_MENU; stateT = 0; say(S_CHOISIS);
      }
      save_progress();
    }
    break;
  }
}

static void init_gfx(void) {
  texCircle = make_tex(128, 0);
  texStar = make_tex(128, 1);
  Uint32 *px2 = malloc(4 * SH);
  for (int y = 0; y < SH; y++) {
    float k = y / (float)SH;
    px2[y] = 0xFF000000 | ((int)(140 + 90 * k) << 16) | ((int)(200 + 40 * k) << 8) | 255;
  }
  texSky = SDL_CreateTexture(R, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 1, SH);
  SDL_UpdateTexture(texSky, NULL, px2, 4);
  free(px2);
}

static void init_audio(void) {
  SDL_AudioSpec want = { 0 }, have;
  want.freq = 22050; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 1024;
  want.callback = audio_cb;
  adev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
  for (int i = 0; i < S_COUNT; i++) load_sound(i);
  if (adev) SDL_PauseAudioDevice(adev, 0);
}

/* Robot de test : avance, saute devant blocs / trous / escargots, attend les nuages. */
static int bot_hold;
/* une feuille posée au ras du sol au bord du trou : on marche dessus */
static int leaf_at_edge(float x, float y) {
  for (int i = 0; i < nPlats; i++)
    if (plats[i].leaf && !plats[i].falling && x >= plats[i].x - 8 && x <= plats[i].x + PLW && fabsf(plats[i].y - y) < 12) return 1;
  return 0;
}
/* vrai trou (rien jusqu'en bas) ou simple marche vers le bas ? */
static int bot_real_pit(float pd) {
  if (pd > 9000) return 0;
  int c = (int)((px + PW + pd + 8) / TILE), r0 = (int)((py + PH) / TILE);
  for (int r = r0; r < ROWS; r++) if (solid(c, r)) return 0;
  return 1;
}
static Input bot_input(int tallMode) {
  Input in = { 0 }; in.dir = 1;
  if (keyOn && !hasKey) in.dir = -1; /* la clé d'abord, à gauche */
  if (onPlat >= 0 && plats[onPlat].vert) {
    /* ascenseur : rester dessus jusqu'en haut, puis avancer */
    in.dir = plats[onPlat].y <= plats[onPlat].top + 0.5f ? 1 : 0;
  } else if (standing && onPlat < 0 && has_vert() && obstacle_ahead() >= 3) {
    /* au pied d'une tour : sauter quand le nuage est en bas, juste au-dessus */
    /* on avance contre la tour (sous le nuage) et on saute quand il est en bas */
    for (int i = 0; i < nPlats; i++) {
      Plat *pl = &plats[i];
      if (!pl->vert || px + PW < pl->x + 20 || px > pl->x + PLW) continue;
      if (pl->y >= pl->top + pl->range - 0.5f && !bot_hold) { in.jumpPressed = 1; bot_hold = 30; }
    }
  } else if (bossOn && !bossAwake && standing && bossX - (px + PW) < 40 && bossX > px && !bot_hold) {
    in.jumpPressed = 1; bot_hold = 30;
  } else if (standing && onPlat < 0 && in.dir < 0 && solid((int)((px - 20) / TILE), (int)((py + PH - 1) / TILE)) && !bot_hold) {
    in.jumpPressed = 1; bot_hold = 30; /* obstacle à gauche (chemin de la clé) */
  } else if (standing && onPlat < 0 && !bot_hold && (int)((py + PH) / TILE) - 3 >= 0
             && grid[(int)((py + PH) / TILE) - 3][(int)((px + PW / 2) / TILE)] == 'Q') {
    in.jumpPressed = 1; bot_hold = 5;  /* bloc surprise juste au-dessus de la tête */
  } else if (onPlat >= 0 && plats[onPlat].raft) {
    /* radeau : avancer et sauter du bord avant sans s'attarder */
    Plat *pl = &plats[onPlat];
    if (px + PW > pl->x + PLW - 14 && !bot_hold) { in.jumpPressed = 1; bot_hold = 30; }
  } else if (onPlat >= 0 && plats[onPlat].leaf) {
    /* feuille : avancer sans s'arrêter, sauter au bout s'il n'y a rien devant */
    Plat *pl = &plats[onPlat];
    int suite = solid((int)((pl->x + PLW + 4) / TILE), (int)((pl->y + 8) / TILE));
    for (int i = 0; i < nPlats; i++) if (i != onPlat && fabsf(plats[i].x - (pl->x + PLW)) < 8 && fabsf(plats[i].y - pl->y) < 8) suite = 1;
    if (!suite && px + PW > pl->x + PLW - 14 && !bot_hold) { in.jumpPressed = 1; bot_hold = 30; }
  } else if (onPlat >= 0) {
    Plat *pl = &plats[onPlat];
    int rr = (int)((pl->y + 1) / TILE);
    in.dir = solid((int)((pl->x + PLW + 6) / TILE), rr) ? 1 : 0;
    if (in.dir == 0 && px + PW < pl->x + PLW - 10) in.dir = 1; /* se placer vers l'avant du nuage */
  } else if (standing) {
    float pd = pit_dist();
    int nuageIci = 0; /* un nuage ou une étoile filante passe-t-il devant CE trou ? */
    for (int i = 0; i < nPlats; i++) {
      Plat *q = &plats[i];
      if (q->vert || q->raft || q->leaf || q->bounce) continue;
      if (q->x0 <= px + PW + pd + 64 && q->x0 + q->range + PLW >= px + PW + pd) nuageIci = 1;
    }
    if (nuageIci && pd < 200) {
      float edge = px + PW + pd;
      int near = 0;
      for (int i = 0; i < nPlats; i++) if (fabsf(plats[i].x - edge) < 6) near = 1;
      if (!near && pd < 24) in.dir = 0;
    } else if (((pd < 14 && bot_real_pit(pd) && !leaf_at_edge(px + PW + pd, py + PH)) || obstacle_dist() < 30 || enemy_dist() < 70 || log_dist() < 60) && !bot_hold) {
      in.jumpPressed = 1; bot_hold = tallMode ? 30 : 5;
    }
  }
  in.jumpHeld = bot_hold > 0; if (bot_hold > 0) bot_hold--;
  return in;
}

#ifdef HOST
/* ---------- mode test PC : partie jouée par un robot + captures ---------- */
static SDL_Surface *surf;
static void shot(const char *name) { render(); SDL_RenderPresent(R); SDL_SaveBMP(surf, name); }

static int bot_level(int n, int tallMode, int *frames) {
  load_level(n); state = ST_PLAY; bot_hold = 0; int f, oups = 0;
  for (f = 0; f < 60 * 120 && state == ST_PLAY; f++) {
    Input in = bot_input(tallMode);
    float before = py;
    update(&in);
    if (py < before - 300) oups++;
    chans[1].s = NULL; /* pas de vraie lecture audio en test */
  }
  *frames = f;
  if (oups) printf("   (chutes : %d)\n", oups);
  return state == ST_WIN;
}

int main(int argc, char **argv) {
  (void)argc; (void)argv;
  SDL_Init(SDL_INIT_AUDIO);
  surf = SDL_CreateRGBSurfaceWithFormat(0, SW, SH, 32, SDL_PIXELFORMAT_ARGB8888);
  R = SDL_CreateSoftwareRenderer(surf);
  SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
  init_gfx(); init_audio();
  for (int i = 0; i < S_COUNT; i++) if (!sounds[i].data) printf("son manquant: %s\n", SNAMES[i]);
  for (int n = 0; n < NLEVELS; n++) for (int r = 0; r < ROWS; r++)
    if (strlen(LEVELS[n][r]) != strlen(LEVELS[n][0])) printf("niveau %d ligne %d : largeur incorrecte\n", n + 1, r);

  if (getenv("TRACE")) { /* TRACE=n : trajet du robot dans le niveau n, pour déboguer */
    int n = atoi(getenv("TRACE")) - 1; load_level(n); state = ST_PLAY; bot_hold = 0;
    for (int f = 0; f < 60 * 20 && state == ST_PLAY; f++) {
      Input in = bot_input(1); update(&in); chans[1].s = NULL;
      if (f % 10 == 0) printf("f=%4d x=%5.0f (col %2d) pieds=%4.0f vy=%5.1f sol=%d plat=%d saut=%d\n", f, px, (int)((px + PW / 2) / TILE), py + PH, pvy, onGround, onPlat, in.jumpPressed);
    }
    return 0;
  }
  /* hauteur de saut : appui bref vs appui long */
  for (int hold = 1; hold <= 2; hold++) {
    load_level(0); state = ST_PLAY;
    for (int f = 0; f < 30; f++) { Input in = { 0 }; update(&in); }
    float y0 = py, ymin = py;
    for (int f = 0; f < 90; f++) {
      Input in = { 0 }; in.jumpPressed = f == 0; in.jumpHeld = hold == 2 ? f < 40 : f < 1;
      update(&in); if (py < ymin) ymin = py;
    }
    printf("saut %s : %.0f px (bloc = %d px)\n", hold == 1 ? "bref" : "long", y0 - ymin, TILE);
  }
  int fr;
  for (int n = 0; n < NLEVELS; n++) {
    int ok = bot_level(n, 1, &fr);
    printf("niveau %d terminé par le robot (saut long) : %s en %.1f s, étoiles %d/%d\n", n + 1, ok ? "oui" : "NON", fr / 60.0, starsGot, starsTotal);
    for (int r = 0; r < ROWS; r++) for (int c = 0; c < LW; c++)
      if (grid[r][c] == '*' || grid[r][c] == 'Q') printf("   étoile manquée : ligne %d, colonne %d\n", r, c);
  }
  int ok = bot_level(1, 0, &fr);
  printf("niveau 2 avec sauts brefs seulement : %s (attendu : NON, il faut rester appuyé)\n", ok ? "oui" : "NON");

  state = ST_TITLE; stateT = 0; shot("shot_titre.bmp");
  { /* parcours des menus comme une enfant : titre, carte, île suivante, porte, retour */
    Input none = { 0 }, a = { 0 }, right = { 0 }, start = { 0 };
    a.jumpPressed = 1; right.dir = 1; start.start = 1;
    state = ST_TITLE; stateT = 0; mapSel = mapFrom = 0;
    for (int f = 0; f < 60; f++) update(&none);
    update(&a); int okMap = state == ST_MAP;
    for (int f = 0; f < 30; f++) update(&none);
    update(&right); update(&none); int okIle = mapSel == 1;
    for (int f = 0; f < 30; f++) update(&none);
    update(&a); int okPortes = state == ST_MENU && menuSel / 6 == 1;
    for (int f = 0; f < 30; f++) update(&none);
    update(&start); int okRetour = state == ST_MAP;
    chans[1].s = NULL;
    printf("parcours carte : %s\n", okMap && okIle && okPortes && okRetour ? "ok" : "ECHEC");
  }
  { /* rester sur un radeau : il coule, la princesse repart juste avant l'eau */
    load_level(14); state = ST_PLAY; Input none = { 0 };
    px = plats[0].x + 40; py = plats[0].y - PH - 2;
    int surRadeau = 0, retour = 0;
    for (int f = 0; f < 400; f++) {
      float before = py; update(&none); chans[1].s = NULL;
      if (onPlat == 0) surRadeau = 1;
      if (py < before - 200) retour = 1;
    }
    printf("radeau qui coule : %s\n", surRadeau && retour ? "ok" : "ECHEC");
  }
  { /* immobile devant les troncs : l'un d'eux la heurte (petit recul, jamais de fin) */
    load_level(19); state = ST_PLAY; Input none = { 0 }; int touche = 0;
    px = 24 * TILE; checkX = px; /* sur le trajet des troncs */
    for (int f = 0; f < 60 * 15; f++) { update(&none); chans[1].s = NULL; if (invul > 0) touche = 1; }
    printf("tronc qui roule : %s\n", touche && state == ST_PLAY ? "ok" : "ECHEC");
  }
  { /* rester sur une feuille : elle tombe, la princesse repart avant le trou */
    load_level(20); state = ST_PLAY; Input none = { 0 };
    px = plats[0].x + 40; py = plats[0].y - PH - 2;
    int dessus = 0, retour = 0;
    for (int f = 0; f < 300; f++) {
      float before = py; update(&none); chans[1].s = NULL;
      if (onPlat == 0) dessus = 1;
      if (py < before - 200) retour = 1;
    }
    printf("feuille qui tombe : %s\n", dessus && retour ? "ok" : "ECHEC");
  }
  { /* sur la glace, lâcher la flèche : elle glisse encore un bon moment */
    load_level(25); state = ST_PLAY; Input right = { 0 }, none = { 0 }; right.dir = 1;
    px = 9 * TILE; for (int f = 0; f < 60; f++) { update(&right); chans[1].s = NULL; }
    float x0 = px; for (int f = 0; f < 30; f++) { update(&none); chans[1].s = NULL; }
    printf("glace qui glisse : %s (%.0f px)\n", onIce && px - x0 > 60 ? "ok" : "ECHEC", px - x0);
  }
  memset(done, 0, sizeof done); done[0] = done[1] = 1; for (int i = 6; i < 12; i++) done[i] = 1;
  state = ST_MAP; mapSel = mapFrom = 1; mapHopT = 1; shot("shot_carte.bmp");
  state = ST_MENU; mapSel = 0; menuSel = 2; shot("shot_menu.bmp");
  state = ST_MENU; mapSel = 1; menuSel = 8; shot("shot_menu2.bmp");
  state = ST_MENU; mapSel = 2; menuSel = 14; shot("shot_menu3.bmp");
  state = ST_MENU; mapSel = 3; menuSel = 19; shot("shot_menu4.bmp");
  state = ST_MENU; mapSel = 4; menuSel = 25; shot("shot_menu5.bmp");
  state = ST_MENU; mapSel = 5; menuSel = 31; shot("shot_menu6.bmp");
  for (int n = 0; n < NLEVELS; n++) {
    load_level(n); state = ST_PLAY; bot_hold = 0;
    static const int target[36] = { 400, 1700, 1150, 1180, 1150, 1280, 1350, 1420, 1250, 300, 820, 1980,
                                    700, 700, 960, 900, 1700, 1000,
                                    700, 1500, 850, 1000, 1800, 2000,
                                    700, 1000, 1500, 1350, 1100, 1650,
                                    1050, 780, 780, 1050, 1500, 1250 };
    for (int f = 0; f < 6000 && (px < target[n] || (keyOn && !hasKey)) && state == ST_PLAY; f++) {
      Input in = bot_input(1); update(&in); chans[1].s = NULL;
    }
    char nm[32]; snprintf(nm, sizeof nm, "shot_niveau%d.bmp", n + 1); shot(nm);
  }
  bot_level(0, 1, &fr); for (int f = 0; f < 50; f++) { Input in = { 0 }; update(&in); } shot("shot_victoire.bmp");
  return 0;
}
#else
/* ---------------------------- Vita -------------------------------- */
int main(int argc, char **argv) {
  (void)argc; (void)argv;
  /* Fréquences maximales (333 MHz par défaut pour le processeur). */
  scePowerSetArmClockFrequency(444);
  scePowerSetBusClockFrequency(222);
  scePowerSetGpuClockFrequency(222);
  scePowerSetGpuXbarClockFrequency(166);
  mkdir("ux0:data/princesse", 0777);
  SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
  /* Le SDL2 de VitaSDK embarque aussi un rendu opengles2 (vitaGL) qui passe
     avant GXM et exige libshacccg.suprx : on impose le rendu natif. */
  SDL_SetHint(SDL_HINT_RENDER_DRIVER, "VITA gxm");
  /* Imposer un pilote désactive le regroupement des appels de dessin (chaque
     appel part seul : 33 à 98 ms par image mesurés sur console) : on le rétablit. */
  SDL_SetHint(SDL_HINT_RENDER_BATCHING, "1");
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK);
  SDL_Window *win = SDL_CreateWindow("Princesse", 0, 0, SW, SH, 0);
  R = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
  SDL_Joystick *joy = SDL_JoystickOpen(0);
  init_gfx(); init_audio(); load_progress();
  /* Mode robot (essais à distance) : le fichier robot.txt contient « premier
     dernier » (numéros de niveau) ; il est effacé aussitôt, le lancement
     suivant redevient normal. Résultats dans robot_log.txt. */
  int robotOn = 0, robotLv = 0, robotTo = 0, robotWin = 0;
  int mesure = file_exists("ux0:data/princesse/mesure.txt"); /* perf.txt chaque seconde */
  float robotT = 0, robotFpsMin = 999;
  FILE *rf = fopen("ux0:data/princesse/robot.txt", "r");
  if (rf) {
    int a = 1, b = NLEVELS;
    if (fscanf(rf, "%d %d", &a, &b) < 1) a = 1;
    fclose(rf); remove("ux0:data/princesse/robot.txt");
    if (a < 1) a = 1; if (b > NLEVELS) b = NLEVELS; if (b < a) b = a;
    robotOn = 1; robotLv = a - 1; robotTo = b - 1; noSave = 1; memcpy(doneSave, done, sizeof done);
    FILE *lf = fopen("ux0:data/princesse/robot_log.txt", "w"); if (lf) fclose(lf);
  }
  say(S_BONJOUR);
  play(0, S_MUSIQUE, 1, 0.5f);
  SDL_TouchID front = SDL_GetTouchDevice(0);
  int prevJump = 0, prevStart = 0, prevSelect = 0, showFps = 0, frames = 0;
  float fps = 0;
  /* La logique avance par pas fixes de 1/60 s selon le temps réel : une image
     en retard ne ralentit plus le jeu. Les appuis (saut, start, toucher) sont
     gardés jusqu'au pas suivant pour n'en perdre aucun. */
  const Uint64 freq = SDL_GetPerformanceFrequency();
  Uint64 prev = SDL_GetPerformanceCounter(), fpsT0 = prev;
  double acc = 0;
  double tUpd = 0, tRen = 0, tPre = 0; /* ms cumulées sur la seconde */
  Input pend = { 0 };
  for (;;) {
    Input in = { 0 };
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT) goto out;
      /* seul l'écran avant compte : le pavé arrière est souvent touché par les petites mains */
      if (e.type == SDL_FINGERDOWN && e.tfinger.touchId == front) { in.touched = 1; in.tx = e.tfinger.x; in.ty = e.tfinger.y; }
    }
    if (joy) {
      /* Vita : 0 triangle, 1 rond, 2 croix, 3 carré, 4 L, 5 R, 6 bas, 7 gauche, 8 haut, 9 droite, 10 select, 11 start */
      int left = SDL_JoystickGetButton(joy, 7) || SDL_JoystickGetAxis(joy, 0) < -12000;
      int right = SDL_JoystickGetButton(joy, 9) || SDL_JoystickGetAxis(joy, 0) > 12000;
      in.dir = right - left;
      int j = 0;
      for (int b = 0; b <= 5; b++) j |= SDL_JoystickGetButton(joy, b);
      in.jumpHeld = j; in.jumpPressed = j && !prevJump; prevJump = j;
      int st = SDL_JoystickGetButton(joy, 11);
      in.start = st && !prevStart; prevStart = st;
      int sel = SDL_JoystickGetButton(joy, 10);
      if (sel && !prevSelect) showFps = !showFps;
      prevSelect = sel;
    }
    pend.dir = in.dir; pend.jumpHeld = in.jumpHeld;
    pend.jumpPressed |= in.jumpPressed; pend.start |= in.start;
    if (in.touched) { pend.touched = 1; pend.tx = in.tx; pend.ty = in.ty; }
    Uint64 now = SDL_GetPerformanceCounter();
    acc += (double)(now - prev) / freq; prev = now;
    if (acc > 0.1) acc = 0.1; /* après une longue pause : pas de rattrapage */
    Uint64 m0 = SDL_GetPerformanceCounter();
    if (robotOn) {
      if (state != ST_PLAY && state != ST_WIN) {
        load_level(robotLv); mapSel = robotLv / 6; state = ST_PLAY; stateT = 0; say(debut_voice(robotLv));
        robotT = 0; robotWin = 0; robotFpsMin = 999; bot_hold = 0;
      }
      int fini = state == ST_WIN || robotT > 120;
      if (fini && !robotWin) {
        robotWin = 1;
        FILE *lf = fopen("ux0:data/princesse/robot_log.txt", "a");
        if (lf) {
          fprintf(lf, "niveau %d : %s en %.1f s, étoiles %d/%d, images/s min %.0f\n", robotLv + 1,
                  state == ST_WIN ? "oui" : "NON", robotT, starsGot, starsTotal, robotFpsMin);
          fclose(lf);
        }
      }
      if (robotWin && (state != ST_WIN || stateT > 2.5f)) {
        if (++robotLv > robotTo) { /* fin : la progression de l'enfant revient telle quelle */
          robotOn = 0; noSave = 0; memcpy(done, doneSave, sizeof done); state = ST_MAP; stateT = 0; mapHopT = 1;
        }
        else state = ST_MENU; /* le niveau suivant démarre au tour d'après */
      }
    }
    while (acc >= 1 / 60.0) {
      if (robotOn && state == ST_PLAY) { Input bi = bot_input(1); update(&bi); robotT += 1 / 60.0f; }
      else update(&pend);
      pend.jumpPressed = pend.start = pend.touched = 0;
      acc -= 1 / 60.0;
    }
    Uint64 m1 = SDL_GetPerformanceCounter();
    render();
    Uint64 m2 = SDL_GetPerformanceCounter();
    tUpd += (m1 - m0) * 1000.0 / freq; tRen += (m2 - m1) * 1000.0 / freq;
    frames++;
    if (now - fpsT0 >= freq) {
      fps = frames * (float)freq / (now - fpsT0);
      if (robotOn && state == ST_PLAY && robotT > 1.5f && fps < robotFpsMin) robotFpsMin = fps;
      int nf = frames ? frames : 1; frames = 0; fpsT0 = now;
      /* Mesure lisible à distance (FTP, tools/deployer-vita.sh) : une ligne
         par seconde, les 120 dernières secondes. */
      static char hist[120][112]; static int nh;
      static double tFichier; /* durée de la dernière écriture de ce fichier */
      snprintf(hist[nh % 120], sizeof hist[0], "%u fps=%.1f update=%.2fms render=%.2fms present=%.2fms state=%d level=%d fichier=%.0fms\n",
               (unsigned)(SDL_GetTicks() / 1000), fps, tUpd / nf, tRen / nf, tPre / nf, state, level + 1, tFichier);
      tUpd = tRen = tPre = 0;
      nh++;
      Uint64 f0 = SDL_GetPerformanceCounter();
      /* écrire sur la carte mémoire coûte ~20 ms : seulement pour les essais */
      FILE *pf = mesure ? fopen("ux0:data/princesse/perf.txt", "w") : NULL;
      if (pf) {
        for (int i = nh > 120 ? nh - 120 : 0; i < nh; i++) fputs(hist[i % 120], pf);
        fclose(pf);
      }
      tFichier = (SDL_GetPerformanceCounter() - f0) * 1000.0 / freq;
    }
    if (showFps) { /* Select : barre d'images par seconde, 60 = 240 px */
      col(0, 0, 0); rect(SW - 252, 8, 244, 14);
      if (fps >= 55) col(60, 200, 60); else if (fps >= 30) col(240, 170, 40); else col(220, 50, 50);
      rect(SW - 250, 10, fps * 4, 10);
    }
    Uint64 m3 = SDL_GetPerformanceCounter();
    SDL_RenderPresent(R);
    tPre += (SDL_GetPerformanceCounter() - m3) * 1000.0 / freq;
  }
out:
  SDL_Quit();
  return 0;
}
#endif
