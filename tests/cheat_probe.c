/* Run with the path to a fresh temporary copy of mods/preloaded. */
#include "recomp_launcher.h"
#include "mod_runtime.h"
#include "../src/arena.h"
#include "snesrecomp_rom_identity.h"
#include "common_rtl.h"
#include "common_cpu_infra.h"
#include "snes/snes.h"

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "Failed at line %d: %s (%s)\n", __LINE__, #expr, \
            snes_mod_runtime_last_error_c()); return 1; } } while (0)

int main(int argc, char **argv) {
    static uint8_t image[0x200000];
    static Cart cart;
    static Snes machine;
    cart.type = CART_LOROM;
    cart.rom = image;
    cart.romSize = sizeof(image);
    cart.romImageSize = 0x180000;
    machine.cart = &cart;
    g_snes = &machine;
    CHECK(argc == 2);
    CHECK(snes_mod_runtime_initialize_c(argv[1], SNESRECOMP_ROM_GAME_ID,
                                        SNESRECOMP_ROM_EXPECTED_SHA256));
    const RecompLauncherCModProvider *p = snes_mod_runtime_launcher_provider_c();
    CHECK(p);
    const char *pkg = "mmpr.cheats";
    int count = 0;
    for (int i = 0; i < p->feature_count(p->ctx); ++i) {
        RecompLauncherCModFeature f = {0};
        CHECK(p->feature_get(p->ctx, i, &f));
        if (strcmp(f.package_id, pkg)) continue;
        CHECK(!f.enabled && !f.has_error);
        ++count;
    }
    CHECK(count == 43);
    /* Validate every entry and all compiled plugin registrations. */
    for (int i = 0; i < count; ++i) {
        char id[20];
        snprintf(id, sizeof(id), "cheat%d", i);
        CHECK(p->feature_enable(p->ctx, pkg, id, 1));
        CHECK(snes_mod_runtime_commit_c(NULL));
        CHECK(p->feature_enable(p->ctx, pkg, id, 0));
    }
    CHECK(p->feature_enable(p->ctx, pkg, "cheat0", 1));
    CHECK(p->feature_enable(p->ctx, pkg, "cheat35", 1));
    CHECK(!snes_mod_runtime_feature_enabled_c(pkg, "cheat0"));
    CHECK(p->feature_enable(p->ctx, pkg, "cheat22", 1));
    CHECK(p->feature_enable(p->ctx, pkg, "cheat18", 1));
    CHECK(p->feature_enable(p->ctx, pkg, "cheat19", 1));
    CHECK(p->feature_enable(p->ctx, pkg, "cheat3", 1));
    CHECK(snes_mod_runtime_commit_c(NULL));
    memset(image, 0xff, sizeof(image));
    memset(g_ram, 0xff, sizeof(g_ram));
    snes_mod_runtime_activate_plugins_c();
    CHECK(image[0x1d152] == 0xad && image[0x1d151] == 0xff);
    CHECK(image[0x1f045] == 0xad && image[0x19367] == 0xad);
    snes_mod_runtime_frame_tick_c();
    CHECK(g_ram[0x628] == 5 && g_ram[0x629] == 0xff);
    CHECK(g_ram[0x60a] == 9);
    CHECK(p->feature_enable(p->ctx, pkg, "cheat35", 0));
    CHECK(snes_mod_runtime_commit_c(NULL));
    snes_mod_runtime_activate_plugins_c();
    g_ram[0x628] = 0;
    snes_mod_runtime_frame_tick_c();
    CHECK(g_ram[0x628] == 0);
    const char *arena = "mmpr.arena";
    CHECK(!snes_mod_runtime_feature_enabled_c(arena, "boss_p2"));
    CHECK(p->feature_enable(p->ctx, pkg, "cheat3", 0));
    CHECK(p->feature_enable(p->ctx, arena, "boss_p2", 1));
    CHECK(snes_mod_runtime_commit_c(NULL));
    snes_mod_runtime_activate_plugins_c();

    /* First boss in slot 12, hovering in the foreground. */
    memset(g_ram, 0, sizeof(g_ram));
    g_ram[2] = 22;
    g_ram[0x600] = 1;
    g_ram[0x470] = 12;
    g_ram[0xf0c] = 0x90;
    g_ram[0xf0e] = 10;
    g_ram[0x141f] = 0x80;
    g_ram[0x1b3e] = 20;
    g_ram[0x102d] = 192;
    g_ram[0x10bd] = 84;
    machine.input2_currentState = 0x60;
    snes_mod_runtime_frame_tick_c();
    CHECK(g_ram[0x102d] == 190 && g_ram[0x10bd] == 86 && g_ram[0x114e] == 1);

    /* Pause, co-op, unrelated entities and defeat must block intervention. */
    int guards[] = {2, 0xf04, 0xf0c, 0x1b3e, 0x470};
    for (unsigned i = 0; i < sizeof(guards)/sizeof(guards[0]); ++i) {
        int addr = guards[i];
        uint8_t saved = g_ram[addr];
        g_ram[addr] = addr == 0xf04 ? 1 : 0;
        snes_mod_runtime_frame_tick_c();
        CHECK(g_ram[0x102d] == 190);
        g_ram[addr] = saved;
    }
    machine.input2_currentState = 2;
    snes_mod_runtime_frame_tick_c();
    CHECK(g_ram[0xf0e] == 14 && g_ram[0x11dc] == 1);
    machine.input2_currentState = 1;
    snes_mod_runtime_frame_tick_c();
    CHECK(g_ram[0xf0e] == 14);
    g_ram[0xf0e] = 16;
    g_ram[0xf9e] = 70;
    snes_mod_runtime_frame_tick_c();
    CHECK(g_ram[0xf0e] == 10);
    snes_mod_runtime_frame_tick_c();
    CHECK(g_ram[0xf0e] == 20);
    CHECK(p->feature_enable(p->ctx, arena, "boss_p2", 0));
    CHECK(snes_mod_runtime_commit_c(NULL));
    snes_mod_runtime_activate_plugins_c();
    g_ram[0xf0e] = 10;
    snes_mod_runtime_frame_tick_c();
    CHECK(g_ram[0xf0e] == 10);
    /* The launcher resolves P1 and P2 as mutually exclusive controllers. */
    CHECK(p->feature_enable(p->ctx, arena, "boss_p2", 1));
    CHECK(p->feature_enable(p->ctx, arena, "boss_p1", 1));
    CHECK(!snes_mod_runtime_feature_enabled_c(arena, "boss_p2"));
    CHECK(snes_mod_runtime_commit_c(NULL));
    snes_mod_runtime_activate_plugins_c();
    static const struct {
        unsigned type, idle, y, b;
    } encounters[] = {
        {0x0090, 10, 14, 20}, {0x8002, 14, 34, 26},
        {0x8010, 14, 34, 36}, {0x8020, 12, 14, 16},
        {0x8030, 12, 14, 16}, {0x8040, 12, 22, 18},
        {0x8050, 12, 24, 20},
        {0x8060, 12, 18, 20}
    };
    uint32_t input;
    for (unsigned i = 0; i < sizeof(encounters)/sizeof(*encounters); i++) {
        g_ram[0xf0c] = (uint8_t)encounters[i].type;
        g_ram[0xf0d] = encounters[i].type >> 8;
        g_ram[0xf0e] = encounters[i].idle;
        input = 2;
        CHECK(arena_frame_begin(&input) && input == 2);
        CHECK(g_ram[0xf0e] == encounters[i].idle);
        input = 0x4080a; /* R + Y + Start, plus P2 left */
        CHECK(arena_frame_begin(&input) && input == 0x40008);
        CHECK(g_ram[0xf0e] == encounters[i].y);
        g_ram[0xf0e] = encounters[i].idle;
        input = 0x801;
        CHECK(arena_frame_begin(&input) && input == 0);
        CHECK(g_ram[0xf0e] == encounters[i].b);
        if (encounters[i].type == 0x8020 || encounters[i].type == 0x8030 ||
            encounters[i].type == 0x8040) {
            unsigned x_action = encounters[i].type == 0x8040 ? 24 : 18;
            g_ram[0xf0e] = 12;
            input = 0xa00;
            CHECK(arena_frame_begin(&input) && !input && g_ram[0xf0e] == x_action);
            g_ram[0xf0e] = 12;
            input = 0x900;
            CHECK(arena_frame_begin(&input) && !input && g_ram[0xf0e] == 20);
        }
        if (encounters[i].type == 0x8040) {
            /* Preserve the entrance and active attacks, even with R held. */
            g_ram[0xf0e] = 10;
            input = 0x802;
            CHECK(arena_frame_begin(&input) && input == 0x802 && g_ram[0xf0e] == 10);
            g_ram[0xf0e] = 22;
            input = 0x801;
            CHECK(arena_frame_begin(&input) && !input && g_ram[0xf0e] == 22);
            /* Snowboard camera crosses the 16-bit world boundary. */
            g_ram[0xf0e] = 14;
            g_ram[0x61] = 0xf0;
            g_ram[0x62] = 0xff;
            g_ram[0x102d] = 64;
            g_ram[0x102e] = 0;
            input = 0x840;
            CHECK(arena_frame_begin(&input) && !input && g_ram[0x102d] == 62);
            CHECK(g_ram[0xf0e] == 12);
            g_ram[0x61] = g_ram[0x62] = 0;
        }
        g_ram[0xf0e] = 4; /* defeat */
        input = 0x802;
        CHECK(arena_frame_begin(&input) && input == 0x802 && g_ram[0xf0e] == 4);
    }
    CHECK(p->feature_enable(p->ctx, arena, "boss_p1", 0));
    CHECK(snes_mod_runtime_commit_c(NULL));
    snes_mod_runtime_activate_plugins_c();
    g_ram[0xf0e] = 12;
    input = 0x802;
    CHECK(arena_frame_begin(&input) && input == 0x802 && g_ram[0xf0e] == 12);
    puts("Arena plugin passed for eight encounters.");
    puts("43 cheats validated; ROM, WRAM, conflicts and deactivation passed.");
    return 0;
}
