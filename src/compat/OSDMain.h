/* ESPectrum's OSD reduced to what the emulation sources call. */
#pragma once
#include "gw_espcompat.h"
#include <string>
#include <algorithm>
using namespace std;
#define MAX_DIR_LEVELS 64

static inline void rtrim(std::string &s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n'))
        s.pop_back();
}

#define LEVEL_INFO 0
#define LEVEL_OK 1
#define LEVEL_WARN 2
#define LEVEL_ERROR 3

class OSD {
public:
    static unsigned short scrW;
    static unsigned short scrH;
    static void osdCenteredMsg(string msg, uint8_t warn_level);
    static void osdCenteredMsg(string msg, uint8_t warn_level, uint16_t millispause);
    static void esp_hard_reset();
};
