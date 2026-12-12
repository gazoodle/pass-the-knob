// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
#include "screen.h"

#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_st77916.h"
#include "esp_lcd_touch_cst816s.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs.h"
#include "pins.h"

extern "C" {
extern const st77916_lcd_init_cmd_t panel_init[];
extern const unsigned panel_init_size;
}

namespace screen {

uint16_t *frame = nullptr;

namespace {

const char *const tag = "screen";
esp_lcd_panel_handle_t panel = nullptr;
esp_lcd_touch_handle_t touch = nullptr;
TaskHandle_t woken = nullptr;
SemaphoreHandle_t sent = nullptr;  // Given when the panel has the whole frame.
int quarters = 0;

// ponytail: the frame lives in PSRAM, and the SPI driver copies each chunk into internal memory
// for DMA on its way out. If frames are too slow, send from PSRAM directly (SPI_TRANS_DMA_USE_PSRAM)
// or draw in bands in internal memory.
constexpr size_t chunk_bytes = size * 40 * sizeof(uint16_t);

void on_touch(esp_lcd_touch_handle_t) {
  BaseType_t higher = pdFALSE;
  vTaskNotifyGiveFromISR(woken, &higher);
  portYIELD_FROM_ISR(higher);
}

bool on_sent(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *) {
  BaseType_t higher = pdFALSE;
  xSemaphoreGiveFromISR(sent, &higher);
  return higher == pdTRUE;
}

void start_backlight() {
  ledc_timer_config_t timer{};
  timer.speed_mode = LEDC_LOW_SPEED_MODE;
  timer.duty_resolution = LEDC_TIMER_10_BIT;
  timer.timer_num = LEDC_TIMER_0;
  timer.freq_hz = 1000;
  timer.clk_cfg = LEDC_AUTO_CLK;
  ESP_ERROR_CHECK(ledc_timer_config(&timer));

  ledc_channel_config_t channel{};
  channel.gpio_num = pins::backlight;
  channel.speed_mode = LEDC_LOW_SPEED_MODE;
  channel.channel = LEDC_CHANNEL_0;
  channel.timer_sel = LEDC_TIMER_0;
  channel.duty = 1023;  // Full brightness until settings can dim it.
  ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

void start_panel() {
  spi_bus_config_t bus{};
  bus.sclk_io_num = pins::lcd_clock;
  bus.data0_io_num = pins::lcd_data[0];
  bus.data1_io_num = pins::lcd_data[1];
  bus.data2_io_num = pins::lcd_data[2];
  bus.data3_io_num = pins::lcd_data[3];
  bus.max_transfer_sz = chunk_bytes;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));

  // The QSPI framing the ST77916 wants: an 8-bit opcode, then the command in a 24-bit address.
  esp_lcd_panel_io_spi_config_t io_config{};
  io_config.cs_gpio_num = pins::lcd_cs;
  io_config.dc_gpio_num = GPIO_NUM_NC;
  io_config.spi_mode = 0;
  io_config.pclk_hz = 40 * 1000 * 1000;  // ESPHome's rate for this panel.
  io_config.trans_queue_depth = 10;
  io_config.lcd_cmd_bits = 32;
  io_config.lcd_param_bits = 8;
  io_config.flags.quad_mode = true;
  io_config.on_color_trans_done = on_sent;
  esp_lcd_panel_io_handle_t io = nullptr;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &io));

  st77916_vendor_config_t vendor{};
  vendor.init_cmds = panel_init;
  vendor.init_cmds_size = panel_init_size;
  vendor.flags.use_qspi_interface = 1;
  esp_lcd_panel_dev_config_t panel_config{};
  panel_config.reset_gpio_num = pins::lcd_reset;
  panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
  panel_config.bits_per_pixel = 16;
  panel_config.vendor_config = &vendor;
  ESP_ERROR_CHECK(esp_lcd_new_panel_st77916(io, &panel_config, &panel));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
  ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
  ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
}

