#include "common_rtl.h"
#include "common_cpu_infra.h"
#include "mod_runtime.h"
#include "snes/snes.h"
#include "arena.h"

static inline unsigned arena_word(const uint8_t *r, unsigned a) {
    return r[a] | ((unsigned)r[a + 1] << 8);
}

static inline void arena_write(uint8_t *r, unsigned a, unsigned v) {
    r[a] = (uint8_t)v;
    r[a + 1] = (uint8_t)(v >> 8);
}

// Mirror the transition helper at $06:BE2C, starting at tick zero.
static inline void arena_transition(uint8_t *obj, unsigned state) {
    arena_write(obj, 0xf02, state);
    arena_write(obj, 0xf90, 0);
    arena_write(obj, 0x14a0, 0);
    arena_write(obj, 0xf92, 0);
    arena_write(obj, 0x1630, 0);
}

enum { ARENA_B = 1, ARENA_Y = 2, ARENA_A = 256, ARENA_X = 512 };

static int arena_walk(uint8_t *ram, uint8_t *obj, unsigned pad) {
    int camera = arena_word(ram, 0x61);
    int x = (int16_t)(arena_word(obj, 0x1021) - camera);
    int dx = !!(pad & 128) - !!(pad & 64);
    x += 2 * dx;
    if (x < 24) x = 24;
    if (x > 232) x = 232;
    arena_write(obj, 0x1021, camera + x);
    if (dx)
        arena_write(obj, 0x1142, dx < 0);
    return x;
}

// Cannon Top and Main Frame / Meta Brain have a fixed base. Their four native choices
// share the same state numbers but use different decision counters.
static bool arena_stationary(uint8_t *obj, unsigned pad, unsigned counter) {
    unsigned state = arena_word(obj, 0xf02);
    if (state < 12 || state > 20 || (state & 1))
        return false;
    if (state == 12) {
        arena_write(obj, counter, 0);
        if (pad & ARENA_Y) arena_transition(obj, 14);
        else if (pad & ARENA_B) arena_transition(obj, 16);
        else if (pad & ARENA_X) arena_transition(obj, 18);
        else if (pad & ARENA_A) arena_transition(obj, 20);
    }
    return true;
}

// Silver Horns ($02:B46B). Preserve the native combo substates until the recovery.
static bool arena_ground(uint8_t *ram, uint8_t *obj, unsigned pad) {
    unsigned state = arena_word(obj, 0xf02);
    if (state < 12 || state > 28 || (state & 1))
        return false;
    if (state <= 18) {
        arena_walk(ram, obj, pad);
        if (pad & ARENA_Y) arena_transition(obj, 24);
        else if (pad & ARENA_B) arena_transition(obj, 20);
        else if (state != 12) arena_transition(obj, 12);
        else arena_write(obj, 0xf92, 1);
    }
    return true;
}

// Skelerena ($02:989A). Keep the snowboard scrolling with the arena.
// Only replace the idle timer and AI decision, never an attack in progress.
static bool arena_skelerena(uint8_t *ram, uint8_t *obj, unsigned pad) {
    unsigned state = arena_word(obj, 0xf02);
    if (state < 12 || state > 32 || (state & 1))
        return false;
    if (state == 12 || state == 14) {
        arena_walk(ram, obj, pad);
        if (pad & ARENA_Y) arena_transition(obj, 22);
        else if (pad & ARENA_B) arena_transition(obj, 18);
        else if (pad & ARENA_X) arena_transition(obj, 24);
        else if (pad & ARENA_A) arena_transition(obj, 20);
        else if (state == 14) arena_transition(obj, 12);
        else arena_write(obj, 0xf92, 1);
    }
    return true;
}

// Mirror Maniac ($02:80B1). Redirect only ground decisions. Native routines
// finish the opening, hits, airborne motion and projectiles.
static bool arena_mirror(uint8_t *ram, uint8_t *obj, unsigned pad) {
    enum { IDLE = 14, JUMP = 26, SPECIAL = 34 };
    unsigned state = arena_word(obj, 0xf02);
    unsigned hp = arena_word(obj, 0x1b32);
    if (!hp || hp > 85 || state < IDLE || state > 38 || (state & 1))
        return false;
    if (state > 22)
        return true;
    int x = arena_walk(ram, obj, pad);
    if (pad & (ARENA_Y | ARENA_B)) {
        // Keep the original jump inside the arena even near an edge.
        if (x < 90 || x > 166)
            arena_write(obj, 0x1142, x > 166);
        arena_transition(obj, (pad & ARENA_Y) ? SPECIAL : JUMP);
    } else if (state != IDLE) {
        arena_transition(obj, IDLE);
    }
    return true;
}

// Ivan Ooze ($02:D19A). The original decision state lasts a single frame. Return to
// idle before it can choose a new attack, without cancelling active spells.
static bool arena_cast(uint8_t *ram, uint8_t *obj, unsigned pad) {
    unsigned state = arena_word(obj, 0xf02);
    if (state < 12 || state > 38 || (state & 1))
        return false;
    if (state == 12 || state == 14) {
        arena_walk(ram, obj, pad);
        if (pad & ARENA_Y) arena_transition(obj, 18);
        else if (pad & ARENA_B) arena_transition(obj, 20);
        else if (state == 14) arena_transition(obj, 12);
        else arena_write(obj, 0xf92, 1);
    }
    return true;
}

