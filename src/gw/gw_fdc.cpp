/*
 * The Spectrum +3's disk drive: a NEC uPD765A floppy disk controller and
 * .dsk images (the CPC's format, standard and extended).
 *
 * The controller is Caprice32's (fdc.c, Amstrad CPC emulator):
 *   (c) Copyright 1997-2004 Ulrich Doewich
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 * taken from sylverb's caprice32-go (the Game & Watch's CPC core), which
 * already reads one track at a time from the card. Changes for the +3:
 * C++, one drive (the +3's drive A; unit 1 is never ready), the track
 * offsets of the image found once when it goes in, no LZMA images, no
 * overrun timeouts (the data is always there when the CPU asks for it), and
 * the disk is write protected: nothing is ever written to the card.
 *
 * Ports (+3): 0x2FFD reads the main status register, 0x3FFD reads and
 * writes the data register, bit 3 of 0x1FFD is the motor.
 */
#include <stdio.h>
#include <string.h>
#include "gw_fdc.h"

/* ------------------------------------------------------------------ */
/* Disk image                                                          */
/* ------------------------------------------------------------------ */

enum { TRACKMAX = 102, SIDEMAX = 2, SECTORMAX = 29, TRACKBUF = 0x4000 };

struct Sector {
    uint8_t CHRN[4];            /* cylinder, head, record, size */
    uint8_t flags[2];           /* ST1, ST2 */
    uint8_t *data;
    unsigned size;              /* bytes of one copy */
    unsigned weak_versions;     /* copies of a weak sector, read in turn */
    unsigned weak_read_version;
};

struct Track {
    unsigned sectors;
    unsigned size;
    uint8_t *data;
    Sector sector[SECTORMAX];
};

struct Drive {
    unsigned tracks;            /* 0: no disk */
    unsigned sides;             /* 0-based: 0 one side, 1 two */
    unsigned current_track, current_side, current_sector;
    bool extended;
    bool write_protected;
    char path[200];
    uint32_t offset[TRACKMAX][SIDEMAX];   /* of the track header; 0: no track */
    uint16_t size[TRACKMAX][SIDEMAX];     /* bytes after the header */
    int loaded_track, loaded_side;
    Track track;
};

static Drive s_a, s_b;          /* +3: drive A; B stays empty */
static uint8_t s_trackbuf[TRACKBUF];
static uint8_t s_hdr[0x100];

static void eject(Drive *d) {
    d->tracks = 0;
    d->path[0] = 0;
    d->loaded_track = d->loaded_side = -1;
    memset(&d->track, 0, sizeof(d->track));
}

static bool open_image(Drive *d, const char *path) {
    eject(d);
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    bool ok = fread(s_hdr, 1, 0x100, f) == 0x100;
    unsigned tracks = s_hdr[0x30], sides = s_hdr[0x31];
    bool ext = !memcmp(s_hdr, "EXTENDED", 8);
    if (!ok || (!ext && memcmp(s_hdr, "MV - CPC", 8)) || sides < 1 || sides > SIDEMAX || tracks == 0) {
        fclose(f);
        return false;
    }
    if (tracks > TRACKMAX)
        tracks = TRACKMAX;
    uint8_t sizes[TRACKMAX * SIDEMAX];
    memcpy(sizes, s_hdr + 0x34, sizeof(sizes) < 0x100 - 0x34 ? sizeof(sizes) : 0x100 - 0x34);
    unsigned std_size = s_hdr[0x32] | (s_hdr[0x33] << 8);
    uint32_t pos = 0x100;
    int i = 0;
    for (unsigned t = 0; t < tracks; t++)
        for (unsigned s = 0; s < sides; s++, i++) {
            unsigned sz = ext ? (unsigned)sizes[i] << 8 : std_size;
            d->offset[t][s] = sz ? pos : 0;
            d->size[t][s] = sz >= 0x100 ? sz - 0x100 : 0;
            pos += sz;
        }
    /* the first track must be there and look like one */
    ok = fseek(f, d->offset[0][0], SEEK_SET) == 0 && fread(s_hdr, 1, 0x100, f) == 0x100
         && !memcmp(s_hdr, "Track-Info", 10);
    fclose(f);
    if (!ok)
        return false;
    d->tracks = tracks;
    d->sides = sides - 1;
    d->extended = ext;
    d->write_protected = true;
    d->current_sector = 0;
    snprintf(d->path, sizeof(d->path), "%s", path);
    return true;
}

static void sector_set_sizes(Sector *sec, unsigned size, unsigned total) {
    sec->size = size;
    sec->weak_versions = (size > 0 && size <= total) ? total / size : 1;
    sec->weak_read_version = 0;
}

