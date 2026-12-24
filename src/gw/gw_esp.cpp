/*
 * ESPectrum on the Game & Watch: the parts of ESPectrum.cpp, ESPConfig.cpp,
 * FileUtils.cpp and OSD*.cpp that the emulation sources need, without the
 * ESP32 (no FreeRTOS tasks, no PS/2, no VGA, no NVS). The frame loop, the
 * audio mix and the input live in gw_zx.cpp.
 *
 * Copyright (c) 2023-2025 Victor Iborra [Eremus] and David Crespo [dcrespo3d]
 * (ESPectrum, GPL-3.0-or-later); Game & Watch port (c) 2026 julenvitoria.
 */
#include <stdio.h>
#include <string>
#include "ESPectrum.h"
#include "ESPConfig.h"
#include "FileUtils.h"
#include "OSDMain.h"
#include "MemESP.h"
#include "Ports.h"
#include "Video.h"
#include "cpuESP.h"
#include "AySound.h"
#include "Tape.h"
#include "AudioIn.h"
#include "Z80_JLS/z80.h"
#include "gw_port.h"
#include "gw_keys.h"
#include "Snapshot.h"

using namespace std;

/* ------------------------------------------------------------------ */
/* Config (ESPConfig.cpp's defaults, Game & Watch choices marked GW)   */
/* ------------------------------------------------------------------ */
string   Config::arch = "48K";
string   Config::romSet = "48K";
string   Config::romSet48 = "48K";
string   Config::romSet128 = "128K";
string   Config::romSet2A = "+2A";
string   Config::romSet3 = "+3";
string   Config::romSetTK90X = "v1es";
string   Config::romSetTK95 = "95es";
string   Config::pref_arch = "48K";
string   Config::pref_romSet_48 = "48K";
string   Config::pref_romSet_128 = "128K";
string   Config::pref_romSet_2A = "+2A";
string   Config::pref_romSet_3 = "+3";
string   Config::pref_romSet_90X = "v1es";
string   Config::pref_romSet_95 = "95es";
string   Config::ram_file = NO_RAM_FILE;
string   Config::last_ram_file = NO_RAM_FILE;
bool     Config::slog_on = false;               // GW
bool     Config::aspect_16_9 = false;
uint8_t  Config::videomode = 0;
uint8_t  Config::esp32rev = 0;
uint8_t  Config::lang = 0;
bool     Config::AY48 = true;
bool     Config::Issue2 = false;
bool     Config::flashload = true;
bool     Config::tape_timing_rg = false;
uint8_t  Config::joystick1 = JOY_KEMPSTON;      // GW
uint8_t  Config::joystick2 = JOY_NONE;          // GW
uint16_t Config::joydef[24] = { 0 };
uint8_t  Config::joyPS2 = JOYPS2_NONE;          // GW
uint8_t  Config::AluTiming = 0;
uint8_t  Config::ps2_dev2 = 0;
bool     Config::CursorAsJoy = false;
int8_t   Config::CenterH = 0;
int8_t   Config::CenterV = 0;
string   Config::SNA_Path = "/";
string   Config::TAP_Path = "/";
string   Config::DSK_Path = "/";
string   Config::ESP_Path = "/";
uint16_t Config::SNA_begin_row = 1;
uint16_t Config::SNA_focus = 1;
uint8_t  Config::SNA_fdMode = 0;
string   Config::SNA_fileSearch = "";
uint16_t Config::TAP_begin_row = 1;
uint16_t Config::TAP_focus = 1;
uint8_t  Config::TAP_fdMode = 0;
string   Config::TAP_fileSearch = "";
uint16_t Config::DSK_begin_row = 1;
uint16_t Config::DSK_focus = 1;
uint8_t  Config::DSK_fdMode = 0;
string   Config::DSK_fileSearch = "";
uint16_t Config::ESP_begin_row = 1;
uint16_t Config::ESP_focus = 1;
uint8_t  Config::ESP_fdMode = 0;
string   Config::ESP_fileSearch = "";
uint8_t  Config::scanlines = 0;
uint8_t  Config::render = 0;
bool     Config::TABasfire1 = false;
bool     Config::StartMsg = false;
uint8_t  Config::port254default = 0xff;
uint8_t  Config::ALUTK = 1;
uint8_t  Config::DiskCtrl = 0;                  // GW: no Betadisk yet
bool     Config::TimeMachine = false;
uint8_t  Config::Covox = CovoxNONE;
int8_t   Config::volume = ESP_VOLUME_DEFAULT;
uint8_t  Config::mouse = 0;
uint8_t  Config::mousedpi = 2;
uint8_t  Config::rst_button = 0;
uint8_t  Config::rst_btn_action = RST_ACTION_RESET;
bool     Config::AudioInMode = false;
uint8_t  Config::AudioInGPIO = 0;
size_t   Config::psram_size = 0;
uint8_t  Config::Board = BOARD_LILYGO;
bool     Config::EarBoost = false;
bool     Config::MicBoost = false;
bool     Config::tapFPI = false;

bool Config::load() { return true; }
void Config::save() {}
void Config::save(string) {}
void Config::setJoyMap(uint8_t, uint8_t) {}

/* ROM pointers from gw_roms.cpp (SD card or built in). */
bool gw_plus3;      /* a +3: the +2A with its disk drive (gw_fdc.cpp) */

