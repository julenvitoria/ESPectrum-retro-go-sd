/*
 * Spectrum ROMs. They are read from the SD card, in the names Fuse uses:
 *
 *   /bios/zxspectrum/48.rom                    48K
 *   /bios/zxspectrum/128-0.rom, 128-1.rom      128K   (or 128.rom, 32 KB)
 *   /bios/zxspectrum/plus3-0.rom .. plus3-3.rom +2A   (or plus3.rom, 64 KB)
 *   /bios/zxspectrum/128p-0.rom, 128p-1.rom    Pentagon (or pentagon.rom)
 *   /bios/zxspectrum/trdos.rom                 TR-DOS (Pentagon's disk ROM)
 *   /bios/zxspectrum/plus2-0.rom, plus2-1.rom  +2: a 128K with its own ROM (or plus2.rom)
 *
 * A set that is missing leaves pages of 0xFF and gw_rom_available() false.
 */
#include <stdio.h>
#include <string.h>
#include "gw_espcompat.h"
#include "gw_port.h"

#define ROM_DIR "/bios/zxspectrum/"
extern const char *gw_sd_root;  /* "" on the console, a folder on the PC */
#define PAGE 0x4000

struct RomSet {
    int pages;
    const char *whole;          /* one file with every page */
    const char *page[4];        /* or one file a page */
};

static const RomSet k_sets[GW_ROM_COUNT] = {
    { 1, "48.rom",       { "48.rom" } },
    { 2, "128.rom",      { "128-0.rom", "128-1.rom" } },
    { 4, "plus3.rom",    { "plus3-0.rom", "plus3-1.rom", "plus3-2.rom", "plus3-3.rom" } },
    { 2, "pentagon.rom", { "128p-0.rom", "128p-1.rom" } },
    { 1, "trdos.rom",    { "trdos.rom" } },
    { 2, "plus2.rom",    { "plus2-0.rom", "plus2-1.rom" } },
};

static uint8_t *s_data[GW_ROM_COUNT];
static bool s_tried[GW_ROM_COUNT];
static bool s_ok[GW_ROM_COUNT];
static uint8_t s_blank[PAGE];

static bool read_exact(const char *name, uint8_t *dst, long size) {
    char path[256];
    snprintf(path, sizeof(path), "%s%s%s", gw_sd_root, ROM_DIR, name);
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    bool ok = false;
    if (n == size) {
        fseek(f, 0, SEEK_SET);
        ok = fread(dst, 1, size, f) == (size_t)size;
    }
    fclose(f);
    return ok;
}

static void load(int set) {
    const RomSet &r = k_sets[set];
    s_tried[set] = true;
    uint8_t *buf = (uint8_t *)gw_heap_caps_malloc(r.pages * PAGE, MALLOC_CAP_8BIT);
    if (!buf)
        return;
    bool ok = read_exact(r.whole, buf, (long)r.pages * PAGE);
    if (!ok) {
        ok = true;
        for (int i = 0; i < r.pages && ok; i++)
            ok = read_exact(r.page[i], buf + i * PAGE, PAGE);
    }
    if (ok) {
        s_data[set] = buf;
        s_ok[set] = true;
        printf("zx: ROM set %d from the card\n", set);
    } else {
        gw_heap_caps_free(buf);
        printf("zx: ROM set %d not found in " ROM_DIR "\n", set);
    }
}

bool gw_rom_available(int set) {
    if (set < 0 || set >= GW_ROM_COUNT)
        return false;
    if (!s_tried[set])
        load(set);
    return s_ok[set];
}

const uint8_t *gw_rom(int set, int page) {
    if (!gw_rom_available(set)) {
        memset(s_blank, 0xff, sizeof(s_blank));
        return s_blank;
    }
    return s_data[set] + page * PAGE;
}