static bool s_was_read;              /* for the load icon */

static uint8_t *sector_get_read_data(Sector *sec) {
    s_was_read = true;
    sec->weak_read_version = (sec->weak_read_version + 1) % sec->weak_versions;
    return &sec->data[sec->weak_read_version * sec->size];
}

/* Reads track `t`, side `s` of the image into the track buffer. */
static void load_track(Drive *d, int t, int s) {
    if (d->loaded_track == t && d->loaded_side == s)
        return;
    memset(&d->track, 0, sizeof(d->track));
    d->loaded_track = t;
    d->loaded_side = s;
    if (d->tracks == 0 || t >= (int)d->tracks || s > (int)d->sides || !d->offset[t][s])
        return;                                     /* unformatted */
    FILE *f = fopen(d->path, "rb");
    if (!f)
        return;
    unsigned size = d->size[t][s];
    if (size > TRACKBUF)
        size = TRACKBUF;
    if (fseek(f, d->offset[t][s], SEEK_SET) || fread(s_hdr, 1, 0x100, f) != 0x100
        || memcmp(s_hdr, "Track-Info", 10) || fread(s_trackbuf, 1, size, f) != size) {
        fclose(f);
        return;
    }
    fclose(f);
    unsigned n = s_hdr[0x15];
    if (n > SECTORMAX)
        n = SECTORMAX;
    Track &tr = d->track;
    tr.data = s_trackbuf;
    tr.size = size;
    uint8_t *p = s_trackbuf;
    for (unsigned i = 0; i < n; i++) {
        const uint8_t *info = s_hdr + 0x18 + i * 8;
        Sector &sec = tr.sector[i];
        memcpy(sec.CHRN, info, 4);
        memcpy(sec.flags, info + 4, 2);
        unsigned real = 0x80u << (info[3] & 7);
        unsigned stored = d->extended ? (unsigned)(info[6] | (info[7] << 8)) : (0x80u << (s_hdr[0x14] & 7));
        if (p + stored > s_trackbuf + size) {       /* past what was read: stop here */
            n = i;
            break;
        }
        sector_set_sizes(&sec, d->extended ? real : stored, stored);
        sec.data = p;
        p += stored;
    }
    tr.sectors = n;
}

/* ------------------------------------------------------------------ */
/* Controller (Caprice32)                                              */
/* ------------------------------------------------------------------ */

enum { FDC_TO_CPU, CPU_TO_FDC };
enum { CMD_PHASE, EXEC_PHASE, RESULT_PHASE };
enum {
    SKIP_flag = 1, SEEKDRVA_flag = 2, SEEKDRVB_flag = 4, SCAN_flag = 32,
    SCANFAILED_flag = 64, STATUSDRVA_flag = 128, STATUSDRVB_flag = 256,
};
enum { CMD_CODE, CMD_UNIT, CMD_C, CMD_H, CMD_R, CMD_N, CMD_EOT, CMD_GPL, CMD_DTL, CMD_STP = 8 };
enum { RES_ST0, RES_ST1, RES_ST2, RES_C, RES_H, RES_R, RES_N };

static struct {
    int motor;
    int flags;
    int phase;
    int byte_count;
    int buffer_count;
    int cmd_length;
    int res_length;
    int cmd_direction;
    void (*cmd_handler)(void);
    uint8_t *buffer_ptr;
    uint8_t *buffer_endptr;
    uint8_t command[12];
    uint8_t result[8];
} FDC;

static Drive *active_drive = &s_a;
static Track *active_track = &s_a.track;
static unsigned read_status_delay;

static void fdc_specify(void);
static void fdc_drvstat(void);
static void fdc_recalib(void);
static void fdc_intstat(void);
static void fdc_seek(void);
static void fdc_readtrk(void);
static void fdc_write(void);
static void fdc_read(void);
static void fdc_readID(void);
static void fdc_writeID(void);
static void fdc_scan(void);

struct CmdDef { int cmd, cmd_length, res_length, cmd_direction; void (*handler)(void); };