void Config::requestMachine(string newArch, string newRomSet) {
    arch = newArch;
    gw_plus3 = false;
    /* Without its ROMs, +2A runs as a 128K. */
    if (arch == "+2A" && !gw_rom_available(GW_ROM_PLUS2A)) arch = "128K";
    port254default = 0xff;
    if (arch == "48K") {
        romSet = romSet48 = "48K";
        /* without 48.rom, the 128K's second ROM is the same 48 BASIC */
        if (!gw_rom_available(GW_ROM_48K) && gw_rom_available(GW_ROM_128K))
            MemESP::rom[0] = (uint8_t *) gw_rom(GW_ROM_128K, 1);
        else
            MemESP::rom[0] = (uint8_t *) gw_rom(GW_ROM_48K, 0);
    } else if (arch == "128K") {
        /* The grey +2 is a 128K with ROMs of its own (ESPectrum's romSet
           "+2"); without them it is the 128K. */
        bool plus2 = (newRomSet == "+2" || newRomSet == "+2es") && gw_rom_available(GW_ROM_PLUS2);
        int set = plus2 ? GW_ROM_PLUS2 : GW_ROM_128K;
        romSet = romSet128 = plus2 ? "+2" : "128K";
        MemESP::rom[0] = (uint8_t *) gw_rom(set, 0);
        MemESP::rom[1] = (uint8_t *) gw_rom(set, 1);
    } else if (arch == "+2A") {
        /* ESPectrum runs the +3 as a +2A (the same machine and ROMs, less
           the disk drive); here romSet "+3" turns the drive on. */
        gw_plus3 = newRomSet == "+3";
        romSet = romSet2A = gw_plus3 ? "+3" : "+2A";
        for (int i = 0; i < 4; i++)
            MemESP::rom[i] = (uint8_t *) gw_rom(GW_ROM_PLUS2A, i);
    } else if (arch == "Pentagon") {
        romSet = "Pentagon";
        /* (128K SNA snapshots open as Pentagon, as in ESPectrum; without the
           Pentagon ROMs the 128K ones are close enough to run them) */
        int set = gw_rom_available(GW_ROM_PENTAGON) ? GW_ROM_PENTAGON : GW_ROM_128K;
        MemESP::rom[0] = (uint8_t *) gw_rom(set, 0);
        MemESP::rom[1] = (uint8_t *) gw_rom(set, 1);
    } else {
        /* TK90X/TK95/+3: not offered on the Game & Watch; fall back to 48K */
        arch = "48K";
        romSet = romSet48 = "48K";
        MemESP::rom[0] = (uint8_t *) gw_rom(GW_ROM_48K, 0);
    }
    MemESP::rom[4] = (uint8_t *) gw_rom(GW_ROM_TRDOS, 0);
}

/* ------------------------------------------------------------------ */
/* FileUtils                                                           */
/* ------------------------------------------------------------------ */
string FileUtils::MountPoint = MOUNT_POINT_SD;
bool FileUtils::SDReady = true;
string FileUtils::SNA_Path = "/";
string FileUtils::TAP_Path = "/";
string FileUtils::DSK_Path = "/";
string FileUtils::ESP_Path = "/";
string FileUtils::ROM_Path = "/";
string FileUtils::LIB_Path = "/";
DISK_FTYPE FileUtils::fileTypes[5];

string FileUtils::getLCaseExt(const string& filename) {
    size_t dot = filename.find_last_of('.');
    if (dot == string::npos)
        return "";
    string ext = filename.substr(dot + 1);
    for (size_t i = 0; i < ext.size(); i++)
        if (ext[i] >= 'A' && ext[i] <= 'Z')
            ext[i] = ext[i] - 'A' + 'a';
    return ext;
}

size_t FileUtils::fileSize(const char *mFile) {
    FILE *f = fopen(mFile, "rb");
    if (!f)
        return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fclose(f);
    return n < 0 ? 0 : (size_t)n;
}

bool FileUtils::hasTAPextension(string filename) { return getLCaseExt(filename) == "tap"; }
bool FileUtils::hasTZXextension(string filename) {
    string e = getLCaseExt(filename);
    return e == "tzx" || e == "cdt";
}
void FileUtils::deleteFilesWithExtension(const char *, const char *) {}
string FileUtils::createTmpDir() { return gw_tmp_dir(); }

/* ------------------------------------------------------------------ */
/* OSD                                                                 */
/* ------------------------------------------------------------------ */
unsigned short OSD::scrW = 320;
unsigned short OSD::scrH = 240;
void OSD::osdCenteredMsg(string msg, uint8_t warn_level) { gw_message(msg.c_str(), warn_level); }
void OSD::osdCenteredMsg(string msg, uint8_t warn_level, uint16_t) { gw_message(msg.c_str(), warn_level); }
void OSD::esp_hard_reset() { ESPectrum::reset(); }

/* ------------------------------------------------------------------ */
/* AudioIn: no line-in on the Game & Watch                             */
/* ------------------------------------------------------------------ */
volatile uint8_t AudioIn::Status = AUDIOIN_STOP;
volatile uint8_t *AudioIn::Buffer = NULL;
volatile int AudioIn::Bufsize = 0;
volatile int AudioIn::sample_index = 0;
double AudioIn::Factor = 0;
uint64_t AudioIn::Basepos = 0;
volatile uint32_t *AudioIn::gpio_in = NULL;
volatile uint32_t AudioIn::gpio_mask = 0;
void AudioIn::Init() {}
void AudioIn::GPIOSetup() {}
void AudioIn::Start() {}
void AudioIn::Play() {}
void AudioIn::Stop() {}
void AudioIn::Pause() {}
void AudioIn::Resume() {}
void AudioIn::PrepareFrame() {}
uint8_t AudioIn::GetLevel() { return 0; }

/* ------------------------------------------------------------------ */
/* ESPectrum                                                           */
/* ------------------------------------------------------------------ */
fabgl::PS2Controller ESPectrum::PS2Controller;
uint8_t ESPectrum::joystick1 = JOY_KEMPSTON;
uint8_t ESPectrum::joystick2 = JOY_NONE;
fabgl::VirtualKey ESPectrum::JoyVKTranslation[24];
fabgl::VirtualKey ESPectrum::VK_ESPECTRUM_FIRE1;
fabgl::VirtualKey ESPectrum::VK_ESPECTRUM_FIRE2;
fabgl::VirtualKey ESPectrum::VK_ESPECTRUM_TAB;
fabgl::VirtualKey ESPectrum::VK_ESPECTRUM_GRAVEACCENT;

