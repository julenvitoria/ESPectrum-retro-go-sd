#pragma once
#include "gw_espcompat.h"
static inline esp_err_t pwm_audio_set_sample_rate(int) { return ESP_OK; }
static inline int pwm_audio_rbstats(void) { return 128; }
