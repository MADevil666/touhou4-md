// Niveau 5 : Yuuka endormie. Phases, points de vie et motifs de TH04 (yuuka5_update) ; lasers epais et disques communs avec le niveau 6. Inclus par main.c, apres le decor.
#define T_YX   (T_ENEMY + 72)                   // tuiles propres aux combats des niveaux 5 et 6, a la place des ennemis, sauf leurs 8 images de mort : petites images, bords de laser (deux jeux, en alternance), bords de disque
#define T_CAP(i) (T_ENEMY + ((i) ? 206 : 140))
#define T_DISC (T_ENEMY + 190)
static u8 bigOff;                               // image du boss cachee
static u16* yCell(u16 y) { return MAPROW0 + 32 + (y << 5); }
// ------------------------------------------------------------------ lasers epais (thicklaser) : trait d'annonce, puis demi-cercle et bande jusqu'au bas ; origine calee sur les cases de 8 pixels, unites : pixels PC-98
static struct { u8 on, v, line, full, f; u16 r, max; s16 ox, oy; } las[2]; static u8 lasK = 0xFF, lasJ;      // on : 1 trait, 2 grossit, 3 plein, 4 s'eteint
static void lasAdd(u16 i, s16 X, s16 Y, u16 max, u8 v, u8 line, u8 full) { las[i].on = 1; las[i].f = 0; las[i].r = 0; las[i].max = max; las[i].v = v; las[i].line = line; las[i].full = full; las[i].ox = (PX(X) + 4) & ~7; las[i].oy = (PX(Y) + 4) & ~7; se(SE_LASER); }
static void lasUpdate(void) {
    for (u16 i = 0; i < 2; i++) {
        if (!las[i].on) continue;
        switch (las[i].on) {
        case 1: if (++las[i].f >= las[i].line) { las[i].on = 2; las[i].f = 0; se(SE_LASER_ON); } continue;
        case 2: las[i].r += las[i].v; if (las[i].r >= las[i].max) { las[i].r = las[i].max; las[i].on = 3; } break;
        case 3: if (++las[i].f >= las[i].full) las[i].on = 4; break;
        default: if (las[i].r <= las[i].v + 1) { las[i].on = 0; continue; } las[i].r -= las[i].v;
        }
        const u16 r = las[i].r; const s16 w = ((r - min(r >> 2, 16)) * 7) / 12, d = px - las[i].ox; if (py >= las[i].oy + (s16)(r * 7 / 24) && d <= w && d >= -w) touch = TRUE;
    }
}
static u8 lasSize(u16 i) { return las[i].on == 1 ? 0 : max(1, (las[i].r * 7 + 12) / 24); }
static void lasTiles(u8 k) { if (k == lasK) return; lasK = k; lasJ ^= 1; const u16* h = cap_head + k * 3; DMA_queueDma(DMA_VRAM, (void*)(cap_tiles + h[0] * 8), T_CAP(lasJ) * 32, h[1] * 16, 2); }
static void lasCells(u16 i, u8 k, bool B) {      // B : dans la copie du plan B, sinon dans les cases libres du plan A, sous les sprites
    const u16 n = k ? (k * 2 + 7) >> 3 : 1, c = las[i].ox >> 3; const u8* const m = cap_map + cap_head[k * 3 + 2]; u16 r = 0;
    for (u16 y = las[i].oy >> 3; y < 28; y++) {
        const u8* q = m + r; if (r < n * n) r += n; u16* const d = B ? wipeRow(y) : yCell(y);
        for (u16 x = 0; x < n; x++) {
            const u8 v = *q++; if (!v) continue; const u16 t = v == 1 ? 15 : T_CAP(lasJ) + v - 2; u16 X = c + x; if (X < 28 && (B || !d[X])) d[X] = t;
            X = c - 1 - x; if (X < 28 && (B || !d[X])) d[X] = t | 0x800;
        }
    }
}
// ------------------------------------------------------------------ disques pleins, dans les cases libres du plan A : centre cale sur les cases, rayon en pixels MD, couleur : case de la palette 0
static u16 discK;
static void disc(s16 x, s16 y, u16 R, u8 col) {
    if (!R) return; if (R > 76) R = 76; const u16 n = (R + 7) >> 3; const u16* h = disc_head + (R - 1) * 3; static u32 buf[2][16 * 8];
    if (discK != (R | col << 8)) { discK = R | col << 8; const u32 k = col * 0x11111111UL, *s = disc_tiles + h[0] * 8; u32 *b = buf[frame & 1], *d = b; for (u16 i = h[1] << 3; i--;) *d++ = *s++ & k; DMA_queueDma(DMA_VRAM, b, T_DISC * 32, h[1] * 16, 2); }
    const u8* m = disc_map + h[2]; const s16 c = (x + 4) >> 3, l = (y + 4) >> 3;
    for (u16 j = 0; j < n; j++) for (u16 i = 0; i < n; i++) {
        const u8 v = *m++; if (!v) continue; const u16 t = v == 1 ? col : T_DISC + v - 2, X = c + i, W = c - 1 - i;
        u16 Y = l + j; if (Y < 28) { u16* d = yCell(Y); if (X < 28 && !d[X]) d[X] = t; if (W < 28 && !d[W]) d[W] = t | 0x800; }
        Y = l - 1 - j; if (Y < 28) { u16* d = yCell(Y); if (X < 28 && !d[X]) d[X] = t | 0x1000; if (W < 28 && !d[W]) d[W] = t | 0x1800; }
    }
}
// ------------------------------------------------------------------ motifs a mouvement special : comme add(), mais avec une boulette speciale par direction
static void addSpec(const Tmpl* t, s16 X, s16 Y, s8 turn, u8 mode) {
    if (clearT) { add(t, X, Y, SPE); return; }
    const s16 x = T106(X) + FX(4), y = T106(Y) + FX(4); if ((u16)x >= FX(232) || (u16)y >= FX(232) || onPlayer(x, y)) return;
    const u16 kind = t->spawn == BST_PELLET ? pellet : kindOf(t->pat); u16 n = tCount(t); const u8 g = t->group; u8 a = t->angle; decN = 0;
    if (t->spawn == BST_CLOUDF || t->spawn == BST_CLOUDB) fogOpen(x, y, t->spawn == BST_CLOUDB ? 3 : 2, kind);
    if (g == G_RING_A || g == G_SPREAD_A || g == G_SINGLE_A) a += aim(x - FX(4), y - FX(4));
    if (g == G_RING || g == G_RING_A) RINGN(n, a, addTurnK(x, y, a, t->speed, turn, kind, mode))
    else if (g == G_RND || g == G_RNDV) while (n--) { const u8 b = a + rnd(); addTurnK(x, y, b, t->speed + (g == G_RNDV ? rnd() & 31 : 0), turn, kind, mode); }
    else { a -= ((n - 1) * t->delta) >> 1; for (; n--; a += t->delta) addTurnK(x, y, a, t->speed, turn, kind, mode); }
    fogClose();
}
static void yTone(u16 p) { setTone(((p - 100) * 21) >> 8); }      // PaletteTone 100 a 200 -> 0 a 8
// ------------------------------------------------------------------ Yuuka
static u8 yz, yA, yA2; static s16 yvx, yvy, yK, yB; static u16 yT; static bool yLasB;      // yz : 0 posee, 1 se change en boule, 2 vole, 3 reapparait
static void yPal(u8 on) {                       // les trois tons du degrade remplacent des couleurs sans emploi pendant le combat ; 1 sur gris, 2 sur rouge
    static const u16 C[2][3] = {{PC(73, 73, 109), PC(36, 36, 146), PC(0, 0, 182)}, {PC(109, 36, 109), PC(73, 36, 146), PC(36, 0, 182)}}; static const u8 K[3] = {13, 14, 4};
    for (u16 i = 0; i < 3; i++) palS[K[i]] = on ? C[on - 1][i] : pal_all[4 * 64 + K[i]];
    DMA_queueDma(DMA_CRAM, palS + 2, 4, 14, 2);
}
static void yWipe(u16 k) {                      // masques de ce niveau : des carres blancs recouvrent le decor (0 a 7), puis decouvrent celui du boss (8 a 15)
    const u32* w = st0->wipe + k * 28; const u16 p = scPix >> 3;
    for (u16 y = 0; y < 28; y++) {
        const u16 r = p + 27 - y; const u16* a = k < 8 ? st0->rows + (st0->sections[r / 5] * 5 + 4 - r % 5) * 32 : st0->bossMap + y * 32; u16* d = wipeRow(y); u32 v = w[y];
        for (u16 x = 0; x < 28; x++, a++, v <<= 1) *d++ = (s32)v < 0 ? 15 : *a;
    }
    DMA_queueDma(DMA_VRAM, wipeMap, VR_B, 1024, 2);
}
static void yuuka5Start(void) { memset(&bo, 0, sizeof bo); bo.kind = B_YUUKA5; bo.x = SP(192); bo.y = SP(64); bo.hp = bo.hpMax = 9000; bossPhase = 0; hitRx = hitRy = 15; yz = 0; memset(las, 0, sizeof las); lasK = 0xFF; discK = 0; bigOff = 0; yLasB = FALSE; }
static bool y5Fly(bool centre) {
    const u16 f = bo.f;
    switch (yz) {
    case 0: yz = 1; bo.y += SP(16); bo.hurt = 0;      // le compteur du motif continue : apres une phase gagnee aux tirs, elle part sans attendre. fall through
    case 1: if (f >= 32) { bo.f = 0; yz = 2; const s16 x = centre ? SP(192) : SP(64 + rnd()), y = centre ? SP(80) : SP(64 + (rnd() & 63)); yvx = (x - bo.x) >> 6; yvy = (y - bo.y) >> 6; } break;
    case 2: bo.x += yvx; bo.y += yvy; if (f >= 64) { bo.f = 0; yz = 3; } break;
    default: if (f >= 8) { bo.f = 0; yz = 0; bo.mode = 254; bo.y -= SP(16); return TRUE; }
    }
    return FALSE;
}
#define Y5E() { bo.mode = 255; bo.f = 0; }
static void y5A(u16 f) {                        // croix en eventail, d'un cote puis de l'autre
    static const u8 A[8] = {0, 0x80, 0x10, 0x70, 0x20, 0x60, 0x30, 0x50};
    if (f == 1) { oFire(BST_16, G_SPREAD, 0, 40, 59, 11, 5); tuneT(&tp); }
    if ((f & 15) == 15 && f < 128) { const u16 i = f >> 4; tp.angle = A[i]; add(&tp, bo.x + (i & 1 ? SP(32) : SP(-32)), bo.y, REG); se(SE_KILL); }
    if (f >= 140) Y5E();
}
static void y5B(u16 f) {                        // spirale qui accelere, dans un sens puis dans l'autre, avec deux grands anneaux
    const s16 y = bo.y + SP(16);
    if (f == 128 || f == 256) { oFire(BST_16, G_RING, f == 128 ? 0x80 : 0, 16, 59, 32, 0); tuneT(&tp); tp.speed = 16; addSpec(&tp, bo.x, y, 0, 3 | FIXV); se(SE_PULSE); if (f == 256) return; }
    if (f == 1 || f == 128) { oFire(BST_CLOUDF, G_RING, f == 1 ? 0 : 0x80, 64, 76, rank + 1, 0); yK = 1; yB = 0; if (f == 128) return; }
    if (f < 256) { if (yB >= 16) { tp.angle += f < 128 ? 7 : -7; add(&tp, bo.x, y, REG); se(SE_KILL); yK++; yB -= 16; } yB += yK; }
    else if (f >= 288) Y5E();
}
static void y5C(u16 f) {                        // eventails qui rebondissent une fois
    const s16 y = bo.y + SP(16);
    if (f == 1 || f == 3 || f == 5) gatherAdd(bo.x, y, SP(256), 32, 3, f == 1 ? 11 : 10, NULL);
    if (f == 17) { circAdd(bo.x, y, FALSE, 3); oFire(BST_16, G_SPREAD, 0, 32, 59, 7, 8); tuneT(&tp); }
    if (f >= 32 && !(f & 15)) { tp.angle = rnd(); addSpec(&tp, bo.x, y, 0, 2); se(SE_PULSE); }
}
static void y5D(u16 f) {                        // anneaux de plus en plus serres
    if (f == 1) oFire(BST_16, G_RING_A, tp.angle, 16, 59, 8, 0);      // garde l'angle du motif precedent
    if (f >= 170) { Y5E(); return; }
    if ((f & 15) == 15) { addSpec(&tp, bo.x, bo.y + SP(16), 0, 3); tp.count += 3; se(SE_KILL); }
}
static void y5E(u16 f) {                        // eventail qui se referme sur le joueur
    const s16 y = bo.y + SP(16);
    if (f == 1) { oFire(BST_CLOUDF, G_SPREAD, aim(T106(bo.x), T106(y)), 80, 57, 5, 0x42); tuneT(&tp); }
    if (f >= 128) { Y5E(); return; }
    if ((f & 7) == 7) { tp.delta -= 4; add(&tp, bo.x, y, REG); se(SE_KILL); }
}
static void y5F(u16 f) {                        // le gros laser
    static s8 da; const s16 y = bo.y + SP(16);
    if (f == 16) da = 3;
    if (f >= 40 && f <= 84) {
        const u16 g = (f - 40) & 7; if (g == 0) da = -da; if (g == 0 || g == 2 || g == 4) gatherAdd(bo.x, y, SP(256), 8, da, g ? 8 : 9, NULL);
        if (g == 0 && f >= 48) circAdd(bo.x, y, FALSE, 3);
    }
    if (f == 48) { yA = 0; se(SE_CHARGE); yT = 100; }
    if (f == 96) lasAdd(0, bo.x, y, RK(144, 160, 168, 180), 6, 32, 144);
    if (f < 128) return;
    if (f <= 160) yT += 2; else if (yT > 100 && (stageT & 1)) yT--;
    yTone(yT);
    if (!(f & 31)) { oFire(BST_16, G_RING, yA, 72, 76, 32, 0); tuneT(&tp); add(&tp, bo.x, y, REG); yA += 2; se(SE_PULSE); }
    if (f >= 192 && (stageT & 1)) { oFire(BST_16, G_RND, tp.angle, 32, 55, 2, 0); tuneT(&tp); add(&tp, bo.x, y, REG); }
}
static void y5G(u16 f) {                        // dernier motif : quatre bras qui tournent
    const s16 y = bo.y + SP(16);
    if (f == 48) { circAdd(bo.x, y, FALSE, 3); yA = yA2 = 16; }
    if (f < 64 || (f & 7)) return;
    oFire(BST_CLOUDF, G_SPREAD, yA, 40, 57, 5, 1); tuneT(&tp); add(&tp, bo.x + SP(32), y, SPE); tp.angle = 0x80 - yA; add(&tp, bo.x - SP(32), y, SPE); yA -= 16;
    oFire(BST_PELLET, G_SPREAD, yA2, 24, 57, 3, 1); tuneT(&tp); add(&tp, bo.x - SP(32), y, SPE); tp.angle = 0x80 - yA2; add(&tp, bo.x + SP(32), y, SPE); yA2 += 9; se(SE_KILL);
}
static void y5Next(s16 less) { bossPhase++; bo.hp = bo.hpEnd; bo.hpEnd -= less; }
static void y5Reset(void) { bo.f = bo.seen = bo.mode = 0; }
static void yuuka5Update(void) {
    u16 f; bool to; if (bo.dying && bo.f >= 32) las[0].on = 0; else lasUpdate();
    bo.pat = bossPhase < 2 || yz ? 0 : 1 + ((stageT & 15) >> 2); bigOff = yz == 2;
    switch (bo.dying ? 99 : bossPhase) {
    case 0:
        if (!bo.f) DMA_queueDma(DMA_VRAM, (void*)st0->extra, T_YX * 32, st0->nExtra * 16, 2);
        f = ++bo.f; hurtBoss(&bo, FALSE); if (f > 128) { bossPhase = 1; bo.f = 0; yz = 0; se(SE_BOMB); wipeInit(); }
        return;
    case 1:
        f = bo.f++; hurtBoss(&bo, FALSE); if (f < 64) { if (!(f & 3)) yWipe(f >> 2); if (f == 32) { pal0 = PC(64, 64, 64); yPal(1); } return; }
        bgBoss(); bossPhase = 2; bo.hp = 9000; bo.hpEnd = 7900; y5Reset(); bo.y -= SP(16); return;
    case 2: case 5: case 8: case 11: case 14: {
        const bool late = bossPhase >= 11;
        if (bo.mode == 254) { bo.f = 0; bo.seen++; bo.mode = bo.seen & 1; }
        f = ++bo.f;
        if (bo.mode == 255) y5Fly(FALSE); else if (bo.mode == 0) { if (late) y5D(f); else y5A(f); } else if (bo.mode == 1) { if (late) y5E(f); else y5B(f); }
        if (yz) return; to = bo.seen >= 4; hurtBoss(&bo, TRUE); if (!to && bo.hp > bo.hpEnd) return;
        phaseWon(to, 15, ET_CIRCLE); clearBullets(); y5Next(late ? 0 : 800); return; }
    case 3: case 6: case 9: case 12: case 15: bo.f++; if (y5Fly(TRUE)) { bossPhase++; y5Reset(); } return;
    case 4: case 7: case 10:
        f = ++bo.f; y5C(f); to = f >= 500; hurtBoss(&bo, TRUE); if (!to && bo.hp > bo.hpEnd) return;
        phaseWon(to, 15, ET_NW_SE); clearBullets(); y5Next(bossPhase + 1 < 10 ? 1100 : 1200); y5Reset(); return;
    case 13: case 16:
        f = ++bo.f; hurtBoss(&bo, FALSE); y5F(f); if (f < 288) return;
        phaseWon(TRUE, 0, ET_VERT); clearBullets(); y5Next(1200); if (bossPhase == 17) { bo.hpEnd = 0; pal0 = PC(128, 64, 64); yPal(2); } y5Reset(); setTone(0); return;
    case 17:
        f = ++bo.f; y5G(f); hurtBoss(&bo, TRUE); if (bo.hp <= 0 || f >= 1000) bossEnd(ET_NW_SE); return;
    default: f = ++bo.f; if (f == 32) yPal(0); bossDying();
    }
}
static void y5Plane(void) {                     // apres les boulettes : disque des vols, et laser dans le plan B, immobile pendant le combat
    if (yz == 1 || yz == 3) disc(PX(bo.x), PX(bo.y), (yz == 1 ? 80 - bo.f * 2 : 16 + bo.f * 8) * 7 / 12, 15);
    if (bossPhase < 2 || (bo.dying && bo.f >= 32)) { yLasB = FALSE; return; }
    static u8 old; const u8 k = las[0].on > 1 ? lasSize(0) + 1 : 0; if (!yLasB) old = 0; yLasB = TRUE;
    if (las[0].on == 1) { lasTiles(0); lasCells(0, 0, FALSE); }
    if (k == old || !(stageT & 3)) return;      // une image sur quatre, l'image de Yuuka passe d'abord : le tout ne tiendrait pas dans un balayage
    old = k; for (u16 y = 0; y < 28; y++) memcpy(wipeRow(y), st0->bossMap + y * 32, 56);
    if (k) { lasTiles(k - 1); lasCells(0, k - 1, TRUE); } DMA_queueDma(DMA_VRAM, wipeMap, VR_B, 1024, 2);
}
static void y5Draw(void) { if (yz == 2) spr(PX(bo.x) - 12, PX(bo.y) - 12, SZ(3, 3), TA(3, T_YX)); }
static s16 yStar[3];                            // trois grandes etoiles bleues traversent le decor, sauf pendant le combat
static void y5StarsInit(void) { yStar[0] = 320; yStar[1] = 40; yStar[2] = 190; }
static void y5Stars(void) {
    if ((bo.kind == B_YUUKA5 && bossPhase >= 1 && !(bo.dying && bo.f >= 32)) || (pic && pic < P_END)) return;
    for (u16 i = 0; i < 3; i++) {
        yStar[i] += 4; if (yStar[i] >= 400) yStar[i] -= 400;
        const s16 y = PX(SP(yStar[i])) - 24, x = PX(SP(64 + i * 128));
        for (u16 k = 0; k < 2; k++) { spr(x - 32, y + k * 32, SZ(4, k ? 2 : 4), TA(0, T_ETOILE + k * 16)); spr(x, y + k * 32, SZ(4, k ? 2 : 4), TA(0, T_ETOILE + k * 16) | 0x800); }
    }
}
