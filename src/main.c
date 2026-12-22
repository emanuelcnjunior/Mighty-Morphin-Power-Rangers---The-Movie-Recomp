/*
 * Mighty Morphin Power Rangers The Movie â€” desktop host shim.
 *
 * Identity and hooks, nothing else. The host itself is the framework's
 * (snesrecomp/runner/src/desktop/host_main.h): the pre-boot launcher, ROM
 * resolution and digest checks, config.ini and keybinds.ini, the window and
 * the SDL / OpenGL presenters, audio, gamepads, the in-game save-state
 * browser and rewind filmstrip, the OSD, the pacing clock, crash handlers and
 * the post-mortem report, mod packages, Generate & rebuild, and the netplay
 * barrier when the project is built with it. A fix there reaches this
 * project on a submodule pull; nothing in this file needs to change for it.
 *
 * This file used to BE the host -- a ~700-line copy made at scaffold time --
 * so every project scaffolded before a fix kept the bug. Two ports of the
 * same game, a week apart, had different hosts.
 *
 * Nothing here ever ships a ROM. The player supplies one; the host makes
 * that easy (launcher, then positional argument, then a copy beside the
 * executable, then the rom.cfg cache, then a file picker) and checks what it
 * is handed against the digests in rom_identity.txt.
 *
 * Grow this file only with what is specific to THIS title: a custom
 * presenter (prepare_frame / draw_frame), an SPC player, a pacing rule
 * (keep_pacing_debt), a Mods provider. See SnesDesktopHostGame for the
 * complete list of hooks and what each is for.
 */

#include "host_main.h"
#include "game_rtl.h"
#include "game_paths.h"
#include "presentation.h"
#include "common_rtl.h"
#include "snes/ppu.h"
#include <string.h>
#include "snesrecomp_rom_identity.h"  /* generated from rom_identity.txt */

#ifndef __ANDROID__
#define SDL_MAIN_HANDLED 1
#endif
#include "desktop/sdl_compat.h"
#include "desktop/config.h"
#ifdef __ANDROID__
/* SDLActivity loads libmain.so and dlsyms its SDL_main. */
#define main SDL_main
#endif

#ifndef SNES_GAME_VERSION
#define SNES_GAME_VERSION "dev"
#endif

static void PrepareFrame(int dw, int dh, int *width, int *height) {
    (void)dw; (void)dh;
    *width = GameFieldWidth(g_ram, g_config.widescreen && !g_config.ignore_aspect_ratio);
    *height = 224;
}

static int DrawMenu(uint8_t *dst, size_t pitch, const uint8_t *field,
                    int width, int height, double alpha) {
    (void)alpha;
    return width == 256 && height == 224 && g_ppu &&
           GameTranslateMenu(dst, pitch, field, g_ram[2] | (g_ram[3] << 8), g_ppu->vram);
}

static const SnesDesktopHostGame kGameHost = {
    .display_name        = "Mighty Morphin Power Rangers The Movie",
    .window_title        = "Mighty Morphin Power Rangers The Movie",
    .region              = SNESRECOMP_ROM_REGION,
    .rom_file            = SNESRECOMP_ROM_FILE,
    .expected_sha256_hex = SNESRECOMP_ROM_EXPECTED_SHA256,
    .expected_crc32_hex  = SNESRECOMP_ROM_EXPECTED_CRC32,
    .game_id             = SNESRECOMP_ROM_GAME_ID,
    .build_version       = SNES_GAME_VERSION,
    .game_info           = &kGameInfo,
    .num_players         = 2,
    .native_widescreen   = 1,
    .prepare_frame       = PrepareFrame,
    .draw_frame          = DrawMenu,
    .graphics_profile    = 1,
    .display_aspect_supported = 1,
    .in_game_launcher    = 1,
    .after_config        = &GameConfigurePresentation,
    .default_config_ini  = kGameDefaultConfig,
    /* Battery-backed SRAM shows the launcher's SAVES panel. Leave NULL for a
     * title without one. The path is exe-relative. */
    .sram_path           = NULL, /* USA cartridge has no battery SRAM. */
};

#ifndef __ANDROID__
#undef main   /* desktop: keep plain main() even if SDL_main.h remapped it */
#endif
static int GameDesktopMain(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i)
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h"))
            return snesrecomp_desktop_main(&kGameHost, argc, argv);
    if (!GameUserDataRoot()[0] && !GamePrepareUserData()) return 1;
    return snesrecomp_desktop_main(&kGameHost, argc, argv);
}

int main(int argc, char **argv)
{
#if defined(_WIN32) && POWER_RANGERS_RETAIL_WINDOWS
    extern int GameWindowsMain(int, char **, int (*)(int, char **));
    return GameWindowsMain(argc, argv, GameDesktopMain);
#else
    return GameDesktopMain(argc, argv);
#endif
}