static const CmdDef fdc_cmd_table[] = {
    {0x03, 3, 0, FDC_TO_CPU, fdc_specify}, // specify
    {0x04, 2, 1, FDC_TO_CPU, fdc_drvstat}, // sense device status
    {0x07, 2, 0, FDC_TO_CPU, fdc_recalib}, // recalibrate
    {0x08, 1, 2, FDC_TO_CPU, fdc_intstat}, // sense interrupt status
    {0x0f, 3, 0, FDC_TO_CPU, fdc_seek},    // seek
    {0x42, 9, 7, FDC_TO_CPU, fdc_readtrk}, // read diagnostic
    {0x45, 9, 7, CPU_TO_FDC, fdc_write},   // write data
    {0x46, 9, 7, FDC_TO_CPU, fdc_read},    // read data
    {0x49, 9, 7, CPU_TO_FDC, fdc_write},   // write deleted data
    {0x4a, 2, 7, FDC_TO_CPU, fdc_readID},  // read id
    {0x4c, 9, 7, FDC_TO_CPU, fdc_read},    // read deleted data
    {0x4d, 6, 7, CPU_TO_FDC, fdc_writeID}, // write id
    {0x51, 9, 7, CPU_TO_FDC, fdc_scan},    // scan equal
    {0x59, 9, 7, CPU_TO_FDC, fdc_scan},    // scan low or equal
    {0x5d, 9, 7, CPU_TO_FDC, fdc_scan},    // scan high or equal
};
#define MAX_CMD_COUNT (int)(sizeof(fdc_cmd_table) / sizeof(fdc_cmd_table[0]))

#define LOAD_RESULT_WITH_STATUS \
   FDC.result[RES_ST0] |= 0x40; /* AT */ \
   FDC.result[RES_ST1] |= 0x80; /* End of Cylinder */ \
   if (FDC.command[CMD_CODE] != 0x42) { /* continue only if not a read track command */ \
      if ((FDC.result[RES_ST1] & 0x7f) || (FDC.result[RES_ST2] & 0x7f)) { /* any 'error bits' set? */ \
         FDC.result[RES_ST1] &= 0x7f; /* mask out End of Cylinder */ \
         if ((FDC.result[RES_ST1] & 0x20) || (FDC.result[RES_ST2] & 0x20)) { /* DE and/or DD? */ \
            FDC.result[RES_ST2] &= 0xbf; /* mask out Control Mark */ \
         } \
         else if (FDC.result[RES_ST2] & 0x40) { /* Control Mark? */ \
            FDC.result[RES_ST0] &= 0x3f; /* mask out AT */ \
            FDC.result[RES_ST1] &= 0x7f; /* mask out End of Cylinder */ \
         } \
      } \
   }

#define LOAD_RESULT_WITH_CHRN \
   FDC.result[RES_C] = FDC.command[CMD_C]; /* load result with current CHRN values */ \
   FDC.result[RES_H] = FDC.command[CMD_H]; \
   FDC.result[RES_R] = FDC.command[CMD_R]; \
   FDC.result[RES_N] = FDC.command[CMD_N];

static void check_unit(void) {
    active_drive = (FDC.command[CMD_UNIT] & 1) ? &s_b : &s_a;
}

static int init_status_regs(void) {
    memset(&FDC.result, 0, sizeof(FDC.result)); // clear result codes buffer
    uint8_t val = FDC.command[CMD_UNIT] & 7;    // keep head and unit of command
    if ((active_drive->tracks == 0) || (!FDC.motor)) // no DSK in the drive, or drive motor is turned off?
        val |= 0x48; // Abnormal Termination + Not Ready
    FDC.result[RES_ST0] = val;
    return (val & 8); // whether drive is ready (0) or not (8)
}

/* The side a command reads: the head bit, on a single sided disk side 0. */
static unsigned select_track(void) {
    active_drive->current_side = (FDC.command[CMD_UNIT] & 4) >> 2;
    unsigned side = active_drive->sides ? active_drive->current_side : 0;
    load_track(active_drive, active_drive->current_track, side);
    active_track = &active_drive->track;
    return side;
}

static Sector *find_sector(uint8_t *requested_CHRN) {
    Sector *sector = NULL;
    int loop_count = 0; // detection of index hole counter
    unsigned idx = active_drive->current_sector;
    if (active_track->sectors == 0)
        return NULL;
    if (idx >= active_track->sectors)
        idx = 0;
    do {
        if (!memcmp(active_track->sector[idx].CHRN, requested_CHRN, 4)) { // sector matches requested ID?
            sector = &active_track->sector[idx];
            FDC.result[RES_ST2] &= ~(0x02 | 0x10); // remove possible Bad Cylinder + No Cylinder flags
            break;
        }
        uint8_t cylinder = active_track->sector[idx].CHRN[0];
        if (cylinder == 0xff)
            FDC.result[RES_ST2] |= 0x02; // Bad Cylinder
        else if (cylinder != FDC.command[CMD_C])
            FDC.result[RES_ST2] |= 0x10; // No Cylinder
        idx++;
        if (idx >= active_track->sectors) { // index hole
            idx = 0;
            loop_count++;
        }
    } while (loop_count < 2);
    if (FDC.result[RES_ST2] & 0x02)
        FDC.result[RES_ST2] &= ~0x10;
    active_drive->current_sector = idx;
    return sector;
}

