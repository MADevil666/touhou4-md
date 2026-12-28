// MDT4 - adaptation Megadrive de Touhou 4 (Lotus Land Story), sur le moteur de MDT5 (SGDK 2.11). Pour l'instant : niveau 1, Reimu tir A
// Le script du niveau, les ennemis, les mini-boss et les boss suivent la logique d'origine en unites PC-98
// (1/16 de pixel, terrain 384x368) ; seul l'affichage et les boulettes sont convertis, a l'echelle 7/12.
#include <genesis.h>
#include "bullets.h"
#include "gfx_data.h"
#include "music.h"
#include "lang.h"

#define VR_A    0xC000
#define VR_WIN  0xD000
#define VR_B    0xE000
#define VR_B2   0xA000                          // plan B des bombes (tuiles 1280-1343)
#define PF      224                 // zone de jeu 224x224, HUD a droite
#define sgn(v) (((v) > 0) - ((v) < 0))
#define TA(pal,t) (((pal) << 13) | (t))
#define SZ(w,h) ((((w) - 1) << 2) | ((h) - 1))
enum { GREEN, RED, BLUE, PALE };
enum { SMALL, ROUND, RING, JAUNE };              // petite, pleine, cerclee, petite jaune
#define SILH(hurt) ((hurt) ? 0x2000 : 0)         // de la palette 2 a la 3, toute blanche : silhouette d'une cible touchee
// boulettes orientees (kunai, traits, dards) : sprites 8x8 ; type = 0x8000 | famille << 7 | direction << 2, position dans dir_tab
#define NDIRK 2                                  // familles de kunais utilisees : D_BLUE et D_YELLOW
enum { D_BLUE, D_YELLOW, D_LIBRE1, D_LIBRE2, LASER, UNSEEN = 8, CROSS, STAR5 };         // LASER + palette : troncon de laser
#define DIRK(k) (0x8000 | ((k) << 7))
#define KIND(shape,pal) ((((shape) << 2) | (pal)) << 10)   // offset (octets) dans bullet_tab
#define SP(p) ((s16)((p) * 16))                           // pixels PC-98 -> unites PC-98
// multiplication 16x16 -> 32 en une instruction : GCC appelait sinon __mulsi3 (32 bits), bien plus lent
static inline s32 mul16(s16 a, s16 b) { s32 q = a; __asm__("muls.w %1,%0" : "+d"(q) : "dmi"(b) : "cc"); return q; }
#define PX(v) ((s16)(mul16(v, 2389) >> 16))            // unites PC-98 -> pixels MD (x7/192)
#define T106(v) ((s16)(mul16(v, 597) >> 8))            // unites PC-98 -> 10.6 MD (x7/3)

#define BTN_SHOT BUTTON_B                       // commandes : tir et valider
#define BTN_SLOW BUTTON_A                       // deplacement lent, dialogues acceleres, revenir
#define BTN_BOMB BUTTON_C                       // bombe, revenir
#define BTN_OK   (BUTTON_START | BTN_SHOT)
#define BTN_NO   (BTN_SLOW | BTN_BOMB)
typedef struct Shot { u16 x, y; s16 vx, vy; u16 attr; u8 dmg, type, age, ang; u16 pad; struct Shot* next; } Shot;    // 10.6, position + 4 px ; type : voir gen/shots.py ; y = 0x8000 : consomme (disposition connue de shots.s)
void shots_move(Shot* s, Shot** row, u16* count);
u32 hits_draw(void* h, u32 n, VDPSprite* sat, u32 index); void shapes_draw(const void* s, u32 n, u16* map, u32 base); u32 shots_draw(Shot* s, u32 n, VDPSprite* sat, u32 index, u32 cel, u32 stride);
typedef struct { s16 x, y, vx, vy; u8 type, on; } Item;       // 1/16 px PC-98 ; on = 2 : attire vers le joueur
enum { I_POWER, I_POINT, I_DREAM, I_BIGPOWER, I_BOMB, I_1UP, I_FULLPOWER };      // memes numeros que TH04
enum { REIMU, MARISA };
typedef struct {            // modele de tir PC-98
    u8 spawn, group, angle, speed, pat, count, delta; s16 ox, oy;
} Tmpl;
typedef struct {            // ennemi, unites PC-98
    u8 on, age, script, frame, loop, angle, dangle, speed, pat, cels, cframes, clip, item, sub, left, damageable, kills, autofire, afcur, afint, special, cel, celF, run;
    s16 mx, my; u16 ip; s16 x, y, vx, vy, hp; u16 score; Tmpl t; const u8* base; u8 dur, len; s8 ax, ay;      // base : debut de son script ; run, dur, len, ax, ay : instruction en cours, voir enemies.s, qui connait cette disposition
} Enemy;

#define NE 32
#define NS 68
#define NI 40
#define NY 240                      // boulettes "jeunes", en deceleration
static u16 maxB = MAX_BULLETS;                   // limite de MDT5. Hard et Lunatic : 240 en tout, pour rester jouable
Bullet bullets[MAX_BULLETS + 1], young[NY + 1];
typedef struct { s16 vx, vy, dx, dy; u8 t, turn, a, speed; s8 step; } Young;   // turn : 1 = s'arrete puis repart dans la direction a, a la vitesse speed ; 5 = pareil, vers le joueur ; 3 = accelere ; 2 = rebondit une fois (cotes, haut) ; 7 et 9 = deux virages de +90 ou -90 degres
Young yg[NY]; u16 ny;
static u16 mapbuf[2][2 + 30 * 32 + 2] __attribute__((aligned(4))); static u16* mapP = mapbuf[0];      // deux cartes et deux listes de sprites : voir endPlay
static VDPSprite spBuf2[SAT_MAX_SIZE + 16]; static VDPSprite* spBuf = vdpSpriteCache;
static void hard(void);
enum { P_LOAD = 1, P_SHOW, P_BACK, P_END, P_DONE };
static u8 pic, picStep, toneLock; static u16 pubB = VR_B, bbN; static const u32* bbT;       // illustration de bombe ; tuiles du decor de boss en cours, a rendre ensuite
static void picOff(void);
#define MAPROW0 (mapP + 2)                    // ligne de garde ; lignes visibles 1..28
BulletCtx ctx;
static Enemy en[NE]; static Shot shots[NS]; static Item items[NI];
static u16 enHi, itHi;                    // rien de vivant a partir de cet indice : evite de parcourir des tableaux vides
u16 lives;
static u16 lastV;
static s16 px, py; static u16 bombs, bombT, graze, frame, shotPhase;
vu16 startStage;                                 // niveau de depart, choisi au menu
u16 inv, power, stageT, testJump;               // testJump : ecrit par le script de test (1 = mini-boss, 2 = boss)
#define POWER_MAX 128
#define BOMB_T 226                              // bombe : duree, fin de l'attraction des objets, invincibilite, effacement (identiques pour les deux personnages)
#define BOMB_PULL 176
#define BOMB_INV 255
#define BOMB_CLEAR 192
u16 chr, shotType, dream, points, extN; static u16 points0, graze0;          // compteurs au debut du niveau
static u8 demoN; static u16 others, over, quitG, flash, kills, moveCel; u16 triche;      // triche : invincible (haut haut bas bas gauche droite gauche droite au menu principal)
static u32 score; static u16 joy, joyOld;
#define CONTINUES 3
#define EXTRA 6                                 // niveau Extra : partie a part, sans continue
u16 contN;                                      // continues utilises (dernier chiffre du score, comme dans TH05)
static struct { u16 miss, bombs, gone, killed, spawned, got, pts, ptsMax; u32 frames, slow, best, stage[N_STAGES]; u16 std; } res;      // statistiques pour le bilan final
volatile u16 dbg[9];                            // charge, boulettes, sprites, conflits, image, images perdues, -, phase

// ------------------------------------------------------------------ outils
static VDPSprite* sp; static u16 spi;
static inline void spr(s16 x, s16 y, u16 size, u16 attr) {
    if (spi >= 80) return;
    if (y <= -48 || y >= 224 || x <= -32 || x >= PF + 8) return;
    spi++; sp->y = y + 128; ((u16*)sp)[1] = (size << 8) | spi; sp->attribut = attr; sp->x = x + 128; sp++;
}
// Bruitages d'origine : un seul a la fois, memes priorites et durees de priorite que TH05 (numeros de MIKO.EFC)
enum { SE_SHOT = 1, SE_MISS, SE_KILL, SE_HIT, SE_LASER, SE_LASER_ON, SE_EXTEND, SE_CHARGE, SE_PULSE, SE_CLANK, SE_ITEM, SE_BIG, SE_BOMB, SE_BLAST = 15 };
static const u8 sePrio[17] = {0, 0, 32, 16, 2, 18, 18, 64, 16, 17, 2, 18, 32, 32, 32, 32, 0}, seLen[17] = {0, 0, 36, 16, 4, 16, 8, 48, 80, 17, 4, 11, 80, 80, 80, 32, 0};
#define W(n) {sfx_se##n, sizeof(sfx_se##n)}
static const struct { const u8* s; u32 len; } seTab[16] = {{0, 0}, W(01), W(02), W(03), W(04), W(05), W(06), W(07), W(08), W(09), W(10), W(11), W(12), W(13), {0, 0}, W(15)};
#undef W
static u8 optSlow, slowOn;                      // Slow Mode de TH05 : option du menu, et son effet dans la partie en cours (jamais pendant l'Extra)
static u8 seCur, seF, optSe = 1, optMus = 1, optLives = 3, optBombs = 2; static bool ex6; u16 optRank = 1;            // reglages du menu
extern vu16 VBlankProcess; bool XGM2_doVBlankFadeProcess(void);
static void mForce(const u8* m) { hard(); VBlankProcess &= ~PROCESS_XGM2_FADE_TASK;      /* un fondu encore en cours couperait ce morceau */ XGM2_load(musiques + musPack[m[0]]); XGM2_playTrack(m[1]); }      // m : case de musTab
static void mPlay(const u8* m) { if (optMus) mForce(m); }
u16 seCount[16];                                // nombre de lectures, pour les tests
static void se(u8 n) {
    if (n > 15 || !seTab[n].s || !optSe) return;
    if (!seCur) seCur = n; else if (sePrio[seCur] <= sePrio[n]) { seCur = n; seF = 0; }
}
static void seUpdate(void) {                    // une fois par image
    if (!seCur) return;
    if (!seF) { XGM2_playPCMEx(seTab[seCur].s, seTab[seCur].len, SOUND_PCM_CH3, 15, FALSE, FALSE); seCount[seCur]++; }
    if (seLen[seCur] < ++seF) { seF = 0; seCur = 0; }
}
static void seForce(u8 n) { seCur = 0; seF = 0; se(n); seUpdate(); }
static const u8 atn[33] = {0,1,3,4,5,6,8,9,10,11,12,13,15,16,17,18,19,20,21,22,23,24,25,25,26,27,28,29,29,30,31,31,32};
static u8 angleTo(s16 dx, s16 dy) {
    u16 ax = abs(dx), ay = abs(dy); u8 a;
    if (!(ax | ay)) return 64;
    if (ax >= ay) a = atn[divu((u32)ay << 5, ax)]; else a = 64 - atn[divu((u32)ax << 5, ay)];
    if (dx < 0) a = 128 - a;
    if (dy < 0) a = -a;
    return a;
}
static u8 aim(s16 x, s16 y) { return angleTo((px << 6) - x, (py << 6) - y); }
#define RGB1(v) (((v) * 7 + 127) / 255)
#define PC(r, g, b) ((RGB1(b) << 9) | (RGB1(g) << 5) | (RGB1(r) << 1))      // couleur PC-98 (0 a 255) -> Megadrive
static u8 rnd(void) { return random() >> 3; }