uint8_t ESPectrum::audioBuffer[ESP_AUDIO_SAMPLES_PENTAGON] = { 0 };
uint8_t ESPectrum::SamplebufCOVOX[ESP_AUDIO_SAMPLES_PENTAGON] = { 0 };
uint32_t ESPectrum::audbufcntCOVOX = 0;
uint32_t ESPectrum::faudbufcntCOVOX = 0;
uint8_t ESPectrum::covoxData[4];
uint16_t ESPectrum::covoxMix;
uint16_t ESPectrum::fcovoxMix;
static uint32_t s_overSamplebuf[ESP_AUDIO_SAMPLES_PENTAGON];
uint32_t *ESPectrum::overSamplebuf = s_overSamplebuf;
unsigned char ESPectrum::audioSampleDivider;
unsigned char ESPectrum::audioAYDivider;
unsigned char ESPectrum::audioCOVOXDivider;
unsigned char ESPectrum::audioOverSampleDivider;
signed char ESPectrum::aud_volume = 0;
uint32_t ESPectrum::audbufcnt = 0;
uint32_t ESPectrum::audbufcntover = 0;
uint32_t ESPectrum::faudbufcntover = 0;
uint32_t ESPectrum::audbufcntAY = 0;
uint32_t ESPectrum::faudbufcntAY = 0;
int ESPectrum::lastaudioBit = 0;
int ESPectrum::flastaudioBit = 0;
int ESPectrum::samplesPerFrame = ESP_AUDIO_SAMPLES_48;
bool ESPectrum::AY_emu = false;
int ESPectrum::Audio_freq[4];
int ESPectrum::audioBitBuf = 0;
unsigned char ESPectrum::audioBitbufCount = 0;
uint8_t ESPectrum::aud_active_sources = 0;
uint8_t ESPectrum::ESP_delay = 1;
int ESPectrum::sync_cnt = 0;
int ESPectrum::TapeNameScroller = 0;
int64_t ESPectrum::ts_start;
int64_t ESPectrum::target[4];
double ESPectrum::totalseconds = 0;
double ESPectrum::totalsecondsnodelay = 0;
int64_t ESPectrum::elapsed;
int64_t ESPectrum::idle;
int ESPectrum::ESPoffset = 0;
int ESPectrum::ESPtestvar = 0;
int ESPectrum::ESPtestvar1 = 0;
int ESPectrum::ESPtestvar2 = 0;
volatile bool ESPectrum::vsync = false;
TaskHandle_t ESPectrum::audioTaskHandle;
bool ESPectrum::ps2kbd = false;
bool ESPectrum::ps2kbd2 = false;
bool ESPectrum::ps2mouse = false;
int ESPectrum::zxDelay = 0;
bool ESPectrum::trdos = false;
rvmWD1793 ESPectrum::fdd;
bool ESPectrum::rst_button = false;
int32_t ESPectrum::mouseX = 0;
int32_t ESPectrum::mouseY = 0;
bool ESPectrum::mouseButtonL = false;
bool ESPectrum::mouseButtonR = false;

void ESPectrum::showMemInfo(const char *) {}
void ESPectrum::processKeyboard() {}
void ESPectrum::bootKeyboard(int) {}
bool ESPectrum::readKbd(fabgl::VirtualKeyItem *) { return false; }
void ESPectrum::readKbdJoy() {}
void ESPectrum::setup() {}
void ESPectrum::loop() {}
void ESPectrum::audioTask(void *) {}

/* ESPectrum::reset() without the ESP32 audio output and the AudioIn. */
void ESPectrum::reset() {
    for (int i = 0; i < 128; i++) Ports::port[i] = 0xFF;
    Ports::port254 = 0;
    Ports::LastOutTo1FFD = 0;
    if (Config::joystick1 == JOY_KEMPSTON || Config::joystick2 == JOY_KEMPSTON) Ports::port[0x1f] = 0;
    if (Config::joystick1 == JOY_FULLER || Config::joystick2 == JOY_FULLER) Ports::port[0x7f] = 0xff;
    ESPectrum::joystick1 = Config::joystick1;
    ESPectrum::joystick2 = Config::joystick2;

    MemESP::Reset();
    VIDEO::Reset();

    if (Config::DiskCtrl != 0 || Z80Ops::isPentagon)
        rvmWD1793Reset(&fdd);
    gw_fdc_reset();

    Tape::tapeStatus = TAPE_STOPPED;
    Tape::tapePhase = TAPE_PHASE_STOPPED;
    Tape::SaveStatus = SAVE_STOPPED;
    Tape::romLoading = false;
    if (Z80Ops::is128 || Z80Ops::is2a3)
        Tape::tapeCompensation = FACTOR128K;
    else
        Tape::tapeCompensation = 1;
    if (Tape::tape != NULL && Tape::tapeFileType == TAPE_FTYPE_TAP)
        Tape::TAP_setBlockTimings();

    for (int i = 0; i < ESP_AUDIO_SAMPLES_PENTAGON; i++) {
        overSamplebuf[i] = 0;
        audioBuffer[i] = 0;
        AySound::SamplebufAY[i] = 0;
    }
    lastaudioBit = 0;

    if (Config::arch == "48K") {
        samplesPerFrame = ESP_AUDIO_SAMPLES_48;
        audioOverSampleDivider = ESP_AUDIO_OVERSAMPLES_DIV_48;
        audioAYDivider = ESP_AUDIO_AY_DIV_48;
        audioSampleDivider = ESP_AUDIO_SAMPLES_DIV_48;
        AY_emu = Config::AY48;
        Audio_freq[0] = Audio_freq[1] = ESP_AUDIO_FREQ_48;
    } else if (Config::arch == "Pentagon") {
        samplesPerFrame = ESP_AUDIO_SAMPLES_PENTAGON;
        audioOverSampleDivider = ESP_AUDIO_OVERSAMPLES_DIV_PENTAGON;
        audioAYDivider = ESP_AUDIO_AY_DIV_PENTAGON;
        audioSampleDivider = ESP_AUDIO_SAMPLES_DIV_PENTAGON;
        AY_emu = true;
        Audio_freq[0] = Audio_freq[1] = ESP_AUDIO_FREQ_PENTAGON;
    } else { /* 128K, +2A */
        samplesPerFrame = ESP_AUDIO_SAMPLES_128;
        audioOverSampleDivider = ESP_AUDIO_OVERSAMPLES_DIV_128;
        audioAYDivider = ESP_AUDIO_AY_DIV_128;
        audioSampleDivider = ESP_AUDIO_SAMPLES_DIV_128;
        AY_emu = true;
        Audio_freq[0] = Audio_freq[1] = ESP_AUDIO_FREQ_128;
    }
    Audio_freq[2] = Audio_freq[3] = Audio_freq[0];
    audioCOVOXDivider = audioAYDivider;
    covoxData[0] = covoxData[1] = covoxData[2] = covoxData[3] = 0;
    ESPoffset = 0;

    AySound::init();
    AySound::set_sound_format(Audio_freq[ESP_delay], 1, 8);
    AySound::set_stereo(AYEMU_MONO, NULL);
    AySound::reset();
    aud_active_sources = (Config::Covox & 0x01) | (AY_emu << 1);

    CPU::reset();
    gw_machine_changed();
}