static int command_sector_size(void) {
    if (FDC.command[CMD_N] == 0) {               // use DTL for length?
        int s = FDC.command[CMD_DTL];
        return s > 0x80 ? 0x80 : s;
    }
    return 128 << (FDC.command[CMD_N] & 7);
}

static void cmd_read(void) {
    Sector *sector;
loop:
    sector = find_sector(&FDC.command[CMD_C]);
    if (sector) {
        FDC.result[RES_ST1] = sector->flags[0] & 0x25; // copy ST1 to result, ignoring unused bits
        FDC.result[RES_ST2] = sector->flags[1] & 0x61; // copy ST2 to result, ignoring unused bits
        if (FDC.command[CMD_CODE] == 0x4c)       // read deleted data command?
            FDC.result[RES_ST2] ^= 0x40;         // invert Control Mark
        if ((FDC.flags & SKIP_flag) && (FDC.result[RES_ST2] &= 0x40)) { // skip sector?
            if (FDC.command[CMD_R] != FDC.command[CMD_EOT]) {
                FDC.command[CMD_R]++;
                goto loop;
            }
            LOAD_RESULT_WITH_STATUS
            LOAD_RESULT_WITH_CHRN
            FDC.phase = RESULT_PHASE;
        } else {
            if (FDC.result[RES_ST2] &= 0x40)     // AM opposite of what we want?
                FDC.command[CMD_EOT] = FDC.command[CMD_R]; // execution ends on this sector
            FDC.buffer_count = command_sector_size();
            FDC.buffer_ptr = sector_get_read_data(sector);
            FDC.buffer_endptr = active_track->data + active_track->size;
            read_status_delay = 1;
        }
    } else { // sector not found
        FDC.result[RES_ST0] |= 0x40; // AT
        FDC.result[RES_ST1] |= 0x04; // No Data
        LOAD_RESULT_WITH_CHRN
        FDC.phase = RESULT_PHASE;
    }
}

static void cmd_readtrk(void) {
    Sector *sector = &active_track->sector[active_drive->current_sector];
    if (memcmp(sector->CHRN, &FDC.command[CMD_C], 4)) // sector does not match requested ID?
        FDC.result[RES_ST1] |= 0x04; // No Data
    FDC.result[RES_ST2] &= 0xbf;
    FDC.result[RES_ST1] |= sector->flags[0] & 0x25;
    FDC.result[RES_ST2] |= sector->flags[1] & 0x61;
    FDC.buffer_count = command_sector_size();
    FDC.buffer_ptr = sector_get_read_data(sector);
    FDC.buffer_endptr = active_track->data + active_track->size;
    read_status_delay = 1;
}

static void cmd_scan(void) {
    Sector *sector;
loop:
    sector = find_sector(&FDC.command[CMD_C]);
    if (sector) {
        FDC.result[RES_ST1] = sector->flags[0] & 0x25;
        FDC.result[RES_ST2] = sector->flags[1] & 0x61;
        if ((FDC.flags & SKIP_flag) && (FDC.result[RES_ST2] &= 0x40)) {
            if (FDC.command[CMD_R] != FDC.command[CMD_EOT]) {
                FDC.command[CMD_R] += FDC.command[CMD_STP];
                goto loop;
            }
            LOAD_RESULT_WITH_STATUS
            LOAD_RESULT_WITH_CHRN
            FDC.phase = RESULT_PHASE;
        } else {
            if (FDC.result[RES_ST2] &= 0x40)
                FDC.command[CMD_EOT] = FDC.command[CMD_R];
            FDC.buffer_count = 128 << (FDC.command[CMD_N] & 7);
            FDC.buffer_ptr = sector_get_read_data(sector);
            FDC.buffer_endptr = active_track->data + active_track->size;
            FDC.flags &= ~SCANFAILED_flag;
            FDC.result[RES_ST2] |= 0x08; // assume data matches: set Scan Equal Hit
            read_status_delay = 1;
        }
    } else {
        FDC.result[RES_ST0] |= 0x40; // AT
        FDC.result[RES_ST1] |= 0x04; // No Data
        LOAD_RESULT_WITH_CHRN
        FDC.phase = RESULT_PHASE;
    }
}

static void fdc_specify(void) {
    FDC.phase = CMD_PHASE; // no result phase
}

