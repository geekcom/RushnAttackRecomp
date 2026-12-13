/*
 * rna_host.c - Rush'n Attack (USA) enhancements for the NESRecomp cycle host.
 *
 *   No flicker        presents the frame's background plus all 64 OAM sprites,
 *                     without the console's 8-sprites-per-line limit. The
 *                     machine itself is untouched (presentation only).
 *   Infinite lives    keeps the lives counter ($054E) at 3 or more.
 *   Infinite POW      while a special weapon is held ($051C > 0), keeps its
 *                     ammunition at 9. The weapon is still lost on death.
 *   Turbo B           holding B (knife) presses it repeatedly.
 *
 * RAM addresses were found on the USA cartridge (CRC32 DE25B90F) by comparing
 * headless RAM snapshots with on-screen values; see tools/ramfind.py.
 */
#include "cyc_host_extras.h"
#include "cyc_core.h"
#include "cyc_mod.h"
#include "cyc_render.h"
#ifdef CYC_WITH_RECOMP_UI
#include "recomp_runtime_ui.h"
#endif
#include <stdlib.h>
#include <string.h>

#define RNA_RAM_LIVES 0x054E
#define RNA_RAM_POW   0x051C
#define RNA_PAD_B     0x40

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
    if (settings[OPT_LIVES]) {
        uint8_t lives = cyc_mod_peek(RNA_RAM_LIVES);
        if (lives < 3) cyc_mod_poke(RNA_RAM_LIVES, 3);
    }
    if (settings[OPT_POW]) {
        uint8_t pow = cyc_mod_peek(RNA_RAM_POW);
        if (pow > 0 && pow < 9) cyc_mod_poke(RNA_RAM_POW, 9);
    }
}

/* ---- host callbacks ---- */
static void power_on(void *ctx) {
    (void)ctx;
    powered = 1;
    frame_counter = 0;
    apply_flicker();
}

static void frame_begin(void *ctx) {
    (void)ctx;
    frame_counter++;
    apply_cheats();
}

static void state_loaded(void *ctx) {
    (void)ctx;
    apply_flicker();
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
    { .key = "rna.no_flicker", .section = "Melhorias", .label = "Sem piscar (todos os sprites)",
      .description = "Desenha todos os sprites, sem o limite de 8 por linha do NES. So muda a imagem.",
      .type = RECOMP_RUNTIME_UI_BOOL, .minimum = 0, .maximum = 1, .step = 1 },
    { .key = "rna.infinite_lives", .section = "Melhorias", .label = "Vidas infinitas",
      .description = "O contador de vidas nunca chega ao fim.",
      .type = RECOMP_RUNTIME_UI_BOOL, .minimum = 0, .maximum = 1, .step = 1 },
    { .key = "rna.infinite_pow", .section = "Melhorias", .label = "Arma especial infinita",
      .description = "Com uma arma POW na mao, a municao fica em 9. Ela ainda se perde ao morrer.",
      .type = RECOMP_RUNTIME_UI_BOOL, .minimum = 0, .maximum = 1, .step = 1 },
    { .key = "rna.turbo_b", .section = "Melhorias", .label = "Tiro automatico (B)",
      .description = "Segurar B ataca repetidamente com a faca.",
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
