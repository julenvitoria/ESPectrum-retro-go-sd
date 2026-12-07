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
static void write_ppm(const char *path) {
    static uint8_t pic[GW_ZX_W * GW_ZX_H];
    if (g_zoom) gw_video_present_zoom(pic); else gw_video_present(pic);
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
    int in_rom = 0, scroll_key = 0;            /* frame to open the game again (Restart option) */   /* "frame:file": put that tape in then */              /* extra frames per frame while a tape plays */     /* "frame:file.esp|.sna": save a state there */
    int frames = 500, every = 50;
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
        else if (!strcmp(argv[i], "--autoscroll")) autoscroll = 1;
        else if (!strcmp(argv[i], "--restart")) restart_at = atoi(argv[++i]);
        else game = argv[i];
    }
    gw_sd_root = root;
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
    FILE *wav = fopen(path, "wb");
    wav_header(wav, 31250, 0);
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
        fwrite(ESPectrum::audioBuffer, 1, ESPectrum::samplesPerFrame, wav);
        audio_bytes += ESPectrum::samplesPerFrame;
        if (every && (fr % every == every - 1)) {
            snprintf(path, sizeof(path), "%s/f%05d.ppm", out, fr + 1);
            write_ppm(path);
        }
    }
    int64_t t1 = esp_timer_get_time();
    fprintf(stderr, "[zx] while running: %zu allocations, %zu bytes\n", g_news - news0, g_new_bytes - bytes0);
    fseek(wav, 0, SEEK_SET);
    wav_header(wav, 31250, audio_bytes);
    fclose(wav);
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