static void fdc_drvstat(void) {
    check_unit();
    uint8_t val = FDC.command[CMD_UNIT] & 7;
    if (active_drive->write_protected || active_drive->tracks == 0)
        val |= 0x48; // Write Protect + Two Sided (?)
    if (active_drive->tracks && FDC.motor)
        val |= 0x20; // Ready
    if (active_drive->current_track == 0)
        val |= 0x10; // Track 0
    FDC.result[RES_ST0] = val;
    FDC.phase = RESULT_PHASE;
}

static void fdc_recalib(void) {
    FDC.command[CMD_C] = 0; // seek to track 0
    fdc_seek();
}

static void fdc_intstat(void) {
    uint8_t val = FDC.result[RES_ST0] & 0xf8; // clear Head Address and Unit bits
    if (FDC.flags & SEEKDRVA_flag) {
        val |= 0x20; // Seek End
        FDC.flags &= ~(SEEKDRVA_flag | STATUSDRVA_flag);
        FDC.result[RES_ST0] = val;
        FDC.result[RES_ST1] = s_a.current_track;
    } else if (FDC.flags & SEEKDRVB_flag) {
        val |= 0x21;
        FDC.flags &= ~(SEEKDRVB_flag | STATUSDRVB_flag);
        FDC.result[RES_ST0] = val;
        FDC.result[RES_ST1] = s_b.current_track;
    } else if (FDC.flags & STATUSDRVA_flag) {
        val = 0xc0; // status change
        if (s_a.tracks == 0 || !FDC.motor)
            val |= 0x08; // not ready
        FDC.flags &= ~STATUSDRVA_flag;
        FDC.result[RES_ST0] = val;
        FDC.result[RES_ST1] = s_a.current_track;
    } else if (FDC.flags & STATUSDRVB_flag) {
        val = 0xc1;
        if (s_b.tracks == 0 || !FDC.motor)
            val |= 0x08;
        FDC.flags &= ~STATUSDRVB_flag;
        FDC.result[RES_ST0] = val;
        FDC.result[RES_ST1] = s_b.current_track;
    } else {
        FDC.result[RES_ST0] = 0x80; // Invalid Command
        FDC.res_length = 1;
    }
    FDC.phase = RESULT_PHASE;
}

static void fdc_seek(void) {
    check_unit();
    if (init_status_regs() == 0) { // drive Ready?
        active_drive->current_track = FDC.command[CMD_C];
        if (active_drive->current_track >= TRACKMAX)
            active_drive->current_track = TRACKMAX - 1;
    }
    FDC.flags |= (FDC.command[CMD_UNIT] & 1) ? SEEKDRVB_flag : SEEKDRVA_flag;
    FDC.phase = CMD_PHASE; // no result phase
}

static void fdc_readtrk(void) {
    check_unit();
    if (init_status_regs() == 0) {
        select_track();
        if (active_track->sectors != 0) {
            FDC.command[CMD_R] = 1;
            active_drive->current_sector = 0;
            cmd_readtrk();
        } else {
            FDC.result[RES_ST0] |= 0x40; // AT
            FDC.result[RES_ST1] |= 0x01; // Missing AM
            LOAD_RESULT_WITH_CHRN
            FDC.phase = RESULT_PHASE;
        }
    } else {
        LOAD_RESULT_WITH_CHRN
        FDC.phase = RESULT_PHASE;
    }
}

/* Writing: the disk is write protected (nothing goes to the card). */
static void fdc_write(void) {
    check_unit();
    if (init_status_regs() == 0) {
        select_track();
        FDC.result[RES_ST0] |= 0x40; // AT
        FDC.result[RES_ST1] |= 0x02; // Not Writable
    }
    LOAD_RESULT_WITH_CHRN
    FDC.phase = RESULT_PHASE;
}

static void fdc_writeID(void) {
    fdc_write();
}

static void fdc_read(void) {
    check_unit();
    if (init_status_regs() == 0) {
        select_track();
        if (active_track->sectors != 0) {
            cmd_read();
        } else {
            FDC.result[RES_ST0] |= 0x40; // AT
            FDC.result[RES_ST1] |= 0x01; // Missing AM
            LOAD_RESULT_WITH_CHRN
            FDC.phase = RESULT_PHASE;
        }
    } else {
        LOAD_RESULT_WITH_CHRN
        FDC.phase = RESULT_PHASE;
    }
}

