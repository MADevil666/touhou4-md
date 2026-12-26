// Fins (scripts _ED*.TXT), generique, bilan et image de felicitations : deroulement de MAINE.EXE. Inclus par menu.h. Donnees : gen/menu_fins.py, textes : gen/menu_textes.py.
#define T_GLYPH (T_PIC + END_W * END_H)
static u16 picTop;                              // premiere rangee de l'image a l'ecran
static const u16* eCur;                         // image affichee
static void eCells(const u8* p, u8* d, u16 n) { for (n >>= 2; n; n--) { u8 v = *p++; *d++ = v & 3; v >>= 2; *d++ = v & 3; v >>= 2; *d++ = v & 3; *d++ = v >> 2; } }      // palettes des cases : 2 bits chacune
static void showPic(u16 n, u16 speed) {         // speed 0 : d'un coup ; sinon les masques du fondu d'origine, une image de plus par point de speed
    static const u32 mask[5][4] = {{0, 0x0F0F0F0F, 0, 0x0000F0F0}, {0xF000F000, 0x000F000F, 0x00F000F0, 0x0F000F00}, {0xF0F0F0F0, 0x0F0F0F0F, 0xF0F0F0F0, 0x0F0F0F0F}, {0xFFF0FFF0, 0x0FFF0FFF, 0xF0FFF0FF, 0xFF0FFF0F}, {~0, ~0, ~0, ~0}};
    if (lang == JP) n = end_jp[n];               // texte dessine : images japonaises d'origine
    const u16* to = end_maps + mulu(n, END_W * END_H); const u8* ce = end_cell + mulu(n, END_W * END_H / 4); static const u8* cc; static u8 c0[END_W * 4], c1[END_W * 4]; static u16 att[4][END_W];
    if (eCur == NULL) cc = ce;                    // fins : trois palettes par sequence (END_SETS sequences) ; galerie : une palette par image
    static u8 cp; bool neuf = eCur && !eOff && end_picpal[n] != cp; cp = end_picpal[n];
    const u16* pal = end_pal + end_picpal[n] * 16; for (u16 i = 0; i < (end_picpal[n] >= END_SETS * 3 ? 16 : 48); i++) ePal[i] = pal[i]; ePal[0] = 0;
    if (neuf && end_picpal[n] < END_SETS * 3) eTone(0, 0);      // seulement depuis le blanc uni, le meme dans toutes les palettes (verifie par gen/end.py)
    for (u16 pass = speed && eCur && !eFast ? 0 : 4; pass < 5; pass++) {
        const u32* mk = mask[pass]; u16 used = 0;
        for (u16 r = 0; r < END_H; r += 4) {
            u32* d = ePix; u16 rows = min(4, END_H - r), i = r * END_W, end = i + rows * END_W;
            eCells(cc + (i >> 2), c0, end - i); eCells(ce + (i >> 2), c1, end - i); const u8 *a0 = c0, *a1 = c1;
            u16 j = eCur ? i : end; while (j < end && eCur[j] == to[j] && c0[j - i] == c1[j - i]) j++;
            if (eCur && j == end) continue;          // bande identique
            u16* q = att[0]; bool late = pass >= 2;       // une case qui change de palette bascule au milieu du fondu
            for (; i < end; i++) {
                u8 k0 = *a0++, k1 = *a1++; *q++ = TA(late ? k1 : k0, T_PIC + i);
                if (k0 != k1 && pass < 4) { const u32* b = end_tiles + ((u32)(late ? to[i] : eCur[i]) << 3); for (u16 y = 0; y < 8; y++) *d++ = *b++; continue; }
                const u32* b = end_tiles + ((u32)to[i] << 3);
                if (pass == 4 || eCur[i] == to[i]) { *d++ = *b++; *d++ = *b++; *d++ = *b++; *d++ = *b++; *d++ = *b++; *d++ = *b++; *d++ = *b++; *d++ = *b++; }
                else { const u32* a = end_tiles + ((u32)eCur[i] << 3); for (u16 y = 0; y < 8; y++) { u32 o = *a++; *d++ = o ^ ((o ^ *b++) & mk[y & 3]); } }
            }
            DMA_queueDma(DMA_VRAM, ePix, (T_PIC + r * END_W) * 32, rows * END_W * 16, 2); if (pass == 2 || pass == 4) for (u16 k = 0; k < rows; k++) DMA_queueDma(DMA_VRAM, att[k], VR_B + (r + picTop + k) * 128, END_W, 2);
            endFrame(); used++;
        }
        if (pass < 4 && speed > used) eWait(speed - used);
    }
    eCur = to; cc = ce;
}

