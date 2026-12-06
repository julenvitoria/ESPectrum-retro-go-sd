/*
 * The picture ESPectrum's Video.cpp draws, and the tables it draws with.
 * Video.cpp is kept as it is: it writes 4 pixels per 32-bit word in the
 * ESP32 I2S order (pixel 0 in byte 2, 1 in 3, 2 in 0, 3 in 1), so the words
 * are turned back (rotate by 16) when the frame is shown.
 */
#include <string.h>
#include "Video.h"
#include "gw_port.h"

static uint8_t s_frame[GW_ZX_W * GW_ZX_H] __attribute__((aligned(4)));
uint8_t *gw_zx_frame = s_frame;

/* AluBytes with palette indices: [bitmap nibble][attribute] -> 4 pixels. */
unsigned int gw_alu_bytes[16][256];

/* ESPectrum's colours (Video.h: 2 bits per channel, 0xAA normal, 0xFF
 * bright), here as the panel shows them. */
const uint32_t gw_zx_palette[17] = {
    0x000000, 0x0000D7, 0xD70000, 0xD700D7, 0x00D700, 0x00D7D7, 0xD7D700, 0xD7D7D7,
    0x000000, 0x0000FF, 0xFF0000, 0xFF00FF, 0x00FF00, 0x00FFFF, 0xFFFF00, 0xFFFFFF,
    0xFF8000,
};

void gw_alu_bytes_init() {
    static const int pos[4] = { 2, 3, 0, 1 };   /* byte of pixel 0..3 */
    for (int n = 0; n < 16; n++) {
        for (int att = 0; att < 256; att++) {
            int bright = (att & 0x40) ? 8 : 0;
            uint8_t ink = (att & 7) + bright;
            uint8_t paper = ((att >> 3) & 7) + bright;
            unsigned int w = 0;
            for (int p = 0; p < 4; p++) {
                uint8_t c = (n & (8 >> p)) ? ink : paper;
                w |= (unsigned int)c << (8 * pos[p]);
            }
            gw_alu_bytes[n][att] = w;
        }
    }
}

void gw_video_init(void) {
    memset(s_frame, 0, sizeof(s_frame));
    static uint8_t spare_line[GW_ZX_W] __attribute__((aligned(4)));
    for (int y = 0; y < GW_ZX_H; y++)
        VIDEO::vga.frameBuffer[y] = s_frame + y * GW_ZX_W;
    VIDEO::vga.frameBuffer[GW_ZX_H] = spare_line;
}

void gw_video_present(uint8_t *dst) {
    const uint32_t *s = (const uint32_t *)s_frame;
    uint32_t *d = (uint32_t *)dst;
    for (int i = 0; i < GW_ZX_W * GW_ZX_H / 4; i++) {
        uint32_t w = s[i];
        d[i] = (w >> 16) | (w << 16);
    }
}

/* The 256x192 picture without the border, stretched to fill the panel
 * (x1.25 both ways: every 4 pixels become 5, every 4 lines 5). */
void gw_video_present_zoom(uint8_t *dst) {
    static uint8_t line[256];
    for (int y = 0; y < GW_ZX_H; y++) {
        int sy = 24 + (y * 4) / 5;
        const uint32_t *s = (const uint32_t *)(s_frame + sy * GW_ZX_W + 32);
        if (y == 0 || (y * 4) / 5 != ((y - 1) * 4) / 5) {
            uint32_t *l = (uint32_t *)line;
            for (int i = 0; i < 64; i++) {
                uint32_t w = s[i];
                l[i] = (w >> 16) | (w << 16);
            }
        }
        uint8_t *d = dst + y * GW_ZX_W;
        for (int x = 0; x < 256; x += 4, d += 5) {
            d[0] = line[x];
            d[1] = line[x + 1];
            d[2] = line[x + 1];
            d[3] = line[x + 2];
            d[4] = line[x + 3];
        }
    }
}