/* Sampling, as ESPectrum.cpp: called by the emulation as T-states pass. */
IRAM_ATTR void ESPectrum::BeeperGetSample() {
    uint32_t audbufpos = CPU::tstates / audioOverSampleDivider;
    for (; audbufcnt < audbufpos; audbufcnt++) {
        audioBitBuf += lastaudioBit;
        if (++audioBitbufCount == audioSampleDivider) {
            overSamplebuf[audbufcntover++] = audioBitBuf;
            audioBitBuf = 0;
            audioBitbufCount = 0;
        }
    }
}

IRAM_ATTR void ESPectrum::AYGetSample() {
    uint32_t audbufpos = CPU::tstates / audioAYDivider;
    if (audbufpos > audbufcntAY) {
        AySound::gen_sound(audbufpos - audbufcntAY, audbufcntAY);
        audbufcntAY = audbufpos;
    }
}

IRAM_ATTR void ESPectrum::COVOXGetSample() {
    uint32_t audbufpos = CPU::tstates / audioCOVOXDivider;
    if (audbufpos > audbufcntCOVOX) {
        covoxMix = (covoxData[0] + covoxData[1] + covoxData[2] + covoxData[3]) >> 2;
        for (uint32_t i = audbufcntCOVOX; i < audbufpos; i++)
            SamplebufCOVOX[i] = covoxMix;
        audbufcntCOVOX = audbufpos;
    }
}

/* One frame of emulation, then the frame's audio, as ESPectrum::loop()
 * and audioTask() did between them. Leaves samplesPerFrame unsigned 8-bit
 * samples in audioBuffer. */
static std::string s_disk_path;   /* the TR-DOS disk in drive A, if any */

/* Keys typed by the core itself (TR-DOS's RUN): one step a frame. Each step
 * is a key (zx_keys index) held for some frames, or -1 for a pause. */
/* Typed keys: each step holds key (+ mod) for `frames` frames; key -1 is
 * a pause. A step with `cursor` first waits for the editor, its flashing
 * cursor in the lower screen's attributes: keys pressed while TR-DOS is
 * still starting are read and thrown away. */
struct AutoStep { int8_t key, mod; uint8_t frames; bool cursor; };   /* key/mod -1: none */
enum { AUTO_MAX = 48, CURSOR_TIMEOUT = 750 };
static AutoStep s_auto[AUTO_MAX];
static int s_auto_n, s_auto_i, s_auto_left, s_cursor_wait;

static void autotype(const AutoStep *steps, int n) {
    s_auto_n = n < AUTO_MAX ? n : AUTO_MAX;
    memcpy(s_auto, steps, s_auto_n * sizeof(AutoStep));
    s_auto_i = 0;
    s_auto_left = s_auto_n ? s_auto[0].frames : 0;
    s_cursor_wait = 0;
}

static bool editor_cursor(void) {
    for (int a = 0x5A00; a < 0x5B00; a++)
        if (MemESP::readbyte(a) & 0x80)
            return true;
    return false;
}

static void autotype_frame(void) {
    while (s_auto_i < s_auto_n) {
        AutoStep &st = s_auto[s_auto_i];
        if (st.cursor && s_cursor_wait >= 0) {
            if (++s_cursor_wait > CURSOR_TIMEOUT) {     /* no editor: give up */
                s_auto_n = 0;
                return;
            }
            if (!editor_cursor())
                return;
            s_cursor_wait = -1;
        }
        if (s_auto_left > 0) {
            for (int k : { (int)st.key, (int)st.mod })
                if (k >= 0)
                    Ports::port[zx_keys[k].row] &= ~(1 << zx_keys[k].bit);
            s_auto_left--;
            return;
        }
        if (++s_auto_i < s_auto_n) {
            s_auto_left = s_auto[s_auto_i].frames;
            s_cursor_wait = 0;
        }
    }
}

/* A TR-DOS disk's catalogue: whether it has a BASIC "boot", else the name
 * of its first BASIC program (trailing spaces cut). .trd: 16-byte entries
 * from offset 0; .scl: "SINCLAIR", a count, then 14-byte entries. */
static bool trdos_catalog(const std::string &path, bool scl, bool *boot, char first[9]) {
    *boot = false;
    first[0] = 0;
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return false;
    uint8_t e[16];
    int count = 128, size = 16;
    if (scl) {
        uint8_t h[9];
        if (fread(h, 1, 9, f) != 9) { fclose(f); return false; }
        count = h[8];
        size = 14;
    }
    for (int i = 0; i < count && fread(e, 1, size, f) == (size_t)size; i++) {
        if (!scl && e[0] == 0)
            break;
        if (e[0] == 1 || e[8] != 'B')
            continue;
        if (!memcmp(e, "boot    ", 8))
            *boot = true;
        else if (!first[0]) {
            memcpy(first, e, 8);
            first[8] = 0;
            for (int j = 7; j >= 0 && first[j] == ' '; j--)
                first[j] = 0;
        }
    }
    fclose(f);
    return true;
}

/* RUN (R in K mode), or RUN "name" when the disk has no "boot", + ENTER. */
static void trdos_autorun(const std::string &path, bool scl) {
    bool boot;
    char name[9];
    AutoStep st[AUTO_MAX];
    int n = 0;
    st[n++] = { -1, -1, 10, true };                 /* the editor is up */
    st[n++] = { 13, -1, 3, false };                 /* R: RUN */
    st[n++] = { -1, -1, 6, false };
    if (trdos_catalog(path, scl, &boot, name) && !boot && name[0]) {
        AutoStep q[20];
        int m = 0;
        bool ok = true;
        q[m++] = { 19, ZX_KEY_SYM, 3, false };      /* SYM+P: " */
        q[m++] = { -1, -1, 6, false };
        for (const char *c = name; *c && ok; c++) {
            char u = *c >= 'a' && *c <= 'z' ? *c - 32 : *c;
            char lbl[2] = { u, 0 };
            int k = u == ' ' ? ZX_KEY_SPACE : zx_key_find(lbl);
            if (k < 0) { ok = false; break; }
            q[m++] = { (int8_t)k, (int8_t)(*c >= 'A' && *c <= 'Z' ? ZX_KEY_CAPS : -1), 3, false };
            q[m++] = { -1, -1, 6, false };
        }
        q[m++] = { 19, ZX_KEY_SYM, 3, false };
        q[m++] = { -1, -1, 6, false };
        if (ok) {
            memcpy(&st[n], q, m * sizeof(AutoStep));
            n += m;
            printf("zx: no boot on the disk, RUN \"%s\"\n", name);
        }
    }
    st[n++] = { ZX_KEY_ENTER, -1, 3, false };
    autotype(st, n);
}

