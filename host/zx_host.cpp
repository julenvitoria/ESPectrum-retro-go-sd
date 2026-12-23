/*
 * ESPectrum Game & Watch core on a PC, no window: loads a snapshot or tape,
 * runs it with scripted key presses, writes pictures (PPM) and the sound
 * (WAV). For testing the emulation side without the console.
 *
 *   zx_host [--root DIR] [--model 48K|128K|+2A|Pentagon] [--frames N]
 *           [--every N] [--out DIR] [--keys SCRIPT] GAME
 *
 * --root: folder that stands for the SD card (ROMs in DIR/bios/zxspectrum/).
 * --keys: "frame:KEY[+KEY]:frames,..." e.g. "100:ENT:3,200:J+SYM:3"; KEY is a
 *         label of gw_keys.h, or UP/DOWN/LEFT/RIGHT/FIRE for the Kempston.
 * --osd:  "frame:KEY,..." keys for the core's menu (gw_osd.cpp): MENU, UP,
 *         DOWN, LEFT, RIGHT, A, B. The machine waits while the menu is open,
 *         as on the console, and the pictures show the menu.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <sys/time.h>
#include <sys/stat.h>
#include "ESPectrum.h"
#include "ESPConfig.h"
#include "MemESP.h"
#include "Ports.h"
#include "Video.h"
#include "cpuESP.h"
#include "Snapshot.h"
#include "Tape.h"
#include "FileUtils.h"
#include "gw_port.h"
#include "gw_keys.h"
#include "gw_osd.h"
#include <dirent.h>
#include "Z80_JLS/z80.h"

const char *gw_sd_root = "";

void *gw_heap_caps_malloc(size_t s, uint32_t) { return malloc(s); }
void *gw_heap_caps_calloc(size_t n, size_t s, uint32_t) { return calloc(n, s); }
void gw_heap_caps_free(void *p) { free(p); }
int64_t esp_timer_get_time(void) {
    struct timeval tv; gettimeofday(&tv, NULL);
    return (int64_t)tv.tv_sec * 1000000 + tv.tv_usec;
}
void gw_message(const char *msg, int level) { fprintf(stderr, "[osd %d] %s\n", level, msg); }
std::string gw_tmp_dir(void) { return std::string("/tmp"); }
void gw_frame_hook(void) {}
void gw_machine_changed(void) { fprintf(stderr, "[zx] machine %s, %d samples/frame\n", Config::arch.c_str(), ESPectrum::samplesPerFrame); }

struct Press { int frame, len; std::vector<int> keys; std::vector<int> joy; };

static int joy_bit(const char *s) {
    if (!strcmp(s, "RIGHT")) return 0;
    if (!strcmp(s, "LEFT")) return 1;
    if (!strcmp(s, "DOWN")) return 2;
    if (!strcmp(s, "UP")) return 3;
    if (!strcmp(s, "FIRE")) return 4;
    return -1;
}

static std::vector<Press> parse_keys(const char *spec) {
    std::vector<Press> v;
    std::string s(spec);
    size_t p = 0;
    while (p < s.size()) {
        size_t e = s.find(',', p);
        if (e == std::string::npos) e = s.size();
        std::string item = s.substr(p, e - p);
        size_t c1 = item.find(':'), c2 = item.rfind(':');
        Press pr;
        pr.frame = atoi(item.substr(0, c1).c_str());
        pr.len = atoi(item.substr(c2 + 1).c_str());
        std::string ks = item.substr(c1 + 1, c2 - c1 - 1);
        size_t q = 0;
        while (q <= ks.size()) {
            size_t f = ks.find('+', q);
            if (f == std::string::npos) f = ks.size();
            std::string k = ks.substr(q, f - q);
            int j = joy_bit(k.c_str());
            if (j >= 0) pr.joy.push_back(j);
            else {
                int i = zx_key_find(k.c_str());
                if (i < 0) { fprintf(stderr, "unknown key %s\n", k.c_str()); exit(2); }
                pr.keys.push_back(i);
            }
            q = f + 1;
        }
        v.push_back(pr);
        p = e + 1;
    }
    return v;
}

static int g_zoom;
/* The text on the Spectrum's screen (bitmap at 0x4000, ROM font), lines
 * with at least 3 characters read, joined by '|': for --report. */
