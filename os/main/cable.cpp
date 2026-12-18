// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "cable.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <memory>
#include <string>
#include <sys/stat.h>

#include "../../engine/canvas.h"
#include "board.h"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_app_desc.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/usb_serial_jtag_ll.h"
#include "mbedtls/sha256.h"
#include "screen.h"
#include "tinyusb.h"
#include "tinyusb_cdc_acm.h"
#include "tinyusb_default_config.h"

namespace cable {
namespace {

const char *const tag = "cable";
constexpr uint32_t asked = 0x4b4e4f42;  // "KNOB"
// Kept through a restart the knob makes itself. A power cut leaves it anything, so it is
// believed only after such a restart.
RTC_NOINIT_ATTR uint32_t restarted_for;

constexpr size_t piece = 16 * 1024;
std::unique_ptr<uint8_t[]> buffer;  // Only while setting up, where nothing else needs the memory.

void start_driver() {
  usb_serial_jtag_driver_config_t config = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
  config.tx_buffer_size = config.rx_buffer_size = 8192;
  ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&config));
  // The log goes through the driver as well, so the two never write to the port at once. With
  // no computer there the driver gives up on the log after 50 ms, so it never holds the knob up.
  usb_serial_jtag_vfs_use_driver();
}

// The task setting up, woken by TinyUSB when the computer has sent something or taken what was
// sent.
TaskHandle_t server;

// Gives the USB port back to the fixed serial port esptool reaches the chip through. A restart
// leaves it with TinyUSB, which nothing but setting up starts.
void give_port_back() { usb_serial_jtag_ll_phy_enable_external(false); }

[[noreturn]] void leave() {
  tud_disconnect();
  vTaskDelay(pdMS_TO_TICKS(100));  // For the computer to see this port go before esptool's comes.
  give_port_back();
  esp_restart();  // `restarted_for` is clear, so this start is the usual one.
}

// Through the S3's own USB controller, which moves a whole buffer by DMA. The fixed port
// esptool uses has one 64-byte buffer that the processor fills a packet at a time, and a card
// went over it at 0.2 MB a second at best (2026-12-18).
void send(const void *data, size_t size) {
  const auto *at = static_cast<const uint8_t *>(data);
  int64_t since = esp_timer_get_time();
  while (size > 0) {
    const uint32_t queued = tud_cdc_n_write(0, at, size);
    at += queued, size -= queued;
    if (queued) since = esp_timer_get_time();
    else if (esp_timer_get_time() - since > 5000000) leave();  // The computer has stopped reading.
    tud_cdc_n_write_flush(0);
    if (size) ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(10));
  }
  tud_cdc_n_write_flush(0);
}

void say(std::string line) {
  line += '\n';
  send(line.data(), line.size());
}

// At least one byte, waiting for it as long as the cable is in.
size_t receive(uint8_t *into, size_t most) {
  while (true) {
    if (const uint32_t got = tud_cdc_n_read(0, into, most)) return got;
    // With no computer on the cable the bus falls quiet, which USB calls suspended.
    if (!ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000)) && (!tud_mounted() || tud_suspended())) leave();
  }
}

std::string line() {
  std::string text;
  for (uint8_t c = 0; receive(&c, 1), c != '\n';)
    if (c != '\r' && text.size() < 512) text += static_cast<char>(c);
  return text;
}

// A path the computer gave, on the card, or empty if it isn't one that stays on it.
std::string on_card(const std::string &path) {
  if (path.empty() || path[0] == '/' || path.find("..") != std::string::npos) return "";
  return std::string(board::card_root) + "/" + path;
}

// Calls `each(full path, path on the card, size)` for every file under `folder`, and, with
// `folders`, `each(full path, "", -1)` for each folder after what is in it.
template <typename Each>
void walk(const std::string &folder, const std::string &under, bool folders, const Each &each) {
  const std::unique_ptr<DIR, int (*)(DIR *)> listing(opendir(folder.c_str()), closedir);
  for (const dirent *entry = listing ? readdir(listing.get()) : nullptr; entry; entry = readdir(listing.get())) {
    const std::string name = entry->d_name;
    if (name == "." || name == "..") continue;
    const std::string full = folder + "/" + name;
    struct stat about{};
    if (stat(full.c_str(), &about) != 0) continue;
    if (S_ISDIR(about.st_mode)) {
      walk(full, under + name + "/", folders, each);
      if (folders) each(full, std::string(), -1L);
    } else {
      each(full, under + name, static_cast<long>(about.st_size));
    }
  }
}

