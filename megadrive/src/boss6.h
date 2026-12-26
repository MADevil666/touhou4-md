// Niveau 6 : Yuuka. Phases, points de vie et motifs de TH04 (yuuka6_update), double, croix chercheuses, cercle de surete, damier et formes du fond. Inclus par main.c apres boss5.h.
// ------------------------------------------------------------------ fond : damier dans le plan B, que le defilement fait descendre ; 56 formes dans les cases libres du plan A
#define NSHAPE 56
#define T_SHAPE T_BOSSBG
static struct { u16 x, y; s16 vx, vy; u8 a, v; } shp[NSHAPE]; static u8 shSt, shT, shPat, shCentre, shLoad, shN, shBlue, chkOn; static u16 chkPos;      // positions 10.6, coin + 8 pixels ; shSt : etats 0 a 17 de l'original
static void shVel(u16 i, u8 a, u8 v) { shp[i].a = a; shp[i].v = v; vel(&shp[i].vx, &shp[i].vy, a, (v * 597) >> 8); }
static u16 shRx(void) { return random() % FX(232); }
static void shLook(u8 k) { if (k != shPat) { shPat = k; shLoad = 1; bbT = shape_tiles + k * 225 * 8; bbN = 225; } }      // bbT, bbN : rendues d'elles-memes apres une bombe
static void shInit(void) { for (u16 i = 0; i < NSHAPE; i++) { shp[i].x = shRx(); shp[i].y = shRx(); shVel(i, 0x60, 16); } shSt = shT = 0; shCentre = shBlue = 0; shPat = 0xFF; shN = NSHAPE; chkOn = 0; }
static void shOut(u8 v) { for (u16 i = 0; i < NSHAPE; i++) shVel(i, angleTo((s16)(shp[i].x - FX(120)) >> 4, (s16)(shp[i].y - FX(120)) >> 4), v); }
static void shUpdate(void) {
    const u8 ph = bo.kind ? bossPhase : 99, v = shT < 128 ? shT : 255 - shT; const bool fin = bo.kind != B_YUUKA6 || (bo.dying && bo.f >= 32);
    if (!shT) { if (shSt == 0 || shSt == 8 || shSt == 12) shCentre = 0; else if (shSt == 6 || shSt == 10) shCentre = 1; }
    if (shSt < 16) pal0 = shSt & 1 ? PC(v, 0, 0) : PC(0, 0, v + (v >> 1)); else if (!shBlue) { pal0 = PC(0, 0, v + (v >> 1)); if (v >= 127) shBlue = 1; }
    const bool fast = shT >= 253, last = shT == 255; u8 go = 0;      // go : nouvel etat ; les transitions entre phases n'attendent pas la fin du battement
    switch (shSt) {
    case 0: case 1: case 2: case 3:
        if (ph > 2) { shT++; if (fast) { shSt = 4; shLook(0); for (u16 i = 0; i < NSHAPE; i++) shVel(i, 0x40, 64); go = 1; } }
        else if (last) { shSt = (shSt + 1) & 3; shLook(shSt); for (u16 i = 0; i < NSHAPE; i++) shVel(i, 0x80 - shp[i].a, 16); }
        break;
    case 4: case 5: if (ph > 4) { shT++; if (fast) { shSt = 6; shOut(16); go = 1; } } else if (last) shSt ^= 1; break;
    case 6: case 7: case 10: case 11:
        if (ph == 7 || ph == 8 || ph == 11 || ph == 12) { shT++; if (fast) { shSt = shSt < 10 ? 8 : 12; for (u16 i = 0; i < NSHAPE; i++) { shp[i].x = shRx(); shp[i].y = shRx(); shVel(i, (rnd() & 15) - 0x48, 0x48); } go = 1; } }
        else if (last) shSt ^= 1;
        break;
    case 8: case 9: case 12: case 13:
        if (ph == 9 || ph == 10 || ph >= 13) { shT++; if (fast) { shSt = shSt < 12 ? 10 : 14; shOut(shSt == 14 ? 64 : 16); go = 1; } } else if (last) shSt ^= 1;
        break;
    case 14: case 15: {
        for (u16 i = 0; i < NSHAPE; i++) if (((i ^ shT) & 1) && i < shN) shVel(i, shp[i].a + (shSt == 14 ? 4 : -4), 64);      // une sur deux par image, d'un pas double
        if (ph >= 15) { shT++; if (fast) { shSt = 16; shLook(4); for (u16 i = 0; i < NSHAPE; i++) { shp[i].x = shRx(); shp[i].y = shRx(); shVel(i, 0x40, 192); } go = 1; } } else if (last) shSt ^= 1;
        break; }
    case 16: if (fin) { shSt = 17; shLook(5); for (u16 i = 0; i < NSHAPE; i++) shVel(i, 0x40, 16); go = 1; } break;
    }
    shT = go ? 0 : shT + 1;
    for (u16 i = 0; i < shN; i++) {             // celles qui ne sont pas dessinees attendent sur place
        u16 x = shp[i].x += shp[i].vx, y = shp[i].y += shp[i].vy;
        if (x < FX(232) && y < FX(232)) continue;
        if (shCentre) { shp[i].x = shp[i].y = FX(120); shVel(i, rnd(), shp[i].v); }
        else { if (x >= FX(232)) shp[i].x = (s16)x < 0 || x >= 40000 ? x + FX(232) : x - FX(232); if (y >= FX(232)) shp[i].y = (s16)y < 0 || y >= 40000 ? y + FX(232) : y - FX(232); }
    }
}
static void shDraw(void) {                      // le nombre de formes baisse peu a peu quand l'image est chargee
    if (shLoad) { const u16 o = (shLoad - 1) * 75; DMA_queueDma(DMA_VRAM, (void*)(bbT + o * 8), (T_SHAPE + o) * 32, 75 * 16, 2); if (++shLoad > 3) shLoad = 0; return; }
    if (dbg[0] > 84) { if (shN > 8) shN -= 2; } else if (dbg[0] < 72 && shN < NSHAPE) shN++;
    u16* const m0 = MAPROW0 - 1;
    for (u16 i = 0; i < shN; i++) {
        const u16 x = shp[i].x, y = shp[i].y; u16* m = m0 + ((y >> 4) & 0xFE0) + (x >> 9); const u8* q = shape_map + ((((y >> 3) & 56) | ((x >> 6) & 7)) << 2);
        if (q[0] && !m[0]) m[0] = T_SHAPE - 1 + q[0]; if (q[1] && !m[1]) m[1] = T_SHAPE - 1 + q[1]; if (q[2] && !m[32]) m[32] = T_SHAPE - 1 + q[2]; if (q[3] && !m[33]) m[33] = T_SHAPE - 1 + q[3];
    }
}
static void chkStep(u16 k) {                    // carres blancs, sur fond noir (0 a 7) puis sur le damier ; 16 : damier entier : 32 rangees, le plan boucle
    const u32* w = st0->wipe + k * 28; const u16 p = scPix >> 3; const u8* c = chk_map;
    for (u16 r = 0; r < 32; r++) {
        const u16 y = (r + p) & 31; u32 v = k > 15 || y >= 28 ? 0 : w[y]; u16* d = wipeMap[r];
        for (u16 x = 0; x < 28; x++, v <<= 1) { const u8 t = *c++; *d++ = (s32)v < 0 ? 15 : t && k >= 8 ? T_DAMIER - 1 + t : 0; }
        d[0] = d[1] = d[2] = 0; d[3] = 0;
    }
    DMA_queueDma(DMA_VRAM, wipeMap, VR_B, 1024, 2);
}
static void chkScroll(void) { chkPos += 597; scPix = (scPix + (chkPos >> 8)) & 255; chkPos &= 255; }      // 4 pixels PC-98 par image
// ------------------------------------------------------------------ animations de l'ombrelle
enum { Y_VAN, Y_OPEN, Y_CLOSED, Y_FRONT, Y_LEFT, Y_SHIELD = 8 };
static u8 y6F, y6An, y6Au, y6Cl, y6Path, y6Last, y6A; static s8 y6D; static s16 cX, cY;      // etat de l'ombrelle, compteur d'animation, boule blanche, double (1 prevu, 2 present)
#define YP(p) (((p) - 128) >> 1)
#define YNONE 255
static bool y6Anim(const u8* q, u8 end, u8 fl) {      // q : image, pat, ... ; 0 pour finir
    if (!++y6An) y6An = 1; for (; *q; q += 2) if (*q == y6An) bo.pat = q[1] ? YP(q[1]) : YNONE;
    if (y6An < end) return FALSE;
    y6F = fl; y6An = 0; return TRUE;
}
static const u8 AClose[] = {1, 128, 7, 130, 13, 132, 19, 134, 0}, AOpen[] = {1, 134, 7, 132, 13, 130, 19, 128, 0}, AFront[] = {1, 134, 7, 136, 13, 152, 19, 138, 0}, ALeft[] = {1, 134, 7, 136, 13, 150, 0},
    ASpin[] = {1, 150, 4, 152, 7, 154, 10, 156, 13, 158, 16, 160, 19, 162, 22, 164, 25, 166, 28, 168, 31, 170, 34, 172, 37, 134, 0}, AVan[] = {1, 174, 8, 176, 15, 178, 22, 180, 29, 0, 0}, AApp[] = {1, 180, 8, 178, 15, 176, 22, 174, 29, 128, 0}, AShield[] = {1, 128, 7, 142, 13, 144, 0};
