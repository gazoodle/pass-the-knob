// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The board: Waveshare's ESP32-S3-Knob-Touch-LCD-1.8. Every pin the OS uses is named here.
//
// Sources: Waveshare's schematic as surveyed in the owner's ha-dial project
// (docs/waveshare-knob.md), which the Would I Lie to Yule prototype ran on. The SD card, audio,
// microphone and battery pins come from community projects and are marked where they are not
// yet confirmed on this board.
#pragma once
#include "driver/gpio.h"

namespace pins {

// The ST77916 round display, 360 x 360, on quad SPI.
inline constexpr gpio_num_t lcd_clock = GPIO_NUM_13, lcd_cs = GPIO_NUM_14, lcd_reset = GPIO_NUM_21;
inline constexpr gpio_num_t lcd_data[4] = {GPIO_NUM_15, GPIO_NUM_16, GPIO_NUM_17, GPIO_NUM_18};
// High is on, through a MOSFET, so PWM dims it.
inline constexpr gpio_num_t backlight = GPIO_NUM_47;

// One I2C bus carries the touch controller (CST816, 0x15) and the haptic driver (DRV2605, 0x5A).
inline constexpr gpio_num_t i2c_sda = GPIO_NUM_11, i2c_scl = GPIO_NUM_12;
inline constexpr gpio_num_t touch_interrupt = GPIO_NUM_9, touch_reset = GPIO_NUM_10;

// The two contacts of this chip's switch on the ring, pulled up on the board. Not quadrature:
// see knob.cpp. There is no press. The second chip has a switch of its own (switches.h).
inline constexpr gpio_num_t knob_clockwise = GPIO_NUM_8, knob_anticlockwise = GPIO_NUM_7;

// The SD card on SDMMC, 4-bit. From KrX3D/WaveShare-Knob-Esp32S3 (sd_card.yaml); confirmed on
// this board on 2026-12-12, when a card mounted.
inline constexpr gpio_num_t sd_clock = GPIO_NUM_4, sd_command = GPIO_NUM_3;
inline constexpr gpio_num_t sd_data[4] = {GPIO_NUM_5, GPIO_NUM_6, GPIO_NUM_42, GPIO_NUM_2};

// The battery's voltage, through a divider of two (battery.cpp). From
// IngoDuesentrieb/esp32-s3-knob-hardware-explorer, which reports it working.
inline constexpr gpio_num_t battery = GPIO_NUM_1;

// The serial link to the second chip, an ESP32-U4WDH (link.cpp), which receives on its pin 18
// and sends on its pin 23.
inline constexpr gpio_num_t link_send = GPIO_NUM_38, link_receive = GPIO_NUM_48;

// Not used yet. From the same project, which reports each one working. muness/roon-knob puts
// the audio DAC on the second chip instead: check before use.
//   PCM5100A audio DAC: I2S clock 39, word select 40, data 41; enable 0 (high plays).
//   PDM microphone: clock 45, data 46.
// The second chip's shipped firmware was a Bluetooth audio receiver that writes to I2S, which
// suggests the DAC is wired to it.
// Which way round the USB-C plug goes in chooses which chip the computer sees.

}  // namespace pins
