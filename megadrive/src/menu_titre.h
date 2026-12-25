// Logo ZUN Soft, ecran-titre, menu, options, choix du personnage et du tir, salle de musique : deroulement de OP.EXE de TH04. Inclus par menu.h. Donnees : gen/menu_titre.py. Structure reprise de MDT5 (title.h).
vu16 menuSkip;                                  // tests : 1 = pas de logo ni d'animation, START lance la partie avec les reglages ecrits, sans ecrans de fin ; 2 = pareil, avec les ecrans de fin
u16 optStage;                                   // niveau de depart moins un
#define N_JEU min(N_STAGES, EXTRA)              // niveaux hors Extra presents dans cette ROM
#define T_FIRE (T_PIC + N_ZUN)
#define T_LAB  (T_PIC + N_TITRE)                 // libelles du menu : 12 tuiles chacun, recolores selon leur etat
#define T_CUR  (T_LAB + 20 * 12)
enum { L_START, L_EXTRA, L_HISCORE, L_MUSICROOM, L_OPTION, L_QUIT, L_RANK, L_PLAYER, L_BOMB, L_MUSIC, L_SE, L_EASY, L_OFF = 18, L_FM = 20, L_RESET, L_TURBO, L_SLOW, L_DIGIT = 25, L_STAGE = 35, L_LANG };

// ------------------------------------------------------------------ ZUN Soft : etincelles qui eclatent sur le logo (170 pas de 2 images)
typedef struct { s16 x, y, vx, vy; u8 age, set, life; } Spark; static Spark fwk[96];
static void fireAdd(u16 x, u16 y, u16 n, u8 set) {
    for (Spark* p = fwk; p < fwk + 96 && n; p++) if (!p->life) { u8 a = rnd(); vel(&p->vx, &p->vy, a, 64 + random() % 224); p->x = x << 4; p->y = y << 4; p->age = 0; p->life = 40; p->set = set; n--; }
}
static void zunSoft(void) {
    static const struct { u8 f; u16 x, y; u8 n, set; } E[] = {{0, 180, 180, 20, 0}, {16, 460, 220, 20, 1}, {24, 220, 160, 20, 0}, {32, 380, 240, 20, 1}, {40, 200, 190, 20, 0}, {44, 340, 200, 20, 1}, {48, 280, 170, 20, 0}, {52, 380, 260, 20, 1}, {56, 200, 190, 20, 0}, {60, 440, 210, 20, 1}, {64, 320, 200, 40, 0}, {68, 320, 200, 40, 1}};
    XGM2_stop(); endScreen(FALSE); VDP_setEnable(TRUE); memset(fwk, 0, sizeof fwk); noSprites();
    VDP_loadTileData(zun_tiles, T_PIC, N_ZUN, DMA); VDP_loadTileData(fire_tiles, T_FIRE, N_FIRE, DMA); tMap(zun_map, T_PIC, 0, 28);
    memcpy(ePal, zun_pal, 96); for (u16 i = 16; i < 48; i++) eBuf[i] = ePal[i];
    for (u16 i = 48; i < 64; i++) ePal[i] = eBuf[i] = 0;
    plainFont(); eText(BG_A, "Megadrive Port : MADevil", 3, 8, 26);          // palette 3, en fondu avec le logo
    lastV = vtimer; seCur = seF = 0; u16 k = 0, out = 0; dbg[7] = 0xA000; joyOld = joy = 0xFFFF;
    for (u16 f = 0; f < 170 && out < 9 && !menuSkip; f++) {
        for (u16 i = 0; i < 12; i++) if (E[i].f == f) fireAdd(E[i].x, E[i].y, E[i].n, E[i].set);
        for (u16 h = 0; h < 2; h++) {
            if (f >= 16 && !h) { u16 q = out ? 8 - out : min(8, (f - 16) >> 3); if (f > 150 && !out) q = (170 - f) * 8 / 20; if (q != k || out) { k = q; for (u16 i = 1; i < 16; i++) { u16 c = ePal[i]; eBuf[i] = (((c >> 9) * k >> 3) << 9) | ((((c >> 5) & 7) * k >> 3) << 5) | ((((c >> 1) & 7) * k >> 3) << 1); } eBuf[63] = k * 0x0111 & 0x0EEE; if (k == 8) eBuf[63] = E_WHITE; } }
            DMA_queueDma(DMA_CRAM, eBuf, 0, 64, 2);
            for (Spark* p = fwk; p < fwk + 96; p++) if (p->life) {      // immobiles 16 pas, puis elles s'ecartent
                if (!h) { p->age++; p->life--; if (p->age == 16) se(SE_BLAST); }
                if (p->age >= 16) { p->x += p->vx >> 1; p->y += p->vy >> 1; }
                u16 c = p->age >> 2; if (c > 9) c = 9; s16 x = p->x >> 5, y = (mul16(p->y, 143)) >> 12; u16 t = T_FIRE + p->set * 50;
                if (c < 8) eSpr(x - 8, y - 8, SZ(2, 2), TA(1 + p->set, t + c * 4)); else eSpr(x - 12, y - 12, SZ(3, 3), TA(1 + p->set, t + 32 + (c - 8) * 9));
            }
            tSprites(); seUpdate(); endFrame(); if (!out && (joy & ~joyOld & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C))) out = 1;
        }
        if (out) out++;
    }
    XGM2_stop(); eTone(8, E_BLACK); endFrame();
}

