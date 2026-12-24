/*
 * ESPectrum on the Game & Watch (Retro-Go SD): the core's entry, frame
 * loop, picture, sound, buttons, on-screen keyboard and save states.
 *
 * Copyright (c) 2026 julenvitoria. GPL-3.0-or-later, as ESPectrum.
 */
#include <stdio.h>
#include <string.h>
#include <string>

extern "C" {
#include "common.h"
#include "gw_lcd.h"
#include "gw_audio.h"
#include "gw_malloc.h"
#include "rom_manager.h"
#include "odroid_system.h"
#include "odroid_overlay.h"
#include "odroid_settings.h"
#include "appid.h"
#include "rg_storage.h"
#include "gw_core_i18n.h"
#include "gw_core_bridge.h"   /* last: its macros rewrite ACTIVE_FILE, common_emu_state */
}

#include "ESPectrum.h"
#include "ESPConfig.h"
#include "MemESP.h"
#include "Ports.h"
#include "Video.h"
#include "cpuESP.h"
#include "Snapshot.h"
#include "Tape.h"
#include "FileUtils.h"
#include "Z80_JLS/z80.h"
#include "gw_port.h"
#include "gw_keys.h"
#include "gw_osd.h"

#define SAMPLE_RATE 31200   /* ESPectrum makes 31,250 Hz; the SAI's nearest */

const char *gw_sd_root = "";

/* ------------------------------------------------------------------ */
/* What ESPectrum's sources need from the platform                     */
/* ------------------------------------------------------------------ */

void *gw_heap_caps_malloc(size_t size, uint32_t) { return ram_malloc(size); }
void *gw_heap_caps_calloc(size_t n, size_t size, uint32_t) { return ram_calloc(n, size); }
void gw_heap_caps_free(void *) {}   /* the RAM pool is a bump: nothing to give back */

int64_t esp_timer_get_time(void) { return (int64_t)HAL_GetTick() * 1000; }

extern "C" int access(const char *path, int mode) {
    (void)path; (void)mode;
    return -1;              /* tapes are read only here */
}

/* fscanf for the one use in Z80_JLS.cpp (the tape index): %s and %d. */
#include <stdarg.h>
extern "C" int fscanf(FILE *f, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = 0;
    for (const char *p = fmt; *p; p++) {
        if (*p != '%') continue;
        char conv = *++p;
        int c;
        do { c = fgetc(f); } while (c == ' ' || c == '\t' || c == '\n' || c == '\r');
        if (c == EOF) { va_end(ap); return n ? n : EOF; }
        if (conv == 's') {
            char *d = va_arg(ap, char *);
            int k = 0;
            while (c != EOF && c != ' ' && c != '\t' && c != '\n' && c != '\r') { if (k < 63) d[k++] = (char)c; c = fgetc(f); }
            d[k] = 0;
        } else if (conv == 'd') {
            int *d = va_arg(ap, int *), neg = 0, v = 0, digits = 0;
            if (c == '-') { neg = 1; c = fgetc(f); }
            while (c >= '0' && c <= '9') { v = v * 10 + (c - '0'); digits++; c = fgetc(f); }
            if (!digits) { va_end(ap); return n; }
            *d = neg ? -v : v;
        } else {
            break;
        }
        n++;
    }
    va_end(ap);
    return n;
}

/* <base>/<name>, made if missing. Everything of the core goes under
 * /data/zxspectrum (config.h: ODROID_BASE_PATH_SAVES/_CONFIG/_TEMP are all
 * /data; the firmware never makes a /cache of its own). */
static std::string zx_dir(const char *base, const char *name = "espectrum") {
    if (!rg_storage_exists(base))
        rg_storage_mkdir(base);
    std::string d = std::string(base) + "/" + name;
    if (!rg_storage_exists(d.c_str()))
        rg_storage_mkdir(d.c_str());
    return d;
}

