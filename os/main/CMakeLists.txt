# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

idf_component_register(
    SRCS main.cpp link.cpp pads.cpp diag.cpp wifi.cpp config.cpp settings.cpp files.cpp packs.cpp update.cpp board.cpp board/card.cpp phones.cpp battery.cpp screen.cpp panel_init.c knob.cpp haptic.cpp
         ignition.cpp steam.cpp emit.cpp cable.cpp
         ../../engine/canvas.cpp ../../engine/navigator/navigator.cpp ../../engine/navigator/drawing.cpp ../../engine/table/table.cpp ../../engine/engine/engine.cpp ../../engine/wasm_game.cpp ../../engine/fonts/font_data.cpp
         ../../engine/third_party/qrcodegen/qrcodegen.c
    INCLUDE_DIRS . ../../engine
    EMBED_TXTFILES settings.html about.html help.html
    REQUIRES app_update esp_adc esp_app_format esp_http_client esp_https_ota json mbedtls esp_event esp_http_server esp_lcd esp_netif esp_wifi
             esp_driver_gpio esp_driver_i2c esp_driver_uart esp_driver_ledc esp_driver_spi esp_driver_sdmmc esp_driver_usb_serial_jtag
             esp_mm esp_timer fatfs nvs_flash pthread sdmmc)