static std::string screen_text(const char *root) {
    static uint8_t font[96 * 8];
    static int loaded = -1;
    if (loaded < 0) {
        std::string f = std::string(root) + "/bios/zxspectrum/48.rom";
        FILE *r = fopen(f.c_str(), "rb");
        loaded = r && fseek(r, 0x3D00, SEEK_SET) == 0 && fread(font, 1, sizeof(font), r) == sizeof(font);
        if (r) fclose(r);
    }
    std::string out;
    if (!loaded) return out;
    for (int row = 0; row < 24; row++) {
        std::string line;
        int good = 0;
        for (int col = 0; col < 32; col++) {
            uint8_t cell[8];
            for (int y = 0; y < 8; y++) {
                int py = row * 8 + y;
                int a = 0x4000 | ((py & 0xC0) << 5) | ((py & 7) << 8) | ((py & 0x38) << 2) | col;
                cell[y] = MemESP::readbyte(a);
            }
            char ch = '?';
            bool blank = true;
            for (int y = 0; y < 8; y++) if (cell[y] && cell[y] != 0xff) blank = false;
            if (blank) ch = ' ';
            else for (int c = 0; c < 96 && ch == '?'; c++) {
                bool eq = true, inv = true;
                for (int y = 0; y < 8; y++) { eq &= cell[y] == font[c * 8 + y]; inv &= cell[y] == (uint8_t)~font[c * 8 + y]; }
                if (eq || inv) ch = (char)(32 + c);
            }
            if (ch != '?' && ch != ' ') good++;
            line += ch;
        }
        while (!line.empty() && line.back() == ' ') line.pop_back();
        if (good >= 3) { if (!out.empty()) out += '|'; out += line; }
    }
    return out;
}

/* The core's menu on the PC: the settings live here. */
static int h_joy, h_key_a = ZX_KEY_ENTER, h_key_time = ZX_KEY_SPACE;
static std::string h_game, h_model = "48K";
static void h_scan(const char *dir, void (*cb)(const char *, void *), void *ctx) {
    DIR *d = opendir(dir);
    if (!d) return;
    while (struct dirent *e = readdir(d))
        if (e->d_name[0] != '.') cb(e->d_name, ctx);
    closedir(d);
}
static void h_restart(const char *model) {
    Tape::Stop();
    fprintf(stderr, "[zx] menu: open again on %s: %d\n", model, gw_load_file(h_game, model));
}
static void h_keyboard(void) { fprintf(stderr, "[zx] menu: keyboard\n"); }
static void h_changed(void) { fprintf(stderr, "[zx] menu: joy %d a %d time %d\n", h_joy, h_key_a, h_key_time); }
static GwOsdHost h_osd;

static int g_icon;                  /* --icon: the load icon, as on the console */

