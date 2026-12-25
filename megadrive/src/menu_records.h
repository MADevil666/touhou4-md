// Records de TH04 : 10 places par personnage et par rang (quatre rangs et Extra), gardees en SRAM ; consultation et saisie du nom. Repris de MDT5 (record.h, regist.h). Inclus par menu.h. Donnees : gen/menu_records.py.
#define PLACES 10
#define NAMELEN 8
#define ST_ALL 9                                // "All" : jeu termine
#define NRANK 5                                 // Easy, Normal, Hard, Lunatic, Extra
typedef struct { char name[NAMELEN]; u32 score; u8 stage; } Place;
static Place hi[NRANK][2][PLACES]; u8 cleared[NRANK][2];      // cleared : bit 0 = tir A, bit 1 = tir B
#define SAVE_LEN (4 + NRANK * 2 * PLACES * (NAMELEN + 5) + NRANK * 2 + 2)      // signature, places, rangs finis, somme
#define SAVE_COPY 0x800                         // deuxieme exemplaire : une coupure pendant l'ecriture n'en abime qu'un
volatile u16 saveState;                                  // lu par les tests : 1 = relu, 2 = recree
static void sram(u32 off, u8* b, u16 n, bool wr) {     // la ROM depasse 2 Mo et la SRAM recouvre sa fin : Z80 (musique) et interruptions arretes pendant l'acces
    hard(); SYS_disableInts(); bool had = Z80_getAndRequestBus(TRUE);
    if (wr) { SRAM_enable(); for (u16 i = 0; i < n; i++) SRAM_writeByte(off + i, b[i]); } else { SRAM_enableRO(); for (u16 i = 0; i < n; i++) b[i] = SRAM_readByte(off + i); }
    SRAM_disable(); if (!had) Z80_releaseBus(); SYS_enableInts();
}
static u8 saveBuf[SAVE_LEN] __attribute__((aligned(4)));
static u16 saveSum(const u8* b, u16 n) { u16 s = 0x5A17; for (u16 i = 0; i < n - 2; i++) s = ((s << 1) | (s >> 15)) + b[i]; return s; }

static void hiSave(void) {
    u8* b = saveBuf; memcpy(b, "MD41", 4); b += 4;
    for (Place* p = hi[0][0]; p < hi[0][0] + NRANK * 2 * PLACES; p++) { memcpy(b, p->name, NAMELEN); b += NAMELEN; *b++ = p->score >> 24; *b++ = p->score >> 16; *b++ = p->score >> 8; *b++ = p->score; *b++ = p->stage; }
    memcpy(b, cleared, sizeof cleared); b += sizeof cleared; u16 s = saveSum(saveBuf, SAVE_LEN); *b++ = s >> 8; *b = s;
    sram(0, saveBuf, SAVE_LEN, TRUE); sram(SAVE_COPY, saveBuf, SAVE_LEN, TRUE);
}
#define SAVE_LANG 0x1000                         // langue choisie : "LG", numero, complement
static void langSave(void) { u8 b[4] = {'L', 'G', lang, ~lang}; sram(SAVE_LANG, b, 4, TRUE); }
static void langLoad(void) { u8 b[4]; sram(SAVE_LANG, b, 4, FALSE); if (b[0] == 'L' && b[1] == 'G' && b[2] < N_LANG && (b[2] ^ b[3]) == 0xFF) lang = b[2]; }
static bool saveOk(u32 sig, u16 n) { u16 s = saveSum(saveBuf, n); return *(const u32*)saveBuf == sig && saveBuf[n - 2] == (s >> 8) && saveBuf[n - 1] == (s & 255); }
static void hiLoad(void) {
    for (u16 r = 0; r < NRANK; r++) for (u16 c = 0; c < 2; c++) for (u16 i = 0; i < PLACES; i++) { Place* p = &hi[r][c][i]; memcpy(p->name, "........", NAMELEN); p->score = (10 - i) * 100000UL; p->stage = 5 - (i >> 1); }      // table de depart de TH04
    memset(cleared, 0, sizeof cleared);
    for (u16 k = 0; k < 2; k++) {
        sram(k * SAVE_COPY, saveBuf, SAVE_LEN, FALSE); if (!saveOk(0x4D443431, SAVE_LEN)) continue;
        const u8* b = saveBuf + 4; for (Place* p = hi[0][0]; p < hi[0][0] + NRANK * 2 * PLACES; p++) { memcpy(p->name, b, NAMELEN); b += NAMELEN; p->score = ((u32)b[0] << 24) | ((u32)b[1] << 16) | (b[2] << 8) | b[3]; p->stage = b[4]; b += 5; }
        memcpy(cleared, b, sizeof cleared); saveState = 1; if (k) hiSave(); return;
    }
    saveState = 2; hiSave();
}
__attribute__((noinline, optimize("no-tree-loop-distribute-patterns"))) static u16 hiInsert(const char* name, u8 stage) {     // place obtenue, PLACES = aucune ; a egalite, le nouveau passe devant
    Place* t = hi[recRank()][chr]; u16 k = PLACES; while (k && score >= t[k - 1].score) k--;
    if (k == PLACES) return k;
    for (u16 i = PLACES - 1; i > k; i--) t[i] = t[i - 1];
    memcpy(t[k].name, name, NAMELEN); t[k].score = score; t[k].stage = stage; return k;
}

