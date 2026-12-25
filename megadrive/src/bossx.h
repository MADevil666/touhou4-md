// Niveau Extra : mini-boss, Mugetsu, puis Gengetsu. Phases, points de vie et motifs de TH04 (midbossx_update, mugetsu_update, gengetsu_update). Inclus par main.c.
#include "bossx_data.h"
static bool dialog(const Page* p, const u8* mus); static const Page* dlgPage(u16 k); static void mPlay(const u8* m), endFrame(void), flush(bool play), hud(void), setTone(u16 k), hard(void), playerSpr(void), xTitle(void);
static u16 curBo;
#define xORG(ax, ay) const s16 X = bo.x + SP(ax), Y = bo.y + SP(ay)
static s16 xRndX(void) { return bo.x - SP(32) + (random() & 1023); }           // point au hasard autour du boss
static s16 xRndY(s16 h) { return bo.y - SP(h) + (random() & 511); }
static void xTurn(s16 X, s16 Y, u8 a, u8 v, s8 turn, u8 pat, u8 mode) {
    if (clearT) { if (clearT > 17) score += 100; return; }
    const s16 x = T106(X) + FX(4), y = T106(Y) + FX(4); if ((u16)x < FX(232) && (u16)y < FX(232) && !onPlayer(x, y)) addTurnK(x, y, a, v, turn, kindOf(pat), mode);
}
// ------------------------------------------------------------------ mini-boss : invincible, tourne autour du haut du terrain, puis se balance et lache ses objets ; bossPhase reste a 0
static s16 mxR; static u8 mxA, mxP;
static void midxStart(void) {
    memset(&bo, 0, sizeof bo); bo.kind = B_MID; bo.x = SP(-16); bo.y = SP(256); bossPhase = 0; bo.vx = SP(4); mxR = SP(256); mxA = 96; mxP = 0;
    DMA_queueDma(DMA_VRAM, (void*)(st0->extra + X_MID * 8), (T_DYN + 12) * 32, 36 * 16, 2);
}
static void mxTurn(void) { bo.x = SP(192) + (mul16(sin_tab[(u8)(mxA + 64)], mxR) >> 8); bo.y = SP(96) + (mul16(sin_tab[mxA], mxR) >> 8); mxA -= 2; }
static void mxSwing(void) {
    if (bo.f == 1) { bo.vx = SP(1); mxA = 0; }
    bo.x += bo.vx; if (mxP <= 5 && (bo.x <= SP(16) || bo.x >= SP(368))) bo.vx = -bo.vx;
    bo.y = SP(96) + (mul16(sin_tab[mxA], mxR) >> 8); mxA += 2;
}
static void mxGifts(s16 X, s16 Y) {
    static const u16 T[21] = {0xFA, 0x102, 0x10A, 0x112, 0x122, 0x12A, 0x132, 0x13A, 0x15E, 0x166, 0x16E, 0x176, 0x186, 0x18E, 0x196, 0x19E, 0x1C2, 0x1EA, 0x1F2, 0x1FA, 0x202};
    for (u16 i = 0; i < 21; i++) if ((u16)bo.f == T[i]) {
        const u8 it = i < 4 ? I_DREAM : i >= 8 && i < 12 ? I_BIGPOWER : i == 16 ? I_1UP : 255;
        if (it != 255) { drop(X, Y, it); se(SE_PULSE); } else { oFire(BST_PELLET, G_SPREAD_A, 0, 64, 0, 5, 6); add(&tp, X, Y, REG); se(SE_KILL); }
    }
}
static void midxUpdate(void) {
    const s16 X = bo.x, Y = bo.y; const bool t16 = !(stageT & 15);
    switch (mxP) {
    case 0: case 1: case 2:
        mxTurn(); bo.f++; if (mxP == 1) { if (mxR < 896) mxR += 8; } else if (mxR > 128) mxR -= 32;
        if (bo.f >= 128 && t16) {
            if (mxP < 2) oFire(BST_PELLET, G_RING, rnd(), 48, 0, 32, 0); else { oFire(BST_CLOUDB, G_RING, rnd(), (bo.f >> 2) + 10, 57, 32, 0); se(SE_KILL); }
            tuneT(&tp); add(&tp, X, Y, REG);
        }
        if (bo.f >= 320) { bo.f = 0; mxP++; }
        break;
    case 3:
        if (bo.f < 128) mxTurn();
        else {
            mxSwing(); if (mxR < 768) mxR += 8;
            if (t16) { oFire(BST_16, G_SPREAD, (random() & 15) - 0x48, 32, 59, 5, 0x0C); tuneT(&tp); u8 a = tp.angle - (((tp.count - 1) * 0x0C) >> 1); for (u16 i = tp.count; i--; a += 0x0C) xTurn(X, Y, a, tp.speed, 2, 59, 4); se(SE_PULSE); }
        }
        if (++bo.f >= 640) { bo.f = 0; mxP++; }
        break;
    case 4:
        mxSwing(); if (bo.f >= 160 && t16) { oFire(BST_PELLET, G_RING, rnd(), 32, 0, 32, 0); tuneT(&tp); add(&tp, X, Y, REG); oFire(BST_PELLET, G_RING, rnd(), 48, 0, 16, 0); tuneT(&tp); add(&tp, X, Y, REG); }
        if (++bo.f >= 440) { bo.f = 2; mxP++; }
        break;
    case 5: mxSwing(); mxGifts(X, Y); if (++bo.f >= 520) { bo.f = 2; mxP++; } break;
    default: mxSwing(); bo.f++; if (bo.x <= SP(-16) || bo.x >= SP(400)) bo.kind = B_NONE;
    }
}
// ------------------------------------------------------------------ les deux soeurs ; bo.pat : image 128 + pat de l'original, 255 = invisible
static u8 xBar, xA, xD, xN;                     // xBar : bouclier pendant une bombe et 32 images apres
static s16 xTX;                                 // ou Mugetsu reapparait, ou Gengetsu se deplace
static u8 (*xPrep)(s16 f);
static void xShield(void) { if (bombT) xBar = 32; if (xBar) xBar--; }
static void xRing(s16 X, s16 Y, u8 col) { gatherAdd(X, Y, SP(320), 16, -2, col, NULL); gatherAdd(X, Y, SP(320), 16, 2, col, NULL); }
static u8 xRn, xRa, xC; static s16 gCol[16];      // xRn : la pluie a change le modele de tir commun, comme dans l'original : les motifs qui ne le remettent pas entierement heritent de l'anneau de 32, de sa vitesse et de son angle xRa
static void xRain(s16 X, s16 Y) { if (!(stageT & 7)) { xRa = rnd(); xRn = 1; oFire(BST_16, G_RING, xRa, 0x70, 76, 32, 0); add(&tp, X, Y, REG); } }      // dernieres series avant la limite de temps
static void xEnd(void) { bo.mode = 255; bo.f = 0; }
static void xTiles(void) {                      // apres le dialogue : bouclier, laser et traits a la place des ennemis
    DMA_queueDma(DMA_VRAM, (void*)(st0->extra + X_BAR * 8), T_ENEMY * 32, 81 * 16, 2); DMA_queueDma(DMA_VRAM, (void*)(st0->extra + X_TRAIT * 8), (T_ENEMY + 128) * 32, 8 * 16, 2); curBo = 0xFFFF;
}
#define T_XLAS (T_ENEMY + 82)
#define T_XTRAIT (T_ENEMY + 128)
#define T_XBAS (T_ENEMY + 240)                  // bas de Gengetsu, au-dela des 64 tuiles du boss
// ------------------------------------------------------------------ Mugetsu
static void mugetsuStart(void) { memset(&bo, 0, sizeof bo); bo.kind = B_MUGETSU; bo.x = SP(192); bo.y = SP(80); bo.hp = bo.hpMax = 9400; bossPhase = 0; hitRx = 14; hitRy = 28; xBar = 0; }
static void mGather(s16 f) {
    const s16 y = bo.y - SP(10);
    if (f == 0x20) xRing(xTX, y, 14); else if (f == 0x22 || f == 0x24) xRing(xTX, y, 7); else if (f == 0x30) circAdd(xTX, y, FALSE, 3);
}
static u8 mStand(s16 f) {                       // concentration sur place : 0 attente, 1 premiere image, 2 tir, 3 fin
    mGather(f + 16); if (f < 16) return 0;
    if (f < 48) { if (f == 24) se(SE_CHARGE); bo.pat = f > 16 && (stageT & 1) ? 2 : 1; return 0; }
    if (f == 48) { bo.pat = 0; return 1; } return f < 128 ? 2 : 3;
}
static u8 mWarp(s16 f, s16 a, s16 b) {          // disparait et reapparait en xTX, clignote jusqu'a l'image a, tire jusqu'a l'image b
    static const u8 P[17] = {1, 0, 0, 0, 3, 4, 5, 6, 7, 255, 0, 7, 6, 5, 4, 3, 1};
    if (f >= 16 && f <= 48 && !(f & 1)) { const u8 p = P[(f - 16) >> 1]; if (p) bo.pat = p; if (p == 255) bo.x = xTX; }
    if (f < 48) return 0;
    if (f < a) { if (f == 48 && a == 128) se(SE_CHARGE); bo.pat = stageT & 1 ? 2 : 1; return 0; }
    if (f == a) { bo.pat = 0; return 1; } return f < b ? 2 : 3;
}
static u8 mxMove(s16 f) { mGather(f); return mWarp(f, 64, 144); }
static u8 mMid(s16 f) { mGather(f - 80); return mWarp(f, 128, 192); }
static bool xHit(void) {                        // vrai si la phase est finie ; compte aussi les images
    if (xBar) { hitRx = hitRy = 28; hurtBoss(&bo, FALSE); hitRx = 14; } else if (bo.kind == B_GENGETSU || bo.pat <= 2) hurtBoss(&bo, TRUE);
    bo.f++; return bo.hp <= bo.hpEnd;
}
static void xRing32(s16 X, s16 Y, u8 a, s8 turn) { const u8 v = 16 + (rnd() & 63); for (u16 i = 0; i < 32 && NBUL < maxB; i++, a += 8) xTurn(X, Y, a, v, turn, 58, 1); }
static void mFire(void) {
    const u8 r = xPrep(bo.f); if (!r) return; if (r == 3) { xEnd(); return; } if (r == 1) xRn = 0; xORG(0, -10);
    switch (bo.mode) {
    case 0: case 6:                             // anneaux tournants, de plus en plus rapides
        if (r == 1) { xD = 32; xC = 8; xA = rnd(); xN = random() & 1; }
        else if (!(stageT & 3)) { if (xRn) { xRn = 0; xD = 0x70; xC = 32; xA = xRa; } oFire(BST_PELLET, G_RING, xA, xD, 0, xC, 0); add(&tp, X, Y, REG); xD += 3; xA += xN ? 4 : -4; se(SE_KILL); }
        break;
    case 1: case 4: case 5:                     // un seul anneau de quarante
        if (r == 1) { oFire(BST_CLOUDB, G_RING, rnd(), 16, 57, 40, 0); add(&tp, X, Y, REG); se(SE_BLAST); } else xEnd();
        break;
    case 2: case 7:                             // croix a deux virages, puis eventails qui se referment sur le joueur
        if (r == 1) {
            se(SE_BLAST); oFire(BST_16, G_RING, 0, 40, 59, 32, 0); tuneT(&tp); const u16 st = 65536UL / tp.count; u16 q = 0;
            for (u16 i = tp.count; i--; q += st) { xTurn(X, Y, q >> 8, 40, -0x20, 59, 9 | FIXV); xTurn(X, Y, q >> 8, 40, 0x20, 59, 9 | FIXV); }
            xA = aim(T106(bo.x), T106(bo.y)); xD = 0x42;
        } else {
            const u16 k = bo.f & 7; if (!k) xD -= 8; if (xRn) { xRn = 0; xA = xRa; } oFire(BST_16, G_SPREAD, xA, 32 + k * 12, 76, 2, xD); add(&tp, X, Y, REG); if (!(stageT & 3)) se(SE_KILL);
        }
        break;
    default:                                    // deux nuees qui tombent apres avoir ralenti
        if (r == 2 && (stageT & 1)) { const s16 x = xRndX(), y = xRndY(26); if (xRn) { xRing32(x, y, 0, 0x40); xRing32(x, y, 0x80, -0x40); } else { xTurn(x, y, 0, 16 + (rnd() & 63), 0x40, 58, 1); xTurn(x, y, 0x80, 16 + (rnd() & 63), -0x40, 58, 1); } se(SE_PULSE); }
    }
}
static void xItems(void) { for (u16 i = 0; i < 5; i++) drop(bo.x - SP(64) + (random() & 2047), bo.y - SP(64) + (random() & 2047), power >= POWER_MAX ? I_POINT : i == 2 && power <= POWER_MAX - 5 ? I_BIGPOWER : I_POWER); }
static void xSisters(void), gengetsuUpdate(void);
static void mugetsuUpdate(void) {
    static u8 col; xShield(); if (bo.kind != B_MUGETSU) { gengetsuUpdate(); return; }
    switch (bo.dying ? 99 : bossPhase) {
    case 0:
        if (!bo.f) { xTiles(); xPrep = mStand; bo.hpEnd = 3700; xTX = bo.x; }
        xHit(); if (bo.f > 128) { bossPhase = 1; bo.f = 0; se(SE_BOMB); wipeInit(); }
        return;
    case 1:
        xHit(); if (bo.f < 64) { if (!(bo.f & 3)) wipeStep(bo.f >> 2); return; }
        bgBoss(); bossPhase = 2; bo.mode = 0; bo.f = 0; bo.seen = 0; col = 2; return;
    case 2: {
        if (bo.mode != 255) mFire();
        else if (bo.f > 16) {
            if (!(random() & 3)) xPrep = mStand;
            else { u8 n; xPrep = mxMove; do n = random() % 5; while (n == col); col = n; xTX = SP(64) + n * SP(64); }
            bo.f = 0; bo.seen++; bo.mode = bo.seen & 7;
        }
        if (bo.seen >= 32 && bo.mode != 255 && bo.f > 24) xRain(bo.x, bo.y - SP(10));
        const bool to = bo.seen >= 36; if (!to && !xHit()) return;
        if (to) { phaseWon(TRUE, 0); xItems(); if (clearT < 20) clearT = 20; } else phaseWon(FALSE, 100);
        nextPhase(0); xTX = SP(192); return; }
    case 3: xHit(); if (bo.f >= 64) { bossPhase = 4; xPrep = mMid; bo.f = 0; } return;
    case 4: {                                   // retour au centre et nuee dans tous les sens
        xHit(); const u8 r = xPrep(bo.f); if (r == 1) { oFire(BST_PELLET, G_RING, 0, 0, 57, 32, 0); tuneT(&tp); xN = tp.count; }
        else if (r == 2) { if (!(stageT & 7)) { oFire(random() & 1 ? BST_PELLET : BST_16, G_RING, rnd(), 16 + (rnd() & 63), 57, xN, 0); add(&tp, xRndX(), xRndY(26), REG); se(SE_KILL); } }
        else if (r == 3) { boom(PX(bo.x) - 18, PX(bo.y)); boom(PX(bo.x) + 18, PX(bo.y)); bossPhase = 5; bo.f = 0; bo.pat = 1; xA = 0; }
        return; }
    case 5: xHit(); if (bo.f >= 128) { bossPhase = 6; bo.f = 0; } return;
    case 6: {
        xORG(0, -10);
        if (!(stageT & 7)) {
            const u8 v = 32 + (bo.f >> 8); oFire(BST_PELLET, G_RING, xA, v, 0, 16, 0); add(&tp, X, Y, REG); oFire(BST_16, G_RING, -xA * 2, v + 16, 76, 4, 0); add(&tp, X, Y, REG);
            xA += (bo.f & 1023) >= 512 ? -3 : 3;
        }
        if (bo.f >= 3000) xRain(X, Y);
        if (xHit() || bo.f >= 4000) { boom(PX(bo.x) - 18, PX(bo.y) - 18); boom(PX(bo.x) + 18, PX(bo.y) + 18); if (bo.hp < 0) bo.hp = 0; bossEnd(); }
        return; }
    default: bo.f++; if (bo.f < 96) bossDying(); else if (over) bo.f = 95; else xSisters();      // la partie continue : dialogue, puis l'autre soeur
    }
}
// ------------------------------------------------------------------ Gengetsu
static u8 gAmp, gA, gOff;  // ondulation : amplitude et angle ; colonnes de boulettes
static struct { u8 on, r, i; s16 f, x, y; } gl;  // gros laser : 1 trait, 2 grandit, 3 plein, 4 se referme
static StageData sx;                            // le niveau, avec le second fond de combat
static void gengetsuStart(void) {
    sx = *st0; sx.bossBg = st0->extra + X_BK2 * 8; sx.nBossBg = N_BK2; sx.bossMap = bk2_map; sx.wipe = bk2_wipe; st0 = &sx;
    memset(&bo, 0, sizeof bo); bo.kind = B_GENGETSU; bo.x = SP(192); bo.y = SP(96); bo.hp = bo.hpMax = 18700; bossPhase = 0; hitRx = 14; hitRy = 28; xBar = 0; gAmp = gA = 0; gl.on = 0; curBo = 0xFFFF;
}
static void xWhite(bool on) {                   // l'ecran blanchit, puis revient
    for (u16 k = 0; k < 9; k++) { setTone(on ? k : 8 - k); map_clear(MAPROW0); sp = spBuf; spi = 0; playerSpr(); hud(); flush(FALSE); endFrame(); endFrame(); }
}
static void xSisters(void) {
    slowMo = 0; bo.kind = B_NONE; bo.dying = 0; hard(); dialog(dlgPage(4 + chr), NULL); xWhite(TRUE); gengetsuStart(); xWhite(FALSE);
    if (!dialog(dlgPage(6 + chr), mus_gengetsu)) mPlay(mus_gengetsu);
    lastV = vtimer; dbg[5] = 0; xTitle();
}
static bool gMove(void) {                       // glisse en ondulant : invincible
    if (bo.f == 1) bo.vx = (xTX - bo.x) / 64;
    bo.x += bo.vx; gAmp += bo.f <= 32 ? 2 : -2; if (bo.f == 64) { gAmp = 0; return TRUE; } return FALSE;
}
static bool gHome(void) {
    if (bo.f == 1) bo.vx = bo.x < SP(192) ? SP(2) : -SP(2);
    if ((bo.vx < 0 && bo.x >= SP(193)) || (bo.vx > 0 && bo.x <= SP(192))) bo.x += bo.vx;
    if (bo.f <= 64) gAmp++; else gAmp--; if (bo.f == 128) { bo.x = SP(192); gAmp = 0; return TRUE; } return FALSE;
}
static u8 gPrep(void) {                         // 0 rien, 1 concentration, 2 premiere image, 3 tir, 4 fin
    const s16 f = bo.f; xORG(-13, -48);
    if (f == 0x30) xRing(X, Y, 14); else if (f == 0x32 || f == 0x34) xRing(X, Y, 9); else if (f == 0x40) circAdd(X, Y, FALSE, 3);
    if (f <= 8) { if (f == 8) bo.pat = 2; return 0; }
    if (f < 80) { if (f == 32) se(SE_CHARGE); bo.pat = stageT & 1 ? 6 : 2; return 1; }
    bo.pat = 4; return f == 80 ? 2 : f < 144 ? 3 : 4;
}
static void gFire(void) {
    xORG(-13, -48); const u8 m = (bossPhase - 2) * 2 + bo.mode;
    if (m == 7 && bo.f == 1) { const bool r = random() & 1; for (u16 i = 0; i < 16; i++) gCol[i] = SP(24) * i + (r ? SP(6) + (s16)(random() % SP(12)) : SP(12)); }
    const u8 r = gPrep(); if (r == 4) { xEnd(); return; } if (r == 2 || (m == 4 && !r)) xRn = 0;
    switch (m) {
    case 0: if (r == 2) { oFire(BST_CLOUDB, G_RING, rnd(), 70, 62, 90, 0); add(&tp, X, Y, REG); se(SE_PULSE); } break;
    case 1:                                     // deux eventails symetriques qui balaient
        if (r == 2) xA = aim(T106(X), T106(Y)) - 0x40;
        else if (r == 3 && !(stageT & 1)) { oFire(BST_PELLET, xRn ? G_RING : G_SPREAD, xA, 8 + (rnd() & 63), 0, 5 + (random() & 3), 8); add(&tp, X, Y, REG); tp.angle = 0x80 - xA; add(&tp, X, Y, REG); xA += 7; se(SE_PULSE); }
        break;
    case 2:                                     // croix qui rebondissent quatre fois, anneaux de traits
        if (r == 3 && (stageT & 1)) {
            const s16 x = xRndX(), y = xRndY(32); xTurn(x, y, -0x20, 42 + (rnd() & 63), 4, 59, 8); xTurn(x, y, -0x60, 42 + (rnd() & 63), 4, 59, 8); se(SE_PULSE);
            if ((stageT & 15) == 1) { oFire(BST_16, G_RING_A, 0, 80, 76, 32, 0); add(&tp, x, y, REG); }
        }
        break;
    case 3:
        if (r == 2) for (u16 i = 0; i < ny; i++) if (yg[i].turn == 8) yg[i].a = 1;      // limite de rebonds commune, ramenee a un : les croix encore en vol n'en ont plus qu'un
        if (r == 3 && (stageT & 1)) { const s16 x = xRndX(), y = xRndY(26); const u8 v = 16 + (rnd() & 63); xTurn(x, y, 0x80, v, -0x40, 58, 1); xTurn(x, y, 0, v, 0x40, 58, 1); se(SE_PULSE); }
        if (r == 3 && !(stageT & 3)) { oFire(BST_PELLET, G_RING_A, 0, 64, 0, 16, 0); gatherAdd(SP(32) + random() % SP(320), Y, SP(64), 8, 2, 14, &tp); }
        break;
    case 4:                                     // eventails vises de plus en plus larges, puis files
        if (!r) { xN = 2; xD = 0x10; }
        else if (r == 1 && (bo.f & 15) == 8) { for (u16 i = 0; i < 4; i++) { if (xRn) oFire(BST_CLOUDF, G_RING, xRa, 16 + i * 20, 76, 32, 0); else oFire(BST_CLOUDF, G_SPREAD_A, 0, 16 + i * 20, 62, xN, xD); add(&tp, X, Y, SPE | FIXV); } se(SE_BLAST); xN += 2; xD -= 2; }
        else if (r == 3 && !(bo.f & 3)) { if (xRn) oFire(BST_CLOUDF, G_RING, xRa, 0x70, 76, 32, 0); else oFire(BST_CLOUDF, G_STACK_A, 0, 32, 57, 8, 10); add(&tp, X, Y, REG); se(SE_BLAST); }
        break;
    case 5:
        if (r == 2) { xA = aim(T106(X), T106(Y)); xN = 1; xC = G_SPREAD; xD = 80; }
        else if (r == 3 && !(stageT & 3)) { if (xRn) { xRn = 0; xA = xRa; xN = 32; xC = G_RING; xD = 0x70; } oFire(BST_PELLET, xC, xA, xD, 0, xN++, 6); add(&tp, X, Y, REG); se(SE_PULSE); }
        break;
    case 6:
        if (r == 2) { xA = 0; xC = G_SPREAD; }
        else if (r == 3 && !(stageT & 1)) { if (xRn) { xRn = 0; xA = xRa; xC = G_RING; } oFire(BST_16, xC, xA, xC == G_RING ? 0x70 : 90, 76, xC == G_RING ? 32 : 5, 0x0B); add(&tp, X, Y, REG); tp.angle = 0x80 - xA; add(&tp, X, Y, REG); xA = 0x78 - tp.angle; se(SE_KILL); }
        break;
    default:                                    // colonnes de boulettes, files tournantes et gros laser
        if (r == 1) { oFire(BST_16, G_SPREAD, 0xC0, 0x7F, 52, 5, 0x18); tuneT(&tp); add(&tp, X, Y, REG); se(SE_KILL); xA = aim(T106(X), T106(Y)) - 0x30; }
        else if (r == 2) { if (!gl.on) { gl.on = 1; gl.r = gl.i = 0; gl.f = 0; gl.x = X; gl.y = bo.y; se(SE_LASER); } }
        else if (r == 3 && !(stageT & 3)) {
            if (!(stageT & 7)) { oFire(BST_PELLET, G_STACK, xA, 32, 0, 12, 8); xA += 0x0C; add(&tp, X, Y, REG); }
            oFire(BST_16, G_SINGLE, 0x40, 0x80, 52, 0, 0); for (u16 i = 0; i < 16; i++) add(&tp, gCol[i], 0, FIXV); se(SE_KILL);
        }
    }
}
static void gLaser(void) {
    if (!gl.on) return;
    if (gl.on == 1) { if (gl.f >= 32) { gl.on = 2; gl.f = 0; se(SE_LASER_ON); } }
    else if (gl.on == 2) { gl.r += 6; if (gl.r >= 64) { gl.on = 3; gl.f = 0; gl.r = 64; } }
    else if (gl.on == 3) { if (gl.f >= 48) { gl.on = 4; gl.f = 0; } }
    else { if (gl.r <= 7) { gl.on = 0; return; } gl.r -= 6; }
    gl.f++; if (gl.on == 1) return;
    const u8 i = min((gl.r + 3) / 6, 11); if (i && i != gl.i) { gl.i = i; DMA_queueDma(DMA_VRAM, (void*)(st0->extra + (X_LAS + (i - 1) * 45) * 8), T_XLAS * 32, 45 * 16, 2); }
    const s16 dx = px - PX(gl.x), w = (gl.r - min(gl.r >> 2, 16)) * 7 / 12; if (py >= PX(gl.y) + gl.r * 7 / 24 && dx >= -w && dx <= w) touch = TRUE;
}
static void gNext(bool to) { static const s16 H[4] = {12700, 8900, 5500, 3000}; phaseWon(to, 100); nextPhase(H[bossPhase - 2]); bo.mode = 255; xTX = SP(192); }
static void gengetsuUpdate(void) {
    gLaser();
    switch (bo.dying ? 99 : bossPhase) {
    case 0:
        if (!bo.f) xTiles();
        bo.hpEnd = -1; xHit(); bo.hp = 18700; if (bo.f > 128) { bo.hpEnd = 14700; bossPhase = 1; bo.f = 0; se(SE_BOMB); wipeInit(); }
        return;
    case 1:
        xHit(); if (bo.f < 64) { if (!(bo.f & 3)) wipeStep(bo.f >> 2); return; }
        bgBoss(); bossPhase = 2; bo.mode = 0; bo.f = 0; bo.seen = 0; return;
    case 2: case 3: case 4: case 5:
        if (bo.mode != 255) gFire();
        else {
            if (bo.f == 1) xTX = bo.seen & 1 ? clamp((s16)(px * 192 / 7), SP(32), SP(352)) : SP(64) + (s16)(random() % SP(256));
            if (gMove()) { if (bossPhase == 2) bo.seen++; bo.mode = bo.seen & 1; if (bossPhase > 2) bo.seen++; bo.f = 0; }
        }
        if (bo.seen >= 18 && bo.mode != 255) { if (bossPhase == 5 && bo.mode == 1 && bo.f > 80 && bo.f < 144) xRain(gCol[15], 0); else xRain(bo.x - SP(13), bo.y - SP(48)); }
        if (bo.seen >= 22) gNext(TRUE); else if (gAmp) bo.f++; else if (xHit()) gNext(FALSE);
        return;
    case 6: bo.f++; if (gHome()) { bossPhase = 7; bo.f = 32; } return;
    case 7:
        bo.pat = 0; if (!(stageT & 7)) { oFire(BST_16, G_RING, rnd(), 16 + (rnd() & 63), 76, 16, 0); add(&tp, xRndX(), xRndY(26), REG); se(SE_KILL); }
        if (bo.f >= 1500 || xHit()) { phaseWon(bo.f >= 1500, 100); nextPhase(0); gOff = 16; xA = 0; }
        return;
    case 8:
        if (bo.f <= 3000) {                     // deux roues d'eventails, deux grappes qui s'ecartent
            bo.pat = 2;
            if (!(stageT & 3)) {
                xORG(-13, -48); bo.pat = 6; u8 a = stageT << 1; if (stageT & 256) a = -a;
                oFire(BST_PELLET, G_SPREAD, a, 56, 0, 8, 9); add(&tp, X, Y, REG); tp.angle += 0x80; add(&tp, X, Y, REG);
                const s16 y = xRndY(26); oFire(BST_CLOUDB, G_SPREAD, xA, 32, 57, 3, 1); add(&tp, bo.x + SP(gOff), y, REG); tp.angle = -xA; add(&tp, bo.x - SP(gOff), y, REG);
                gOff += 16; if (gOff > 176) gOff = 16; xA += 0x0B; se(SE_KILL);
            }
        } else {
            bo.pat = stageT & 1 ? 6 : 2;
            if (!(stageT & 3)) { oFire(random() & 1 ? BST_PELLET : BST_16, G_RING, rnd(), 100, 57, 32, 0); add(&tp, xRndX(), xRndY(26), REG); se(SE_KILL); }
        }
        if (xHit() || bo.f >= 5000) { boom(PX(bo.x) - 18, PX(bo.y) - 18); boom(PX(bo.x) + 18, PX(bo.y) + 18); if (bo.hp < 0) bo.hp = 0; bossEnd(); }
        return;
    default: bo.f++; if (bo.f == 32) gl.on = 0; bossDying();
    }
}
// ------------------------------------------------------------------ affichage
static bool xFrame(void) {                      // images du boss ; faux : le cadre commun de 64x64 convient (grande explosion)
    if (bo.kind == B_MID) return TRUE;
    if (bo.dying && bo.f >= 32) return FALSE;
    if (bo.pat == 255) return TRUE;
    const bool g = bo.kind == B_GENGETSU; const u16 k = g ? (bo.pat >> 1) + (gAmp ? 4 : 0) : bo.pat, c = (bo.kind << 8) | k; if (c == curBo) return TRUE;
    curBo = c; const u32* s = st0->extra + (g ? X_GEN + k * 72 : X_MUG + k * 54) * 8; DMA_queueDma(DMA_VRAM, (void*)s, (T_DYN + 12) * 32, g ? 1024 : 54 * 16, 2);
    if (g) DMA_queueDma(DMA_VRAM, (void*)(s + 64 * 8), T_XBAS * 32, 8 * 16, 2);
    return TRUE;
}
static void xLine(s16 x, u16 y, bool bleu) {    // trait vertical dans le plan A, sous les boulettes
    if ((u16)x >= 224) return; const u16 k = x & 7, c = 0x8000 | (T_XTRAIT + (bleu ? 4 : 0) + (k < 4 ? k : 7 - k)) | (k < 4 ? 0 : 0x800);
    u16* m = MAPROW0 + 32 + ((y >> 3) << 5) + (x >> 3); for (y >>= 3; y < 28; y++, m += 32) if (!*m) *m = c;
}
static void xLaser(void) {                      // par-dessus le boss, comme l'original
    if (!gl.on) return; const s16 x = PX(gl.x), y = PX(gl.y); if (gl.on == 1) { xLine(x, y, FALSE); return; } if (!gl.i) return;
    const u16 t = TA(3, T_XLAS), v = t | 0x800;
    spr(x - 40, y, SZ(4, 4), t); spr(x - 8, y, SZ(1, 4), t + 16); spr(x + 8, y, SZ(4, 4), v); spr(x, y, SZ(1, 4), v + 16);
    spr(x - 40, y + 32, SZ(4, 1), t + 20); spr(x - 8, y + 32, SZ(1, 1), t + 24); spr(x + 8, y + 32, SZ(4, 1), v + 20); spr(x, y + 32, SZ(1, 1), v + 24);
    for (s16 h = y + 40; h < 224; h += 32) { spr(x - 40, h, SZ(4, 4), t + 25); spr(x - 8, h, SZ(1, 4), t + 41); spr(x + 8, h, SZ(4, 4), v + 25); spr(x, h, SZ(1, 4), v + 41); }
}
static bool xBig(void) {
    const s16 x = PX(bo.x), y = PX(bo.y); const u16 t = T_DYN + 12;
    if (bo.kind == B_MID) { if (bo.y > SP(-16) && bo.x > SP(-16) && bo.x < SP(392)) spr(x - 12, y - 12, SZ(3, 3), TA(2, t + ((stageT & 15) >> 2) * 9)); return TRUE; }
    if (bo.dying && bo.f >= 32) return FALSE;
    if (bo.kind == B_GENGETSU) xLaser();
    if (xBar && !(xBar < 31 && (frame & 1))) for (u16 i = 0; i < 9; i++) spr(x - 36 + (i % 3) * 24, y - 36 + (i / 3) * 24, SZ(3, 3), TA(3, T_ENEMY + i * 9));
    if (bo.pat == 255 || (bo.hurt && (frame & 1))) return TRUE;
    if (bo.kind == B_MUGETSU) {
        const s16 l = x - 24, h = y - 36; const u16 a = TA(3, t);
        spr(l, h, SZ(4, 4), a); spr(l + 32, h, SZ(2, 4), a + 16); spr(l, h + 32, SZ(4, 4), a + 24); spr(l + 32, h + 32, SZ(2, 4), a + 40); spr(l, h + 64, SZ(4, 1), a + 48); spr(l + 32, h + 64, SZ(2, 1), a + 52); return TRUE;
    }
    const s16 l = x - 30, h = y - 36; const u16 a = TA(3, t), b = TA(3, T_XBAS);
    if (!gAmp) { for (u16 i = 0; i < 4; i++) spr(l + (i & 1) * 32, h + (i >> 1) * 32, SZ(4, 4), a + i * 16); spr(l, h + 64, SZ(4, 1), b); spr(l + 32, h + 64, SZ(4, 1), b + 4); return TRUE; }
    gA += 4; const u16 st = (14 * 256) / max(80 - gAmp, 16); u16 q = gA;      // neuf bandes de 8 lignes, decalees selon un sinus
    for (u16 i = 0; i < 9; i++, q += st) { const s16 d = (sin_tab[(u8)q] * gAmp * 7 / 12) >> 8; const u16 v = i < 8 ? a + i * 8 : b; spr(l + d, h + i * 8, SZ(4, 1), v); spr(l + d + 32, h + i * 8, SZ(4, 1), v + 4); }
    return TRUE;
}
static void xDraw(void) {
    if (bo.kind != B_GENGETSU || bo.dying) return;
    if (bossPhase == 5 && bo.mode == 1 && bo.f >= 32 && bo.f < 96) for (u16 i = 0; i < 16; i++) xLine(PX(gCol[i]), 0, stageT & 1);
}
