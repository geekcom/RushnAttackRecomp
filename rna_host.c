/*
 * rna_host.c - Rush'n Attack (USA) enhancements for the NESRecomp cycle host.
 *
 *   No flicker        presents the frame's background plus all 64 OAM sprites,
 *                     without the console's 8-sprites-per-line limit. The
 *                     machine itself is untouched (presentation only).
 *   Infinite lives    keeps the lives counter ($0022, $0023 for player 2) at
 *                     3 or more while playing.
 *   Infinite POW      while a special weapon is held ($051C > 0), keeps its
 *                     ammunition at 9. The weapon is still lost on death.
 *   Turbo B           holding B (knife) presses it repeatedly.
 *   Achievements      Recomp Achievements (RecompLauncher): the host watches
 *                     the game's RAM and fires named events (see rna_ach_*).
 *                     Outside RecompLauncher every rl_ach_* call does nothing.
 *
 * RAM map of the USA cartridge (CRC32 DE25B90F), found by comparing headless
 * RAM snapshots with on-screen values (tools/ramfind.py):
 *   $0000  game mode: 1 title, 2 demo, 3 start, 4 mission intro, 5 playing,
 *          6 game over, 8 stage clear ("well done"), 9 ending
 *   $0020  stage, 0-5 (back to 0 when stage 6 is cleared)
 *   $0022  player 1 lives (5 at the start), $0023 player 2
 *   $051C  special weapon ammunition, $051D its kind: 1 bazooka, 2 grenades,
 *          4 flamethrower
 *   $07E4  score, 3 BCD bytes, low byte first, with an implied trailing 0
 */
#include "cyc_host_extras.h"
#include "cyc_core.h"
#include "cyc_mod.h"
#include "cyc_render.h"
#ifdef CYC_WITH_RECOMP_UI
#include "recomp_runtime_ui.h"
#endif
#include "rl_achievements.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef CYC_BUILD_VERSION
#define CYC_BUILD_VERSION "development"
#endif

#define RNA_RAM_MODE     0x0000
#define RNA_RAM_STAGE    0x0020
#define RNA_RAM_LIVES    0x0022
#define RNA_RAM_LIVES_P2 0x0023
#define RNA_RAM_POW      0x051C
#define RNA_RAM_WEAPON   0x051D
#define RNA_RAM_SCORE    0x07E4
#define RNA_PAD_B        0x40

enum { MODE_DEMO = 2, MODE_INTRO = 4, MODE_PLAY = 5, MODE_GAME_OVER = 6, MODE_CLEAR = 8, MODE_ENDING = 9 };
enum { WEAPON_BAZOOKA = 1, WEAPON_GRENADES = 2, WEAPON_FLAMETHROWER = 4 };

enum { OPT_FLICKER, OPT_LIVES, OPT_POW, OPT_TURBO, OPT_COUNT };

static const char *const keys[OPT_COUNT] = { "NoFlicker", "InfiniteLives", "InfinitePow", "TurboB" };
static const char *const flags[OPT_COUNT] = { "--no-flicker", "--infinite-lives", "--infinite-pow", "--turbo-b" };
static int settings[OPT_COUNT] = { 1, 0, 0, 0 };
static unsigned frame_counter;
static int powered;
static uint32_t background[256 * 240];

/* ---- no flicker ---- */
static int compose(uint32_t *out, int width, int height, int native_x0, const uint32_t *native, void *user) {
    (void)native; (void)user;
    if (!settings[OPT_FLICKER] || width != 256 || height != 240 || native_x0 != 0) return 0;
    if (!cyc_render_background(background)) return 0;
    memcpy(out, background, sizeof background);
    cyc_render_sprites(out, width, height, 0, cyc_frame_bg_opaque(), NULL, NULL);
    return 1;
}

static void apply_flicker(void) {
    if (!powered) return;
    cyc_render_capture_background(settings[OPT_FLICKER] != 0);
    cyc_render_set_compositor(settings[OPT_FLICKER] ? compose : NULL, NULL);
    cyc_render_set_stock_compositing(settings[OPT_FLICKER] != 0);
}