// ------------------------------------------------------------------ boulettes (formes, nuages, listes)
extern volatile u16 stageN;
static u16 pellet = KIND(SMALL, BLUE);            // petites boulettes
static inline u16 dirKind(u16 kind, u8 a) { return (kind & 0x8400) == 0x8000 ? (kind & 0xFF80) | (((u8)(a + 3) >> 3) << 2) : kind; }      // choisit l'image selon l'angle, comme bullet_patnum_for_angle() ; croix et etoile (bit 10) n'ont pas d'orientation
static u16 kindOf(u8 p) {                       // numero d'image de TH04 -> forme et couleur
    if (p >= 76) return p < 92 ? DIRK(D_BLUE) : DIRK(D_YELLOW);
    static const u16 K[11] = {KIND(RING, PALE), KIND(RING, RED), KIND(RING, GREEN), KIND(RING, BLUE), DIRK(STAR5), KIND(ROUND, BLUE), KIND(JAUNE, RED), DIRK(CROSS), KIND(SMALL, PALE), KIND(ROUND, PALE), KIND(ROUND, PALE)};      // 62 : le coeur au centre ne tiendrait pas dans 8 pixels
    return p < 52 || p > 62 ? KIND(RING, PALE) : K[p - 52];
}
// Nuages d'apparition de TH05 (spawn 2 ou 0x12 : vers l'avant ; 3 ou 0x13 : en arriere). Les boulettes sont calculees au tir mais attendent 17 images, sans collision ni frolement ; elles arrivent
// avancees de 6 pas (un pas entier puis 15 tiers) ou reculees de 3 (8 en arriere). Un seul nuage dessine par tir au lieu d'un par boulette. Tout attend le meme temps : deux files tournantes suffisent
#define NF 200
#define NCG 40
typedef struct { Bullet b; u16 k; Young q; } Fog;        // k : 0 vitesse fixe, 1 ralentit au depart, 2 mouvement special
typedef struct { u8 age, n, col, hide; s16 x, y, dx, dy; } Cloud;      // col : 0 petite boulette, 1 bleu, 2 rouge ; 10.6
static Fog fog[NF]; static u16 fogR, fogW, fogN; static Cloud cg[NCG]; static u16 cgR, cgN; static Cloud* fogG; static s16 fogAdv;
#define NBUL (ctx.count + ny + fogN)
// Boulettes effacees (bombe, changement de phase) : comme TH05, elles continuent sur leur lancee et se dissolvent en 16 images. Elles restent dans leur tableau, libre tant que clearT dure ; dessin dans le plan A, au pas de 8 pixels
static u16 clearT; static u16 decN, decT; static u8 zapOn; static void zapNums(void);
static __attribute__((noinline)) void decStart(void) {
    decN = ctx.count; decT = 16; zapOn = 0;
    for (u16 i = 0; i < ny && decN < MAX_BULLETS; i++) bullets[decN++] = young[i];
    for (u16 i = fogR, n = fogN; n-- && decN < MAX_BULLETS;) { bullets[decN++] = fog[i].b; if (++i == NF) i = 0; }
}
static void decDraw(void) {
    if (!decN) return;
    if (!decT || !clearT) { decN = 0; return; }
    u16 c = (16 - decT--) >> 2; const u16 a0 = 0x8000 | TA(2, T_DECAY + c), a1 = 0x8000 | TA(1, T_DECAY + 4 + c), pl = pellet; u16* const m0 = MAPROW0 + 32;
    for (Bullet *b = bullets, *e = bullets + decN; b < e; b++) {
        u16 x = b->x += b->vx, y = b->y += b->vy; x -= FX(4); y -= FX(4); if (x >= FX(224) || y >= FX(224)) continue;
        u16* m = m0 + ((y >> 4) & 0x3E0) + (x >> 9); if (!*m) *m = b->tab == pl ? a0 : a1;
    }
    if (!decT && zapOn) zapNums();
}
// Cercles fins de TH05 (circles_add_growing, circles_add_shrinking) : 17 images, rayon de 4 a 132 pixels PC-98 ; en pointilles dans le plan A, sans sprite. Une tuile, retournee, donne un pas de 4 pixels
// Trait plein (gen/th04.py) quand la place des fonds de boss le permet, sinon pointilles
#define NCI 12
#define T_CDOT 10                                // point de 2 pixels, tuile systeme inutilisee ; couleur 7 : bleu pale (9) en palette 1, blanc en palette 3
#define T_CDOTS 2008                             // les memes, autres couleurs : 14, 13, 2, 3, 8, 9, 12
#define T_GDOTS 1994                             // points pleins de 5 pixels : couleurs 13, 7, 12 ; puis "x2" ; places libres apres T_ICONS
#define T_X2 1997
#define T_ARC (T_BOSSBG + 364)                   // deux places de 20 tuiles, au bout de celle des fonds de boss
static const u8 dotC[16] = {0, 0, 2, 3, 0, 0, 0x81, 0x80, 0x41, 7, 4, 5, 0x45, 0, 6, 0xC7};      // couleur PC-98 -> tuile (7 = T_CDOT, sinon T_CDOTS + n) et palette (0x40 : 2, 0xC0 : 3, sinon 1)
static u16 dotAt(u8 c) { const u8 v = dotC[c], t = v & 15; return 0x8000 | ((v & 0xC0) == 0xC0 ? 0x6000 : (v & 0xC0) == 0x40 ? 0x4000 : 0x2000) | (t == 7 ? T_CDOT : T_CDOTS + t); }
static void dotTiles(void);
static struct { u8 t, grow; u16 at; s16 x, y; } circ[NCI]; static s8 cPt[17][10][2];
static __attribute__((noinline)) void circAdd(s16 X, s16 Y, bool grow, u8 pal) { for (u16 i = 0; i < NCI; i++) if (!circ[i].t) { circ[i].t = 17; circ[i].grow = grow; circ[i].at = 0x8000 | TA(pal == 3 ? 3 : 1, 0); circ[i].x = PX(X); circ[i].y = PX(Y); return; } }
extern const u16 cx_tab[224], cy_tab[224];       // voir bullets.s
static inline void cDotAt(u8* m0, u16 x, u16 y, u16 at) { if (x < 224 && y < 224) { u16 v = cx_tab[x] | cy_tab[y], *m = (u16*)(m0 + (s16)(v & 0x7FE)); if (!*m) *m = at | (v & 0x1800); } }
#define DOT4(X, Y, a, b) { cDotAt(m0, (X) + (a), (Y) + (b), at); cDotAt(m0, (X) - (b), (Y) + (a), at); cDotAt(m0, (X) - (a), (Y) - (b), at); cDotAt(m0, (X) + (b), (Y) - (a), at); }      // les quatre points d'un quart de tour a l'autre
static void arcCell(s16 c, s16 r, u16 at) { if ((u16)c < 28 && (u16)r < 28) { u16* m = MAPROW0 + 32 + (r << 5) + c; if (!*m) *m = at; } }
static NO_INLINE void circDraw(void) {
    u8* const m0 = (u8*)(MAPROW0 + 32); u8 wk[2] = {255, 255}; const bool plein = !pic && bbN <= 364;
    for (u16 i = 0; i < NCI; i++) if (circ[i].t) {
        u16 k = --circ[i].t; if (circ[i].grow) k = 16 - k;
        const s16 X = circ[i].x, Y = circ[i].y; const u16 w = !plein ? 2 : wk[0] == k || wk[0] == 255 ? 0 : wk[1] == k || wk[1] == 255 ? 1 : 2;
        if (w < 2) {
            const u16 o = arc_off[k], n = arc_off[k + 1] - o, t = T_ARC + w * 20; if (wk[w] == 255) { wk[w] = k; DMA_queueDma(DMA_VRAM, (void*)(arc_tiles + o * 8), t * 32, n * 16, 2); }
            const s16 cx = (X + 4) >> 3, cy = (Y + 4) >> 3; const u8* c = arc_cell + o * 2; u16 a = circ[i].at | t;
            for (u16 j = n; j--; c += 2, a++) { const s16 x = c[0], y = c[1]; arcCell(cx + x, cy + y, a); arcCell(cx - 1 - x, cy + y, a | 0x800); arcCell(cx + x, cy - 1 - y, a | 0x1000); arcCell(cx - 1 - x, cy - 1 - y, a | 0x1800); }
            continue;
        }
        const s8* p = cPt[k][0]; const u16 at = circ[i].at | T_CDOT;
        for (u16 n = 2 + (k >> 1); n--; p += 2) {
            s16 a = p[0], b = p[1];
            DOT4(X, Y, a, b)
        }
    }
}
static void fogClear(void) { fogR = fogW = fogN = cgR = cgN = 0; fogG = NULL; }
static u8 cloudCol(u16 kind) { if (kind == pellet) return 0; if (kind & 0x8000) return ((kind >> 7) & 15) == D_BLUE ? 1 : 2; const u16 c = (kind >> 9) & 3; return c == GREEN || c == BLUE ? 1 : 2; }      // bleu : 54, 55, 57 et traits bleus ; rouge : tout le reste
static void fogOpen(s16 x, s16 y, u8 sp, u16 kind) {     // sp : 2 ou 3 ; file pleine : tir immediat
    fogG = NULL; decN = 0; if (cgN >= NCG) return;
    u16 w = cgR + cgN; if (w >= NCG) w -= NCG;
    fogG = &cg[w]; *fogG = (Cloud){0, 0, cloudCol(kind), 0, x, y, 0, 0}; fogAdv = sp == 3 ? -3 : 6;
}
static void fogDir(u8 a, u16 speed) {            // tir dans une seule direction : le nuage avance avec lui
    s16 k = mulu(speed, 597) >> 8, vx = mul16(sin_tab[a + 64], k) >> 8, vy = mul16(sin_tab[a], k) >> 8;
    if (fogAdv < 0) { fogG->x -= vx * 8; fogG->y -= vy * 8; } else { fogG->x += vx; fogG->y += vy; }
    fogG->dx = mul16(vx, 85) >> 8; fogG->dy = mul16(vy, 85) >> 8;
}
static void fogClose(void) {
    Cloud* g = fogG; if (!g) return;
    fogG = NULL; if (!g->n) return;
    if (!(g->dx | g->dy)) for (u16 i = cgR, n = cgN; n--;) { Cloud* c = &cg[i]; if (++i == NCG) i = 0; if (!(c->dx | c->dy) && (g->col || !c->col) && (u16)(c->x - g->x + 128) < 256 && (u16)(c->y - g->y + 128) < 256) c->hide = 1; }      // cache par le nouveau, plus grand
    cgN++;
}
static void fogOut(Cloud* c) {                   // fin du nuage : ses boulettes rejoignent les listes
    for (u16 n = c->n; n--;) {
        const Fog* f = &fog[fogR]; if (++fogR == NF) fogR = 0; fogN--;
        if (f->k && ny < NY) { young[ny] = f->b; yg[ny++] = f->q; continue; }
        if (f->k && (f->q.turn & 1)) continue;
        Bullet* b = &bullets[ctx.count++]; *b = f->b; if (f->k && !f->q.turn) { b->vx = f->q.vx; b->vy = f->q.vy; }
    }
    if (++cgR == NCG) cgR = 0; cgN--;
}
static void fogUpdate(void) {
    for (u16 i = cgR, n = cgN; n--;) { Cloud* c = &cg[i]; if (++i == NCG) i = 0; if (c->age++) { c->x += c->dx; c->y += c->dy; } }
    while (cgN && cg[cgR].age >= 18) fogOut(&cg[cgR]);
}
static void fogFlush(void) { while (cgN) fogOut(&cg[cgR]); }
static void fogDraw(void) {
    static const u8 T[4] = {0, 9, 13, 17}; u16 i = cgR + cgN, m = 0; if (i >= NCG) i -= NCG;      // du plus recent au plus ancien : les grands devant
    for (u16 n = cgN; n-- && m < 16;) {
        if (!i) i = NCG; const Cloud* c = &cg[--i]; if (c->hide || c->age < 2) continue;
        u16 f = (c->age - 2) >> 2; s16 x = (c->x >> 6) - 4, y = (c->y >> 6) - 4; m++;
        if (!c->col && f) spr(x - 4, y - 4, SZ(1, 1), TA(2, T_CLOUD + 20 + f));
        else if (c->col && !f) spr(x - 12, y - 12, SZ(3, 3), TA(3 - c->col, T_CLOUD));
        else spr(x - 8, y - 8, SZ(2, 2), TA(c->col == 2 ? 1 : 2, T_CLOUD + (c->col ? T[f] : 17)));
    }
}
struct { s16 x, y; } v72[256];             // vitesse de depart (72) des boulettes qui ralentissent, par angle : deux multiplications de moins
typedef struct { Bullet* b; Young* q; s16 x, y, k; u16 kind, dir; } Burst; void burst(const u8* ang, u32 n, const Burst* p);
static void addBullet(s16 x, s16 y, u8 a, u16 speed, u16 kind, bool decel);
static void addBurst(s16 x, s16 y, const u8* ang, u16 n, u16 speed, u16 kind, bool decel) {      // n boulettes d'un meme point (dans le terrain), meme vitesse : comme n appels a addBullet
    const u16 t = NBUL; if (t >= maxB) return; n = min(n, maxB - t);
    if (fogG || (decel && ny + n > NY)) { while (n--) addBullet(x, y, *ang++, speed, kind, decel); return; }
    const bool o = (kind & 0x8400) == 0x8000; const Burst p = {decel ? &young[ny] : &bullets[ctx.count], decel ? &yg[ny] : NULL, x, y, mulu(speed, 597) >> 8, o ? kind & 0xFF80 : kind, o ? 0x7C : 0};
    burst(ang, n, &p); if (decel) ny += n; else ctx.count += n;
}
static void addBullet(s16 x, s16 y, u8 a, u16 speed, u16 kind, bool decel) {        // x, y en 10.6 ; vitesse en 1/16 px PC-98
    if ((u16)x >= FX(232) || (u16)y >= FX(232) || NBUL >= maxB) return;
    kind = dirKind(kind, a); s16 c = sin_tab[a + 64], s = sin_tab[a]; s16 k = mulu(speed, 597) >> 8;      // *7/3
    s16 vx = ((mul16(c, k)) >> 8) & ~1, vy = (mul16(s, k)) >> 8;
    if (fogG && fogN < NF) {
        x += mul16(vx, fogAdv); y += mul16(vy, fogAdv); if ((u16)x >= FX(232) || (u16)y >= FX(232)) return;
        Fog* f = &fog[fogW]; if (++fogW == NF) fogW = 0; fogN++; fogG->n++; f->b.x = x; f->b.y = y; f->b.tab = kind; f->k = decel;
        if (decel) { s16 wx = v72[a].x, wy = v72[a].y; f->b.vx = wx; f->b.vy = wy; f->q = (Young){vx, vy, ((wx - vx) >> 3) & ~1, (wy - vy) >> 3, 32, 0, 0, 0}; } else { f->b.vx = vx; f->b.vy = vy; }
        return;
    }
    if (decel && ny < NY) {                                           // part a 4,5 px/image puis ralentit pendant 32 images
        Bullet* b = &young[ny]; Young* q = &yg[ny++]; s16 wx = v72[a].x, wy = v72[a].y;        // ecart applique en 8 paliers
        b->x = x; b->y = y; b->vx = wx; b->vy = wy; b->tab = kind;
        q->vx = vx; q->vy = vy; q->dx = ((wx - vx) >> 3) & ~1; q->dy = (wy - vy) >> 3; q->t = 32; q->turn = 0;
        return;
    }
    Bullet* b = &bullets[ctx.count++]; b->x = x; b->y = y; b->vx = vx; b->vy = vy; b->tab = kind;
}
_Static_assert(sizeof(Young) == 14 && sizeof(Bullet) == 10, "young_fast compte sur ces tailles");
u32 young_fast(Bullet* b, Young* q, u32 n);
static void youngUpdate(void) {                 // une boulette sur deux a chaque image, avec deux pas de temps
    s16 i = ny - 1; if ((i ^ frame) & 1) i--;
    for (; i >= 0; i -= 2) {
        u32 r = young_fast(&young[i], &yg[i], (i >> 1) + 1); if (!r) break;       // le cas courant, en assembleur ; s'arrete sur une boulette a traiter ici
        i = ((r - 1) << 1) | (i & 1); Bullet* b = &young[i]; Young* q = &yg[i];
        u8 t = q->t = q->t > 2 ? q->t - 2 : 0;
        if (!t) {                                                                                 // vitesse finale : passe dans la liste principale
            if (q->turn >= 17) { q->a = aim(b->x - FX(4), b->y - FX(4)); }      // 17, 19, 21 : deux a quatre virages vers le joueur
            if (q->turn == 7 || q->turn == 9 || q->turn >= 17) {                                                                   // premier des deux virages : repart et ralentit de nouveau
                u8 a = q->a, v = q->speed; s16 c = sin_tab[a + 64], s = sin_tab[a], k = (v * 597) >> 4; q->vx = mul16(c, k) >> 8; q->vy = mul16(s, k) >> 8; q->dx = mul16(c, 75) >> 8; q->dy = mul16(s, 75) >> 8;
                b->vx = ((q->vx >> 4) & ~1) | (b->vx & 1); b->vy = q->vy >> 4; b->tab = dirKind(b->tab, a); if (q->turn >= 17) q->turn = q->turn == 17 ? 5 : q->turn - 2; else { q->a = a + q->step; q->turn = 1; } q->t = v; continue;
            }
            if (q->turn == 15) { q->turn = 6; q->t = 254; q->dx = q->speed; q->speed = 32; continue; }      // Marisa : ligne droite jusqu'a 32, puis courbe
            if (q->turn == 5) q->a = aim(b->x - FX(4), b->y - FX(4));
            if ((q->turn & 1) && q->turn < 11) { s16 k = ((u16)q->speed * 597) >> 8; u8 a = q->a; b->tab = dirKind(b->tab, a); b->vx = (((mul16(sin_tab[a + 64], k)) >> 8) & ~1) | (b->vx & 1); b->vy = (mul16(sin_tab[a], k)) >> 8; }
            else if (!q->turn) { b->vx = q->vx | (b->vx & 1); b->vy = q->vy; }
            if (ctx.count < MAX_BULLETS) bullets[ctx.count++] = *b;
        } else {
            if (q->turn == 4 || q->turn == 8) {      // Extra : plusieurs rebonds, q->a restants ; 4 : cotes et haut, 8 : les quatre bords
                s16 nx = b->x + 2 * b->vx, my = b->y + 2 * b->vy; bool h = nx < FX(4) || nx >= FX(228);
                if (h || my < FX(4) || (q->turn == 8 && my >= FX(228))) { if (h) b->vx = -(b->vx & ~1) | (b->vx & 1); else b->vy = -b->vy; if (!--q->a) { if (ctx.count < MAX_BULLETS) bullets[ctx.count++] = *b; goto out; } }
                else if (my >= FX(232)) goto out;
                q->t = 254; continue;
            }
            if (q->turn == 6) {                 // moins deux par image ; sous 32, un quart de l'ecart vers l'angle a ; arretee, elle repart a sa vitesse de depart
                u8 v = q->speed, c = q->step; const bool go = !v; if (go) { c = q->a; v = q->dx; } else v--;
                const s16 k = (v * 597) >> 8; b->vx = ((mul16(sin_tab[c + 64], k) >> 8) & ~1) | (b->vx & 1); b->vy = mul16(sin_tab[c], k) >> 8;
                if (go) { if (ctx.count < MAX_BULLETS) bullets[ctx.count++] = *b; goto out; }
                v = q->speed; for (u16 i2 = 0; i2 < 2; i2++) if (v) { v = v > 1 ? v - 2 : 0; if (v < 32) c += (s8)(q->a - c) / 4; } q->speed = v; q->step = c;
            }
            if (q->turn == 2) {
                s16 nx = b->x + 2 * b->vx, my = b->y + 2 * b->vy; bool h = nx < FX(4) || nx >= FX(228);
                if (h || my < FX(4)) { if (h) b->vx = -(b->vx & ~1) | (b->vx & 1); else b->vy = -b->vy; if ((b->tab & 0x8400) == 0x8000) b->tab = (b->tab & 0xFF80) | (((h ? 64 : 0) - (b->tab & 0x7C)) & 0x7C); if (ctx.count < MAX_BULLETS) bullets[ctx.count++] = *b; }
                else if (my < FX(232)) continue;
                goto out;
            }
            if (q->turn == 6) q->t = 254; else if (q->turn) { { s16 v = q->vx -= q->dx, w = q->vy -= q->dy; b->vx = ((v >> 4) & ~1) | (b->vx & 1); b->vy = w >> 4; } }
            else if (!(t & 2)) { b->vx -= q->dx; b->vy -= q->dy; }
            if ((u16)(b->x + 2 * b->vx) < FX(232) && (u16)(b->y + 2 * b->vy) < FX(232)) continue;
        }
    out:
        ny--; *b = young[ny]; *q = yg[ny];
    }
}
static const StageData* st0;                    // niveau en cours
volatile u16 stageN;                            // niveau en cours, lu aussi par les tests
static void vel(s16* vx, s16* vy, u8 a, u16 speed) { *vx = (mul16(sin_tab[a + 64], (s16)speed)) >> 8; *vy = (mul16(sin_tab[a], (s16)speed)) >> 8; }
static u8 rank; static void add(const Tmpl* t, s16 X, s16 Y, u8 mode);
#define RK(e,n,h,l) (rank == 1 ? (n) : rank == 0 ? (e) : rank == 2 ? (h) : (l))
static u16 playperf;
#include "items.h"
#undef RK
#include "danmaku.h"
// ------------------------------------------------------------------ ennemis : machine virtuelle des scripts .STD
#define S8(v) ((s16)(s8)(v))
static inline void evel(Enemy* e) { vel(&e->vx, &e->vy, e->angle, e->speed >= 192 ? (s16)(s8)e->speed : e->speed); }      // 192 et plus : vitesse negative (marche arriere), meme regle dans enemies.s
static bool emove(Enemy* e) {                   // vrai si sorti de l'ecran
    e->x += e->vx; e->y += e->vy;
    if ((e->clip & 1) && (u16)(e->x + SP(16)) >= (u16)SP(416)) return TRUE;
    if ((e->clip & 2) && (u16)(e->y + SP(16)) >= (u16)SP(400)) return TRUE;
    return FALSE;
}
static s16 scPix; u16 scrollDelta;              // defilement du decor pendant cette image, unites PC-98
struct { u16 st, gone; s16 px, py, ry; u16 bomb; } ec; u32 en_run(Enemy* e, Enemy* end);
#define EO(m) __builtin_offsetof(Enemy, m)
_Static_assert(sizeof(Enemy) == 62 && EO(run) == 23 && EO(x) == 30 && EO(hp) == 38 && EO(dur) == 58 && EO(ay) == 61 && __builtin_offsetof(Shot, next) == 16, "voir enemies.s");
static void eShoot(const Enemy* e) { Tmpl t = e->t; tuneT(&t); add(&t, e->x + t.ox, e->y + t.oy, REG); }
static void runScript(Enemy* e) {                // machine virtuelle de TH04
    const u8* const base = e->base;
    for (u16 guard = 0; guard < 64; guard++) {
        const u8* p = base + e->ip; u8 a = p[1]; u16 len, dur; bool first = e->frame == 0;
        switch (p[0]) {
        // --- instructions qui durent plusieurs images
        case 1:  if (first) { e->angle = a; e->speed = p[2]; evel(e); } if (emove(e)) goto gone; dur = p[3]; len = 4; break;
        case 2:  if (first) evel(e); if (emove(e)) goto gone; dur = a; len = 2; break;
        case 3:  if (first) { e->speed = a; evel(e); } if (emove(e)) goto gone; dur = p[2]; len = 3; break;
        case 4: case 5:
            if (first) { e->angle = a; e->speed = p[2]; e->dangle = p[3]; }
            evel(e); if (p[0] == 5) { e->vx += S8(p[4]); e->vy += S8(p[5]); dur = p[6]; len = 7; } else { dur = p[4]; len = 5; }
            if (emove(e)) goto gone;
            e->angle += e->dangle; break;
        case 13: case 14:
            evel(e); if (p[0] == 14) { e->vx += S8(a); e->vy += S8(p[2]); dur = p[3]; len = 4; } else { dur = a; len = 2; }
            if (emove(e)) goto gone;
            e->angle += e->dangle; break;
        case 6:  dur = a; len = 2; break;
        case 11: if (first) e->vx = 0; e->vy = scrollDelta; if (emove(e)) goto gone; dur = a; len = 2; break;
        case 7: case 8: {
            if (first) { e->angle = 0; e->dangle = p[2]; }
            s16 w = (mul16(sin_tab[e->angle + 64], a)) >> 8, l = S8(p[3]);
            if (p[0] == 7) { e->vx = w; e->vy = l; } else { e->vx = l; e->vy = w; }
            if (emove(e)) goto gone;
            e->angle += e->dangle; dur = p[4]; len = 5; break; }
        case 138: e->x = (s16)(a | p[2] << 8); e->y = (s16)(p[3] | p[4] << 8); dur = 0; len = 5; break;
        case 139: e->x += (s16)(a | p[2] << 8); e->y += (s16)(p[3] | p[4] << 8); dur = 0; len = 5; break;
        // --- instructions immediates
        case 9:  e->speed = p[2]; e->angle = a + aim(T106(e->x), T106(e->y)); evel(e); e->ip += 3; continue;
        case 10: e->angle += a; evel(e); e->ip += 2; continue;
        case 12: e->speed += a; evel(e); e->ip += 2; continue;
        case 16: e->pat = a; e->hp = p[2] | p[3] << 8; e->score = p[4] | p[5] << 8; e->damageable = 1; e->kills = 1; e->ip += 6; continue;
        case 17: e->angle = rnd(); e->ip += 1; continue;
        case 18: e->angle = a; e->speed = p[2]; evel(e); e->ip += 3; continue;
        case 19: e->angle = e->left ? a : 128 - a; e->speed = p[2]; evel(e); e->ip += 3; continue;
        case 20: e->speed = a; evel(e); e->ip += 2; continue;
        case 32: eShoot(e); e->ip += 1; continue;
        case 33: e->autofire = 0; e->t.spawn = a; e->t.ox = (s16)(p[2] | p[3] << 8); e->t.oy = (s16)(p[4] | p[5] << 8); e->t.group = p[6]; e->t.angle = p[7]; e->t.speed = p[8]; e->t.pat = p[9]; e->t.count = p[10]; e->ip += 11; continue;
        case 34: e->t.spawn = a; e->ip += 2; continue;
        case 35: e->t.ox = (s16)(a | p[2] << 8); e->t.oy = (s16)(p[3] | p[4] << 8); e->ip += 5; continue;
        case 36: e->t.angle = a; e->ip += 2; continue;
        case 37: e->t.angle += a; e->ip += 2; continue;
        case 38: e->t.speed = a; e->ip += 2; continue;
        case 39: e->t.speed += a; e->ip += 2; continue;
        case 40: e->t.group = a; e->ip += 2; continue;
        case 41: e->t.count = a; e->ip += 2; continue;
        case 42: e->t.pat = a; e->ip += 2; continue;
        case 43: e->autofire = 1; e->ip += 1; continue;
        case 44: { s16 v = playperf > 16 ? a - (mulu(a, playperf - 16) >> 5) : a + (mulu(a, 16 - playperf) >> 5); e->afint = rank == R_EASY || v > 255 ? 255 : v < 16 ? 16 : v; } e->ip += 2; continue;
        case 45: e->t.angle = rnd(); e->ip += 1; continue;
        case 46: e->autofire = 0; e->ip += 1; continue;
        case 48: e->t.delta = a; e->ip += 2; continue;
        case 128: if (e->loop >= p[2]) { e->loop = 0; e->ip += 3; } else { e->loop++; e->ip = a; } continue;
        case 129: if (e->loop >= p[2]) { e->loop = 0; e->ip += 3; } else { e->loop++; e->ip -= a; } continue;
        case 130: e->clip |= 1; e->ip += 1; continue;
        case 131: e->clip |= 2; e->ip += 1; continue;
        case 132: e->clip = 3; e->ip += 1; continue;
        case 133: e->cels = a; e->cframes = p[2]; e->cel = e->celF = 0; e->ip += 3; continue;
        case 134: se(a); e->ip += 2; continue;
        case 135: e->pat = a; e->ip += 2; continue;
        case 136: e->damageable = 0; e->autofire = 0; e->ip += 1; continue;
        case 137: e->damageable = 1; e->autofire = rank == R_LUNATIC; e->ip += 1; continue;          // tir auto seulement en Lunatic
        case 140: e->kills = 0; e->ip += 1; continue;
        case 141: e->kills = 1; e->ip += 1; continue;
        case 142: e->pat += a; e->ip += 2; continue;
        case 143: {                              // efface le decor sous l'ennemi (toujours l'image 0 dans les donnees)
            const u16 c = PX(e->x) >> 3, y = PX(e->y); if (c < 28 && y < 224) DMA_queueDma(DMA_VRAM, (void*)st0->patch, VR_B + ((((y - scPix) & 255) >> 3) << 6) + c * 2, 1, 2);
            e->ip += 2; continue; }
        default: goto gone;                      // 0 = fin du script
        }
        if (dur > e->frame) {
            e->frame++; e->dur = dur; e->len = len; e->ax = e->ay = 0;
            switch (p[0]) { case 1: case 2: case 3: e->run = 1; break; case 11: e->run = 2; break; case 6: e->run = 3; break; case 5: e->ax = p[4]; e->ay = p[5]; e->run = 4; break; case 14: e->ax = p[1]; e->ay = p[2]; e->run = 4; break; case 4: case 13: e->run = 4; break; default: e->run = 0; }
        } else { e->frame = 0; e->ip += len; }
        return;
    }
    return;
gone:
    e->on = 0;
}
static const Wave* wave;
static void spawnEnemy(const Wave* w) {
    for (Enemy* e = en; e < en + NE; e++) if (!e->on) {
        if (e - en >= enHi) enHi = e - en + 1;
        const u8 ta = e->t.angle; memset(e, 0, sizeof(Enemy)); e->t.angle = ta; e->on = 1; e->script = w->script; e->base = &st0->code[st0->script[w->script]];
        e->x = w->x == 15984 ? (s16)(random() % SP(384)) : w->x; e->y = w->y == 15984 ? (s16)(random() % SP(368)) : w->y;
        e->left = e->x < SP(192); e->item = w->item; e->cels = 1; e->cframes = 4; e->pat = 0;
        e->autofire = rank == R_LUNATIC; e->afcur = rnd(); e->afint = 128; e->t.spawn = BST_PELLET; e->t.group = G_FORCE_A; e->t.speed = 42; return;
    }
}
// Impacts de TH04 : un tir qui touche laisse une image de 12 trames, propre au personnage et au type de tir, au sixieme de sa vitesse ; une etincelle un tir sur deux. Etincelles aussi au frolement et a la mort d'un ennemi
#define NHIT 16
#define NSPK 20                                  // etincelles isolees : sprites ; NRSPK : la couronne des defaites, en points dans le plan A
#define NRSPK 48
typedef struct { u8 age, k; s16 x, y, vx, vy; } Fx; static Fx hits[NHIT], spk[NSPK]; static u8 hitI, spkI, hitAlt; static struct { u8 age; s16 x, y, vx[NRSPK], vy[NRSPK], dx[NRSPK], dy[NRSPK]; } rspk;
static void spark(s16 x, s16 y, u8 a, u8 v) {    // 10.6, centre ; v : 0 lente (2 a 4 px), 1 moyenne (4 a 6), 2 rapide (8 a 10)
    if (dbg[0] > 88) return;                     // image precedente deja pleine : pas d'etincelle
    Fx* p = &spk[spkI]; if (++spkI == NSPK) spkI = 0; if (p->age) return;
    s16 vx = v72[a].x, vy = v72[a].y; if (v == 2) { vx <<= 1; vy <<= 1; } else if (!v) { vx = (vx >> 1) + (vx >> 3); vy = (vy >> 1) + (vy >> 3); }
    p->age = 1; p->x = x; p->y = y; p->vx = vx; p->vy = vy;
}
static void killEnemy(Enemy* e) {
    s16 x = PX(e->x), y = PX(e->y); for (u16 i = 0; i < 7; i++) spark(FX(x), FX(y), rnd(), 1); se(SE_KILL); score += (u32)e->score * 10; kills++; res.killed++; res.gone++; e->on = 2; e->age = 0; e->pat = 4; e->cels = 1; e->cel = 0;
    if (e->item == 255) dropNext(e->x, e->y);      /* 254 = rien, 255 = suivant */ else if (e->item <= I_FULLPOWER) drop(e->x, e->y, e->item);
}
static u16 nShots, shotHalf; Shot* row[8];                            // tirs actifs de l'image, ranges par bandes de 32 pixels
static NO_INLINE void sparkRing(s16 X, s16 Y, u8 v) {      // couronne de 48 etincelles (sparks_add_circle) ; v : pixels PC-98 par image
    rspk.age = 1; rspk.x = FX(PX(X)); rspk.y = FX(PX(Y)); const s16 k = v * 112 / 3;
    for (u16 i = 0; i < NRSPK; i++) { const u8 a = divu(i << 8, NRSPK); rspk.vx[i] = mul16(sin_tab[a + 64], k) >> 8; rspk.vy[i] = mul16(sin_tab[a], k) >> 8; rspk.dx[i] = rspk.dy[i] = 0; }
}
static NO_INLINE void rspkDraw(void) {
    if (!rspk.age) return; if (++rspk.age > 40) { rspk.age = 0; return; }
    u8* const m0 = (u8*)(MAPROW0 + 32); const u16 at = dotAt(12), g = divu(mulu(rspk.age * (rspk.age - 1), 7), 6); const u16 X = rspk.x, Y = rspk.y + g; s16 *dx = rspk.dx, *dy = rspk.dy, *vx = rspk.vx, *vy = rspk.vy;      // pesanteur : 1/16 pixel PC-98 par image
    for (u16 i = NRSPK; i--;) { const u16 x = (s16)(X + (*dx++ += *vx++)) >> 6, y = (s16)(Y + (*dy++ += *vy++)) >> 6; cDotAt(m0, x, y, at); }
}
static void hitFx(const Shot* s) {
    s16 x = (s16)s->x - FX(4), y = (s16)s->y - FX(4); if (++hitAlt & 1) spark(x, y, rnd(), 2);
    Fx* p = &hits[hitI]; if (++hitI == NHIT) hitI = 0; if (p->age) return;
    p->age = 1; p->k = T_HIT + (((s->attr & 0x7FF) - T_SHOT) & 8 ? 4 : 0) - 512; p->x = x; p->y = y; p->vx = (s->vx >> 3) + (s->vx >> 5); p->vy = (s->vy >> 3) + (s->vy >> 5);
}
static inline void spr8(s16 x, s16 y, u16 at) { VDPSprite* o = sp++; o->y = (y >> 6) + 124; ((u16*)o)[1] = ++spi; o->attribut = at; o->x = (x >> 6) + 124; }      // deja dans le terrain
static void hitsDraw(void) {                     // devant le boss et les ennemis
    spi = hits_draw(hits, NHIT, sp, spi); sp = spBuf + spi;
}
static void fxDraw(void) {                       // en dernier : ne prend que les sprites restants
    static const u8 SC[8] = {0, 1, 2, 3, 1, 2, 3, 4};
    rspkDraw();
    for (Fx* p = spk + (frame & 1); p < spk + NSPK; p += 2) if (p->age) {      // etincelles : une sur deux par image, avec un pas double
        s16 x = p->x += p->vx << 1, y = p->y += p->vy << 1; u8 g = p->age += 2;
        if ((u16)(x + FX(4)) >= FX(232) || (u16)(y + FX(4)) >= FX(232) || g > 40) { p->age = 0; continue; }
        p->vy += 5; if (spi < 80) spr8(x, y, TA(1, T_SPARK) + SC[(g >> 1) & 7]);
    }
}
#define BEAM_END 32                              // les 32 dernieres images : extinction, laser invisible
static u16 beamT; static u8 beamS;
static u16 beamHit(s16 x, s16 y, s16 rx, s16 ry) {     // 3 points par laser, une image sur deux, sur toute la colonne au-dessus du joueur
    static u8 n; u16 d = 0; if (beamT <= BEAM_END || !(stageT & 1) || y - ry > py) return 0;
    for (s16 X = px - 14, k = 0; k < 2; k++, X += 28) if (X >= x - rx && X <= x + rx) { d += 3; if (!(++n & 3)) spark(FX(X), FX(y), rnd(), 2); }
    return d;
}
static u16 hitShots(s16 x, s16 y, s16 rx, s16 ry) {     // degats recus, en pixels MD ; le n-ieme tir qui touche dans la meme image compte pour 1/n
    u16 d = 0, n = 0;
    s16 k = (y - ry + 4) >> 5, e = (y + ry + 4) >> 5; if (k < 0) k = 0; if (e > 7) e = 7;
    u16 x0 = FX(x - rx + 4), y0 = FX(y - ry + 4), w = FX(rx) * 2, h = FX(ry) * 2;
    for (; k <= e; k++) for (Shot* s = row[k]; s; s = s->next) {
        if ((u16)(s->x - x0) > w || (u16)(s->y - y0) > h) continue;      // x d'abord : les bandes ont deja trie en y
        u16 v = ++n == 1 ? s->dmg : divu(s->dmg, n); d += v; hitFx(s); s->y = 0x8000;
    }
    return d;
}
static u16 bombHits(void) { return bombT && !(bombT & 3) ? 5 : 0; }      // degats de la bombe sur tout ce qui est touchable, toutes les 4 images
// Meme test pour un ennemi courant (demi-boite 9 x 7), sans aucun calcul quand rien ne le touche
static u16 hitZako(s16 x, s16 y, s16 ry) {
    s16 k = (y - ry + 4) >> 5, e = (y + ry + 4) >> 5; if (k < 0) k = 0; if (e > 7) e = 7;
    Shot *s = row[k], *s2 = e != k ? row[e] : NULL; if (!s) { s = s2; s2 = NULL; if (!s) return 0; }
    u16 x0 = FX(x - 9 + 4), y0 = FX(y - ry + 4), h = ry << 7, d = 0, n = 0;
    while (TRUE) {
        do { if ((u16)(s->x - x0) <= FX(18) && (u16)(s->y - y0) <= h) { u16 v = ++n == 1 ? s->dmg : divu(s->dmg, n); d += v; hitFx(s); s->y = 0x8000; } } while ((s = s->next));
        if (!s2) break;
        s = s2; s2 = NULL;
    }
    return d;
}
static __attribute__((noinline)) void enemiesRun(void) {
    const s16 ry = 7; const u16 bomb = bombHits(), beam = beamT > BEAM_END && (stageT & 1); const s16 X = mul16(px, 7022) >> 8, Y = mul16(py, 7022) >> 8;     // pas de tir a moins de 48 px du joueur
    ec.gone = 0; ec.px = px; ec.py = py; ec.ry = ry; ec.bomb = bomb | beam;
    for (Enemy *e = en, *const eE = en + enHi; (e = (Enemy*)en_run(e, eE)); e++) {      // le cas courant et l'image de mort sont traites dans enemies.s ; ici, ce qui reste a partir de l'etape st
        const u16 st = ec.st;
        if (!st) { runScript(e); if (!e->on) { res.gone++; continue; } e->age++; e->mx = PX(e->x); e->my = PX(e->y); }
        const s16 x = e->mx, y = e->my;
        if (st < 2 && e->kills) { s16 dx = x - px, dy = y - py; if (dx > -7 && dx < 7 && dy > -7 && dy < 7) { touch = TRUE; killEnemy(e); continue; } }
        if (st < 3 && e->damageable && e->hp != -1 && x > -9 && x < 233 && y > -9 && y < 215) {
            u16 d = hitZako(x, y, ry) + bomb + (beam ? beamHit(x, y, 9, 7) : 0);
            if (d) {
                PTS(d); if (e->hp == -2) se(SE_CLANK);
                else { if (d >= (u16)e->hp) { killEnemy(e); continue; } e->hp -= d; e->cel |= 0x80; }      // bit 7 : touche, blanc a la prochaine image
            }
        }
        if ((st == 3 || (e->autofire && ++e->afcur >= e->afint)) && e->y < SP(304) && ((u16)(e->x - X + SP(48)) >= SP(96) || (u16)(e->y - Y + SP(48)) >= SP(96))) { e->afcur = 0; eShoot(e); }
    }
    res.gone += ec.gone;
}
static void enemies(void) {
    while (enHi && !en[enHi - 1].on) enHi--;
    if (enHi) enemiesRun();
}
// ------------------------------------------------------------------ boss, unites PC-98
enum { B_NONE, B_MID, B_ORANGE, B_KURUMI, B_ELLY, B_MARISA, B_REIMU, B_YUUKA5, B_YUUKA6, B_MUGETSU, B_GENGETSU };
#define BIGBOSS(k) ((k) >= B_ORANGE)
typedef struct { s16 x, y, hp, hpMax, hpEnd, f; u8 kind, mode, pat, seen, prev, hurt, dying; s16 vx, vy; } Boss;
Boss bo; u16 bossPhase; static Tmpl tp; static s16 hitRx, hitRy;      // demi-cible, pixels MD
static void hurtBoss(Boss* b, bool hittable) {
    s16 x = PX(b->x), y = PX(b->y); u16 d = hitShots(x, y, hitRx, hitRy) + bombHits();
    if (bombT && b->kind != B_MID) d >>= 2; d += beamHit(x, y, hitRx, hitRy); PTS(d);      // degats divises par 4 pendant une bombe ; chaque point de degat vaut 10 points
    b->hurt = hittable && d; if (d) se(hittable ? SE_HIT : SE_CLANK); if (hittable) b->hp -= d;
}
static bool hurtSil(void) {                     // Yuuka 6 et Gengetsu : une image touchee sur deux seulement
    static u8 n; return bo.hurt && ((bo.kind != B_YUUKA6 && bo.kind != B_GENGETSU) || (++n & 1));
}
#include "explosion.h"
static bool won;                                // la phase s'est terminee par les tirs, pas au temps
static void phaseWon(bool to, u16 units, u8 type) {       // cinq objets et des points a chaque changement de phase
    explSmall(type); won = !to; if (to) return;
    bonusUnits(units, 1280, bo.x, bo.y);
    for (u16 i = 0; i < 5; i++) drop(bo.x - SP(64) + (random() & 2047), bo.y - SP(64) + (random() & 2047), power >= POWER_MAX ? I_POINT : i == 2 && power <= POWER_MAX - 5 ? I_BIGPOWER : I_POWER);
    clearBullets();
}
static void nextPhase(s16 hpEnd) { bo.hp = bo.hpEnd; bo.hpEnd = hpEnd; bo.f = 0; bo.mode = 0; bo.seen = 0; bossPhase++; }
static u16 scSpeed, scEnd; static u8 slowMo, shake;                         // grande explosion : 64 images au ralenti (une sur deux), secousse de 12 images
static void midEnd(u16 units) {
    if (bo.hp <= 0) { zap(); bonusUnits(units, 1280, bo.x, bo.y); }
    bossPhase = 9; bo.dying = 1; bo.f = 0; bo.hurt = 0; sparkRing(bo.x, bo.y, stageN ? 6 : 8); se(SE_BIG); shake = 12; if (!scEnd) scSpeed = 4;
}
static void bgStage(void); static u8 beaten;                               // faux si le dernier motif s'est termine au temps : pas de bonus
static void bossEnd(u8 type) { if (!bo.dying) { explSmall(type); beaten = bo.hp <= 0; bossPhase++; bo.dying = 1; bo.f = 0; bo.hurt = 0; } }
static void bossDying(void) {                    // 32 images de petites explosions, puis la grande : boulettes converties et bonus
    static const u8 U[N_STAGES] = {10, 20, 40, 40, 60, 70, 200}; u16 f = bo.f;
    static const u8 G[] = {[B_ORANGE] = ET_CIRCLE, [B_KURUMI] = ET_CIRCLE, [B_ELLY] = ET_HORIZ, [B_MARISA] = ET_SW_NE, [B_REIMU] = ET_SW_NE, [B_YUUKA5] = ET_SW_NE, [B_YUUKA6] = ET_SW_NE, [B_MUGETSU] = ET_SW_NE, [B_GENGETSU] = ET_HORIZ};
    if (f == 16) explSmall(ET_VERT);
    if (f == 32) { shake = 12; slowMo = 1; se(SE_BIG); inv = 255; bgStage(); explBig(G[bo.kind]); if (beaten) { zap(); bonusUnits(U[stageN], 1280, bo.x, bo.y); } }
    else if (f == 96) { slowMo = 0; bo.kind = B_NONE; over = 2; }
}
static u16 palS[64]; static u8 palK; static void palStage(u16 n) { memcpy(palS, pal_all + n * 64, 128); palK = 0; }      // palette du niveau : trois couleurs changent de l'un a l'autre
static s16 scPix; static u16 pal0; static const u32* bgT; static void bgAlt(void), wipeInit(void), wipeStep(u16 k), bgBoss(void);      // bgT : tuiles du decor en place
static void addTurnK(s16 x, s16 y, u8 a, u8 speed, s8 turn, u16 kind, u8 mode) {    // mouvements speciaux, un seul virage ou rebond
    if (!speed) return;
    if (mode & FIXV) mode &= ~FIXV; else speed = tune(speed);
    bool fg = fogG && fogN < NF; if ((!fg && ny >= NY) || NBUL >= maxB) { if (!(mode & 1)) addBullet(x, y, a, speed, kind, FALSE); return; }
    Fog* fo = &fog[fogW]; Bullet* b = fg ? &fo->b : &young[ny]; s16 c = sin_tab[a + 64], s = sin_tab[a], k = (speed * 597) >> 4;       // vitesse en 10.10, -1/16 px PC-98 par image
    Young* y1 = fg ? &fo->q : &yg[ny++]; *y1 = (Young){(mul16(c, k)) >> 8, (mul16(s, k)) >> 8, (mul16(c, 75)) >> 8, (mul16(s, 75)) >> 8, speed, mode, a + turn, speed};
    y1->step = turn; if (mode == 15) { y1->step = a; y1->dx <<= 1; y1->dy <<= 1; y1->t = (speed - 32) >> 1; } if (mode == 4 || mode == 8) y1->a = turn;      // step : le meme virage a chaque fois ; 4 et 8 : nombre de rebonds
    if (mode == 3) { y1->dx = -y1->dx; y1->dy = -y1->dy; } if (!(mode & 1) || mode == 3) y1->t = 254;
    if (mode == 11) { y1->dx = 0; y1->dy = -37; y1->t = 254; } else if (mode == 13) { y1->dx = -2 * y1->dx; y1->dy = -2 * y1->dy; y1->t = 254; }      // 11 : pesanteur ; 13 : accelere deux fois plus
    b->x = x; b->y = y; b->vx = (y1->vx >> 4) & ~1; b->vy = y1->vy >> 4; b->tab = dirKind(kind, a);
    if (fg) { b->x += mul16(b->vx, fogAdv); b->y += mul16(b->vy, fogAdv); if (b->x >= FX(232) || b->y >= FX(232)) return; fo->k = 2; if (++fogW == NF) fogW = 0; fogN++; fogG->n++; }
}
static void addTurn(s16 x, s16 y, u8 a, u8 speed, s8 turn, u16 kind) { addTurnK(x, y, a, speed, turn, kind, 1); }
#include "boss1.h"
#include "boss2.h"
#include "boss3.h"
#include "bossx.h"
// ------------------------------------------------------------------ decor : sections du niveau
static u16 scSub, scRow, scIdx, scMD; static u16 rowBuf[2][32];
// Niveau 4 : le tapis, sombre au depart, s'eclaire deux fois du centre vers les bords a partir de l'image 1664 (stage4_render) ; toutes ses rangees sont pareilles
static u16 tapRow[32]; static u8 tapK = 16;       // tapK : 0 a 15 pas de l'animation, 16 fini
static u16 wipeMap[32][32] __attribute__((aligned(4)));      // copie du plan B : le decor du boss y remplace celui du niveau, case par case
static void tapis(void) {
    if (tapK >= 16 || stageT < 1664 || (stageT & 3)) return;
    const u16* n = tapis_rows + (tapK < 8 ? 32 : 64); const s16 c = tapK++ & 7; if (!c) return;
    for (s16 i = 0; i < 28; i++) { const s16 t = i < 2 ? 1 - i : i > 25 ? 49 - i : i - 2; if (t >= 13 - 2 * c && t <= 10 + 2 * c) tapRow[i] = n[i]; }      // deux bords en miroir
    for (u16 r = 0; r < 32; r++) memcpy(wipeMap[r], tapRow, 64);
    DMA_queueDma(DMA_VRAM, wipeMap, VR_B, 1024, 2);
}
static void bgRow(u16 r) {                      // rangee r (0 = bas de l'ecran initial)
    if (r >= st0->nSec * 5) return;
    const u16* src = st0->rows + (st0->sections[r / 5] * 5 + 4 - r % 5) * 32; u16* d = rowBuf[r & 1]; memcpy(d, tapK < 16 ? tapRow : src, 64);      // deux rangees : la precedente attend peut-etre encore son transfert
    DMA_queueDma(DMA_VRAM, d, VR_B + (((27 - r) & 31) << 6), 32, 2);
}
static void bgInit(void) {
    scSub = scRow = scEnd = scMD = scPix = 0; scIdx = 4; scSpeed = 8; tapK = 16; if (stageN == 3) { tapK = 0; memcpy(tapRow, tapis_rows, 64); }
    for (u16 r = 0; r < 29; r++) { bgRow(r); DMA_flushQueue(); }
}
static void bgScroll(void) {                    // meme rythme que l'original, tuiles a l'echelle 1/2
    tapis(); scrollDelta = 0; if (scEnd) return;
    scSub += scSpeed; scrollDelta = scSpeed; 
    if (scMD < (st0->nSec * 5 - 28) * 8 * 32) { scMD += scSpeed; u16 p = scMD >> 5; if ((p >> 3) != ((u16)scPix >> 3)) bgRow(28 + (p >> 3)); scPix = p; }
    if (scSub >= SP(16)) {
        scSub -= SP(16);
        if (scRow == 0) { scRow = 4; scSpeed = st0->speeds[++scIdx]; if (!scSpeed) scEnd = 1; } else scRow--;
    }
}
static void bgBoss(void) { wipeStep(16); }
static void bgAlt(void) { picOff(); hard(); bgT = st0->alt; VDP_loadTileData(st0->alt, T_STAGE, st0->nBg, DMA); }      // arrivee du boss : les reflets prennent la couleur de fond
static u16* wipeRow(u16 y) { return wipeMap[(y - (scPix >> 3)) & 31]; }
static void wipeInit(void) {
    scEnd = 1; scPix &= ~7; bbT = st0->bossBg; bbN = st0->nBossBg; if (!pic || pic >= P_END) DMA_queueDma(DMA_VRAM, (void*)bbT, T_BOSSBG * 32, bbN * 16, 2);
}
static void wipeStep(u16 k) {                    // seize masques, puis le decor entier
    const u32* w = st0->wipe + k * 28; const u16 p = scPix >> 3;
    for (u16 y = 0; y < 28; y++) {
        const u16 r = p + 27 - y; const u16 *a = st0->rows + (st0->sections[r / 5] * 5 + 4 - r % 5) * 32, *b = st0->bossMap + y * 32; u16* d = wipeRow(y); u32 v = k < 16 ? w[y] : 0xFFFFFFFF;
        for (u16 x = 0; x < 28; x++, a++, b++, v <<= 1) *d++ = (s32)v < 0 ? *b : *a;
    }
    DMA_queueDma(DMA_VRAM, wipeMap, VR_B, 1024, 2);
}
#define T_ENX 1348                              // images d'ennemis au-dela de 28 : dans la troisieme place de boulettes orientees
static void enemyTiles(void) {
    hard(); VDP_loadTileData(st0->enemy, T_ENEMY, min(st0->nEnemy, 252), DMA); if (st0->nEnemy > 252) VDP_loadTileData(st0->enemy + 252 * 8, T_ENX, st0->nEnemy - 252, DMA); rayKey[0] = rayKey[1] = rayKey[2] = 0; dotTiles();
}
static u16 pal1, tone;                    // couleurs 0 et 1 hors eclair ; eclaircissement general 0-8
static u16 palBuf[64]; static u8 palK, p3Blue;        // palK : teinte calculee dans palBuf ; p3Blue : silhouettes bleu pale (remanence de Reimu)
static void setTone(u16 k) {
    if (k == tone || toneLock) return;
    tone = k; p3Blue = 0;
    if (!k) { pal1 = palS[1]; DMA_queueDma(DMA_CRAM, palS + 2, 4, 62, 2); return; }
    if (k == palK) { palBuf[0] = pal0; for (u16 h = 1, c = pal0, o = 0; ; h += 4) { const u16 v = (c >> h) & 7; o |= (v + (((7 - v) * k) >> 3)) << h; if (h == 9) { palBuf[0] = o; break; } } pal1 = palBuf[1]; DMA_queueDma(DMA_CRAM, palBuf + 2, 4, 62, 2); return; }
    palK = k;
    for (u16 i = 0; i < 64; i++) {
        u16 c = !i ? pal0 : palS[i], o = 0;
        for (u16 h = 1; h <= 9; h += 4) { u16 v = (c >> h) & 7; o |= (v + (((7 - v) * k) >> 3)) << h; }
        palBuf[i] = o;
    }
    pal1 = palBuf[1]; DMA_queueDma(DMA_CRAM, palBuf + 2, 4, 62, 2);
}


