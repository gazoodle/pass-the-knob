// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "cable.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <fcntl.h>
#include <memory>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

#include "../../engine/canvas.h"
#include "board.h"
#include "esp_app_desc.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/stream_buffer.h"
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

// What is read from the card or written to it at once. It is internal memory the card's driver
// can move data straight into: into the other kind it reads a 512-byte sector at a time, and a
// card was read at 0.5 MB a second (2026-12-18). Only while setting up, which never ends but
// by a restart, so it is never freed.
constexpr size_t piece = 32 * 1024;
uint8_t *buffer;

// A file on the card, read and written without C's own buffer, which is 128 bytes here and
// would make every read of the card that small.
class File {
 public:
  File(const std::string &path, int flags) : fd_(path.empty() ? -1 : open(path.c_str(), flags, 0666)) {}
  ~File() { shut(); }
  File(const File &) = delete;
  File &operator=(const File &) = delete;
  explicit operator bool() const { return fd_ >= 0; }
  int fd() const { return fd_; }
  // Closes it early, for a file written: only then is it known to be whole on the card.
  bool shut() {
    const bool was = fd_ >= 0 && close(fd_) == 0;
    fd_ = -1;
    return was;
  }

 private:
  int fd_;
};

// Between USB and the card, so that each works while the other does: the card takes tens of
// milliseconds over a piece, and USB itself holds only a few kilobytes. With the two taking
// turns a file was read at 0.7 MB a second and written at 0.4, and with these at 0.8 and 0.5,
// which is what USB carried each way: larger buffers for it changed neither (2026-12-18).
// They are made for setting up, and the pump moves what is in them to and from USB.
constexpr size_t queue = 64 * 1024;
StreamBufferHandle_t to_computer, from_computer;
// Woken by TinyUSB when the computer has sent something or taken what was sent, and by send()
// and receive() when there is more to move or room for it.
TaskHandle_t pump;

void run_pump(void *) {
  static uint8_t chunk[2048];
  while (true) {
    bool moved = false;
    if (const size_t room = std::min<size_t>(tud_cdc_n_write_available(0), sizeof(chunk)))
      if (const size_t got = xStreamBufferReceive(to_computer, chunk, room, 0)) moved |= tud_cdc_n_write(0, chunk, got) > 0;
    tud_cdc_n_write_flush(0);
    if (const size_t room = std::min<size_t>(xStreamBufferSpacesAvailable(from_computer), sizeof(chunk)))
      if (const size_t got = tud_cdc_n_read(0, chunk, room)) moved |= xStreamBufferSend(from_computer, chunk, got, 0) > 0;
    if (!moved) ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(10));
  }
}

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
  while (size > 0) {
    const size_t taken = xStreamBufferSend(to_computer, at, size, pdMS_TO_TICKS(5000));
    if (taken == 0) leave();  // The computer has stopped reading.
    at += taken, size -= taken;
    xTaskNotifyGive(pump);
  }
}

void say(std::string line) {
  line += '\n';
  send(line.data(), line.size());
}

