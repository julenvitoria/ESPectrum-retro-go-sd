/*
 * The Spectrum keyboard: 8 half-rows of 5 keys, read through Ports::port[0..7]
 * (bit clear = pressed). Kempston joystick: Ports::port[0x1f], bit set =
 * pressed (0 right, 1 left, 2 down, 3 up, 4 fire).
 */
#pragma once
#include <stdint.h>

struct ZxKey { const char *label; uint8_t row, bit; };

/* In the order of the real keyboard, 4 rows of 10. */
static const ZxKey zx_keys[40] = {
    {"1",3,0},{"2",3,1},{"3",3,2},{"4",3,3},{"5",3,4},{"6",4,4},{"7",4,3},{"8",4,2},{"9",4,1},{"0",4,0},
    {"Q",2,0},{"W",2,1},{"E",2,2},{"R",2,3},{"T",2,4},{"Y",5,4},{"U",5,3},{"I",5,2},{"O",5,1},{"P",5,0},
    {"A",1,0},{"S",1,1},{"D",1,2},{"F",1,3},{"G",1,4},{"H",6,4},{"J",6,3},{"K",6,2},{"L",6,1},{"ENT",6,0},
    {"CAP",0,0},{"Z",0,1},{"X",0,2},{"C",0,3},{"V",0,4},{"B",7,4},{"N",7,3},{"M",7,2},{"SYM",7,1},{"SPC",7,0},
};
enum { ZX_KEY_CAPS = 30, ZX_KEY_SYM = 38, ZX_KEY_ENTER = 29, ZX_KEY_SPACE = 39 };

/* Index in zx_keys of a label ("1", "A", "ENT"...), -1 if none. */
static inline int zx_key_find(const char *label) {
    for (int i = 0; i < 40; i++) {
        const char *a = zx_keys[i].label, *b = label;
        while (*a && *a == *b) { a++; b++; }
        if (!*a && !*b) return i;
    }
    return -1;
}
