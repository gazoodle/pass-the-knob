# The firmware for the knob's second chip, an ESP32-U4WDH. For now it only takes a new firmware
# over its own Wi-Fi, so that later firmware can be put on it without turning the USB plug over.
cmake_minimum_required(VERSION 3.16)
set(PROJECT_VER "0.1.0")

# The access point's password is kept out of git. Without it there is no build: an open access
# point would let anyone nearby replace the firmware.
if(NOT EXISTS ${CMAKE_CURRENT_LIST_DIR}/sdkconfig.secrets)
  message(FATAL_ERROR "os/esp32/sdkconfig.secrets is missing. It holds one line:\n"
                      "CONFIG_UPDATE_AP_PASSWORD=\"<eight or more characters>\"")
endif()
set(SDKCONFIG_DEFAULTS "sdkconfig.defaults;sdkconfig.secrets")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(knob-esp32)