static void fdc_readID(void) {
    check_unit();
    if (init_status_regs() == 0) {
        select_track();
        if (active_track->sectors != 0) {
            unsigned idx = active_drive->current_sector;
            if (idx >= active_track->sectors)
                idx = 0;
            memcpy(&FDC.result[RES_C], active_track->sector[idx].CHRN, 4);
            active_drive->current_sector = idx + 1;
        } else {
            FDC.result[RES_ST0] |= 0x40; // AT
            FDC.result[RES_ST1] |= 0x01; // Missing AM
            LOAD_RESULT_WITH_CHRN
        }
    }
    FDC.phase = RESULT_PHASE;
}

static void fdc_scan(void) {
    check_unit();
    if (init_status_regs() == 0) {
        select_track();
        if (active_track->sectors != 0) {
            if (FDC.command[CMD_STP] > 2)
                FDC.command[CMD_STP] = 2;
            FDC.flags |= SCAN_flag;
            cmd_scan();
        } else {
            FDC.result[RES_ST0] |= 0x40;
            FDC.result[RES_ST1] |= 0x01;
            LOAD_RESULT_WITH_CHRN
            FDC.phase = RESULT_PHASE;
        }
    } else {
        LOAD_RESULT_WITH_CHRN
        FDC.phase = RESULT_PHASE;
    }
}

void gw_fdc_write(uint8_t val) {
    switch (FDC.phase) {
    case CMD_PHASE:
        if (FDC.byte_count) { // receiving command parameters?
            FDC.command[FDC.byte_count++] = val;
            if (FDC.byte_count == FDC.cmd_length) {
                FDC.byte_count = 0;
                FDC.phase = EXEC_PHASE;
                FDC.cmd_handler();
            }
        } else { // first command byte
            if (val & 0x20) { // skip DAM or DDAM?
                FDC.flags |= SKIP_flag;
                val &= ~0x20;
            } else {
                FDC.flags &= ~SKIP_flag;
            }
            int idx;
            for (idx = 0; idx < MAX_CMD_COUNT; idx++)
                if (fdc_cmd_table[idx].cmd == val)
                    break;
            if (idx != MAX_CMD_COUNT) {
                FDC.cmd_length = fdc_cmd_table[idx].cmd_length;
                FDC.res_length = fdc_cmd_table[idx].res_length;
                FDC.cmd_direction = fdc_cmd_table[idx].cmd_direction;
                FDC.cmd_handler = fdc_cmd_table[idx].handler;
                FDC.command[FDC.byte_count++] = val;
                if (FDC.byte_count == FDC.cmd_length) {
                    FDC.byte_count = 0;
                    FDC.phase = EXEC_PHASE;
                    FDC.cmd_handler();
                }
            } else { // unknown command
                FDC.result[0] = 0x80;
                FDC.res_length = 1;
                FDC.phase = RESULT_PHASE;
            }
        }
        break;
    case EXEC_PHASE:
        if (FDC.cmd_direction == CPU_TO_FDC && (FDC.flags & SCAN_flag)) {
            if (val != 0xff) { // no comparison on CPU byte = 0xff
                switch (FDC.command[CMD_CODE] & 0x1f) {
                case 0x11: // scan equal
                    if (val != *FDC.buffer_ptr) {
                        FDC.result[RES_ST2] &= 0xf7;
                        FDC.flags |= SCANFAILED_flag;
                    }
                    break;
                case 0x19: // scan low or equal
                    if (val != *FDC.buffer_ptr) FDC.result[RES_ST2] &= 0xf7;
                    if (val > *FDC.buffer_ptr) FDC.flags |= SCANFAILED_flag;
                    break;
                case 0x1d: // scan high or equal
                    if (val != *FDC.buffer_ptr) FDC.result[RES_ST2] &= 0xf7;
                    if (val < *FDC.buffer_ptr) FDC.flags |= SCANFAILED_flag;
                    break;
                }
            }
            FDC.buffer_ptr++;
            if (FDC.buffer_ptr >= FDC.buffer_endptr)
                FDC.buffer_ptr = active_track->data; // wrap around
            if (--FDC.buffer_count == 0) {
                if ((FDC.flags & SCANFAILED_flag) && FDC.command[CMD_R] != FDC.command[CMD_EOT]) {
                    FDC.command[CMD_R] += FDC.command[CMD_STP];
                    cmd_scan();
                } else {
                    if (FDC.flags & SCANFAILED_flag)
                        FDC.result[RES_ST2] |= 0x04; // Scan Not Satisfied
                    LOAD_RESULT_WITH_CHRN
                    FDC.phase = RESULT_PHASE;
                }
            }
        }
        break;
    }
}