/* ---- cheats ---- */
static void apply_cheats(void) {
    if (cyc_mod_isolated()) return;
    if (settings[OPT_LIVES] && cyc_mod_peek(RNA_RAM_MODE) == MODE_PLAY) {
        if (cyc_mod_peek(RNA_RAM_LIVES) < 3) cyc_mod_poke(RNA_RAM_LIVES, 3);
        uint8_t p2 = cyc_mod_peek(RNA_RAM_LIVES_P2);
        if (p2 > 0 && p2 < 3) cyc_mod_poke(RNA_RAM_LIVES_P2, 3);
    }
    if (settings[OPT_POW]) {
        uint8_t pow = cyc_mod_peek(RNA_RAM_POW);
        if (pow > 0 && pow < 9) cyc_mod_poke(RNA_RAM_POW, 9);
    }
}

/* ---- achievements (Recomp Achievements, "events" list) ----
 * Events fired, all from RAM changes seen between two frames of real play
 * (the attract demo runs in mode 2 and never fires anything):
 *   stage1_clear .. stage6_clear   mode 5 -> 8, stage that was being played
 *                                  (stage 6 leads to the ending, mode 9)
 *   game_no_death                  stage 6 cleared with no life lost in a game
 *                                  started this session (no save state loaded)
 *   stage_no_death                 a stage cleared without losing a life
 *   stage_knife_only               a stage cleared without firing a special weapon
 *   stage_last_life                a stage cleared on the last life
 *   weapon_bazooka / weapon_grenades / weapon_flamethrower / weapon_all
 *   score_50k, score_100k
 * Leaderboard 1: the final score, sent at game over and when stage 6 is cleared. */
static struct {
    int ready, connected, casual;
    uint8_t mode, stage, play_stage, lives, pow;
    uint32_t score;
    int stage_deaths, stage_pow_used, game_deaths, game_tracked;
    unsigned weapons;
    char presence[64];
} ach;

static uint32_t bcd(uint8_t b) { return (uint32_t)(b >> 4) * 10u + (b & 15u); }

static uint32_t read_score(void) {
    return (bcd(cyc_mod_peek(RNA_RAM_SCORE + 2)) * 10000u + bcd(cyc_mod_peek(RNA_RAM_SCORE + 1)) * 100u +
            bcd(cyc_mod_peek(RNA_RAM_SCORE))) * 10u;
}

static void ach_casual_check(void) {
    if (!ach.casual && (settings[OPT_LIVES] || settings[OPT_POW])) {
        ach.casual = 1;
        rl_ach_casual("cheats");
    }
}

static void ach_presence(uint8_t mode, uint8_t stage, uint8_t lives) {
    char text[64];
    if (mode == MODE_PLAY)
        snprintf(text, sizeof text, "Stage %d of 6, %d %s left", stage + 1, lives, lives == 1 ? "life" : "lives");
    else if (mode == MODE_CLEAR)
        snprintf(text, sizeof text, "Stage %d of 6 cleared", ach.play_stage + 1);
    else if (mode == MODE_ENDING)
        snprintf(text, sizeof text, "Mission complete");
    else if (mode == MODE_INTRO)
        snprintf(text, sizeof text, "Starting a new mission");
    else
        snprintf(text, sizeof text, "At the title screen");
    if (strcmp(text, ach.presence)) {
        memcpy(ach.presence, text, sizeof text);
        rl_ach_presence(text);
    }
}

static void ach_snapshot(void) {
    ach.mode = cyc_mod_peek(RNA_RAM_MODE);
    ach.stage = cyc_mod_peek(RNA_RAM_STAGE);
    if (ach.mode == MODE_PLAY) ach.play_stage = ach.stage;
    ach.lives = cyc_mod_peek(RNA_RAM_LIVES);
    ach.pow = cyc_mod_peek(RNA_RAM_POW);
    ach.score = read_score();
    ach.ready = 1;
}

static void ach_weapon(uint8_t kind) {
    static const char *const names[5] = { NULL, "weapon_bazooka", "weapon_grenades", NULL, "weapon_flamethrower" };
    if (kind != WEAPON_BAZOOKA && kind != WEAPON_GRENADES && kind != WEAPON_FLAMETHROWER) return;
    rl_ach_event(names[kind]);
    ach.weapons |= kind;
    if (ach.weapons == (WEAPON_BAZOOKA | WEAPON_GRENADES | WEAPON_FLAMETHROWER)) rl_ach_event("weapon_all");
}