/* ------------------------------------------------------------------ */
/* .tap files with a loader of their own                               */
/* ------------------------------------------------------------------ */
/* A .tap is flash-loaded through the ROM's LOAD trap. A game that loads
 * the rest with its own loader, from RAM, never reaches the trap, and on
 * the ESP32 the player presses play. Here: when, shortly after a block
 * was flash-loaded (or a tape put in), a program in RAM keeps reading the
 * EAR bit with the tape stopped, the tape starts playing; when the ROM
 * loader comes back, the trap stops it at the start of its block and the
 * flash load goes on from there. */

unsigned gw_ear_polls, gw_ear_polls_rom;
static unsigned s_frame;
static unsigned s_tape_event = 0x80000000u;   /* frame of the last trap / insert */
static bool     s_tape_inserted;              /* put in by hand: may start at block 0 */
static int      s_poll_frames;
static bool     s_autoplay;

/* The load icon (gw_load_activity) */
static int s_load_from, s_load_frames;
enum { LOAD_ICON_FRAMES = 25 };

enum { POLLS_PER_FRAME = 400, POLL_FRAMES = 25, EVENT_WINDOW = 250 };

void gw_tape_trap(void) {
    s_load_from = GW_LOAD_TAPE;            /* a .tap block, flash-loaded */
    s_load_frames = LOAD_ICON_FRAMES;
    s_tape_event = s_frame;
    s_tape_inserted = false;
    s_poll_frames = 0;
    if (s_autoplay) {
        s_autoplay = false;
        if (Tape::tapeStatus == TAPE_LOADING && Tape::tapeFileType == TAPE_FTYPE_TAP) {
            Tape::Stop();
            Tape::CalcTapBlockPos(Tape::tapeCurBlock);
        }
    }
}

static void tape_event(bool inserted) {
    s_tape_event = s_frame;
    s_tape_inserted = inserted;
    s_poll_frames = 0;
    s_autoplay = false;
}

static void tape_autoplay_frame(void) {
    unsigned polls = gw_ear_polls, polls_rom = gw_ear_polls_rom;
    gw_ear_polls = gw_ear_polls_rom = 0;
    if (Tape::tapeStatus == TAPE_LOADING) {
        s_poll_frames = 0;
        return;
    }
    s_autoplay = false;
    bool go;
    if (Tape::tapeFileType == TAPE_FTYPE_TZX)
        /* A .tzx stopped by a "stop the tape" block in the middle: the next
           part plays when a loader, the ROM's or the game's, waits for it. */
        go = Tape::tape != NULL && Tape::tapeCurBlock > 0 && Tape::tapeCurBlock < Tape::tapeNumBlocks
             && polls + polls_rom >= POLLS_PER_FRAME;
    else
        go = Tape::tapeFileType == TAPE_FTYPE_TAP && Tape::tape != NULL
             && s_frame - s_tape_event <= EVENT_WINDOW
             && (Tape::tapeCurBlock != 0 || s_tape_inserted)
             && polls >= POLLS_PER_FRAME;
    s_poll_frames = go ? s_poll_frames + 1 : 0;
    if (s_poll_frames >= POLL_FRAMES) {
        s_poll_frames = 0;
        Tape::Play();
        if (Tape::tapeStatus == TAPE_LOADING) {
            s_autoplay = Tape::tapeFileType == TAPE_FTYPE_TAP;
            printf("zx: a loader is waiting, the tape plays from block %d\n", Tape::tapeCurBlock);
        }
    }
}

/* ------------------------------------------------------------------ */
/* 128K games on tapes opened on a 48K                                 */
/* ------------------------------------------------------------------ */
/* A tape opens on the model of the options (48K by default). A game that
 * needs a 128K resets the 48K once it has loaded a block or two: the ROM's
 * "(c) 1982 Sinclair Research Ltd" on the last line. Then the tape opens
 * again on a 128K, once. */

static std::string s_tape_path;
static bool s_tape_retry;            /* armed by a 48K tape load */
static unsigned s_tape_loaded_at;

static bool copyright_48_on_screen(void) {
    static const char msg[] = "\x7f 1982 Sinclair";
    const uint8_t *font = MemESP::rom[0] + 0x3D00;
    for (int col = 0; msg[col]; col++) {
        int c = (uint8_t)msg[col] - 32;
        for (int y = 0; y < 8; y++) {
            int py = 23 * 8 + y;
            int a = 0x4000 | ((py & 0xC0) << 5) | ((py & 7) << 8) | ((py & 0x38) << 2) | col;
            if (MemESP::readbyte(a) != font[c * 8 + y])
                return false;
        }
    }
    return true;
}

static void tape_model_frame(void) {
    if (!s_tape_retry || (s_frame & 15))
        return;
    if (s_frame - s_tape_loaded_at > 50 * 300 || !Z80Ops::is48) {   /* 5 minutes */
        s_tape_retry = false;
        return;
    }
    if (Z80::getRegPC() < 0x4000 && copyright_48_on_screen()) {
        s_tape_retry = false;
        printf("zx: the game reset the 48K: opening the tape on a 128K\n");
        std::string path = s_tape_path;
        gw_load_file(path, "128K");
        s_tape_retry = false;
    }
}

static void load_activity_frame(void) {
    bool fdc = gw_fdc_was_read();
    if (s_load_frames)
        s_load_frames--;
    if (fdc || ESPectrum::fdd.led)          /* the +3's drive, TR-DOS's */
        s_load_from = GW_LOAD_DISK;
    else if (Tape::tapeStatus == TAPE_LOADING)
        s_load_from = GW_LOAD_TAPE;
    else
        return;
    s_load_frames = LOAD_ICON_FRAMES;
}

