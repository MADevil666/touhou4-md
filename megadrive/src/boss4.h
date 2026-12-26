// Niveau 4 : mini-boss (deux passages), puis Marisa si on joue Reimu, Reimu si on joue Marisa. midboss4_update, marisa_update, reimu_update de TH04. Inclus par main.c, apres le decor.
// ------------------------------------------------------------------ images d'ennemis : 34 pour 32 places. Fleurs (vagues 1700-2664 puis 6500-7964) et disques (3400-4100) partagent les places 20 a 25
#define X4_BITS (st0->extra + 54 * 8)           // apres les 6 disques : 4 satellites, puis 4 orbes bleus et 4 jaunes
#define X4_ORBS (st0->extra + 90 * 8)
#define T_SAT (T_ENEMY + 72)                    // pendant le boss, a la place des ennemis (les 8 premieres images, la mort, restent)
static u8 en4Set;
static void en4Tiles(void) {
    if (stageT < 2) en4Set = 0;
    const u8 k = stageT >= 3350 && stageT < 5500; if (k == en4Set) return;
    en4Set = k; DMA_queueDma(DMA_VRAM, (void*)(k ? st0->extra : st0->enemy + 180 * 8), (T_ENEMY + 180) * 32, 54 * 16, 2);
}
static u16 en4(u16 c) { return c < 16 ? c : c < 22 ? c + 4 : c < 26 ? c - 2 : c < 32 ? c : c - 24; }      // disques 128-133, fleurs 134-137, scies 138-143, fille 144-155
// Donnees du boss selon le personnage : fond et portraits
static const StageData* stage4(void) {
    static StageData s; memcpy(&s, &stages[3], sizeof s);
    if (chr == REIMU) { s.bossBg = boss_tiles4m; s.bossMap = boss_map4m; s.nBossBg = sizeof boss_tiles4m / 32; } else s.bossFace += NFACE3 * 512;
    return &s;
}
// ------------------------------------------------------------------ mini-boss : quatre motifs, une traversee entre deux ; il revient a l'image 5600
static u8 m4N, m4A, m4Alt, m4Two;
static void mid4Start(void) {
    m4Two = stageT >= 5600; if (!m4Two) m4Alt = 1; memset(&bo, 0, sizeof bo); bo.kind = B_MID; bo.x = SP(m4Two ? 240 : 144); bo.y = SP(-32); bo.vx = SP(m4Two ? -4 : 4); bo.vy = SP(2); bo.hp = bo.hpMax = 1200; bossPhase = 1; hitRx = hitRy = 14;
}
static void m4Aim(s16 x, s16 y) { m4A = aim(T106(x), T106(y)); }
static void mid4Shoot(u16 f) {
    static const u8 END[4] = {152, 144, 160, 152}, DOWN[4] = {159, 151, 165, 159}, STOP[4] = {127, 120, 136, 127};
    const s16 x = bo.x, y = bo.y - SP(16); const u8 m = bo.mode;
    if (f <= 24) { bo.pat = f >> 3; if (f == 24) { se(SE_HIT + 2); if (m == 2) { m4A = x < SP(192) ? 0x36 : 0x56; m4Alt++; } else if (m == 3) m4A = -0x20; } return; }
    if (f > STOP[m]) { bo.pat = f <= DOWN[m] ? (DOWN[m] - f) >> 3 : 0; if (f >= END[m]) { bo.f = 0; bo.mode = 255; bo.pat = 0; } return; }
    switch (m) {
    case 0:                                     // paires et boules jaunes, vitesses et angles au hasard autour du joueur
        if (f & 3) break;
        oFire(BST_PELLET, G_SPREAD_A, random() % 0x60 - 0x30, 32 + random() % 24, 0, 2, 6); tuneT(&tp); add(&tp, x, y, REG);
        oFire(BST_16, G_SPREAD_A, random() % 0x60 - 0x30, 32 + random() % 24, 58, tp.count, tp.delta); add(&tp, x, y, REG); se(SE_KILL); break;
    case 1: {                                   // eventails, et une file de traits de plus en plus rapides
        const u8 s = (f - 25) & 31;
        if (!(f & 7)) { const u8 n = (rnd() & 3) * 2 + 1; oFire(BST_PELLET, G_SPREAD_A, 0, 50, 0, n, 10 + (rnd() & 7)); tuneT(&tp); add(&tp, x, y, FIXV); }
        if (!s) m4Aim(bo.x, bo.y);
        if (!(s & 3)) { oFire(BST_16, G_SINGLE, m4A, 40 + 3 * s, 92, 1, 0); tuneT(&tp); add(&tp, x, y, FIXV); se(SE_KILL); }
        break; }
    case 2:                                     // files de douze, l'une vers le joueur ou en balayage, l'autre symetrique
        if ((f - 25) & 15) break;
        if (m4Alt & 1) m4Aim(bo.x, bo.y); else m4A -= 8;
        oFire(BST_16, G_STACK, m4A, 16, 58, 12, 7); add(&tp, x, y, FIXV); tp.angle = (bo.x <= SP(192) ? 0x60 : -0x60) - m4A; add(&tp, x, y, FIXV); se(SE_KILL); break;
    default:                                    // eventail de trois qui balaie, en miroir a gauche
        if (f & 2) break;
        oFire(BST_PELLET, G_SPREAD, bo.x < SP(192) ? 0x80 - m4A : m4A, 60, 0, 3, 6); tuneT(&tp); add(&tp, x, y, REG); se(SE_KILL); m4A += 6;
    }
}
static void mid4Update(void) {
    const u16 f = ++bo.f; if (bo.dying) { if (f >= 128) bo.kind = B_NONE; return; }
    bo.x += bo.vx; bo.y += bo.vy;
    if (bossPhase == 1) { hurtBoss(&bo, FALSE); if (f >= 48) { bossPhase = 2; bo.f = 0; bo.vx = bo.vy = 0; bo.mode = 0; m4N = 0; } goto pose; }
    if (bo.mode < 4) mid4Shoot(f);
    else if (f == 1) bo.vx = bo.x >= SP(180) ? SP(-4) : SP(4);
    else if (m4N < 8 && (bo.x <= SP(48) || bo.x >= SP(336))) { bo.vx = 0; bo.f = 0; bo.mode = ++m4N & 3; }
    if (bo.y >= SP(368) || bo.x <= 0 || bo.x >= SP(384)) { bo.kind = B_NONE; return; }
    hurtBoss(&bo, TRUE);
    if (bo.hp <= 0) { const u16 v = scSpeed; drop(bo.x, bo.y, m4Two ? I_1UP : I_BOMB); midEnd(30 - m4N); scSpeed = v; return; }      // le defilement ne change pas
pose:
    bo.pat = (bo.pat & 3) | (bo.x >= SP(192) ? 4 : 0);
}
// ------------------------------------------------------------------ commun aux deux boss
// Transition : des cases blanches recouvrent le decor (masques 0 a 7) puis se retirent sur le fond du boss (8 a 15)
static void wipe4(u16 k) {
    const u32* w = st0->wipe + k * 28; const u16 p = scPix >> 3, wh = 15;      // tuile systeme : couleur 15 pleine
    for (u16 y = 0; y < 28; y++) {
        const u16 r = p + 27 - y; const u16* a = k >= 8 ? st0->bossMap + y * 32 : st0->rows + (st0->sections[r / 5] * 5 + 4 - r % 5) * 32; u16* d = wipeRow(y); u32 v = w[y];
        for (u16 x = 0; x < 28; x++, a++, v <<= 1) *d++ = (s32)v < 0 ? wh : *a;
    }
    DMA_queueDma(DMA_VRAM, wipeMap, VR_B, 1024, 2);
}
// n boulettes a mouvement special, de a en a, vitesse deja reglee ; step en 1/256 d'unite d'angle, 0 : anneau complet
static void specs(s16 X, s16 Y, u8 spawn, u8 pat, u8 a, u8 v, u16 n, u16 step, u8 mode) {
    if (clearT) { if (clearT > 17) score += mulu(n, 100); return; }
    const s16 x = T106(X) + FX(4), y = T106(Y) + FX(4); if ((u16)x >= FX(232) || (u16)y >= FX(232) || onPlayer(x, y)) return;
    const u16 k = spawn == BST_PELLET ? pellet : kindOf(pat); if (spawn >= BST_CLOUDF) fogOpen(x, y, spawn == BST_CLOUDB ? 3 : 2, k);
    if (!step) RINGN(n, a, addTurnK(x, y, a, v, 0, k, mode | FIXV)) else for (u16 q = 0; n--; q += step) addTurnK(x, y, a + (q >> 8), v, 0, k, mode | FIXV);
    fogClose();
}
static s16 around(s16 v) { return v - SP(32) + ((s16)(random() & 63) << 4); }
static bool near4(s16 x, s16 y) { const s16 dx = PX(x) - px, dy = PX(y) - py; return dx > -7 && dx < 7 && dy > -7 && dy < 7; }
static void toPoint(s16 x, s16 y) { bo.vx = bo.x < x ? 32 : bo.x > x ? -32 : 0; bo.vy = bo.y < y ? 16 : bo.y > y ? -16 : 0; bo.x += bo.vx; bo.y += bo.vy; }
// ------------------------------------------------------------------ Marisa et ses quatre satellites, qui la protegent
#define NSAT 4
static struct { u8 st, a, hurt; s8 da; s16 r, dr, hp, x, y; } sat[NSAT];      // st : 0 libre, 1 s'eloigne, 2 tourne, 3 et plus : explose
static u8 satN, mLast, mLastSat, mBare, mSub, mTick, mV, mCnt, b4Dir; static s8 mSpin; static s16 b4R, b4B;
static void marisaStart(void) { memset(&bo, 0, sizeof bo); bo.kind = B_MARISA; bo.x = SP(192); bo.y = SP(64); bo.hp = bo.hpMax = 6000; bossPhase = 0; hitRx = hitRy = 14; memset(sat, 0, sizeof sat); satN = 0; mSpin = 2; }
static void satAdd(void) {
    static const s16 HP[NSAT] = {220, 400, 280, 450}; u8 a = rnd();
    for (u16 i = 0; i < NSAT; i++, a += 64) { sat[i].st = 1; sat[i].a = a; sat[i].da = mSpin; sat[i].r = 0; sat[i].hurt = 0; sat[i].dr = SP(2); sat[i].hp = HP[i]; }
}
static void satUpdate(void) {
    satN = 0;
    for (u16 i = 0; i < NSAT; i++) {
        if (!sat[i].st) continue;
        if (sat[i].st >= 3) { if (++sat[i].st >= 3 + 32) sat[i].st = 0; continue; }
        sat[i].a += sat[i].da; sat[i].r += sat[i].dr; if (sat[i].st == 1 && sat[i].r >= SP(64)) { sat[i].st = 2; sat[i].dr = 0; }
        const s16 X = sat[i].x = bo.x + (mul16(sin_tab[sat[i].a + 64], sat[i].r) >> 8), Y = sat[i].y = bo.y + (mul16(sin_tab[sat[i].a], sat[i].r) >> 8), x = PX(X), y = PX(Y);
        if ((u16)(x + 8) < PF + 16 && (u16)(y + 8) < PF + 16) { const u16 d = hitShots(x, y, 7, 7) + bombHits() + beamHit(x, y, 7, 7); PTS(d); sat[i].hp -= d; if (d) sat[i].hurt = 1; }
        if (sat[i].hp <= 0) { sat[i].st = 3; se(SE_KILL); PTS(5120); for (u16 k = 0; k < 6; k++) spark(FX(x), FX(y), rnd(), 1); continue; }
        if (near4(X, Y)) touch = TRUE;
        satN++;
    }
}
static void satFire(bool side, u8 mode) {        // tp part de chaque satellite ; side : de cote par rapport a sa rotation
    if (side && satN <= 2) tp.count = 5;
    for (u16 i = 0; i < NSAT; i++) if (sat[i].st == 1 || sat[i].st == 2) { if (side) tp.angle = sat[i].a + (sat[i].da < 0 ? 0x40 : -0x40); add(&tp, sat[i].x, sat[i].y, mode); }
}
static void lineDots(s16 x0, s16 y0, s16 x1, s16 y1, u16 at) {      // pointilles dans le plan A
    s16 dx = x1 - x0, dy = y1 - y0; const u16 n = (max(abs(dx), abs(dy)) >> 3) + 1; s16 x = FX(x0), y = FX(y0); dx = (dx << 6) / (s16)n; dy = (dy << 6) / (s16)n;
    for (u16 i = n; i--; x += dx, y += dy) { const u16 a = x >> 6, b = y >> 6; if (a < 224 && b < 224) { u16* m = MAPROW0 + 32 + ((b & 0xF8) << 2) + (a >> 3); if (!*m) *m = at | (a & 4) << 9 | (b & 4) << 10; } }
}
static void marisaDraw(void) {
    s16 fx = 0, fy = 0, lx = 0, ly = 0; u16 n = 0; const u16 at = dotAt(9);
    for (u16 i = 0; i < NSAT; i++) if (sat[i].st) {
        const s16 x = PX(sat[i].x), y = PX(sat[i].y); if ((u16)(x + 12) < PF + 24 && (u16)(y + 12) < PF + 24) spr(x - 12, y - 12, SZ(3, 3), TA(2, sat[i].st < 3 ? T_SAT + i * 9 : T_ENEMY + ((sat[i].st - 3) >> 2) * 9) | SILH(sat[i].hurt && sat[i].st < 3)); sat[i].hurt = 0;
        if (sat[i].st >= 3) continue;
        if (n++) lineDots(lx, ly, x, y, at); else { fx = x; fy = y; }
        lx = x; ly = y;
    }
    if (n >= 3) lineDots(lx, ly, fx, fy, at);
}
static u8 mPrep(u16 f) {                        // 0 = attendre, 2 = premiere image du motif
    const s16 x = bo.x - SP(20), y = bo.y - SP(8);
    if (bo.mode >= 1 && bo.mode <= 6 && (f == 32 || f == 34 || f == 36)) gatherAdd(x, y, SP(256), 16, -2, f == 32 ? 3 : 2, NULL);
    if (f == 16) { bo.pat = 2; se(SE_CHARGE); } else if (f == 30) circAdd(x, y, FALSE, 3); else if (f >= 44 && f < 64) bo.pat = (f - 32) >> 2; else if (f == 64) { bo.pat = 2; se(SE_BLAST); return 2; }
    return f >= 64;
}
static void mEnd(void) { bo.f = 0; bo.mode = 255; bo.pat = 1; }
static bool mFly(s16 n) {                       // vers le symetrique de sa position par rapport au centre de la lune, en n images
    if (!mTick) { const s16 d = n / 2 - 6; if (d) { bo.vx = (SP(192) - bo.x) / d; bo.vy = (SP(112) - bo.y) / d; } else bo.vx = bo.vy = 0; }
    mTick++; if (mTick >= n - 12) { bo.vx /= 2; bo.vy /= 2; } if (mTick >= n) return TRUE;
    bo.x += bo.vx; bo.y += bo.vy; return FALSE;
}
static void satFlip(u8 step) { for (u16 i = 0; i < NSAT; i += step) sat[i].da = -sat[i].da; }
static void mStack(s16 x, s16 y, u8 g, u8 a) { oFire(BST_CLOUDF, g, a, 16, 57, 16, 5); tuneT(&tp); add(&tp, x, y, FIXV); se(SE_BLAST); }
static void mDecel(s16 x, s16 y, u8 a, u8 to) {  // ralentit de deux par image, tourne vers "to" quand elle est presque arretee, puis repart. En Hard l'original en superpose deux identiques : une seule ici
    const u16 n = rank == R_LUNATIC ? 3 : 1; a -= (n - 1) * 3; for (u16 i = 0; i < n; i++, a += 6) xTurn(x, y, a, 92, to - a, 56, 15 | FIXV);
}
static void mSeq(s16 x, s16 y, bool one) {       // gerbes irregulieres qui balaient
    const u8 a = tp.angle, d = one ? -8 : mCnt & 1 ? -8 : 8; const s16 o = one ? 32 : 16;
    oFire(BST_CLOUDF, G_SPREAD, a + d, o + (rnd() & 31), 57, 1 + (rnd() & 3), 8); add(&tp, x - SP(6), y, REG); tp.count = 1 + (rnd() & 3); tp.speed = o + (rnd() & 31); add(&tp, x + SP(6), y, REG);
}
static void mPattern(u16 f) {
    const u8 p = mPrep(f); const s16 x = bo.x - SP(20), y = bo.y - SP(8); const u8 m = bo.mode; static s16 last;
    if (!m) {                                   // appel des satellites
        if (f == 32 || f == 34 || f == 36) gatherAdd(bo.x, bo.y, SP(256), 32, -2, f == 34 ? 8 : 9, NULL); else if (f == 64) { satAdd(); mSpin = -mSpin; } else if (f >= 96) mEnd();
        return;
    }
    if (!p) return;
    if (p == 2) {
        last = f; mCnt = 0;
        switch (m) {
        case 1: oFire(BST_PELLET, G_SPREAD, tp.angle, 56, 0, 3, 8); tuneT(&tp); break;
        case 2: oFire(BST_PELLET, G_SINGLE, 0, 16, 0, 1, 0); tuneT(&tp); for (u16 i = 0; i < NSAT; i++) sat[i].da <<= 1; break;
        case 7: mV = 32; mCnt = rnd() & 1; break;
        case 10: tp.angle = 0x80; mCnt = 1; break;
        case 11: oFire(BST_PELLET, G_RING, 0, 56, 0, 32, 0); tuneT(&tp); mCnt = rnd() & 1; break;
        }
        return;
    }
    switch (m) {
    case 1:
        if (!(f & 3)) {
            if (satN) { satFire(TRUE, REG); last = f; }
            else { mFly(160 - last); const u8 a = tp.angle + 6; oFire(BST_16, G_SPREAD, a, 52, 76, 3, 6); tuneT(&tp); for (u16 i = 0; i < 4; i++, tp.angle += 0x40) add(&tp, x, y, REG); tp.angle -= 0x40; }
            se(SE_PULSE);
        }
        if (f >= 160) { satFlip(1); mEnd(); }
        break;
    case 2:
        if (!(f & 3)) {
            if (satN) { tp.angle = aim(T106(bo.x), T106(bo.y)); satFire(FALSE, REG); last = f; }
            else { mFly(160 - last); const u8 v = tp.speed; oFire(BST_16, G_SPREAD_A, 0, v, 56, 3, 0x0C); tuneT(&tp); add(&tp, x, y, REG); }
            tp.speed += 4; se(SE_PULSE);
        }
        if (f >= 160) { for (u16 i = 0; i < NSAT; i++) sat[i].da /= 2; mEnd(); }
        break;
    case 3:                                     // les satellites s'eloignent, tirent, reviennent
        if (satN) {
            if (f <= 192) { for (u16 i = 0; i < NSAT; i++) sat[i].r += 0x18; }
            else if (f <= 256) { if (!(f & 3)) { if (!(f & 31)) { oFire(BST_PELLET, G_RING_A, tp.angle, 32, 0, 16, 0); tuneT(&tp); add(&tp, x, y, REG); } oFire(BST_PELLET, G_SPREAD, 0, 64, 0, 3, 6); tuneT(&tp); satFire(TRUE, REG); se(SE_PULSE); } }
            else if (f <= 384) { for (u16 i = 0; i < NSAT; i++) sat[i].r -= 0x18; }
            else { satFlip(2); mEnd(); }
            break;
        }
        mFly(96); if (!mCnt) { mCnt = 1; tp.angle = 0x80; se(SE_BLAST); }
        if (f & 1) break;
        mSeq(x, y, FALSE); if (!tp.angle || tp.angle >= 0x80) { if (++mCnt >= 4) mEnd(); else se(SE_BLAST); }
        break;
    case 4:
        if (satN) {
            if (!(f & 31)) { oFire(BST_CLOUDB, G_RING_A, 0, tune(50), 57, mSub == 2 ? 28 : 24 - 2 * satN, 0); satFire(FALSE, FIXV); se(SE_PULSE); }
            if (f >= 160) { satFlip(2); mEnd(); }
            break;
        }
        if (mFly(64)) { mEnd(); break; }
        if (!(f & 15)) {                        // nuee de 32 boules rouges, les lentes tres dispersees
            oFire(BST_CLOUDF, G_SINGLE_A, 0, 32, 61, 1, 0); tuneT(&tp);
            for (u16 i = 0; i < 32; i++) { const u8 s = 16 + random() % 96, w = s >= 64 ? 0 : 64 - s; tp.speed = s; tp.angle = w ? random() % w - (w >> 1) : 0; add(&tp, bo.x - SP(52) + (random() & 1023), bo.y - SP(40) + (random() & 1023), SPE); }
            se(SE_BLAST);
        }
        break;
    case 5:
        if (satN) {
            if (f <= 224 && !(f & 3)) {
                if (f <= 128 && f > 96) for (u16 i = 0; i < 4; i++) mDecel(x, y, 0x90 + 0x20 * i, i & 1 ? 0x50 : 0x30);
                else for (u16 i = 0; i < 4; i++) mDecel(x, y, 0x10 + 0x20 * i, f <= 96 || f > 192 ? 0x40 : f <= 160 ? 0x70 : 0x10);
                se(SE_KILL);
            }
            if (f >= 256) mEnd();
            break;
        }
        mFly(128); if (!mCnt) { mCnt = 1; mV = 0x80 - (rnd() & 31); }
        if (!(f & 7)) { mStack(x, y, G_STACK, mV); mV -= 8; }
        if ((mV > 0x80 && mV <= 0xE0) || f >= 256) mEnd();
        break;
    case 6:                                     // pluie d'etoiles
        if (satN) {
            if (f <= 128) { if (!(stageT & 3)) { oFire(BST_16, G_SINGLE, -0x40, 96, 56, 1, 0); satFire(FALSE, REG); se(SE_PULSE); } }
            else if (f <= 192 && !(stageT & 3)) {
                oFire(BST_16, G_SINGLE, 0x30 - (rnd() & 31), 16 + (rnd() & 31), 56, 1, 0); add(&tp, 0, random() % SP(192), SPE);
                tp.angle = 0x50 + (rnd() & 31); tp.speed = 16 + (rnd() & 31); add(&tp, SP(384) - 1, random() % SP(192), SPE);
                tp.angle = 0x30 + (rnd() & 31); tp.speed = 16 + (rnd() & 31); add(&tp, random() % SP(384), 0, SPE);
            }
            if (f >= 256) mEnd();
            break;
        }
        mFly(160); if (!mCnt) { mCnt = 1; mV = rnd() & 31; }
        if (!(f & 7)) { mStack(x, y, G_STACK, mV); mV += 8; }
        if (f >= 192) mEnd();
        break;
    case 7:
        if (satN) {
            if (!(f & 3)) {
                const u8 a = stageT << 3; oFire(BST_PELLET, G_SINGLE, mCnt ? -a : a, 32, 0, 1, 0); tuneT(&tp); satFire(FALSE, REG);
                if (!(f & 7)) { oFire(BST_CLOUDF, G_SINGLE, 0, mV, 57, 1, 0); mV += 2; tuneT(&tp); satFire(TRUE, REG); }
                se(SE_PULSE);
            }
            if (f >= 160) { satFlip(1); mEnd(); }
            break;
        }
        if (mFly(72)) mEnd(); else if (!(f & 7)) mStack(x, y, G_STACK_A, 0);
        break;
    case 10: if (!(f & 1)) mSeq(x, y, TRUE); if (!tp.angle) mEnd(); break;
    default: if (!(f & 7)) { add(&tp, x, y, REG); tp.angle += mCnt ? 1 : -1; se(SE_PULSE); } if (f >= 128) mEnd();
    }
}
static void mMove(u16 f) {                      // se promene en haut du terrain ; au bout de 64 images, motif suivant
    if ((f & 31) == 1) {
        bo.vx = bo.x <= SP(112) ? 32 : bo.x >= SP(272) ? -32 : random() & 1 ? 16 : -16;
        static const s8 V[4] = {16, -16, 24, -24}; bo.vy = bo.y <= SP(80) ? 16 : bo.y >= SP(144) ? -16 : V[random() & 3];
    }
    bo.x += bo.vx; bo.y += bo.vy; if (f < 64) return;
    bo.seen++; mTick = 0; bo.f = 0;
    if (!mLastSat && !satN) { if (++mBare >= 2) { bo.mode = 0; mBare = 0; } else bo.mode = 10 + (random() & 1); }
    else { u8 m; do m = 1 + rnd() % 7; while (m == mLast); bo.mode = mLast = m; mLastSat = satN; }
}
static void marisaUpdate(void) {
    static const s16 PAL[4] = {4500, 2500, 1000, -32768}; const u16 f = ++bo.f;
    if (bo.dying) { bossDying(); if (f >= 32) memset(sat, 0, sizeof sat); else satUpdate(); return; }
    switch (bossPhase) {
    case 0: if (f == 1) { DMA_queueDma(DMA_VRAM, (void*)X4_BITS, T_SAT * 32, 36 * 16, 2); bo.pat = 0; }
        hurtBoss(&bo, FALSE); if (f > 96) { bossPhase = 1; bo.f = 0; b4B = 7; b4Dir = 0; pal0 = PC(0, 0, 7); se(SE_BOMB); wipeInit(); } return;
    case 1: hurtBoss(&bo, FALSE); if (f < 64) { if ((f & 3) == 1) wipe4(f >> 2); return; }      // compteur double dans l'original : 64 images
        bgBoss(); bossPhase = 2; bo.seen = 0; bo.mode = 10; bo.f = 0; bo.pat = 1; mBare = 1; mSub = 0; mLast = 10; mLastSat = 0; mTick = 0; return;
    }
    if (bo.mode == 255) mMove(f); else mPattern(f);
    if (bo.seen >= 52) { bo.seen = 0; bossEnd(ET_HORIZ); beaten = 0; return; }
    const s16 h = bo.hp; hurtBoss(&bo, TRUE); if (satN && bo.hp < h) bo.hp = h - divu(h - bo.hp, satN + 1);      // chaque satellite en vie partage les degats
    if (!(stageT & 3)) { if (!b4Dir) { if ((b4B += 2) >= 192) b4Dir = 1; } else if ((b4B -= 2) <= 38) b4Dir = 0; pal0 = PC(0, 0, b4B); }
    if (bo.hp <= 0) { bossEnd(ET_HORIZ); satUpdate(); return; }
    if (mSub < 3 && bo.hp <= PAL[mSub]) { phaseWon(FALSE, 10, mSub); mSub++; }
    bo.hpEnd = 0; satUpdate();
}
// ------------------------------------------------------------------ Reimu et ses orbes : ils tournent autour d'elle, s'echappent, rebondissent sur les cotes et tombent ; ils arretent les tirs
#define NORB 32
static struct { u8 st, a; s8 da; u8 v, blue; s16 r, x, y, ox, oy, vx, vy; } orb[NORB];      // st : 0 libre, 1 en mouvement, sinon images de rotation restantes + 1
static u8 orbN, oBlue, oA4, rSub, rTwin, rA8, rCnt, rTrail; static s8 oDa; static s16 rTx, rTy;
static void reimuStart(void) { memset(&bo, 0, sizeof bo); bo.kind = B_REIMU; bo.x = SP(192); bo.y = SP(64); bo.hp = bo.hpMax = 9100; bo.hpEnd = 9100; bossPhase = 0; bo.pat = 8; hitRx = hitRy = 14; memset(orb, 0, sizeof orb); orbN = rTrail = rA8 = 0; }
static void orbGo(u16 i) { orb[i].st = 1; vel(&orb[i].vx, &orb[i].vy, orb[i].a, orb[i].v); }
static void orbMove(s16 x, s16 y, u8 a) { for (u16 i = 0; i < NORB; i++) if (!orb[i].st) { orb[i].a = a; orb[i].v = 0x38; orb[i].blue = oBlue; orb[i].x = x; orb[i].y = y; orbGo(i); return; } }
static void orbSpin(u8 a, u16 n) {
    u16 q = 0; const u16 s = 65536UL / n;
    for (u16 i = 0; i < NORB && n; i++) if (!orb[i].st) { orb[i].st = 65; orb[i].a = a + (q >> 8); q += s; orb[i].da = oDa; orb[i].v = 0x38; orb[i].blue = oBlue; orb[i].r = 0; orb[i].ox = orb[i].x = bo.x; orb[i].oy = orb[i].y = bo.y; n--; }
}
static void orbUpdate(void) {
    orbN = 0;
    for (u16 i = 0; i < NORB; i++) {
        if (!orb[i].st) continue;
        if (orb[i].st > 1) {
            orb[i].x = orb[i].ox + (mul16(sin_tab[orb[i].a + 64], orb[i].r) >> 8); orb[i].y = orb[i].oy + (mul16(sin_tab[orb[i].a], orb[i].r) >> 8); if (orb[i].r < SP(64)) orb[i].r += SP(4); orb[i].a += orb[i].da;
            if (--orb[i].st == 1) { orb[i].a += orb[i].da < 0 ? -0x40 : 0x40; orbGo(i); }
        } else {
            orb[i].x += orb[i].vx; orb[i].y += orb[i].vy; if (orb[i].x <= 0 || orb[i].x >= SP(384)) orb[i].vx = -orb[i].vx; orb[i].vy++;
            if (orb[i].y >= SP(368)) { orb[i].st = 0; continue; }
        }
        orbN++; const s16 y = PX(orb[i].y); if (y < -7) continue;
        { const s16 x = PX(orb[i].x); const u16 d = hitShots(x, y, 7, 7) + bombHits() + beamHit(x, y, 7, 7); PTS(d); } if (near4(orb[i].x, orb[i].y)) touch = TRUE;
    }
}
static void reimuDraw(void) {
    const bool bl = rTrail && !(sp[-1].attribut & 0x2000) && !(inv && !(stageT & 3));      // pendant ses glissades, sa silhouette bleu pale a sa place d'avant ; blanche si elle est touchee, la palette 3 etant prise
    if (bl != p3Blue && !tone) { static u16 b[15]; p3Blue = bl; if (bl) for (u16 i = 0; i < 15; i++) b[i] = palS[46]; DMA_queueDma(DMA_CRAM, bl ? b : palS + 49, 98, 15, 2); }
    if (rTrail) for (u16 i = 0; i < 4; i++) spr(rTx - 32 + (i & 1) * 32, rTy - 32 + (i >> 1) * 32, SZ(4, 4), TA(3, T_DYN + 12 + i * 16));
    for (u16 k = 0, i = frame & 31; k < NORB && spi < 70; k++, i = (i + 1) & 31) if (orb[i].st) { const s16 y = PX(orb[i].y); if (y > -12) spr(PX(orb[i].x) - 12, y - 12, SZ(3, 3), TA(2, T_SAT + (((stageT + i) & 7) >> 1) * 9 + (orb[i].blue ? 0 : 36))); }
}
static u8 rPrep(u16 f) {                        // le baton decrit un cercle ; 0 = attendre, 2 = premiere image du motif
    const s16 x = bo.x + SP(4), y = bo.y - SP(28);
    if (f == 14 || f == 16 || f == 18) { gatherAdd(x, y, SP(256), 16, -2, f == 14 ? 9 : 8, NULL); if (f == 14) { bo.pat = 9; se(SE_CHARGE); } }
    else if (f >= 22 && f <= 42) { if (!((f - 22) & 3)) bo.pat = 10 + ((f - 22) >> 2); if (f == 30) circAdd(x, y, FALSE, 3); }
    else if (f == 46) { bo.pat = 9; se(SE_KILL); return 2; }
    return f >= 46;
}
static void rEnd(void) { bo.pat = 8; bo.f = 0; bo.mode = 255; }
static void rSlide(u16 f, s8 s) {                // glissade en trois temps
    const u8 k = bo.seen % 3; if (f == 1) { rTrail = 1; bo.vx = s * (k == 1 ? SP(4) : SP(-4)); bo.vy = s * (k == 0 ? 16 : k == 1 ? 0 : -16); }
    rTx = PX(bo.x); rTy = PX(bo.y); bo.x += bo.vx; bo.y += bo.vy;
    if (f >= (k == 1 ? 64 : 32)) { bo.seen++; bo.mode = bo.seen & 1; bo.f = 0; rTrail = 0; }
}
static void rFans(u16 f) {                      // phase 2, motif 0 : eventails qui suivent le joueur
    const u8 p = rPrep(f); const s16 x = bo.x + SP(4), y = bo.y - SP(28); if (!p) return;
    if (p == 2) { oFire(BST_16, G_SPREAD, aim(T106(bo.x), T106(bo.y)), 96, 92, 6, RK(18, 16, 14, 10)); tuneT(&tp); rCnt = px < 112 ? -2 : 2; return; }
    if (!(f & 3)) { add(&tp, x, y, REG); se(SE_KILL); if (f >= 64) tp.angle += (s8)rCnt; } if (f >= 112) rEnd();
}
static void rHoming(u16 f) {                    // phase 2, motif 1 : s'arretent et repartent vers le joueur, une a quatre fois
    const u8 p = rPrep(f); const s16 x = bo.x + SP(4), y = bo.y - SP(28);
    if (p == 2) {
        static const u8 M[4] = {5, 17, 19, 21}; oFire(BST_CLOUDF, G_SPREAD_A, 0, 85, 57, 9, 6); tuneT(&tp);
        specs(x, y, BST_CLOUDF, 57, aim(T106(x), T106(y)) - ((tp.delta * (tp.count - 1)) >> 1), 85, tp.count, tp.delta << 8, M[RK(0, 1, 2, 3)]);
    }
    if (f >= 128) rEnd();
}
static void rRings(u16 f) {                     // phase 4, motif 3 : anneaux qui accelerent et files dans douze directions
    if (!rPrep(f)) return;
    if (!(f & 15)) {
        const s16 x = around(bo.x), y = around(bo.y);
        if (!(f & 16)) { oFire(BST_CLOUDB, G_RING, 0, 16, 57, 16, 0); tuneT(&tp); specs(x, y, BST_CLOUDB, 57, 0, 16, tp.count, 0, 3); }
        else { u8 a = rnd(); oFire(BST_PELLET, G_STACK, a, 24, 0, 4, 8); tuneT(&tp); for (u16 i = 0; i < 12; i++, tp.angle += 0x15) add(&tp, x, y, REG); }
        se(SE_KILL);
    }
    if (f >= 288) rEnd();
}
static void rWall(u16 f) {                      // phases 6 et 9, motif 0 : rideau rapide ouvert vers le bas, et files visees
    if (!rPrep(f)) return;
    const s16 x = bo.x + SP(4), y = bo.y - SP(28);
    if (!(f & 3)) { oFire(BST_PELLET, G_SPREAD, -0x44 + (rnd() & 7), 128, 0, RK(23, 23, 24, 24), RK(8, 9, 9, 10)); add(&tp, x, y, FIXV); }
    if (!(f & 15)) { oFire(BST_CLOUDF, G_STACK_A, 0, 32, 61, rank + 3, 16); add(&tp, around(bo.x), around(bo.y), REG); se(SE_KILL); }
    if (f >= 192) rEnd();
}
static void rSpray(u16 f) {                     // phase 6, motif 1 : gerbe au hasard, puis anneaux qui accelerent
    const u8 p = rPrep(f); const s16 x = bo.x + SP(4), y = bo.y - SP(28); if (!p) return;
    if (p == 2) { oFire(BST_PELLET, G_RNDV, 0, 54, 0, 3, 0); tuneT(&tp); return; }
    if (f < 96) { if (!(f & 1)) { add(&tp, x, y, REG); se(SE_KILL); } }
    else if (f <= 128) { if (!(f & 15)) { oFire(BST_CLOUDB, G_RING, 0, 48, 57, 32, 0); tuneT(&tp); specs(x, y, BST_CLOUDB, 57, rnd(), tune(48), tp.count, 0, 3); se(SE_BLAST); } }
    else rEnd();
}
static void rCross(u16 f) {                     // phase 8, motif 1 : deux eventails opposes qui tournent par bonds
    const u8 p = rPrep(f); if (!p) return; if (p == 2) { rA8 = rA8 == 0x78 ? 0x88 : 0x78; tp.angle = -0x40; return; }
    if (!(f & 3)) {
        const u8 a = tp.angle + rA8; const s16 x = around(bo.x), y = around(bo.y);
        oFire(BST_CLOUDF, G_SPREAD, a, 16 + (rnd() & 31), 57, 2 + (rnd() & 3), 8); tuneT(&tp); add(&tp, x, y, SPE); tp.angle += 0x80; add(&tp, x, y, SPE); se(SE_KILL);
    }
    if (f >= 224) rEnd();
}
static void rStacks(u16 f) {                    // phase 9, motif 1 : cinq files autour du joueur
    if (!rPrep(f)) return;
    if ((f & 31) == 16) { oFire(BST_CLOUDF, G_STACK_A, 0x20, 32, 57, RK(6, 8, 9, 10), 12); for (u16 i = 0; i < 5; i++, tp.angle -= 0x10) add(&tp, bo.x + SP(4), bo.y - SP(28), FIXV); se(SE_BLAST); }
    if (f >= 128) rEnd();
}
static void rOrbs(u16 f) {                      // phase 4, motifs 0 a 2 : ronde d'orbes
    if (f == 32) { bo.pat = 16; orbSpin(rnd(), RK(4, 6, 8, 12)); se(SE_CHARGE); }
    if (f >= 96) { bo.f = 0; bo.mode = 255; oDa = -oDa; }
}
static void rRain(u16 f) {                      // phase 8, motif 0 : orbes lances un a un
    if (f == 32) { bo.pat = 16; oA4 = 0; se(SE_CHARGE); }
    if (f >= 32 && f % RK(16, 12, 8, 6) == 0) { oA4 -= oDa; orbMove(bo.x, bo.y, oA4); }
    if (f >= 180) { bo.f = 0; bo.mode = 255; oDa = -oDa; }
}
static void rPulse(void) { if (!b4Dir) { if (++b4R >= 240) b4Dir = 1; } else if (--b4R <= 64) b4Dir = 0; pal0 = PC(b4R, 0, b4B); }
static bool rHit(u8 n, u8 type) {                        // fin d'une phase : assez de motifs, ou points de vie au palier
    if (bo.seen < n) { hurtBoss(&bo, TRUE); if (bo.hp > bo.hpEnd) return FALSE; phaseWon(FALSE, 10, type); } else phaseWon(TRUE, 0, type);
    return TRUE;
}
static void rNext(s16 end, s8 da) { nextPhase(end); bo.pat = 9; bo.vx = 0; rTrail = 0; oDa = da; }
static void rBegin(s8 da) { bossPhase++; bo.f = 0; bo.seen = 0; bo.mode = 0; bo.pat = 9; oDa = da; }
static void reimuUpdate(void) {
    const u16 f = ++bo.f;
    if (bo.dying) { bossDying(); rTrail = 0; if (f >= 32) memset(orb, 0, sizeof orb); else orbUpdate(); return; }
    switch (bossPhase) {
    case 0: if (f == 1) DMA_queueDma(DMA_VRAM, (void*)X4_ORBS, T_SAT * 32, 72 * 16, 2);
        hurtBoss(&bo, FALSE); if (f > 96) { bossPhase = 1; bo.f = 0; b4R = 128; b4B = 224; b4Dir = 0; pal0 = PC(128, 0, 224); se(SE_BOMB); wipeInit(); } return;
    case 1: rPulse(); hurtBoss(&bo, FALSE); if (f < 64) { if ((f & 3) == 1) wipe4(f >> 2); return; }
        bgBoss(); bo.hpEnd = 9100; rNext(7900, 4); return;
    case 2: if (bo.mode == 255) rSlide(f, 1); else if (bo.mode) rHoming(f); else rFans(f); rPulse(); if (rHit(9, ET_CIRCLE)) rNext(6300, 4); break;
    case 3: toPoint(SP(192), SP(96)); rPulse(); hurtBoss(&bo, TRUE); if (f >= 64) { rBegin(4); oBlue = 1; rSub = 0; } break;
    case 4: if (bo.mode < 3) rOrbs(f); else if (bo.mode == 3) rRings(f); else { bo.seen++; rSub = rSub > 2 ? 0 : random() & 1 ? rSub + 1 : 3; bo.mode = rSub; bo.f = 0; }
        rPulse(); if (rHit(18, ET_NW_SE)) rNext(4500, oDa); break;
    case 5: toPoint(bo.x, SP(128)); rPulse(); hurtBoss(&bo, TRUE); if (f >= 64) rBegin(4); break;
    case 6: if (bo.mode == 255) rSlide(f, -1); else if (bo.mode) rSpray(f); else rWall(f); rPulse(); if (rHit(11, ET_SW_NE)) rNext(2700, 4); break;
    case 7: toPoint(SP(192), SP(96)); rPulse(); hurtBoss(&bo, TRUE); if (f >= 64) { rBegin(0x12); oBlue = 0; } break;
    case 8: if (bo.mode == 255) { bo.seen++; bo.mode = bo.seen & 1; bo.f = 0; } else if (bo.mode) rCross(f); else rRain(f); rPulse(); if (rHit(10, ET_HORIZ)) rNext(900, 3); break;
    case 9: if (bo.mode == 255) rSlide(f, 1); else if (bo.mode) rStacks(f); else rWall(f); rPulse(); if (rHit(12, ET_VERT)) { rNext(0, 3); b4R = 60; } break;
    case 10: toPoint(SP(192), SP(96)); b4R = min(b4R + 3, 255); b4B = max(b4B - 2, 0); pal0 = PC(b4R, 0, b4B); hurtBoss(&bo, TRUE); if (f >= 64) rBegin(4); break;
    default:                                    // derniere attaque : files dans huit directions
        if (f == 32) bo.pat = 16;
        if (f >= 32 && !(f & 15)) { oFire(BST_PELLET, G_STACK, rnd(), 24, 0, 4, 10); tuneT(&tp); const s16 x = around(bo.x), y = around(bo.y); for (u16 i = 0; i < 8; i++, tp.angle += 0x20) add(&tp, x, y, REG); se(SE_KILL); }
        hurtBoss(&bo, TRUE);
        if (bo.hp <= 0 || f >= 1000) { bossEnd(ET_HORIZ); }
    }
    if (bo.pat >= 16) bo.pat = 16 + ((stageT & 15) >> 2);
    orbUpdate();
}
static void boss4Start(void) { if (chr == REIMU) marisaStart(); else reimuStart(); }
static void boss4Update(void) { if (bo.kind == B_MARISA) marisaUpdate(); else reimuUpdate(); }
