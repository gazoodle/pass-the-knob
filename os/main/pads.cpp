// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "pads.h"
#include "board.h"
#include <cstdio>
#include <cstring>
#include <mutex>
#include <utility>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "link.h"
#include "lwip/sockets.h"
#include "switches.h"

namespace pads {
namespace {

const char *const tag = "pads";
constexpr char second_chip[] = "10.207.31.2";  // Its end of the link (link.h).
constexpr uint16_t port = 7000;

// The connection to the second chip and what it has said, read by the web server's task and
// written by this one's.
std::mutex lock;
int connection = -1;
Seen now{};
std::array<unsigned, most> pressed{};  // Each controller's buttons and d-pad, for the log.
static_assert(most == engine::pads, "The engine numbers as many controllers as the second chip has");

bool tell(const std::string &line) {
  const std::lock_guard<std::mutex> guard(lock);
  if (connection < 0) return false;
  if (send(connection, line.data(), line.size(), 0) == static_cast<int>(line.size())) return true;
  ESP_LOGW(tag, "The second chip couldn't be told \"%.*s\" (%d)", static_cast<int>(line.size() - 1), line.data(), errno);
  shutdown(connection, SHUT_RDWR);  // The listening task notices, and connects again.
  return false;
}

int number(const char *text) {
  const int n = atoi(text);
  return n >= 0 && n < most ? n : -1;
}

void on(const char *rest) {
  const int n = number(rest);
  const char *name = std::strchr(rest, ' ');
  if (n < 0) return;
  ESP_LOGI(tag, "Controller %d is connected: %s", n, name ? name + 1 : "");
  const std::lock_guard<std::mutex> guard(lock);
  now.names[n] = name ? name + 1 : "Controller";
}

void off(const char *rest) {
  const int n = number(rest);
  if (n < 0) return;
  ESP_LOGI(tag, "Controller %d has gone", n);
  {
    const std::lock_guard<std::mutex> guard(lock);
    now.names[n].clear();
    pressed[n] = 0;
  }
  board::pad_changed(n, engine::Pad{});
}

void pad(const char *rest) {
  int n = -1, sticks[4] = {}, triggers[2] = {};
  unsigned buttons = 0, hat = 0;
  if (sscanf(rest, "%d %u %u %d %d %d %d %d %d", &n, &buttons, &hat, &sticks[0], &sticks[1], &sticks[2], &sticks[3], &triggers[0],
             &triggers[1]) != 9 ||
      number(rest) < 0)
    return;
  engine::Pad state;
  state.connected = true;
  state.buttons = buttons;
  state.hat = static_cast<engine::Pad::Hat>(hat <= engine::Pad::up_left ? hat : 0);
  state.lx = sticks[0], state.ly = sticks[1], state.rx = sticks[2], state.ry = sticks[3];
  state.lt = triggers[0], state.rt = triggers[1];
  board::pad_changed(n, state);

  const unsigned both = buttons | hat << 16;
  if (both == pressed[n]) return;
  pressed[n] = both;
  ESP_LOGD(tag, "Controller %d: buttons %04x, d-pad %u", n, buttons, hat);
}

void pairing(const char *rest) {
  const bool looking = atoi(rest) > 0;
  ESP_LOGI(tag, "The second chip %s", looking ? "is looking for a new controller" : "has stopped looking for a controller");
  const std::lock_guard<std::mutex> guard(lock);
  now.pairing = looking;
}

// Its switch on the ring counted these detents (switches.h).
void turn(const char *rest) { switches::heard(atoi(rest)); }

void heard(const std::string &line) {
  static const struct {
    const char *word;
    void (*does)(const char *rest);
  } said[] = {{"on", on}, {"off", off}, {"pad", pad}, {"pairing", pairing}, {"turn", turn}};
  const size_t space = line.find(' ');
  const std::string word = line.substr(0, space);
  for (const auto &each : said)
    if (word == each.word) return each.does(space == std::string::npos ? "" : line.c_str() + space + 1);
  ESP_LOGW(tag, "The second chip said \"%s\", which isn't known", line.c_str());
}

// Connects to the second chip and hears it out, and connects again if that ends.
void listen(void *) {
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  inet_pton(AF_INET, second_chip, &address.sin_addr);
  bool missing = false;  // Said once, not every few seconds.

  for (;;) {
    const int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0 || connect(s, reinterpret_cast<sockaddr *>(&address), sizeof address) != 0) {
      if (!missing) ESP_LOGW(tag, "The second chip isn't listening for controllers (%d); trying every 5 seconds", errno);
      missing = true;
      if (s >= 0) close(s);
      vTaskDelay(pdMS_TO_TICKS(5000));
      continue;
    }
    missing = false;
    // A second chip that has stopped is noticed within a minute.
    const int yes = 1, idle = 20, interval = 10, count = 3;
    setsockopt(s, SOL_SOCKET, SO_KEEPALIVE, &yes, sizeof yes);
    setsockopt(s, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof idle);
    setsockopt(s, IPPROTO_TCP, TCP_KEEPINTVL, &interval, sizeof interval);
    setsockopt(s, IPPROTO_TCP, TCP_KEEPCNT, &count, sizeof count);
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
    {
      const std::lock_guard<std::mutex> guard(lock);
      connection = s;
      now = Seen{true, false, {}};
      pressed = {};
    }
    ESP_LOGI(tag, "Listening to the second chip for controllers");
    link_to_esp32::learn();  // It has started, perhaps with a new firmware.

    std::string pending;
    char buffer[256];
    for (int got; (got = recv(s, buffer, sizeof buffer, 0)) > 0;) {
      pending.append(buffer, got);
      for (size_t end; (end = pending.find('\n')) != std::string::npos; pending.erase(0, end + 1)) heard(pending.substr(0, end));
    }

    Seen was;
    {
      const std::lock_guard<std::mutex> guard(lock);
      connection = -1;
      was = std::exchange(now, Seen{});
    }
    // What the second chip said of its controllers is no longer current.
    for (int n = 0; n < most; n++)
      if (!was.names[n].empty()) board::pad_changed(n, engine::Pad{});
    close(s);
    ESP_LOGW(tag, "The second chip has stopped talking about controllers");
    link_to_esp32::learn();  // If it has stopped altogether, the About pages say so.
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

}  // namespace

void start() {
  // The stack has room for the HTTP request that link_to_esp32::learn() makes from this task.
  if (xTaskCreate(listen, "pads", 6144, nullptr, 5, nullptr) != pdPASS) ESP_LOGE(tag, "There was no memory to listen for controllers");
}

Seen seen() {
  const std::lock_guard<std::mutex> guard(lock);
  return now;
}

bool pair() { return tell("pair\n"); }
bool forget() { return tell("forget\n"); }

bool rumble(int pad, int strong, int weak, int ms) {
  return tell("rumble " + std::to_string(pad) + " " + std::to_string(strong) + " " + std::to_string(weak) + " " + std::to_string(ms) + "\n");
}

}  // namespace pads