static void ach_track(void) {
    uint8_t mode = cyc_mod_peek(RNA_RAM_MODE);
    uint8_t stage = cyc_mod_peek(RNA_RAM_STAGE);
    uint8_t lives = cyc_mod_peek(RNA_RAM_LIVES);
    uint8_t pow = cyc_mod_peek(RNA_RAM_POW);
    uint32_t score = read_score();
    if (!ach.ready) { ach_snapshot(); return; }

    if (mode == MODE_INTRO && ach.mode != MODE_INTRO) {           /* a new game */
        ach.game_deaths = ach.stage_deaths = ach.stage_pow_used = 0;
        ach.weapons = 0;
        ach.game_tracked = 1;
    }
    if (mode == MODE_PLAY && ach.mode == MODE_PLAY) {
        if (lives < ach.lives) { ach.stage_deaths++; ach.game_deaths++; }
        if (pow > ach.pow) ach_weapon(cyc_mod_peek(RNA_RAM_WEAPON));
        else if (pow + 1 == ach.pow && lives == ach.lives) ach.stage_pow_used = 1;
    }
    if (mode != MODE_DEMO && score > ach.score && score - ach.score <= 50000u) {
        if (score >= 50000u && ach.score < 50000u) rl_ach_event("score_50k");
        if (score >= 100000u && ach.score < 100000u) rl_ach_event("score_100k");
    }
    if (mode == MODE_CLEAR && ach.mode == MODE_PLAY && ach.play_stage < 6) {
        static const char *const clears[6] = { "stage1_clear", "stage2_clear", "stage3_clear",
                                               "stage4_clear", "stage5_clear", "stage6_clear" };
        rl_ach_event(clears[ach.play_stage]);
        if (!ach.stage_deaths) rl_ach_event("stage_no_death");
        if (!ach.stage_pow_used) rl_ach_event("stage_knife_only");
        if (lives == 1) rl_ach_event("stage_last_life");
        if (ach.play_stage == 5) {
            if (ach.game_tracked && !ach.game_deaths) rl_ach_event("game_no_death");
            rl_ach_lboard(1, (int32_t)score);
        }
        ach.stage_deaths = ach.stage_pow_used = 0;
    }
    if (mode == MODE_GAME_OVER && ach.mode == MODE_PLAY) rl_ach_lboard(1, (int32_t)score);

    ach.mode = mode;
    ach.stage = stage;
    if (mode == MODE_PLAY) ach.play_stage = stage;
    ach.lives = lives;
    ach.pow = pow;
    ach.score = score;
    ach_presence(mode, stage, lives);
}

/* ---- host callbacks ---- */
static void power_on(void *ctx) {
    (void)ctx;
    powered = 1;
    frame_counter = 0;
    apply_flicker();
    if (!ach.connected) {
        ach.connected = 1;
        rl_ach_set_info("rushnattackrecomp", CYC_BUILD_VERSION);
        rl_ach_init("", NULL, NULL);
        atexit(rl_ach_shutdown);
    }
    ach.ready = 0;
    ach.game_tracked = 0;
    ach_casual_check();
}

static void frame_begin(void *ctx) {
    (void)ctx;
    frame_counter++;
    rl_ach_frame();
    if (cyc_mod_isolated()) return;
    ach_track();
    apply_cheats();
    /* the cheats may have raised lives or ammunition: compare against that */
    ach.lives = cyc_mod_peek(RNA_RAM_LIVES);
    ach.pow = cyc_mod_peek(RNA_RAM_POW);
}

static void state_loaded(void *ctx) {
    (void)ctx;
    apply_flicker();
    rl_ach_save_loaded();
    if (!ach.casual) {
        ach.casual = 1;
        rl_ach_casual("save_state");
    }
    ach.ready = 0;
    ach.game_tracked = 0;
}

static void input(void *ctx, uint8_t buttons[2]) {
    (void)ctx;
    if (!settings[OPT_TURBO]) return;
    /* 2 frames pressed, 2 released: about 15 presses a second. */
    if (frame_counter & 2) {
        buttons[0] &= (uint8_t)~RNA_PAD_B;
        buttons[1] &= (uint8_t)~RNA_PAD_B;
    }
}

