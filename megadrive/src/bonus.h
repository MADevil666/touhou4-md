// Record a battre et bonus de fin de niveau : bareme de TH04 (stage_clear_bonus). Inclus par main.c. La table des records viendra avec son ecran.
static u32 hiTop = 1000000; static u16 recNew;
static char bl[12][60]; static u8 blY[12], blN;
static void bLine(u16 y, u16 id, u32 v, u8 num) {        // num : 0 texte seul, 1 nombre cale a droite, 2 texte centre
    const char* s = tx(id); char* d = bl[blN]; blY[blN++] = y; char n[12]; n[0] = 0; if (num == 1) uintToStr(v, n, 1); s16 w = tlen(s), x = num == 2 ? (28 - w) >> 1 : 1, r = (num == 1 ? 27 : 28) - x - w - strlen(n);
    while (x--) *d++ = ' '; while (*s) *d++ = *s++; while (r-- > 0) *d++ = ' '; strcpy(d, n);
}
static void stageBonus(u16 n, u16 pts, u16 grz, bool beaten) {        // valeurs en dizaines, comme l'original
    u32 p, v; blN = 0; bLine(3, B_CLR, 0, 2);
    const bool all = n >= 5;                     // niveau 6 et Extra, bonus de fin de partie : 1000, et les joueurs restants comptent
    p = all ? 1000 : 100 + n * 100; const u8 h = all;                            // une ligne de plus : tout remonte d'un cran
    bLine(6 - h, all ? X_ALL : B_STG, p * 10, 1);
    v = power * 5; p += v; bLine(8 - h, B_POW, v * 10, 1);
    v = dreamV[dream]; p += v; bLine(10 - h, B_DREAM, v * 10, 1);
    v = mulu(grz, 5); p += v; bLine(12 - h, B_GRZ, v * 10, 1);
    if (all) { v = mulu(lives, n == EXTRA ? 3000 : 1000); p += v; bLine(13, n == EXTRA ? X_REM : X_REM6, v * 10, 1); }
    p *= pts; bLine(14 + h, B_PTS, pts, 1);
    const u32 q = p;                             // difficulte dynamique : avant les multiplicateurs
    if (!beaten) { p = 0; bLine(18, B_TMO, 0, 0); }
    else {
        if (!ex6 && optLives > 3) { p = p * (optLives == 4 ? 7 : optLives == 5 ? 5 : 3) / 10; bLine(16, B_L4 + min(optLives, 6) - 4, 0, 0); }
        if (contN) { p = p * (10 - 2 * contN) / 10; bLine(17, B_C1 + contN - 1, 0, 0); }
        if (n != EXTRA) { p = p * RK(5, 10, 12, 14) / 10; bLine(18, B_Q0 + rank, 0, 0); }
    }
    bLine(20, B_TOT, p * 10, 1); score += p * 10;
    if (all) { extN = 5; return; }                // fin de partie : ni bombe, ni vie en plus
    bLine(22, B_BOMB, 0, 2);
    if (q >= 1200000) perf(4); else if (q >= 800000) perf(2); else if (q >= 500000) perf(1); else if (q <= 100000) perf(-2); else if (q <= 200000) perf(-1);
    if (bombs < 99) bombs++;
    if (res.miss <= n) perf(2);
    if (res.bombs <= 2 * n) perf(2);
}
static void extends(void) {                      // vies gagnees au score
    static const u32 E[5] = {3000000, 8000000, 15000000, 22000000, 30000000};
    if (extN < 5 && score >= E[extN]) { extN++; perf(4); extend(); clearSoon(); }
}
