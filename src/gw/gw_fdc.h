/* The Spectrum +3's disk drive (gw_fdc.cpp): a uPD765A and .dsk images. */
#pragma once
#include <stdint.h>

void gw_fdc_reset(void);
uint8_t gw_fdc_status(void);            /* IN 0x2FFD */
uint8_t gw_fdc_read(void);              /* IN 0x3FFD */
void gw_fdc_write(uint8_t val);         /* OUT 0x3FFD */
void gw_fdc_motor(bool on);             /* OUT 0x1FFD, bit 3 */
bool gw_fdc_was_read(void);             /* a sector was read since the last call */

bool gw_fdc_insert(const char *path);   /* a .dsk in drive A */
void gw_fdc_eject(void);
const char *gw_fdc_path(void);          /* "" without a disk */
bool gw_dsk_has_boot(const char *path); /* Loader starts it: a boot sector or "DISK" */
enum { GW_FDC_STATE_SIZE = 96 };
void gw_fdc_save(uint8_t *out);         /* GW_FDC_STATE_SIZE bytes, for save states */
void gw_fdc_restore(const uint8_t *in); /* after gw_fdc_insert() */
