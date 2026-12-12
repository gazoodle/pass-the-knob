idf_component_register(
    SRCS main.cpp screen.cpp panel_init.c knob.cpp haptic.cpp
    INCLUDE_DIRS .
    REQUIRES esp_app_format esp_lcd esp_driver_gpio esp_driver_i2c esp_driver_ledc esp_driver_spi esp_driver_sdmmc esp_timer fatfs nvs_flash sdmmc)
