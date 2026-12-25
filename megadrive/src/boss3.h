// Niveau 3 : mini-boss puis Elly. Phases, points de vie et motifs de TH04 (midboss3_update, elly_update). Inclus par main.c.
// ------------------------------------------------------------------ mini-boss : quatre motifs, un vol de 64 images entre deux ; bossPhase 1 entree, 2 combat
static u8 m3N, m3Flip, m3A;
static void mid3Start(void) { memset(&bo, 0, sizeof bo); bo.kind = B_MID; bo.x = SP(192); bo.y = SP(-32); bo.vy = SP(4); bo.hp = bo.hpMax = 850; bossPhase = 1; hitRx = hitRy = 14; }
static void mid3Shoot(u16 f) {
    const s16 x = bo.x, y = bo.y - SP(16);
    switch (bo.mode) {
    case 0:                                     // anneau, puis deux files de part et d'autre du joueur
        if (f == 2) { m3A = aim(T106(bo.x), T106(bo.y)); oFire(BST_16, G_RING, 0, 40, 57, 32, 0); tuneT(&tp); add(&tp, x, y, REG); }
        if (!(f & 3)) { oFire(BST_PELLET, G_SPREAD, m3A, 52, 57, 2, 0x0C); tuneT(&tp); add(&tp, x, y, REG); se(SE_KILL); }
        break;
    case 1: if (f >= 32) { oFire(BST_CLOUDB, G_RING, rnd(), 40, 57, 32, 0); tuneT(&tp); add(&tp, x, y, FIXV); se(SE_PULSE); } break;
    case 2:                                     // deux files qui balaient un tour
        if (f == 1) m3A = 128;
        if (!(f & 1)) { oFire(BST_PELLET, G_SPREAD, m3A, 46, 0, 2, 0x12); m3A -= 8; tuneT(&tp); add(&tp, x, y, REG); se(SE_KILL); }
        break;
    default:                                    // anneaux de traits, decales de 6
        if (f == 1) m3A = rnd();
        if (f % 6 == 0) { oFire(BST_16, G_RING, m3A, 32, 76, 24, 0); tuneT(&tp); add(&tp, x, y, FIXV); se(SE_PULSE); m3A += 6; }
    }
    if (f >= 32) { bo.f = 0; bo.mode = 255; }
}
static void mid3Update(void) {
    static const u8 FLY[12] = {0x18, 0x68, 0x98, 0xE8, 0x00, 0x60, 0xA0, 0x40, 0xE0, 0x80, 0x20, 0x60};      // toujours vers l'interieur du terrain ; au treizieme vol il s'en va
    u16 f = ++bo.f; if (bo.dying) { if (f >= 128) bo.kind = B_NONE; return; }
    bo.x += bo.vx; bo.y += bo.vy;
    if (bossPhase == 1) { hurtBoss(&bo, FALSE); if (f >= 20) { bossPhase = 2; bo.f = 0; bo.vy = 0; bo.mode = random() & 3; m3Flip = random() & 1; m3N = 0; } return; }
    if (bo.mode < 4) mid3Shoot(f);
    else {
        if (m3N < 12) {
            if (f == 64 || f == 66 || f == 68) gatherAdd(bo.x, bo.y, SP(64), 8, 2, f == 64 ? 7 : 9, NULL);
            if (f == 64) bo.vx = bo.vy = 0;
            if (f == 68) { bo.f = 0; bo.mode = m3N & 3; bo.pat = 0; }
        }
        if (f == 1) { const u8 a = FLY[m3N]; vel(&bo.vx, &bo.vy, m3Flip ? 0x80 - a : a, 32); m3N++; }
        if (bo.f) { const u8 k = (f & 15) >> 2; bo.pat = f & 16 ? 3 - k : k; }      // il tourne sur lui-meme en volant
    }
    if (bo.y >= SP(368) || bo.x <= 0 || bo.x >= SP(384)) { bo.kind = B_NONE; return; }
    hurtBoss(&bo, TRUE);
    if (bo.hp <= 0) { const u16 v = scSpeed; drop(bo.x, bo.y, I_1UP); midEnd(20 - m3N); scSpeed = v; }      // le defilement ne change pas
}
// ------------------------------------------------------------------ la faux : lancee vers le joueur, le suit, ralentit pres d'un bord et revient ; les tirs la repoussent vers le haut
static u8 sOn, sSt, sA, sV; static s8 sTurn; static u16 sT; static s16 sX, sY, eT, eR; static u8 eA;      // eT, eR, eA : ronde d'Elly (temps, rayon, angle)
#define T_FAUX (T_ENEMY + 198)
static void eThrow(void) { sV = 8; sA = aim(T106(bo.x), T106(bo.y)); sSt = 1; sT = 0; sOn = 0; sTurn = 0; }
static void scythe(void) {
    switch (sSt) {
    case 1:
        if (sT < 64) { if (!(sT & 7)) bo.pat = sT >> 3; if (!sT) se(SE_CHARGE); if (sT == 56) { se(SE_PULSE); sOn = 1; sX = bo.x; sY = bo.y; } sT++; break; }
        bo.pat = 7; sSt = 2;                    // fall through
    case 2:
        if (sT < 80) {
            const u8 d = aim(T106(sX), T106(sY)) - sA; sTurn = d >= 0x10 && d < 0x80 ? 1 : d >= 0x80 && d <= 0xF0 ? -1 : 0;
            if (sTurn) sV += stageT & 1; else sV++; sA += sTurn;
        } else sV += stageT & 1;
        sT++; if (sX <= SP(64)) sSt = 3; else if (sX >= SP(320)) sSt = 4; else if (sY >= SP(304)) sSt = 5; else if (sY <= SP(32)) sSt = 6;
        break;
    case 3: case 4: case 5: case 6: sV -= 4; sA += sTurn; if (sSt == 4) sA += sTurn ? sTurn : 1; if (sV <= 4) sSt = 7; break;
    case 7: sA = angleTo(T106(bo.x) - T106(sX), T106(bo.y) - T106(sY)); sV += 8; if (abs(bo.x - sX) < SP(16) && abs(bo.y - sY) < SP(16)) { sSt = 8; sOn = 0; sT = 0; } break;
    case 8: if (sT < 32) { if (!(sT & 7)) bo.pat = (31 - sT) >> 2; } else { bo.pat = 0; sSt = 0; } sT++; break;
    }
    if (!sOn) return;
    s16 vx, vy; vel(&vx, &vy, sA, sV); const s16 x = PX(sX), y = PX(sY); const u16 d = hitShots(x, y, 19, 19) + bombHits() + beamHit(x, y, 19, 19); PTS(d); vy -= d >> 1; sX += vx; sY += vy;
    const s16 dx = PX(sX) - px, dy = PX(sY) - py; if (dx > -14 && dx < 14 && dy > -14 && dy < 14) touch = TRUE;
}
static void scytheDraw(void) {                  // quatre images, les deux dernieres sont les premieres retournees
    if (!sOn || sX < 0 || sX >= SP(384) || sY < 0 || sY >= SP(368)) return;
    const u16 k = (stageT >> 1) & 3, r = k & 2, t = TA(3, T_FAUX + (k & 1) * 20) | (r ? 0x1800 : 0); const s16 x = PX(sX) - 20, y = PX(sY) - 16;
    spr(x + (r ? 8 : 0), y, SZ(4, 4), t); spr(x + (r ? 0 : 32), y, SZ(1, 4), t + 16);
}
// ------------------------------------------------------------------ Elly ; bossPhase 1 : invincible, le lac envoie ses ennemis ; 3 a 7 : cinq series de motifs, bo.hp ne remonte pas entre elles
static void ellyStart(void) { memset(&bo, 0, sizeof bo); bo.kind = B_ELLY; bo.x = SP(192); bo.y = SP(64); bo.hp = bo.hpMax = 6000; bossPhase = 0; hitRx = hitRy = 14; sOn = sSt = 0; }
static void eMove(void) {                       // aller-retour vers le bas a gauche, arc de cercle, puis l'inverse
    if (eT < 128) { eR += 8; eA = 96; } else if (eT < 256) eA--; else if (eT < 384) eR -= 8; else if (eT < 512) { eR += 8; eA = 32; } else if (eT < 640) eA++; else if (eT < 768) eR -= 8; else { eR += 8; eA = 96; eT = 0; }
    bo.x = SP(192) + (mul16(sin_tab[(u8)(eA + 64)], eR) >> 8); bo.y = SP(96) + (mul16(sin_tab[eA], eR) >> 8); eT++;
}
static u8 ePrep(u16 f) {                        // concentration : 0 = le motif peut commencer, 2 = premiere image
    if (f > 32) return 0;
    if (f == 1 || f == 8 || f == 16) { const u8 c = f == 1 ? 14 : 7; gatherAdd(bo.x, bo.y, SP(192), 8, -2, c, NULL); gatherAdd(bo.x, bo.y, SP(192), 8, 2, c, NULL); if (f == 16) circAdd(bo.x, bo.y, FALSE, 3); }
    return f == 32 ? 2 : 1;
}
static void eEnd(void) { bo.mode = 255; bo.f = 0; }
static void eLast(void) { eEnd(); oFire(BST_CLOUDB, G_RING_A, 0, 32, 57, 48, 0); tuneT(&tp); add(&tp, bo.x, bo.y, FIXV); }
static void eFan(u16 f, s8 d) {                 // eventails de quatre qui balaient
    if (!(f & 3)) { const u8 a = tp.angle; oFire(BST_CLOUDF, G_SPREAD, a, 44 + (f >> 3), 52, 4, 0x0C); tuneT(&tp); add(&tp, bo.x, bo.y, REG); tp.angle = a + d; }
}
static void eStart(u8 a) { tp.angle = aim(T106(bo.x), T106(bo.y)) + a; }
static void eWalk(u16 f, u16 n) {               // motifs a la faux : se terminent quand elle est revenue
    while (n--) eMove();
    if (f == 16) {
        eThrow();
        switch (bo.mode) {
        case 0: tp.angle = 0xC0; break;
        case 4: oFire(BST_CLOUDF, G_SINGLE_A, 0x40, 64, 55, 0, 0); tuneT(&tp); break;
        case 6: oFire(BST_PELLET, G_RING_A, 0, 32, 0, 16, 0); tuneT(&tp); break;
        }
    }
    if (f <= 16) return;
    switch (bo.mode) {
    case 0: if (!(stageT & 15)) { const u8 a = tp.angle; oFire(BST_16, G_SPREAD, a, 48, 92, 5, 0x10); tuneT(&tp); add(&tp, bo.x, bo.y, REG); tp.angle = a - 0x10; } break;
    case 2: if (!(f & 15)) { oFire(BST_PELLET, G_RING_A, 0, 32, 0, 8, 0); add(&tp, bo.x, bo.y, REG); } break;
    case 4: if (!(stageT & 7)) { add(&tp, bo.x, bo.y, REG); tp.angle = -tp.angle; add(&tp, bo.x, bo.y, REG); tp.angle = -tp.angle - 3; se(SE_KILL); } break;
    case 6: if (!(f & 15)) { add(&tp, bo.x, bo.y, REG); se(SE_KILL); } break;
    default:
        if (!(f & 15)) { oFire(BST_16, G_RING_A, 0, 57, 76, 16, 0); tuneT(&tp); add(&tp, bo.x, bo.y, REG); se(SE_KILL); }
        if (bo.hp <= 200) { oFire(BST_PELLET, G_RND, 0, 32, 0, 2, 0); tuneT(&tp); add(&tp, bo.x, bo.y, REG); }
    }
    if (!sSt) eEnd();
}
static void eStand(u16 f) {                     // motifs sur place, apres concentration
    const u8 p = ePrep(f); if (p == 1) return;
    if (p == 2) {
        if (bo.mode == 1 || bo.mode == 3) eStart(-0x40); else if (bo.mode == 5) eStart(0x40);
        else { oFire(BST_PELLET, G_RING, rnd(), 32, 0, 16, 0); tuneT(&tp); add(&tp, bo.x - SP(32), bo.y, REG); tp.angle = rnd(); add(&tp, bo.x + SP(32), bo.y, REG); tp.angle = rnd(); add(&tp, bo.x, bo.y - SP(32), REG); tp.angle = rnd(); add(&tp, bo.x, bo.y + SP(32), REG); se(SE_PULSE); }
        return;
    }
    if (bo.mode == 7) { if (f >= 80) eLast(); return; }
    if (!(f & 3)) se(SE_PULSE);
    if (bo.mode == 1) {
        if (f == 72) tp.angle += 0x40; else if (f >= 144) eLast();
        else if (!(f & 1)) { const u8 a = tp.angle; oFire(BST_PELLET, G_SPREAD, a, 64, 0, 2, 0x0C); tuneT(&tp); add(&tp, bo.x, bo.y, REG); tp.angle = a + (f < 72 ? 4 : -2); }
    } else if (f < 80) eFan(f, bo.mode == 3 ? 0x0B : -0x0B);
    else eLast();
}
static const s16 eH[5] = {4700, 3300, 2100, 700, 0};      // points de vie qui terminent chaque serie
static void eSerie(void) { bo.mode = 255; bo.f = 0; bo.hpEnd = eH[++bossPhase - 3]; }
static void eNext(void) {                       // motif suivant ; chaque serie finit au bout d'un certain nombre
    static const u8 M[5] = {1, 3, 3, 3, 3}, B[5] = {0, 0, 2, 4, 5}, N[5] = {8, 16, 24, 32, 40}; const u8 s = bossPhase - 3;
    bo.seen++; bo.f = 0; bo.mode = B[s] + (bo.seen & M[s]);
    if (bo.seen < N[s]) return;
    if (s == 4) { bossEnd(); beaten = 0; return; }
    phaseWon(TRUE, 0); eSerie(); bo.hp = 6000 - 1500 * (s + 1);
}
static void ellyUpdate(void) {
    u16 f = bo.f;
    if (!bo.dying || f < 32) scythe(); else sOn = sSt = 0;
    switch (bo.dying ? 9 : bossPhase) {
    case 0:                                     // apres le dialogue ; les ennemis du lac et la faux remplacent ceux du niveau
        DMA_queueDma(DMA_VRAM, (void*)st0->extra, (T_ENEMY + 144) * 32, 54 * 16, 2); DMA_queueDma(DMA_VRAM, (void*)(st0->extra + 54 * 8), T_FAUX * 32, 40 * 16, 2);
        sOn = sSt = 0; bossPhase = 1; bo.f = 0; bo.mode = 0; pal0 = PC(0, 0, 128); return;
    case 1:                                     // le compteur avance de deux par image, comme dans l'original
        bo.x += bo.vx; bo.y += bo.vy;
        if (!bo.mode) { if (f == 32) eThrow(); else if (f > 32 && !sSt) { bo.mode = 255; bo.f = 0; } }
        else if (f <= 64) bo.vx = !bo.seen || bo.seen == 3 ? -16 : 16;
        else { bo.seen = (bo.seen + 1) & 3; bo.mode = 0; bo.f = 0; bo.vx = 0; }
        bo.f += 2; hurtBoss(&bo, FALSE);
        if (stageT >= 9240) { bossPhase = 2; bo.f = 0; se(SE_BOMB); bo.vy = 8; wipeInit(); }
        return;
    case 2:
        bo.x += bo.vx; bo.y += bo.vy; bo.vx = bo.x < SP(192) ? 32 : bo.x >= SP(193) ? -32 : 0;
        hurtBoss(&bo, FALSE); f = ++bo.f; if (f < 32) { if (!(f & 1)) wipeStep(f >> 1); return; }
        bgBoss(); pal0 = 0; eT = eR = 0; eA = 0; bo.x = SP(192); bo.y = SP(96); bo.vx = bo.vy = 0; bo.hp = 6000; bo.f = 0; bo.mode = 0; bo.seen = 0; bossPhase = 3; bo.hpEnd = eH[0]; return;
    case 3: case 4: case 5: case 6: case 7:
        if (bo.mode == 255) { if (f < 32) eMove(); else eNext(); }
        else if (bo.mode == 0 || bo.mode == 2 || bo.mode == 4) eWalk(f, bo.mode == 4 ? 2 : 1); else if (bo.mode == 6 || bo.mode == 8) eWalk(f, 2); else eStand(f);
        if (bo.dying) return;
        bo.f++; hurtBoss(&bo, TRUE);
        if (bo.hp <= 0) { boom(PX(bo.x), PX(bo.y) - 18); boom(PX(bo.x), PX(bo.y) + 18); sparkRing(bo.x, bo.y, 2); bossEnd(); }
        else if (bo.hp <= bo.hpEnd) { phaseWon(FALSE, 10); eSerie(); }
        return;
    default: bo.f++; bossDying();
    }
}
