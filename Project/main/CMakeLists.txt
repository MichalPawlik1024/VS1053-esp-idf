idf_component_register(SRCS "vs1053.c" "sdcard.c" "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES driver sdmmc fatfs esp_timer)
