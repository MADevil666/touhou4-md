// Objets, points affiches, messages et effacement des boulettes : regles de TH04 (items_add, items_update, pointnums, overlay). Inclus par main.c.
// Positions des objets en 1/16 px PC-98 ; scores en dizaines, comme l'original (le dernier chiffre affiche est toujours un zero ajoute).
#define PTS(u) (score += (u32)(u) * 10)
static u16 pull, overflow; static s16 missT, lockT;             // clearT : images pendant lesquelles toute boulette disparait ; pull : objets attires
// ------------------------------------------------------------------ difficulte dynamique (Easy 4 a 16, Normal 11 a 24, Hard 20 a 32, Lunatic 22 a 34, Extra 16 a 20)
static u16 pfItems, pfLost;
static void perf(s16 d) { s16 v = playperf + d, lo = stageN == EXTRA ? 16 : RK(4, 11, 20, 22), hi = stageN == EXTRA ? 20 : RK(16, 24, 32, 34); playperf = v < lo ? lo : v > hi ? hi : v; }
// ------------------------------------------------------------------ messages qui entrent par la droite
static char popS[20]; static u8 popN, popF; static u32 popV;
static void popup(const char* s, u32 v) { if (popF && popF < 64) return; popN = strlen(s); memcpy(popS, s, popN + 1); popV = v; popF = 1; }
// ------------------------------------------------------------------ valeurs affichees (deux chiffres par tuile, dans le plan des boulettes)
#define NPN 96
typedef struct { u8 t, n, yel;      /* 1 : jaune ; 2 : suivi de x2 */ s16 x, y; u8 d[3]; } Pnum; static Pnum pn[NPN]; static u8 pnI; static u16 pnK;      // pnK valeurs vivantes, juste avant pnI : elles durent toutes 36 images
static void points10(s16 X, s16 Y, u16 v, u8 yel) {            // v en dizaines
    Pnum* p = &pn[pnI]; if (++pnI >= NPN) pnI = 0; if (!p->t) pnK++;
    u16 q = v / 10; u8 b[3]; u16 n = 0; b[n++] = (v - q * 10) * 10; while (q) { u16 h = q / 100; b[n++] = q - h * 100; q = h; }
    p->n = n; if (n > 1 && b[n - 1] < 10) p->d[0] = 100 + b[n - 1]; else p->d[0] = b[n - 1];
    for (u16 i = 1; i < n; i++) p->d[i] = b[n - 1 - i];
    p->t = 36; p->yel = yel; p->x = PX(X) - n * 4 + 4; p->y = PX(Y);
}
static void pnDraw(void) {
    static const u8 UP[12] = {0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 3};        // k * 7 / 24
    if (!pnK) return;
    const u16 w = pnK > pnI ? pnK - pnI : 0; Pnum *p = w ? pn : pn + pnI - pnK, *z = pn + pnI;     // meme ordre qu'un parcours complet : [0, pnI[ puis la fin du tableau
    for (u16 half = 0; half < 2; half++, p = pn + NPN - w, z = pn + NPN) for (; p < z; p++) if (p->t) {
        if (p->t == 1) pnK--;
        u16 a = 36 - p->t--; s16 r = (p->y - (a < 24 ? 0 : UP[a - 24])) >> 3, c = p->x >> 3; if ((u16)r >= 28) continue;
        u16* m = MAPROW0 + (r + 1) * 32 + c, at = 0x8000 | (p->yel & 1 ? 2 << 13 : 0);
        for (u16 i = 0; i < p->n; i++, c++, m++) if ((u16)c < 28 && !*m) *m = at + T_NUM + p->d[i];
        if ((p->yel & 2) && (u16)c < 28 && !*m) *m = at + T_X2;
    }
}
static void bonusUnits(u16 n, u16 unit, s16 X, s16 Y) {        // n nombres jaunes autour du boss ; le total deborde sur 16 bits, comme l'original
    PTS((u16)mulu(n, unit)); if (n > 40) n = 40;
    while (n--) { s16 x = X - SP(64) + (random() & 2047); points10(clamp(x, 0, SP(384)), Y - SP(64) + (random() & 2047), unit, TRUE); }
}
// ------------------------------------------------------------------ objets
#define NSPL 8
static struct { u8 t; s16 x, y; } spl[NSPL]; static u8 splI;      // eclaboussures (item_splashes_add)
static void drop(s16 X, s16 Y, u8 type) {
    for (Item* i = items; i < items + NI; i++) if (!i->on) { *i = (Item){X, Y, 0, -SP(3), type, 1}; if (i - items >= itHi) itHi = i - items + 1; res.spawned++; if (!spl[splI].t) { spl[splI].t = 1; spl[splI].x = PX(X); spl[splI].y = PX(Y); } splI = (splI + 1) & (NSPL - 1); return; }
}
static u8 dropN;                                // tire au hasard au debut de chaque niveau
static void dropNext(s16 X, s16 Y) {            // un ennemi sur deux, selon la table ENEMY_DROPS 
    static const u8 tab[8] = {0xB2, 0x8E, 0x4D, 0x70, 0xB2, 0x8E, 0x4D, 0x70};     // bit a 1 = puissance
    if (++dropN & 1) return;
    u8 k = (dropN >> 1) & 63; drop(X, Y, k == 63 ? I_BIGPOWER : (k & 15) == 15 ? I_DREAM : (tab[k >> 3] << (k & 7)) & 0x80 ? I_POWER : I_POINT);      // une place sur seize : reve
}
static void missDrops(void) {                   // cinq objets projetes a la mort ; pleine puissance si c'etait la derniere vie
    static const s8 V[3][2][5] = {{{-48, -56, -64, -72, -80}, {0, 12, 24, 36, 48}}, {{-48, -56, -64, -56, -48}, {-24, -12, 0, 12, 24}}, {{-48, -56, -64, -72, -80}, {0, -12, -24, -36, -48}}};
    u16 big = random() % 5, f = px < 75 ? 0 : px <= 149 ? 1 : 2, k = 0; s16 X = mul16(px, 7022) >> 8, Y = mul16(py, 7022) >> 8;
    for (Item* i = items; i < items + NI && k < 5; i++) if (!i->on) { *i = (Item){X, Y, V[f][1][k], V[f][0][k], !lives ? I_FULLPOWER : k == big ? I_BIGPOWER : random() & 8 ? I_POINT : I_POWER, 1}; if (i - items >= itHi) itHi = i - items + 1; res.spawned++; k++; }
}
static void clearSoon(void) { if (clearT < 20) clearT = 20; }
static void wipe(u16 units) { decN = 0; if (units) decStart(); PTS(mulu(NBUL, units)); ctx.count = 0; ny = 0; fogClear();  }
static void clearBullets(void) { wipe(100); clearSoon(); }      // chaque boulette vaut 1000
// Boss vaincu : les boulettes se figent, se dissolvent en 16 images et laissent chacune un nombre, de valeur croissante, 10000 au plus en Easy, 20000 dans l'Extra, 16000 sinon
static u32 zapStep(u16 n, bool num) {
    const u16 mx = stageN == EXTRA ? 2000 : rank ? 1600 : 1000; u16 v = 1, st1 = 1; u32 sum = 0;
    for (const Bullet* b = bullets; n--; b++) { sum += v; if (num) points10(mul16(b->x >> 6, 7022) >> 8, mul16(b->y >> 6, 7022) >> 8, v, 0); v += st1; st1 += 3; if (v > mx) v = mx; if (st1 > 2000) st1 = 2000; }
    return sum;
}
static void zapNums(void) { zapOn = 0; zapStep(min(decN, 56), TRUE); }      // 56 nombres au plus, en plus des 40 du bonus
static void zap(void) {
    fogFlush(); const u32 sum = zapStep(ctx.count + ny, FALSE); if (sum) { PTS(sum); popup("Bonus", sum * 10); }
    decStart(); const u16 n = decN; for (u16 i = 0; i < n; i++) bullets[i].vx = bullets[i].vy = 0;
    wipe(0); decN = n; zapOn = 1; if (clearT < 18) clearT = 18;
}
static const u16 dreamV[8] = {0, 100, 200, 400, 600, 800, 1000, 1280};      // DREAM_SCORE_PER_ITEMS : valeur ajoutee a chaque point ramasse
static void extend(void) { if (lives < 98) lives++; popup("Extend!!", 0); se(SE_EXTEND); }
static u16 overBonus(void) { u16 o = overflow; return !o ? 1 : o <= 10 ? o : o <= 19 ? (o - 9) * 10 : o < 39 ? (o - 17) * 50 : o == 39 ? 1100 : o == 40 ? 1200 : o == 41 ? 1250 : 1280; }     // table POWER_OVERFLOW_BONUS
static void fullPower(void) { power = POWER_MAX; popup("Full Power Up!!", 0); clearSoon(); }
static void collect(Item* i) {
    u16 v = 100; bool yel = FALSE; res.got++;
    switch (i->type) {
    case I_POWER:
        if (power < POWER_MAX) { v = 1; if (++power == POWER_MAX) fullPower(); }
        else { if (++overflow >= 42) { overflow = 42; yel = TRUE; } if (pull) pfItems++; v = overBonus(); }
        break;
    case I_BIGPOWER:
        if (power < POWER_MAX) { v = 1; power += 10; if (power >= POWER_MAX) fullPower(); }
        else { overflow += 5; if (overflow >= 42) { overflow = 42; v = 2560; yel = TRUE; } else v = overBonus(); }
        break;
    case I_POINT:                               // tout en haut : valeur maximale
        if (i->y <= SP(52)) { v = 5120; pfItems += pull ? 8 : 4; res.ptsMax++; yel = TRUE; } else { v = 3300 - (i->y >> 1); pfItems += pull ? 4 : 2; }
        v += dreamV[dream]; res.pts++; points++; break;
    case I_DREAM: if (dream < 7) dream++; v = dreamV[dream]; pfItems += pull ? 4 : 2; break;
    case I_BOMB: if (bombs < 99) bombs++; break;
    case I_1UP: perf(3); extend(); break;
    case I_FULLPOWER: fullPower();
    }
    PTS(pull ? v << 1 : v); points10(i->x, i->y, v, yel | (pull ? 2 : 0)); if (pfItems >= 32) { pfItems -= 32; perf(1); }
    se(SE_ITEM); i->on = 0;
}
static void itemsUpdate(void) {
    s16 X = mul16(px, 7022) >> 8, Y = mul16(py, 7022) >> 8;
    while (itHi && !items[itHi - 1].on) itHi--;
    for (Item *i = items, *const iE = items + itHi; i < iE; i++) if (i->on) {
        if (pull) { vel(&i->vx, &i->vy, angleTo(X - i->x, Y - i->y), SP(10)); i->on = 2; } else if (i->on == 2) { i->vx = i->vy = 0; i->on = 1; }
        i->x += i->vx; i->y += i->vy;
        if (i->x <= -SP(8) || i->x >= SP(392) || i->y >= SP(376)) {      // perdu
            i->on = 0; { static const u8 L[7] = {1, 2, 4, 1, 0, 0, 0}; pfLost += L[i->type]; if (i->type == I_BOMB) perf(-2); else if (i->type == I_1UP) perf(-4); if (pfLost >= 64) { pfLost -= 48; perf(-1); } }
            continue;
        }
        if (i->y < -SP(8)) i->y = -SP(8);
        if (i->vy >= 0 && !pull) i->vx = 0;
        if (!missT && (u16)(X + SP(24) - i->x) <= SP(48) && (u16)(Y + SP(24) - i->y) <= SP(38)) { collect(i); continue; }
        i->vy++;
    }
}
