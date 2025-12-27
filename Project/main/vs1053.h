#pragma once
#include "driver/spi_master.h"
#include "esp_err.h"

esp_err_t vs1053_init(void);
esp_err_t vs1053_play_file(const char *path);