void start_touch(i2c_master_bus_handle_t bus) {
  // The driver's ESP_LCD_TOUCH_IO_I2C_CST816S_CONFIG(), written out because C++ refuses its
  // designators' order.
  esp_lcd_panel_io_i2c_config_t io_config{};
  io_config.dev_addr = ESP_LCD_TOUCH_IO_I2C_CST816S_ADDRESS;
  io_config.scl_speed_hz = 400 * 1000;
  io_config.control_phase_bytes = 1;
  io_config.lcd_cmd_bits = 8;
  io_config.flags.disable_control_phase = 1;
  esp_lcd_panel_io_handle_t io = nullptr;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(bus, &io_config, &io));

  // Coordinates come out as the panel sees them; touched() turns them with the picture.
  esp_lcd_touch_config_t config{};
  config.x_max = size;
  config.y_max = size;
  config.rst_gpio_num = pins::touch_reset;
  config.int_gpio_num = pins::touch_interrupt;
  config.interrupt_callback = on_touch;
  ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_cst816s(io, &config, &touch));
}

// The panel turns the picture itself. Which combination of swap and mirror is which quarter was
// checked on the board (see rotate()).
void apply_rotation() {
  const bool swap = quarters % 2 == 1;
  const bool mirror_x = quarters == 1 || quarters == 2;
  const bool mirror_y = quarters == 2 || quarters == 3;
  ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, swap));
  ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, mirror_x, mirror_y));
}

// The way up is kept across power-off, so the screen comes back the way its holder left it.
constexpr char settings_namespace[] = "screen", rotation_key[] = "rotation";

int load_rotation() {
  nvs_handle_t settings;
  uint8_t saved = 0;
  if (nvs_open(settings_namespace, NVS_READONLY, &settings) == ESP_OK) {
    nvs_get_u8(settings, rotation_key, &saved);
    nvs_close(settings);
  }
  return saved % 4;
}

void save_rotation() {
  nvs_handle_t settings;
  esp_err_t err = nvs_open(settings_namespace, NVS_READWRITE, &settings);
  if (err == ESP_OK) {
    err = nvs_set_u8(settings, rotation_key, quarters);
    if (err == ESP_OK) err = nvs_commit(settings);
    nvs_close(settings);
  }
  if (err != ESP_OK) ESP_LOGE(tag, "Couldn't save the screen's way up: %s", esp_err_to_name(err));
}

}  // namespace

void start(i2c_master_bus_handle_t bus) {
  woken = xTaskGetCurrentTaskHandle();
  sent = xSemaphoreCreateBinary();
  frame = static_cast<uint16_t *>(heap_caps_calloc(size * size, sizeof(uint16_t), MALLOC_CAP_SPIRAM));
  if (frame == nullptr) abort();  // Without PSRAM there is no frame, and nothing to show the fault on.

  start_panel();
  quarters = load_rotation();
  apply_rotation();
  show();  // Black, so the backlight doesn't light up whatever the panel held.
  start_backlight();
  start_touch(bus);
  ESP_LOGI(tag, "Started, turned %d quarters", quarters);
}

// Waits until the panel has the frame, so drawing the next one can't tear this one.
void show() {
  ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, 0, size, size, frame));
  xSemaphoreTake(sent, portMAX_DELAY);
}

void rotate(int turn) {
  quarters = ((turn % 4) + 4) % 4;
  apply_rotation();
  save_rotation();
  ESP_LOGI(tag, "Turned to %d quarters", quarters);
}

int rotation() { return quarters; }

bool touched(int &x, int &y) {
  esp_lcd_touch_point_data_t point{};
  uint8_t count = 0;
  if (esp_lcd_touch_read_data(touch) != ESP_OK) return false;
  if (esp_lcd_touch_get_data(touch, &point, &count, 1) != ESP_OK || count == 0) return false;

  // From where the panel is touched to where that is in the turned picture.
  const int px = point.x, py = point.y, last = size - 1;
  switch (quarters) {
    case 0: x = px, y = py; break;
    case 1: x = py, y = last - px; break;
    case 2: x = last - px, y = last - py; break;
    default: x = last - py, y = px; break;
  }
  return true;
}

}  // namespace screen
