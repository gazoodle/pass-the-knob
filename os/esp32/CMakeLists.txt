# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

# The firmware for the knob's second chip, an ESP32-U4WDH. It talks to the S3 over their serial
# link, and takes a new firmware over its own Wi-Fi, so that one can be put on it without turning
# the USB plug over.
cmake_minimum_required(VERSION 3.16)
set(PROJECT_VER "2026.12.12-b4")

# The access point's password is kept out of git. Without it there is no build: an open access
# point would let anyone nearby replace the firmware. A release build names its own defaults
# (tools/release publish), which leave the access point out, so it needs no password.
if(NOT SDKCONFIG_DEFAULTS)
  if(NOT EXISTS ${CMAKE_CURRENT_LIST_DIR}/sdkconfig.secrets)
    message(FATAL_ERROR "os/esp32/sdkconfig.secrets is missing. It holds one line:\n"
                        "CONFIG_UPDATE_AP_PASSWORD=\"<eight or more characters>\"")
  endif()
  set(SDKCONFIG_DEFAULTS "sdkconfig.defaults;sdkconfig.secrets")
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(knob-esp32)
