/*
 * ESPectrum on the Game & Watch: stand-ins for the ESP-IDF / FreeRTOS /
 * FabGL names the emulation sources use. Everything here is either a no-op
 * or a plain C/C++ equivalent; the real platform work is in src/gw/.
 */
#ifndef GW_ESPCOMPAT_H
#define GW_ESPCOMPAT_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif
#ifndef DRAM_ATTR
#define DRAM_ATTR
#endif
#ifndef EXT_RAM_ATTR
#define EXT_RAM_ATTR
#endif

/* heap_caps_* -> the core's allocators (see src/gw/gw_alloc.cpp) */
/* (the same values as Retro-Go's odroid_system.h, which defines them too) */
#define MALLOC_CAP_32BIT            (1<<1)
#define MALLOC_CAP_8BIT             (1<<2)
#define MALLOC_CAP_DMA              (1<<3)
#define MALLOC_CAP_SPIRAM           (1<<10)
#define MALLOC_CAP_INTERNAL         (1<<11)
void *gw_heap_caps_malloc(size_t size, uint32_t caps);
void *gw_heap_caps_calloc(size_t n, size_t size, uint32_t caps);
void gw_heap_caps_free(void *p);
#define heap_caps_malloc(s, c)     gw_heap_caps_malloc((s), (c))
#define heap_caps_calloc(n, s, c)  gw_heap_caps_calloc((n), (s), (c))
#define heap_caps_free(p)          gw_heap_caps_free(p)
#define heap_caps_get_free_size(c) 0
#define heap_caps_get_largest_free_block(c) 0

/* FreeRTOS */
typedef void *TaskHandle_t;
typedef void *QueueHandle_t;
#define portTICK_PERIOD_MS 1
#define portMAX_DELAY 0xffffffffu
static inline void vTaskDelay(uint32_t) {}

/* Called at the end of every emulated frame (src/gw). */
void gw_frame_hook(void);

/* .tap files whose game has its own loader (src/gw/gw_esp.cpp): the ULA
 * port counts EAR reads made from RAM while the tape is stopped, and the
 * ROM's LOAD trap tells us when the ROM loader takes over again. */
extern unsigned gw_ear_polls, gw_ear_polls_rom;
void gw_tape_trap(void);
extern bool gw_plus3;               /* the model is a +3: its disk drive is there */
#include "../gw/gw_fdc.h"

/* Extra state in the ESP snapshot's reserved header (src/gw/gw_esp.cpp):
 * writes at most 949 bytes at the file position, returns how many. */
#ifdef __cplusplus
#include <stdio.h>
int gw_esp_extra_write(FILE *f);
#endif

/* esp_timer */
int64_t esp_timer_get_time(void);

/* POSIX bits the tape and snapshot code use (src/gw/gw_sys.cpp) */
#ifdef GW_HOST
#include <unistd.h>
#else
#ifndef W_OK
#define W_OK 2
#endif
#ifdef __cplusplus
extern "C" {
#endif
int access(const char *path, int mode);
#ifdef __cplusplus
}
#endif
#endif

typedef int esp_err_t;
#define ESP_OK 0

#endif
