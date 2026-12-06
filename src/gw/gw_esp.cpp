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
void Config::requestMachine(string newArch, string newRomSet) {
    (void)newRomSet;
    arch = newArch;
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
        romSet = romSet128 = "128K";
        MemESP::rom[0] = (uint8_t *) gw_rom(GW_ROM_128K, 0);
        MemESP::rom[1] = (uint8_t *) gw_rom(GW_ROM_128K, 1);
    } else if (arch == "+2A") {
        romSet = romSet2A = "+2A";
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
void gw_run_frame(void) {
    CPU::loop();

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

/* ESPectrum::setup() for the Game & Watch: everything once, then a reset. */
void gw_zx_setup(const char *arch) {
    MemESP::Init();
    Config::requestMachine(arch, "");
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
        if (Config::arch != tape_model) {
            Config::requestMachine(tape_model, "");
            ESPectrum::reset();
        }
        size_t sl = path.find_last_of('/');
        FileUtils::TAP_Path = sl == std::string::npos ? "" : path.substr(0, sl + 1);
        std::string name = sl == std::string::npos ? path : path.substr(sl + 1);
        Tape::LoadTape("R" + name);
        if (Tape::tape == NULL)
            return false;
        if (ext == "tzx") {
            if (Z80Ops::is48) FileZ80::loader48(); else FileZ80::loader128();
            Tape::Play();
        }
        return true;
    }
    return LoadSnapshot(path, "", "", 0xff);
}

void delayMicroseconds(int64_t) {}