// Magnet Brain ($02:A50A) chains attacks into another move before
// returning to idle. Interrupt only idle and the next decision.
static bool arena_staff(uint8_t *ram, uint8_t *obj, unsigned pad) {
    unsigned state = arena_word(obj, 0xf02);
    if (state < 14 || state > 42 || (state & 1))
        return false;
    if (state == 14 || state == 16) {
        arena_walk(ram, obj, pad);
        if (pad & ARENA_Y) arena_transition(obj, 34);
        else if (pad & ARENA_B) arena_transition(obj, 36);
        else if (state == 16) arena_transition(obj, 14);
    }
    return true;
}

static bool arena_step(uint8_t *ram, unsigned pad) {
    enum { UP = 16, DOWN = 32, LEFT = 64, RIGHT = 128 };
    enum { HOVER = 10, STRAFE = 14, RETURN = 16, SWITCH_LANE = 20 };
    // Solo gameplay only. $0470 holds the slot assigned by $01:F1F8.
    unsigned slot = arena_word(ram, 0x470);
    if (arena_word(ram, 2) != 22 || arena_word(ram, 0x1e70) ||
        arena_word(ram, 0x600) != 1 || arena_word(ram, 0xf04))
        return false;
    for (unsigned i = 8; i < 0x48; i += 4) {
        uint8_t *actor = ram + i;
        unsigned health = arena_word(actor, 0x1b32);
        if (!health || health > 255)
            continue;
        switch (arena_word(actor, 0xf00)) {
        case 0x8002: return arena_mirror(ram, actor, pad);
        case 0x8010: return arena_staff(ram, actor, pad);
        case 0x8030: return arena_stationary(actor, pad, 0x15e0);
        case 0x8020: return arena_stationary(actor, pad, 0x1260);
        case 0x8040: return arena_skelerena(ram, actor, pad);
        case 0x8060: return arena_cast(ram, actor, pad);
        case 0x8050: return arena_ground(ram, actor, pad);
        }
    }
    if (slot < 8 || slot >= 0x48 || (slot & 3))
        return false;
    uint8_t *obj = ram + slot;
    unsigned hp = arena_word(obj, 0x1b32);
    unsigned lane = arena_word(obj, 0x1412);
    if (arena_word(obj, 0xf00) != 0x90 || !hp || hp > 20 ||
        (lane != 0x8000 && lane != 0x4000))
        return false;

    int camera = arena_word(ram, 0x61);
    int x = (int)arena_word(obj, 0x1021) - camera;
    unsigned state = arena_word(obj, 0xf02);
    // Let the original code handle the entrance, attacks, hits and death.
    // Reclaim control when the boss flies back into view after a pass.
    if (state == RETURN && arena_word(obj, 0xf92) >= 64 && x >= 32 && x <= 224) {
        arena_transition(obj, HOVER);
        return true;
    }
    if (state != HOVER)
        return state >= 12 && state <= SWITCH_LANE && !(state & 1);
    // Keep the native hover timer short of its automatic attack decision.
    arena_write(obj, 0xf92, 1);
    int dx = !!(pad & RIGHT) - !!(pad & LEFT);
    int dy = !!(pad & DOWN) - !!(pad & UP);
    int y = arena_word(obj, 0x10b1);
    int base = lane == 0x8000 ? 84 : 52;
    x += 2 * dx;
    y += 2 * dy;
    arena_write(obj, 0x1021, camera + (x < 32 ? 32 : x > 224 ? 224 : x));
    arena_write(obj, 0x10b1, y < base - 12 ? base - 12 : y > base + 32 ? base + 32 : y);
    if (dx)
        arena_write(obj, 0x1142, dx < 0);
    if (pad & ARENA_Y) {
        // Native strafing run and projectile pair ($01:F40D, $01:F454).
        arena_write(obj, 0x14f0, 0);
        arena_write(obj, 0x11d0, 1);
        arena_transition(obj, STRAFE);
    } else if (pad & ARENA_B) {
        arena_transition(obj, SWITCH_LANE);
    }
    return true;
}

// Only consume P1 gameplay buttons during a supported encounter. Keep Start
// available for pause, and leave all other controllers untouched.
static uint32_t arena_route_p1(uint8_t *ram, uint32_t inputs) {
    if ((inputs & 0x800u) && arena_step(ram, inputs & 0xfffu))
        return inputs & ~0xff7u;
    return inputs;
}
static bool p1_enabled;

static void reset_arena(void) { p1_enabled = false; }
static void enable_p1(void) { p1_enabled = true; }
static void claim_controller(void) {}

bool arena_frame_begin(uint32_t *inputs) {
    if (p1_enabled)
        *inputs = arena_route_p1(g_ram, *inputs);
    return true;
}

static void arena_frame(void) {
    if (g_snes)
        arena_step(g_ram, g_snes->input2_currentState);
}

static void enable_arena(void) {
    snes_mod_register_frame_callback(arena_frame);
}

SNES_MOD_CONSTRUCTOR(register_arena) {
    snes_mod_register_reset_callback(reset_arena);
    snes_mod_register_activation_plugin("mmpr.arena.controller", claim_controller);
    snes_mod_register_activation_plugin("mmpr.arena.boss_p1", enable_p1);
    snes_mod_register_activation_plugin("mmpr.arena.boss_p2", enable_arena);
}