// ------------------------------------------------------------------ scenes de fin (scripts _ED*.TXT)
// Textes, comme dans TH04 : une boite entiere se prepare hors de l'ecran, apparait en quatre trames sur le decor, attend une touche (ou sa duree : les scripts japonais avancent
// seuls), puis s'efface d'un coup. La fenetre est une image de 40x6 tuiles ; deux pages a un bit par pixel (affichee, suivante), une couleur par ligne. Tampons empruntes au jeu.
#define T_TXT  T_GLYPH
#define T_BAND (T_TXT + END_W * 6)               // decor sous le texte (plan B, palette 3, couleurs 1 a 12)
#define ET_LEN (END_W * 48)
#define etO    ((u8*)mapbuf)
#define etN    (etO + ET_LEN)
#define etF    ((u8*)bullets)                   // police latine et symboles, un bit par pixel
_Static_assert(sizeof mapbuf >= ET_LEN * 2 && sizeof bullets >= (FONT_LEN + N_GLYPHS) * 8, "tampons des textes de fin");
static u8 etCO[48], etCN[48], etPend, etY;      // couleurs ; boite en attente ; ligne de pixels de la derniere ligne de texte
static __attribute__((optimize("O3"), noinline)) void etBand(u16 k, const u32* mk) {      // moitie k de la fenetre, melange des deux pages selon la trame ; ombre noire d'un pixel
    u32* d = ePix; const u8 *o = etO + k * END_W * 24, *n = etN + k * END_W * 24;
    for (u16 r = k * 3; r < k * 3 + 3; r++) {
        u8 bord[8] = {0, 0, 0, 0, 0, 0, 0, 0};       // dernier pixel de la case de gauche
        for (u16 x = END_W; x; x--, o += 8, n += 8) {
            if (!(((u32*)o)[0] | ((u32*)o)[1] | ((u32*)n)[0] | ((u32*)n)[1] | ((u32*)bord)[0] | ((u32*)bord)[1])) { for (u16 y = 8; y; y--) *d++ = 0; continue; }
            u32 up = 0;
            for (u16 y = 0; y < 8; y++) {
                u32 a = jBits(o[y]) & ~mk[y & 3], b = jBits(n[y]) & mk[y & 3], m = (a | b) & 0x11111111, sh = ((m >> 4) | ((u32)bord[y] << 28) | up | (up >> 4)) & ~m;
                *d++ = (a & (0x11111111UL * etCO[r * 8 + y])) | (b & (0x11111111UL * etCN[r * 8 + y])) | sh; up = m; bord[y] = m & 1;
            }
        }
    }
    DMA_queueDma(DMA_VRAM, ePix, (T_TXT + k * END_W * 3) * 32, END_W * 48, 2); endFrame();
}
static void etShow(u16 speed) {                 // box_1_to_0_animate() : speed images par trame
    static const u32 M[5][4] = {{0xF000F000, 0, 0x00F000F0, 0}, {0xF000F000, 0x0F000F00, 0x00F000F0, 0x000F000F}, {0xF0F0F0F0, 0x0F000F00, 0xF0F0F0F0, 0x000F000F}, {0xF0F0F0F0, 0x0F000F00, 0xF0F0F0F0, 0x0F0F0F0F}, {~0, ~0, ~0, ~0}};
    for (u16 i = eFast ? 4 : 0; i < 5; i++) { u32 t = vtimer; etBand(0, M[i]); etBand(1, M[i]); while (i < 4 && vtimer - t < speed) endFrame(); }
    memcpy(etO, etN, ET_LEN); memcpy(etCO, etCN, sizeof etCO); etPend = 0;
}
static void etClear(void) { memset(etO, 0, ET_LEN * 2); memset(etCO, 0, sizeof etCO); memset(etCN, 0, sizeof etCN); etPend = 0; static const u32 z[4] = {0, 0, 0, 0}; etBand(0, z); etBand(1, z); }
static void etOpen(void) {
    TileSet* ts = fontGet(); for (u16 i = 0; i < (FONT_LEN + N_GLYPHS) * 8; i++) { u32 v = i < FONT_LEN * 8 ? ts->tiles[i] : end_glyphs[i - FONT_LEN * 8]; u8 b = 0; for (u16 k = 0; k < 8; k++, v <<= 4) b = b << 1 | (v >> 28 > 1); etF[i] = b; } MEM_free(ts);
    for (u16 i = 0; i < END_W * 6; i++) VDP_setTileMapXY(WINDOW, TA(3, 0x8000 | (T_TXT + i)), i % END_W, END_H + i / END_W);
    etClear();
}
static void etPut(const u8* q, u16 h, u16 x, u16 y) { u8* d = etN + (((y >> 3) * END_W + x) << 3); y &= 7; while (h--) { d[y] |= *q++; if (++y == 8) { y = 0; d += END_W * 8; } } }
static void etLine(const EndOp* e, u16 row) {
    u16 h = lang == JP ? 12 : 8, y = lang == JP ? row * 12 : (row + 1) << 3, x = 1; if (y + h > 48) return; etY = y; memset(etCN + y, 15 - e->a, h); etPend = 1;
    for (const char* s = e->s; *s && x < END_W - 1; x++) if (lang == JP) { etPut(jp12[J_CODE(s)], 12, x, y); s += 2; } else { u16 c = (u8)*s++; etPut(etF + ((c < 32 ? FONT_LEN + c - 1 : c - 32) << 3), 8, x, y); }
}
static void etKey(bool on) {                    // touche a presser, a droite de la derniere ligne (ajout : l'original n'affiche rien)
    static u32 b[16]; memset(b, 0, sizeof b); if (on) for (u16 y = 0; y < 8; y++) b[(etY & 7) + y] = jBits(etF[(FONT_LEN + 4) * 8 + y]);
    u16 r = etY >> 3; DMA_queueDma(DMA_VRAM, b, (T_TXT + r * END_W + END_W - 1) * 32, 16, 2); if (r < 5) DMA_queueDma(DMA_VRAM, b + 8, (T_TXT + r * END_W + END_W * 2 - 1) * 32, 16, 2);
}
static void eBack(u16 k) {                      // decor de la bande de texte ; l'ecran est noir ou blanc a cet instant
    memcpy(ePal + 49, end_bandpal + k * 12, 24); DMA_waitCompletion(); VDP_loadTileData(end_band + (u32)k * END_W * 6 * 8, T_BAND, END_W * 6, DMA);
    for (u16 i = 0; i < END_W * 6; i++) VDP_setTileMapXY(BG_B, TA(3, T_BAND + i), i % END_W, END_H + i / END_W);
}
static void ending(bool bad) {
    static const u8* const mus[2] = {mus_end1, mus_end2}; const EndOp* script = endings[lang][(bad ? 4 : 0) + chr * 2 + shotType];
    XGM2_stop(); eCur = NULL; dbg[7] = 0xD000; eFast = 0; endScreen(TRUE); joyOld = joy;
    for (u16 i = 0; i < END_W * END_H; i++) VDP_setTileMapXY(BG_B, TA(0, T_PIC + i), i % END_W, i / END_W);
    noSprites(); memcpy(ePal, end_pal, 96); ePal[0] = 0; ePal[48 + 15] = E_WHITE; ePal[48 + 14] = 0x04EE; ePal[48 + 13] = 0x0A8C; picTop = 0;      // texte blanc ; jaune pour le second personnage
    etOpen(); bool blanc = FALSE; lastV = vtimer;
    u16 row = 0, speed = 1, gap = 1;
    for (const EndOp* e = script; e->op != E_END; e++) {
        eFast = eHeld();
        switch (e->op) {
        case E_PIC: if (!e->a && !e->b) blanc = TRUE; else showPic(e->a, e->b); break;      // image 0 : ecran blanc ; seule sa montee se voit
        case E_BACK: eBack(e->a); break;
        case E_LINE:
            if (e->b) { row = 0; const EndOp* n = e; while (n->op == E_LINE) n++; gap = n - e > 2 ? 1 : 2; if (lang == JP) row = n - e <= 2; }     // interligne double jusqu'a deux lignes
            etLine(e, row); row += lang == JP ? 1 : gap; break;
        case E_KEY:                              // a = 0 : fin de boite ; b : duree, 0 = sans limite
            if (etPend) etShow(speed);
            for (u16 t = 0; !eHeld() && (!e->b || t < e->b); t++) { if (!e->b && !(t & 15)) etKey(t & 16); endFrame(); if (t > 4 && eKey()) break; }
            if (e->a) { if (!e->b) { etKey(FALSE); endFrame(); } break; }
            // fallthrough
        case E_PAGE: if (etPend) etShow(speed); etClear(); row = 0; break;      // fin de boite : le texte disparait d'un coup
        case E_CLEAR: etClear(); row = 0; break;
        case E_MUSIC: mPlay(mus[e->a]); break;
        case E_MUSOFF: XGM2_fadeOutAndStop(120); break;
        case E_FADE:
            if (blanc) { blanc = FALSE; for (u16 k = 0; k <= 8; k++) { u16 v = k > 7 ? 7 : k; for (u16 i = 0; i < 64; i++) eBuf[i] = v * 0x0222; DMA_queueDma(DMA_CRAM, eBuf, 0, 64, 2); eWait(eFast ? 1 : 2); } eOff = 1; break; }      // du noir au blanc ; la suite se prepare sans se voir (\t200)
            eFade(e->a & 1, e->a & 2 ? E_WHITE : E_BLACK, e->b); break;
        case E_WAIT: if (etPend) etShow(speed); eWait(eFast ? 1 : e->b); break;
        case E_SPEED: speed = e->b; break;
        }
        dbg[6] = e - script;
    }
    musicEnd(); eWait(eFast ? 1 : 40); memset(mapbuf, 0, sizeof mapbuf); memset(bullets, 0, sizeof bullets);
}