uint8_t gw_fdc_status(void) {
    uint8_t val = 0x80; // data register ready
    if (FDC.phase == EXEC_PHASE) {
        if (read_status_delay) {
            val = 0x10; // FDC is busy
            read_status_delay--;
        } else {
            val |= 0x30; // executing & busy
        }
        if (FDC.cmd_direction == FDC_TO_CPU)
            val |= 0x40; // FDC is sending data to the CPU
    } else if (FDC.phase == RESULT_PHASE) {
        val |= 0x50; // sending data to the CPU, busy
    } else if (FDC.byte_count) { // receiving command parameters?
        val |= 0x10;
    }
    return val;
}

uint8_t gw_fdc_read(void) {
    uint8_t val = 0xff;
    switch (FDC.phase) {
    case EXEC_PHASE:
        if (FDC.cmd_direction == FDC_TO_CPU) {
            val = *FDC.buffer_ptr++;
            if (FDC.buffer_ptr >= FDC.buffer_endptr)
                FDC.buffer_ptr = active_track->data; // wrap around
            if (!(--FDC.buffer_count)) { // completed the data transfer?
                active_drive->current_sector++;
                if (FDC.command[CMD_CODE] == 0x42) { // read track command?
                    if (--FDC.command[CMD_EOT]) {
                        if (active_drive->current_sector >= active_track->sectors)
                            active_drive->current_sector = 0;
                        FDC.command[CMD_R]++;
                        cmd_readtrk();
                    } else {
                        LOAD_RESULT_WITH_STATUS
                        LOAD_RESULT_WITH_CHRN
                        FDC.phase = RESULT_PHASE;
                    }
                } else { // read (deleted) data
                    if (!((FDC.result[RES_ST1] & 0x31) || (FDC.result[RES_ST2] & 0x21))) { // no error bits set?
                        if (FDC.command[CMD_R] != FDC.command[CMD_EOT]) {
                            FDC.command[CMD_R]++;
                            cmd_read();
                        } else {
                            LOAD_RESULT_WITH_STATUS
                            LOAD_RESULT_WITH_CHRN
                            FDC.phase = RESULT_PHASE;
                        }
                    } else {
                        LOAD_RESULT_WITH_STATUS
                        LOAD_RESULT_WITH_CHRN
                        FDC.phase = RESULT_PHASE;
                    }
                }
            }
        }
        break;
    case RESULT_PHASE:
        val = FDC.result[FDC.byte_count++];
        if (FDC.byte_count == FDC.res_length) { // sent all result bytes?
            FDC.flags &= ~SCAN_flag;
            FDC.byte_count = 0;
            FDC.phase = CMD_PHASE;
        }
        break;
    }
    return val;
}

/* ------------------------------------------------------------------ */
/* The rest of the console                                             */
/* ------------------------------------------------------------------ */

void gw_fdc_reset(void) {
    memset(&FDC, 0, sizeof(FDC));
    FDC.phase = CMD_PHASE;
    FDC.flags = STATUSDRVA_flag | STATUSDRVB_flag;
    read_status_delay = 0;
    s_a.current_track = s_b.current_track = 0;
    s_a.current_sector = s_b.current_sector = 0;
    active_drive = &s_a;
    active_track = &s_a.track;
}

void gw_fdc_motor(bool on) {
    if (FDC.motor != (int)on) {
        FDC.motor = on;
        FDC.flags |= STATUSDRVA_flag | STATUSDRVB_flag;
    }
}

bool gw_fdc_was_read(void) {
    bool r = s_was_read;
    s_was_read = false;
    return r;
}

bool gw_fdc_insert(const char *path) {
    bool ok = open_image(&s_a, path);
    FDC.flags |= STATUSDRVA_flag;
    return ok;
}

void gw_fdc_eject(void) {
    eject(&s_a);
    FDC.flags |= STATUSDRVA_flag;
}

const char *gw_fdc_path(void) { return s_a.tracks ? s_a.path : ""; }

/* Whether Loader starts a disk: a boot sector (sector 1 of track 0 whose
 * bytes add up to 3 modulo 256, run before anything else) or the file
 * "DISK". The directory is
 * on the first track after the reserved ones (sector 1's disk spec; a disk
 * without one is the +3 format, one reserved track), in the track's first
 * four sectors: 32-byte entries, name and type with the top bits as flags. */
