// Dialogues de TH04 (dialog.cpp, shared.cpp) : deux boites, le boss en haut a gauche et le joueur en bas a droite, ouvertes en trois trames ; texte progressif, celui de
// l'autre reste affiche ; eclair blanc a l'arrivee du boss. Rangees de l'ecran : boss 13-17, joueur 21-25. Inclus par main.c.
#define DLG_W 24                                // largeur des boites ; le texte occupe 19 colonnes a cote du visage
#define JD_W 18                                 // japonais : 18 signes par ligne, trois lignes de 12 pixels ; deux lignes voisines partagent la rangee du milieu
#define JD_T(b) (SLOT_T(0) + (b) * JD_W * 6)    // 108 tuiles par boite, a la place des boulettes orientees, absentes pendant un dialogue
#define NOFACE 255
static const char* dlgS[2]; static u16 dlgN[2], dlgBox; static u8 dlgF[2], dlgShow; volatile u16 dlgFin;      // par boite : texte, signes montres, visage ; dlgShow : boss apparu ; dlgFin : replique complete (essais)
static void dlgFrame(void) {                    // une image du dialogue
    map_clear(MAPROW0);
    if (dlgBox) for (u16 b = 0; b < 2; b++) {
        u16* m = MAPROW0 + (b ? 14 : 22) * 32 + (b ? 1 : 3); for (u16 y = 0; y < 5; y++) for (u16 x = 0; x < DLG_W; x++) m[y * 32 + x] = dlgBox;
        const char* s = dlgS[b]; if (!s) continue; if (!b) m += 5;
        if (lang == JP) { u16 t = 0x8000 | JD_T(b); for (u16 x = 0; x < JD_W; x++, m++, t += 3) { m[0] = t; m[32] = t + 1; m[64] = t + 2; m[96] = t + JD_W * 3; m[128] = t + JD_W * 3 + 1; } continue; }
        u16* l = m; for (u16 n = dlgN[b]; n; s++) { if (*s == '\n') { l += 32; m = l; continue; } const u16 g = *s < 9 ? 0x8000 | ovTile(ovN + *s - 1) : fontT[*s - 32]; if (g) *m = g; m++; n--; }      // 1 a 8 : coeur, goutte...
    }
    sp = spBuf; spi = 0; for (u16 b = 0; b < 2; b++) if (dlgF[b] != NOFACE) { const u16 t = 0x8000 | TA(b ? 2 : 1, T_ENEMY + b * 64); for (u16 i = 0; i < 4; i++) spr((b ? 160 : 0) + (i & 1) * 32, (b ? 80 : 144) + (i >> 1) * 32, SZ(4, 4), t + i * 16); }
    dynTiles(); playerSpr(); if (dlgShow && bo.kind) drawBig();
    hud(); flush(FALSE); endFrame();
}
static void dlgFlash(void) {                    // palette_white_out puis palette_white_in : 17 pas chacun, le boss apparait dans le blanc
    dlgS[0] = dlgS[1] = NULL; for (u16 i = 1; i <= 16; i++) { setTone(i >> 1); dlgFrame(); }
    dlgShow = 1; for (u16 i = 17; i--;) { setTone(i >> 1); dlgFrame(); }
}
static bool dialog(const Page* p, const u8* mus) {     // vrai si la musique du boss a demarre pendant le dialogue ; un appui (tir, bombe, Start) par replique ; touche tenue = texte rapide ; B maintenu = defilement rapide
    static const u32 mesh[3][8] = {
        {0x10001000, 0x01000100, 0x00100010, 0x00010001, 0x10001000, 0x01000100, 0x00100010, 0x00010001},
        {0x11001100, 0x01100110, 0x00110011, 0x10011001, 0x11001100, 0x01100110, 0x00110011, 0x10011001},
        {0x11101110, 0x01110111, 0x10111011, 0x11011101, 0x11101110, 0x01110111, 0x10111011, 0x11011101}};
    const bool jp = lang == JP; bool music = FALSE; if (p->side == 0xFF) return FALSE;
    picOff(); memset(en, 0, sizeof en); memset(shots, 0, sizeof shots); nShots = 0; wipe(0);
    dlgS[0] = dlgS[1] = NULL; dlgF[0] = dlgF[1] = NOFACE; dlgBox = 0; dlgFin = 0; dlgShow = 1; for (const Page* q = p; q->side != 0xFF; q++) if (q->side & 0x20) dlgShow = 0;
    hard(); setTone(0); dlgFrame(); if (!jp) ovPlain(TRUE);
    dlgBox = ovFade; for (u16 i = 0; i < 3; i++) { ovPut(mesh[i], ovFade, 1); for (u16 k = 0; k < 12; k++) dlgFrame(); }
    dlgBox = 0x8000 | 1;                        // cadre noir plein, choisi pour la lecture ; l'original s'arrete a la troisieme trame
    for (; p->side != 0xFF; p++) {
        const u16 b = p->side & 1; const char* s = p->s;
        if (p->side & 0x20) dlgFlash();
        if ((p->side & 0x40) && mus) { mPlay(mus); music = TRUE; }
        if (p->face != dlgF[b]) { dlgF[b] = p->face; if (p->face != NOFACE) DMA_queueDma(DMA_VRAM, (void*)((b ? st0->bossFace : face_tiles + mulu(chr * NFACE, 512)) + mulu(p->face, 512)), (T_ENEMY + b * 64) * 32, 1024, 2); }
        while (*s) {                            // une replique plus longue que la boite continue a l'appui suivant
            dlgN[b] = 0; dlgS[b] = s; u16 x = 0, y = 0, t = 0, w = 0;
            if (jp) { memset(jc, 0, sizeof jc); memset(jCol, 15, sizeof jCol); memset(ePix, 0x11, JD_W * 6 * 32); DMA_queueDma(DMA_VRAM, ePix, JD_T(b) * 32, JD_W * 6 * 16, 2); }
            dlgFrame();
            while (TRUE) {
                const bool fin = !*s || y == (jp ? 3 : 5);      // un signe par image (japonais : un toutes les deux), quatre fois plus vite touche tenue
                for (u16 k = fin ? 0 : jp ? (joy ? 2 : t & 1) : joy ? 4 : 1, q = 0; k--; q++) {
                    if (jp) { jc[y][x] = J_CODE(s) + 1; u32* d = ePix + q * 24; jDraw(d, y >> 1, x, 1, 0x11111111); DMA_queueDma(DMA_VRAM, d, (JD_T(b) + (y >> 1) * JD_W * 3 + x * 3) * 32, 48, 2); s++; }
                    s++; x++; dlgN[b]++; if (*s == '\n') { s++; x = 0; if (++y == (jp ? 3 : 5)) break; } if (!*s) break;
                }
                dlgFin = fin; dlgFrame(); t++;
                if (fin && ((joy & ~joyOld & (BTN_SHOT | BUTTON_START | BTN_BOMB)) || ((joy & BTN_SLOW) && ++w > 10))) break;
            }
            dlgFin = 0;
        }
    }
    const u8 shk = p->face; dlgBox = 0; dlgF[0] = dlgF[1] = NOFACE; dlgFrame(); if (!jp) ovPlain(FALSE);
    if (shk) { for (u16 i = 0; i <= shk; i++) { dlgQuake = i & 1 ? 2 : -2; dlgFrame(); } dlgQuake = 0; dlgFrame(); }      // avant la mauvaise fin de Reimu : l'ecran tremble
    if (jp) slotReset(); enemyTiles(); joyOld = joy; return music;
}