int gw_load_activity(void) { return s_load_frames ? s_load_from : GW_LOAD_NONE; }

void gw_run_frame(void) {
    autotype_frame();
    CPU::loop();
    s_frame++;
    load_activity_frame();
    tape_autoplay_frame();
    tape_model_frame();

    int n = ESPectrum::samplesPerFrame;
    uint32_t cnt = ESPectrum::audbufcntover;
    int bitbuf = ESPectrum::audioBitBuf;
    int bitcnt = ESPectrum::audioBitbufCount;
    if (cnt < (uint32_t)n)
        ESPectrum::overSamplebuf[cnt++] = bitbuf + (ESPectrum::lastaudioBit * (ESPectrum::audioSampleDivider - bitcnt));
    bitbuf = ESPectrum::lastaudioBit * ESPectrum::audioSampleDivider;
    for (; cnt < (uint32_t)n;)
        ESPectrum::overSamplebuf[cnt++] = bitbuf;

    if (ESPectrum::aud_active_sources & 2) {
        if (ESPectrum::audbufcntAY < (uint32_t)n)
            AySound::gen_sound(n - ESPectrum::audbufcntAY, ESPectrum::audbufcntAY);
        for (int i = 0; i < n; i++) {
            int s = (ESPectrum::overSamplebuf[i] / ESPectrum::audioSampleDivider) + AySound::SamplebufAY[i];
            ESPectrum::audioBuffer[i] = s > 255 ? 255 : s;
        }
    } else {
        for (int i = 0; i < n; i++)
            ESPectrum::audioBuffer[i] = ESPectrum::overSamplebuf[i] / ESPectrum::audioSampleDivider;
    }

    if (!(VIDEO::flash_ctr++ & 0x0f))
        VIDEO::flashing ^= 0x80;
}

/* The models offered: ESPectrum's machines, plus "+2", which ESPectrum
 * calls a 128K with the "+2" ROM set. */
const char *const gw_models[] = { "48K", "128K", "+2", "+2A", "+3", "Pentagon" };
const int gw_model_count = sizeof(gw_models) / sizeof(gw_models[0]);

int gw_model_index(const char *model) {
    for (int i = 0; i < gw_model_count; i++)
        if (!strcmp(gw_models[i], model)) return i;
    return 0;
}

const char *gw_model(void) {
    if (Config::arch == "128K" && Config::romSet == "+2") return "+2";
    if (Config::arch == "+2A" && gw_plus3) return "+3";
    return Config::arch.c_str();
}

void gw_request_model(const char *model) {
    if (!strcmp(model, "+2")) Config::requestMachine("128K", "+2");
    else if (!strcmp(model, "+3")) Config::requestMachine("+2A", "+3");
    else Config::requestMachine(model, "");
}

/* ESPectrum::setup() for the Game & Watch: everything once, then a reset. */
void gw_zx_setup(const char *arch) {
    MemESP::Init();
    gw_request_model(arch);
    VIDEO::Init();
    gw_video_init();
    Tape::Init();
    Tape::tapeFileName = "none";
    Z80::create();
    rvmWD1793Reset(&ESPectrum::fdd);
    ESPectrum::reset();
}

/* Opens a game: a snapshot (.z80 .sna .sp .esp) as it says, a tape (.tap
 * .tzx) on `tape_model`: a .tap through ESPectrum's flash load (instant),
 * a .tzx typed LOAD "" and played as a real tape. */
bool gw_load_file(const std::string &path, const char *tape_model) {
    std::string ext = FileUtils::getLCaseExt(path);
    if (ext == "tap" || ext == "tzx") {
        /* "128" in the name (DD3-128.tap, NARC128.TAP): a 128K game, opened
           on a 128K at once rather than after it has reset the 48K. */
        size_t sl0 = path.find_last_of('/');
        if (!strcmp(tape_model, "48K") && path.find("128", sl0 == std::string::npos ? 0 : sl0) != std::string::npos)
            tape_model = "128K";
        if (strcmp(gw_model(), tape_model)) {
            gw_request_model(tape_model);
            ESPectrum::reset();
        }
        size_t sl = path.find_last_of('/');
        FileUtils::TAP_Path = sl == std::string::npos ? "" : path.substr(0, sl + 1);
        std::string name = sl == std::string::npos ? path : path.substr(sl + 1);
        Tape::LoadTape("R" + name);
        if (Tape::tape == NULL)
            return false;
        tape_event(false);
        s_tape_path = path;
        s_tape_retry = Z80Ops::is48;
        s_tape_loaded_at = s_frame;
        if (ext == "tzx") {
            if (Z80Ops::is48) FileZ80::loader48(); else FileZ80::loader128();
            Tape::Play();
        }
        return true;
    }
    s_disk_path.clear();
    gw_fdc_eject();
    if (ext == "dsk") {
        /* A +3 disk: the +3, and ENTER on its menu's first line, Loader,
           which boots the disk. A disk without "DISK" (Loader would ask for
           a tape): +3 BASIC on the second line, and CAT, which lists it. */
        if (!gw_rom_available(GW_ROM_PLUS2A))
            return false;
        gw_request_model("+3");
        ESPectrum::reset();
        if (!gw_fdc_insert(path.c_str()))
            return false;
        s_disk_path = path;
        if (gw_dsk_has_boot(path.c_str())) {
            static const AutoStep loader[] = { { -1, -1, 120, false }, { ZX_KEY_ENTER, -1, 3, false } };
            autotype(loader, 2);
        } else {
            int c = zx_key_find("C"), a = zx_key_find("A"), t = zx_key_find("T"), six = zx_key_find("6");
            const AutoStep cat[] = {
                { -1, -1, 200, false },                                         /* the menu is up */
                { (int8_t)six, ZX_KEY_CAPS, 3, false }, { -1, -1, 25, false },  /* down: +3 BASIC */
                { ZX_KEY_ENTER, -1, 3, false },
                { -1, -1, 50, false },                                          /* the editor is up */
                { (int8_t)c, -1, 3, false }, { -1, -1, 6, false },
                { (int8_t)a, -1, 3, false }, { -1, -1, 6, false },
                { (int8_t)t, -1, 3, false }, { -1, -1, 6, false },
                { ZX_KEY_ENTER, -1, 3, false },
            };
            autotype(cat, sizeof(cat) / sizeof(cat[0]));
            printf("zx: no DISK on the disk, CAT\n");
        }
        return true;
    }
    if (ext == "trd" || ext == "scl") {
        /* A TR-DOS disk: Pentagon with the Beta Disk, reset into TR-DOS and
           RUN + ENTER (trdos_autorun). */
        if (!gw_rom_available(GW_ROM_TRDOS))
            return false;
        Config::requestMachine("Pentagon", "");
        ESPectrum::reset();
        if (!rvmWD1793InsertDisk(&ESPectrum::fdd, 0, path))
            return false;
        s_disk_path = path;
        MemESP::romLatch = 1;
        MemESP::romInUse = 4;
        MemESP::ramCurrent[0] = MemESP::rom[MemESP::romInUse];
        ESPectrum::trdos = true;
        trdos_autorun(path, ext == "scl");
        return true;
    }
    return LoadSnapshot(path, "", "", 0xff);
}

