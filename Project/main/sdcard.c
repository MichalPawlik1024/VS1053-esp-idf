#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/spi_common.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include"driver/sdmmc_default_configs.h"
#include "driver/sdmmc_host.h"
#include <stdio.h>
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#define SD_MISO  GPIO_NUM_30
#define SD_MOSI  GPIO_NUM_29
#define SD_CLK   GPIO_NUM_28
#define SD_CS    GPIO_NUM_32
#define TAG "SD"
#define SD_MOUNT_POINT "/sd"
esp_err_t sdcard_mount(void)
{
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5
    };

    sdmmc_card_t *card;
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    //sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    sdmmc_slot_config_t slot = {
        .clk=GPIO_NUM_18,
        .cmd=GPIO_NUM_19,
        .d0=GPIO_NUM_14,
        .d1=GPIO_NUM_15,
        .d2=GPIO_NUM_16,
        .d3=GPIO_NUM_17,
    
    };

    esp_err_t ret = esp_vfs_fat_sdmmc_mount("/sd", &host, &slot, &mount_config, &card);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SD mount failed");
    }
    return ret;
}

esp_err_t sd_spi_init(void)
{
    esp_err_t ret;

    /* ==== CS HIGH na starcie ==== */
    gpio_set_direction(SD_CS, GPIO_MODE_OUTPUT);
    gpio_set_level(SD_CS, 1);

    /* ==== SPI BUS ==== */
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = SD_MOSI,
        .miso_io_num = SD_MISO,
        .sclk_io_num = SD_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096,
    };

    ret = spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI bus init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    /* ==== SDSPI HOST ==== */
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI2_HOST;
    host.max_freq_khz = 20000;   // 20 MHz – normalna prędkość SPI SD

    /* ==== SD DEVICE ==== */
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = SD_CS;
    slot_config.host_id = SPI2_HOST;

    /* ==== FAT ==== */
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };

    sdmmc_card_t *card;

    ret = esp_vfs_fat_sdspi_mount(
        SD_MOUNT_POINT,
        &host,
        &slot_config,
        &mount_config,
        &card
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SD mount failed: %s", esp_err_to_name(ret));
        spi_bus_free(SPI2_HOST);
        return ret;
    }

    ESP_LOGI(TAG, "SD mounted at %s", SD_MOUNT_POINT);
    sdmmc_card_print_info(stdout, card);

    return ESP_OK;
}
void sd_test(void)
{
    FILE *f = fopen("/sd/hello.txt", "w");
    if (!f) {
        ESP_LOGE("SD", "open write failed");
        return;
    }
    fprintf(f, "Normal SPI SD reader works\n");
    fclose(f);

    f = fopen("/sd/hello.txt", "r");
    if (!f) {
        ESP_LOGE("SD", "open read failed");
        return;
    }

    char buf[64];
    fgets(buf, sizeof(buf), f);
    fclose(f);

    ESP_LOGI("SD", "Read: %s", buf);
}