#define T_HI   TILE_USER_INDEX
#define T_HIG  (T_HI + N_HITILES)               // symboles : codes 1 a 7, "End" (8, 9), "All" (10, 11), puis case pleine du curseur
#define T_HIR  (T_HIG + N_HIGLYPHS)             // nom du rang : 128x16, quatre sprites
#define T_HIJ  (T_HIR + 32)
#define AL_X 3
#define AL_Y 19
#define AL_W 17
static const char alphabet[3 * AL_W + 1] = "ABCDEFGHIJKLMNOPQ" "RSTUVWXYZ.-\2\1!?\6\7" "0123456789*+#\4\5_\10";      // meme grille que TH04 ; fleches, espace, End en dernier
static u16 hx(u16 c) { return c * 20; }
static u16 hy(u16 k) { return k ? 8 + k : 7; }
static void hText(const char* s, u16 n, u16 pal, u16 x, u16 y) { for (; n--; s++) VDP_setTileMapXY(BG_A, TA(pal, 0x8000 | ((u8)*s < 32 ? T_HIG + *s - 1 : TILE_FONT_INDEX + *s - 32)), x++, y); }
static void hPlace(u16 r, u16 c, u16 k) {
    const Place* p = &hi[r][c][k]; u16 pal = k ? 2 : 3, x = hx(c), y = hy(k); char n[12];
    hText(p->name, NAMELEN, pal, x, y); uintToStr(p->score, n, 8); u16 l = strlen(n); hText(n + (l > 9 ? l - 9 : 0), min(l, 9), pal, x + 17 - min(l, 9), y);
    if (p->stage == ST_ALL) hText("\12\13", 2, pal, x + 18, y); else { n[0] = '0' + p->stage; hText(n, 1, pal, x + 18, y); }
}
static void hTable(u16 r) {
    VDP_clearPlane(BG_A, TRUE); for (u16 c = 0; c < 2; c++) for (u16 k = 0; k < PLACES; k++) hPlace(r, c, k);
    u32* d = ePix; const u32* s = hi_rank + r * 256; for (u16 q = 0; q < 4; q++) for (u16 x = 0; x < 4; x++) for (u16 y = 0; y < 2; y++, d += 8) memcpy(d, s + (y * 16 + q * 4 + x) * 8, 32);
    DMA_doDma(DMA_VRAM, ePix, T_HIR * 32, 512, 2);
}
static void hDraw(void) { for (u16 q = 0; q < 4; q++) eSpr(184 + q * 32, 204, SZ(4, 2), 0x8000 | TA(2, T_HIR + q * 8)); tSprites(); seUpdate(); endFrame(); }
static void hKey(u16 c, u16 r) { char ch = alphabet[r * AL_W + c]; if (ch == 8) hText("\10\11", 2, 2, AL_X + c * 2, AL_Y + r * 2); else hText(&ch, 1, 2, AL_X + c * 2, AL_Y + r * 2); }
static void enterName(Place* p, u16 k) {       // comme TH04 : la lettre se pose tout de suite, le curseur saute sur "End" apres la huitieme
    u16 c = 0, r = 0, cur = 0, rep = 0; for (u16 i = 0; i < 6; i++) VDP_loadTileData(hi_glyphs + (N_HIGLYPHS - 1) * 8, T_HIJ + i, 1, DMA);
    for (u16 j = 0; j < 3; j++) for (u16 i = 0; i < AL_W; i++) hKey(i, j);
    while (TRUE) {
        u16 pr = joy & ~joyOld, dir = joy & BUTTON_DIR; if (!dir) rep = 0; else if (dir != (joyOld & BUTTON_DIR)) rep = 1; else rep++;
        if (rep == 1 || (rep > 30 && (rep & 1))) {
            if (dir & BUTTON_UP) r = r ? r - 1 : 2; if (dir & BUTTON_DOWN) r = r < 2 ? r + 1 : 0;
            if (dir & BUTTON_LEFT) c = c ? c - 1 : AL_W - 1; if (dir & BUTTON_RIGHT) c = c < AL_W - 1 ? c + 1 : 0;
            seForce(SE_SHOT);
        }
        char ch = alphabet[r * AL_W + c];
        if ((pr & BUTTON_START) || ((pr & BTN_SHOT) && ch == 8)) { seForce(SE_ITEM); return; }
        if ((pr & BTN_NO) || ((pr & BTN_SHOT) && ch == 4)) { p->name[cur] = '.'; if (cur) cur--; hPlace(recRank(), chr, k); seForce(SE_CLANK); }      // efface la case du curseur puis recule
        else if (pr & BTN_SHOT) {
            seForce(SE_ITEM);
            if (ch != 5) { p->name[cur] = ch == '_' ? ' ' : ch; hPlace(recRank(), chr, k); if (cur == NAMELEN - 1) { c = AL_W - 1; r = 2; } }
            if (cur < NAMELEN - 1) cur++;
        }
        sp = vdpSpriteCache; spi = 0; const u16 t = TA(3, T_HIJ); eSpr(AL_X * 8 + c * 16 - 4, AL_Y * 8 + r * 16 - 4, alphabet[r * AL_W + c] == 8 ? SZ(3, 2) : SZ(2, 2), t);      // case de couleur derriere la lettre
        eSpr((hx(chr) + cur) * 8, hy(k) * 8, 0, t); dbg[6] = cur; hDraw();
    }
}
static void regist(bool entry, bool clear, bool bon) {    // entry : fin de partie ; sinon consultation, gauche/droite change de rang. clear : jeu termine ; bon : bonne fin, Extra ou Easy sans continue
    u16 r = recRank(), k = PLACES;
    if (entry) { if (!slowOn) k = hiInsert("........", clear ? ST_ALL : r == 4 ? 1 : stageN + 1); if (clear && bon && (r == 4 || !startStage)) cleared[r][chr] |= 1 << shotType; }
    XGM2_stop(); endScreen(FALSE); fontPlain = TRUE; castFont(); fontPlain = FALSE; seCur = seF = 0; noSprites();
    VDP_loadTileData(hi_tiles, T_HI, N_HITILES, DMA); VDP_loadTileData(hi_glyphs, T_HIG, N_HIGLYPHS, DMA); tMap(hi_map, T_HI, 0, 28);
    memcpy(ePal, hi_pal, 64); ePal[32 + 15] = hi_cols[0]; ePal[48 + 15] = ePal[32 + 14] = hi_cols[1]; ePal[32 + 1] = ePal[48 + 1] = hi_cols[2]; ePal[48 + 2] = 0x0EA4;
    if (k < PLACES || clear) hiSave();                   // deja garde sans nom si la console est eteinte pendant la saisie
    hTable(r); if (entry && slowOn) { const char* s = tx(R_SLOW); castFont(); jReset(T_HIJ, 0); eMid(s, 3, 0, 40, 20); }      // Slow Mode : score non enregistre
    mPlay(mus_name); lastV = vtimer; joyOld = joy = 0xFFFF; eFast = 0; dbg[7] = 0xF000 | k; sp = vdpSpriteCache; spi = 0; hDraw(); eFade(FALSE, E_BLACK, 2);
    if (k < PLACES) { enterName(&hi[r][chr][k], k); hiSave(); }
    else while (TRUE) {
        u16 pr = joy & ~joyOld; if (pr & (BTN_OK | BTN_NO)) break;
        if (!entry && (pr & (BUTTON_LEFT | BUTTON_RIGHT))) { u16 o = r; r = pr & BUTTON_RIGHT ? min(r + 1, NRANK - 1) : r ? r - 1 : 0; if (o != r) { eFade(TRUE, E_BLACK, 1); hTable(r); lastV = vtimer; eFade(FALSE, E_BLACK, 1); } }
        endFrame();
    }
    dbg[7] = 0xF100; if (!entry || clear) XGM2_fadeOutAndStop(30); eFade(TRUE, E_BLACK, 2); if (!entry || clear) musicEnd(); joyOld = joy;      // partie perdue : la musique continue pendant le bilan
}
