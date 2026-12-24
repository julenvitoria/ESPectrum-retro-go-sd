/* ESPectrum on the Game & Watch: what the port's files share. */
#pragma once
#include <stdint.h>
#include <string>

enum { GW_ROM_48K, GW_ROM_128K, GW_ROM_PLUS2A, GW_ROM_PENTAGON, GW_ROM_TRDOS, GW_ROM_PLUS2, GW_ROM_COUNT };

/* 16 KB page `page` of a ROM set; a page of 0xFF if it cannot be had. */
const uint8_t *gw_rom(int set, int page);
/* Whether the set was found (on the card or built in). */
bool gw_rom_available(int set);

/* The emulated picture: 320x240, one palette index per byte, in the
 * ESP32's pixel order (pixels 2,3,0,1 in every 32-bit word). */
#define GW_ZX_W 320
#define GW_ZX_H 240
extern uint8_t *gw_zx_frame;
void gw_video_init(void);
/* Copies the picture to `dst` (320x240 bytes) in normal pixel order. */
void gw_video_present(uint8_t *dst);
/* The same without the border, stretched to 320x240. */
void gw_video_present_zoom(uint8_t *dst);
/* The 17 Spectrum colours (8 normal, 8 bright, orange) as 0x00RRGGBB. */
extern const uint32_t gw_zx_palette[17];

/* Brings the emulator up as the given model ("48K", "128K", "+2A", "Pentagon"). */
void gw_zx_setup(const char *arch);
/* Opens a snapshot or a tape (tapes on `tape_model`). */
bool gw_load_file(const std::string &path, const char *tape_model);
/* After FileESP::load(path): the tape as it was when the state was saved. */
void gw_esp_extra_restore(const std::string &esp_path);
/* Another tape in the deck (no LOAD typed): .tap waits, .tzx plays. */
bool gw_insert_tape(const std::string &path);
/* Another disk in drive A (no reset); the disk in it ("" if none). */
bool gw_insert_disk(const std::string &path);
const std::string &gw_disk_path(void);
/* The machine reset into BASIC as `model` ("48K"...). */
void gw_reset_model(const char *model);
extern const char *const gw_models[];    /* the models offered, in menu order */
extern const int gw_model_count;
int gw_model_index(const char *model);   /* in gw_models, 0 if not there */
const char *gw_model(void);              /* "48K" "128K" "+2" "+2A" "Pentagon" */
void gw_request_model(const char *model);
/* One frame of emulation; audioBuffer holds samplesPerFrame u8 samples. */
void gw_run_frame(void);
/* What the machine is loading from, for the load icon: it lasts a moment
 * after the last read, so that the icon does not flicker. */
enum { GW_LOAD_NONE, GW_LOAD_TAPE, GW_LOAD_DISK };
int gw_load_activity(void);
/* Called by ESPectrum::reset() when the model may have changed. */
void gw_machine_changed(void);

/* Messages ESPectrum shows on its OSD. */
void gw_message(const char *msg, int level);

/* A writable folder for the tape code's temporary files. */
std::string gw_tmp_dir(void);
