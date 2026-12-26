// Explosions des boss de TH04 (explode.cpp, defeat.cpp) : anneaux d'etincelles des changements de phase, grande explosion, defaite des mini-boss. Inclus par main.c, apres hurtBoss().
#define T_RING   T_BOOM                         // grand anneau, 4x4 tuiles, palette 1 ; sert aussi a la mort du joueur
#define T_SMALLX (T_BOOM + 16)                  // petit anneau, 2x2 tuiles, palette 1
enum { ET_CIRCLE, ET_NW_SE, ET_SW_NE, ET_HORIZ, ET_VERT };
static const u8 exR[5][2] = {{11, 11}, {11, 11}, {11, 11}, {13, 7}, {7, 13}}, exO[5] = {0, 32, 224, 0, 0};      // rayons en pixels PC-98 par image ; decalage de l'angle vertical, qui penche l'ellipse
static u8 bigF;                                 // images depuis la grande explosion (eclaircissement), 0 = rien
static struct { u8 t, type; s16 x, y; } big;
static struct { u8 t; s16 x, y, vx[32], vy[32], dx[32], dy[32]; } ex[2];      // 64 points : 32 et leurs symetriques ; 10.6
static void setTone(u16 k);
static __attribute__((noinline, optimize("Os"))) void explSmall(u8 type) {
    const u16 k = ex[0].t ? 1 : 0; ex[k].t = 1; ex[k].x = FX(PX(bo.x) - 8); ex[k].y = FX(PX(bo.y) - 8);
    const s16 rx = mul16(exR[type][0], 112) / 3, ry = mul16(exR[type][1], 112) / 3;      // pixels PC-98 -> 10.6
    for (u16 i = 0; i < 32; i++) { u8 a = i << 2, b = a + exO[type]; ex[k].vx[i] = mul16(sin_tab[a + 64], rx) >> 8; ex[k].vy[i] = mul16(sin_tab[b], ry) >> 8; }
    memset(ex[k].dx, 0, sizeof ex[k].dx + sizeof ex[k].dy); se(SE_BLAST);
}
static void explBig(u8 type) { big.t = 1; big.type = type; big.x = PX(bo.x) - 16; big.y = PX(bo.y) - 16; bigF = 1; }
static void explReset(void) { ex[0].t = ex[1].t = big.t = bigF = 0; }
static NO_INLINE void explDraw(void) {          // en dernier ; si la place manque, une moitie a chaque image
    for (u16 k = 0; k < 2; k++) if (ex[k].t) {
        const u16 odd = frame & 1, all = spi < 16; const s16 cx = ex[k].x, cy = ex[k].y; VDPSprite* o = sp; u16 n = spi;
        s16 *dx = ex[k].dx, *dy = ex[k].dy; const s16 *vx = ex[k].vx, *vy = ex[k].vy;
        for (u16 i = 0; i < 32; i++) {
            s16 a = *dx += *vx++, b = *dy += *vy++; dx++; dy++; if (!all && ((i & 1) == odd)) continue;
            for (u16 s = 0; s < 2; s++, a = -a, b = -b) {
                s16 x = (cx + a) >> 6, y = (cy + b) >> 6; if (n >= 80 || (u16)(x + 15) >= PF + 15 || (u16)(y + 15) >= 224 + 15) continue;
                o->y = y + 128; ((u16*)o)[1] = (SZ(2, 2) << 8) | ++n; o->attribut = TA(1, T_SMALLX); o->x = x + 128; o++;
            }
        }
        sp = o; spi = n; if (++ex[k].t > 32) ex[k].t = 0;
    }
    if (big.t) {
        const s16 rx = divu(mulu(big.t * exR[big.type][0], 7), 12), ry = divu(mulu(big.t * exR[big.type][1], 7), 12);
        for (u16 i = 0; i < 256; i += 16) spr(big.x + (mul16(sin_tab[i + 64], rx) >> 8), big.y + (mul16(sin_tab[(u8)(i + exO[big.type])], ry) >> 8), SZ(4, 4), TA(1, T_RING));
        if (++big.t > 32) big.t = 0;
    }
    if (bigF) { static const u8 K[17] = {0, 4, 0, 4, 0, 4, 0, 4, 4, 3, 3, 2, 2, 1, 1, 0, 0}; setTone(K[bigF]); if (++bigF > 16) bigF = 0; }      // l'image s'eclaircit : 150 une image sur deux, puis 148 a 106
}
static void midRing(void) {                     // mini-boss vaincu : 16 boules sur un cercle, qui se creusent en 128 images
    const u16 f = bo.f, r = min(f, 48) * 7 / 12, t = TA(2, T_ENEMY + min(f >> 4, 7) * 9); const s16 x = PX(bo.x) - 12, y = PX(bo.y) - 12; const u8 a0 = f > 48 ? f - 48 : 0;
    for (u16 i = 0; i < 16; i++) { const u8 a = a0 + (i << 4); spr(x + (mul16(sin_tab[a + 64], r) >> 8), y + (mul16(sin_tab[a], r) >> 8), SZ(3, 3), t); }
}
