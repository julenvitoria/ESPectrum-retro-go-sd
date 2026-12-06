/*
 * ESPectrum's FileUtils reduced to what the emulation sources use. Paths
 * are plain SD paths here (FatFs through the firmware's stdio).
 */
#pragma once
#include <stdio.h>
#include <inttypes.h>
#include <string>
using namespace std;
#include "MemESP.h"

#define ASCII_NL 10
#define MAX_DIR_LEVELS 64
#define DISK_SNAFILE 0
#define DISK_TAPFILE 1
#define DISK_DSKFILE 2
#define DISK_ROMFILE 3
#define DISK_ESPFILE 4

struct DISK_FTYPE {
    std::string fileExts;
    std::string indexFilename;
    uint16_t begin_row[MAX_DIR_LEVELS];
    uint16_t focus[MAX_DIR_LEVELS];
    uint8_t fdMode;
    std::string fileSearch;
    int dirLevel;
};

class FileUtils {
public:
    static string getLCaseExt(const string& filename);
    static size_t fileSize(const char *mFile);
    static bool hasTAPextension(string filename);
    static bool hasTZXextension(string filename);
    static void deleteFilesWithExtension(const char *folder_path, const char *extension);
    static string createTmpDir();

    static string MountPoint;
    static bool SDReady;
    static string SNA_Path;
    static string TAP_Path;
    static string DSK_Path;
    static string ESP_Path;
    static string ROM_Path;
    static string LIB_Path;
    static DISK_FTYPE fileTypes[5];
};

#define MOUNT_POINT_SD ""
#define NO_RAM_FILE "none"
#define SNA_48K_SIZE 49179
#define SNA_48K_WITH_ROM_SIZE 65563
#define SNA_128K_SIZE1 131103
#define SNA_128K_SIZE2 147487
#define SNA_2A3_SIZE1 131121

/* Byte-by-byte readers (snapshots, tapes): feed the watchdog now and then,
 * as a .z80 or a long tape index can take a while through FatFs. */
static inline void gw_read_tick(void) {
    static unsigned n;
    if (!(++n & 0x3fff)) gw_frame_hook();
}

static inline uint8_t readByteFile(FILE *f) {
    gw_read_tick();
    uint8_t result;
    if (fread(&result, 1, 1, f) != 1)
        return -1;
    return result;
}
static inline uint16_t readWordFileLE(FILE *f) {
    uint8_t lo = readByteFile(f);
    uint8_t hi = readByteFile(f);
    return lo | (hi << 8);
}
static inline uint16_t readWordFileBE(FILE *f) {
    uint8_t hi = readByteFile(f);
    uint8_t lo = readByteFile(f);
    return lo | (hi << 8);
}
static inline size_t readBlockFile(FILE *f, uint8_t* dstBuffer, size_t size) {
    return fread(dstBuffer, 0x4000, 1, f);
}
static inline void writeByteFile(uint8_t value, FILE *f) {
    fwrite(&value,1,1,f);
}
static inline void writeWordFileLE(uint16_t value, FILE *f) {
    uint8_t lo =  value       & 0xFF;
    uint8_t hi = (value >> 8) & 0xFF;
    fwrite(&lo,1,1,f);
    fwrite(&hi,1,1,f);
}