// ------------------------------------------------------------------ generique : textes qui se forment et se defont en quatre silhouettes de points (64 pas de deux images), cales sur les mesures de la musique
#define T_SBG  T_PIC                             // decor SFF1 ou SFF2, puis tuiles des textes, puis deux places de silhouettes
#define T_STX  (T_SBG + (N_SFF1 > N_SFF2 ? N_SFF1 : N_SFF2))
#define N_STX  (sizeof staff_tiles / 32)
#define T_SIL  (T_STX + N_STX)
#define N_SIL  324                               // premiere place ; la seconde suit (240 tuiles au plus) : la police, inutile ici, est recouverte
typedef struct { u8 id, fn, in, ang; s8 da; u16 t0; } Diss; static Diss ds[2];      // id : texte + 1 ; in : apparition ; fn : 0 a 2, trajectoire
static void sffShow(u8 id, bool on) {
    const StaffText* s = &staff_text[id]; static u16 row[40];
    for (u16 y = 0; y < s->h; y++) { const s16* m = staff_map + s->map + y * s->w; for (u16 x = 0; x < s->w; x++, m++) row[x] = on && *m >= 0 ? TA(2, 0x8000 | (T_STX + s->tile + *m)) : 0; DMA_doDma(DMA_VRAM, row, VR_A + ((s->y + y) * 64 + s->x) * 2, s->w, 2); }
}
static void dissStart(u16 k, u8 id, u8 fn, u8 in, s8 da, u16 T) {
    const StaffText* s = &staff_text[id]; u16 n = 0; for (u16 y = 0; y < s->sh; y += 4) n += min(4, s->sh - y) * s->sw;
    DMA_queueDma(DMA_VRAM, (void*)(staff_spr + (u32)s->spr * 8), (T_SIL + k * N_SIL) * 32, n * 64, 2); ds[k] = (Diss){id + 1, fn, in, 0, da, T}; if (!in) sffShow(id, FALSE);
}
static void pol(s16* x, s16* y, u8 a, s16 r) { *x += mul16(sin_tab[a + 64], r) >> 8; *y += mul16(sin_tab[a], r) >> 8; }
static void dissDraw(u16 k, u16 T) {
    Diss* d = &ds[k]; if (!d->id) return; const StaffText* s = &staff_text[d->id - 1]; u16 e = (T - d->t0) >> 1;
    if (e >= 64) { if (d->in) sffShow(d->id - 1, TRUE); d->id = 0; return; }
    s16 r = d->in ? 63 - e : e, h = r >> 1; if (!((T - d->t0) & 1)) d->ang += d->da;
    u16 n = 0; for (u16 y = 0; y < s->sh; y += 4) n += min(4, s->sh - y) * s->sw;
    for (u16 q = 0; q < 4; q++) {                // une silhouette differente passe en tete a chaque image : au-dela de 320 points par ligne le VDP n'affiche plus les suivantes
        u16 p = (q + T) & 3; s16 x = 0, y = 0;
        if (d->fn == 0) pol(&x, &y, d->ang + p * 64, r >> 2);
        else if (d->fn == 1) { if (p & 1) y = p == 1 ? r : -r; else pol(&x, &y, p ? 224 : 96, h); }
        else x = p == 0 ? h : p == 1 ? r : p == 2 ? -h : -r;
        x = s->sx + (x >> 1); y = s->sy + (mul16(y, 143) >> 8); u16 t = T_SIL + k * N_SIL + p * n;
        for (u16 v = 0; v < s->sh; v += 4) for (u16 u = 0; u < s->sw; u += 4) { u16 w = min(4, s->sw - u), g = min(4, s->sh - v); eSpr(x + u * 8, y + v * 8, SZ(w, g), 0x8000 | TA(3, t)); t += w * g; }
    }
}
static void sffBack(u16 n) { VDP_clearPlane(BG_A, TRUE); VDP_loadTileData(n ? sff2_tiles : sff1_tiles, T_SBG, n ? N_SFF2 : N_SFF1, DMA); tMap(n ? sff2_map : sff1_map, T_SBG, 0, 28); memcpy(ePal, n ? sff2_pal : sff1_pal, 64); memcpy(ePal + 32, staff_pal, 32); ePal[0] = 0; ePal[63] = E_WHITE; }
static void staffroll(void) {
    static const struct { u8 bar, k, id, fn, in; s8 da; u8 d; } E[16] = {{0, 0, 0, 0, 1, 8, 0}, {1, 0, 0, 1, 0, 8, 0}, {1, 1, 1, 2, 1, 8, 130}, {2, 0, 2, 2, 1, 8, 0}, {3, 0, 1, 1, 0, -8, 0}, {3, 1, 2, 1, 0, -8, 0}, {4, 0, 3, 2, 1, 8, 0}, {5, 0, 4, 1, 1, 8, 0}, {6, 0, 4, 2, 0, 8, 0}, {6, 1, 7, 2, 1, 8, 130}, {7, 0, 7, 0, 0, 8, 0}, {7, 1, 8, 0, 1, 8, 130}, {8, 1, 8, 1, 0, 8, 0}, {8, 0, 5, 1, 1, 8, 130}, {9, 1, 3, 2, 0, 8, 0}, {9, 0, 5, 2, 0, 8, 0}};      // d : le nouveau texte se forme quand l'ancien a disparu
    XGM2_stop(); endScreen(FALSE); noSprites(); memset(ds, 0, sizeof ds); eFast = 0; dbg[7] = 0xE000;
    VDP_loadTileData(staff_tiles, T_STX, N_STX, DMA); sffBack(0); lastV = vtimer;
    mPlay(mus_staff); joyOld = joy; const u16 t0 = vtimer; eFade(FALSE, E_BLACK, 10); u16 i = 0; bool deux = FALSE, vingt = FALSE;
    while (TRUE) {
        u16 T = vtimer - t0; if (T >= staff_bars[10] || (joy & ~joyOld & BUTTON_START)) break;
        if (vingt == FALSE && T >= staff_bars[9] + 132) { vingt = TRUE; dissStart(0, 6, 2, 1, 8, T); }      // le dernier texte arrive quand les deux precedents sont partis : deux places de silhouettes
        if (!deux && T >= staff_bars[3] + 140) { deux = TRUE; eFade(TRUE, E_BLACK, 4); sffBack(1); eFade(FALSE, E_BLACK, 4); }
        while (i < 16 && T >= staff_bars[E[i].bar] + E[i].d) { dissStart(E[i].k, E[i].id, E[i].fn, E[i].in, E[i].da, T); i++; }
        sp = vdpSpriteCache; spi = 0; dissDraw(0, T); dissDraw(1, T); tSprites(); dbg[4] = T; dbg[6] = i; endFrame();
    }
    eFade(TRUE, E_BLACK, 4); joyOld = joy;
}

