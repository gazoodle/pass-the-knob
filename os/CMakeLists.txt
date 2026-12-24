# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

# Knob OS: the firmware for the Waveshare ESP32-S3-Knob-Touch-LCD-1.8, on plain ESP-IDF.
cmake_minimum_required(VERSION 3.16)
set(PROJECT_VER "2026.12.11-b14")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# TinyUSB's serial port takes one 64-byte packet for each transfer unless told this, and a card
# was then filled at 0.5 MB a second or 0.2, by the computer's USB controller (2026-12-18).
# A transfer then ends only on a short packet, which the flasher sees to (flash.py, line()).
idf_build_set_property(COMPILE_DEFINITIONS "CFG_TUD_CDC_RX_NEED_ZLP=1" APPEND)
project(knob-os)
