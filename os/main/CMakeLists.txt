# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

idf_component_register(
    SRCS main.cpp link.cpp pads.cpp diag.cpp wifi.cpp config.cpp settings.cpp files.cpp packs.cpp update.cpp board.cpp board/card.cpp phones.cpp battery.cpp drain.cpp screen.cpp panel_init.c knob.cpp switches.cpp haptic.cpp
         ignition.cpp steam.cpp emit.cpp cable.cpp clone/clone.cpp provenance.cpp
         ../../engine/canvas.cpp ../../engine/navigator/navigator.cpp ../../engine/navigator/drawing.cpp ../../engine/table/table.cpp ../../engine/engine/engine.cpp ../../engine/engine/menu.cpp ../../engine/engine/practice.cpp ../../engine/engine/console.cpp ../../engine/wasm_game.cpp ../../engine/fonts/font_data.cpp
         ../../engine/third_party/qrcodegen/qrcodegen.c
    INCLUDE_DIRS . ../../engine
    EMBED_TXTFILES settings.html about.html help.html
    REQUIRES app_update esp_adc esp_app_format esp_http_client esp_https_ota json mbedtls esp_event esp_http_server esp_lcd esp_netif esp_wifi
             esp_driver_gpio esp_driver_i2c esp_driver_uart esp_driver_ledc esp_driver_spi esp_driver_sdmmc esp_driver_usb_serial_jtag
             bootloader_support esp_mm esp_partition esp_timer fatfs nvs_flash pthread sdmmc spi_flash usb)

# Every call of ESP-IDF's panic handler goes through ours first, which keeps where the firmware
# crashed for the next start to say (diag.cpp).
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_panic_handler")

# The maker's public key, which a knob checks the record of where it was made against
# (provenance.cpp). tools/provenance init writes it. A firmware built without it checks nothing
# and says so in its log.
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/provenance.pem)
    target_add_binary_data(${COMPONENT_LIB} provenance.pem TEXT)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE KNOB_MAKERS_KEY)
endif()
