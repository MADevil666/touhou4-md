// Tirs ennemis de TH04 : modeles, reglage selon le rang et la difficulte dynamique, ajout, concentration (bullet/add.cpp, tune, gather.cpp). Inclus par main.c.
enum { G_SINGLE = 0, G_SINGLE_A = 1, G_FRND = 0x1A, G_RND = 0x1B, G_RNDV = 0x1C, G_CONE = 0x1D, G_RING = 0x26, G_RING_A = 0x2C, G_SPREAD = 0x2D, G_SPREAD_A = 0x2E, G_STACK = 0x2F, G_STACK_A = 0x30, G_FORCE = 0x40, G_FORCE_A = 0x41 };
enum { BST_PELLET = 1, BST_16, BST_GATHER, BST_CLOUDF, BST_CLOUDB };
enum { REG = 0, SPE = 1, FIXV = 0x80 };             // ordinaire (ralentit au depart), a mouvement special (jamais), vitesse independante de playperf (bit a part : 2, 3, 11 et 15 sont des mouvements de addTurnK)
static u16 playperf = 16;                       // difficulte dynamique de TH04 : 16 au centre
static u16 tune(u16 v) { u16 h = (v & 255) >> 1; v = (mulu(h, playperf) >> 4) + h; return v > 128 ? 128 : v < 8 ? 8 : v; }
enum { R_EASY, R_NORMAL, R_HARD, R_LUNATIC }; static u8 rank = R_NORMAL;        // Normal pendant l'Extra
#define RK(e,n,h,l) (rank == R_NORMAL ? (n) : rank == R_EASY ? (e) : rank == R_HARD ? (h) : (l))
static void tuneT(Tmpl* t) {                     // bullet_template_tune
    const bool stk = t->group == G_STACK || t->group == G_STACK_A, spd = t->group == G_SPREAD || t->group == G_SPREAD_A, rng = t->group == G_RING || t->group == G_RING_A;
    if (stk) { if (playperf >= 24) t->count++; else if (playperf <= 6 && t->count >= 2) t->count--; }
    else if (spd) { if (playperf >= 24) t->count += 2; else if (playperf <= 6 && t->count >= 3) t->count -= 2; }
    else if (rng) { if (playperf >= 24) t->count += 4; else if (playperf >= 20) t->count += 2; else if (t->count >= 5) { if (playperf <= 10) t->count -= 2; if (playperf <= 4) t->count -= 4; } }
    const bool rnd1 = t->group == G_RND, rnd2 = rnd1 || t->group == G_RNDV;
    switch (rank) {
    case R_EASY: if (stk) { t->delta -= t->delta >> 2; if (t->count >= 2) t->count--; } else if (spd) { if (t->count >= 3) t->count -= 2; } else if (rng || rnd1) t->count >>= 1; break;
    case R_HARD:
        if (t->group <= G_SINGLE_A) { t->group = t->group ? G_STACK_A : G_STACK; t->count = 2; t->delta = 6; }
        else if (stk) t->delta += t->delta >> 1; else if (spd) t->count += 2; else if (rng) t->count = min(t->count * 3 / 2, 48); else if (rnd2) t->count += t->count >> 1;
        break;
    case R_LUNATIC:
        if (t->group <= G_SINGLE_A) { t->group = t->group ? G_SPREAD_A : G_SPREAD; t->count = 3; t->delta = 6; }
        else if (stk) { t->delta += t->delta >> 1; t->count++; } else if (spd) t->count += 4; else if (rng) t->count = min(t->count * 2, 48); else if (rnd2) t->count <<= 1;
    }
}
static u16 tCount(const Tmpl* t) { return t->group == G_SINGLE || t->group == G_SINGLE_A || t->group == G_FRND || t->group >= G_FORCE ? 1 : t->count ? t->count : 1; }
static void gatherAdd(s16 X, s16 Y, u16 r, u8 n, s8 da, u8 col, const Tmpl* t);
static bool touch;                              // contact avec un ennemi, un laser ou un tir naissant
static bool onPlayer(s16 x, s16 y) {            // un tir qui part a moins de 4 pixels PC-98 du joueur le touche, et rien n'apparait
    if ((u16)(x - FX(px + 4) + 149) >= 299 || (u16)(y - FX(py + 4) + 149) >= 299) return FALSE;
    touch = TRUE; return TRUE;
}
// n directions exactes, reste de 256 / n reparti comme dans l'original ; a : angle de chaque tir
#define RINGN(n, a, shoot) { const u16 st_ = 256 / (n), re_ = 256 - st_ * (n), c_ = (n); u16 ac_ = 0; for (u16 k_ = c_; k_--;) { shoot; (a) += st_; if ((ac_ += re_) >= c_) { ac_ -= c_; (a)++; } } }
static void add(const Tmpl* t, s16 X, s16 Y, u8 mode) {      // X, Y : unites PC-98, sans ox, oy
    if (t->spawn == BST_GATHER) { gatherAdd(X, Y, SP(64), 8, 2, 9, t); return; }
    if (clearT) { if (clearT > 17) score += mulu(tCount(t), 100); return; }      // tirees pendant un effacement : 100 points chacune
    s16 x = T106(X) + FX(4), y = T106(Y) + FX(4); if ((u16)x >= FX(232) || (u16)y >= FX(232) || onPlayer(x, y)) return;
    u16 v = mode & FIXV ? t->speed : tune(t->speed), n = tCount(t); u8 g = t->group, a = t->angle; const u16 kind = t->spawn == BST_PELLET ? pellet : kindOf(t->pat);
    bool dec = !(mode & SPE) && v < 64 && g != G_STACK && g != G_STACK_A; decN = 0;
    if (t->spawn == BST_CLOUDF || t->spawn == BST_CLOUDB) fogOpen(x, y, t->spawn == BST_CLOUDB ? 3 : 2, kind);
    if (g == G_SINGLE_A || g == G_CONE || g == G_RING_A || g == G_SPREAD_A || g == G_STACK_A || g == G_FORCE_A) a += aim(x - FX(4), y - FX(4));
    switch (g) {
    case G_RND: case G_RNDV: while (n--) addBullet(x, y, a + rnd(), v + (g == G_RNDV && !dec ? rnd() & 31 : 0), kind, dec); break;      // vitesse au hasard perdue si elles ralentissent, comme dans l'original
    case G_FRND: addBullet(x, y, a + rnd(), v, kind, dec); break;
    case G_CONE: while (n--) addBullet(x, y, a - 16 + (rnd() & 31), v, kind, dec); break;
    case G_RING: case G_RING_A: if (n <= 64) { u8 b[64], *q = b; const u16 c = n; RINGN(n, a, *q++ = a) addBurst(x, y, b, c, v, kind, dec); } else RINGN(n, a, addBullet(x, y, a, v, kind, dec)) break;
    case G_SPREAD: case G_SPREAD_A: {           // nombre pair : symetrique autour de l'axe
        if (fogG && mulu(n, t->delta) <= 64) fogDir(a, v);
        u8 q = n & 1 ? 0 : t->delta >> 1, b[64], *p = b; n = min(n, 64); const u16 c = n; if (n & 1) { *p++ = a; n--; q = t->delta; }
        for (; n; n -= 2, q += t->delta) { *p++ = a + q; *p++ = a - q; } addBurst(x, y, b, c, v, kind, dec);
        break; }
    case G_STACK: case G_STACK_A: if (fogG) fogDir(a, v); for (; n--; v += t->delta) addBullet(x, y, a, v, kind, dec); break;
    default: if (fogG) fogDir(a, v); addBullet(x, y, a, v, kind, dec);
    }
    fogClose();
}
// Concentration : un anneau de n points se referme en 32 images ; un tir part alors de son centre s'il y en a un
#define NG 16
#define T_GDOT 9                                // tuile systeme inutilisee : point plein, couleur 14 de la palette (7 rouge en palette 1, 9 bleu pale en palette 2)
static const u32 gDot[8] = {0, 0x00111000, 0x01111100, 0x01111100, 0x01111100, 0x00111000, 0, 0};
static struct { u8 on, n, a, col, fire; s8 da; s16 x, y, r, dr; Tmpl t; } gath[NG]; static u16 gHi;      // rien d'actif a partir de gHi
static void gatherAdd(s16 X, s16 Y, u16 r, u8 n, s8 da, u8 col, const Tmpl* t) {
    for (u16 i = 0; i < NG; i++) if (!gath[i].on) {
        gath[i].on = 1; if (i >= gHi) gHi = i + 1; gath[i].n = n; gath[i].a = 0; gath[i].da = da; gath[i].col = col; gath[i].x = X; gath[i].y = Y; gath[i].r = r; gath[i].dr = r >> 5; gath[i].fire = t != NULL;
        if (t) { gath[i].t = *t; gath[i].t.spawn = BST_PELLET; } return;
    }
}
static void gatherInit(void) { for (u16 k = 0; k < 17; k++) { u16 n = 2 + (k >> 1); for (u16 i = 0; i < n; i++) { s16 dx, dy; vel(&dx, &dy, (i * 64 + 32) / n, (4 + 8 * k) * 7 / 12); cPt[k][i][0] = dx; cPt[k][i][1] = dy; } } }
static void gatherUpdate(void) {
    while (gHi && !gath[gHi - 1].on) gHi--;
    for (u16 i = 0; i < gHi; i++) if (gath[i].on) { gath[i].a += gath[i].da; if ((gath[i].r -= gath[i].dr) < SP(2)) { gath[i].on = 0; if (gath[i].fire) add(&gath[i].t, gath[i].x, gath[i].y, REG); } }
}
static void ringDots(s16 mx, s16 my, s16 r, u16 n, u8 a, u16 at);
static void splashDraw(void) {                  // cercle blanc qui s'ouvre la ou un objet apparait : rayon de 2 a 32 pixels PC-98, par pas de 2
    static s8 pre[15][4][2]; const u16 at = dotAt(15); u8* const m0 = (u8*)(MAPROW0 + 32);      // positions calculees une fois pour toutes ; des 80 boulettes un cercle sur deux par image, des 160 aucun
    if (!pre[14][0][0]) for (u16 t = 1; t < 16; t++) for (u16 k = 0; k < 4; k++) { s16 dx, dy; vel(&dx, &dy, k * (t < 5 ? 32 : 16), t * 7 / 6); pre[t - 1][k][0] = dx; pre[t - 1][k][1] = dy; }
    for (u16 i = 0; i < NSPL; i++) if (spl[i].t) {
        const u16 t = spl[i].t; const s16 mx = spl[i].x, my = spl[i].y; const s8* q = pre[t - 1][0];
        if (NBUL < 80 || (NBUL < 160 && !((frame ^ i) & 1))) for (u16 n = t < 5 ? 2 : 4; n--; q += 2) { const s16 dx = q[0], dy = q[1]; DOT4(mx, my, dx, dy) }
        if (++spl[i].t > 15) spl[i].t = 0;
    }
}
static void ringDots(s16 mx, s16 my, s16 r, u16 n, u8 a, u16 at) {     // n points (multiple de 4) dans le plan A, sans sprite ; pixels MD
    u8* const m0 = (u8*)(MAPROW0 + 32); const u8 st = 256 / n; for (n >>= 2; n--; a += st) {
        s16 dx, dy; vel(&dx, &dy, a, r);
        DOT4(mx, my, dx, dy)
    }
}
static u16 gDotAt(u8 c) { return c == 6 ? TA(1, T_GDOTS) : c == 8 ? TA(2, T_GDOTS) : c == 9 ? TA(1, T_GDOTS + 1) : c == 15 ? TA(3, T_GDOTS + 1) : c == 14 ? TA(1, T_GDOTS + 2) : TA(1, T_GDOT); }
static void dotTiles(void) {                    // le meme dessin en plusieurs couleurs
    static const u8 C[8] = {7, 14, 13, 2, 3, 8, 9, 12}, G[4] = {14, 13, 7, 12}; u32 t[8];
    for (u16 k = 0; k < 8; k++) { for (u16 i = 0; i < 8; i++) t[i] = (i == 1 || i == 2) ? 0x00100000UL * C[k] + 0x01000000UL * C[k] : 0; VDP_loadTileData(t, k ? T_CDOTS + k - 1 : T_CDOT, 1, CPU); }
    for (u16 k = 0; k < 4; k++) { for (u16 i = 0; i < 8; i++) t[i] = gDot[i] * G[k]; VDP_loadTileData(t, k ? T_GDOTS + k - 1 : T_GDOT, 1, CPU); }
    VDP_loadTileData(x2_tile, T_X2, 1, CPU);
}
static void entreeCercles(s16 X, s16 Y, u16 d, u8 c1, u8 c2) {      // arrivee d'Orange et de Kurumi : trois cercles qui se referment, un pixel de rayon par demi-image
    const s16 r = mulu(d, 298) >> 8; const u16 n = r > 60 ? 128 : r > 24 ? 64 : r > 10 ? 32 : 8;
    for (u16 i = 0; i < 3; i++) ringDots(PX(X), PX(Y), r + i * 7 / 2, n, i * (256 / n) / 3, dotAt(i ? c2 : c1));
}
static void gatherDots(void) { splashDraw(); for (u16 i = 0; i < gHi; i++) if (gath[i].on && gath[i].n > 8) ringDots(PX(gath[i].x), PX(gath[i].y), PX(gath[i].r), gath[i].n, gath[i].a, dotAt(gath[i].col)); }
static void gatherDraw(void) {                  // au-dela de deux anneaux, un point sur deux a chaque image
    u16 c = 0; for (u16 i = 0; i < gHi; i++) if (gath[i].on && gath[i].n <= 8) c++;
    if (c) for (u16 i = 0; i < gHi; i++) if (gath[i].on && gath[i].n <= 8) {
        const s16 X = PX(gath[i].x) - 3, Y = PX(gath[i].y) - 3; const u16 at = gDotAt(gath[i].col);
        for (u16 k = 0; k < 2; k++) {
            if (c > 2 && ((frame ^ i ^ k) & 1)) continue;
            s16 a, b; vel(&a, &b, gath[i].a + (k << 5), PX(gath[i].r)); for (u16 q = 0; q < 4; q++) { if ((u16)(X + a + 8) < PF + 8 && (u16)(Y + b + 8) < PF + 8) spr(X + a, Y + b, SZ(1, 1), at); s16 t = a; a = -b; b = t; }
        }
    }
}
