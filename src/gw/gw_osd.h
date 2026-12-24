/* The core's own menu, in the style of ESPectrum's OSD (GAME opens it).
 * Portable: built by the console core and by host/zx_host. It allocates
 * nothing while open (operator new is a bump allocator on the console). */
#pragma once
#include <stdint.h>

/* What the menu needs from the side it runs on (console or PC). */
struct GwOsdHost {
    bool spanish;
    const char *game_path;             /* the open game */
    int *joy;                          /* JOY_OPT_* */
    int *key_a, *key_time;             /* zx_keys indices */
    void (*settings_changed)(void);    /* joy / keys: save the game's .cfg */
    void (*open_keyboard)(void);
    void (*restart)(const char *model);/* open the game again (tapes on `model`) */
    /* Calls cb(name) for each file in dir (names only, any order). */
    void (*scan_dir)(const char *dir, void (*cb)(const char *name, void *ctx), void *ctx);
};

enum { OSD_UP, OSD_DOWN, OSD_LEFT, OSD_RIGHT, OSD_A, OSD_B, OSD_MENU };

void gw_osd_open(const GwOsdHost *host);
bool gw_osd_is_open(void);
/* One key press (repeats included); closes the menu on B at the top or MENU. */
void gw_osd_key(int key);
/* Draws the menu over a 320x240 picture of palette indices. */
void gw_osd_draw(uint8_t *fb);

/* Text with the Spectrum ROM font (also used by the keyboard). */
void gw_draw_text(uint8_t *fb, int x, int y, const char *s, uint8_t ink, int paper);
void gw_fill(uint8_t *fb, int x, int y, int w, int h, uint8_t c);

/* The load icon, a cassette or a floppy, bottom right; `what` is a GW_LOAD_*. */
void gw_draw_load_icon(uint8_t *fb, int what);

/* Joystick types (gw_zx.cpp maps them onto keys / the Kempston port). */
enum { JOY_OPT_KEMPSTON, JOY_OPT_SINCLAIR, JOY_OPT_CURSOR, JOY_OPT_QAOP, N_JOY_OPT };