static void write_ppm(const char *path) {
    static uint8_t pic[GW_ZX_W * GW_ZX_H];
    if (g_zoom) gw_video_present_zoom(pic); else gw_video_present(pic);
    if (g_icon && !gw_osd_is_open()) gw_draw_load_icon(pic, gw_load_activity());
    gw_osd_draw(pic);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6\n%d %d\n255\n", GW_ZX_W, GW_ZX_H);
    for (int i = 0; i < GW_ZX_W * GW_ZX_H; i++) {
        uint32_t c = gw_zx_palette[pic[i] < 17 ? pic[i] : 0];
        uint8_t rgb[3] = { (uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void wav_header(FILE *f, int rate, int bytes) {
    int v;
    fwrite("RIFF", 1, 4, f); v = 36 + bytes; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    short s = 1; fwrite(&s, 2, 1, f); s = 1; fwrite(&s, 2, 1, f);
    fwrite(&rate, 4, 1, f); v = rate; fwrite(&v, 4, 1, f);
    s = 1; fwrite(&s, 2, 1, f); s = 8; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
}

int main(int argc, char **argv) {
    const char *root = ".", *out = "zx_out", *keys = "", *model = "48K", *game = NULL;
    const char *save_at = NULL;
    int fast_tape = 0;
    const char *insert_at = NULL;
    int restart_at = -1;
    int autoscroll = 0;             /* answer "scroll?" (Y) when the ROM sits waiting for a key */
    int no_audio = 0, report = 0, tape_tail = 0;   /* --tape-tail N: stop N frames after the tape */
    int in_rom = 0, scroll_key = 0;            /* frame to open the game again (Restart option) */   /* "frame:file": put that tape in then */              /* extra frames per frame while a tape plays */     /* "frame:file.esp|.sna": save a state there */
    int frames = 500, every = 50;
    const char *osd_spec = "";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--root")) root = argv[++i];
        else if (!strcmp(argv[i], "--out")) out = argv[++i];
        else if (!strcmp(argv[i], "--keys")) keys = argv[++i];
        else if (!strcmp(argv[i], "--model")) model = argv[++i];
        else if (!strcmp(argv[i], "--frames")) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--every")) every = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--save")) save_at = argv[++i];
        else if (!strcmp(argv[i], "--fast-tape")) fast_tape = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--insert")) insert_at = argv[++i];
        else if (!strcmp(argv[i], "--zoom")) g_zoom = 1;
        else if (!strcmp(argv[i], "--icon")) g_icon = 1;
        else if (!strcmp(argv[i], "--autoscroll")) autoscroll = 1;
        else if (!strcmp(argv[i], "--no-audio")) no_audio = 1;
        else if (!strcmp(argv[i], "--report")) report = 1;
        else if (!strcmp(argv[i], "--tape-tail")) tape_tail = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--restart")) restart_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--osd")) osd_spec = argv[++i];
        else if (!strcmp(argv[i], "--es")) h_osd.spanish = true;
        else game = argv[i];
    }
    gw_sd_root = root;
    if (game) h_game = game;
    h_osd.game_path = h_game.c_str();
    h_osd.joy = &h_joy; h_osd.key_a = &h_key_a; h_osd.key_time = &h_key_time;
    h_osd.settings_changed = &h_changed; h_osd.open_keyboard = &h_keyboard;
    h_osd.restart = &h_restart; h_osd.scan_dir = &h_scan;
    struct OsdKey { int frame, key; };
    std::vector<OsdKey> osd_keys;
    for (const char *p = osd_spec; *p; ) {
        int f = atoi(p);
        const char *c = strchr(p, ':');
        if (!c) break;
        static const char *names[] = { "UP", "DOWN", "LEFT", "RIGHT", "A", "B", "MENU" };
        for (int k = 0; k < 7; k++)
            if (!strncmp(c + 1, names[k], strlen(names[k])) &&
                (c[1 + strlen(names[k])] == ',' || !c[1 + strlen(names[k])])) osd_keys.push_back({ f, k });
        p = strchr(c, ',');
        if (!p) break;
        p++;
    }
    mkdir(out, 0755);
    std::vector<Press> presses = parse_keys(keys);

    gw_zx_setup(model);

    if (game && FileUtils::getLCaseExt(game) == "esp") {
        if (!FileESP::load(game)) { fprintf(stderr, "could not load %s\n", game); return 1; }
        gw_esp_extra_restore(game);
    } else if (game && !gw_load_file(game, model)) {
        fprintf(stderr, "could not load %s\n", game);
        return 1;
    }

    char path[512];
    snprintf(path, sizeof(path), "%s/audio.wav", out);
    FILE *wav = no_audio ? NULL : fopen(path, "wb");
    if (wav) wav_header(wav, 31250, 0);
    uint32_t last_hash = 0;
    int last_change = 0, ran = 0, tape_stopped_at = -1;
    int audio_bytes = 0;
    int64_t t0 = esp_timer_get_time();

    extern size_t g_news, g_new_bytes;
    size_t news0 = g_news, bytes0 = g_new_bytes;
    for (int fr = 0; fr < frames; fr++) {
        for (int i = 0; i < 8; i++) Ports::port[i] = 0xff;
        if (ESPectrum::joystick1 == JOY_KEMPSTON) Ports::port[0x1f] = 0;
        for (auto &p : presses) {
            if (fr >= p.frame && fr < p.frame + p.len) {
                for (int k : p.keys) Ports::port[zx_keys[k].row] &= ~(1 << zx_keys[k].bit);
                for (int j : p.joy) Ports::port[0x1f] |= 1 << j;
            }
        }
        if (fr == restart_at && game) {
            Tape::Stop();
            fprintf(stderr, "[zx] restart: %d\n", gw_load_file(game, model));
        }
        if (insert_at && fr == atoi(insert_at))
            fprintf(stderr, "[zx] insert %s: %d\n", strchr(insert_at, ':') + 1, gw_insert_tape(strchr(insert_at, ':') + 1));
        if (autoscroll && scroll_key > 0) {
            Ports::port[zx_keys[zx_key_find("Y")].row] &= ~(1 << zx_keys[zx_key_find("Y")].bit);
            scroll_key--;
        }
        for (auto &k : osd_keys)
            if (k.frame == fr) {
                if (k.key == OSD_MENU && !gw_osd_is_open()) gw_osd_open(&h_osd);
                else gw_osd_key(k.key);
            }
        if (gw_osd_is_open()) {         /* the machine waits under the menu */
            ran = fr + 1;
            if (every && (fr % every == every - 1)) {
                snprintf(path, sizeof(path), "%s/f%05d.ppm", out, fr + 1);
                write_ppm(path);
            }
            continue;
        }
        gw_run_frame();
        if (autoscroll) {
            uint16_t pc = Z80::getRegPC();
            in_rom = (pc < 0x4000) ? in_rom + 1 : 0;
            if (in_rom == 25) scroll_key = 2;      /* half a second in the ROM: a key wait */
        }
        for (int i = 0; i < fast_tape && Tape::tapeStatus == TAPE_LOADING; i++)
            gw_run_frame();
        if (save_at && fr == atoi(save_at)) {
            std::string f(strchr(save_at, ':') + 1);
            bool ok = FileUtils::getLCaseExt(f) == "sna" ? FileSNA::save(f) : FileESP::save(f);
            fprintf(stderr, "[zx] saved %s: %d\n", f.c_str(), ok);
        }
        if (wav) fwrite(ESPectrum::audioBuffer, 1, ESPectrum::samplesPerFrame, wav);
        ran = fr + 1;
        if (report && fr % 10 == 9) {
            static uint8_t pic[GW_ZX_W * GW_ZX_H];
            gw_video_present(pic);
            uint32_t h = 2166136261u;
            for (int i = 0; i < GW_ZX_W * GW_ZX_H; i++) h = (h ^ pic[i]) * 16777619u;
            if (h != last_hash) { last_hash = h; last_change = fr + 1; }
        }
        if (tape_tail) {
            if (Tape::tapeStatus == TAPE_LOADING) tape_stopped_at = -1;
            else if (tape_stopped_at < 0) tape_stopped_at = fr;
            if (tape_stopped_at >= 0 && fr - tape_stopped_at >= tape_tail && fr >= 2 * tape_tail) {
                snprintf(path, sizeof(path), "%s/last.ppm", out);
                write_ppm(path);
                break;
            }
        }
        audio_bytes += ESPectrum::samplesPerFrame;
        if (every && (fr % every == every - 1)) {
            snprintf(path, sizeof(path), "%s/f%05d.ppm", out, fr + 1);
            write_ppm(path);
        }
    }
    int64_t t1 = esp_timer_get_time();
    fprintf(stderr, "[zx] while running: %zu allocations, %zu bytes\n", g_news - news0, g_new_bytes - bytes0);
    if (getenv("ZX_DUMP")) {          /* the 64 KB the Z80 sees, for a disassembler */
        FILE *d = fopen(getenv("ZX_DUMP"), "wb");
        if (d) {
            for (int a = 0; a < 0x10000; a++) fputc(MemESP::readbyte(a), d);
            fclose(d);
        }
    }
    if (wav) {
        fseek(wav, 0, SEEK_SET);
        wav_header(wav, 31250, audio_bytes);
        fclose(wav);
    }
    if (report) {
        if (!tape_tail || ran == frames) {
            snprintf(path, sizeof(path), "%s/last.ppm", out);
            write_ppm(path);
        }
        printf("REPORT frames=%d last_change=%d pc=%04X halted=%d iff1=%d tape=%d block=%d/%d model=%s allocs=%zu\n",
               ran, last_change, Z80::getRegPC(), (int)Z80::isHalted(), (int)Z80::isIFF1(), (int)Tape::tapeStatus,
               Tape::tapeCurBlock, Tape::tapeNumBlocks, gw_model(), g_news - news0);
        printf("TEXT %s\n", screen_text(root).c_str());
    }
    fprintf(stderr, "[zx] %d frames in %.2f s (%.0f fps), PC=%04X\n", frames, (t1 - t0) / 1e6,
            frames / ((t1 - t0) / 1e6), Z80::getRegPC());
    return 0;
}

/* allocation count, to see what the emulation allocates while it runs
 * (the console's operator new never frees) */
#include <new>
size_t g_news, g_new_bytes;
void *operator new(size_t s) { g_news++; g_new_bytes += s; return malloc(s ? s : 1); }
void operator delete(void *p) noexcept { free(p); }
void operator delete(void *p, size_t) noexcept { free(p); }
