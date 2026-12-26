// Niveau 2 : Kurumi, mini-boss puis boss. Phases, points de vie et motifs de TH04 (midboss2_update, kurumi_update). Inclus par main.c.
static u8 kA;
static u8 kurCel(void) { u8 p = bo.pat; return !p || p == 12 ? (stageT >> 2) & 3 : p == 4 || p == 6 ? (stageT >> 2) & 1 : 0; }
// ------------------------------------------------------------------ mini-boss : va de gauche a droite entre deux tirs ; bossPhase 1 entree, 2 combat, 3 depart
static u8 mPos, mN, mAim;                       // mPos : 0 a gauche, 1 au centre, 2 a droite
static void mid2Start(void) { memset(&bo, 0, sizeof bo); bo.kind = B_MID; bo.x = SP(192); bo.y = SP(-32); bo.vy = SP(1); bo.hp = bo.hpMax = 750; bossPhase = 1; hitRx = hitRy = 14; }
static void mid2Shoot(u16 f) {
    const u8 a = (mPos << 5) + 0x20; const s16 x = bo.x, y = bo.y - SP(16); tp.spawn = BST_PELLET; tp.ox = tp.oy = 0;
    u16 end = 64;
    switch (bo.mode) {
    case 0: if (f & 7) break;
        se(SE_KILL); tp.angle = a; tp.delta = 0x0A;
        if (f & 8) { tp.spawn = BST_CLOUDF; tp.pat = 57; tp.group = G_SINGLE; tp.speed = 42; tuneT(&tp); add(&tp, x, y, REG); tp.delta = 0x0F; }
        tp.group = G_SPREAD; tp.count = 6; tp.speed = 36; tuneT(&tp); add(&tp, x, y, REG); break;
    case 1: end = 32; if (f & 7) break;
        se(SE_KILL); tp.angle = a; tp.speed = 32 + (f >> 1); tp.group = G_RING; tp.count = 32; tuneT(&tp); add(&tp, x, y, REG); break;
    case 2: end = 32; if (f & 3) break;
        se(SE_KILL); tp.speed = 64; tp.group = G_SINGLE; tp.angle = a - 0x18; tuneT(&tp); add(&tp, x, y, REG);
        tp.angle = a - 0x10; add(&tp, x, y, REG); tp.angle = a + 0x18; add(&tp, x, y, REG); tp.angle = a + 0x10; add(&tp, x, y, REG); break;
    default: f--; if (!f) mAim = aim(T106(bo.x), T106(bo.y));
        if (!(f & 7)) {
            se(SE_KILL); tp.speed = 40; tp.group = G_SPREAD; tp.count = 5; tp.delta = 0x10; tp.angle = mAim; tuneT(&tp); add(&tp, x, y, REG);
            tp.speed = 10; tp.angle = aim(T106(bo.x), T106(bo.y)); tp.pat = 76; tp.group = G_SINGLE;
        }
        if ((f & 31) >= 24) { tp.spawn = BST_CLOUDF; tp.speed += 10; add(&tp, x, y, SPE); }
    }
    if (f >= end) { bo.f = 0; bo.mode = 255; }
}
static void mid2Update(void) {
    u16 f = ++bo.f; bo.x += bo.vx; bo.y += bo.vy;
    if (bossPhase == 1) { hurtBoss(&bo, FALSE); if (f >= 96) { bossPhase = 2; bo.f = 0; bo.vy = 0; bo.mode = 0; mPos = 1; mN = 0; } return; }
    if (bossPhase == 3) { bo.hurt = 0; if (bo.y <= 0) { bo.kind = B_NONE; return; } if (!(stageT & 15)) sparkRing(bo.x, bo.y, 8); return; }
    bool fin = FALSE;
    if (bo.mode < 4) mid2Shoot(f);
    else {                                      // entre deux tirs : change de place, puis trois anneaux
        if (f == 1) { u8 d; if (mPos == 1) { d = random() & 1 ? 0 : 2; mPos = d; } else { d = 2 - mPos; mPos = 1; } bo.vx = d ? SP(3) : SP(-3); bo.pat = d ? 6 : 4; }
        if (f == 48 || f == 50 || f == 52) gatherAdd(bo.x, bo.y, SP(96), 8, 2, f == 48 ? 15 : 7, NULL);
        if (f == 48) bo.vx = 0;
        if (f == 52) { bo.f = 0; if (mPos == 1) bo.pat = 0; bo.mode = ++mN & 3; fin = mN > 16; }
    }
    hurtBoss(&bo, TRUE);
    if (bo.hp <= 0) { fin = TRUE; zap(); bonusUnits(18 - mN, 1280, bo.x, bo.y); drop(bo.x, bo.y, I_BOMB); shake = 12; }
    if (fin) { bossPhase = 3; bo.pat = 0; bo.f = 0; bo.vx = 0; bo.vy = SP(-1); bo.hp = 0; sparkRing(bo.x, bo.y, 8); se(SE_BIG); }
}
// ------------------------------------------------------------------ rayons : partent d'une main, laissent trois anneaux ou ils touchent le bord, puis se retirent
#define NRAY 6
static struct { u8 on, a; s16 x, y, ox, oy, vx, vy; } rays[NRAY]; static u8 rayKey[3];      // on : 1 s'allonge, 2 se retire ; unites PC-98
static void rayAdd(s16 dx, u8 a) {
    for (u16 i = 0; i < NRAY; i++) if (!rays[i].on) { rays[i].on = 1; rays[i].a = a; rays[i].x = rays[i].ox = bo.x + dx; rays[i].y = rays[i].oy = bo.y - SP(10); rays[i].vx = sin_tab[a + 64]; rays[i].vy = sin_tab[a]; se(SE_LASER); return; }
}
static bool rayIn(s16 x, s16 y) { return x > 0 && y > 0 && x < SP(384) && y < SP(368); }
static bool raysUpdate(void) {                  // vrai s'il n'y en avait plus aucun
    u16 n = 0;
    for (u16 i = 0; i < NRAY; i++) {
        if (!rays[i].on) { n++; continue; }
        if (rays[i].on == 1) {
            if (rayIn(rays[i].x, rays[i].y)) { rays[i].x += rays[i].vx; rays[i].y += rays[i].vy; continue; }
            const s16 x = rays[i].x - rays[i].vx, y = rays[i].y - rays[i].vy; tp.speed = 32; for (u16 k = 0; k < 3; k++, tp.speed += 6) add(&tp, x, y, FIXV);
            rays[i].on = 2; se(SE_LASER_ON); circAdd(x, y, TRUE, 2);
        } else if (rayIn(rays[i].ox, rays[i].oy)) { rays[i].ox += rays[i].vx; rays[i].oy += rays[i].vy; }
        else rays[i].on = 0;
    }
    return n == NRAY;
}
static void raysDraw(void) {                    // morceaux de 32 pixels, le dernier cale sur l'origine
    for (u16 i = 0; i < NRAY; i++) if (rays[i].on) {
        u8 q = rays[i].a; const bool g = q >= 64; if (g) q = 128 - q; if (q < 8 || q > 24) continue;
        u16 s = 0; while (s < 3 && rayKey[s] != q) s++;
        if (s == 3) { s = q >= 22 ? 0 : q >= 14 ? 1 : 2; rayKey[s] = q; DMA_queueDma(DMA_VRAM, (void*)(ray_tiles + (q - 8) * 96), (T_ENEMY + 162 + s * 12) * 32, 192, 2); }
        const s16 ox = PX(rays[i].ox), oy = PX(rays[i].oy); s16 n = PX(rays[i].x) - ox; if (g) n = -n; const u16 k = divu((u32)sin_tab[q] << 8, sin_tab[q + 64]), at = TA(2, T_ENEMY + 162 + s * 12) | (g ? 0x800 : 0);
        while (n > 0 && spi < 76) { n -= 32; const s16 d = n > 0 ? n : 0; spr(g ? ox - d - 31 : ox + d, oy + (mulu(d, k) >> 8), SZ(4, 3), at); }
    }
}
// ------------------------------------------------------------------ boss
static void kurumiStart(void) {
    memset(&bo, 0, sizeof bo); bo.kind = B_KURUMI; bo.x = SP(192); bo.y = SP(81); bo.hp = bo.hpMax = 4800; bo.hpEnd = 3300; bossPhase = 0; memset(rays, 0, sizeof rays); hitRx = hitRy = 14;
    for (Enemy* e = en; e < en + NE; e++) if (e->on && e->pat >= 146) e->on = 0;      // elle remplace celle que le decor a amenee
}
static void kMove(s8 d) { bo.x = SP(192) + (sin_tab[(u8)(kA + 64)] << 2); bo.y = SP(91) + ((sin_tab[kA] * 5) >> 2); kA += d; }
static void kRings(s8 d) {                      // apres chaque deplacement : jusqu'a cinq anneaux decales
    oFire(BST_PELLET, G_RING, rnd(), 0, 55, 22, 0); tuneT(&tp); tp.speed = 16; for (u16 n = min(bo.seen, 5); n--; tp.speed += 8, tp.angle += d) add(&tp, bo.x, bo.y, FIXV);
}
static bool kStay(u8 modes, s8 d, u16 f) {       // tourne pendant 96 images puis choisit un motif ; vrai apres dix
    kMove(1); if (f < 96) return FALSE;
    bo.f = 0; bo.mode = 1 + random() % modes; if (++bo.seen > 10) return TRUE;
    kRings(d); return FALSE;
}
static void kHands(u16 f, u8 h, u8 n, bool triple) {     // h : 1 main gauche, 2 main droite, 3 les deux
    if (f == 16) bo.pat = 7 + h;
    if (f == 48) { if (h & 1) circAdd(bo.x - SP(12), bo.y - SP(10), FALSE, 3); if (h & 2) circAdd(bo.x + SP(12), bo.y - SP(10), FALSE, 3); se(SE_CHARGE); }
    if (f == 64 || (triple && (f == 80 || f == 96))) { bo.pat = 0; const u8 a = triple ? 0x18 - ((f - 64) >> 1) : 0x18 - (random() & 15); if (h & 1) rayAdd(-SP(12), a); if (h & 2) rayAdd(SP(12), 0x80 - a); }
    if (f <= 64) return;
    oFire(BST_16, G_RING_A, 0, 32, 55, n, 0); tuneT(&tp); if (raysUpdate()) { bo.f = 0; bo.mode = 0; }
}
static void kTurns(void) {                      // phase 3 : deux anneaux qui s'arretent puis repartent de cote, en sens contraire
    kMove(-1); bo.pat = kA > 128 ? 4 : 6; if (stageT % 57) return;
    static u8 alt; const s8 t = alt++ & 1 ? 0x40 : -0x40; oFire(BST_16, G_RING_A, 0, 48, 55, 16, 0); tuneT(&tp); if (clearT) return;
    const s16 x = T106(bo.x) + FX(4), y = T106(bo.y) + FX(4); const u16 step = 65536UL / tp.count;
    for (u16 r = 0; r < 2; r++) { const u8 a = rnd() + aim(x - FX(4), y - FX(4)), v = r ? 32 : 48; u16 q = 0; for (u16 n = tp.count; n--; q += step) addTurn(x, y, a + (q >> 8), v, r ? -t : t, kindOf(55)); }
}
static void kCross(u16 f) {                     // phase 5 : deux files de traits qui se croisent, eventail vers le joueur selon la difficulte
    static u8 r, l, n; if (f < 16) return;
    if (f == 16) { r = -0x20 - (random() & 15); l = (random() & 15) - 0x60; n = 0; }
    if (!(f & 7)) { tp.speed = 16; r += 0x10; l -= 0x10; if (++n > 10) { r = -0x20 - (random() & 15); l = (random() & 15) - 0x60; n = 0; } se(SE_BLAST); }
    tp.spawn = BST_CLOUDF; tp.group = G_SINGLE; tp.pat = 76; tp.angle = r; add(&tp, bo.x + SP(12), bo.y - SP(10), FIXV); tp.angle = l; add(&tp, bo.x - SP(12), bo.y - SP(10), FIXV); tp.speed += 10;
    if (f % RK(255, 128, 32, 8)) return;
    oFire(BST_PELLET, G_SPREAD_A, 0, 32 + (random() & 15), 76, 5, 9); tuneT(&tp); add(&tp, bo.x - SP(12), bo.y - SP(10), SPE);
}
static void kurumiUpdate(void) {
    const u16 f = ++bo.f; bool to = FALSE;
    switch (bossPhase) {
    case 0:
        if (f == 1) pal0 = PC(96, 0, 0);
        if (f == 128) se(SE_CHARGE); if (f >= 288 && !(f & 7)) gatherAdd(bo.x, bo.y, SP(320), 32, -3, f >= 296 ? 9 : 15, NULL);
        if (f >= 320) { bossPhase = 1; bo.f = 0; se(SE_BOMB); wipeInit(); }
        hurtBoss(&bo, FALSE); return;
    case 1:
        if (f < 32) { if (!(f & 1)) wipeStep(f >> 1); } else { bgBoss(); bossPhase = 2; bo.f = 0; bo.mode = 3; kA = 192; se(SE_LASER_ON); }
        hurtBoss(&bo, FALSE); return;
    case 2:
        if (!bo.mode) to = kStay(4, -3, f); else kHands(f, min(bo.mode, 3), bo.mode >= 3 ? 8 : 16, FALSE);
        hurtBoss(&bo, TRUE); if (to || bo.hp <= bo.hpEnd) { phaseWon(to, 10, ET_NW_SE); nextPhase(2050); }
        return;
    case 3:
        raysUpdate(); if (!bo.mode) { if (f >= 128) { bo.f = 0; bo.mode = 1; } } else kTurns();
        to = f > 2000; hurtBoss(&bo, TRUE); if (to || bo.hp <= bo.hpEnd) { phaseWon(to, 10, ET_SW_NE); nextPhase(550); }
        return;
    case 4:
        if (!bo.mode) to = kStay(3, 3, f); else kHands(f, bo.mode, bo.mode == 3 ? 6 : 12, TRUE);
        hurtBoss(&bo, TRUE); if (to || bo.hp <= bo.hpEnd) { phaseWon(to, 10, ET_HORIZ); nextPhase(0); }
        return;
    case 5:
        raysUpdate(); if (!bo.mode) { if (f > 64) { bo.f = 0; bo.mode = 1; bo.pat = 12; } oCenter(); } else kCross(f);
        hurtBoss(&bo, TRUE); if (bo.hp <= 0 || f >= 700) { sparkRing(bo.x, bo.y, 8); bossEnd(ET_VERT); beaten = f < 600; }
        return;
    default: if (bo.f < 32) { raysUpdate(); oCenter(); } else memset(rays, 0, sizeof rays); bossDying();
    }
}
static void kurumiRing(void) {      // aussi Orange, blanc et bleu pale
    if (bo.kind == B_ORANGE && !bossPhase && bo.f >= 192) { entreeCercles(bo.x + SP(8), bo.y - SP(16), 352 - bo.f, 15, 9); return; }
    // avant le combat : trois cercles rouges se referment sur elle
    if (bo.kind != B_KURUMI || bossPhase || bo.f <= 128) return;
    entreeCercles(bo.x, bo.y, 320 - bo.f, 7, 6);
}