/* The tape code writes an index of the tape's blocks here (tapinfo). */
std::string gw_tmp_dir(void) {
    std::string d = zx_dir(ODROID_BASE_PATH_TEMP, "zxspectrum") + "/tmp";
    if (!rg_storage_exists(d.c_str()))
        rg_storage_mkdir(d.c_str());
    return d;
}

void gw_frame_hook(void) { wdog_refresh(); }

/* ------------------------------------------------------------------ */
/* Messages                                                            */
/* ------------------------------------------------------------------ */

static char s_msg[48];
static uint32_t s_msg_until;

void gw_message(const char *msg, int level) {
    (void)level;
    printf("zx: %s\n", msg);
    strncpy(s_msg, msg, sizeof(s_msg) - 1);
    s_msg[sizeof(s_msg) - 1] = 0;
    s_msg_until = HAL_GetTick() + 2500;
}

/* ------------------------------------------------------------------ */
/* On-screen keyboard                                                  */
/* ------------------------------------------------------------------ */

enum { ZXC_BLACK = 0, ZXC_BLUE = 1, ZXC_WHITE = 7, ZXC_BGREEN = 12, ZXC_BCYAN = 13, ZXC_BYELLOW = 14, ZXC_BWHITE = 15 };

static bool s_kbd_open;
static int s_kbd_sel = 10 * 2 + 9;    /* starts on ENTER */
static bool s_caps_latched, s_sym_latched;
static int s_kbd_key = -1;            /* key held through A */

#define KBD_Y 180
#define KEY_W 32
#define KEY_H 15

static void kbd_draw(uint8_t *fb) {
    gw_fill(fb, 0, KBD_Y - 1, GW_ZX_W, 4 * KEY_H + 1, ZXC_BLACK);
    for (int i = 0; i < 40; i++) {
        int x = (i % 10) * KEY_W, y = KBD_Y + (i / 10) * KEY_H;
        uint8_t bg = ZXC_WHITE;
        if ((i == ZX_KEY_CAPS && s_caps_latched) || (i == ZX_KEY_SYM && s_sym_latched)) bg = ZXC_BGREEN;
        if (i == s_kbd_key) bg = ZXC_BYELLOW;
        if (i == s_kbd_sel) bg = s_kbd_key == i ? ZXC_BYELLOW : ZXC_BCYAN;
        gw_fill(fb, x + 1, y + 1, KEY_W - 2, KEY_H - 2, bg);
        const char *l = zx_keys[i].label;
        int len = (int)strlen(l);
        gw_draw_text(fb, x + (KEY_W - len * 8) / 2, y + 4, l, ZXC_BLACK, -1);
    }
}

/* ------------------------------------------------------------------ */
/* Options (PAUSE/SET menu)                                            */
/* ------------------------------------------------------------------ */

/* Retro-Go's setting "zx_model" keeps a model by its place here: only add at
 * the end (v0.1.0 had the first four). The menu shows gw_models' order. */
static const char *const k_model_ids[] = { "48K", "128K", "+2A", "Pentagon", "+2", "+3" };
#define N_MODEL_IDS (int)(sizeof(k_model_ids) / sizeof(k_model_ids[0]))
#define N_MODELS gw_model_count
#define k_models gw_models

static void game_cfg_save(void);

static int s_model;          /* for tapes; snapshots say their own */
static int s_joy;
static int s_key_a = ZX_KEY_ENTER;      /* A (B fires), per game */
static int s_key_time = ZX_KEY_SPACE;   /* TIME, per game */
static int s_zoom;           /* 0: with the border, 1: picture stretched */
static char s_zoom_value[16];
static int s_fast_tape = 1;  /* .tzx: run the tape at top speed */
static char s_fast_value[8];
static int s_icon = 1;       /* the load icon */
static char s_icon_value[8];
static char s_model_value[12];
static bool s_model_changed;