void make_folders(const std::string &full) {
  for (size_t at = std::string(board::card_root).size() + 1; (at = full.find('/', at)) != std::string::npos; ++at)
    mkdir(full.substr(0, at).c_str(), 0775);
}

// A SHA-256 worked out as the bytes go by, said as hex.
class Hash {
 public:
  Hash() {
    mbedtls_sha256_init(&context_);
    mbedtls_sha256_starts(&context_, 0);
  }
  ~Hash() { mbedtls_sha256_free(&context_); }
  void add(const uint8_t *bytes, size_t size) { mbedtls_sha256_update(&context_, bytes, size); }
  std::string hex() {
    uint8_t hash[32];
    mbedtls_sha256_finish(&context_, hash);
    std::string said;
    for (const uint8_t byte : hash) {
      static constexpr char digits[] = "0123456789abcdef";
      said += digits[byte >> 4], said += digits[byte & 15];
    }
    return said;
  }

 private:
  mbedtls_sha256_context context_;
};

// The file, and then its SHA-256 as it was read, so the computer can check the copy without the
// card being read twice.
void get(const std::string &path) {
  const std::string full = on_card(path);
  struct stat about{};
  const std::unique_ptr<FILE, int (*)(FILE *)> file(full.empty() ? nullptr : fopen(full.c_str(), "rb"), fclose);
  if (!file || fstat(fileno(file.get()), &about) != 0) return say("no it can't be read");
  say("ok " + std::to_string(about.st_size));
  Hash hash;
  size_t left = about.st_size;
  for (size_t got; left > 0 && (got = fread(buffer.get(), 1, std::min(left, piece), file.get())) > 0; left -= got) {
    hash.add(buffer.get(), got);
    send(buffer.get(), got);
  }
  // A read cut short is made up to the size said, so the next line is read as one, and the
  // sum, which is of what was read, then tells the computer the copy is wrong.
  std::fill_n(buffer.get(), piece, 0);
  for (size_t gap; left > 0; left -= gap) send(buffer.get(), gap = std::min(left, piece));
  say(hash.hex());
}

void put(const std::string &rest) {
  char *after = nullptr;
  size_t left = std::strtoull(rest.c_str(), &after, 10);
  const std::string full = on_card(*after == ' ' ? after + 1 : "");

  // Written beside it and then put in its place, so a file cut short never stands as the file.
  const std::string arriving = full + ".arriving";
  if (!full.empty()) make_folders(full);
  std::unique_ptr<FILE, int (*)(FILE *)> file(full.empty() ? nullptr : fopen(arriving.c_str(), "wb"), fclose);
  bool written = bool(file);
  // Every byte is taken, even once writing has failed, so the next command is read as one.
  while (left > 0) {
    const size_t got = receive(buffer.get(), std::min(left, piece));
    if (written && fwrite(buffer.get(), 1, got, file.get()) != got) written = false;
    left -= got;
  }
  written = file && fclose(file.release()) == 0 && written;
  if (written) {
    remove(full.c_str());
    written = rename(arriving.c_str(), full.c_str()) == 0;
  }
  if (!written) {
    remove(arriving.c_str());
    return say(full.empty() ? "no that isn't a path on the card" : "no it couldn't be written: the card may be full");
  }
  say("ok");
}

// Reads the file back from the card, which is what shows a file put there is really there.
void sum(const std::string &path) {
  const std::string full = on_card(path);
  const std::unique_ptr<FILE, int (*)(FILE *)> file(full.empty() ? nullptr : fopen(full.c_str(), "rb"), fclose);
  if (!file) return say("no it can't be read");
  Hash hash;
  for (size_t got; (got = fread(buffer.get(), 1, piece, file.get())) > 0;) hash.add(buffer.get(), got);
  say("ok " + hash.hex());
}

void space(const std::string &) {
  uint64_t total = 0, free = 0;
  if (esp_vfs_fat_info(board::card_root, &total, &free) != ESP_OK) return say("no there is no card");
  say("ok " + std::to_string(total) + " " + std::to_string(free));
}