bool gw_dsk_has_boot(const char *path) {
    static Drive d;
    bool found = false;
    if (!open_image(&d, path))
        return false;
    s_a.loaded_track = -1;                       /* the track buffer is shared */
    load_track(&d, 0, 0);
    unsigned reserved = 1;
    for (unsigned i = 0; i < d.track.sectors; i++)
        if (d.track.sector[i].CHRN[2] == 1 && d.track.sector[i].size >= 16) {
            const uint8_t *spec = d.track.sector[i].data;
            if (spec[0] == 0 || spec[0] == 3)
                reserved = spec[5];
            if (d.track.sector[i].size >= 512) {
                unsigned sum = 0;
                for (int k = 0; k < 512; k++) sum += spec[k];
                if ((sum & 0xff) == 3)
                    found = true;               /* a boot sector */
            }
        }
    load_track(&d, reserved, 0);
    unsigned first = 0xff;
    for (unsigned i = 0; i < d.track.sectors; i++)
        if (d.track.sector[i].CHRN[2] < first) first = d.track.sector[i].CHRN[2];
    for (unsigned r = first; r < first + 4 && !found; r++)
        for (unsigned i = 0; i < d.track.sectors; i++) {
            Sector &s = d.track.sector[i];
            if (s.CHRN[2] != r || s.size < 512) continue;
            for (unsigned e = 0; e < 512; e += 32) {
                const uint8_t *en = s.data + e;
                char name[11];
                for (int k = 0; k < 11; k++) name[k] = en[1 + k] & 0x7f;
                if (en[0] < 16 && en[12] == 0 && !memcmp(name, "DISK       ", 11))
                    found = true;
            }
        }
    eject(&d);
    s_a.loaded_track = -1;
    return found;
}

/* The controller in the middle of a command (save states): its registers,
 * where the head is and how far into the sector it was. */
struct FdcState {
    int32_t motor, flags, phase, byte_count, buffer_count, cmd_length, res_length, cmd_direction;
    int32_t handler, buffer_off, read_status_delay;
    uint8_t command[12], result[8];
    uint8_t track, side, sector, unit;
};
static_assert(sizeof(FdcState) <= GW_FDC_STATE_SIZE, "FDC state too big");

void gw_fdc_save(uint8_t *out) {
    FdcState st;
    memset(&st, 0, sizeof(st));
    st.motor = FDC.motor; st.flags = FDC.flags; st.phase = FDC.phase;
    st.byte_count = FDC.byte_count; st.buffer_count = FDC.buffer_count;
    st.cmd_length = FDC.cmd_length; st.res_length = FDC.res_length;
    st.cmd_direction = FDC.cmd_direction;
    st.handler = -1;
    for (int i = 0; i < MAX_CMD_COUNT; i++)
        if (fdc_cmd_table[i].handler == FDC.cmd_handler) st.handler = i;
    st.buffer_off = (FDC.buffer_ptr && active_track->data) ? (int32_t)(FDC.buffer_ptr - active_track->data) : -1;
    st.read_status_delay = read_status_delay;
    memcpy(st.command, FDC.command, sizeof(st.command));
    memcpy(st.result, FDC.result, sizeof(st.result));
    st.track = s_a.current_track; st.side = s_a.current_side; st.sector = s_a.current_sector;
    st.unit = active_drive == &s_b;
    memset(out, 0, GW_FDC_STATE_SIZE);
    memcpy(out, &st, sizeof(st));
}

void gw_fdc_restore(const uint8_t *in) {
    FdcState st;
    memcpy(&st, in, sizeof(st));
    FDC.motor = st.motor; FDC.flags = st.flags; FDC.phase = st.phase;
    FDC.byte_count = st.byte_count; FDC.buffer_count = st.buffer_count;
    FDC.cmd_length = st.cmd_length; FDC.res_length = st.res_length;
    FDC.cmd_direction = st.cmd_direction;
    FDC.cmd_handler = (st.handler >= 0 && st.handler < MAX_CMD_COUNT) ? fdc_cmd_table[st.handler].handler : fdc_specify;
    read_status_delay = st.read_status_delay;
    memcpy(FDC.command, st.command, sizeof(st.command));
    memcpy(FDC.result, st.result, sizeof(st.result));
    s_a.current_track = st.track < TRACKMAX ? st.track : 0;
    s_a.current_side = st.side & 1;
    s_a.current_sector = st.sector;
    active_drive = st.unit ? &s_b : &s_a;
    /* the track the command was on, and the same place in it */
    unsigned side = active_drive->sides ? active_drive->current_side : 0;
    load_track(active_drive, active_drive->current_track, side);
    active_track = &active_drive->track;
    FDC.buffer_ptr = FDC.buffer_endptr = NULL;
    if (active_track->data) {
        FDC.buffer_endptr = active_track->data + active_track->size;
        if (st.buffer_off >= 0 && (unsigned)st.buffer_off < active_track->size)
            FDC.buffer_ptr = active_track->data + st.buffer_off;
    }
    if (FDC.phase == EXEC_PHASE && !FDC.buffer_ptr)
        FDC.phase = CMD_PHASE;
}
