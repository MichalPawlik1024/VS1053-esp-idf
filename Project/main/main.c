#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "vs1053.h"
#include "sdcard.h"
#include"driver/gpio.h"
//#define TRASH_SIZE 1024
// uint8_t trash[TRASH_SIZE];
// void app_main(void)

// {  vTaskDelay(pdMS_TO_TICKS(1000));
    
//     test_vs1053_sci();
//     while (1) {
//       vs1053_play_trash(trash, TRASH_SIZE);
//         vTaskDelay(portMAX_DELAY);
//     }
// }

// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "driver/gpio.h"
// #include "esp_log.h"

// #define PIN_MOSI   29
// #define PIN_MISO   30
// #define PIN_SCK    28
// #define PIN_XCS    48
// #define PIN_XDCS   49
// #define PIN_DREQ   52
// #define PIN_RST    50

// void app_main(void)
// {
//     // Zbiorcza maska wszystkich pinów
//     uint64_t pins_mask = (1ULL<<PIN_MOSI) | (1ULL<<PIN_MISO) | (1ULL<<PIN_SCK) |
//                          (1ULL<<PIN_XCS) | (1ULL<<PIN_XDCS) | (1ULL<<PIN_DREQ) | (1ULL<<PIN_RST);

//     // Konfiguracja wszystkich pinów jako wyjścia
//     gpio_config_t io_conf = {
//         .pin_bit_mask = pins_mask,
//         .mode = GPIO_MODE_OUTPUT,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .pull_up_en = GPIO_PULLUP_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE
//     };
//     gpio_config(&io_conf);

//     // Ustawienie wszystkich pinów na stan wysoki
//     gpio_set_level(PIN_MOSI, 1);
//     gpio_set_level(PIN_MISO, 1);
//     gpio_set_level(PIN_SCK, 1);
//     gpio_set_level(PIN_XCS, 1);
//     gpio_set_level(PIN_XDCS, 1);
//     gpio_set_level(PIN_DREQ, 1);
//     gpio_set_level(PIN_RST, 1);

//     ESP_LOGI("GPIO_TEST", "All pins set HIGH");

//     while(1) {
//         vTaskDelay(pdMS_TO_TICKS(1000));
//     }
// }


void app_main(void)
{
  
    sd_spi_init();
    sd_test();
  //  ESP_LOGI("SDCARD_TEST", "SD card initialized and mounted at /sd");
    vs1053_init();
  
    while (1) {
          vs1053_play_file("/sd/win.wav");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}