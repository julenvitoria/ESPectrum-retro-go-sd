/* The core's own menu, in the style of ESPectrum's OSD: a window with a
 * black title bar and the Spectrum's stripes, the options on white, the
 * chosen one on cyan. GAME opens it; the emulation waits while it is open.
 *
 * Nothing here allocates while the menu is open: lists live in fixed
 * arrays, the tape's blocks are read from the file for the rows shown. */
#include <stdio.h>
#include <string.h>
#include <string>
#include "ESPectrum.h"
#include "ESPConfig.h"
#include "MemESP.h"
#include "Tape.h"
#include "gw_port.h"
#include "gw_keys.h"
#include "gw_osd.h"

/* ------------------------------------------------------------------ */
/* Drawing                                                             */
/* ------------------------------------------------------------------ */

static const uint8_t *rom_font(void) {
    int page = 0;
    if (Config::arch == "128K" || Config::arch == "Pentagon") page = 1;
    else if (Config::arch == "+2A") page = 3;
    return MemESP::rom[page] + 0x3D00;   /* characters 32..127, 8 bytes each */
}

void gw_draw_text(uint8_t *fb, int x, int y, const char *s, uint8_t ink, int paper) {
    const uint8_t *f = rom_font();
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

void gw_fill(uint8_t *fb, int x, int y, int w, int h, uint8_t c) {
    for (int j = y; j < y + h; j++)
        if (j >= 0 && j < GW_ZX_H)
            memset(fb + j * GW_ZX_W + x, c, w);
}

/* The load icon: the C64 core's cassette and floppy, in the border. */
#define ICON 16
static const char k_load_icons[2][ICON][ICON + 1] = {   /* '#' white, '.' black, ' ' not drawn */
    {   /* GW_LOAD_TAPE */
        "                ",
        "                ",
        "################",
        "#..............#",
        "#.############.#",
        "#.#..........#.#",
        "#.#.##....##.#.#",
        "#.#.##....##.#.#",
        "#.#..........#.#",
        "#.############.#",
        "#..............#",
        "#...########...#",
        "#..#........#..#",
        "################",
        "                ",
        "                ",
    },
    {   /* GW_LOAD_DISK */
        "################",
        "#..............#",
        "#.##########...#",
        "#..............#",
        "#..............#",
        "#......##......#",
        "#.....#..#.....#",
        "#.....#..#.....#",
        "#......##......#",
        "#..............#",
        "#......##......#",
        "#......##......#",
        "#......##......#",
        "#......##......#",
        "#..............#",
        "################",
    },
};

void gw_draw_load_icon(uint8_t *fb, int what) {
    if (what != GW_LOAD_TAPE && what != GW_LOAD_DISK) return;
    const char (*icon)[ICON + 1] = k_load_icons[what - GW_LOAD_TAPE];
    for (int y = 0; y < ICON; y++) {
        uint8_t *d = fb + (GW_ZX_H - ICON - 2 + y) * GW_ZX_W + GW_ZX_W - ICON - 4;
        for (int x = 0; x < ICON; x++)
            if (icon[y][x] != ' ') d[x] = icon[y][x] == '#' ? 15 : 0;
    }
}

enum { C_BLACK = 0, C_BLUE = 1, C_RED = 2, C_GREEN = 4, C_CYAN = 5, C_YELLOW = 6, C_WHITE = 7,
       C_BRED = 10, C_BGREEN = 12, C_BCYAN = 13, C_BYELLOW = 14, C_BWHITE = 15 };

#define COLS 36                     /* characters per row */
#define WIN_W (COLS * 8 + 8)
#define WIN_X ((GW_ZX_W - WIN_W) / 2)
#define ROW_H 10
#define VIS 15                      /* rows shown at once, at most */
#define TITLE_H 12
/* The window fits its rows (at least 6), centred. */
static int s_rows = 6;
#define WIN_H (TITLE_H + s_rows * ROW_H + 4 + TITLE_H)
#define WIN_Y ((GW_ZX_H - WIN_H) / 2)

/* ------------------------------------------------------------------ */
/* State                                                               */
/* ------------------------------------------------------------------ */

static const GwOsdHost *H;
static bool s_open;

enum Screen { S_MAIN, S_TAPE, S_BLOCKS, S_TAPES, S_DISKS, S_MACHINE, S_JOY, S_POKE, S_COUNT };
static int s_scr;
static int s_sel[S_COUNT], s_top[S_COUNT];

static const char *T(const char *en, const char *es) { return H && H->spanish ? es : en; }

#define k_models gw_models
static int s_model;                 /* Machine screen: the model chosen */

/* POKE */
static unsigned s_poke_addr = 23296, s_poke_val = 0;
static int s_edit = -1, s_cur;      /* row being edited, digit under the cursor */

/* Files (tapes or disks) of the game's folder, most like the game first. */
#define MAX_FILES 40
static char s_files[MAX_FILES][64];
static int s_score[MAX_FILES], s_nfiles;
static char s_dir[256], s_base[64];

static bool is_ext(const char *name, const char *a, const char *b) {
    const char *dot = strrchr(name, '.');
    if (!dot) return false;
    return !strcasecmp(dot + 1, a) || (b && !strcasecmp(dot + 1, b));
}

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

static int likeness(const char *a, const char *b) {
    int n = 0;
    while (a[n] && b[n] && lower(a[n]) == lower(b[n])) n++;
    return n;
}

static bool before(int score, const char *name, int i) {
    if (score != s_score[i]) return score > s_score[i];
    return strcasecmp(name, s_files[i]) < 0;
}

static const char *s_want_a, *s_want_b;

static void file_cb(const char *name, void *) {
    if (strlen(name) >= sizeof(s_files[0]) || !is_ext(name, s_want_a, s_want_b))
        return;
    int score = likeness(name, s_base);
    int pos = s_nfiles;
    while (pos > 0 && before(score, name, pos - 1)) pos--;
    if (pos >= MAX_FILES)
        return;
    int last = s_nfiles < MAX_FILES ? s_nfiles : MAX_FILES - 1;
    for (int i = last; i > pos; i--) {
        memcpy(s_files[i], s_files[i - 1], sizeof(s_files[0]));
        s_score[i] = s_score[i - 1];
    }
    strcpy(s_files[pos], name);
    s_score[pos] = score;
    if (s_nfiles < MAX_FILES) s_nfiles++;
}

static void scan_files(const char *a, const char *b) {
    const char *p = H->game_path ? H->game_path : "";
    const char *sl = strrchr(p, '/');
    size_t dl = sl ? (size_t)(sl - p) : 0;
    if (dl >= sizeof(s_dir)) dl = sizeof(s_dir) - 1;
    memcpy(s_dir, p, dl);
    s_dir[dl] = 0;
    snprintf(s_base, sizeof(s_base), "%s", sl ? sl + 1 : p);
    char *dot = strrchr(s_base, '.');
    if (dot) *dot = 0;
    s_nfiles = 0;
    s_want_a = a;
    s_want_b = b;
    if (H->scan_dir)
        H->scan_dir(s_dir[0] ? s_dir : "/", &file_cb, NULL);
}

/* ------------------------------------------------------------------ */
/* The tape                                                            */
/* ------------------------------------------------------------------ */

static bool have_tape(void) { return Tape::tape != NULL && Tape::tapeNumBlocks > 0; }

static void tape_seek_block(int n) {
    if (Tape::tapeFileType == TAPE_FTYPE_TZX) fseek(Tape::tape, Tape::CalcTZXBlockPos(n), SEEK_SET);
    else fseek(Tape::tape, Tape::CalcTapBlockPos(n), SEEK_SET);
}

static void tape_goto(int n) {
    Tape::Stop();
    Tape::tapeCurBlock = n;
    tape_seek_block(n);
}

static const char *tzx_type(int id) {
    switch (id) {
    case 0x10: return "Standard";   case 0x11: return "Turbo";
    case 0x12: return "Pure tone";  case 0x13: return "Pulses";
    case 0x14: return "Pure data";  case 0x15: return "Direct";
    case 0x18: case 0x19: return id == 0x18 ? "CSW" : "Generalized";
    case 0x20: return "Pause/Stop"; case 0x21: return "Group";
    case 0x22: return "Group end";  case 0x23: return "Jump";
    case 0x24: return "Loop";       case 0x25: return "Loop end";
    case 0x26: return "Call";       case 0x27: return "Return";
    case 0x28: return "Select";     case 0x2A: return "Stop if 48K";
    case 0x2B: return "Signal";     case 0x30: return "Text";
    case 0x31: return "Message";    case 0x32: return "Archive info";
    case 0x33: return "Hardware";   case 0x35: return "Custom info";
    case 0x5A: return "Glue";
    }
    return "?";
}

/* "  3 Program: NAME" etc. for block n, read straight from the file. */
static void block_desc(int n, char *out, size_t sz) {
    FILE *f = Tape::tape;
    long keep = ftell(f);
    char name[11] = "";
    const char *kind = NULL;
    int len = -1, id = -1;
    uint8_t h[20];
    tape_seek_block(n);
    if (Tape::tapeFileType == TAPE_FTYPE_TZX) {
        id = fgetc(f);
        if (id == 0x10 && fread(h, 1, 4, f) == 4) len = h[2] | h[3] << 8;
        else if (id == 0x11 && fread(h, 1, 18, f) == 18) len = h[15] | h[16] << 8 | h[17] << 16;
    } else if (fread(h, 1, 2, f) == 2) {
        len = h[0] | h[1] << 8;
        id = 0x10;
    }
    if ((id == 0x10 || id == 0x11) && len == 19 && fread(h, 1, 12, f) == 12 && h[0] == 0) {
        static const char *kinds[] = { "Program:", "Numbers:", "Chars:", "Bytes:" };
        kind = h[1] < 4 ? kinds[h[1]] : "Header:";
        for (int i = 0; i < 10; i++) name[i] = h[2 + i] >= 32 && h[2 + i] < 127 ? (char)h[2 + i] : '?';
        name[10] = 0;
    }
    char mark = n == Tape::tapeCurBlock ? '>' : ' ';
    if (kind)
        snprintf(out, sz, "%c%3d %-9s %s", mark, n + 1, kind, name);
    else if (Tape::tapeFileType == TAPE_FTYPE_TZX && id != 0x10 && id != 0x11)
        snprintf(out, sz, "%c%3d %s", mark, n + 1, tzx_type(id));
    else
        snprintf(out, sz, "%c%3d %-9s %d", mark, n + 1, T("Data", "Datos"), len);
    fseek(f, keep, SEEK_SET);
}

/* ------------------------------------------------------------------ */
/* Screens                                                             */
/* ------------------------------------------------------------------ */

#define MAX_ITEMS 8
static char s_title[COLS + 1];
static const char *s_item[MAX_ITEMS];
static char s_value[MAX_ITEMS][24];
static bool s_adjust[MAX_ITEMS];     /* the value changes with < > */
static int s_nitems;

static int count(void) {
    if (s_scr == S_BLOCKS) return have_tape() ? Tape::tapeNumBlocks : 0;
    if (s_scr == S_TAPES || s_scr == S_DISKS) return s_nfiles;
    return s_nitems;
}

static void item(const char *label, const char *value = "", bool adjust = false) {
    if (s_nitems >= MAX_ITEMS) return;
    s_item[s_nitems] = label;
    snprintf(s_value[s_nitems], sizeof(s_value[0]), "%s", value);
    s_adjust[s_nitems] = adjust;
    s_nitems++;
}

static void short_name(char *out, size_t sz, const char *path) {
    const char *sl = strrchr(path, '/');
    const char *n = sl ? sl + 1 : path;
    size_t len = strlen(n);
    if (len < sz) snprintf(out, sz, "%s", n);
    else snprintf(out, sz, "%.*s..%s", (int)(sz / 2 - 2), n, n + len - (sz / 2 - 1));
}

static const char *joy_name(int j) {
    static const char *en[] = { "Kempston", "Sinclair", "Cursor", "QAOP+Space" };
    static const char *es[] = { "Kempston", "Sinclair", "Cursor", "QAOP+Espacio" };
    return T(en[j], es[j]);
}

static void build(void) {
    s_nitems = 0;
    char buf[COLS + 1];
    switch (s_scr) {
    case S_MAIN:
        snprintf(s_title, sizeof(s_title), "ESPectrum - %s", gw_model());
        item(T("Keyboard", "Teclado"));
        item(T("Tape", "Cinta"));
        item(gw_plus3 ? T("Disk (+3)", "Disco (+3)") : T("Disk (TR-DOS)", "Disco (TR-DOS)"));
        item(T("Machine", "Maquina"));
        item(T("Joystick and buttons", "Joystick y botones"));
        item("POKE");
        break;
    case S_TAPE:
        if (have_tape()) {
            short_name(buf, 23, Tape::tapeFileName.c_str());
            snprintf(s_title, sizeof(s_title), "%s %s", T("Tape:", "Cinta:"), buf);
            char pos[24];
            snprintf(pos, sizeof(pos), "%d/%d", Tape::tapeCurBlock + 1, Tape::tapeNumBlocks);
            item(Tape::tapeStatus == TAPE_LOADING ? "Stop" : "Play", pos);
            item(T("Rewind", "Rebobinar"));
            item(T("Go to a block", "Ir a un bloque"));
            item(T("Put in another tape", "Meter otra cinta"));
        } else {
            snprintf(s_title, sizeof(s_title), "%s", T("Tape: none", "Cinta: ninguna"));
            item(T("Put in a tape", "Meter una cinta"));
        }
        break;
    case S_BLOCKS:
        snprintf(s_title, sizeof(s_title), "%s", T("Go to a block", "Ir a un bloque"));
        break;
    case S_TAPES:
        snprintf(s_title, sizeof(s_title), "%s", T("Tapes in the folder", "Cintas de la carpeta"));
        break;
    case S_DISKS:
        if (!gw_disk_path().empty()) {
            short_name(buf, 23, gw_disk_path().c_str());
            snprintf(s_title, sizeof(s_title), "%s %s", T("Disk:", "Disco:"), buf);
        } else {
            snprintf(s_title, sizeof(s_title), "%s", T("Disk: none", "Disco: ninguno"));
        }
        break;
    case S_MACHINE:
        snprintf(s_title, sizeof(s_title), "%s %s", T("Machine:", "Maquina:"), gw_model());
        item(T("Model", "Modelo"), k_models[s_model], true);
        item(T("Open the game again", "Abrir el juego otra vez"));
        item(T("Reset to BASIC", "Reset a BASIC"));
        break;
    case S_JOY:
        snprintf(s_title, sizeof(s_title), "%s", T("Joystick and buttons", "Joystick y botones"));
        item("Joystick", joy_name(*H->joy), true);
        item(T("A button", "Boton A"), zx_keys[*H->key_a].label, true);
        item(T("TIME button", "Boton TIME"), zx_keys[*H->key_time].label, true);
        break;
    case S_POKE:
        snprintf(s_title, sizeof(s_title), "POKE");
        snprintf(buf, sizeof(buf), "%05u", s_poke_addr);
        item(T("Address", "Direccion"), buf);
        snprintf(buf, sizeof(buf), "%03u", s_poke_val);
        item(T("Value", "Valor"), buf);
        item(T("Do the POKE", "Hacer el POKE"));
        break;
    }
}

static void go(int scr) {
    s_scr = scr;
    s_edit = -1;
    if (scr == S_TAPES) scan_files("tap", "tzx");
    if (scr == S_DISKS) { if (gw_plus3) scan_files("dsk", "dsk"); else scan_files("trd", "scl"); }
    if (scr == S_BLOCKS && have_tape()) {
        s_sel[S_BLOCKS] = Tape::tapeCurBlock < Tape::tapeNumBlocks ? Tape::tapeCurBlock : 0;
        s_top[S_BLOCKS] = s_sel[S_BLOCKS] > VIS / 2 ? s_sel[S_BLOCKS] - VIS / 2 : 0;
    }
    if (scr == S_MACHINE) {
        s_model = gw_model_index(gw_model());
    }
    build();
    int n = count();
    if (s_sel[scr] >= n) s_sel[scr] = n ? n - 1 : 0;
}

static int parent(int scr) {
    return (scr == S_BLOCKS || scr == S_TAPES) ? S_TAPE : S_MAIN;
}

/* ------------------------------------------------------------------ */
/* Keys                                                                */
/* ------------------------------------------------------------------ */

void gw_osd_open(const GwOsdHost *host) {
    H = host;
    s_open = true;
    s_sel[S_MAIN] = 0;
    go(S_MAIN);
}

bool gw_osd_is_open(void) { return s_open; }

static void close_menu(void) { s_open = false; }

static void adjust(int dir) {
    int i = s_sel[s_scr];
    if (s_scr == S_MACHINE && i == 0) s_model = (s_model + gw_model_count + dir) % gw_model_count;
    if (s_scr == S_JOY) {
        if (i == 0) *H->joy = (*H->joy + N_JOY_OPT + dir) % N_JOY_OPT;
        if (i == 1) *H->key_a = (*H->key_a + 40 + dir) % 40;
        if (i == 2) *H->key_time = (*H->key_time + 40 + dir) % 40;
        if (H->settings_changed) H->settings_changed();
    }
}

static void edit_digit(int dir) {
    if (s_edit == 0) {
        static const unsigned p[] = { 10000, 1000, 100, 10, 1 };
        unsigned d = s_poke_addr / p[s_cur] % 10;
        unsigned nd = (d + 10 + dir) % 10;
        unsigned v = s_poke_addr - d * p[s_cur] + nd * p[s_cur];
        if (v <= 65535) s_poke_addr = v;
    } else {
        static const unsigned p[] = { 100, 10, 1 };
        unsigned d = s_poke_val / p[s_cur] % 10;
        unsigned nd = (d + 10 + dir) % 10;
        unsigned v = s_poke_val - d * p[s_cur] + nd * p[s_cur];
        if (v <= 255) s_poke_val = v;
    }
}

static void activate(void) {
    int i = s_sel[s_scr];
    switch (s_scr) {
    case S_MAIN: {
        static const int to[] = { -1, S_TAPE, S_DISKS, S_MACHINE, S_JOY, S_POKE };
        if (i == 0) {
            close_menu();
            if (H->open_keyboard) H->open_keyboard();
        } else {
            s_sel[to[i]] = 0;
            go(to[i]);
        }
        return;
    }
    case S_TAPE:
        if (!have_tape()) { go(S_TAPES); return; }
        if (i == 0) {
            if (Tape::tapeStatus == TAPE_LOADING) Tape::Stop();
            else {
                if (Tape::tapeCurBlock >= Tape::tapeNumBlocks) tape_goto(0);
                Tape::Play();
            }
        }
        if (i == 1) { tape_goto(0); gw_message(T("Tape rewound", "Cinta rebobinada"), 0); }
        if (i == 2) go(S_BLOCKS);
        if (i == 3) go(S_TAPES);
        build();
        return;
    case S_BLOCKS:
        if (have_tape() && i < Tape::tapeNumBlocks) {
            bool playing = Tape::tapeStatus == TAPE_LOADING;
            tape_goto(i);
            if (playing) Tape::Play();
            go(S_TAPE);
        }
        return;
    case S_TAPES:
    case S_DISKS:
        if (i < s_nfiles) {
            std::string path = std::string(s_dir) + "/" + s_files[i];
            bool ok = s_scr == S_TAPES ? gw_insert_tape(path) : gw_insert_disk(path);
            gw_message(ok ? s_files[i] : T("Could not open it", "No se ha podido abrir"), ok ? 0 : 2);
            if (ok) close_menu();
        }
        return;
    case S_MACHINE:
        if (i == 1) { close_menu(); if (H->restart) H->restart(k_models[s_model]); }
        if (i == 2) { close_menu(); gw_reset_model(k_models[s_model]); }
        return;
    case S_POKE:
        if (i <= 1) {
            if (s_edit == i) s_edit = -1;
            else { s_edit = i; s_cur = 0; }
        } else {
            MemESP::writebyte((uint16_t)s_poke_addr, (uint8_t)s_poke_val);
            char m[32];
            snprintf(m, sizeof(m), "POKE %u,%u", s_poke_addr, s_poke_val);
            gw_message(m, 0);
        }
        build();
        return;
    }
}

void gw_osd_key(int key) {
    if (!s_open) return;
    if (key == OSD_MENU) { close_menu(); return; }
    int n = count();
    int &sel = s_sel[s_scr];

    if (s_scr == S_POKE && s_edit >= 0) {
        int digits = s_edit == 0 ? 5 : 3;
        if (key == OSD_LEFT) s_cur = (s_cur + digits - 1) % digits;
        if (key == OSD_RIGHT) s_cur = (s_cur + 1) % digits;
        if (key == OSD_UP) edit_digit(1);
        if (key == OSD_DOWN) edit_digit(-1);
        if (key == OSD_A || key == OSD_B) s_edit = -1;
        build();
        return;
    }

    switch (key) {
    case OSD_UP:    if (n) sel = (sel + n - 1) % n; break;
    case OSD_DOWN:  if (n) sel = (sel + 1) % n; break;
    case OSD_LEFT:
    case OSD_RIGHT:
        if (s_scr == S_BLOCKS || s_scr == S_TAPES || s_scr == S_DISKS) {   /* a page */
            int step = key == OSD_LEFT ? -VIS : VIS;
            sel += step;
            if (sel < 0) sel = 0;
            if (sel >= n) sel = n ? n - 1 : 0;
        } else if (sel < s_nitems && s_adjust[sel]) {
            adjust(key == OSD_LEFT ? -1 : 1);
        }
        break;
    case OSD_A:
        if (n) activate();
        return;
    case OSD_B:
        if (s_scr == S_MAIN) close_menu();
        else go(parent(s_scr));
        return;
    }
    build();
}

/* ------------------------------------------------------------------ */
/* Drawing the window                                                  */
/* ------------------------------------------------------------------ */

static void stripes(uint8_t *fb, int x, int y) {
    static const uint8_t c[4] = { C_BRED, C_BYELLOW, C_BGREEN, C_BCYAN };
    for (int r = 0; r < TITLE_H; r++)
        for (int i = 0; i < 4; i++) {
            int xx = x + i * 8 + (TITLE_H - 1 - r) / 2;
            gw_fill(fb, xx, y + r, 8, 1, c[i]);
        }
}

static void row_text(uint8_t *fb, int row, const char *label, const char *value, bool adjustable,
                     bool selected, int edit_cursor) {
    int y = WIN_Y + TITLE_H + 2 + row * ROW_H;
    uint8_t paper = selected ? C_BCYAN : C_WHITE;
    gw_fill(fb, WIN_X + 2, y, WIN_W - 4, ROW_H, paper);
    gw_draw_text(fb, WIN_X + 6, y + 1, label, C_BLACK, -1);
    if (value && value[0]) {
        char v[32];
        if (adjustable && selected) snprintf(v, sizeof(v), "<%s>", value);
        else snprintf(v, sizeof(v), "%s", value);
        int vx = WIN_X + WIN_W - 6 - (int)strlen(v) * 8;
        gw_draw_text(fb, vx, y + 1, v, C_BLACK, -1);
        if (edit_cursor >= 0) {
            char ch[2] = { value[edit_cursor], 0 };
            gw_draw_text(fb, vx + edit_cursor * 8, y + 1, ch, C_BWHITE, C_BLUE);
        }
    }
}

void gw_osd_draw(uint8_t *fb) {
    if (!s_open) return;
    int n = count();
    s_rows = n < 6 ? 6 : n > VIS ? VIS : n;
    /* frame and title bar */
    gw_fill(fb, WIN_X, WIN_Y, WIN_W, WIN_H, C_BLACK);
    gw_fill(fb, WIN_X + 2, WIN_Y + TITLE_H, WIN_W - 4, s_rows * ROW_H + 4, C_WHITE);
    gw_draw_text(fb, WIN_X + 4, WIN_Y + 2, s_title, C_BWHITE, -1);
    stripes(fb, WIN_X + WIN_W - 44, WIN_Y);

    int &sel = s_sel[s_scr], &top = s_top[s_scr];
    if (sel < top) top = sel;
    if (sel >= top + VIS) top = sel - VIS + 1;
    if (top > 0 && top > n - VIS) top = n > VIS ? n - VIS : 0;

    char buf[COLS + 8];
    for (int r = 0; r < VIS && top + r < n; r++) {
        int i = top + r;
        bool selr = i == sel;
        if (s_scr == S_BLOCKS) {
            block_desc(i, buf, sizeof(buf));
            buf[COLS - 1] = 0;
            row_text(fb, r, buf, "", false, selr, -1);
        } else if (s_scr == S_TAPES || s_scr == S_DISKS) {
            short_name(buf, COLS - 1, s_files[i]);
            row_text(fb, r, buf, "", false, selr, -1);
        } else {
            row_text(fb, r, s_item[i], s_value[i], s_adjust[i], selr,
                     (s_scr == S_POKE && s_edit == i) ? s_cur : -1);
        }
    }
    if (n == 0)
        row_text(fb, 0, T("(nothing here)", "(no hay nada)"), "", false, false, -1);
    if (n > VIS) {          /* where the window is in a long list */
        char p[16];
        snprintf(p, sizeof(p), "%d/%d", sel + 1, n);
        gw_draw_text(fb, WIN_X + WIN_W - 6 - (int)strlen(p) * 8, WIN_Y + WIN_H - TITLE_H + 2, p, C_BYELLOW, -1);
    }

    const char *hint;
    if (s_scr == S_POKE && s_edit >= 0) hint = T("<> digit  ^v change  B ok", "<> cifra  ^v cambia  B vale");
    else if (s_scr == S_BLOCKS || s_scr == S_TAPES || s_scr == S_DISKS) hint = T("B choose  A back  <> page", "B elige  A atras  <> pagina");
    else hint = T("B choose  A back", "B elige  A atras");
    gw_draw_text(fb, WIN_X + 4, WIN_Y + WIN_H - TITLE_H + 2, hint, C_BWHITE, -1);
}