void list(const std::string &) {
  walk(board::card_root, "", false, [](const std::string &, const std::string &path, long size) {
    say(std::to_string(size) + " " + path);
  });
  say("end");
}

void erase(const std::string &) {
  walk(board::card_root, "", true, [](const std::string &full, const std::string &, long size) {
    size < 0 ? rmdir(full.c_str()) : remove(full.c_str());
  });
  say("ok");
}

void restart(const std::string &) {
  say("ok");
  vTaskDelay(pdMS_TO_TICKS(100));  // For the computer to take the last packet.
  leave();
}

// The answer to `knob card`, which the computer sends to the port it finds once the knob has
// restarted. Said only when asked, so nothing is lost to a port the computer hasn't yet opened.
void knob(const std::string &) { say(std::string("knob card ready ") + esp_app_get_description()->version); }

struct Command {
  const char *verb;
  void (*act)(const std::string &rest);
};
constexpr Command commands[] = {
    {"knob", knob}, {"list", list}, {"get", get},   {"put", put},
    {"sum", sum},   {"erase", erase}, {"space", space}, {"restart", restart},
};

void show_setting_up(i2c_master_bus_handle_t bus) {
  screen::start(bus, [] {});
  const auto frame = std::make_unique<engine::Frame>();
  engine::Canvas dial(*frame);
  dial.fill(engine::black);
  dial.text(engine::title_font, "Setting up", 180, 160, engine::white);
  dial.text(engine::small_font, "from a computer", 180, 196, engine::white);
  dial.text(engine::note_font, "Unplugging the cable stops it", 180, 250, engine::rgb(150, 150, 150));
  screen::show(frame->data());
}

}  // namespace

void listen() {
  start_driver();
  xTaskCreate([](void *) {
    std::string text;
    for (uint8_t c = 0;;) {
      if (usb_serial_jtag_read_bytes(&c, 1, portMAX_DELAY) != 1) continue;
      if (c != '\n') {
        if (c != '\r' && text.size() < 32) text += static_cast<char>(c);
        continue;
      }
      if (text == "knob card") {
        ESP_LOGI(tag, "Restarting to be set up from a computer");
        say("ok card");
        vTaskDelay(pdMS_TO_TICKS(100));  // For the computer to take the last packet.
        restarted_for = asked;
        esp_restart();
      }
      text.clear();
    }
  }, "cable", 4096, nullptr, 1, nullptr);
}

bool wanted() {
  // A crash while setting up restarts the knob with the port still TinyUSB's, and esptool
  // couldn't then reach the chip until it was unplugged.
  if (RTCCNTL.usb_conf.sw_usb_phy_sel) give_port_back();
  const bool yes = restarted_for == asked && esp_reset_reason() == ESP_RST_SW;
  restarted_for = 0;
  return yes;
}

void serve(i2c_master_bus_handle_t bus) {
  show_setting_up(bus);
  buffer.reset(new uint8_t[piece]);
  // The log goes to esptool's port, which is about to have no computer reading it.
  esp_log_level_set("*", ESP_LOG_NONE);

  // The USB port moves from esptool's serial port to one of TinyUSB's, so the computer sees
  // that port go and a new one come.
  server = xTaskGetCurrentTaskHandle();
  const tinyusb_config_t usb = TINYUSB_DEFAULT_CONFIG();
  ESP_ERROR_CHECK(tinyusb_driver_install(&usb));
  tinyusb_config_cdcacm_t port{};
  port.cdc_port = TINYUSB_CDC_ACM_0;
  port.callback_rx = [](int, cdcacm_event_t *) { xTaskNotifyGive(server); };
  ESP_ERROR_CHECK(tinyusb_cdcacm_init(&port));

  while (true) {
    const std::string command = line();
    const size_t gap = command.find(' ');
    const std::string verb = command.substr(0, gap), rest = gap == std::string::npos ? "" : command.substr(gap + 1);
    if (verb.empty()) continue;
    const auto known = std::find_if(std::begin(commands), std::end(commands), [&](const Command &one) { return verb == one.verb; });
    if (known == std::end(commands)) say("no " + verb + " isn't a command");
    else known->act(rest);
  }
}

}  // namespace cable

// TinyUSB's, called when the computer has taken what was sent, so send() can queue more.
extern "C" void tud_cdc_tx_complete_cb(uint8_t) {
  if (cable::server) xTaskNotifyGive(cable::server);
}
