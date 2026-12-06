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
    for (int y = 0; y < GW_ZX_H; y++)
        VIDEO::vga.frameBuffer[y] = s_frame + y * GW_ZX_W;
}

void gw_video_present(uint8_t *dst) {
    const uint32_t *s = (const uint32_t *)s_frame;
    uint32_t *d = (uint32_t *)dst;
    for (int i = 0; i < GW_ZX_W * GW_ZX_H / 4; i++) {
        uint32_t w = s[i];
        d[i] = (w >> 16) | (w << 16);
    }
}
