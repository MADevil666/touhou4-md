// Image de chargement, avant chaque niveau et chaque demo (eyecatch_animate() de TH04) : une image par difficulte au centre du terrain noir, tout l'ecran sort du noir,
// puis le niveau se charge. L'original la montrait le temps de lire la disquette ; ici elle reste une seconde. Donnees : gen/oeil.py. Repris de MDT5. Inclus par main.c, avant playStage().
#include "oeil_data.h"
#define OEIL_F 60                               // images affichees, fondu de 16 compris
static void oeil(u16 n) {                       // plan A deja noir (ovBlack)
    const u32 f0 = frame; const u16 s0 = res.slow, d5 = dbg[5], r = recRank(); static u16 c[64];
    hard(); memset(c, 0, sizeof c); DMA_doDma(DMA_CRAM, c, 0, 64, 2); palStage(n); VDP_loadTileData(oeil_tiles + (u32)oeil_n[r * 2] * 8, T_STAGE, oeil_n[r * 2 + 1], DMA);
    const u16* m = oeil_map + r * 364; for (u16 y = 0; y < 13; y++) for (u16 x = 0; x < 28; x++) MAPROW0[32 + (7 + y) * 32 + x] = 0x8000 | TA(3, T_STAGE + *m++);
    VDP_setVerticalScroll(BG_A, 0); VDP_setHorizontalScroll(BG_A, 0);      // laisses par les menus
    for (frame = 0; frame < 16; frame++) hud();      // panneau complet d'emblee, comme hud_put()
    endFrame();                                 // defilement et panneau en place, tout est encore noir
    DMA_doDma(DMA_VRAM, MAPROW0 + 32, VR_A, 28 * 32, 2); lastV = vtimer; dbg[7] = 0x9F00;
    for (u16 f = 0; f < OEIL_F; f++) {
        u16 k = (f >> 1) + 1; if (!(f & 1) && k <= 8) {
            for (u16 i = 16; i < 64; i++) { u16 v = i < 32 ? palS[i] : i < 48 ? 0 : oeil_pal[r * 16 + i - 48], o = 0; for (u16 h = 1; h <= 9; h += 4) o |= (mulu((v >> h) & 7, k) >> 3) << h; c[i] = o; }
            DMA_queueDma(DMA_CRAM, c + 16, 32, 48, 2);
        }
        endFrame();
    }
    frame = f0; res.slow = s0; dbg[5] = d5; dbg[7] = 0;     // les demos repartent de la meme image
}
