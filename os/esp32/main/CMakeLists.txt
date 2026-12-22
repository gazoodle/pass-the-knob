# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

idf_component_register(
    SRCS main.cpp pads.cpp
    PRIV_REQUIRES app_update bootloader_support bt esp_partition spi_flash esp_hid esp_driver_uart esp_timer esp_app_format esp_http_server esp_netif esp_wifi nvs_flash)
