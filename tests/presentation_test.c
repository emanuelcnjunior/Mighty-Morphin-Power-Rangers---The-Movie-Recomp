#include "presentation.h"
#include "snes/ws_shadow.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snes/ppu.h"
#include "snes/snes.h"

Snes *g_snes;
int snes_frame_counter;
unsigned char g_snesrecomp_last_hdmaen;
#define CHECK(t) do { if (!(t)) { \
  fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #t); exit(1); \
} } while (0)

static Snes machine;
static Ppu ppu;

static uint8_t ram[0x20000];
static uint32_t native[256 * 224], wide[342 * 224];

static void render(uint32_t *pixels, int width) {
  ppu_reset(&ppu);
  PpuBeginDrawing(&ppu, (uint8_t *)pixels, width * 4, kPpuRenderFlags_NewRenderer);
  PpuSetExtraSpace(&ppu, (width - 256) / 2);
  ppu.inidisp = 15;
  ppu.bgmode = 1;
  ppu.screenEnabled[0] = 1;
  ppu.bgXsc[0] = 1;
  ppu.bgTileAdr = 1;
  ppu.hScroll[0] = 256;
  /* Two map pages in distinct colours. Both margins cross the page boundary. */
  for (int i = 0; i < 2048; i++) ppu.vram[i] = i < 1024 ? 1 : 2;
  for (int i = 0; i < 8; i++) {
    ppu.vram[0x1010+i] = 0x00ff;
    ppu.vram[0x1020+i] = 0xff00;
  }
  ppu.cgram[1] = 31;
  ppu.cgram[2] = 31 << 5;
  for (int y = 0; y <= 224; y++) ppu_runLine(&ppu, y);
}

int main(void) {
  g_snes = &machine;
  machine.ppu = &ppu;
  ram[2] = 22;
  ram[0x390] = ram[0x394] = 1;
  CHECK(GameFieldWidth(ram, 0) == 256);
  CHECK(GameFieldWidth(ram, 1) == 342);
  ram[0x390] = 8;
  CHECK(GameFieldWidth(ram, 1) == 256);
  ram[0x390] = 1;
  ram[2] = 12;
  CHECK(GameFieldWidth(ram, 1) == 256);
  render(native, 256);
  render(wide, 342);
  for (int y = 0; y < 224; y++) {
    uint32_t *row = wide + y * 342;
    CHECK(!memcmp(row + 43, native + y * 256, 256 * 4));
    CHECK(row[43] == 0x00ff00);
    for (int x = 0; x < 43; x++)
      CHECK(row[x] == 0xff0000 && row[299+x] == 0xff0000);
  }
  ram[2] = 22;
  ram[0x62] = 1;
  ram[0x3900 + 13] = 2;
  ram[0x3a00 + 2] = 3;
  ram[0x5e10] = 42;
  ram[0x5e1a] = 87;
  GameStreetMargins(ram, &ppu);
  CHECK(WsShadowTile(0, -43, 0, 256, 0, 0) == 42);
  CHECK(WsShadowTile(0, 296, 0, 256, 0, 0) == 87);
  CHECK(WsShadowTile(0, 120, 0, 256, 0, 77) == 77);
  ram[2] = 12;
  GameStreetMargins(ram, &ppu);
  CHECK(!WsShadowLayerActive(0));
  memset(ppu.vram, 0, sizeof ppu.vram);
  CHECK(!GameTranslateMenu((uint8_t *)wide, 342*4, (uint8_t *)native, 12, ppu.vram));
  ppu.vram[18*32+12] = 0x1672;
  ppu.vram[11*32+7] = 0x430;
  ppu.vram[2*32+4] = 0x402;
  for (unsigned scene = 10; scene <= 18; scene += 2) {
    memset(wide, 0, sizeof wide);
    CHECK(GameTranslateMenu((uint8_t *)wide, 342*4, (uint8_t *)native,
                            scene, ppu.vram) == (scene != 16));
    CHECK(wide[256] == 0);
  }
  puts("presentation: ok");
}
