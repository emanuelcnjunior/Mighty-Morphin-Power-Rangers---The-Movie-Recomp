#pragma once
#include <stddef.h>
#include <stdint.h>

struct Ppu;
void GameStreetMargins(const uint8_t *ram, const struct Ppu *ppu);
int GameFieldWidth(const uint8_t *ram, int wide);
int GameTranslateMenu(uint8_t *dst, size_t pitch, const uint8_t *field,
                      unsigned scene, const uint16_t *tiles);
