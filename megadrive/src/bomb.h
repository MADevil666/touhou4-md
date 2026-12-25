// Bombes de TH04 (bomb_reimu, bomb_marisa) : illustration en plein ecran dans le plan B, avec sa propre table (VR_B2), si bien que le decor du niveau reste intact dessous.
// Ses tuiles prennent la place de celles du decor, chargees puis rendues derriere un ecran uni. 48 images de volet, 128 d'illustration, 50 de retour. Inclus par main.c.
#define T_FX 1344                               // etoile, 4 tuiles : place des boulettes orientees, absentes pendant une bombe ; 1280-1343 = table VR_B2
#define P_CHUNK 116
static const struct { const u32* t; const u16* m; const u32* f; u16 n, nf; } BP[2] = {
    {bomb_tiles0, bomb_map0, bomb_fx0, sizeof bomb_tiles0 / 32, sizeof bomb_fx0 / 32}, {bomb_tiles1, bomb_map1, bomb_fx1, sizeof bomb_tiles1 / 32, sizeof bomb_fx1 / 32}};
#define NBS 48
static struct { s16 x, y, vx, vy; } bStar[NBS];
static void picTone(s16 p) { s16 k = p <= 100 ? 0 : ((p - 100) * 21) >> 8; toneLock = 0; setTone(k > 8 ? 8 : k); toneLock = 1; }     // PaletteTone 100 a 200 -> 0 a 8
static void cover(void) { u32* d = (u32*)(MAPROW0 + 32); const u32 v = 0x000F000F; for (u16 r = 0; r < 28; r++) { for (u16 i = 0; i < 14; i++) *d++ = v; d += 2; } }
static void volet(u16 k) {                      // seize masques : des carres blancs recouvrent peu a peu le decor
    const u32* m = bomb_mask + chr * 448 + k * 28; u16* d = MAPROW0 + 32;
    for (u16 r = 0; r < 28; r++) { u32 v = *m++; for (u16 i = 0; i < 28; i++, d++) { if ((s32)v < 0) *d = 15; v <<= 1; } d += 4; }
}
static void picOff(void) {                      // arret immediat (dialogue, arrivee du boss) : les tuiles du decor reviennent tout de suite
    if (!pic || pic == P_DONE) return;
    hard(); DMA_waitCompletion(); VDP_loadTileData(bgT, T_STAGE, st0->nBg, DMA); if (bbN) VDP_loadTileData(bbT, T_BOSSBG, bbN, DMA);
    pubB = VR_B; *(vu16*)VDP_CTRL_PORT = 0x8400 | (VR_B >> 13); toneLock = 0; setTone(0); pic = P_DONE;
}
static void bombPic(void) {                     // une fois par image, plan A deja efface
    if (pic == P_DONE) { if (!bombT) pic = 0; return; }
    if (!bombT && !pic) return;
    const u16 f = bombT ? BOMB_T - bombT - 1 : BOMB_T;
    if (f < 48) { volet(f < 32 ? f >> 2 : (f >> 1) - 8); return; }
    if (!pic) { pic = P_LOAD; picStep = 0; slotK[0] = slotK[1] = slotK[2] = 0xFF; for (u16 i = 0; i < NDIRK; i++) { ctx.dtab[i] = NULL; ktSet(i); } }
    if (pic == P_LOAD) {
        cover(); u16 o = picStep++ * P_CHUNK, n = BP[chr].n;
        if (o < n) { DMA_queueDma(DMA_VRAM, (void*)(BP[chr].t + o * 8), (T_STAGE + o) * 32, min(n - o, P_CHUNK) * 16, 2); if (o + P_CHUNK < n) return; }
        DMA_queueDma(DMA_VRAM, (void*)BP[chr].m, VR_B2, 1024, 2); DMA_queueDma(DMA_VRAM, (void*)BP[chr].f, T_FX * 32, BP[chr].nf * 16, 2);
        pubB = VR_B2; pic = P_SHOW; tone = 0xFF; picTone(196);
        for (u16 i = 0; i < NBS; i++) {          // Reimu : montent, plus vite vers les bords ; Marisa : filent en biais
            s16 x = random() % SP(384), a = -0x20, v; if (chr == REIMU) { while (x >= SP(128) && x <= SP(256)) x = random() % SP(384); v = (u8)((x <= SP(192) ? SP(130) - x : x - SP(254)) / 9); a = -0x40; } else v = 160 + (rnd() & 127);
            bStar[i].x = x; bStar[i].y = random() % SP(368); vel(&bStar[i].vx, &bStar[i].vy, a, v);
        }
        return;
    }
    if (pic == P_SHOW && f >= BOMB_PULL) { pic = P_BACK; picStep = 0; }
    if (f >= BOMB_PULL) picTone(200 - (f - BOMB_PULL) * 2);
    if (pic == P_BACK) {
        cover(); u16 o = (picStep - 1) * P_CHUNK;
        if (!picStep) { DMA_queueDma(DMA_VRAM, (void*)bgT, T_STAGE * 32, st0->nBg * 16, 2); o = 0; if (bbN) { picStep++; return; } }
        if (o < bbN) DMA_queueDma(DMA_VRAM, (void*)(bbT + o * 8), (T_BOSSBG + o) * 32, min(bbN - o, P_CHUNK) * 16, 2);
        picStep++; if (o + P_CHUNK >= bbN) { pubB = VR_B; pic = P_END; }
        return;
    }
    if (pic == P_END) { if (!bombT) { toneLock = 0; setTone(0); pic = 0; } return; }
    if (f <= 80) picTone(196 - (f - 48) * 3);
    else if (f <= 160 && !(stageT & 3)) {        // cercles qui s'ouvrent autour du centre (Reimu), ou au hasard le long d'une diagonale (Marisa)
        if (chr == REIMU) { s16 dx, dy; u8 a = stageT << 2; for (u16 k = 0; k < 2; k++, a = 0x80 - a) { vel(&dx, &dy, a, SP(128)); circAdd(SP(192) + dx, SP(184) + dy, TRUE, 2); } }
        else { s16 x = (f - 80) * 4 + (f < 120 ? (s16)(random() % ((f - 80) * 8 + 1)) - (f - 64) * 4 : (s16)(random() % ((161 - f) * 8)) - (161 - f) * 4); circAdd(SP(x), SP((161 - f) * 3 + 40), TRUE, 3); }
        se(SE_PULSE);
    }
}
static void bombSprites(void) {                 // derriere les personnages : en fin de liste
    if (pic != P_SHOW) return;
    for (u16 i = 0; i < NBS; i++) {
        s16 x = bStar[i].x += bStar[i].vx, y = bStar[i].y += bStar[i].vy;
        if (x <= SP(-8) || x >= SP(392) || y <= SP(-8) || y >= SP(384)) { if (chr == REIMU) bStar[i].y = SP(384); else if (i & 1) { bStar[i].x = SP(-8); bStar[i].y = random() % SP(368); } else { bStar[i].x = random() % SP(384); bStar[i].y = SP(376); } }
        spr(PX(x) - 8, PX(y) - 8, SZ(2, 2), TA(0, T_FX));
    }
}