#define yClose() y6Anim(AClose, 25, Y_CLOSED)
#define yOpen()  y6Anim(AOpen, 25, Y_OPEN)
#define yFront() y6Anim(AFront, 25, Y_FRONT)
#define yLeft()  y6Anim(ALeft, 19, Y_LEFT)
#define ySpin()  y6Anim(ASpin, 40, Y_CLOSED)
#define yVan()   y6Anim(AVan, 36, Y_VAN)
#define yApp()   y6Anim(AApp, 36, Y_OPEN)
#define yShield() y6Anim(AShield, 19, Y_SHIELD)
static void yuuka6Start(void) { memset(&bo, 0, sizeof bo); bo.kind = B_YUUKA6; bo.x = SP(192); bo.y = SP(80); bo.hp = bo.hpMax = 13300; bossPhase = 0; hitRx = 14; hitRy = 28; memset(las, 0, sizeof las); lasK = 0xFF; discK = 0; bigOff = 0; y6Au = y6Cl = y6An = 0; y6F = Y_OPEN; }
static bool y6Fly(void) {
    static const u8 A[2][5] = {{0x60, 0x00, 0x70, 0xE0, 0x80}, {0x20, 0x70, 0x90, 0xF0, 0x10}}; const u16 k = bo.seen % 6, f = bo.f;
    if (f == 1) vel(&yvx, &yvy, A[y6Path][k], 8);
    if (f >= 112) { bo.f = 0; bo.seen++; return TRUE; }
    bo.x += yvx; bo.y += yvy; return FALSE;
}
static bool y6Tele(u8 n) {                      // n : 0 au centre, 1 n'importe ou, 2 a gauche (le double en face)
    const u16 f = bo.f;
    if (f < 64) { if (y6F != Y_VAN) yVan(); }
    else {
        if (f == 64) { y6An = 0; bo.x = !n ? SP(192) : n == 1 ? SP(48 + random() % 288) : (s16)((mulu(4 + random() % 11, 56174) + 255) >> 8); bo.y = SP(80); if (y6Cl) { y6Cl = 2; cX = SP(384) - bo.x; cY = bo.y; } }      // cas 2 : positions multiples de 8 pixels, celles des lasers
        if (y6F == Y_VAN) yApp();
    }
    if (f < 128) return FALSE;
    bo.f = 0; bo.seen++; return TRUE;
}
static bool y6Centre(void) { if (y6F == Y_VAN) { yApp(); return FALSE; } y6Au = 0; if (bo.x < SP(191)) bo.x += SP(1); else if (bo.x > SP(193)) bo.x -= SP(1); else { bo.x = SP(192); return TRUE; } return FALSE; }
static void y6Two(s16 x, s16 y, u16 n, s8 da, u8 col) { gatherAdd(x, y, SP(320), n, da, col, NULL); }
static void y6H(u16 f) {                        // charge des deux mains
    const s16 y = bo.y - SP(4), a = bo.x + SP(24), b = bo.x - SP(20);
    if (f == 16) se(SE_CHARGE);
    if (f == 16 || f == 18 || f == 20) { y6Two(a, y, 16, -2, f == 16 ? 9 : 8); y6Two(b, y, 16, 2, f == 16 ? 9 : 8); }
    if (f == 32) { circAdd(a, y, FALSE, 3); circAdd(b, y, FALSE, 3); }
}
static void y6M(u16 f, bool two) {              // charge devant elle (et devant le double)
    const u16 t0 = two ? 32 : 48, g = f - t0; const s16 y = bo.y + SP(32);
    if (g == 0) se(SE_CHARGE);
    if (g == 0 || g == 2 || g == 4) { const u8 c = g ? 8 : 9; y6Two(bo.x, y, 8, 2, c); y6Two(bo.x, y, 8, -2, c); if (two) { y6Two(cX, y, 8, 2, c); y6Two(cX, y, 8, -2, c); } }
    if (g == 16) { circAdd(bo.x, y, FALSE, 3); if (two) circAdd(cX, y, FALSE, 3); }
}
static void y6B0(u16 f) { if (f == 16) se(SE_CHARGE); if (f == 16 || f == 18 || f == 20) { y6Two(bo.x, bo.y, 16, 2, f == 16 ? 7 : 6); y6Two(bo.x, bo.y, 16, -2, f == 16 ? 7 : 6); } if (f == 32) circAdd(bo.x, bo.y, FALSE, 3); }
#define Y6E() { bo.mode = 255; bo.f = 0; }
static void y6Exit(void) { if (y6F == Y_CLOSED) yOpen(); else if (y6F == Y_OPEN) Y6E() else ySpin(); }
static void y6Ready(void) { if (y6F == Y_OPEN) yClose(); else if (y6F == Y_CLOSED) yFront(); }
// ------------------------------------------------------------------ cercle de surete : autour du joueur au depart ; tout le reste se remplit de boulettes
static struct { u8 on, t, col; s16 x, y, r, ring; } sc;
static void scStart(void) { sc.on = 1; sc.t = 0; sc.col = 8; sc.x = px; sc.y = py; sc.r = 8; sc.ring = 80; se(SE_CHARGE); }
static void scUpdate(void) {
    if (!sc.on) return;
    if (sc.on == 1) { if (sc.r <= 128) sc.r += 8; else sc.on = 2; return; }
    const u8 t = sc.t;
    if (t < 8) sc.ring -= 8; else if (t < 16) { sc.col = 9; sc.ring -= 2; }
    else if (t < 160) {
        if ((t & 31) < 16) sc.ring++; else sc.ring--; sc.col = stageT & 1 ? 15 : 9; if (t <= 104) sc.r--;
        if (!(t & 15)) {
            s8 d = -0x40; if (!(t & 31)) { oFire(BST_16, G_RING_A, 0, 16, 60, 32, 0); tuneT(&tp); add(&tp, bo.x, bo.y + SP(32), REG); d = 0x40; }
            u8 a = divu(stageT, 5); const s16 X = (mul16(sc.x, 7022) >> 8), Y = (mul16(sc.y, 7022) >> 8);
            for (u16 i = 0; i < 8 && NBUL < 240; i++, a += 0x20) { s16 dx, dy; vel(&dx, &dy, a, SP(sc.r + 4)); oFire(BST_PELLET, G_STACK, a + d, 16, 0, 8, 0x0C); add(&tp, X + dx, Y + dy, REG); tp.group = G_SPREAD; tp.count = 4; tp.speed = 48; add(&tp, X + dx, Y + dy, REG); }
            se(SE_KILL);                        // 240 petites boulettes au plus, comme l'original
        }
    } else if (t < 176) { sc.ring += 16; sc.r -= 2; } else sc.on = 0;
    sc.t++;
}
// ------------------------------------------------------------------ croix chercheuses
#define NCC 24
static struct { u8 on, a, hurt; s16 x, y, hp; u16 age; } cc[NCC];
static void ccAdd(void) { for (u16 i = 0; i < NCC; i++) if (!cc[i].on) { cc[i].on = 1; cc[i].a = rnd(); cc[i].x = bo.x; cc[i].y = bo.y; cc[i].hp = 100; cc[i].age = 0; return; } }
static void ccUpdate(void) {
    const u16 bomb = bombHits();
    for (u16 i = 0; i < NCC; i++) if (cc[i].on) {
        if (cc[i].on == 2) { if (++cc[i].age >= 32) cc[i].on = 0; continue; }
        s16 vx, vy; if (cc[i].age < 56) { const s8 d = aim(T106(cc[i].x), T106(cc[i].y)) - cc[i].a; if (d) cc[i].a += d > 0 ? 1 : -1; } cc[i].age++;
        vel(&vx, &vy, cc[i].a, 32); cc[i].x += vx; cc[i].y += vy;
        if ((u16)(cc[i].x + SP(16)) >= SP(416) || (u16)(cc[i].y + SP(16)) >= SP(400)) { cc[i].on = 0; continue; }
        const s16 x = PX(cc[i].x), y = PX(cc[i].y), dx = x - px, dy = y - py; if (dx > -7 && dx < 7 && dy > -7 && dy < 7) touch = TRUE;
        const u16 d = hitShots(x, y, 7, 7) + bomb + beamHit(x, y, 7, 7); cc[i].hurt = d != 0; if (d) { se(SE_HIT); PTS(d); cc[i].hp -= d; }
        if (cc[i].hp <= 0) { se(SE_KILL); PTS(3000); for (u16 k = 0; k < 6; k++) spark(FX(x), FX(y), rnd(), 1); drop(cc[i].x, cc[i].y, I_BIGPOWER); cc[i].on = 2; cc[i].age = 0; }
    }
}
// ------------------------------------------------------------------ motifs
static void y6P1(u16 f) {                       // deux anneaux croises, deux fois
    if (y6F == Y_OPEN) yClose(); y6H(f);
    if (f == 48) { oFire(BST_16, G_RING, 0, 40, 59, 20, 0); tuneT(&tp); }
    if (f == 48 || f == 64) { addSpec(&tp, bo.x, bo.y - SP(4), -0x40, 1 | FIXV); addSpec(&tp, bo.x, bo.y - SP(4), 0x40, 1 | FIXV); se(SE_PULSE); tp.speed += 16; }
    if (f >= 80) Y6E();
}
static void y6P2(u16 f) {                       // tournoie en semant de petites boulettes
    if (f < 48) { if (y6F == Y_CLOSED) yLeft(); }
    else {
        if (y6F == Y_LEFT) ySpin();
        if (f <= 80) { const u8 a = -(f << 3); s16 dx, dy; vel(&dx, &dy, a, SP(34)); oFire(BST_PELLET, G_RING, a, 40, 0, RK(1, 1, 2, 4), 0); add(&tp, bo.x + dx, bo.y + dy, REG); vel(&dx, &dy, 0x80 - a, SP(34)); tp.speed = 60 - (f >> 1); add(&tp, bo.x + dx, bo.y + dy, REG); if (!(stageT & 3)) se(SE_PULSE); }
    }
    if (f == 32) circAdd(bo.x - SP(40), bo.y + SP(40), FALSE, 3);
    if (f >= 96) Y6E();
}
static void y6P3(u16 f) {                       // gerbes qui retombent
    if (y6F == Y_CLOSED) yOpen();
    if (f >= 48 && f <= 80 && !(stageT & 3)) { oFire(((stageT & 7) >> 2) + 1, G_RNDV, rnd(), 8 + rnd() % 24, 60, 4, 0); tuneT(&tp); addSpec(&tp, bo.x - SP(20), bo.y - SP(4), 0, 11 | FIXV); tp.angle = rnd(); addSpec(&tp, bo.x + SP(24), bo.y - SP(4), 0, 11 | FIXV); se(SE_PULSE); }
    if (f > 80) Y6E(); y6H(f);
}
static void y6P4(u16 f) {
    if (f < 64) y6Ready(); else if (f <= 112) bo.pat = YP(140); else if (f >= 288) { y6Exit(); return; }
    y6M(f, FALSE); if (f == 64) scStart();
}
static void y6P5(u16 f) {
    if (f == 1) { yvx = SP(2); yA = 0; }
    bo.x += yvx; if (bo.x <= SP(48) || bo.x >= SP(336)) yvx = -yvx; bo.y = SP(80) + ((sin_tab[yA] * 3)); yA += 2;
    if (stageT & 15) return;
    if (bossPhase == 6) { oFire(BST_16, G_RING, rnd(), 30, 60, 16, 0); tuneT(&tp); add(&tp, bo.x, bo.y, REG); oFire(BST_CLOUDF, G_RING, tp.angle, 34, 57, ((f - 1) >> 4) + 2, 0); tuneT(&tp); add(&tp, bo.x, bo.y, REG); }
    else { oFire(BST_CLOUDF, G_STACK_A, 0, 32, 76, 7, 0x0A); tuneT(&tp); add(&tp, bo.x, bo.y, FIXV); se(SE_BLAST); oFire(BST_PELLET, G_RNDV, 0, 24, 0, 4, 0); tuneT(&tp); add(&tp, bo.x, bo.y, REG); }
}
static u8 yV; static u8 yE;
static void y6P6(u16 f) {                       // deux lasers et des traits qui se croisent
    y6M(f, TRUE); if (f < 64) { y6Ready(); yV = 16; return; }
    if (f == 64) { lasAdd(0, bo.x, bo.y + SP(32), RK(48, 64, 80, 96), 4, 36, 40); lasAdd(1, cX, cY + SP(40), RK(48, 64, 80, 96), 4, 36, 40); }
    if (f > 128) { y6Exit(); return; }
    bo.pat = YP(140); if (stageT & 7) return;
    oFire(BST_CLOUDF, G_SPREAD, 0x60, yV, 76, 3, 8); tuneT(&tp); add(&tp, bo.x, bo.y, REG); tp.angle = 0x20; add(&tp, bo.x, bo.y, REG); add(&tp, cX, bo.y, REG); tp.angle = 0x60; add(&tp, cX, bo.y, REG); yV += 12; se(SE_KILL);
}
static void y6P7(u16 f) {                       // eventails de plus en plus larges
    y6M(f, TRUE); if (f < 64) { y6Ready(); yE = 2; return; }
    if (f > 128) { y6Exit(); return; }
    bo.pat = YP(140); if (stageT & 3) return;
    oFire(BST_16, G_SPREAD, 0x40 - yE + rnd() % (yE * 2), 12 + (rnd() & 31), 92, 5, 0x10); add(&tp, bo.x, bo.y + SP(32), REG); tp.angle = 0x40 - yE + rnd() % (yE * 2); add(&tp, cX, bo.y + SP(32), REG); se(SE_PULSE); yE += 6;
}
static void y6P8(u16 f) {
    y6M(f, TRUE); if (f < 64) { y6Ready(); return; }
    if (f > 192) { y6Exit(); return; }
    bo.pat = YP(140); if (stageT & 15) return;
    const bool w = !(stageT & 31); oFire(BST_16, w ? G_SPREAD : G_SPREAD_A, w ? 0x40 : 0, 40, 76, w ? 10 : 7, 0x0E); add(&tp, bo.x, bo.y + SP(32), REG); add(&tp, cX, bo.y + SP(32), REG); se(SE_KILL);
}
static void y6Spin(void) { bo.pat = YP(146) + ((stageT & 3) >> 1); }      // l'ombrelle tourne devant elle
static void y6P9(u16 f) {
    if (f <= 48) { if (y6F != Y_SHIELD) yShield(); }
    else if (f < 136 || (rank >= R_HARD && f < 150)) { y6Spin(); if (stageT & 1) add(&tp, bo.x, bo.y, FIXV); if (!(stageT & 3)) se(SE_KILL); if (f >= 136) tp.angle -= y6D; else if (f >= 112) tp.angle += y6D; }
    else bo.pat = YP(146);
    y6B0(f);
    if (f == 48) { oFire(BST_CLOUDF, G_RING, angleTo(PX(bo.x) - px, PX(bo.y) - py) + 0x10, 144, 61, 8, 0); y6D = rank == R_EASY ? 0 : random() & 1 ? 1 : -1; }
    if (f >= 156 || (f == 144 && rank < R_HARD)) Y6E();
}
static void y6P10(u16 f, bool cross) {
    if (f <= 48) { if (y6F != Y_SHIELD) yShield(); }
    else { y6Spin(); if (!(stageT & 7)) { se(SE_KILL); if (cross) { ccAdd(); ccAdd(); } else { oFire(BST_16, G_RING, tp.angle + 2, 48, 76, (f >> 2) + 4, 0); tuneT(&tp); add(&tp, bo.x, bo.y, REG); } } }
    if (!cross) y6B0(f); if (f >= 144) Y6E();
}
static void y6P12(void) {                       // tout a la fin : anneaux croises, de plus en plus vite
    const u16 f = bo.f, v = f & 31; static s8 da = 2; static u8 sp; y6Spin(); if (v & 3) return;
    sp = sp == BST_16 ? BST_PELLET : BST_16; yA2 = 0x82 - yA2; oFire(sp, G_RING, yA2, v + 32, 60, 8, 0); tuneT(&tp); add(&tp, bo.x, bo.y, FIXV); yA2 = 0x80 - yA2; tp.angle = yA2; add(&tp, bo.x, bo.y, FIXV);
    if (!v) { yA2 += 8; da = -da; gatherAdd(bo.x, bo.y, SP(320), 8, da, 9, NULL); }
}
static void y6Next(s16 end) { clearBullets(); bossPhase++; bo.f = bo.seen = bo.mode = 0; bo.hp = bo.hpEnd; bo.hpEnd = end; y6An = 0; bo.pat = 0; y6F = Y_OPEN; }
static bool y6Hit(void) {                       // touche, sauf disparue ; le double partage ses points de vie ; vrai : seuil atteint
    if (bo.pat == YNONE) { bo.hurt = 0; return FALSE; }
    hurtBoss(&bo, TRUE); if (y6Cl == 2) { const u16 d = hitShots(PX(cX), PX(cY), hitRx, hitRy) + bombHits() + beamHit(PX(cX), PX(cY), hitRx, hitRy); if (d) { PTS(d); bo.hurt = 1; bo.hp -= d; se(SE_HIT); } }
    return bo.hp <= bo.hpEnd;
}
static bool y6Dead(bool to, s16 end) { if (!y6Hit() && !to) return FALSE; phaseWon(bo.hp > bo.hpEnd, 20, end ? ET_CIRCLE : ET_HORIZ); y6Next(end); return TRUE; }
static void yuuka6Update(void) {
    u16 f = ++bo.f; if (bo.dying) { las[0].on = las[1].on = 0; sc.on = 0; } else { lasUpdate(); scUpdate(); } ccUpdate();
    switch (bo.dying ? 99 : bossPhase) {
    case 0:
        if (f == 1) { DMA_queueDma(DMA_VRAM, (void*)st0->extra, T_YX * 32, st0->nExtra * 16, 2); shInit(); }
        hurtBoss(&bo, FALSE); if (f > 128) { bossPhase = 1; bo.f = 0; se(SE_BOMB); scEnd = 1; scPix &= ~7; chkPos = 0; shLook(0); }
        return;
    case 1:                                     // des carres blancs couvrent l'ecran, puis decouvrent le damier deja en mouvement
        hurtBoss(&bo, FALSE); if (f >= 32) chkScroll(); if (f >= 64) chkStep(16); else if (!(f & 3) || f == 1) chkStep(f >> 2); if (f < 64) return;
        chkOn = 1; bossPhase = 2; bo.f = bo.seen = bo.mode = 0; bo.hp = 13300; bo.hpEnd = 10600; y6F = Y_OPEN; y6An = 0; y6Path = random() & 1; return;
    case 2:
        if (bo.mode == 0) y6P1(f); else if (bo.mode == 1) y6P2(f); else if (bo.mode == 2) y6P3(f);
        else if (bo.seen % 6 == 5 ? y6Tele(0) : y6Fly()) bo.mode = bo.seen % 3;
        y6Dead(bo.seen >= 10, 7600); return;
    case 3: bo.hurt = 0; if (y6Tele(0)) { bossPhase = 4; bo.f = bo.mode = bo.seen = 0; } return;
    case 4: {
        bool to = FALSE; if (!bo.mode) y6P4(f); else if (y6Tele(1)) { bo.mode = 0; to = bo.seen >= 10; }
        if (bo.mode == 255) { bo.hurt = 0; return; }
        if (y6Dead(to, 5400)) y6Au = 1; return; }
    case 5: case 9: bo.hurt = 0; if (yVan()) { bossPhase++; bo.f = 0; } return;
    case 6: case 10: bo.pat = YNONE; y6P5(f); if (f >= 320 && !(yA & 127)) { bo.y = SP(80); phaseWon(TRUE, 0, ET_SW_NE); clearBullets(); bossPhase++; bo.f = 0; y6An = 0; y6F = Y_VAN; } return;
    case 7: case 11: y6Hit(); if (y6Centre()) { bossPhase++; bo.f = bo.seen = 0; bo.mode = 255; y6An = 0; y6F = Y_CLOSED; y6Cl = 1; y6Last = 255; } return;
    case 8: case 12: {
        bool to = FALSE;
        if (bo.mode == 0) y6P6(f); else if (bo.mode == 1) y6P7(f); else if (bo.mode == 2) y6P8(f);
        else { if (y6Tele(2)) { do bo.mode = random() % 3; while (bo.mode == y6Last); y6Last = bo.mode; to = bo.seen >= 10; } if (!to) { bo.hurt = 0; return; } }
        const bool b = bossPhase == 8; if (y6Dead(to, b ? 3400 : 1200)) { y6Cl = 0; y6Au = b; } return; }
    case 13: hurtBoss(&bo, FALSE); if (y6Centre()) { bossPhase = 14; bo.f = bo.seen = bo.mode = 0; y6An = 0; y6F = Y_CLOSED; } return;
    case 14:
        if (bo.mode == 0) y6P9(f); else if (bo.mode < 3) y6P10(f, bo.mode == 2); else { bo.f = 0; bo.mode = ++bo.seen % 3; }
        if (y6Dead(bo.seen >= 18, 0)) bo.pat = YP(146); return;
    case 15: hurtBoss(&bo, TRUE); if (f >= 128) { bossPhase = 16; yA2 = 0; } return;
    case 16: y6P12(); hurtBoss(&bo, TRUE); if (bo.hp <= 0 || f >= 2500) { bossEnd(ET_NW_SE); bo.pat = YP(146); } return;
    default:
        if (f == 32) chkOn = 0; bossDying();
        if (f == 32) { for (u16 r = 0; r < 32; r++) for (u16 i = 0; i < 32; i++) wipeMap[r][i] = 1; DMA_queueDma(DMA_VRAM, wipeMap, VR_B, 1024, 2); }      // comme l'original : fond noir, il ne reste que les formes
    }
}
static void y6Init(void) { sc.on = 0; memset(cc, 0, sizeof cc); shSt = 255; chkOn = 0; }      // 255 : pas encore de fond anime
static void y6Avant(void) { if (bo.kind != B_YUUKA6 || (pic && pic < P_END)) return; for (u16 i = 0; i < 2; i++) if (las[i].on) { const u8 k = lasSize(i); if (!i || k == lasK) { lasTiles(k); lasCells(i, k, FALSE); } } }
static void y6Plane(void) {
    if (bo.kind == B_YUUKA6 && !bossPhase) return;
    if (sc.on) { const s16 r = sc.r * 7 / 12; disc(sc.x, sc.y, r, 2); if (sc.on == 2) ringDots(sc.x, sc.y, (sc.r + sc.ring) * 7 / 12, 64, 0, dotAt(sc.col)); }
    if (shSt == 255 || bossPhase < 2) return;
    if (chkOn) chkScroll(); shUpdate(); if (!pic || pic >= P_END) shDraw();
}
static void y6Draw(void) {
    bigOff = bo.pat == YNONE && !(bo.dying && bo.f >= 32);
    if (y6Au && !bo.dying) { static const u8 K[4] = {0, 9, 18, 9}; spr(PX(bo.x) - 12, PX(bo.y) - 12, SZ(3, 3), TA(2, T_YX + K[(stageT & 15) >> 2])); }
    if (y6Cl == 2 && !bigOff) { static u8 n; const u16 t = TA(2, T_DYN + 12) | SILH(bo.hurt && (++n & 1)); for (u16 i = 0; i < 4; i++) spr(PX(cX) - 32 + (i & 1) * 32, PX(cY) - 32 + (i >> 1) * 32, SZ(4, 4), t + i * 16); }
    for (u16 i = 0; i < NCC; i++) if (cc[i].on) { const s16 x = PX(cc[i].x) - 12, y = PX(cc[i].y) - 12; if (cc[i].on == 2) spr(x, y, SZ(3, 3), TA(2, T_ENEMY + (cc[i].age >> 2) * 9)); else spr(x, y, SZ(3, 3), TA(2, T_YX + 27 + ((cc[i].age >> 1) & 3) * 9) | SILH(cc[i].hurt)); }
}