static void bgStage(void) {                    // comme l'original : le decor du niveau revient a la grande explosion du boss
    picOff(); hard(); u16 p = scMD >> 5; for (u16 r = p >> 3; r < (p >> 3) + 29; r++) { bgRow(r); DMA_flushQueue(); }
    scPix = p; pal0 = st0->pal0; bbN = 0;
}
#include "boss4.h"
static void loadStage(u16 n) {                  // tuiles, decor et palette d'un niveau
    bbN = 0; pic = toneLock = 0; pubB = VR_B; stageN = n; st0 = n == 3 ? stage4() : &stages[n]; palStage(n); bgT = st0->bg; hard(); VDP_loadTileData(st0->bg, T_STAGE, st0->nBg, DMA); enemyTiles();
    PAL_setColors(0, palS, 64, CPU); pal0 = st0->pal0; pal1 = palS[1]; tone = 0; p3Blue = 0; bgInit();
}

#include "boss5.h"      // niveaux 5 et 6
#include "boss6.h"
// ------------------------------------------------------------------ joueur
static void resetPlayer(void) { px = 112; py = 187; inv = 64; }
static u16 recRank(void) { return startStage == EXTRA ? 4 : optRank; }          // rang de la partie : 4 = Extra
static const char* const rankName[5] = {"  EASY  ", " NORMAL ", "  HARD  ", "LUNATIC ", "  EXTRA "};
#define LIVES0 (ex6 ? 2 : optLives - 1)         // reglables dans les options, sauf pour l'Extra
#define BOMBS0 (ex6 ? 2 : optBombs)
static void respawn(void) { px = 112; py = 214; lockT = 32; clearT = 32; }      // revient par le bas, commandes bloquees
// Le milieu du corps (sans ruban ni pointe de chapeau) tombe sur le point de collision, pose par pose : droit, gauche, droite
static const s8 plDx[6] = {0, 0, 0, 0, 0, 0}, plDy[2] = {0, 0};
static bool plSil;                              // joueur invincible : silhouette blanche (palette 3) une image sur quatre
static void playerSpr(void) { spr(px - 12 + plDx[chr * 3 + moveCel], py - 16 + plDy[chr], SZ(3, 4), TA(1, T_DYN) | (plSil ? 0x4000 : 0)); }
static void hitPlayer(void) { missT = 40; lockT = 72; inv = 192; if (beamT > BEAM_END + 1) beamT = BEAM_END + 1; }              // 8 images pour se sauver avec une bombe
static void die(void) {                         // la mort elle-meme, 8 images apres le contact
    u16 l = power >> 2; overflow = 0; missDrops(); power -= min(l, 16); se(SE_MISS); res.miss++; if (dream) dream--; if (playperf >= 22) playperf = 21; perf(-4); flash = 6;
}
static void missUpdate(void) {
    if (!missT) return;
    if (--missT == 32) die();
    if (missT < 32 && lives) setTone(missT & 1 ? 4 : 0);      // l'image s'eclaircit une fois sur deux, sauf a la derniere vie
    if (missT) return;
    if (!lives && !over) { over = 1; scrollDelta = 0; nShots = 0; return; }
    if (lives && !over) lives--;
    bombs = BOMBS0; respawn();
}
#include "shots.h"
static u8 homAim(s16 x, s16 y, u8 dflt) {        // angle vers la cible : le boss, sinon l'ennemi le plus bas au-dessus du joueur ; dflt s'il n'y a personne
    s16 tx, ty; if (bo.kind && !bo.dying && (bo.kind != B_MID || bossPhase)) { s16 X = bo.x, Y = bo.y; if (bo.kind == B_MARISA) for (u16 i = 0; i < NSAT; i++) if ((sat[i].st == 1 || sat[i].st == 2) && sat[i].y < Y) { X = sat[i].x; Y = sat[i].y; } tx = T106(X); ty = T106(Y); }      // satellite le plus haut, s'il est au-dessus de Marisa
    else { s16 by = 0, Y = mul16(py, 7022) >> 8; Enemy* t = NULL; for (Enemy *e = en, *const eE = en + enHi; e < eE; e++) if (e->on == 1 && e->damageable && e->hp != -1 && e->y > by && e->y <= Y) { by = e->y; t = e; } if (!t) return dflt; tx = T106(t->x); ty = T106(t->y); }
    return angleTo(tx - x, ty - y);
}
static void addShot(const Vol* v) {
    if (nShots >= NS) return;
    Shot* s = &shots[nShots++]; const u8 k = v->type & 7; s->age = 0; s->x = FX(px + 4) + v->dx; s->y = FX(py + 4); s->dmg = v->dmg; s->type = 0; s->attr = TA(1, T_SHOT) + (v->type & 8); s->ang = v->ang; s->vx = v->vx; s->vy = v->vy;
    if (k) { u8 a = homAim(FX(px) + v->dx, FX(py), v->ang); if (k == 1 && a != v->ang) a += (rnd() & 7) - 4; s->ang = a; }      // vise une fois pour toutes au depart
    if (v->rng) s->ang += (random() >> 3) & (v->rng - 1);
    if (k || v->rng) { const s16 q = chr == MARISA && (v->type & 8) ? 597 : 448; s->vx = mul16(sin_tab[s->ang + 64], q) >> 8; s->vy = mul16(sin_tab[s->ang], q) >> 8; }
}
static void beamFire(u8 l) {                     // Marisa A : duree et largeurs du laser selon la puissance ; anneaux quatre salves sur huit
    static const u8 T[8] = {64, 72, 88, 104, 128, 144, 168, 192}, S[8] = {0, 0, 1, 1, 2, 3, 3, 4}; static u8 ring;
    if (!beamT) { beamT = T[l]; beamS = S[l]; ring = 0; }
    if (beamT < BEAM_END + 16) return;
    if (++ring <= 4) { static const Vol R[2] = {{4, 8, -24 * 7 * 64 / 12, 0xC0, 0, 9, 0, -672}, {4, 8, 24 * 7 * 64 / 12, 0xC0, 0, 9, 0, -672}}; addShot(R); addShot(R + 1); } else if (ring >= 8) ring = 0;
}
static u8 beamCel(void) {                       // le laser s'amincit par paliers de 8 images avant de s'eteindre
    static const u8 C[5][4] = {{0, 0, 0, 0}, {0, 1, 1, 1}, {0, 1, 2, 2}, {0, 1, 2, 3}, {0, 1, 2, 4}}; return C[beamS][min((beamT - BEAM_END - 1) >> 3, 3)];
}
static u16 shotLevel(void) { static const u8 P[9] = {6, 12, 16, 24, 32, 48, 72, 96, 128}; u16 l = 0; while (l < 9 && power >= P[l]) l++; return l; }
static void fireShots(void) {                   // cycle de 18 images, qui va toujours jusqu'au bout, comme dans TH04
    if (lockT) return; if (!shotPhase) { if (!(joy & BTN_SHOT)) return; shotPhase = 18; }
    u16 t = 18 - shotPhase--; if (t % 6) return;      // trois salves par cycle
    const u8 w = 4 | (t == 6 ? 0 : 1) | (t ? 0 : 2), l = shotLevel(); se(SE_SHOT);
    if (chr == MARISA && !shotType && l > 1) beamFire(l - 2);
    for (const Vol* v = volley[chr * 2 + shotType][l]; v->when; v++) if (v->when & w) addShot(v);
}
static void moveShots(void) {
    if (beamT) beamT--;
    shots_move(shots, row, &nShots); shotHalf = nShots > 26 && dbg[2] + (shotHalf ? nShots >> 1 : 0) > 72;      // une moitie seulement par image quand les 80 sprites ne suffisent pas
}
static void startBomb(void) {
    missT = lockT = 0;
    bombs--; res.bombs++; bombT = BOMB_T; inv = BOMB_INV; if (pic) picOff(); pic = 0; flash = 0; wipe(100); clearT = BOMB_CLEAR; pull = 1; se(SE_BOMB);
}
static void player(void) {
    bool slow = (joy & BTN_SLOW) != 0; static u16 fr;      // 4 px par image, 3 par axe en diagonale
    u16 q = (joy & (BUTTON_LEFT | BUTTON_RIGHT)) && (joy & (BUTTON_UP | BUTTON_DOWN)) ? 28 : 37; q = (slow ? q >> 1 : q) + fr; s16 v = q >> 4; fr = q & 15;
    moveCel = 0;
    if (lockT) { lockT--; if (!missT) py = 177 + lockT * 7 / 6; }
    else {
    if (joy & BUTTON_LEFT) { px -= v; moveCel = 1; }
    if (joy & BUTTON_RIGHT) { px += v; moveCel = 2; }
    if (joy & BUTTON_UP) py -= v;
    if (joy & BUTTON_DOWN) py += v;
    px = clamp(px, 5, 219); py = clamp(py, 5, 205);
    }
    fireShots();
    if ((joy & ~joyOld & BTN_BOMB) && bombs && !bombT && !over && (!missT || missT > 32)) startBomb();
    missUpdate(); if (over == 1) return;
    if (bombT) { if (BOMB_T - bombT == BOMB_PULL) { pull = 0; se(SE_BLAST); } bombT--; }
    if (clearT) { clearT--; if (NBUL) { PTS(mulu(NBUL, 100)); decStart(); ctx.count = 0; ny = 0; fogClear(); } }      // chaque boulette effacee vaut 1000
    if (inv) inv--;
    moveShots(); itemsUpdate();
}
// ------------------------------------------------------------------ affichage
static u16 curPl, curBo; static u8 bigEn;           // bigEn : un ennemi de 64x64 (Kurumi, amenee par le decor) occupe la place du boss
static void dynTiles(void) {                    // images chargees a la volee : joueur 12 tuiles, boss 36
    u16 k = chr * 3 + moveCel; if (k != curPl) { curPl = k; DMA_queueDma(DMA_VRAM, (void*)(player_tiles + k * 96), T_DYN * 32, 192, 2); }
    if (!bo.kind && bigEn) { u16 c = 0x4000 | ((stageT >> 3) & 3); if (c != curBo) { curBo = c; DMA_queueDma(DMA_VRAM, (void*)(st0->bossSpr + (c & 255) * 512), (T_DYN + 12) * 32, 1024, 2); } }
    if (stageN == EXTRA && bo.kind && xFrame()) return;
    if (!bo.kind || (bo.kind == B_MID && !bossPhase)) return;
    u16 c = bo.pat; const u32* src = st0->bossSpr;
    if (bo.kind == B_MID) { if (bo.dying) return; if (st0->midSpr) src = st0->midSpr; else c += kurCel(); }
    else if (bo.dying && bo.f >= 32) { c = 0x80 | min((bo.f - 32) >> 3, 7); src = bo.kind == B_YUUKA5 || bo.kind == B_YUUKA6 || bo.kind == B_GENGETSU ? boom_spr3 : boom_spr; }      // boule triple au lieu de double (super_zoom)
    else if (bo.kind == B_KURUMI) c += kurCel();
    else if (bo.kind == B_ORANGE) c += bossPhase < 2 ? (stageT >> 2) & 1 : (stageT >> 2) & 3;
    c |= bo.kind << 8; if (c != curBo) { curBo = c; DMA_queueDma(DMA_VRAM, (void*)(src + (c & 127) * 512), (T_DYN + 12) * 32, 1024, 2); }
}
static void drawBig(void) {                     // cadre de 64x64 : quatre sprites de 32x32
    if (stageN == EXTRA && xBig()) return;
    if ((bo.kind == B_MID && !bossPhase) || (bigOff && (bo.kind == B_YUUKA5 || bo.kind == B_YUUKA6))) return;
    if (bo.kind == B_MID && bo.dying) { midRing(); return; }
    const s16 x = PX(bo.x) - 32, y = PX(bo.y) - 32; const u16 t = TA(2, T_DYN + 12) | SILH(hurtSil());
    for (u16 i = 0; i < 4; i++) spr(x + (i & 1) * 32, y + (i >> 1) * 32, SZ(4, 4), t + i * 16);
}
static __attribute__((noinline)) void drawEnemies(void) {      // a part : dans draw(), GCC ralentissait le reste
    const u16 tE = TA(2, T_ENEMY), tX = TA(2, T_ENX - 252); const bool n2 = stageN == 1, n4 = stageN == 3; VDPSprite* o = sp; u16 k = spi;
    for (Enemy *e = en, *const eE = en + enHi; e < eE; e++) if (e->on && e->pat >= 4) {
        const s16 x = e->mx, y = e->my; const u8 hu = e->cel & 0x80; if (hu) e->cel &= 0x7F;
        if (n2 && e->pat >= 146) { sp = o; spi = k; bigEn = 1; for (u16 i = 0; i < 4 && (curBo & 0xF000) == 0x4000; i++) spr(x + 9 - 32 + (i & 1) * 32, y + 9 - 32 + (i >> 1) * 32, SZ(4, 4), (TA(2, T_DYN + 12) | SILH(hu)) + i * 16); o = sp; k = spi; continue; }
        if (e->cels > 1 && ++e->celF >= e->cframes) { e->celF = 0; if (++e->cel >= e->cels) e->cel = 0; }
        if (k >= 80 || (u16)(y + 35) >= 271 || (u16)(x + 19) >= PF + 39) continue;      // memes limites que spr()
        u16 c = e->pat + e->cel; c -= c >= 128 ? 112 : 4; if (n4) c = en4(c);      // 4 a 19 : communs ; 128 et plus : ceux du niveau
        k++; o->y = y + 116; ((u16*)o)[1] = (SZ(3, 3) << 8) | k; o->attribut = ((c < 28 ? tE : tX) + (c << 3) + c) | SILH(hu); o->x = x + 116; o++;
    }
    sp = o; spi = k;
}
static void draw(void) {
    bool dead = missT && missT <= 32;
    if (dead) for (u16 i = 0; i < 8; i++) { s16 gx, gy; const u16 r = 33 - missT; const u8 a = r * 8 + (i << 6); vel(&gx, &gy, i < 4 ? a : -a, i < 4 ? r * 4 : r * 2); spr(px + gx - 16, py + gy - 16, SZ(4, 4), TA(1, T_RING)); }      // quatre anneaux, et quatre a mi-distance qui tournent a l'envers
    plSil = inv && !(stageT & 3); if (over != 1 && !dead) playerSpr(); plSil = FALSE;
    if (power >= 12 && over != 1 && !dead) { u16 t = TA(1, T_POD); spr(px - 14 - 8, py - 8, SZ(2, 2), t); spr(px + 14 - 8, py - 8, SZ(2, 2), t); }
    fogDraw(); gatherDraw(); hitsDraw();
    if (bo.kind) drawBig(); if (bo.kind == B_KURUMI) raysDraw(); else if (bo.kind == B_ELLY) scytheDraw(); else if (bo.kind == B_MARISA) marisaDraw(); else if (bo.kind == B_REIMU) reimuDraw(); else if (bo.kind == B_YUUKA5) y5Draw(); else if (bo.kind == B_YUUKA6) y6Draw(); else if (stageN == EXTRA) xDraw();
    bigEn = 0; if (enHi) drawEnemies();
    if (beamT > BEAM_END) {                      // deux colonnes de sprites 8x32, du bord superieur aux options
        DMA_queueDma(DMA_VRAM, (void*)(beam_mari + ((beamCel() << 1) | (stageT & 1)) * 32), T_BEAM * 32, 64, 2);
        for (s16 y = py - 32; y > -32 && spi < 72; y -= 32) { spr(px - 18, y, SZ(1, 4), TA(1, T_BEAM)); spr(px + 10, y, SZ(1, 4), TA(1, T_BEAM)); }
    }
    if (shotHalf) { u16 h = frame & 1; spi = shots_draw(shots + h, (nShots + 1 - h) >> 1, sp, spi, frame & 4, 40); }
    else spi = shots_draw(shots, nShots, sp, spi, frame & 4, 20);
    sp = spBuf + spi;
    for (Item *i = items, *const iE = items + itHi; i < iE; i++) if (i->on) spr(PX(i->x) - 8, PX(i->y) - 8, SZ(2, 2), TA(1, T_ITEM + i->type * 4));
    explDraw(); bo.hurt = 0;
}
static bool dotOff;                            // ecran en train de s'eteindre
static void hitboxSprite(void) {                // point permanent, anneau pulse si une boulette approche
    static u16 alert; VDPSprite* s = spBuf;
    if (ctx.near) alert = 10; else if (alert) alert--;
    u16 f = alert ? 1 + ((frame >> 2) & 1) : 0;
    s->y = over == 1 || missT || dotOff ? 0 : py - 8 + 128; ((u16*)s)[1] = (SZ(2, 2) << 8) | 1;
    s->attribut = 0x8000 | TA(1, T_HITBOX + f * 4); s->x = px - 8 + 128;
}
// Panneau de droite : lettrage et symboles d'origine (gen/hud.py), palette 1. Barres de 56 ou 80 pixels, cinq symboles de 11 pixels, chiffres de 8x16.
#include "hud_data.h"
#define T_ICONS (T_UI + 110)                    // 2 x 14 tuiles : vies, bombes
#define T_BARS  2008                            // 7 libres + 7 + 10 tuiles : puissance, ennemi ; 1998-2007 = croix et etoiles (T_FIX de gen/th05.py)
#define T_DIGIT (TILE_FONT_INDEX + 62)          // 20 tuiles
#define T_RANK  (TILE_FONT_INDEX + 82)          // 14 tuiles, a la suite du lettrage
#define HW(t)   (0xA000 | (t))
static u32 barBuf[24 * 8], icoBuf[2][14 * 8];
static void bar(u16 k, u16 v, u16 max, u16 col) {
    static const u8 C[7][2] = {{14, 13}, {3, 2}, {7, 6}, {5, 4}, {15, 7}, {9, 8}, {15, 10}};     // rouge, magenta, bleu, vert, cyan, jaune, blanc : clair et fonce
    u16 w = k == 2 ? 80 : 56, n = v >= max ? w : divu(mulu(v, w) + max - 1, max); u32 hi = C[col][0] * 0x11111111UL, lo = C[col][1] * 0x11111111UL; u32 *d0 = barBuf + k * 56, *d = d0;
    for (u16 i = 0; i < w >> 3; i++, n = n > 8 ? n - 8 : 0) {
        u32 m = n >= 8 ? 0xFFFFFFFF : n ? ~(0xFFFFFFFFUL >> (n * 4)) : 0, bk = 0x11111111 & ~m, h = (hi & m) | bk, l = (lo & m) | bk;
        *d++ = 0x22222222; *d++ = h; *d++ = h; *d++ = h; *d++ = h; *d++ = l; *d++ = l; *d++ = 0x22222222;
    }
    DMA_queueDma(DMA_VRAM, d0, (T_BARS + k * 7) * 32, w << 1, 2);
}
static void put16(u16 t, u16 x, u16 y) { VDP_setTileMapXY(WINDOW, t, x, y); VDP_setTileMapXY(WINDOW, t == HW(1) ? t : t + 1, x, y + 1); }
static void digits(u32 v, u16 n, u16 x, u16 y, bool zero) {      // n chiffres ; zero : garder les zeros de tete
    char s[12]; uintToStr(v, s, n); u16 i = 0; if (!zero) for (; i < n - 1 && s[i] == '0'; i++) put16(HW(1), x + i, y);
    for (; i < n; i++) put16(HW(T_DIGIT + ((s[i] - '0') << 1)), x + i, y);
}
static void icons(u16 k, u16 n, u16 y) {        // cinq symboles au plus, un nombre au-dela
    u32* d = icoBuf[k]; const u32* s = hud_icons + k * 112; u16 e = (n > 5 ? 1 : n) * 11;
    for (u16 r = 0; r < 2; r++) for (u16 i = 0, w = e; i < 7; i++, w = w > 8 ? w - 8 : 0) { u32 m = w >= 8 ? 0xFFFFFFFF : w ? ~(0xFFFFFFFFUL >> (w * 4)) : 0; for (u16 l = 0; l < 8; l++) *d++ = (*s++ & m) | (0x11111111 & ~m); }
    DMA_queueDma(DMA_VRAM, icoBuf[k], (T_ICONS + k * 14) * 32, 224, 2);
    for (u16 i = 0; i < 14; i++) VDP_setTileMapXY(WINDOW, HW(T_ICONS + k * 14 + i), 33 + i % 7, y + i / 7);
    if (n > 5) digits(n, 2, 36, y, FALSE);
}
static u32 hudOld[16];                          // un compteur n'est redessine que s'il a change
static bool hudNew(u16 i, u32 v) { if (hudOld[i] == v) return FALSE; hudOld[i] = v; return TRUE; }
#include "bonus.h"
static u32 scVu;                                // score affiche : rattrape le vrai peu a peu, comme score_update_and_render()
static void scoreRoll(void) {
    static u16 der; u32 r = score - scVu; if (score < scVu || over == 1) { scVu = score; r = 0; } if (!r) { der = 0; return; }
    u16 d = r >= 61110UL * 32 ? 61110 : r >> 5; d -= modu(d, 10); if (d < 10) d = 10; if (d < der) d = der; der = d; const u32 q = (u32)d << (NBUL < 80 ? 2 : 4); scVu += r < q ? r : q;      // un trente-deuxieme du reste par image, de 10 a 61110, sans jamais ralentir ; appele a chaque affichage
}
static void hud(void) {                         // une ligne par image au plus : cout constant
    u16 v; static u16 cur; if (!(frame & (NBUL < 80 ? 3 : 15))) scoreRoll();      // ecran charge : score affiche toutes les 16 images
    switch (frame & 15) {
    case 0: case 4: case 8: case 12: if (hudNew(0, scVu)) digits(scVu, 8, 31, 6, TRUE); break; case 14: { u32 t = max(hiTop, scVu); if (hudNew(8, t)) digits(t, 8, 31, 2, TRUE); break; }
    case 1: case 5: case 9: case 13: { u16 m = bo.kind && bo.hpMax ? bo.hpMax : 1; v = bo.kind && !(bo.kind == B_MID && !bossPhase) && bo.hp > 0 ? bo.hp : 0;      // se remplit peu a peu, comme l'original
        v = v >= m ? 128 : v ? divu(mulu(v, 128), m) + 1 : 0; cur = cur + 4 < v ? cur + 4 : v; static const u8 H[5] = {0, 1, 4, 5, 6}; if (hudNew(1, cur)) bar(2, cur, 128, H[cur >> 5]);      // un cran sur 128 par image
        if (hudNew(10, cur != 0)) for (u16 i = 0; i < 12; i++) VDP_setTileMapXY(WINDOW, cur ? hud_enemy[i] : HW(1), 32 + i % 6, 8 + i / 6);      // legende et barre seulement face a un boss
        if (hudNew(11, cur != 0)) for (u16 i = 0; i < 10; i++) VDP_setTileMapXY(WINDOW, HW(cur ? T_BARS + 14 + i : 1), 29 + i, 10); break; }
    case 2: if (hudNew(2, lives)) icons(0, lives, 13); break;    case 3: if (hudNew(3, bombs)) icons(1, bombs, 11); break;
    case 6: if (hudNew(4, points - points0)) digits(points - points0, 5, 34, 15, FALSE); break; case 7: if (hudNew(5, graze - graze0)) digits(graze - graze0, 5, 34, 19, FALSE); break;
    case 10: if (hudNew(6, dreamV[dream])) digits(mulu(dreamV[dream], 10), 5, 34, 17, FALSE); break;
    case 11: if (hudNew(7, power)) { static const u8 P[10] = {0, 0, 0, 1, 1, 2, 3, 4, 5, 6}; bar(1, power, POWER_MAX, P[shotLevel()]); } break;
    }
}
#include "overlay.h"
// Dialogues : page du niveau en cours dans la langue choisie
static const Page* dlgPage(u16 k) { return lang_dlg[lang][stageN][k]; }
static void textC(const char* s, u16 y) { text(s, (28 - tlen(s)) >> 1, y); }
static void popDraw(void) {                     // le message glisse depuis la droite jusqu'au centre et reste 128 images en tout
    if (!popF) return;
    char b[30]; memcpy(b, popS, popN + 1); if (popV) { b[popN] = ' '; uintToStr(popV, b + popN + 1, 1); }
    s16 n = strlen(b), x = 28 - popF, d = (28 - n) >> 1;
    if (x < d) x = d; if (n > 28 - x) b[28 - x] = 0; text(b, x, 1); if (++popF > 128) popF = 0;
}
static u16 pub0, pub1, pubS;                    // couleurs 0 et 1, defilement de l'image a montrer
static s8 dlgQuake;                             // tremblement a la fin d'un dialogue
static void flush(bool play) {
    sp = NULL; u16 n = spi;
    if (!n) { spBuf[0].y = 0; ((u16*)spBuf)[1] = 0; n = 1; } else ((u16*)&spBuf[n - 1])[1] &= 0xFF00;
    DMA_queueDma(DMA_VRAM, spBuf, VDP_SPRITE_TABLE, n * 4, 2);
    DMA_queueDma(DMA_VRAM, MAPROW0 + 32, VR_A, 28 * 32, 2);
    u16 c0 = flash ? 0x0AAA : tone ? palBuf[0] : pal0, c1 = flash > 2 ? 0x0444 : pal1; if (flash) flash--; if (dimmed) { c0 = dim(c0); c1 = 0; }
    if (play) { pub0 = c0; pub1 = c1; pubS = (pic == P_SHOW ? 0 : -scPix) + (shake ? (shake & 2 ? 2 : -2) : 0); if (shake) { shake--; static u16 hs[2]; hs[0] = hs[1] = !shake ? 0 : shake & 1 ? 2 : -2; DMA_queueDma(DMA_VRAM, hs, 0xC800, 2, 2); } return; }
    VDP_setVerticalScrollVSync(BG_B, dlgQuake - scPix); VDP_setVerticalScrollVSync(BG_A, dlgQuake); PAL_setColor(0, c0); PAL_setColor(1, c1);
}
// Transferts sans figer le Z80 : SGDK l'arrete pendant toute la file DMA, ce qui coupait les echantillons ~1,4 ms par image.
// XGM2 sait attendre de lui-meme (signal IN_DMA) en continuant de jouer ; le delai lui laisse finir un acces au bus deja commence.
extern void flushQueue(u16 num);
static void vblank(void) {
    VDP_waitVBlank(TRUE);
    Z80_enableBusProtection(); waitSubTick(10);
    u16 n = DMA_getQueueSize(); if (n) { u8 inc = VDP_getAutoInc(); flushQueue(n); DMA_clearQueue(); VDP_setAutoInc(inc); }
    Z80_disableBusProtection();
    SYS_doVBlankProcessEx(IMMEDIATELY);         // defilement, etc. (file DMA deja vide)
}
// Pendant le jeu, une image terminee est publiee puis envoyee par l'interruption. Si le calcul est lourd, l'image suivante commence aussitot dans l'autre
// jeu de tampons : le retard d'une image se rattrape sur les autres au lieu de couter un balayage entier. Sinon on attend, sans latence ajoutee.
static DMAOpInfo pubQ2[DMA_QUEUE_SIZE_DEFAULT]; static DMAOpInfo* pubQ = pubQ2;
static volatile u16 pubN; static volatile u8 playing; static u16 pubV0, pubV1, pubVS, pubVB, heat; static u32 t0; static s32 cadence;
static void vint(void) {
    if (playing) {                              // rythme du PC-98 : 56,42 pas de jeu par seconde. L'avance s'accumule ; une image entiere d'avance = un balayage sans rien publier
        if (!IS_PAL_SYSTEM) cadence += 3831;    // 65536 x (1 - 56,42 / 59,92) ; en PAL (49,7 Hz) le jeu est deja plus lent
        if (!pubN) { if (cadence >= 65536) cadence -= 65536; else { dbg[5]++; res.slow++; if (cadence > -65536) cadence -= 65536; } return; }      // image en retard : elle se paie d'abord sur l'avance
        if (cadence >= 65536) { cadence -= 65536; return; }
    }
    if (!pubN) return;
    Z80_enableBusProtection(); waitSubTick(10);
    DMAOpInfo* q = dmaQueues; dmaQueues = pubQ; flushQueue(pubN); dmaQueues = q;
    vu32* c = (vu32*)VDP_CTRL_PORT; vu16* d = (vu16*)VDP_DATA_PORT;
    *(vu16*)c = 0x8F02; *(vu16*)c = 0x8400 | (pubVB >> 13); *c = VDP_WRITE_VSRAM_ADDR(0UL); *d = 0; *d = pubVS; *c = VDP_WRITE_CRAM_ADDR(0UL); *d = pubV0; *d = pubV1; *(vu16*)c = 0x8F00 | VDP_getAutoInc();
    Z80_disableBusProtection(); pubN = 0;
}
static u32 now(void) {                          // temps en lignes, compte depuis le debut des VBlank
    const u16 T = IS_PAL_SYSTEM ? 313 : 262; u16 t, v; do { t = vtimer; v = GET_VCOUNTER; } while (t != (u16)vtimer);
    return mulu(t, T) + (v >= 224 ? v - 224 : v + T - 224);
}
static void hard(void) { while (pubN); playing = FALSE; }       // avant tout acces direct au VDP : plus rien en attente
static void endPlay(void) {
    u32 e = now(); u16 T = IS_PAL_SYSTEM ? 313 : 262, l = (u16)(e - t0); if (l > 600) l = 600;
    u16 c = divu(mulu(l, 100), T); dbg[0] = c; dbg[1] = NBUL; dbg[2] = spi; dbg[3] = ctx.overwritten;
    if (c >= 88) heat = 60; else if (heat) heat--;
    while (pubN);                               // l'image precedente attend encore son balayage
    DMAOpInfo* q = dmaQueues; dmaQueues = pubQ; pubQ = q; u16 n = DMA_getQueueSize(); DMA_clearQueue();
    pubV0 = pub0; pubV1 = pub1; pubVS = pubS; pubVB = pubB; pubN = n; playing = TRUE;
    mapP = mapP == mapbuf[0] ? mapbuf[1] : mapbuf[0]; ctx.map = MAPROW0 - 1; spBuf = spBuf == spBuf2 ? vdpSpriteCache : spBuf2;
    if (!heat) while (pubN);
    if (slowMo) { hard(); u16 v = vtimer; while (vtimer == v); lastV = vtimer; } t0 = now(); frame++; JOY_update(); joyOld = joy; joy = JOY_readJoypad(JOY_1);
}
static void endFrame(void) {                    // hors du jeu : tout se fait dans le VBlank, en attendant
    hard();
    u16 v = GET_VCOUNTER, late = (u16)vtimer - lastV; // charge : lignes ecoulees depuis le debut du VBlank
    u16 lines = v >= 224 ? v - 224 : v + (IS_PAL_SYSTEM ? 89 : 38);
    dbg[0] = (late ? 100 : 0) + (lines * 100) / (IS_PAL_SYSTEM ? 313 : 262);
    dbg[1] = NBUL; dbg[2] = spi; dbg[3] = ctx.overwritten; if (late) { dbg[5]++; res.slow++; }
    vblank(); lastV = vtimer; frame++; t0 = now();
    joyOld = joy; joy = JOY_readJoypad(JOY_1);
}
static void hudRank(void) { VDP_loadTileData(hud_rank + recRank() * 112, T_RANK, 14, DMA); for (u16 i = 0; i < 7; i++) put16(HW(T_RANK + (i << 1)), 31 + i, 26); }
static void hudInit(void) {
    VDP_setTextPlane(WINDOW); VDP_setTextPalette(PAL0);
    VDP_loadTileData(ui_tiles, T_UI, 110, DMA); VDP_loadTileData(hud_digits, T_DIGIT, 20, DMA);
    VDP_loadTileData(hud_tiles, TILE_FONT_INDEX, sizeof hud_tiles / 32, DMA);      // a la place de la police simple
    for (u16 y = 0, i = 0; y < 28; y++) for (u16 x = 28; x < 40; x++) VDP_setTileMapXY(WINDOW, hud_map[i++], x, y);
    for (u16 i = 0; i < 7; i++) { VDP_setTileMapXY(WINDOW, HW(T_BARS + 7 + i), 32 + i, 22); }
    hudRank();
}
static void screenInit(void) {                  // ecran de jeu ; rappele apres la fin du jeu
    VDP_setHilightShadow(FALSE);
    VDP_setScreenWidth320(); VDP_setPlaneSize(32, 32, FALSE);
    VDP_setBGAAddress(VR_A); VDP_setWindowAddress(VR_WIN); VDP_setBGBAddress(VR_B);
    VDP_setHScrollTableAddress(0xC800); VDP_setSpriteListAddress(0xCC00);
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE); VDP_setHorizontalScroll(BG_A, 0); VDP_setHorizontalScroll(BG_B, 0);
    VDP_fillTileMapRect(WINDOW, HW(1), 28, 0, 12, 28);     // tuile systeme 1 = couleur 1 pleine
    VDP_setWindowOnRight(6); VDP_setWindowOnTop(0);
    VDP_loadTileData(gfx_tiles, TILE_USER_INDEX, GFX_NUM_TILES, DMA);
    palStage(0); static const u16 noir[64] = {0}; PAL_setColors(0, noir, 64, CPU); VDP_setTextPriority(1);      // reste noir : les plans montrent encore les cartes de l'ecran precedent ; oeil() puis loadStage() mettent les couleurs
    memset(hudOld, 0xFF, sizeof hudOld); ctx.arr = bullets; ctx.map = MAPROW0 - 1; hudInit(); curPl = curBo = 0xFFFF;
}
#define SLOT_T(s) (T_SLOT + (s) * 75)
static void slotReset(void);
#include "dialogue.h"
// Tuiles des boulettes orientees dans le plan A : les familles demandees prennent une des places de 75 tuiles, la plus anciennement utilisee
static u16 slotMap[NDIRK][512]; static u8 slotK[3];
u32 ktab[NDIRK * 32];                           // cases du plan A par type de kunai (famille, direction) : voir bullets.s ; pas plus de familles que necessaire, la memoire vive manque
static void ktSet(u16 k) { u32 v = ctx.dtab[k] ? 0x80000000 | ((u32)ctx.dtab[k] & 0xFFFFFF) : 0, d = v ? 32 : 0; v |= 0x01000000UL << k; for (u32 *p = ktab + (k << 5), *e = p + 32; p < e; p++) { *p = v; v += d; } }
static void slotReset(void) {
    memset(ctx.dtab, 0, sizeof ctx.dtab); memset(ctx.duse, 0, sizeof ctx.duse); slotK[0] = slotK[1] = slotK[2] = 0xFF; for (u16 k = 0; k < NDIRK; k++) ktSet(k); ctx.dtab[CROSS] = fix_map; ctx.dtab[STAR5] = fix_map + 16; ctx.lasN = 0;
}
static void slotUpdate(void) {                  // une famille chargee par image au plus
    u16 want = 0xFF, n = NDIRK;      // deux places suffisent : la troisieme ne servait jamais
    for (u16 k = 0; k < NDIRK; k++) if (ctx.duse[k].on) { ctx.duse[k].on = 0; ctx.duse[k].last = frame; if (!ctx.dtab[k]) want = k; }
    if (want == 0xFF) return;
    u16 b = 0xFF, age = 0;
    for (u16 i = 0; i < n; i++) { u16 a = slotK[i] == 0xFF ? 0xFFFF : (u16)(frame - ctx.duse[slotK[i]].last); if (a > age) { age = a; b = i; } }
    if (b == 0xFF) return;                      // toutes en service
    if (slotK[b] != 0xFF) { ctx.dtab[slotK[b]] = NULL; ktSet(slotK[b]); }
    slotK[b] = want; u16 g = want, t = SLOT_T(b); const u16* q = dirk_map + g * 512; u16* d = slotMap[b];
    for (u16 i = 0; i < 512; i++) { u16 v = *q++; *d++ = v ? v + t : 0; }
    DMA_queueDma(DMA_VRAM, (void*)(dirk_tiles + g * 600), t * 32, 1200, 2); ctx.dtab[want] = slotMap[b]; ktSet(want);
}
#include "bomb_data.h"
#include "bomb.h"
static void runBullets(void) {
    slotUpdate(); ctx.resDir = min(ctx.lasN, 32); ctx.lasN = 0;
    youngUpdate(); ctx.px = FX(px + 4 - 32); ctx.py = FX(py + 4 - 32); ctx.near = ctx.hit = ctx.graze = 0; ctx.inv = inv;
    static u16 want; const u16 k = ctx.satIndex >= ctx.satMax ? ctx.satMax : ctx.need + 2; want = k > want ? k : want ? want - 1 : 0;      // sprites gardes pour les chevauchements, selon l'image precedente : monte d'un coup, redescend d'un par image, sinon les kunais trembleraient entre sprite et plan
    ctx.need = 0; ctx.reserve = max(want, 14); ctx.flip = frame & 1;
    ctx.sat = spBuf + 1; ctx.satIndex = 1; ctx.satPrio = 78 - min(others, 60); ctx.satMax = ctx.satPrio - min(ctx.prio + 2, 14); ctx.prio = 0;      // sprite 0 = hitbox, devant tout ; pres du joueur, sprites d'abord : places que les autres boulettes ne prennent pas
    u16 n = ctx.count; ctx.arr = young; ctx.count = ny; bullets_run();
    ctx.arr = bullets; ctx.count = n; bullets_run();
}
typedef struct { const u8 *mus, *musBoss; u16 midT; void (*midStart)(void); void (*midUpdate)(void); void (*bossStart)(void); void (*bossUpdate)(void); } StageRun;
static const StageRun runs[N_STAGES] = {
    {mus_stage, mus_orange, 3100, mid1Start, mid1Update, orangeStart, orangeUpdate},
    {mus_stage2, mus_kurumi, 2600, mid2Start, mid2Update, kurumiStart, kurumiUpdate},
    {mus_stage3, mus_elly, 1600, mid3Start, mid3Update, ellyStart, ellyUpdate},
    {mus_stage4, mus_reimu, 2800, mid4Start, mid4Update, boss4Start, boss4Update},      // mus_marisa quand on joue Reimu, voir playStage
    {mus_stage5, mus_yuuka5, 0xFFF0, NULL, NULL, yuuka5Start, yuuka5Update},
    {mus_stage6, mus_yuuka6, 0xFFF0, NULL, NULL, yuuka6Start, yuuka6Update},
    {mus_stage7, mus_mugetsu, 5400, midxStart, midxUpdate, mugetsuStart, mugetsuUpdate},      // Extra : Mugetsu, puis Gengetsu
};
// Partie perdue : jeu fige et assombri, la musique continue. Regles de TH04 : 3 continues, reprise sur place, score a zero, puissance au minimum
// mais 5 objets "pleine puissance" (ceux que l'original lache a la derniere vie). Vrai = on continue.
static void blackOut(void) {                    // fin du dernier niveau : l'ecran entier s'eteint
    hard(); static u16 c[64]; PAL_getColors(0, c, 64); for (u16 k = 0; k < 8; k++) { for (u16 i = 0; i < 64; i++) { u16 o = 0; for (u16 h = 1; h <= 9; h += 4) { u16 v = (c[i] >> h) & 7; if (v) o |= (v - 1) << h; } c[i] = o; } DMA_queueDma(DMA_CRAM, c, 0, 64, 2); for (u16 w = 0; w < 8; w++) endFrame(); }
}
#define PLACES 10                               // lignes du tableau des scores
static u16 stageLast(void); static u16 hiInsert(const char* name, u8 stage); static void hiSave(void);      // menu.h
static void goShow(void) { seUpdate(); DMA_queueDma(DMA_VRAM, MAPROW0 + 32, VR_A, 28 * 32, 2); endFrame(); }
static void goBase(void) { u16* c = mapP; memcpy(c, c == mapbuf[0] ? mapbuf[1] : mapbuf[0], sizeof mapbuf[0]); }      // l'image figee, boulettes comprises
static void goWipe(bool open) {                 // sub_F906 et sub_F896 : des carres se ferment en 32 images, se rouvrent en 36 ; les boulettes, dans le meme plan, sont couvertes a mi-parcours
    for (u16 f = 0; f < (open ? 36 : 33); f++) {
        s16 k = open ? 8 - (f >> 2) : f >> 2; if (k > 7) k = 9; if (!(f & 3) && k && k < 8) ovPut(ov_fade[k], ovFade, 1);
        goBase(); u16 v = k >= 8 ? 0x8001 : ovFade; if (k >= 8 || k) { u16* m = MAPROW0 + 32; for (u16 y = 0; y < 28; y++, m += 4) for (u16 x = 0; x < 28; x++, m++) if (k > 3 || !*m) *m = v; }
        goShow();
    }
}
static u16 goT(u16 i) { return 0x6000 | (i < 6 ? ovSpark[i] : 0x8000 | ovTile(ovN + i - 6)); }      // places libres : etincelles des titres, puis la fin des trous ; palette 3 : ses couleurs ne servent qu'aux silhouettes
static u16 goText(u16 k, const char* s, u16 x, u16 y, bool on) {      // en vert (k : premiere tuile) ; on : en negatif sur fond vert, comme TX_REVERSE ; les cinq langues : lettres de fontT
    u16* m = MAPROW0 + (y + 1) * 32 + x; for (; *s; s++, m++) if (*s != ' ') *m = on ? goT(k++) : fontT[*s - 32]; return k;
}
static u16 goTiles(u16 k, const char* s, bool neg) {
    TileSet* ts = fontGet(); const u32* p = (const u32*)ts->tiles; const Accent* a = lang_acc[lang]; u32 (*t)[8] = (u32 (*)[8])ePix;
    for (; *s; s++) if (*s != ' ') {
        const u32* g = p + (*s - 32) * 8; for (const Accent* q = a; q && q->c; q++) if (q->c == *s - 32) g = q->t;
        u32* d = t[k]; if (neg) for (u16 y = 0; y < 8; y++) { u32 m = g[y]; m |= m >> 1; m |= m >> 2; m &= 0x11111111; d[y] = 0x44444444 ^ (m * 5); } else glyphShade(g, d, 4);
        ovPut(d, goT(k++), 1);
    }
    MEM_free(ts); return k;
}
static bool gameOver(void) {                    // sub_E541 et sub_E67A : fermeture, ecran assombri de moitie, le G traverse l'ecran et revient, puis le menu de continue
    if (stageN == 5) { XGM2_fadeOutAndStop(68); blackOut(); return FALSE; }      // perdu au dernier niveau : mauvaise fin, sans game over ni continue
    picOff(); hard(); u16 old[64], dim[64], left = stageN == EXTRA ? 0 : CONTINUES - contN, cur = left ? 0 : 1; const char* s = tx(K_OVER); char g[2] = {*s, 0};
    PAL_getColors(0, old, 64); for (u16 i = 0; i < 64; i++) dim[i] = i == 1 || i == 15 ? old[i] : (old[i] >> 1) & 0x0666;
    dim[48 + 4] = 0x00E0; dim[48 + 1] = 0; ovMode = OV_NONE; dbg[7] = 0xBE00;
    goWipe(FALSE); DMA_queueDma(DMA_CRAM, dim, 0, 64, 2); goWipe(TRUE);
    s16 e = (28 - (s16)strlen(s)) >> 1; for (s16 x = 27; x > 2; x--) { goBase(); text(g, x, 12); goShow(); } for (s16 x = 2; x < e; x++) { goBase(); text(g, x, 12); goShow(); }
    goBase(); textC(s, 12); dbg[7] = left ? 0xBE01 : 0xC000; do goShow(); while (joy & (BTN_OK | BTN_BOMB)); do goShow(); while (!(joy & ~joyOld & (BTN_OK | BTN_BOMB)));
    if (left) {
        dbg[7] = 0xBE02; const char *y = tx(K_YES), *n = tx(K_NO); char c[20]; strcpy(c, tx(K_CRED)); u16 l = strlen(c); c[l] = ' '; c[l + 1] = '0' + left; c[l + 2] = 0; u16 kn = goTiles(0, y, TRUE), kc = goTiles(kn, n, TRUE), kz = goTiles(kc, c, FALSE); (void)kz;
        for (u16 pr = 0; !(pr & BTN_OK);) {
            goBase(); textC(tx(K_CONT), 10); goText(0, y, (28 - strlen(y)) >> 1, 13, !cur); goText(kn, n, (28 - strlen(n)) >> 1, 15, cur); goText(kc, c, (28 - strlen(c)) >> 1, 22, TRUE);
            dbg[7] = 0xC000 | left; goShow(); pr = joy & ~joyOld; if (pr & (BUTTON_UP | BUTTON_DOWN)) cur ^= 1; if (pr & BTN_SLOW) { cur = 1; break; }
        }
    }
    dbg[7] = 0xBE02; goWipe(FALSE);
    if (cur) { XGM2_fadeOutAndStop(68); blackOut(); return FALSE; }
    DMA_queueDma(DMA_CRAM, old, 0, 64, 2); goWipe(TRUE); goBase(); hard(); if (!slowOn && hiInsert("CONTINUE", stageN + 1) < PLACES) { hiSave(); lastV = vtimer; } contN++; res.best = max(res.best, score); score = contN; lives = LIVES0; bombs = BOMBS0; power = 1; dream = 0; extN = 0; over = 0; respawn(); clearT = 0; inv = 152; slotReset();
    DMA_queueDma(DMA_CRAM, old, 0, 64, 2); endFrame(); joyOld = joy; lastV = vtimer; return TRUE;
}
// Pause : l'image reste en place sous le menu. Haut ou bas change de choix, le tir valide, Start reprend toujours. Vrai = retour a l'ecran titre, sans enregistrer le score.
static void pzText(u16 k, u16 y, bool on) {
    const char* s = tx(P_PAUSE + k); u16 n = tlen(s), *m = MAPROW0 + (y + 1) * 32 + ((28 - n) >> 1);
    for (u16 i = 0; i < n; i++, m++) { *m = lang == JP ? 0x8000 | ovTile(ovJ + k * 2 + i + (on ? 6 : 0)) : on ? fontT[s[i] - 32] : ovY[s[i] - 32]; if (on) m[32] = ovLine; }
}
static bool pauseMenu(void) {
    hard();                                     // la musique et les bruitages en cours continuent, comme dans l'original
    u16 *cur = MAPROW0, *old = cur - mapP + (mapP == mapbuf[0] ? mapbuf[1] : mapbuf[0]), k = 0, pr; joyOld = joy;
    const u16 y0 = ovMode == OV_TITLE ? 6 : 11;       // au-dessus du titre du niveau quand il est affiche
    do {
        memcpy(cur + 32, old + 32, 28 * 64); pzText(0, y0, FALSE); pzText(1, y0 + 2, !k); pzText(2, y0 + 4, k);
        dbg[7] = 0xB000 | k; DMA_queueDma(DMA_VRAM, cur + 32, VR_A, 28 * 32, 2); endFrame();
        pr = joy & ~joyOld; if (pr & (BUTTON_UP | BUTTON_DOWN)) k ^= 1; if (pr & BUTTON_START) k = 0;
    } while (!(pr & (BUTTON_START | BTN_SHOT)));
    joyOld = joy; if (!k) return FALSE;
    XGM2_stop(); blackOut(); quitG = 1; return TRUE;
}
// Demos de TH04 : les touches enregistrees par ZUN sont rejouees (gen/demos.py) ; une touche quelconque les arrete, comme dans l'original
#include "demo_data.h"
const u8* demoP; static u16 demoC;
static bool demoStep(void) {                    // vrai si la demo s'arrete ; sinon remplace la manette
    if (joy) return TRUE;
    if (!demoC) { if (!*demoP) return TRUE; demoC = *demoP; demoP += 2; } demoC--; const u8 k = demoP[-1];
    joy = (k & 1 ? BUTTON_UP : 0) | (k & 2 ? BUTTON_DOWN : 0) | (k & 4 ? BUTTON_LEFT : 0) | (k & 8 ? BUTTON_RIGHT : 0) | (k & 16 ? BTN_BOMB : 0) | (k & 32 ? BTN_SHOT : 0) | (k & 64 ? BTN_SLOW : 0); return FALSE;
}
#include "oeil.h"
static void xTitle(void) { ovBossTitle(tx(X_INN)); }
static bool playStage(u16 n) {                  // vrai si le niveau est termine
    const StageRun* R = &runs[n]; points0 = points; graze0 = graze;
    memset(en, 0, sizeof en); memset(items, 0, sizeof items); explReset(); memset(gath, 0, sizeof gath); fogClear(); decN = 0; memset(circ, 0, sizeof circ); memset(hits, 0, sizeof hits); memset(spk, 0, sizeof spk); gatherInit(); nShots = 0;
    stageT = 0; bombT = 0; others = 20; bossPhase = 0; over = quitG = 0; u16 endT = 0, state = 0, deadT = 0;
    missT = lockT = 0; clearT = pull = 0; dropN = random() & 15; popF = 0; memset(pn, 0, sizeof pn); pnK = 0; kills = 0; flash = 0; bo.kind = B_NONE; bo.dying = 0; testJump = 0; seCur = seF = 0; pellet = KIND(SMALL, BLUE);
    if (n >= 3) maxB = 240;                      // a partir du niveau 4, comme en Hard et dans l'Extra
    ctx.count = ny = 0; ctx.overwritten = 0; dbg[5] = 0; resetPlayer(); hard(); ovBlack(); oeil(n); ovBlack(); loadStage(n); ovLoad(); if (!demoN) jLoad(stage_titles[lang][titleRow()][0]); jLoad(stage_titles[lang][titleRow()][1]); ovMode = OV_IN; ovF = 0; dimmed = FALSE; slowMo = shake = 0; VDP_setHorizontalScroll(BG_A, 0); VDP_setHorizontalScroll(BG_B, 0); shotPhase = 0; slotReset(); VDP_loadTileData(fix_tiles, 1998, sizeof fix_tiles / 32, DMA);
    beamT = 0; VDP_loadTileData(chr_tiles + (chr * 2 + shotType) * 160, T_SHOT, 20, DMA); VDP_loadTileData(hit_tiles + chr * 64, T_HIT, 8, DMA); VDP_loadTileData(dir_tiles, T_DIR, 36, DMA); pal0 = st0->pal0;
    if (n == 4) y5StarsInit(); else if (n == 5) y6Init();
    wave = st0->waves; if (!demoN) mPlay(!n && chr == MARISA ? mus_stage1b : R->mus); endFrame(); joyOld = joy; lastV = vtimer;      // endFrame : applique les defilements laisses par les menus
    while (TRUE) {
        if (demoN && demoStep()) return FALSE;
        u16 pr = joy & ~joyOld;
        if ((pr & BUTTON_START) && over != 1 && pauseMenu()) return FALSE;
        touch = FALSE;
        if (!over) {
            stageT++; if (!state) res.std++; if (!modu(stageT, lives >= 9 ? 1000 : 5500 - 500 * lives)) perf(1); if (state == 0) bgScroll();
            if (testJump == 1 && R->midStart) { testJump = 0; while (stageT < R->midT) { stageT++; bgScroll(); if (!(stageT & 15)) DMA_flushQueue(); } while (wave->frame < R->midT) wave++; }
            if (testJump == 2) { testJump = 0; while (!scEnd) { stageT++; bgScroll(); DMA_flushQueue(); } wave = st0->waves; while (wave->frame <= stageT) wave++; bo.kind = B_NONE; }
            if (n == 3 && !state) en4Tiles();
            if ((stageT == R->midT || (n == 3 && stageT == 5600)) && state == 0) { R->midStart(); curBo = 0xFFFF; }
            while (wave->frame <= stageT && wave->frame != 0xFFFF) { if (bo.kind != B_MID && wave->frame == stageT) spawnEnemy(wave); wave++; }
            if (state == 0 && scEnd && !bo.kind) {  // fin du defilement : boss
                state = 1; R->bossStart(); curBo = 0xFFFF; others = 20;
                const u8* mb = n == 3 && chr == REIMU ? mus_marisa : R->musBoss; if (!dialog(dlgPage(chr * 2), mb)) mPlay(mb); lastV = vtimer; dbg[5] = 0; ovBossTitle(NULL);
            }
        }
        if (over != 1) player();
        enemies();
        if (bo.kind == B_MID) R->midUpdate(); else if (bo.kind) R->bossUpdate();
        gatherUpdate(); fogUpdate();
        if (over == 2) {                        // dialogue de fin, puis bonus : la partie continue, assombrie ; 416 images plus tard, fondu vers le niveau suivant
            hard(); dialog(dlgPage(n == 4 && stageLast() == 4 ? 4 + chr : chr * 2 + 1), NULL);
            if (n == 4 && stageLast() == 4) { XGM2_fadeOutAndStop(60); blackOut(); return TRUE; }      // mauvaise fin : pas de bonus, comme l'original
            over = 3; endT = 0; lastV = vtimer; stageBonus(n, min(points - points0, 999), graze - graze0, beaten); dimAll(); ovMode = OV_NONE;
            if (lang == JP) { slotReset(); jReset(SLOT_T(0), 0); for (u16 i = 0; i < blN; i++) jLoad(bl[i]); }
        }
        dotOff = ovMode == OV_OUT || ovMode == OV_BLACK; map_clear(MAPROW0); bombPic();
        if (stageN == 5) y6Avant();      // lasers du niveau 6 : avant les boulettes
        runBullets(); pnDraw(); popDraw(); decDraw(); circDraw(); gatherDots(); kurumiRing(); if (bo.kind == B_YUUKA5) y5Plane(); else if (stageN == 5) y6Plane(); hitboxSprite();
        if (ctx.graze && !over && !inv && graze - graze0 < 999) { ctx.graze = min(ctx.graze, 999 - (graze - graze0)); graze += ctx.graze; for (u16 i = min(ctx.graze, 2) * 2; i--;) spark(FX(px), FX(py), rnd(), 0); PTS(mulu(ctx.graze, stageN == EXTRA ? 2560 : RK(100, 250, 400, 500))); }
        sp = ctx.sat; spi = ctx.satIndex; dynTiles(); draw(); others = spi - ctx.satIndex; if (pic == P_SHOW) bombSprites(); fxDraw(); if (stageN == 4) y5Stars();
        if ((ctx.hit || touch) && !inv && !triche && !over && !missT) hitPlayer();
        if (over == 3) {
            for (u16 i = 0; i < blN; i++) if (blY[i] != 22 || (stageT & 8)) text(bl[i], 0, blY[i]);
            endT++; if (endT > 90 && endT < 416 && (pr & BTN_SHOT)) endT = 416;      // le tir abrege l'affichage du bonus
            if (endT == 416) { XGM2_fadeOutAndStop(n >= stageLast() ? 60 : 72); if (n >= stageLast()) { blackOut(); return TRUE; } ovMode = OV_OUT; ovF = 0; }
            if (XGM2_isProcessingFade() && !XGM2_doVBlankFadeProcess()) VBlankProcess &= ~PROCESS_XGM2_FADE_TASK;      // le fondu de la musique avance avec celui de l'ecran
            if (ovMode == OV_BLACK && endT > 416 + 76) { overlay(); flush(TRUE); endPlay(); hard(); while (XGM2_isProcessingFade()) endFrame(); return TRUE; }
        }
        overlay();
        extends();
        if (!recNew && score > hiTop) { recNew = 1; popup("HiScore Entry!!", 0); }
        res.frames++; res.stage[n] = score; dbg[4] = stageT; dbg[7] = (bo.kind << 8) | bossPhase; dbg[6] = bo.hp; seUpdate(); SYS_disableInts(); hud(); if (slowOn && !(stageT & 1) && NBUL >= 24 + playperf + rank * 8) { cadence += 65536; res.slow++; } SYS_enableInts(); flush(TRUE); endPlay();      // Slow Mode : une image sur deux dure un balayage de plus, compte comme ralentissement
        if (over == 1 && ++deadT == 8) { deadT = 0; if (demoN || !gameOver()) return FALSE; }
    }
}
volatile u16 demoNum;
static void playDemo(void) {                    // regles de TH04 : Hard, difficulte dynamique 28, pleine puissance, jamais ralentie ; la musique du titre continue
    static const u8 S[4] = {3, 0, 2, 1}; const u16 d = demoNum & 3, r0 = optRank, c0 = chr, h0 = shotType, n0 = startStage, sl = slowOn; demoNum = d + 1;
    chr = d & 1; shotType = d >> 1; startStage = S[d]; optRank = rank = R_HARD; slowOn = 0; memset(&res, 0, sizeof res); contN = 0; maxB = 240; recNew = 1;
    lives = 2; bombs = 3; graze = 0; score = 0; dream = 0; points = 0; extN = 0; pfItems = pfLost = 0; overflow = 0; playperf = 28; power = POWER_MAX;
    hudRank(); demoN = d + 1; demoP = demo_rec[d]; demoC = 0; frame = 0; joy = joyOld = 0; setRandomSeed(318);
    playStage(startStage); blackOut(); demoN = 0; over = 0; optRank = r0; chr = c0; shotType = h0; startStage = n0; slowOn = sl; joyOld = joy = 0xFFFF;
}
#include "menu.h"
static void game(void) {
    memset(&res, 0, sizeof res); contN = 0; ex6 = startStage == EXTRA; slowOn = optSlow && !ex6; hiTop = hi[recRank()][chr][0].score; rank = ex6 ? R_NORMAL : optRank; maxB = rank >= R_HARD || ex6 ? 240 : MAX_BULLETS; recNew = 0;
    lives = LIVES0; bombs = BOMBS0; graze = 0; score = 0; dream = 0; points = 0; extN = 0; pfItems = pfLost = 0; overflow = 0; playperf = RK(16, 16, 20, 22); power = 1;
    hudRank(); bool fini = TRUE; if (testJump >= 4) contN = testJump - 4;                                  // testJump 4 : droit a la fin du jeu ; 5 : avec un continue
    if (testJump < 4) for (u16 n = startStage; n <= stageLast(); n++) if (!playStage(n)) { if (quitG) { testJump = 0; return; } fini = FALSE; break; }
    testJump = 0; gameEnd(fini);
}
int main(bool hard) { VDP_setEnable(FALSE); screenInit(); PAL_setColor(0, 0); XGM2_loadDriver(TRUE); SYS_setVIntCallback(vint); for (u16 a = 0; a < 256; a++) { v72[a].x = (mul16(sin_tab[a + 64], 167) >> 8) & ~1; v72[a].y = mul16(sin_tab[a], 167) >> 8; } hiLoad(); langLoad(); lastV = vtimer; zunSoft(); tStart(TRUE);
    while (TRUE) {
        if (!title()) continue;
        if (!menuSkip && !selectChara()) { tGarde = TRUE; tStart(FALSE); continue; }
        screenInit(); dbg[7] = 0; game(); over = 0; tStart(TRUE);
    }
    return 0;
}