// At least one byte, waiting for it as long as the cable is in.
size_t receive(uint8_t *into, size_t most) {
  for (int quiet = 0;;) {
    if (const size_t got = xStreamBufferReceive(from_computer, into, most, pdMS_TO_TICKS(1000))) {
      xTaskNotifyGive(pump);
      return got;
    }
    // With no computer on the cable the bus falls quiet, which USB calls suspended. It is given
    // a minute, because a computer may be that long taking the port up: a virtual machine asks
    // its owner where a new USB device is to go, and then connects it afresh. Leaving at the
    // first quiet second, the knob restarted under Parallels each time it was asked to set up
    // (2026-12-18).
    quiet = tud_mounted() && !tud_suspended() ? 0 : quiet + 1;
    if (quiet >= 60) leave();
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
  const File file(full, O_RDONLY);
  if (!file || fstat(file.fd(), &about) != 0) return say("no it can't be read");
  say("ok " + std::to_string(about.st_size));
  Hash hash;
  size_t left = about.st_size;
  for (ssize_t got; left > 0 && (got = read(file.fd(), buffer, std::min(left, piece))) > 0; left -= got) {
    hash.add(buffer, got);
    send(buffer, got);
  }
  // A read cut short is made up to the size said, so the next line is read as one, and the
  // sum, which is of what was read, then tells the computer the copy is wrong.
  std::fill_n(buffer, piece, 0);
  for (size_t gap; left > 0; left -= gap) send(buffer, gap = std::min(left, piece));
  say(hash.hex());
}

void put(const std::string &rest) {
  char *after = nullptr;
  size_t left = std::strtoull(rest.c_str(), &after, 10);
  const std::string full = on_card(*after == ' ' ? after + 1 : "");

  // Written beside it and then put in its place, so a file cut short never stands as the file.
  const std::string arriving = full + ".arriving";
  if (!full.empty()) make_folders(full);
  File file(full.empty() ? full : arriving, O_WRONLY | O_CREAT | O_TRUNC);
  bool written = bool(file);
  // Every byte is taken, even once writing has failed, so the next command is read as one. A
  // whole piece is gathered before it is written, so the card is written in large pieces.
  while (left > 0) {
    const size_t want = std::min(left, piece);
    for (size_t have = 0; have < want;) have += receive(buffer + have, want - have);
    if (written && write(file.fd(), buffer, want) != static_cast<ssize_t>(want)) written = false;
    left -= want;
  }
  written = file.shut() && written;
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
  const File file(full, O_RDONLY);
  if (!file) return say("no it can't be read");
  Hash hash;
  for (ssize_t got; (got = read(file.fd(), buffer, piece)) > 0;) hash.add(buffer, got);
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
  // The port's own 64-byte buffer is looked at four times a second, with no driver for it.
  // ESP-IDF's driver was installed here, with the log sent through it, in 2026.12.2, and a
  // knob whose card had just been filled restarted for ever (2026-12-18): the interrupt
  // watchdog went off inside the driver's install, and with that out of the way the task that
  // checks the link to the second chip ran out of stack writing its log through the driver.
  // Nothing is in a hurry here: the computer knocks every three seconds until it is answered.
  xTaskCreate([](void *) {
    std::string text;
    for (uint8_t got[64];;) {
      const int count = usb_serial_jtag_ll_read_rxfifo(got, sizeof got);
      if (count == 0) vTaskDelay(pdMS_TO_TICKS(250));
      for (int at = 0; at < count; at++) {
        const char c = static_cast<char>(got[at]);
        if (c != '\n') {
          if (c != '\r' && text.size() < 32) text += c;
          continue;
        }
        if (text == "knob card") {
          ESP_LOGI(tag, "Restarting to be set up from a computer");
          // As the log is written, so the answer is a line of its own among the log's:
          // say() is for TinyUSB's port, which isn't started yet.
          printf("\nok card\n");
          fflush(stdout);
          vTaskDelay(pdMS_TO_TICKS(100));  // For the computer to take the last packet.
          restarted_for = asked;
          esp_restart();
        }
        text.clear();
      }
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
  buffer = static_cast<uint8_t *>(heap_caps_malloc(piece, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  // The log goes to esptool's port, which is about to have no computer reading it.
  esp_log_level_set("*", ESP_LOG_NONE);

  // The queues are in the large memory, which FreeRTOS wouldn't choose for them: they only hold
  // bytes on their way, and the internal memory hasn't room for both.
  static StaticStreamBuffer_t sending, receiving;
  auto *const held = static_cast<uint8_t *>(heap_caps_malloc(2 * (queue + 1), MALLOC_CAP_SPIRAM));
  assert(buffer && held);
  to_computer = xStreamBufferCreateStatic(queue + 1, 1, held, &sending);
  from_computer = xStreamBufferCreateStatic(queue + 1, 1, held + queue + 1, &receiving);

  // The USB port moves from esptool's serial port to one of TinyUSB's, so the computer sees
  // that port go and a new one come.
  const tinyusb_config_t usb = TINYUSB_DEFAULT_CONFIG();
  ESP_ERROR_CHECK(tinyusb_driver_install(&usb));
  tinyusb_config_cdcacm_t port{};
  port.cdc_port = TINYUSB_CDC_ACM_0;
  port.callback_rx = [](int, cdcacm_event_t *) {
    if (pump) xTaskNotifyGive(pump);
  };
  ESP_ERROR_CHECK(tinyusb_cdcacm_init(&port));
  xTaskCreate(run_pump, "cable pump", 4096, nullptr, 4, &pump);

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
  if (cable::pump) xTaskNotifyGive(cable::pump);
}
