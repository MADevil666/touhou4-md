// Outils des ecrans hors combat, repris de MDT5 (ending.h) : ecran 320x224, plan A pour le texte, plan B pour les images. screenInit() retablit l'ecran de jeu. Inclus par menu.h.
#include "menu_lang_data.h"
#include "menu_fins_data.h"
#include "menu_records_data.h"
#include "menu_titre_data.h"
#define VR_HS2  0xF000                          // le plan A occupe 64x32 pendant la fin : tables deplacees
#define VR_SP2  0xF400
#define T_PIC   TILE_USER_INDEX                 // 880 tuiles, une par case : le fondu se fait dans les tuiles
#define E_BLACK 0
#define E_WHITE 0x0EEE
static u16 ePal[64], eBuf[64], eG; static u8 eFast, eOff;      // eG : tuiles des symboles (codes 1 a 31) ; eOff : ecran eteint par un fondu

static void eTone(u16 k, u16 to) {              // 0 = couleurs normales, 8 = noir ou blanc complet
    for (u16 i = 0; i < 64; i++) {
        u16 c = ePal[i], o = 0;
        for (u16 h = 1; h <= 9; h += 4) { s16 v = (c >> h) & 7, t = (to >> h) & 7; o |= (u16)(v + (((t - v) * (s16)k) >> 3)) << h; }
        eBuf[i] = k >= 8 ? to : o;
    }
    DMA_queueDma(DMA_CRAM, eBuf, 0, 64, 2);
}
static void eWait(u16 n) { while (n--) endFrame(); }
static void eFade(bool out, u16 to, u16 n) { eOff = out; for (u16 k = 0; k <= 8; k++) { eTone(out ? k : 8 - k, to); eWait(eFast ? 1 : n * 2); } }
static void musicEnd(void) { while (XGM2_isProcessingFade()) endFrame(); XGM2_stop(); eWait(2); }      // un fondu encore en cours couperait la musique suivante
static bool eHeld(void) { return joy & BTN_SLOW; }
static bool eKey(void) { return joy & ~joyOld & (BTN_OK | BTN_BOMB); }

static void endScreen(bool win) {               // ecran noir, plans 64x32
    for (u16 i = 0; i < 64; i++) ePal[i] = 0;
    eTone(8, E_BLACK); endFrame(); DMA_waitCompletion(); VDP_setHilightShadow(FALSE);
    VDP_setPlaneSize(64, 32, FALSE); VDP_setHScrollTableAddress(VR_HS2); VDP_setSpriteListAddress(VR_SP2);
    VDP_setWindowOnRight(0); VDP_setWindowOnTop(0); if (win) VDP_setWindowOnBottom(28 - END_H);
    DMA_doVRamFill(VR_A, 0x1000, 0, 1); VDP_waitDMACompletion(); DMA_doVRamFill(VR_B, 0x1800, 0, 1); VDP_waitDMACompletion();
    VDP_setAutoInc(2); VDP_setHorizontalScroll(BG_A, 0); VDP_setHorizontalScroll(BG_B, 0); VDP_setVerticalScroll(BG_A, 0); VDP_setVerticalScroll(BG_B, 0);
}
static void eText(VDPPlane pl, const char* s, u16 pal, u16 x, u16 y) { while (*s) { if (*(const u8*)s & 0x80) { VDP_setTileMapXY(pl, TA(pal, 0x8000 | jTile(s)), x++, y); s += 2; continue; } VDP_setTileMapXY(pl, TA(pal, 0x8000 | (*s < 32 ? eG + *s - 1 : TILE_FONT_INDEX + *s - 32)), x++, y); s++; } }
static void plainFont(void) { TileSet* ts = fontGet(); VDP_loadTileData(ts->tiles, TILE_FONT_INDEX, FONT_LEN, DMA); MEM_free(ts); }      // le lettrage du HUD occupe cette place pendant le jeu
static void castFont(void) {                    // police sans fond, avec une ombre
    TileSet* ts = fontGet(); u8* p = (u8*)ts->tiles; static u8 g[8][8];
    for (u16 i = 0; i < FONT_LEN; i++, p += 32) {
        for (u16 y = 0; y < 8; y++) for (u16 x = 0; x < 8; x++) { u8 c = p[y * 4 + (x >> 1)]; g[y][x] = (x & 1 ? c & 15 : c >> 4) != 0; }
        for (u16 y = 0; y < 8; y++) for (u16 x = 0; x < 8; x++) {
            u8 v = g[y][x] ? 15 : (x && g[y][x - 1]) || (y && g[y - 1][x]) || (x && y && g[y - 1][x - 1]) || (x < 7 && g[y][x + 1]) || (y < 7 && g[y + 1][x]) ? 1 : 0;
            u8* q = &p[y * 4 + (x >> 1)]; *q = x & 1 ? (*q & 0xF0) | v : (*q & 0x0F) | (v << 4);
        }
    }
    VDP_loadTileData(ts->tiles, TILE_FONT_INDEX, FONT_LEN, DMA); MEM_free(ts);
}
static void eSpr(s16 x, s16 y, u16 size, u16 attr) { if (spi >= 80 || x <= -24 || y <= -24 || x >= 320 || y >= 224) return; spi++; sp->y = y + 128; ((u16*)sp)[1] = (size << 8) | spi; sp->attribut = attr; sp->x = x + 128; sp++; }
static void tSprites(void) {
    if (!spi) { vdpSpriteCache[0].y = 0; ((u16*)vdpSpriteCache)[1] = 0; spi = 1; } else ((u16*)&vdpSpriteCache[spi - 1])[1] &= 0xFF00;
    dbg[2] = spi; DMA_queueDma(DMA_VRAM, vdpSpriteCache, VR_SP2, spi * 4, 2); sp = vdpSpriteCache; spi = 0;
}
static void tMap(const u16* m, u16 t, u16 r0, u16 r1) { static u16 row[40]; for (u16 y = r0; y < r1; y++) { for (u16 x = 0; x < 40; x++) { u16 v = *m++; row[x] = (v & 0xE000) | ((v & 0x1FFF) + t); } DMA_doDma(DMA_VRAM, row, VR_B + y * 128, 40, 2); } }

static void noSprites(void) { sp = vdpSpriteCache; spi = 0; tSprites(); }
static void eMid(const char* s, u16 pal, u16 x0, u16 w, u16 y) { eText(BG_A, s, pal, x0 + ((w - tlen(s)) >> 1), y); }      // centre dans w colonnes
