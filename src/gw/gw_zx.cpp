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

/* <base>/<name>, made if missing: the firmware's folders on the card
 * (config.h: /data for settings and saves, /cache for what can go). */
static std::string zx_dir(const char *base, const char *name = "espectrum") {
    if (!rg_storage_exists(base))
        rg_storage_mkdir(base);
    std::string d = std::string(base) + "/" + name;
    if (!rg_storage_exists(d.c_str()))
        rg_storage_mkdir(d.c_str());
    return d;
}

/* The tape code writes an index of the tape's blocks here (tapinfo). */
std::string gw_tmp_dir(void) { return zx_dir(ODROID_BASE_PATH "/cache"); }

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
/* Text with the Spectrum's own font (the ROM's character set)         */
/* ------------------------------------------------------------------ */

static const uint8_t *font(void) {
    int page = 0;
    if (Config::arch == "128K" || Config::arch == "Pentagon") page = 1;
    else if (Config::arch == "+2A") page = 3;
    return MemESP::rom[page] + 0x3D00;   /* characters 32..127, 8 bytes each */
}

static void draw_text(uint8_t *fb, int x, int y, const char *s, uint8_t ink, int paper) {
    const uint8_t *f = font();
    for (; *s; s++, x += 8) {
        unsigned char c = (unsigned char)*s;
        if (c < 32 || c > 127) c = '?';
        const uint8_t *g = f + (c - 32) * 8;
        for (int r = 0; r < 8; r++) {
            if (y + r < 0 || y + r >= GW_ZX_H) continue;
            uint8_t *d = fb + (y + r) * GW_ZX_W + x;
            for (int b = 0; b < 8; b++) {
                if (x + b < 0 || x + b >= GW_ZX_W) continue;
                if (g[r] & (0x80 >> b)) d[b] = ink;
                else if (paper >= 0) d[b] = (uint8_t)paper;
            }
        }
    }
}

static void fill(uint8_t *fb, int x, int y, int w, int h, uint8_t c) {
    for (int j = y; j < y + h; j++)
        memset(fb + j * GW_ZX_W + x, c, w);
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
    fill(fb, 0, KBD_Y - 1, GW_ZX_W, 4 * KEY_H + 1, ZXC_BLACK);
    for (int i = 0; i < 40; i++) {
        int x = (i % 10) * KEY_W, y = KBD_Y + (i / 10) * KEY_H;
        uint8_t bg = ZXC_WHITE;
        if ((i == ZX_KEY_CAPS && s_caps_latched) || (i == ZX_KEY_SYM && s_sym_latched)) bg = ZXC_BGREEN;
        if (i == s_kbd_key) bg = ZXC_BYELLOW;
        if (i == s_kbd_sel) bg = s_kbd_key == i ? ZXC_BYELLOW : ZXC_BCYAN;
        fill(fb, x + 1, y + 1, KEY_W - 2, KEY_H - 2, bg);
        const char *l = zx_keys[i].label;
        int len = (int)strlen(l);
        draw_text(fb, x + (KEY_W - len * 8) / 2, y + 4, l, ZXC_BLACK, -1);
    }
}

/* ------------------------------------------------------------------ */
/* Options (PAUSE/SET menu)                                            */
/* ------------------------------------------------------------------ */

static const char *k_models[] = { "48K", "128K", "+2A", "Pentagon" };
#define N_MODELS 4
enum { JOY_OPT_KEMPSTON, JOY_OPT_SINCLAIR, JOY_OPT_CURSOR, JOY_OPT_QAOP, N_JOY_OPT };

static void game_cfg_save(void);

static int s_model;          /* for tapes; snapshots say their own */
static int s_joy;
static int s_key_b = ZX_KEY_ENTER;      /* B, per game */
static int s_key_time = ZX_KEY_SPACE;   /* TIME, per game */
static char s_key_b_value[8], s_key_time_value[8];
static int s_zoom;           /* 0: with the border, 1: picture stretched */
static char s_zoom_value[16];
static int s_fast_tape = 1;  /* .tzx: run the tape at top speed */
static char s_fast_value[8];
static char s_model_value[12];
static char s_joy_value[24];
static bool s_model_changed;

