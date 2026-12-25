// Niveau 1 : la fleur (mini-boss) et Orange. Phases, points de vie et motifs de TH04 (midboss1_update, orange_update). Inclus par main.c.
// ------------------------------------------------------------------ mini-boss : la graine remonte dans l'herbe, eclot, puis tire
static u8 mA;
static void mid1Start(void) { memset(&bo, 0, sizeof bo); bo.kind = B_MID; bo.x = SP(192); bo.y = SP(368); bo.hp = 800; bo.hpMax = 620; bossPhase = 0; }
static void patch(s16 y, const u16* t) {          // deux tuiles dans le decor, a la hauteur y (pixels MD)
    if (y < 0 || y > 223) return;
    DMA_queueDma(DMA_VRAM, (void*)t, VR_B + ((((y - scPix) & 255) >> 3) << 6) + 13 * 2, 2, 2);
}
static void mid1Hit(s16 rx, s16 ry, bool hittable) { hitRx = rx; hitRy = ry; hurtBoss(&bo, hittable); }
static void mid1Update(void) {
    u16 f = ++bo.f;
    if (bo.dying) { if (f >= 128) bo.kind = B_NONE; return; }      // huit images de la grande explosion, seize trames chacune
    switch (bossPhase) {
    case 0: bo.y -= SP(1); patch(PX(bo.y) - 8, st0->patch); patch(PX(bo.y), st0->patch + 2);
        if (f >= 288) { bossPhase = 1; bo.f = 0; patch(PX(bo.y) - 8, st0->patch + 4); patch(PX(bo.y), st0->patch + 6); bo.y -= SP(4); bo.pat = 0; sparkRing(bo.x, bo.y, 0); se(SE_PULSE); }
        return;
    case 1: bo.y += 2; if (bo.pat < 3) { if (!(f & 7)) bo.pat++; } else if (f >= 96) { bossPhase = 2; bo.f = 0; bo.pat = 4; bo.y -= SP(16); sparkRing(bo.x, bo.y, 0); se(SE_PULSE); }
        mid1Hit(9, 7, FALSE); return;
    case 2: bo.y += 2; if (bo.pat < 7) { if (!(f & 7)) bo.pat++; } else { bossPhase = 3; bo.f = 0; }
        mid1Hit(14, 9, FALSE); return;
    default: break;
    }
    bo.y += 2; bo.pat = 7 + (stageT >> 3) % 5; bool left = scSpeed > 2 || scEnd;      // le defilement repart : elle disparait
    if (!left) {
        if (f == 1) mA = 0;
        if (bo.y < SP(256) && !(f & 7)) {
            tp = (Tmpl){BST_16, G_SINGLE, mA, 32, 76, 0, 0, 0, 0}; tuneT(&tp);
            tp.angle = mA; add(&tp, bo.x, bo.y - SP(1), SPE); tp.angle = 0x80 - mA; add(&tp, bo.x, bo.y - SP(1), SPE); mA += 0x0C;
        }
        mid1Hit(14, 9, TRUE);
    }
    if (left || bo.hp <= 0) midEnd(5);
}
// ------------------------------------------------------------------ Orange
static u8 oA, oV; static s8 oD;
static void orangeStart(void) { memset(&bo, 0, sizeof bo); bo.kind = B_ORANGE; bo.x = SP(192); bo.y = SP(40); bo.hp = bo.hpMax = 3050; bo.hpEnd = 1950; bossPhase = 0; }
static void oFire(u8 spawn, u8 g, u8 a, u8 v, u8 pat, u8 n, u8 d) { tp = (Tmpl){spawn, g, a, v, pat, n, d, 0, 0}; }
static bool oPrep(u16 f) {                      // avant chaque motif : trois anneaux, glisse vers un point au hasard, cercle blanc ; vrai a partir de l'image 86
    if (f == 70 || f == 72 || f == 74) gatherAdd(bo.x, bo.y, f == 70 ? SP(64) : SP(64), 8, 2, 7, NULL);
    if (f < 16) return FALSE;
    if (f == 16) { bo.vx = ((s16)(random() % SP(320)) + SP(32) - bo.x) >> 6; bo.vy = ((s16)(random() % SP(96)) + SP(64) - bo.y) >> 6; }
    if (f < 70) { bo.x += bo.vx; bo.y += bo.vy; } else if (f == 70) circAdd(bo.x, bo.y, FALSE, 3);
    return f >= 86;
}
static void oPattern(u16 f) {                   // phase 2 : quatre motifs
    static u8 rA; const u16 t = stageT;
    if (!oPrep(f)) return;
    switch (bo.mode) {
    case 1:                                     // deux bras qui tournent
        if (f == 86) { bool r = random() & 1; oA = r ? 0x80 : 0; oD = r ? -0x0B : 0x0B; }
        if (!(t & 1)) { oFire(BST_PELLET, G_RING, oA, 30, 0, 2, 0); add(&tp, bo.x, bo.y, REG); tp.angle += 5; tp.speed = 20; add(&tp, bo.x, bo.y, REG); oA += oD; se(SE_PULSE); }
        break;
    case 2:                                     // deux eventails qui encadrent le joueur, de plus en plus vite
        if (f == 86) { oA = aim(T106(bo.x), T106(bo.y)); oV = 16; }
        if (!(t & 3)) { oFire(BST_CLOUDF, G_SPREAD, oA - 0x20, oV, 52, 3, 0x0C); tuneT(&tp); add(&tp, bo.x, bo.y, SPE); tp.angle += 0x40; add(&tp, bo.x, bo.y, SPE); se(SE_KILL); oV += 6; }
        break;
    case 3: if (!(t & 7)) { oFire(BST_16, G_RING_A, 0, 32, 52, 16, 0); tuneT(&tp); add(&tp, bo.x, bo.y, REG); se(SE_PULSE); } break;
    default: if (!(t & 7)) { rA += 8; oFire(BST_PELLET, G_RING, rA, 30, 0, 8, 0); tuneT(&tp); add(&tp, bo.x - SP(32), bo.y, REG); add(&tp, bo.x + SP(32), bo.y, REG); se(SE_PULSE); }
    }
    if (f >= 118) bo.mode = 0;
}
static void oWave(u16 f) {                      // phase 3 : traverse l'ecran en ondulant, tirs au hasard des deux cotes
    if (f == 1) { bo.vx = bo.x < SP(192) ? 16 : -16; oA = 0; }
    bo.vy = sin_tab[oA] >> 4; if (bo.y >= SP(96)) bo.vy = -16; if (bo.y <= SP(48)) bo.vy = 16;
    oA += 2; bo.x += bo.vx; bo.y += bo.vy; if (bo.x <= SP(32) || bo.x >= SP(352)) bo.vx = -bo.vx;
    if ((stageT & 3) || (rank == R_EASY && !(stageT & 7))) return;
    oFire(random() & 1 ? BST_CLOUDF : BST_PELLET, G_RND, rnd(), 32, 52, bo.hp > 700 ? 1 : rank == R_LUNATIC ? 4 : 2, 0); tuneT(&tp); add(&tp, bo.x - SP(32), bo.y, REG);
    tp.spawn = random() & 1 ? BST_CLOUDF : BST_PELLET; tp.angle = rnd(); add(&tp, bo.x + SP(32), bo.y, REG);
}
static void oSpiral(u16 f, s16 x, s16 y) {      // phase 4 : une branche de plus toutes les 64 images, puis des boulettes blanches a contresens
    if (f == 96 || f == 160 || f == 224 || f == 288) gatherAdd(x, y, SP(64), 8, 2, 9, NULL);
    if (f == 112 || f == 160 || f == 240 || f == 304) circAdd(x, y, FALSE, 3);
    if (stageT & 3) return;
    oA -= 7; oFire(BST_PELLET, G_SINGLE, oA, 32, 0, 0, 0); tuneT(&tp); add(&tp, x, y, FIXV);
    for (u16 k = f < 128 ? 0 : f < 192 ? 1 : f < 256 ? 2 : 3; k--;) { tp.angle += 0x40; add(&tp, x, y, FIXV); }
    if (f >= 320) { tp.speed += 16; tp.spawn = BST_16; tp.pat = 52; tp.angle = -tp.angle - 0x20; add(&tp, x, y, FIXV); tp.angle += 0x80; add(&tp, x, y, FIXV); }
}
static void oCenter(void) {
    if (bo.x < SP(191)) bo.vx = 24; else if (bo.x > SP(193)) bo.vx = -24;
    if (bo.y < SP(79)) bo.vy = 12; else if (bo.y > SP(81)) bo.vy = -12;
    bo.x += bo.vx; bo.y += bo.vy;
}
static void orangeUpdate(void) {
    u16 f = ++bo.f; hitRx = 14; hitRy = 9; if (bossPhase < 2) hitRx = 9;
    switch (bossPhase) {
    case 0:
        if (f == 1) { pal0 = PC(0, 0, 96); bgAlt(); }       // apres le dialogue
        if (f == 192) { bo.pat = 2; se(SE_CHARGE); }
        if (f > 320 && !(f & 7)) gatherAdd(bo.x + SP(8), bo.y - SP(40), SP(320), 32, 3, 7, NULL);
        if (f >= 352) { bossPhase = 1; bo.f = 0; se(SE_BOMB); wipeInit(); }
        hurtBoss(&bo, FALSE); break;
    case 1:
        if (f < 32) { if (!(f & 1)) wipeStep(f >> 1); }
        else { bgBoss(); bossPhase = 2; bo.f = 0; bo.mode = 0; bo.pat = 4; oFire(BST_PELLET, G_RING, 0, 64, 0, 16, 0); tuneT(&tp); for (u16 i = 0; i < 3; i++, tp.speed -= 16) add(&tp, bo.x, bo.y, REG); se(SE_LASER_ON); }
        hurtBoss(&bo, FALSE); break;
    case 2: {
        bool to = FALSE;
        if (!bo.mode) { bo.f = 0; do bo.mode = 1 + (random() & 3); while (bo.mode == bo.prev); bo.prev = bo.mode; to = ++bo.seen >= 16; } else oPattern(f);
        hurtBoss(&bo, TRUE); if (to || bo.hp <= bo.hpEnd) { phaseWon(to, 5); nextPhase(450); bo.pat = 4; pal0 = PC(112, 0, 112); }
        break; }
    case 3:
        if (!bo.mode) { if (f > 128) { bo.f = 0; bo.mode = 1; } } else oWave(f);
        hurtBoss(&bo, TRUE); if (f > 1500 || bo.hp <= bo.hpEnd) { phaseWon(f > 1500, 5); nextPhase(0); bo.pat = 8; pal0 = PC(144, 0, 32); }
        break;
    case 4: {
        const s16 x = bo.x + SP(8), y = bo.y - SP(16);
        if (!bo.mode) { if (f == 96) gatherAdd(x, y, SP(64), 8, 2, 9, NULL); if (f == 112) circAdd(x, y, FALSE, 3); if (f > 128) { bo.f = 0; bo.mode = 1; } oCenter(); } else oSpiral(f, x, y);
        hurtBoss(&bo, TRUE); if (f > 600 || bo.hp <= 0) { boom(PX(bo.x) - 16, PX(bo.y)); boom(PX(bo.x) + 16, PX(bo.y)); sparkRing(bo.x, bo.y, 2); bossEnd(); }
        break; }
    default: if (bo.f < 32) oCenter(); bossDying();
    }
}
