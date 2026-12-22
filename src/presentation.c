#include "presentation.h"
#include "desktop/display_aspect.h"
#include "snes_overlay_draw.h"
#include "snes/ppu.h"
#include "snes/ws_shadow.h"
#include <string.h>

static unsigned word(const uint8_t *p) {
    return p[0] | (p[1] << 8);
}

int GameFieldWidth(const uint8_t *ram, int wide) {
    /* USA gameplay, street segment only. Other scenes use different maps. */
    if (wide && word(ram + 2) == 22 && word(ram + 0x390) == 1 &&
        word(ram + 0x394) == 1)
        return SnesDisplayAspect_ComputeWideFrameWidth(256);
    return 256;
}

/* The street streams just a few columns ahead of the camera. Read the
 * decompressed BG1 map into the renderer's offscreen cache. Each 256px
 * page has 16x16 metatiles, each made of four little-endian tile words.
 * At the start the game sources the preceding strip from page 1 too. */
void GameStreetMargins(const uint8_t *ram, const Ppu *ppu) {
    if (!ppu->extraLeftRight || GameFieldWidth(ram, 1) == 256) {
        if (WsShadowLayerActive(0)) WsShadowReset();
        return;
    }
    int camera = word(ram + 0x61);
    WsShadowSetWorld(0, camera, 0);
    WsShadowFrame(ppu);
    int extra = ppu->extraLeftRight;
    for (int x = (camera - extra) / 8; x <= (camera + 255 + extra) / 8; x++) {
        if (x * 8 + 7 >= camera && x * 8 < camera + 256) continue;
        int page = x / 32;
        if (page < 1) page = 1;
        if (page > 16) page = 16;
        const uint8_t *map = ram + 0x3800 + page * 256;
        for (int y = 0; y < 28; y++) {
            unsigned id = map[(y / 2) * 16 + (x & 31) / 2];
            unsigned offset = 0x5e00 + id * 8 + (y & 1) * 4 + (x & 1) * 2;
            WsShadowForceTile(0, x, y, word(ram + offset));
        }
    }
}

typedef struct {
    int x, y, width, height, scale;
    const char *text;
} Label;

/* The menu lettering is artwork. Sample each item's ink every frame so the
 * game's own palette changes still indicate selection and fade to black. */
static void label(uint32_t *pixels, int stride, const Label *item) {
    unsigned peak = 0, ink = 0;
    for (int y = item->y; y < item->y + item->height; y++) {
        for (int x = item->x; x < item->x + item->width; x++) {
            uint32_t color = pixels[y * stride + x];
            unsigned light = (color & 255) + ((color >> 8) & 255) + ((color >> 16) & 255);
            if (light > peak) {
                peak = light;
                ink = color;
            }
            pixels[y * stride + x] = 0xff000000;
        }
    }
    int width = (int)strlen(item->text) * 8 * item->scale;
    snes_ovl_draw_text(pixels, stride, 224, item->x + (item->width - width) / 2,
                       item->y + (item->height - 8 * item->scale) / 2,
                       item->text, ink, item->scale);
}

int GameTranslateMenu(uint8_t *dst, size_t pitch, const uint8_t *field,
                      unsigned scene, const uint16_t *tiles) {
    static const Label title[] = {
        {100,143,56,9,1,"1 JOG."}, {100,155,56,9,1,"2 JOG."}, {104,167,48,9,1,"OPCOES"}
    };
    static const Label options[] = {
        {80,47,96,24,2,"OPCOES"}, {56,87,40,16,1,"SOM"},
        {112,87,56,16,1,"ESTEREO"}, {176,87,32,16,1,"MONO"}, {56,111,40,16,1,"NIVEL"},
        {112,111,56,16,1,"NORMAL"}, {168,111,64,16,1,"DIFICIL"}, {56,143,32,16,1,"SAIR"}
    };
    static const Label select[] = {{24,15,208,24,2,"QUAL RANGER?"}};
    const Label *items;
    size_t count;
    /* BG1 already contains the choices during the logo's last animation. */
    if ((scene == 10 || scene == 12) && (tiles[18*32+12] & 1023) == 0x272) {
        items = title;
        count = sizeof(title)/sizeof(*title);
    } else if (scene == 14 && (tiles[11*32+7] & 1023) == 0x30) {
        items = options;
        count = sizeof(options)/sizeof(*options);
    } else if (scene == 18 && (tiles[2*32+4] & 1023) == 2) {
        items = select;
        count = sizeof(select)/sizeof(*select);
    } else {
        return 0;
    }
    for (int y = 0; y < 224; y++)
        memcpy(dst + y * pitch, field + y * 1024, 1024);
    for (size_t i = 0; i < count; i++)
        label((uint32_t *)dst, (int)(pitch / 4), items + i);
    return 1;
}