static const gw_i18n_entry_t i18n_model[] = {
    { "en", "Model (tapes)" }, { "es", "Modelo (cintas)" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_joy[] = {
    { "en", "D-pad + A" }, { "es", "Cruceta + A" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_kempston[] = {
    { "en", "Kempston" }, { "es", "Kempston" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_sinclair[] = {
    { "en", "Sinclair 6789 0" }, { "es", "Sinclair 6789 0" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_cursor[] = {
    { "en", "Cursor 5678 0" }, { "es", "Cursor 5678 0" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_qaop[] = {
    { "en", "QAOP Space" }, { "es", "QAOP Espacio" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_no_rom[] = {
    { "en", "Spectrum ROM not found in /bios/zxspectrum/ (see README)" },
    { "es", "Falta la ROM del Spectrum en /bios/zxspectrum/ (ver README)" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_key_b[] = {
    { "en", "B button" }, { "es", "Boton B" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_key_time[] = {
    { "en", "TIME button" }, { "es", "Boton TIME" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_tape[] = {
    { "en", "Tape (A: insert)" }, { "es", "Cinta (A: meter)" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_fast[] = {
    { "en", "Fast tape loading" }, { "es", "Carga rapida de cintas" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_yes[] = { { "en", "Yes" }, { "es", "Si" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_no[] = { { "en", "No" }, { "es", "No" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_hint[] = {
    { "en", "GAME: keyboard" }, { "es", "GAME: teclado" }, GW_I18N_END };
static const gw_i18n_entry_t i18n_no_game[] = {
    { "en", "Could not load the game" }, { "es", "No se pudo cargar el juego" }, GW_I18N_END };

static void model_value(void) { snprintf(s_model_value, sizeof(s_model_value), "%s", k_models[s_model]); }
static void joy_value(void) {
    const gw_i18n_entry_t *t[] = { i18n_kempston, i18n_sinclair, i18n_cursor, i18n_qaop };
    snprintf(s_joy_value, sizeof(s_joy_value), "%s", gw_i18n(t[s_joy]));
}

static bool model_cb(odroid_dialog_choice_t *o, odroid_dialog_event_t ev, uint32_t) {
    if (ev == ODROID_DIALOG_PREV || ev == ODROID_DIALOG_NEXT) {
        s_model = (s_model + (ev == ODROID_DIALOG_NEXT ? 1 : N_MODELS - 1)) % N_MODELS;
        odroid_settings_app_int32_set("zx_model", s_model);
        s_model_changed = true;
    }
    model_value();
    strcpy(o->value, s_model_value);
    return ev == ODROID_DIALOG_ENTER;
}

static bool joy_cb(odroid_dialog_choice_t *o, odroid_dialog_event_t ev, uint32_t) {
    if (ev == ODROID_DIALOG_PREV || ev == ODROID_DIALOG_NEXT) {
        s_joy = (s_joy + (ev == ODROID_DIALOG_NEXT ? 1 : N_JOY_OPT - 1)) % N_JOY_OPT;
        odroid_settings_app_int32_set("zx_joy", s_joy);
        game_cfg_save();
    }
    joy_value();
    strcpy(o->value, s_joy_value);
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
        else if (!strcmp(k, "b") && v >= 0 && v < 40) s_key_b = v;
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
    fprintf(f, "joy %d\nb %d\ntime %d\n", s_joy, s_key_b, s_key_time);
    fclose(f);
}

static bool key_cb(odroid_dialog_choice_t *o, odroid_dialog_event_t ev, int *key, char *value) {
    if (ev == ODROID_DIALOG_PREV || ev == ODROID_DIALOG_NEXT) {
        *key = (*key + (ev == ODROID_DIALOG_NEXT ? 1 : 39)) % 40;
        game_cfg_save();
    }
    snprintf(value, 8, "%s", zx_keys[*key].label);
    strcpy(o->value, value);
    return false;
}
static bool key_b_cb(odroid_dialog_choice_t *o, odroid_dialog_event_t ev, uint32_t) {
    return key_cb(o, ev, &s_key_b, s_key_b_value);
}
static bool key_time_cb(odroid_dialog_choice_t *o, odroid_dialog_event_t ev, uint32_t) {
    return key_cb(o, ev, &s_key_time, s_key_time_value);
}

/* Tape: the .tap/.tzx files next to the game, to put side B or the next
 * part in. ← → choose, A puts it in. */
#define MAX_TAPES 48
static char s_tapes[MAX_TAPES][64];
static int s_ntapes, s_tape_sel = -1;
static char s_tape_value[20];

static int tape_scan_cb(const rg_scandir_t *f, void *) {
    std::string e = FileUtils::getLCaseExt(f->basename);
    if (s_ntapes < MAX_TAPES && (e == "tap" || e == "tzx") && strlen(f->basename) < 64)
        strcpy(s_tapes[s_ntapes++], f->basename);
    return RG_SCANDIR_CONTINUE;
}

static void tape_value(void) {
    const char *n = s_tape_sel >= 0 ? s_tapes[s_tape_sel] : "-";
    size_t len = strlen(n);
    if (len > 16) snprintf(s_tape_value, sizeof(s_tape_value), "%.7s..%s", n, n + len - 7);
    else snprintf(s_tape_value, sizeof(s_tape_value), "%s", n);
}

static bool tape_cb(odroid_dialog_choice_t *o, odroid_dialog_event_t ev, uint32_t) {
    std::string e = FileUtils::getLCaseExt(s_path);
    if (e != "tap" && e != "tzx") {
        strcpy(o->value, "-");
        return false;
    }
    size_t sl = s_path.find_last_of('/');
    std::string dir = s_path.substr(0, sl);
    if (s_tape_sel < 0) {                     /* first time: list the folder */
        s_ntapes = 0;
        rg_storage_scandir(dir.c_str(), &tape_scan_cb, NULL, RG_SCANDIR_FILES | RG_SCANDIR_SORT);
        std::string cur = Tape::tapeFileName;
        s_tape_sel = 0;
        for (int i = 0; i < s_ntapes; i++)
            if (cur == s_tapes[i]) s_tape_sel = i;
        if (!s_ntapes) s_tape_sel = -1;
    }
    if (s_ntapes) {
        if (ev == ODROID_DIALOG_PREV) s_tape_sel = (s_tape_sel + s_ntapes - 1) % s_ntapes;
        if (ev == ODROID_DIALOG_NEXT) s_tape_sel = (s_tape_sel + 1) % s_ntapes;
        if (ev == ODROID_DIALOG_ENTER) {
            bool ok = gw_insert_tape(dir + "/" + s_tapes[s_tape_sel]);
            gw_message(ok ? s_tapes[s_tape_sel] : "?", 0);
            tape_value();
            strcpy(o->value, s_tape_value);
            return ok;                        /* back to the game */
        }
    }
    tape_value();
    strcpy(o->value, s_tape_value);
    return false;
}

static const gw_i18n_entry_t i18n_restart[] = {
    { "en", "Restart the game" }, { "es", "Reiniciar el juego" }, GW_I18N_END };
static bool s_restart;

static bool restart_cb(odroid_dialog_choice_t *, odroid_dialog_event_t ev, uint32_t) {
    if (ev == ODROID_DIALOG_ENTER) {
        s_restart = true;
        return true;                       /* back to the game, which restarts */
    }
    return false;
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
    if (s_msg[0] && (int32_t)(s_msg_until - HAL_GetTick()) > 0) {
        int len = (int)strlen(s_msg);
        int x = (GW_ZX_W - len * 8) / 2;
        fill(fb, x - 2, 2, len * 8 + 4, 12, ZXC_BLUE);
        draw_text(fb, x, 4, s_msg, ZXC_BWHITE, -1);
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

static void submit_audio(void) {
    if (common_emu_sound_loop_is_muted())
        return;
    int16_t *buf = (int16_t *)audio_get_active_buffer();
    int len = audio_get_buffer_length();
    if (!buf || !len)
        return;
    int n = ESPectrum::samplesPerFrame;
    int vol = common_emu_sound_get_volume();
    for (int i = 0; i < len; i++) {
        int32_t x = (int32_t)ESPectrum::audioBuffer[i < n ? i : n - 1] << 8;   /* 0..65280 */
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

static void input(const odroid_gamepad_state_t &js) {
    for (int i = 0; i < 8; i++)
        Ports::port[i] = 0xff;
    Ports::port[0x1f] = 0;

    /* GAME opens and closes the keyboard (a Zelda unit's START too) */
    if (PRESSED(js, ODROID_INPUT_START) || PRESSED(js, ODROID_INPUT_X)) {
        s_kbd_open = !s_kbd_open;
        s_kbd_key = -1;
    }

    if (s_kbd_open) {
        int row = s_kbd_sel / 10, col = s_kbd_sel % 10;
        if (PRESSED(js, ODROID_INPUT_UP)) row = (row + 3) % 4;
        if (PRESSED(js, ODROID_INPUT_DOWN)) row = (row + 1) % 4;
        if (PRESSED(js, ODROID_INPUT_LEFT)) col = (col + 9) % 10;
        if (PRESSED(js, ODROID_INPUT_RIGHT)) col = (col + 1) % 10;
        s_kbd_sel = row * 10 + col;
        if (PRESSED(js, ODROID_INPUT_A)) {
            if (s_kbd_sel == ZX_KEY_CAPS) s_caps_latched = !s_caps_latched;
            else if (s_kbd_sel == ZX_KEY_SYM) s_sym_latched = !s_sym_latched;
            else s_kbd_key = s_kbd_sel;
        }
        if (s_kbd_key >= 0) {
            if (js.values[ODROID_INPUT_A]) {
                key_down(s_kbd_key);
                if (s_caps_latched) key_down(ZX_KEY_CAPS);
                if (s_sym_latched) key_down(ZX_KEY_SYM);
            } else {
                s_kbd_key = -1;               /* released: the shifts were for this key */
                s_caps_latched = s_sym_latched = false;
            }
        }
        if (PRESSED(js, ODROID_INPUT_B))
            s_kbd_open = false;
    } else {
        joystick_keys(js.values[ODROID_INPUT_UP], js.values[ODROID_INPUT_DOWN],
                      js.values[ODROID_INPUT_LEFT], js.values[ODROID_INPUT_RIGHT],
                      js.values[ODROID_INPUT_A]);
        if (js.values[ODROID_INPUT_B]) key_down(s_key_b);
        if (js.values[ODROID_INPUT_SELECT] || js.values[ODROID_INPUT_Y]) key_down(s_key_time);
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

    s_model = odroid_settings_app_int32_get("zx_model", 0) % N_MODELS;
    s_joy = odroid_settings_app_int32_get("zx_joy", 0) % N_JOY_OPT;
    s_fast_tape = odroid_settings_app_int32_get("zx_fasttape", 1) ? 1 : 0;
    s_zoom = odroid_settings_app_int32_get("zx_zoom", 0) ? 1 : 0;
    snprintf(s_zoom_value, sizeof(s_zoom_value), "%s", gw_i18n(s_zoom ? i18n_zoomed : i18n_border));
    snprintf(s_fast_value, sizeof(s_fast_value), "%s", gw_i18n(s_fast_tape ? i18n_yes : i18n_no));
    model_value();
    joy_value();
    odroid_dialog_choice_t options[] = {
        { 100, gw_i18n(i18n_model), s_model_value, 1, &model_cb },
        { 106, gw_i18n(i18n_screen), s_zoom_value, 1, &zoom_cb },
        { 101, gw_i18n(i18n_joy), s_joy_value, 1, &joy_cb },
        { 105, gw_i18n(i18n_tape), s_tape_value, 1, &tape_cb },
        { 103, gw_i18n(i18n_key_b), s_key_b_value, 1, &key_b_cb },
        { 104, gw_i18n(i18n_key_time), s_key_time_value, 1, &key_time_cb },
        { 102, gw_i18n(i18n_fast), s_fast_value, 1, &fast_cb },
        { 107, gw_i18n(i18n_restart), (char *)"", 1, &restart_cb },
        ODROID_DIALOG_CHOICE_LAST,
    };

    s_path = (ACTIVE_FILE && ACTIVE_FILE->path[0]) ? ACTIVE_FILE->path : "";
    game_cfg_load();
    joy_value();
    {
        size_t sl = s_path.find_last_of('/');
        snprintf(s_tape_value, sizeof(s_tape_value), "%s", "-");
        std::string e = FileUtils::getLCaseExt(s_path);
        if (e == "tap" || e == "tzx") {
            std::string n = s_path.substr(sl + 1);
            if (n.size() > 16) n = n.substr(0, 7) + ".." + n.substr(n.size() - 7);
            snprintf(s_tape_value, sizeof(s_tape_value), "%s", n.c_str());
        }
    }
    snprintf(s_key_b_value, sizeof(s_key_b_value), "%s", zx_keys[s_key_b].label);
    snprintf(s_key_time_value, sizeof(s_key_time_value), "%s", zx_keys[s_key_time].label);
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
        if (s_restart) {
            s_restart = false;
            Tape::Stop();
            load_game();
            audio_restart();
        }
        if (s_model_changed) {
            s_model_changed = false;
            std::string e = FileUtils::getLCaseExt(s_path);
            if (e == "tap" || e == "tzx") {
                load_game();
                audio_restart();
            }
        }
        input(joystick);

        gw_run_frame();

        /* A tape playing in real time (.tzx): run more frames while ~14 ms
         * of the 20 ms frame are left, with the keys as they are. Only the
         * last one is shown and heard. */
        if (s_fast_tape && Tape::tapeStatus == TAPE_LOADING && !s_kbd_open) {
            uint32_t t0 = HAL_GetTick();
            for (int i = 0; i < 40 && Tape::tapeStatus == TAPE_LOADING && HAL_GetTick() - t0 < 14; i++) {
                wdog_refresh();
                gw_run_frame();
            }
        }

        if (draw_frame) {
            draw((uint8_t *)lcd_get_active_buffer());
            common_ingame_overlay();
            lcd_swap();
        }

        submit_audio();
        common_emu_sound_sync(false);
    }
}
