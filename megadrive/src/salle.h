// Salle de musique, comme celle de TH04 (th02/op/m_music.cpp) : les vingt-deux titres, le commentaire de ZUN, et seize polygones qui tournent en tombant et laissent voir
// un ciel etoile cache dans l'image. Donnees : gen/menu_titre.py (images), gen/menu_textes.py (textes). Trace des polygones repris de MDT5. Inclus par menu.h, avant menu_titre.h.
// Echelle 1/2 du PC-98 (640x400 -> 320x200, centre) ; plan A : textes et image ; plan B : le ciel.
#define SM_FAST __attribute__((optimize("O3"), noinline))
#define N_EDGE  320                             // cases traversees par un bord ; deux jeux
#define SM_NP   16
enum { T_SKY = T_PIC, T_SIM = T_SKY + N_SMSKY, T_EDG = T_SIM + N_SMPIC, T_LST = T_EDG + 2 * N_EDGE, T_SM2 = 0xD000 / 32, T_SM2E = 0xE000 / 32 };      // textes : tuiles non vides seulement, a la suite, puis entre les deux plans
// ------------------------------------------------------------------ tampons du jeu, libres ici ; remis a zero en partant
#define smExp   ((u32*)slotMap)                 // 256 mots longs : un octet -> huit pixels
#define smBit   ((u8*)fog)                      // un bit par pixel, une ligne sur deux : 28 rangees de 4 lignes de 40 octets
#define smSpan  ((s16*)young)                   // bords gauche et droit de chaque ligne
#define smCm    ((u16*)young + 224)             // carte du commentaire : 20 rangees de 20 cases
#define smMap   ((u16*)yg)
#define smFl    ((u8*)en)                       // etat des cases : 1 = touchee, 0x80 = pleine
#define smLi    ((u16*)young + 624)             // carte des 24 lignes de la liste
_Static_assert(sizeof slotMap >= 1024 && sizeof fog >= 28 * 160 && sizeof bullets >= 120 * 32 && sizeof young >= 448 + 800 + 960 && sizeof yg >= 2240 && sizeof en >= 1120 && sizeof ePix >= 160 * 32, "tampons de la salle de musique");
// ------------------------------------------------------------------ polygones : tache de fond, preemptee a chaque balayage
typedef struct { s16 x, y; s8 vx, vy, va; u8 a; } SmPoly;
static SmPoly smP[SM_NP]; static u16 smSeed, smAcc; static u32 smLast;
static volatile u16 smUpN[3], smUpT[3]; static volatile u8 smFlip; static u16 smFlips;
static u16 smRnd(void) { smSeed = smSeed & 1 ? (smSeed >> 1) ^ 0xB400 : smSeed >> 1; return smSeed; }
static void smInit(SmPoly* p, s16 y, s16 vx) { u16 r = smRnd() & 0x3FF; if (r >= 640) r -= 512; p->x = r; p->y = y; p->vx = vx ? vx : 1; smRnd(); p->vy = 2 + (smRnd() & 3); p->a = smRnd(); smRnd(); p->va = 4 - (smRnd() & 7); if (!p->va) p->va = 4; }
static void smMove(void) {                      // 56,42 pas par seconde, quel que soit le temps de calcul
    u32 t = vtimer; u16 d = t - smLast; smLast = t; if (d > 8) d = 8; smAcc += d * (IS_PAL_SYSTEM ? 289 : 241);
    for (; smAcc >= 256; smAcc -= 256) for (u16 i = 0; i < SM_NP; i++) {
        SmPoly* p = &smP[i]; p->x += p->vx; p->y += p->vy; p->a += p->va; if (p->x <= 0 || p->x >= 639) p->vx = -p->vx;
        if (p->y >= 500) smInit(p, -100, 8 - (s16)(smRnd() & 15));
    }
}
extern void smEdges(const s16* v, u16 n, s16* span); extern void smBands(const s16* span, u8* flags, u8* bits, s16 y0, s16 y1, const s16* ext);
typedef struct { const u8* f; u16* m; const u16* sk; const u8* b; u32* out; const u32 *exp, *sky; u16 at, room, tile, col; } SmCut; extern u16 smCut(SmCut* c); extern const u8* smFlg;
_Static_assert(T_SKY == 16, "SM_TSKY dans salle.s"); extern void smClear(void* p, u16 n);      // salle.s
static SM_FAST void smDraw(u16 i) {
    static const u8 A[4][6] = {{0, 85, 170}, {0, 64, 128, 192}, {0, 51, 102, 153, 204}, {0, 42, 85, 128, 170, 213}};
    const SmPoly* p = &smP[i]; u16 n = (i >> 2) + 3; const u8* ang = A[n - 3]; s16 r = ((i & 3) << 4) + 64, v[14], *w = v, ext[4] = {999, 0, -999, 0}, cx = p->x >> 1, cy = (p->y >> 2) + 6, y0 = 999, y1 = -999;
    if (cy - 28 >= 112 || cy + 28 < 0) return;
    for (u16 k = n; k; k--) {
        const s16* t = sin_tab + (u8)(*ang++ + p->a); s16 x = cx + (s16)(mul16(t[64], r) >> 9), y = cy + (s16)(mul16(t[0], r) >> 10); *w++ = x; *w++ = y;
        if (y < y0) y0 = y; if (y > y1) y1 = y; if (x < ext[0]) { ext[0] = x; ext[1] = y; } if (x > ext[2]) { ext[2] = x; ext[3] = y; }
    }
    w[0] = v[0]; w[1] = v[1]; if (y0 < 0) y0 = 0; if (y1 > 112) y1 = 112; if (y0 >= y1 || ext[0] > 319 || ext[2] < 0) return;
    smEdges(v, n, smSpan); s16* s = smSpan + (y0 << 1); u16 h = y1 - y0;
    if (ext[0] < 0) { s16* q = s; for (u16 c = h; c; c--, q += 2) if (*q < 0) *q = 0; ext[0] = 0; } if (ext[2] > 319) { s16* q = s + 1; for (u16 c = h; c; c--, q += 2) if (*q > 319) *q = 319; ext[2] = 319; }
    smBands(smSpan, smFl + mulu(y0 >> 2, 40), smBit + mulu(y0, 40), y0, y1, ext);
}
static u16 smHalf, smFill, smEdgeN, smSet;
static const u8 smCap[3] = {80, 80, 120}; static u32* smBuf(u16 k) { return k == 2 ? (u32*)bullets : ePix + (k ? 640 : 0); }      // trois tampons : l'envoi se fait pendant le calcul suivant
static void smPush(void) { if (!smFill) return; smUpT[smHalf] = T_EDG + (smSet ? N_EDGE : 0) + smEdgeN - smFill; smUpN[smHalf] = smFill; smHalf = smHalf == 2 ? 0 : smHalf + 1; smFill = 0; }
static void smCells(void) {                     // cases vides, pleines (tuile du ciel) ou de bord (tuile du ciel decoupee)
    SmCut c = {smFl, smMap, sm_skymap, smBit, NULL, smExp, sm_sky, 0, 0, T_EDG + (smSet ? N_EDGE : 0), 40}; u16 more; smFlg = smFl; smEdgeN = 0;
    do {
        u16 cap = smCap[smHalf]; if (cap > N_EDGE - smEdgeN) cap = N_EDGE - smEdgeN; if (!cap) break; while (smUpN[smHalf]); c.out = smBuf(smHalf); c.room = cap; more = smCut(&c); smFill = cap - c.room; smEdgeN += smFill; smPush();
    } while (more);
    if (smEdgeN > dbg[1]) dbg[1] = smEdgeN; smSet ^= 1;
}
static void smTask(void) {
    while (TRUE) { smClear(smBit, 112); smClear(smFl, 28); smMove(); for (u16 i = 0; i < SM_NP; i++) smDraw(i); while (smFlip); smCells(); smFlip = 1; }
}
// ------------------------------------------------------------------ textes : une ligne de 160 pixels, puis ses tuiles non vides
static u8 smL[8][22]; static u16 smT;           // prochaine tuile de texte
static u16 smCh(u16 x, u16 c, bool put) {       // c : signe de sm_font, ou 0x8000 | signe de jp8 ; rend l'abscisse suivante
    const u8* q; u16 w; if (c & 0x8000) { q = jp8[c & 0x1FFF]; w = 8; if (!(*(u32*)q | *(u32*)(q + 4))) return x + 4; } else { if (!c) return x + 3; q = sm_font[c].b; w = sm_font[c].w + 1; }
    if (put && x < 160) for (u16 y = 0; y < 8; y++) { u16 v = (u16)(q[y] << 8) >> (x & 7); u8* d = &smL[y][x >> 3]; d[0] |= v >> 8; d[1] |= v; }
    return x + w;
}
static u16 smStr(u16 x, const char* s, bool jp, bool put) {      // jusqu'a la fin de la ligne ; jp : signes de jp8, sinon lettres accentuees de sm_font
    while (*s && *s != '\n') { if (jp && (*(const u8*)s & 0x80)) { x = smCh(x, 0x8000 | J_CODE(s), put); s += 2; } else x = smCh(x, *(const u8*)s++ - 32, put); } return x;
}
static void smMid(const char* s, bool jp, u16 a) { u16 w = smStr(0, s, jp, FALSE), l = 160 - a; smStr(w < l ? a + ((l - w) >> 1) : a, s, jp, TRUE); }      // centre entre a et 160
static u16 smPicT(u16 x, u16 y) { u16 k = sm_picmap[y * 40 + x]; return k ? T_SIM + k : 0; }
static void smTiles(u16* m, u16 pal, u16 x, u16 y) {      // la ligne preparee -> 20 cases de carte, melangees avec l'image de fond
    for (u16 i = 0; i < 20; i++) {
        u32 d[8], v = 0; for (u16 k = 0; k < 8; k++) v |= d[k] = jBits(smL[k][i]); u16 b = smPicT(x + i, y); if (!v || smT >= T_SM2E) { m[i] = b; continue; }
        if (b) { *(vu32*)VDP_CTRL_PORT = VDP_READ_VRAM_ADDR((u32)b << 5); for (u16 k = 0; k < 8; k++) d[k] |= *(vu32*)VDP_DATA_PORT & ~d[k]; }
        VDP_loadTileData(d, smT, 1, CPU); m[i] = TA(pal, smT); if (++smT == VR_A / 32) smT = T_SM2;
    }
    memset(smL, 0, sizeof smL);
}
static void smPut(const u16* m, u16 x, u16 y, u16 h) { VDP_setTileMapDataRect(BG_A, m, x, y, 20, h, 20, CPU); }
static void smList(u16 i, bool on) { u16* m = smLi + i * 20; for (u16 k = 0; k < 20; k++) if ((m[k] & 0x7FF) >= T_LST) m[k] = (m[k] & 0x9FFF) | (on ? 0x2000 : 0); smPut(m, 0, 2 + i, 1); }      // le titre vise par le curseur est blanc
static const char* smRow(const char* s, u16 r, u16 i) {      // rangee r du commentaire : 0 titre d'origine, 2 et la suite ; rend la suite du texte
    if (!r) { char b[8] = "No."; u16 k = 3, n = i + 1; if (n > 9) b[k++] = '0' + n / 10; b[k++] = '0' + n % 10; b[k] = 0; smMid(mus_tete[i], TRUE, smStr(0, b, FALSE, TRUE) + 3); }
    else if (r > 1 && *s) { if (r == 2) smMid(s, lang == JP, 0); else smStr(0, s, lang == JP, TRUE); while (*s && *s != '\n') s++; if (*s) s++; }
    smTiles(smCm + r * 20, 2, 20, 6 + r); return s;
}
// ------------------------------------------------------------------ image : la tache de fond occupe tout le temps libre, le reste suit le balayage
static u16 smNext;
static void smFrame(void) {
    noSprites(); u16 n = 0, z[3], nz = 0, next = smNext;
    while (smUpN[next] && n + smUpN[next] <= 160) { u16 k = next; DMA_queueDma(DMA_VRAM, smBuf(k), smUpT[k] * 32, smUpN[k] * 16, 2); n += smUpN[k]; z[nz++] = k; next = k == 2 ? 0 : k + 1; if (nz == 3) break; }
    smNext = next; bool flip = smFlip && n <= 60 && !(smUpN[next] && nz < 3); if (flip) for (u16 r = 0; r < 28; r++) DMA_queueDma(DMA_VRAM, smMap + r * 40, VR_B + r * 128, 40, 2);
    TSK_userYield();                            // rend la main au debut du balayage suivant ; tout est deja en file, l'envoi tient dans le balayage
    Z80_enableBusProtection(); waitSubTick(10); u16 q = DMA_getQueueSize(); if (q) { u8 inc = VDP_getAutoInc(); flushQueue(q); DMA_clearQueue(); VDP_setAutoInc(inc); } Z80_disableBusProtection();
    SYS_doVBlankProcessEx(IMMEDIATELY); while (nz) smUpN[z[--nz]] = 0; if (flip) { smFlip = 0; dbg[3] = ++smFlips; } lastV = vtimer; frame++; t0 = now(); joyOld = joy; joy = JOY_readJoypad(JOY_1);
}
static void smFade(bool out) { for (u16 k = 0; k <= 8; k++) { eTone(out ? k : 8 - k, E_BLACK); smFrame(); smFrame(); } }
static void musicRoom(void) {                   // la musique en cours continue a l'entree, et celle qu'on a choisie a la sortie
    static const u8* const M[22] = {mus_title, mus_stage, mus_stage1b, mus_orange, mus_stage2, mus_kurumi, mus_stage3, mus_elly, mus_stage4, mus_reimu, mus_marisa, mus_stage5, mus_yuuka5, mus_stage6, mus_yuuka6, mus_stage7, mus_mugetsu, mus_gengetsu, mus_end1, mus_end2, mus_staff, mus_name};
    static u16 on;                              // dernier morceau choisi : garde d'une visite a l'autre
    u16 cur = on, comK = 0, comT = 0; const char* com = mus_com[lang][on];
    eFade(TRUE, E_BLACK, 1); endScreen(FALSE); noSprites(); dbg[7] = 0xA300; dbg[1] = 0; dbg[6] = on;
    for (u16 i = 0; i < 256; i++) smExp[i] = jBits(i);
    VDP_loadTileData(sm_sky, T_SKY, N_SMSKY, DMA); VDP_loadTileData(sm_pic, T_SIM, N_SMPIC, DMA); DMA_waitCompletion();
    for (u16 y = 0; y < 28; y++) for (u16 x = 0; x < 40; x++) VDP_setTileMapXY(BG_A, smPicT(x, y), x, y);
    for (u16 i = 0; i < 64; i++) ePal[i] = sm_pal[i & 15]; ePal[15] = sm_cols[1]; ePal[16 + 15] = sm_cols[0]; ePal[32 + 15] = sm_cols[2]; memset(smL, 0, sizeof smL); smT = T_LST;
    for (u16 i = 0; i < 24; i++) { if (i != 22) smStr(1, i == 23 ? "Quit" : mus_nom[lang == JP][i], lang == JP && i != 23, TRUE); smTiles(smLi + i * 20, 0, 0, 2 + i); smList(i, i == cur); }
    const u16 t1 = smT; for (u16 r = 0; r < 20; r++) com = smRow(com, r, on); smPut(smCm, 20, 6, 20); dbg[8] = smT;
    if (!smSeed) { smSeed = random() | 1; for (u16 i = 0; i < SM_NP; i++) smInit(&smP[i], (smRnd() & 255) + (smRnd() & 127), 4 - (s16)(smRnd() & 7)); }      // les polygones reprennent ou ils en etaient
    smNext = smAcc = smHalf = smFill = smSet = smFlips = 0; smUpN[0] = smUpN[1] = smUpN[2] = smFlip = 0; smLast = vtimer;
    TSK_userSet(smTask); while (smFlips < 2) smFrame(); smFade(FALSE); joyOld = joy;
    while (TRUE) {
        if (comK == 1) {                        // l'ancien commentaire disparait d'un coup ; le nouveau se prepare, une ligne par image
            if (!comT) { for (u16 r = 0; r < 20; r++) for (u16 x = 0; x < 20; x++) smCm[r * 20 + x] = smPicT(20 + x, 6 + r); smPut(smCm, 20, 6, 20); smT = t1; com = mus_com[lang][on]; }
            else { com = smRow(com, comT - 1, on); if (comT == 20 || (comT > 3 && !*com)) { comK = 2; comT = 0; smFrame(); continue; } }
            comT++;
        } else if (comK == 2) {                 // puis il apparait en huit images, et la musique part
            static const u16 F[4] = {0x0826, 0x0A48, 0x0C8A, 0x0EAC};
            if (comT == 8) { ePal[32 + 15] = sm_cols[2]; comK = 0; mForce(M[on]); dbg[8] = smT; } else if (!(comT & 1)) ePal[32 + 15] = F[comT >> 1];
            eTone(0, E_BLACK); if (!comT++) smPut(smCm, 20, 6, 20);
        }
        smFrame(); if (comK) continue; u16 pr = joy & ~joyOld, o = cur;
        if (pr & BUTTON_UP) cur = cur == 23 ? 21 : cur ? cur - 1 : 23; else if (pr & BUTTON_DOWN) cur = cur == 21 ? 23 : cur == 23 ? 0 : cur + 1;
        if (o != cur) { smList(o, FALSE); smList(cur, TRUE); }
        if (pr & BTN_OK) { if (cur == 23) break; on = cur; dbg[6] = on; comK = 1; comT = 0; XGM2_fadeOutAndStop(16); }
        if (pr & BTN_NO) break;
    }
    smFade(TRUE); eOff = TRUE; TSK_stop(); smUpN[0] = smUpN[1] = smUpN[2] = smFlip = 0;
    memset(fog, 0, sizeof fog); memset(bullets, 0, sizeof bullets); memset(young, 0, sizeof young); memset(yg, 0, sizeof yg); memset(en, 0, sizeof en); memset(slotMap, 0, sizeof slotMap); memset(ePix, 0, sizeof ePix);
}