/* Puts another tape in (side B, the next part of a game), without typing
 * LOAD "": a .tap is read by the flash load when the game asks for it, a
 * .tzx starts playing. */
bool gw_insert_tape(const std::string &path) {
    std::string ext = FileUtils::getLCaseExt(path);
    size_t sl = path.find_last_of('/');
    std::string dir = sl == std::string::npos ? "" : path.substr(0, sl + 1);
    std::string name = sl == std::string::npos ? path : path.substr(sl + 1);
    if (ext != "tap" && ext != "tzx")
        return false;
    FileUtils::TAP_Path = dir;
    Tape::LoadTape("I" + name);     /* "I": insert only, no flash-load reset */
    if (Tape::tape == NULL)
        return false;
    tape_event(true);
    if (ext == "tzx")
        Tape::Play();
    return true;
}

/* Another disk in drive A (the +3's or TR-DOS's, the machine is not reset). */
bool gw_insert_disk(const std::string &path) {
    if (FileUtils::getLCaseExt(path) == "dsk") {
        if (!gw_fdc_insert(path.c_str()))
            return false;
    } else if (!rvmWD1793InsertDisk(&ESPectrum::fdd, 0, path))
        return false;
    s_disk_path = path;
    return true;
}

const std::string &gw_disk_path(void) { return s_disk_path; }

/* The machine reset into BASIC as `model`; the tape and disk stay in. */
void gw_reset_model(const char *model) {
    gw_request_model(model);
    ESPectrum::reset();
}

/* ------------------------------------------------------------------ */
/* The tape in save states                                             */
/* ------------------------------------------------------------------ */
/* ESPectrum's snapshot (.esp, the Retro-Go save state) keeps the machine but
 * not the tape: a state saved in the middle of a load, or before the next
 * part of a multi-load game, came back with the tape gone or at its start.
 * The tape's name, position and player state go in the snapshot's reserved
 * header (75..1023), and come back after FileESP::load(). */

#define GW_TAPE_MAGIC 0x31505447u   /* "GTP1" */

struct GwTapeState {
    uint32_t magic;
    uint16_t size;
    uint8_t  fileType, status, phase, earBit, romLoading, saveStatus;
    int32_t  curBlock, numBlocks;
    uint32_t bufByteCount, playOffset, blkPauseLen, next, blockLen;
    uint32_t loop_tapeBlockLen, loop_tapebufByteCount, totp, totd, curGDBSymbol;
    uint64_t current;               /* T-states since tapeStart */
    int32_t  filePos;
    int32_t  callBlock;
    uint16_t syncLen, sync1Len, sync2Len, bit0PulseLen, bit1PulseLen, hdrLong, hdrShort;
    uint16_t hdrPulses, nLoops, loopStart, callSeq, asp, asd;
    uint8_t  lastByteUsedBits, endBitMask, curByte, bitMask, loop_first;
    uint8_t  npp, npd, curGDBPulse, GDBsymbol, nb, curBit, GDBEnd;
    char     path[160];
    char     name[96];
};

#define GW_DISK_MAGIC_V1 0x314b4447u   /* "GDK1": v0.1.0, a TR-DOS disk */
#define GW_DISK_MAGIC    0x324b4447u   /* "GDK2": + the +3's controller */
struct GwDiskStateV1 { uint32_t magic; uint16_t size; char path[200]; };
struct GwDiskState { uint32_t magic; uint16_t size; char path[200]; uint8_t fdc[GW_FDC_STATE_SIZE]; };

int gw_tape_write(FILE *f);

int gw_esp_extra_write(FILE *f) {
    int n = gw_tape_write(f);
    if (!s_disk_path.empty()) {
        GwDiskState d;
        memset(&d, 0, sizeof(d));
        d.magic = GW_DISK_MAGIC;
        d.size = sizeof(d);
        snprintf(d.path, sizeof(d.path), "%s", s_disk_path.c_str());
        gw_fdc_save(d.fdc);
        if (fwrite(&d, 1, sizeof(d), f) == sizeof(d))
            n += sizeof(d);
    }
    return n;
}