static const gw_i18n_entry_t i18n_model[] = {
    { "en", "Model (tapes)" }, { "es", "Modelo (cintas)" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_no_rom[] = {
    { "en", "Spectrum ROM not found in /bios/zxspectrum/ (see README)" },
    { "es", "Falta la ROM del Spectrum en /bios/zxspectrum/ (ver README)" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_fast[] = {
    { "en", "Fast tape loading" }, { "es", "Carga rapida de cintas" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_icon[] = {
    { "en", "Load icon" }, { "es", "Icono de carga" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_yes[] = { { "en", "Yes" }, { "es", "Si" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_no[] = { { "en", "No" }, { "es", "No" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_hint[] = {
    { "en", "GAME: menu" }, { "es", "GAME: menu" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_no_game[] = {
    { "en", "Could not load the game" }, { "es", "No se pudo cargar el juego" }, GW_I18N_END };

static void model_value(void) { snprintf(s_model_value, sizeof(s_model_value), "%s", k_models[s_model]); }

static bool model_cb(odroid_dialog_choice_t *o, odroid_dialog_event_t ev, uint32_t) {
    if (ev == ODROID_DIALOG_PREV || ev == ODROID_DIALOG_NEXT) {
        s_model = (s_model + (ev == ODROID_DIALOG_NEXT ? 1 : N_MODELS - 1)) % N_MODELS;
        for (int i = 0; i < N_MODEL_IDS; i++)
            if (!strcmp(k_model_ids[i], k_models[s_model]))
                odroid_settings_app_int32_set("zx_model", i);
        s_model_changed = true;
    }
    model_value();
    strcpy(o->value, s_model_value);
    return ev == ODROID_DIALOG_ENTER;
}

/* Per game: /data/zxspectrum/cfg/<game>.cfg ("joy N", "b N", "time N");
 * v0.0.2 kept them in /retro-go/espectrum/, still read.
 * The joystick type chosen last is also the default for new games. */
static std::string s_path;
static std::string game_cfg_name(void) {
    size_t sl = s_path.find_last_of('/');
    return (sl == std::string::npos ? s_path : s_path.substr(sl + 1)) + ".cfg";
}
static std::string game_cfg_path(void) {
    std::string d = zx_dir(ODROID_BASE_PATH_CONFIG, "zxspectrum") + "/cfg";
    if (!rg_storage_exists(d.c_str()))
        rg_storage_mkdir(d.c_str());
    return d + "/" + game_cfg_name();
}

static void game_cfg_load(void) {
    FILE *f = fopen(game_cfg_path().c_str(), "r");
    if (!f)
        f = fopen((std::string("/retro-go/espectrum/") + game_cfg_name()).c_str(), "r");
    if (!f)
        return;
    char line[32];
    while (fgets(line, sizeof(line), f)) {
        char k[8];
        int v;
        if (sscanf(line, "%7s %d", k, &v) != 2) continue;
        if (!strcmp(k, "joy") && v >= 0 && v < N_JOY_OPT) s_joy = v;
        else if ((!strcmp(k, "a") || !strcmp(k, "b")) && v >= 0 && v < 40) s_key_a = v;   /* "b": v0.0.2 */
        else if (!strcmp(k, "time") && v >= 0 && v < 40) s_key_time = v;
    }
    fclose(f);
}

static void game_cfg_save(void) {
    if (s_path.empty())
        return;
    FILE *f = fopen(game_cfg_path().c_str(), "w");
    if (!f)
        return;
    fprintf(f, "joy %d\na %d\ntime %d\n", s_joy, s_key_a, s_key_time);
    fclose(f);
}

static const gw_i18n_entry_t i18n_screen[] = {
    { "en", "Screen" }, { "es", "Pantalla" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_border[] = {
    { "en", "With border" }, { "es", "Con borde" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_zoomed[] = {
    { "en", "Stretched" }, { "es", "Ampliada" }, GW_I18N_END };

static bool zoom_cb(odroid_dialog_choice_t *o, odroid_dialog_event_t ev, uint32_t) {
    if (ev == ODROID_DIALOG_PREV || ev == ODROID_DIALOG_NEXT || ev == ODROID_DIALOG_ENTER) {
        s_zoom = !s_zoom;
        odroid_settings_app_int32_set("zx_zoom", s_zoom);
    }
    snprintf(s_zoom_value, sizeof(s_zoom_value), "%s", gw_i18n(s_zoom ? i18n_zoomed : i18n_border));
    strcpy(o->value, s_zoom_value);
    return false;
}

static bool fast_cb(odroid_dialog_choice_t *o, odroid_dialog_event_t ev, uint32_t) {
    if (ev == ODROID_DIALOG_PREV || ev == ODROID_DIALOG_NEXT || ev == ODROID_DIALOG_ENTER) {
        s_fast_tape = !s_fast_tape;
        odroid_settings_app_int32_set("zx_fasttape", s_fast_tape);
    }
    snprintf(s_fast_value, sizeof(s_fast_value), "%s", gw_i18n(s_fast_tape ? i18n_yes : i18n_no));
    strcpy(o->value, s_fast_value);
    return false;
}

static bool icon_cb(odroid_dialog_choice_t *o, odroid_dialog_event_t ev, uint32_t) {
    if (ev == ODROID_DIALOG_PREV || ev == ODROID_DIALOG_NEXT || ev == ODROID_DIALOG_ENTER) {
        s_icon = !s_icon;
        odroid_settings_app_int32_set("zx_loadicon", s_icon);
    }
    snprintf(s_icon_value, sizeof(s_icon_value), "%s", gw_i18n(s_icon ? i18n_yes : i18n_no));
    strcpy(o->value, s_icon_value);
    return false;
}

/* ------------------------------------------------------------------ */
/* Picture                                                             */
/* ------------------------------------------------------------------ */

static void set_palette(void) {
    uint32_t clut[32];
    for (int i = 0; i < 32; i++)
        clut[i] = gw_zx_palette[i < 17 ? i : 0];
    lcd_set_clut(clut, 32);
}

static void present(uint8_t *fb) {
    if (s_zoom) gw_video_present_zoom(fb);
    else gw_video_present(fb);
}

static void draw(uint8_t *fb) {
    present(fb);
    if (s_kbd_open)
        kbd_draw(fb);
    else if (s_icon && !gw_osd_is_open())
        gw_draw_load_icon(fb, gw_load_activity());
    gw_osd_draw(fb);
    if (s_msg[0] && (int32_t)(s_msg_until - HAL_GetTick()) > 0) {
        int len = (int)strlen(s_msg);
        int x = (GW_ZX_W - len * 8) / 2;
        gw_fill(fb, x - 2, 2, len * 8 + 4, 12, ZXC_BLUE);
        gw_draw_text(fb, x, 4, s_msg, ZXC_BWHITE, -1);
    } else {
        s_msg[0] = 0;
    }
}

static void repaint(void) {
    draw((uint8_t *)lcd_get_active_buffer());
    common_ingame_overlay();
}

/* ------------------------------------------------------------------ */
/* Sound                                                               */
/* ------------------------------------------------------------------ */

static int s_audio_len;
static int32_t s_dc;          /* DC blocker state (the beeper is 0..255, never negative) */

static void audio_restart(void) {
    s_audio_len = ESPectrum::samplesPerFrame;
    common_emu_state.frame_time_10us = (uint16_t)((s_audio_len * 100000 + SAMPLE_RATE / 2) / SAMPLE_RATE);
    audio_start_playing(s_audio_len);
}

void gw_machine_changed(void) {
    if (s_audio_len && s_audio_len != ESPectrum::samplesPerFrame)
        audio_restart();
}

static void submit_audio(bool silent) {
    if (common_emu_sound_loop_is_muted())
        return;
    int16_t *buf = (int16_t *)audio_get_active_buffer();
    int len = audio_get_buffer_length();
    if (!buf || !len)
        return;
    int n = ESPectrum::samplesPerFrame;
    int vol = common_emu_sound_get_volume();
    for (int i = 0; i < len; i++) {
        int32_t x = silent ? s_dc : (int32_t)ESPectrum::audioBuffer[i < n ? i : n - 1] << 8;   /* 0..65280 */
        s_dc += (x - s_dc) >> 9;                                                 /* slow average */
        int32_t y = ((x - s_dc) * 3 / 2 * vol) >> 8;   /* x1.5: the beeper alone is 97/255 */
        if (y > 32767) y = 32767;
        if (y < -32768) y = -32768;
        buf[i] = (int16_t)y;
    }
}

/* ------------------------------------------------------------------ */
/* Buttons                                                             */
/* ------------------------------------------------------------------ */

static odroid_gamepad_state_t s_prev;

static inline void key_down(int k) { Ports::port[zx_keys[k].row] &= ~(1 << zx_keys[k].bit); }

static void joystick_keys(bool up, bool down, bool left, bool right, bool fire) {
    switch (s_joy) {
    case JOY_OPT_KEMPSTON: {
        uint8_t v = 0;
        if (right) v |= 1;
        if (left) v |= 2;
        if (down) v |= 4;
        if (up) v |= 8;
        if (fire) v |= 16;
        Ports::port[0x1f] = v;
        break;
    }
    case JOY_OPT_SINCLAIR:          /* 6 left, 7 right, 8 down, 9 up, 0 fire */
        if (left) key_down(zx_key_find("6"));
        if (right) key_down(zx_key_find("7"));
        if (down) key_down(zx_key_find("8"));
        if (up) key_down(zx_key_find("9"));
        if (fire) key_down(zx_key_find("0"));
        break;
    case JOY_OPT_CURSOR:            /* 5 left, 6 down, 7 up, 8 right, 0 fire */
        if (left) key_down(zx_key_find("5"));
        if (down) key_down(zx_key_find("6"));
        if (up) key_down(zx_key_find("7"));
        if (right) key_down(zx_key_find("8"));
        if (fire) key_down(zx_key_find("0"));
        break;
    case JOY_OPT_QAOP:
        if (up) key_down(zx_key_find("Q"));
        if (down) key_down(zx_key_find("A"));
        if (left) key_down(zx_key_find("O"));
        if (right) key_down(zx_key_find("P"));
        if (fire) key_down(ZX_KEY_SPACE);
        break;
    }
}

#define PRESSED(js, b) ((js).values[b] && !s_prev.values[b])

/* ------------------------------------------------------------------ */
/* The core's menu (gw_osd.cpp)                                        */
/* ------------------------------------------------------------------ */

static void osd_settings_changed(void) {
    odroid_settings_app_int32_set("zx_joy", s_joy);   /* also the default for new games */
    game_cfg_save();
}
static void osd_open_keyboard(void) { s_kbd_open = true; s_kbd_key = -1; }
static void osd_restart(const char *model) {
    Tape::Stop();
    gw_load_file(s_path, model);
    audio_restart();
}
struct ScanCtx { void (*cb)(const char *, void *); void *ctx; };
static int osd_scan_cb(const rg_scandir_t *f, void *arg) {
    ScanCtx *c = (ScanCtx *)arg;
    c->cb(f->basename, c->ctx);
    wdog_refresh();
    return RG_SCANDIR_CONTINUE;
}
static void osd_scan_dir(const char *dir, void (*cb)(const char *, void *), void *ctx) {
    ScanCtx c = { cb, ctx };
    rg_storage_scandir(dir, &osd_scan_cb, &c, RG_SCANDIR_FILES);
}
static GwOsdHost s_osd_host;
static bool s_osd_dirty;           /* the menu must be drawn again */

static void osd_open(void) {
    s_osd_host.spanish = !strcmp(gw_i18n(i18n_yes), "Si");
    s_osd_host.game_path = s_path.c_str();
    s_osd_host.joy = &s_joy;
    s_osd_host.key_a = &s_key_a;
    s_osd_host.key_time = &s_key_time;
    s_osd_host.settings_changed = &osd_settings_changed;
    s_osd_host.open_keyboard = &osd_open_keyboard;
    s_osd_host.restart = &osd_restart;
    s_osd_host.scan_dir = &osd_scan_dir;
    s_kbd_open = false;
    gw_osd_open(&s_osd_host);
    s_osd_dirty = true;
}

/* The D-pad in the menu and on the keyboard repeats like a computer's
 * keys: the press at once, then after 400 ms one every 90 ms. Returns the
 * ODROID_INPUT_* directions that fire this frame, as bits. */
static uint32_t s_rep_at[4];
static unsigned dpad_fire(const odroid_gamepad_state_t &js) {
    unsigned fire = 0;
    uint32_t now = HAL_GetTick();
    for (int d = ODROID_INPUT_UP; d <= ODROID_INPUT_LEFT; d++) {
        if (PRESSED(js, d)) {
            fire |= 1u << d;
            s_rep_at[d] = now + 400;
        } else if (js.values[d] && (int32_t)(now - s_rep_at[d]) >= 0) {
            fire |= 1u << d;
            s_rep_at[d] = now + 90;
        }
    }
    return fire;
}

static void osd_input(const odroid_gamepad_state_t &js) {
    static const int dirs[][2] = {
        { ODROID_INPUT_UP, OSD_UP }, { ODROID_INPUT_DOWN, OSD_DOWN },
        { ODROID_INPUT_LEFT, OSD_LEFT }, { ODROID_INPUT_RIGHT, OSD_RIGHT },
    };
    unsigned fire = dpad_fire(js);
    for (auto &d : dirs)
        if ((fire & (1u << d[0])) && gw_osd_is_open()) {
            gw_osd_key(d[1]);
            s_osd_dirty = true;
        }
    /* B goes in / does it, A goes back (the user's choice) */
    if (PRESSED(js, ODROID_INPUT_B) && gw_osd_is_open()) { gw_osd_key(OSD_A); s_osd_dirty = true; }
    if (PRESSED(js, ODROID_INPUT_A) && gw_osd_is_open()) { gw_osd_key(OSD_B); s_osd_dirty = true; }
}

static void input(const odroid_gamepad_state_t &js) {
    for (int i = 0; i < 8; i++)
        Ports::port[i] = 0xff;
    Ports::port[0x1f] = 0;

    /* GAME (and a Zelda unit's SELECT) opens and closes the menu, or closes
       the keyboard; a Zelda unit's START opens the keyboard at once. */
    if (PRESSED(js, ODROID_INPUT_START) || PRESSED(js, ODROID_INPUT_Y)) {
        if (gw_osd_is_open()) gw_osd_key(OSD_MENU);
        else if (s_kbd_open) s_kbd_open = false;
        else osd_open();
        s_prev = js;
        return;
    }
    if (PRESSED(js, ODROID_INPUT_X)) {
        if (gw_osd_is_open()) gw_osd_key(OSD_MENU);
        s_kbd_open = !s_kbd_open;
        s_kbd_key = -1;
    }

    if (gw_osd_is_open()) {
        osd_input(js);
    } else if (s_kbd_open) {
        int row = s_kbd_sel / 10, col = s_kbd_sel % 10;
        unsigned fire = dpad_fire(js);
        if (fire & (1u << ODROID_INPUT_UP)) row = (row + 3) % 4;
        if (fire & (1u << ODROID_INPUT_DOWN)) row = (row + 1) % 4;
        if (fire & (1u << ODROID_INPUT_LEFT)) col = (col + 9) % 10;
        if (fire & (1u << ODROID_INPUT_RIGHT)) col = (col + 1) % 10;
        s_kbd_sel = row * 10 + col;
        /* B presses the key chosen (held while B is held: the Spectrum
           repeats it), A is DELETE (CAPS SHIFT + 0), held the same way.
           GAME or START close the keyboard. */
        if (PRESSED(js, ODROID_INPUT_B)) {
            if (s_kbd_sel == ZX_KEY_CAPS) s_caps_latched = !s_caps_latched;
            else if (s_kbd_sel == ZX_KEY_SYM) s_sym_latched = !s_sym_latched;
            else s_kbd_key = s_kbd_sel;
        }
        if (s_kbd_key >= 0) {
            if (js.values[ODROID_INPUT_B]) {
                key_down(s_kbd_key);
                if (s_caps_latched) key_down(ZX_KEY_CAPS);
                if (s_sym_latched) key_down(ZX_KEY_SYM);
            } else {
                s_kbd_key = -1;               /* released: the shifts were for this key */
                s_caps_latched = s_sym_latched = false;
            }
        }
        if (js.values[ODROID_INPUT_A] && s_kbd_key < 0) {
            key_down(ZX_KEY_CAPS);
            key_down(zx_key_find("0"));
        }
    } else {
        joystick_keys(js.values[ODROID_INPUT_UP], js.values[ODROID_INPUT_DOWN],
                      js.values[ODROID_INPUT_LEFT], js.values[ODROID_INPUT_RIGHT],
                      js.values[ODROID_INPUT_B]);       /* B fires, as on an arcade */
        if (js.values[ODROID_INPUT_A]) key_down(s_key_a);
        if (js.values[ODROID_INPUT_SELECT]) key_down(s_key_time);
    }
    s_prev = js;
}

/* ------------------------------------------------------------------ */
/* Loading                                                             */
/* ------------------------------------------------------------------ */

static bool load_game(void) { return gw_load_file(s_path, k_models[s_model]); }

/* ------------------------------------------------------------------ */
/* Retro-Go hooks                                                      */
/* ------------------------------------------------------------------ */

static bool rg_save(const char *path) { return path && FileESP::save(path); }
static bool rg_load(const char *path) {
    bool ok = path && FileESP::load(path);
    if (ok) {
        gw_esp_extra_restore(path);
        audio_restart();
    }
    return ok;
}
static void *rg_screenshot(void) {
    lcd_wait_for_vblank();
    uint8_t *fb = (uint8_t *)lcd_get_active_buffer();
    present(fb);
    return fb;
}
static void rg_shutdown(void) {}
static void rg_sleep_wake(void) {
    odroid_audio_init(SAMPLE_RATE);
    audio_clear_buffers();
    audio_start_playing(s_audio_len);
}

/* A message box with OK, as odroid_overlay_alert (not on the core ABI). */
static void alert(const char *text) {
    static char line[2][64];
    const char *sp = strlen(text) > 40 ? strrchr(text, ' ') : NULL;
    while (sp && sp - text > 40) {
        const char *p = sp - 1;
        while (p > text && *p != ' ') p--;
        sp = p > text ? p : NULL;
    }
    int n = sp ? (int)(sp - text) : (int)strlen(text);
    snprintf(line[0], sizeof(line[0]), "%.*s", n, text);
    snprintf(line[1], sizeof(line[1]), "%s", sp ? sp + 1 : "");
    odroid_dialog_choice_t opts[] = {
        { 0, line[0], (char *)"", 1, NULL },
        { 1, line[1], (char *)"", 1, NULL },
        ODROID_DIALOG_CHOICE_LAST,
    };
    if (!line[1][0]) opts[1] = opts[2];
    odroid_overlay_dialog("ZX Spectrum", opts, 0, &repaint, (odroid_menu_flags_t)0);
}

/* ------------------------------------------------------------------ */
/* Entry                                                               */
/* ------------------------------------------------------------------ */

extern "C" void app_main_zx(uint8_t load_state, uint8_t start_paused, int8_t save_slot) {
    gw_core_bridge_init();

    if (start_paused) {
        common_emu_state.pause_after_frames = 2;
        odroid_audio_mute(true);
    } else {
        common_emu_state.pause_after_frames = 0;
    }
    lcd_set_refresh_rate(50);
    odroid_system_init(APPID_CORE, SAMPLE_RATE);
    odroid_system_emu_init(&rg_load, &rg_save, &rg_screenshot, &rg_shutdown, &rg_sleep_wake, NULL, NULL);

    lcd_setup_framebuffers(LCD_MODE_LUT8);
    lcd_clear_buffers();
    set_palette();

    s_model = gw_model_index(k_model_ids[odroid_settings_app_int32_get("zx_model", 0) % N_MODEL_IDS]);
    s_joy = odroid_settings_app_int32_get("zx_joy", 0) % N_JOY_OPT;
    s_fast_tape = odroid_settings_app_int32_get("zx_fasttape", 1) ? 1 : 0;
    s_icon = odroid_settings_app_int32_get("zx_loadicon", 1) ? 1 : 0;
    s_zoom = odroid_settings_app_int32_get("zx_zoom", 0) ? 1 : 0;
    snprintf(s_zoom_value, sizeof(s_zoom_value), "%s", gw_i18n(s_zoom ? i18n_zoomed : i18n_border));
    snprintf(s_fast_value, sizeof(s_fast_value), "%s", gw_i18n(s_fast_tape ? i18n_yes : i18n_no));
    snprintf(s_icon_value, sizeof(s_icon_value), "%s", gw_i18n(s_icon ? i18n_yes : i18n_no));
    model_value();
    odroid_dialog_choice_t options[] = {
        { 100, gw_i18n(i18n_model), s_model_value, 1, &model_cb },
        { 106, gw_i18n(i18n_screen), s_zoom_value, 1, &zoom_cb },
        { 102, gw_i18n(i18n_fast), s_fast_value, 1, &fast_cb },
        { 107, gw_i18n(i18n_icon), s_icon_value, 1, &icon_cb },
        ODROID_DIALOG_CHOICE_LAST,
    };

    s_path = (ACTIVE_FILE && ACTIVE_FILE->path[0]) ? ACTIVE_FILE->path : "";
    game_cfg_load();
    std::string ext = FileUtils::getLCaseExt(s_path);
    const char *first = (ext == "tap" || ext == "tzx") ? k_models[s_model] : "48K";
    gw_zx_setup(first);
    if (!gw_rom_available(GW_ROM_48K) && !gw_rom_available(GW_ROM_128K)) {
        alert(gw_i18n(i18n_no_rom));
    }

    if (load_state) {
        if (!odroid_system_emu_load_state(save_slot))
            load_game();
    } else if (!load_game()) {
        gw_message(gw_i18n(i18n_no_game), 3);
    }

    if (!s_msg[0])
        gw_message(gw_i18n(i18n_hint), 0);
    audio_restart();
    printf("zx: %s, %s, RAM free %u\n", s_path.c_str(), Config::arch.c_str(), (unsigned)ram_get_free_size());

    odroid_gamepad_state_t joystick;
    while (1) {
        wdog_refresh();
        bool draw_frame = common_emu_frame_loop();

        odroid_input_read_gamepad(&joystick);
        common_emu_input_loop(&joystick, options, &repaint);
        common_emu_input_loop_handle_turbo(&joystick);
        if (s_model_changed) {
            s_model_changed = false;
            std::string e = FileUtils::getLCaseExt(s_path);
            if (e == "tap" || e == "tzx") {
                load_game();
                audio_restart();
            }
        }
        input(joystick);

        bool paused = gw_osd_is_open();     /* the machine waits under the menu */
        if (!paused)
            gw_run_frame();

        /* A tape playing in real time (.tzx): run more frames while ~14 ms
         * of the 20 ms frame are left, with the keys as they are. Only the
         * last one is shown and heard. */
        if (!paused && s_fast_tape && Tape::tapeStatus == TAPE_LOADING && !s_kbd_open) {
            uint32_t t0 = HAL_GetTick();
            for (int i = 0; i < 40 && Tape::tapeStatus == TAPE_LOADING && HAL_GetTick() - t0 < 14; i++) {
                wdog_refresh();
                gw_run_frame();
            }
        }

        /* Under the menu the picture changes only with a key (or a message):
           drawing it again every frame showed it half-drawn now and then. */
        if (draw_frame && (!paused || s_osd_dirty || s_msg[0])) {
            while (lcd_is_swap_pending())   /* never draw into the buffer on show */
                wdog_refresh();
            draw((uint8_t *)lcd_get_active_buffer());
            common_ingame_overlay();
            lcd_swap();
            s_osd_dirty = false;
        }

        submit_audio(paused);
        common_emu_sound_sync(false);
    }
}