// ------------------------------------------------------------------ titre
static void eTone2(u16 kn, u16 kc) {            // depuis le blanc : couleurs sombres et couleurs claires separement
    for (u16 i = 0; i < 64; i++) { u16 c = ePal[i], o = 0, s = ((c >> 1) & 7) + ((c >> 5) & 7) + ((c >> 9) & 7), k = s <= 4 ? kn : kc; for (u16 h = 1; h <= 9; h += 4) { u16 v = (c >> h) & 7; o |= (v + (((7 - v) * k) >> 3)) << h; } eBuf[i] = o; }
    DMA_queueDma(DMA_CRAM, eBuf, 0, 64, 2);
}
static void label(u16 slot, u16 id, u16 st1) {  // st1 : 0 normal, 1 choisi, 2 verrouille
    static u32 b[96]; const u32* s = menu_tiles + mulu(id, 96); u32 add = st1 * 0x33333333UL;
    for (u16 i = 0; i < 96; i++) { u32 v = *s++, m = (v | (v >> 1) | (v >> 2)) & 0x11111111; b[i] = v + (add & (m * 15)); }
    DMA_doDma(DMA_VRAM, b, (T_LAB + slot * 12) * 32, 192, 2);
}
static void lSpr(u16 slot, s16 x, s16 y) { eSpr(x, y, SZ(4, 2), 0x8000 | TA(3, T_LAB + slot * 12)); eSpr(x + 32, y, SZ(2, 2), 0x8000 | TA(3, T_LAB + slot * 12 + 8)); }
static void desc(const char* s) { VDP_clearTileMapRect(BG_A, 0, 27, 40, 1); jReset(T_CUR + 8, 0); eText(BG_A, s, 3, 40 - tlen(s), 27); }
static bool tKey(void) { return menuSkip || (joy & ~joyOld & (BTN_OK | BTN_NO)); }
static void tStart(bool anim) {                 // le titre glisse depuis la droite sur fond blanc (six images, une toutes les 4 trames), puis le dessin sort du blanc : les noirs d'abord
    XGM2_stop(); endScreen(FALSE); noSprites(); seCur = seF = 0; joyOld = joy = 0xFFFF; dbg[7] = 0xA010; bool vite = !anim || menuSkip;
    if (!vite) {
        VDP_loadTileData(gl_tiles, T_PIC, N_GL, DMA); for (u16 i = 0; i < 64; i++) ePal[i] = E_WHITE; memcpy(ePal, gl_pal, 64); ePal[0] = E_WHITE; lastV = vtimer;
        for (u16 k = 0; k < 7 && !vite; k++) { if (k < 6) tMap(gl_map + k * 360, T_PIC, 2, 11); eTone(k * 4 / 6, E_WHITE); for (u16 i = 0; i < 4; i++) { endFrame(); if (tKey()) vite = TRUE; } }
    }
    eTone(8, E_WHITE); endFrame(); castFont(); VDP_loadTileData(ti_tiles, T_PIC, N_TITRE, DMA); VDP_loadTileData(cur_tiles, T_CUR, 8, DMA); tMap(ti_map, T_PIC, 0, 28); memcpy(ePal, ti_pal, 128); lastV = vtimer; mPlay(mus_title);
    for (u16 k = 0; k < 8 && !vite; k++) { eTone2(7 - k, 8); for (u16 i = 0; i < 2; i++) { endFrame(); if (tKey()) vite = TRUE; } }
    for (u16 k = 0; k < 8 && !vite; k++) { eTone2(0, 7 - k); for (u16 i = 0; i < 8; i++) { endFrame(); if (tKey()) vite = TRUE; } }
    eTone(0, 0); endFrame(); joyOld = joy;
}
#define M_Y 122                                  // libelles a y = 125 : 224 / 400 sur le PC-98
static u16 menu(const u8* row, u16 n, u16 cur, u16 pitch) {        // row = libelle, valeur (0xFF : aucune, le libelle est alors centre) ; interligne en 1/256 px
    sp = vdpSpriteCache; spi = 0; s16 yc = M_Y + (mulu(cur, pitch) >> 8); bool v = row[cur * 2 + 1] != 0xFF;
    eSpr(v ? 112 : 128, yc, SZ(2, 2), 0x8000 | TA(3, T_CUR)); eSpr(v ? 192 : 176, yc, SZ(2, 2), 0x8000 | TA(3, T_CUR + 4));
    for (u16 i = 0; i < n; i++) { s16 y = M_Y + (mulu(i, pitch) >> 8); bool w = row[i * 2 + 1] != 0xFF; lSpr(i * 2, w ? 112 : 136, y); if (w) lSpr(i * 2 + 1, 160, y); }
    tSprites(); seUpdate(); endFrame(); random(); return joy & ~joyOld;
}
static u16 optDesc(u16 c) { return c == 0 ? O_RK0 + optRank : c == 3 ? (optMus ? O_BGM : O_NOBGM) : c == 4 ? (optSe ? O_SE : O_NOSE) : c == 5 ? (optSlow ? O_SLOW : O_TURBO) : c < 3 ? O_LIVES + c - 1 : O_STAGE + c - 6; }
static void options(void) {
    u8 row[20] = {L_RANK, L_EASY, L_PLAYER, 0, L_BOMB, 0, L_MUSIC, 0, L_SE, 0, L_TURBO, 0xFF, L_STAGE, 0, L_LANG, 0, L_RESET, 0xFF, L_QUIT, 0xFF}; u16 cur = 0; bool redo = TRUE; dbg[7] = 0xA180;
    while (TRUE) {
        if (redo) {
            row[1] = L_EASY + optRank; row[3] = L_DIGIT + optLives; row[5] = L_DIGIT + optBombs; row[7] = optMus ? L_FM : L_OFF; row[9] = optSe ? L_FM : L_OFF; row[10] = optSlow ? L_SLOW : L_TURBO; row[13] = L_DIGIT + optStage + 1; row[15] = L_LANG + 1 + lang;
            for (u16 i = 0; i < 10; i++) { u16 s = i == cur; label(i * 2, row[i * 2], s); if (row[i * 2 + 1] != 0xFF) label(i * 2 + 1, row[i * 2 + 1], s); }
            desc(tx(optDesc(cur))); redo = FALSE; lastV = vtimer;
        }
        u16 pr = menu(row, 10, cur, 2304);
        if (pr & BUTTON_DOWN) { cur = cur == 9 ? 0 : cur + 1; redo = TRUE; seForce(SE_SHOT); } if (pr & BUTTON_UP) { cur = cur ? cur - 1 : 9; redo = TRUE; seForce(SE_SHOT); }
        s16 d = pr & BUTTON_RIGHT ? 1 : pr & BUTTON_LEFT ? -1 : 0; bool ok = pr & BTN_OK;
        if (d || ok) { redo = TRUE; switch (cur) {
            case 0: optRank = (optRank + d) & 3; break;
            case 1: optLives += d; if (optLives > 6) optLives = 1; if (!optLives) optLives = 6; break;
            case 2: optBombs = (optBombs + 3 + d) % 3; break;
            case 3: if (d) { optMus ^= 1; if (optMus) mPlay(mus_title); else XGM2_stop(); } break;
            case 4: if (d) optSe ^= 1; break;
            case 5: optSlow ^= 1; break;
            case 6: optStage = (optStage + N_JEU + d) % N_JEU; break;
            case 7: if (d) { lang = (lang + N_LANG + d) % N_LANG; castFont(); langSave(); } break;
            case 8: if (ok) { optLives = 3; optBombs = 2; optStage = optSlow = 0; optRank = R_NORMAL; if (!optMus) { optMus = 1; mPlay(mus_title); } optSe = 1; seForce(SE_ITEM); } break;
            case 9: if (ok) { seForce(SE_ITEM); return; }
        } }
        if (pr & BTN_NO) return;
    }
}
static void musicRoom(void);
static bool exOpen(u16 c, u16 s) { return N_STAGES > EXTRA && (((cleared[R_NORMAL][c] | cleared[R_HARD][c] | cleared[R_LUNATIC][c]) >> s) & 1); }      // Extra : jeu fini sans continue avec ce personnage et ce tir, en Normal ou au-dessus
static bool exAny(void) { return exOpen(0, 0) || exOpen(0, 1) || exOpen(1, 0) || exOpen(1, 1); }
static bool title(void) {                       // vrai : une partie commence (startStage choisi)
    static const u8 row[10] = {L_START, 0xFF, L_EXTRA, 0xFF, L_HISCORE, 0xFF, L_MUSICROOM, 0xFF, L_OPTION, 0xFF}; static u16 cur; u16 old = 0xFF, idle = 0;
    while (TRUE) {
        if (old != cur) { for (u16 i = 0; i < 5; i++) if (old == 0xFF || i == cur || i == old) label(i * 2, row[i * 2], i == cur ? 1 : i == 1 && !exAny() ? 2 : 0); desc(tx(cur ? D_EXTRA + cur - 1 : D_G0 + optRank)); old = cur; lastV = vtimer; }
        dbg[7] = 0xA100; u16 pr = menu(row, 5, cur, 2867);
        if (joy) idle = 0; else if (++idle > 660) { idle = 0; screenInit(); dbg[7] = 0; playDemo(); tStart(TRUE); old = 0xFF; continue; }      // demo au bout de 11 s
        if (menuSkip && (pr & BUTTON_START)) return TRUE;
        static const u16 code[8] = {BUTTON_UP, BUTTON_UP, BUTTON_DOWN, BUTTON_DOWN, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_LEFT, BUTTON_RIGHT}; static u16 rang;
        u16 d4 = pr & BUTTON_DIR; bool fait = FALSE; if (d4) { rang = d4 == code[rang] ? rang + 1 : d4 != BUTTON_UP ? 0 : rang == 2 ? 2 : 1; if (rang == 8) { rang = 0; triche ^= 1; fait = TRUE; } } else if (pr) rang = 0;
        if (fait) { seForce(SE_EXTEND); desc(triche ? "Invincible ON" : "Invincible OFF"); lastV = vtimer; continue; }
        if (pr & BUTTON_DOWN) { cur = cur == 4 ? 0 : cur + 1; if (cur == 1 && !exAny()) cur++; seForce(SE_SHOT); } if (pr & BUTTON_UP) { cur = cur ? cur - 1 : 4; if (cur == 1 && !exAny()) cur--; seForce(SE_SHOT); }
        if (!(pr & BTN_OK)) continue;
        seForce(SE_ITEM);
        switch (cur) {
        case 0: startStage = optStage; return TRUE;
        case 1: startStage = EXTRA; return TRUE;
        case 2: startStage = 0; eFade(TRUE, E_BLACK, 1); regist(FALSE, FALSE, FALSE); tStart(TRUE); break;
        case 3: musicRoom(); tStart(TRUE); break;
        case 4: options(); joyOld = joy; break;
        }
        old = 0xFF;
    }
}
// ------------------------------------------------------------------ choix du personnage puis du tir : le portrait choisi est souleve de 4 points, l'autre est a demi eclaire (mode ombre du VDP)
static bool selOk(u16 c, u16 s) { return startStage != EXTRA || exOpen(c, s); }
static void portrait(u16 c, u16 t, s16 x, s16 y, u16 pr0) {
    u16 a = pr0 | TA(1 + c, t); for (u16 v = 0; v < 4; v++) for (u16 h = 0; h < 4; h++, a += 16) eSpr(x + h * 32, y + v * 32, SZ(4, 4), a);
    for (u16 h = 0; h < 4; h++, a += 4) eSpr(x + h * 32, y + 128, SZ(4, 1), a);
}
static void selText(u16 id, bool on, u16 x, u16 w, u16 y) { eMid(tx(id), on ? 3 : 0, x, w, y); }
static void selBack(u16 k, s16 dy) {            // k : 0 personnages, 1 tirs
    VDP_clearPlane(BG_A, TRUE); const u16 n = k ? N_SELB : N_SELA, tp = T_PIC + n; VDP_loadTileData(k ? selb_tiles : sel_tiles, T_PIC, n, DMA); tMap(k ? selb_map : sel_map, T_PIC, 0, 28);
    if (k) VDP_loadTileData(sel_pic + chr * 272 * 8, tp, 272, DMA); else VDP_loadTileData(sel_pic, tp, 544, DMA);
    eG = tp + (k ? 272 : 544); VDP_loadTileData(end_glyphs, eG, N_GLYPHS, DMA); jReset(eG + N_GLYPHS, 0); VDP_setHorizontalScroll(BG_A, 2); VDP_setVerticalScroll(BG_A, -dy);
    memcpy(ePal, sel_pal, 96); ePal[63] = E_WHITE; ePal[49] = ePal[1]; lastV = vtimer;
}
static void selShots(void) {
    for (u16 s = 0; s < 2; s++) if (selOk(chr, s)) { VDP_clearTileMapRect(BG_A, 20, 22 + s * 2, 19, 1); selText(C_S0 + chr * 2 + s, s == shotType, 20, 19, 22 + s * 2); if ((cleared[recRank()][chr] >> s) & 1) eText(BG_A, "\3", s == shotType ? 3 : 0, 20, 22 + s * 2); }      // etoile : rang deja fini avec ce tir
}
static bool selectChara(void) {                 // faux : retour au menu
    chr = selOk(REIMU, 0) || selOk(REIMU, 1) ? REIMU : MARISA; eFade(TRUE, E_BLACK, 1);
    while (TRUE) {
        endScreen(FALSE); noSprites(); castFont(); selBack(0, 4); VDP_setHilightShadow(TRUE); dbg[7] = 0xA200; joyOld = joy = 0xFFFF; bool neuf = TRUE;
        for (u16 t = 0; ; t++) {
            u16 pr = joy & ~joyOld;
            if (pr & (BUTTON_LEFT | BUTTON_RIGHT)) { seForce(SE_SHOT); if (selOk(chr ^ 1, 0) || selOk(chr ^ 1, 1)) { chr ^= 1; neuf = TRUE; } }
            if (t > 8 && (pr & BTN_OK)) { seForce(SE_ITEM); break; }
            if (t > 8 && (pr & BTN_NO)) { eFade(TRUE, E_BLACK, 1); VDP_setHilightShadow(FALSE); return FALSE; }
            if (neuf) { neuf = FALSE; for (u16 c = 0; c < 2; c++) { selText(C_P0 + c * 2, c == chr, c * 20, 19, 22); selText(C_Q0 + c * 2, c == chr, c * 20, 19, 23); } }
            sp = vdpSpriteCache; spi = 0; for (u16 q = 0; q < 2; q++) { u16 c = chr ^ q; portrait(c, T_PIC + N_SELA + c * 272, (c ? 168 : 24) - (q ? 0 : 4), 32 - (q ? 0 : 4), q ? 0 : 0x8000); }
            tSprites(); if (t <= 8) eTone(8 - t, E_BLACK); seUpdate(); endFrame(); random();
        }
        eTone(8, E_WHITE); endFrame(); VDP_setHilightShadow(FALSE); shotType = selOk(chr, 0) ? 0 : 1; selBack(1, 3); eMid(tx(C_CH), 0, 1, 17, 22); selShots(); dbg[7] = 0xA280; bool retour = FALSE;
        for (u16 t = 0; ; t++) {
            u16 pr = joy & ~joyOld;
            if (pr & (BUTTON_UP | BUTTON_DOWN)) { seForce(SE_SHOT); if (selOk(chr, shotType ^ 1)) { shotType ^= 1; selShots(); } }
            if (t > 8 && (pr & BTN_OK)) { seForce(SE_ITEM); break; }
            if (t > 8 && (pr & BTN_NO)) { retour = TRUE; break; }
            sp = vdpSpriteCache; spi = 0; portrait(chr, T_PIC + N_SELB, 92, 24, 0x8000); tSprites(); if (t <= 8) eTone(8 - t, E_WHITE); seUpdate(); endFrame(); random();
        }
        if (!retour) break; eFade(TRUE, E_BLACK, 1);
    }
    XGM2_fadeOutAndStop(30); eFade(TRUE, E_BLACK, 2); musicEnd(); joyOld = joy; return TRUE;
}
// ------------------------------------------------------------------ salle de musique : liste de sept lignes, commentaire de ZUN, polygones qui tombent en tournant (huit de 64x64 au lieu de seize, plus grands sur PC-98)
#define T_POLY (T_PIC + N_MUSBG)
#define T_MJ   (T_POLY + 8 * 64)
typedef struct { s16 x, y, vx, vy; u8 n, a, da; } Poly;
static void polyNew(Poly* p, bool haut) { p->x = (random() % 320 - 32) * 16; p->y = haut ? -64 * 16 : ((s16)(random() % 288) - 64) * 16; p->vx = (s16)(random() & 15) - 8; p->vy = 16 + (random() & 31); p->n = random() & 3; p->a = random(); p->da = random() & 1 ? 1 : 7; }
static void musicRoom(void) {
    static const u8* const M[22] = {mus_title, mus_stage, mus_stage1b, mus_orange, mus_stage2, mus_kurumi, mus_stage3, mus_elly, mus_stage4, mus_reimu, mus_marisa, mus_stage5, mus_yuuka5, mus_stage6, mus_yuuka6, mus_stage7, mus_mugetsu, mus_gengetsu, mus_end1, mus_end2, mus_staff, mus_name};
    static Poly po[8]; static u32 b[2][512];
    eFade(TRUE, E_BLACK, 1); XGM2_stop(); endScreen(FALSE); castFont(); noSprites(); dbg[7] = 0xA300;
    VDP_loadTileData(mus_tiles, T_PIC, N_MUSBG, DMA); tMap(mus_map, T_PIC, 0, 28); memcpy(ePal, mus_pal, 32); ePal[0] = mus_pal[1];
    ePal[16 + 15] = mus_cols[2]; ePal[32 + 15] = mus_cols[1]; ePal[48 + 15] = mus_cols[3]; ePal[16 + 1] = ePal[32 + 1] = ePal[48 + 1] = 0; ePal[16 + 2] = mus_cols[0];
    for (u16 i = 0; i < 8; i++) polyNew(&po[i], FALSE);
    for (u16 i = 0; i < 8; i++) { const u8* s = mus_poly + (po[i].n * 8 + (po[i].a & 7)) * 512; for (u16 k = 0; k < 512; k++) b[0][k] = jBits(s[k]) & 0x22222222; DMA_doDma(DMA_VRAM, b[0], (T_POLY + i * 64) * 32, 1024, 2); }
    u16 cur = 0, on = 0, top = 0, k = 0; bool redo = TRUE, noir = TRUE; joyOld = joy = 0xFFFF; mForce(M[0]);
    while (TRUE) {
        if (redo) {
            redo = FALSE; jReset(T_MJ, 0); for (u16 y = 4; y < 28; y++) VDP_clearTileMapRect(BG_A, 0, y, 40, 1);
            for (u16 r = 0; r < 7; r++) { u16 i = top + r; if (i > 22) break; if (i == on) eText(BG_A, "*", 2, 0, 4 + r); eText(BG_A, i == 22 ? "      Quit" : mus_nom[lang == JP][i], i == cur ? 2 : 1, 1, 4 + r); }
            const char* const* c = mus_com[lang][on]; u16 n = 0; while (c[n]) n++; for (u16 i = 0, y = n > 15 ? 28 - n - (n < 17) : 12; i < n; i++, y++) { if (i == 1 && n < 17) y++; if (y < 28) eText(BG_A, c[i], 3, lang == JP ? 10 : 1, y); }
            dbg[6] = on; lastV = vtimer;
        }
        for (u16 h = 0; h < 2; h++) {            // deux polygones redessines par image : un angle nouveau toutes les quatre images
            Poly* p = &po[k]; p->a = (p->a + p->da) & 7; const u8* s = mus_poly + (p->n * 8 + p->a) * 512; u32* d = b[h]; for (u16 i = 0; i < 512; i++) *d++ = jBits(*s++) & 0x22222222;
            DMA_queueDma(DMA_VRAM, b[h], (T_POLY + k * 64) * 32, 1024, 2); k = (k + 1) & 7;
        }
        sp = vdpSpriteCache; spi = 0; for (u16 i = 0; i < 8; i++) { Poly* p = &po[i]; p->x += p->vx; p->y += p->vy; if (p->y >= 224 * 16) polyNew(p, TRUE); for (u16 q = 0; q < 4; q++) eSpr((p->x >> 4) + (q >> 1) * 32, (p->y >> 4) + (q & 1) * 32, SZ(4, 4), TA(1, T_POLY + i * 64 + ((q & 1) * 2 + (q >> 1)) * 16)); }
        tSprites(); if (noir) { noir = FALSE; eFade(FALSE, E_BLACK, 1); }
        endFrame(); u16 pr = joy & ~joyOld, o = cur;
        if (pr & BUTTON_DOWN) cur = cur == 22 ? 0 : cur + 1; if (pr & BUTTON_UP) cur = cur ? cur - 1 : 22;
        if (o != cur) { if (cur < top) top = cur; if (cur > top + 6) top = cur - 6; redo = TRUE; }
        if (pr & BTN_OK) { if (cur == 22) break; on = cur; redo = TRUE; mForce(M[on]); }
        if (pr & BTN_NO) break;
    }
    XGM2_stop(); eFade(TRUE, E_BLACK, 1);
}