// ------------------------------------------------------------------ bilan : memes statistiques et meme calcul que TH04 (bareme et plafond selon le rang, les vies et les bombes choisies)
static u32 skill, slowF;                        // slowF : images perdues pendant le jeu seulement
static u32 share(u16 total, u16 part) { return total == part ? (total ? 1000000 : 0) : total ? min(1000000 / total * part, 1000000) : 0; }
#define V_X 15
static void frac(u32 v, const char* unit, u16 y) { char s[20]; sprintf(s, "%3d.%02d%s", (u16)(v / 10000), (u16)(v / 100 % 100), unit); eText(BG_A, s, 3, V_X, y); }
static void verdictNum(u32 v, u16 n, u16 x, u16 y) { char s[12]; uintToStr(v, s, n); eText(BG_A, s, 3, x, y); }
static s32 skillCalc(bool lost, bool bad) {
    const bool ex = startStage == EXTRA; const u16 std = ex ? 12000 : 44000; u32 v;
    skill = v = lost || bad || (!ex && startStage) ? share(std, min(res.std, std)) : 1000000; frac(v, "%", 11);
    v = share(res.gone, res.killed); skill += v; frac(v, "%", 12);
    v = share(res.spawned, res.got); skill += v; frac(v, "%", 13); const u32 it = v;
    v = share(res.pts, res.ptsMax); skill += v; frac(v, "%", 14);
    static const s16 fl[6] = {2500, 2000, 1500, 1000, 500, 0}; const u16 li = ex ? 3 : optLives, bo2 = ex ? 2 : optBombs;
    s32 f = fl[li - 1] + (bo2 == 0 ? 2500 : bo2 == 1 ? 1500 : 0) + (optSlow ? 0 : 2000) + (s32)graze * 2 + random() % (u16)((1000000 - it) / 100 + 1); f = min(f, 10000) * 100; skill += f; frac(f, "%", 15);
    v = share(min(res.frames / 10, 65535), min(slowF / 10, 65535)); frac(v, "%", 16);
    s32 k = (s32)(skill - v) / 5, cap = 1000000; const u16 dix = score / 10000000;
    if (score >= 90000000) k += 600000; else { k += (u16)(score / 1000000 % 10) * 10000L; if (dix > 3) k += (dix - 3) * 100000L; }
    if (ex) { k += 450000; cap = 1500000; } else if (optRank == R_EASY) { k -= 50000; cap = 800000; } else if (optRank == R_HARD) { k += 150000; cap = 1200000; } else if (optRank == R_LUNATIC) { k += 300000; cap = 1400000; }
    static const s16 lv[6] = {50, 25, 0, 0, 0, 0}, lc[6] = {100, 50, 0, -25, -50, -75}, bv[3] = {50, 20, 0}, bc[3] = {100, 50, 0};      // milliers : vies puis bombes de depart
    k += (lv[li - 1] + bv[min(bo2, 2)]) * 1000L; cap += (lc[li - 1] + bc[min(bo2, 2)]) * 1000L;
    if (optSlow) k -= 100000;
    k -= res.miss >= 15 ? 300000 : res.miss * 20000L; k -= res.bombs >= 30 ? 90000 : res.bombs * 3000L;
    if (lost) k = ex ? k - 200000 : k / 2; if (bad) cap -= 100000;
    return clamp(k, 0, cap);
}
static void verdict(bool lost, bool bad) {
    endScreen(FALSE); noSprites(); VDP_loadTileData(ude_tiles, T_PIC, N_UDE, DMA); tMap(ude_map, T_PIC, 0, 28); castFont(); jReset(T_PIC + N_UDE, 0); dbg[7] = 0xE100;
    memcpy(ePal, ude_pal, 64); ePal[0] = 0; ePal[32 + 1] = ePal[48 + 1] = 0; ePal[32 + 15] = 0x0ECA; ePal[63] = E_WHITE;
    eMid(tx(V_TITLE), 3, 1, 22, 4); for (u16 i = 0; i < 10; i++) eText(BG_A, tx(V_L0 + i), 2, 1, 7 + i);
    eText(BG_A, rankName[recRank()], 3, V_X, 7); verdictNum(score, 8, V_X, 8); verdictNum(res.miss, 3, V_X + 1, 9); verdictNum(res.bombs, 3, V_X + 1, 10);
    const s32 k = skillCalc(lost, bad); skill = k; eText(BG_A, tx(V_SKILL), 2, 1, 19); const bool flou = res.frames / 2 <= slowF; if (flou) eText(BG_A, "??????", 3, V_X, 19); else frac(k, "", 19);
    lastV = vtimer; joyOld = joy = 0xFFFF; eFade(FALSE, E_BLACK, 4); eWait(64);
    eText(BG_A, tx(flou ? V_UNDEF : U_0 + (!k ? 25 : k < 1050000 ? 24 - k / 50000 : k < 1200000 ? 3 : k < 1350000 ? 2 : k < 1500000 ? 1 : 0)), 3, 1, 22);
    dbg[7] = 0xE101; do endFrame(); while (!(joy & ~joyOld & (BTN_OK | BTN_BOMB))); eFade(TRUE, E_BLACK, 1); joyOld = joy;
}
// ------------------------------------------------------------------ image de felicitations : trois palettes, une tuile par case
static void congrat(void) {
    const u16 n = chr * 5 + recRank(); const u16* m = (lang == JP ? cong_mapj : cong_map) + mulu(n, 1120); static u16 att[40];
    endScreen(FALSE); noSprites(); dbg[7] = 0xE200; u16 t = T_PIC;
    for (u16 r = 0; r < 28; r++) {
        u32* d = ePix; for (u16 x = 0; x < 40; x++, m++) { memcpy(d, cong_tiles + ((u32)(*m & 0x1FFF) << 3), 32); d += 8; att[x] = (*m & 0xE000) | (t + x); }
        DMA_doDma(DMA_VRAM, ePix, t * 32, 640, 2); DMA_doDma(DMA_VRAM, att, VR_B + r * 128, 40, 2); t += 40;
    }
    memcpy(ePal, cong_pal + n * 48, 96); lastV = vtimer; joyOld = joy = 0xFFFF; eFade(FALSE, E_BLACK, 1); dbg[7] = 0xE201;
    do endFrame(); while (!(joy & ~joyOld & (BTN_OK | BTN_BOMB))); eFade(TRUE, E_BLACK, 4); joyOld = joy;
}
