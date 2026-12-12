idf_component_register(
    SRCS main.cpp diag.cpp wifi.cpp update.cpp board.cpp phones.cpp bench.cpp screen.cpp panel_init.c knob.cpp haptic.cpp
    INCLUDE_DIRS . ../../engine
    REQUIRES app_update esp_app_format esp_http_client esp_https_ota json mbedtls esp_event esp_http_server esp_lcd esp_netif esp_wifi
             esp_driver_gpio esp_driver_i2c esp_driver_ledc esp_driver_spi esp_driver_sdmmc
             esp_timer fatfs nvs_flash sdmmc)
