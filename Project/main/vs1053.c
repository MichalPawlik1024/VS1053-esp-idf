#include "vs1053.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <stdio.h>

#define TAG "VS1053"

/* ===== PINY – DOSTOSUJ ===== */
#define PIN_MOSI   29
#define PIN_MISO   30
#define PIN_SCK    28
#define PIN_XCS    4
#define PIN_XDCS   49
#define PIN_DREQ   52
#define PIN_RST    50

#define CHUNK_SIZE 32
static spi_device_handle_t spi_ctrl;
static spi_device_handle_t spi_data;
// Rejestry VS1053
#define SCI_MODE   0x00
#define SCI_VOL    0x0B



static void vs1053_wait_dreq(void)
{
    while (!gpio_get_level(PIN_DREQ)) {
        vTaskDelay(1);
    }
}
// Zapisywanie rejestru SCI
static void vs1053_write_register(uint8_t reg, uint16_t val)
{
    vs1053_wait_dreq();

    uint8_t tx[4] = {
        0x02, reg,
        (uint8_t)(val >> 8),
        (uint8_t)(val)
    };

    spi_transaction_t t = {
        .length = 8 * 4,
        .tx_buffer = tx
    };
    ESP_ERROR_CHECK(spi_device_transmit(spi_ctrl, &t));
}

static uint16_t vs1053_read_register(uint8_t reg)
{
    vs1053_wait_dreq();

    uint8_t tx[4] = {0x03, reg, 0x00, 0x00};
    uint8_t rx[4] = {0};

    spi_transaction_t t = {
        .length = 8 * 4,
        .tx_buffer = tx,
        .rx_buffer = rx
    };
    ESP_ERROR_CHECK(spi_device_transmit(spi_ctrl, &t));

    return (rx[2] << 8) | rx[3];
}


 

static void vs1053_gpio_init(void)
{
    gpio_config_t out = {
        .pin_bit_mask = (1ULL<<PIN_XCS) | (1ULL<<PIN_XDCS) | (1ULL<<PIN_RST),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&out);

    gpio_config_t in = {
        .pin_bit_mask = (1ULL<<PIN_DREQ),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE
    };
    gpio_config(&in);

    gpio_set_level(PIN_XCS, 1);
    gpio_set_level(PIN_XDCS, 1);
    gpio_set_level(PIN_RST, 1);
}
static void vs1053_spi_init(void)
{
    spi_device_interface_config_t sci = {
        .clock_speed_hz = 1 * 1000 * 1000, // 1 MHz
        .mode = 0,
        .spics_io_num = PIN_XCS,
        .queue_size = 1,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &sci, &spi_ctrl));

    spi_device_interface_config_t sdi = {
        .clock_speed_hz = 4 * 1000 * 1000, // 4 MHz
        .mode = 0,
        .spics_io_num = PIN_XDCS,
        .queue_size = 2,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &sdi, &spi_data));
}
static void vs1053_hw_reset(void)
{
    gpio_set_level(PIN_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(5));
    gpio_set_level(PIN_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(50));
}




static void vs1053_write(uint8_t data)
{
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &data
    };
    spi_device_transmit(spi_data, &t);
}
esp_err_t vs1053_write_data(const uint8_t *data, size_t len) {
    size_t pos = 0;
    while (pos < len) {
        vs1053_wait_dreq();
        size_t segment = MIN(32, len - pos);
        spi_transaction_t t = {
            .length = segment * 8,
            .tx_buffer = data + pos
        };
        spi_device_transmit(spi_data, &t); // 32 bajty
        pos += segment;
    }
    return ESP_OK;
}





esp_err_t vs1053_init(void)
{
    vs1053_gpio_init();
    vs1053_spi_init();
    vs1053_hw_reset(); //reset po 

    vs1053_wait_dreq(); //to zmienione trzeba poczekac na gotowosc 

    // SM_SDINEW
    vs1053_write_register(SCI_MODE, 0x0800); 

    // Clock x3.5 → pozwala szybsze SDI
    vs1053_write_register(0x03 /* CLOCKF */, 0x6000);

    // Volume (0x0000 = głośno, 0xFEFE = cicho)
    vs1053_write_register(SCI_VOL, 0xFEFE);

    ESP_LOGI(TAG, "VS1053 ready, MODE=%04X",
             vs1053_read_register(SCI_MODE));

    return ESP_OK;
}


static void vs1053_send_chunk(const uint8_t *data, size_t len)
{
    spi_transaction_t t = {
        .length = len * 8,
        .tx_buffer = data
    };
    ESP_ERROR_CHECK(spi_device_transmit(spi_data, &t));
}

esp_err_t vs1053_play_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return ESP_FAIL;

    uint8_t buf[32];

    while (1) {
        int r = fread(buf, 1, sizeof(buf), f);
        if (r <= 0) break;

        vs1053_wait_dreq();
        vs1053_send_chunk(buf, r);
    }

    fclose(f);

    // FLUSH
    memset(buf, 0, sizeof(buf));
    for (int i = 0; i < 64; i++) {
        vs1053_wait_dreq();
        vs1053_send_chunk(buf, sizeof(buf));
    }

    return ESP_OK;
}