int gw_tape_write(FILE *f) {
    if (Tape::tape == NULL || Tape::tapeFileName == "none")
        return 0;
    GwTapeState t;
    memset(&t, 0, sizeof(t));
    t.magic = GW_TAPE_MAGIC;
    t.size = sizeof(t);
    t.fileType = Tape::tapeFileType;
    t.status = Tape::tapeStatus;
    t.phase = Tape::tapePhase;
    t.earBit = Tape::tapeEarBit;
    t.romLoading = Tape::romLoading;
    t.saveStatus = Tape::SaveStatus;
    t.curBlock = Tape::tapeCurBlock;
    t.numBlocks = Tape::tapeNumBlocks;
    t.bufByteCount = Tape::tapebufByteCount;
    t.playOffset = Tape::tapePlayOffset;
    t.blkPauseLen = Tape::tapeBlkPauseLen;
    t.next = Tape::tapeNext;
    t.blockLen = Tape::tapeBlockLen;
    t.loop_tapeBlockLen = Tape::loop_tapeBlockLen;
    t.loop_tapebufByteCount = Tape::loop_tapebufByteCount;
    t.totp = Tape::totp;
    t.totd = Tape::totd;
    t.curGDBSymbol = Tape::curGDBSymbol;
    t.current = CPU::global_tstates + CPU::tstates - Tape::tapeStart;
    t.filePos = (int32_t)ftell(Tape::tape);
    t.callBlock = Tape::callBlock;
    t.syncLen = Tape::tapeSyncLen;
    t.sync1Len = Tape::tapeSync1Len;
    t.sync2Len = Tape::tapeSync2Len;
    t.bit0PulseLen = Tape::tapeBit0PulseLen;
    t.bit1PulseLen = Tape::tapeBit1PulseLen;
    t.hdrLong = Tape::tapeHdrLong;
    t.hdrShort = Tape::tapeHdrShort;
    t.hdrPulses = Tape::tapeHdrPulses;
    t.nLoops = Tape::nLoops;
    t.loopStart = Tape::loopStart;
    t.callSeq = Tape::callSeq;
    t.asp = Tape::asp;
    t.asd = Tape::asd;
    t.lastByteUsedBits = Tape::tapeLastByteUsedBits;
    t.endBitMask = Tape::tapeEndBitMask;
    t.curByte = Tape::tapeCurByte;
    t.bitMask = Tape::tapeBitMask;
    t.loop_first = Tape::loop_first;
    t.npp = Tape::npp;
    t.npd = Tape::npd;
    t.curGDBPulse = Tape::curGDBPulse;
    t.GDBsymbol = Tape::GDBsymbol;
    t.nb = Tape::nb;
    t.curBit = Tape::curBit;
    t.GDBEnd = Tape::GDBEnd;
    snprintf(t.path, sizeof(t.path), "%s", Tape::tapeFilePath.c_str());
    snprintf(t.name, sizeof(t.name), "%s", Tape::tapeFileName.c_str());
    return fwrite(&t, 1, sizeof(t), f) == sizeof(t) ? (int)sizeof(t) : 0;
}

/* After FileESP::load(esp_path): puts the tape back where it was. */
void gw_esp_extra_restore(const std::string &esp_path) {
    FILE *f = fopen(esp_path.c_str(), "rb");
    if (!f)
        return;
    GwTapeState t;
    bool ok = fseek(f, 75, SEEK_SET) == 0 && fread(&t, 1, sizeof(t), f) == sizeof(t)
              && t.magic == GW_TAPE_MAGIC && t.size == sizeof(t);
    GwDiskState d;
    memset(&d, 0, sizeof(d));
    s_disk_path.clear();
    gw_fdc_eject();
    if (fseek(f, ok ? 75 + (long)sizeof(t) : 75, SEEK_SET) == 0 && fread(&d, 1, sizeof(d), f) >= sizeof(GwDiskStateV1)
        && ((d.magic == GW_DISK_MAGIC && d.size == sizeof(d))
            || (d.magic == GW_DISK_MAGIC_V1 && d.size == sizeof(GwDiskStateV1)))) {
        d.path[sizeof(d.path) - 1] = 0;
        bool in = gw_insert_disk(d.path);
        if (in && d.magic == GW_DISK_MAGIC && FileUtils::getLCaseExt(d.path) == "dsk")
            gw_fdc_restore(d.fdc);
        printf("zx: disk %s back in drive A%s\n", d.path, in ? "" : " (could not open it)");

    }
    fclose(f);
    if (!ok)
        return;
    t.path[sizeof(t.path) - 1] = 0;
    t.name[sizeof(t.name) - 1] = 0;

    if (t.fileType == TAPE_FTYPE_TZX)
        Tape::TZX_Open(t.name, t.path);
    else
        Tape::TAP_Open(t.name, t.path);
    if (Tape::tape == NULL)
        return;

    Tape::tapeCurBlock = t.curBlock;
    Tape::tapeNumBlocks = t.numBlocks;
    Tape::tapebufByteCount = t.bufByteCount;
    Tape::tapePlayOffset = t.playOffset;
    Tape::tapeBlkPauseLen = t.blkPauseLen;
    Tape::tapeNext = t.next;
    Tape::tapeBlockLen = t.blockLen;
    Tape::loop_tapeBlockLen = t.loop_tapeBlockLen;
    Tape::loop_tapebufByteCount = t.loop_tapebufByteCount;
    Tape::totp = t.totp;
    Tape::totd = t.totd;
    Tape::curGDBSymbol = t.curGDBSymbol;
    Tape::callBlock = t.callBlock;
    Tape::tapeSyncLen = t.syncLen;
    Tape::tapeSync1Len = t.sync1Len;
    Tape::tapeSync2Len = t.sync2Len;
    Tape::tapeBit0PulseLen = t.bit0PulseLen;
    Tape::tapeBit1PulseLen = t.bit1PulseLen;
    Tape::tapeHdrLong = t.hdrLong;
    Tape::tapeHdrShort = t.hdrShort;
    Tape::tapeHdrPulses = t.hdrPulses;
    Tape::nLoops = t.nLoops;
    Tape::loopStart = t.loopStart;
    Tape::callSeq = t.callSeq;
    Tape::asp = t.asp;
    Tape::asd = t.asd;
    Tape::tapeLastByteUsedBits = t.lastByteUsedBits;
    Tape::tapeEndBitMask = t.endBitMask;
    Tape::tapeCurByte = t.curByte;
    Tape::tapeBitMask = t.bitMask;
    Tape::loop_first = t.loop_first;
    Tape::npp = t.npp;
    Tape::npd = t.npd;
    Tape::curGDBPulse = t.curGDBPulse;
    Tape::GDBsymbol = t.GDBsymbol;
    Tape::nb = t.nb;
    Tape::curBit = t.curBit;
    Tape::GDBEnd = t.GDBEnd;
    Tape::tapeEarBit = t.earBit;
    Tape::romLoading = t.romLoading;
    Tape::SaveStatus = t.saveStatus;
    if (t.filePos >= 0)
        fseek(Tape::tape, t.filePos, SEEK_SET);
    Tape::GetBlock = (t.fileType == TAPE_FTYPE_TZX) ? &Tape::TZX_GetBlock : &Tape::TAP_GetBlock;
    Tape::tapeStart = CPU::global_tstates + CPU::tstates - t.current;
    Tape::tapePhase = t.phase;
    Tape::tapeStatus = t.status;
    printf("zx: tape %s back at block %d%s\n", t.name, t.curBlock,
           t.status == TAPE_LOADING ? ", playing" : "");
}

void delayMicroseconds(int64_t) {}
