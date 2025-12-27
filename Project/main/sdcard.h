#pragma once
#include "esp_err.h"

esp_err_t sd_spi_init(void);
esp_err_t sdcard_mount(void);
void sd_test(void);