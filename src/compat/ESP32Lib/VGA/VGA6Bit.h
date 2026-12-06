/*
 * Stand-in for ESP32Lib's VGA6Bit: only what Video.cpp touches. The
 * frameBuffer rows point into the core's own 320x240 8-bit picture
 * (src/gw/gw_video.cpp), one byte per pixel, palette index in each byte.
 */
#pragma once
#include "gw_espcompat.h"

struct Font;

class VGA6Bit {
public:
    /* 240 lines + 1: the border code works out the line after the last one
       before it stops (Video.cpp BottomBorder), so that one points to a spare line */
    uint8_t *frameBuffer[241];
    uint8_t RGBAXMask = 0xff;
    uint8_t SBits = 0;
    int CenterH = 0, CenterV = 0;
    bool VGA6Bit_useinterrupt = false;
    bool init(int, const int *, const int *, const int *, int, int, int = -1) { return true; }
    void setFont(Font &) {}
    void setCodepage(int) {}
    void fillRect(int, int, int, int, uint8_t) {}
    static void interrupt(void *);
};