static int set_option(int which, int on) {
    settings[which] = on ? 1 : 0;
    if (which == OPT_FLICKER) apply_flicker();
    if (powered) ach_casual_check();
    return 1;
}

static void load_setting(void *ctx, const char *key, const char *value) {
    (void)ctx;
    for (int i = 0; i < OPT_COUNT; i++)
        if (!strcmp(key, keys[i])) settings[i] = atoi(value) != 0;
}

static void save_settings(void *ctx, FILE *f) {
    (void)ctx;
    for (int i = 0; i < OPT_COUNT; i++) fprintf(f, "%s = %d\n", keys[i], settings[i]);
}

static bool option(void *ctx, const char *name, const char *value) {
    (void)ctx;
    for (int i = 0; i < OPT_COUNT; i++) {
        if (strcmp(name, flags[i])) continue;
        if (!strcmp(value, "on")) return set_option(i, 1);
        if (!strcmp(value, "off")) return set_option(i, 0);
        return false;
    }
    return false;
}

static const CycHostOption options[OPT_COUNT] = {
    { "--no-flicker", true, "on|off: draw every sprite (no 8-per-line flicker)" },
    { "--infinite-lives", true, "on|off: lives never run out" },
    { "--infinite-pow", true, "on|off: special weapon ammunition never runs out" },
    { "--turbo-b", true, "on|off: holding B attacks repeatedly" },
};

#ifdef CYC_WITH_RECOMP_UI
static const RecompRuntimeUiItem menu_items[OPT_COUNT] = {
    { .key = "rna.no_flicker", .section = "Enhancements", .label = "No sprite flicker",
      .description = "Draws every sprite, without the NES limit of 8 per line. Only the picture changes.",
      .type = RECOMP_RUNTIME_UI_BOOL, .minimum = 0, .maximum = 1, .step = 1 },
    { .key = "rna.infinite_lives", .section = "Enhancements", .label = "Infinite lives",
      .description = "You never run out of lives. Achievements count as Casual.",
      .type = RECOMP_RUNTIME_UI_BOOL, .minimum = 0, .maximum = 1, .step = 1 },
    { .key = "rna.infinite_pow", .section = "Enhancements", .label = "Infinite special weapon",
      .description = "A weapon you pick up never runs out, but you still lose it when you die. Achievements count as Casual.",
      .type = RECOMP_RUNTIME_UI_BOOL, .minimum = 0, .maximum = 1, .step = 1 },
    { .key = "rna.turbo_b", .section = "Enhancements", .label = "Auto attack",
      .description = "Hold B to keep attacking with the knife.",
      .type = RECOMP_RUNTIME_UI_BOOL, .minimum = 0, .maximum = 1, .step = 1 },
};

static int menu_index(const RecompRuntimeUiItem *item) {
    if (!item || !item->key) return -1;
    for (int i = 0; i < OPT_COUNT; i++)
        if (!strcmp(item->key, menu_items[i].key)) return i;
    return -1;
}
static int menu_get(void *ctx, const RecompRuntimeUiItem *item, int *out) {
    (void)ctx;
    int i = menu_index(item);
    if (i < 0) return 0;
    *out = settings[i];
    return 1;
}
static int menu_set(void *ctx, const RecompRuntimeUiItem *item, int value) {
    (void)ctx;
    int i = menu_index(item);
    return i < 0 ? 0 : set_option(i, value);
}
static int menu_enabled(void *ctx, const RecompRuntimeUiItem *item) {
    (void)ctx;
    return menu_index(item) >= 0;
}
static const RecompRuntimeUiCallbacks menu_callbacks = {
    .get_value = menu_get, .set_value = menu_set, .is_enabled = menu_enabled };
#endif

const CycHostExtras *cyc_host_extras(void) {
    static CycHostExtras host;
    static int initialized;
    if (!initialized) {
        initialized = 1;
        host.power_on = power_on;
        host.frame_begin = frame_begin;
        host.state_loaded = state_loaded;
        host.input = input;
        host.load_setting = load_setting;
        host.save_settings = save_settings;
        host.options = options;
        host.option_count = OPT_COUNT;
        host.option = option;
#ifdef CYC_WITH_RECOMP_UI
        host.menu_items = menu_items;
        host.menu_item_count = OPT_COUNT;
        host.menu_callbacks = &menu_callbacks;
#endif
    }
    return &host;
}
