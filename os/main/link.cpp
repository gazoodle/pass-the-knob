// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "link.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include "board.h"
#include "esp_http_client.h"
#include "esp_netif.h"
#include "eppp_link.h"  // After esp_netif.h, which it needs and doesn't include.
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pads.h"
#include "pins.h"

namespace link_to_esp32 {
namespace {

const char *const tag = "link";
constexpr char prefix[] = "/esp32";
constexpr char second_chip[] = "http://10.207.31.2";
constexpr uart_port_t port = UART_NUM_1;
// Clean at 5 megabaud when measured (docs/design-notes.md). 4 leaves room for a chip whose
// interrupts are busier than they were then (owner, 2026-12-14). The second chip's end must agree.
constexpr int usual_baud = 4000000;
// The web server does one thing at a time, so its handlers here share this.
char chunk[4096];

esp_err_t refuse(httpd_req_t *req, const char *why) {
  ESP_LOGW(tag, "%s wasn't passed on: %s", req->uri, why);
  httpd_resp_set_status(req, "502 Bad Gateway");
  httpd_resp_set_type(req, "text/plain; charset=utf-8");
  return httpd_resp_sendstr(req, (std::string("The second chip ") + why + ".\n").c_str());
}

// Passes a request on to the second chip, with whatever was posted, and its answer back.
// The web server does one thing at a time, so the phones wait while a firmware goes through.
esp_err_t relay(httpd_req_t *req) {
#ifndef CONFIG_KNOB_DEV
  // A knob that has left the house shows the second chip's log and what it is, and passes on
  // nothing else: its other pages change the link's speed and load it, for the bench.
  const std::string_view page = req->uri + std::strlen(prefix);
  if (page != "/log" && page != "/about") return refuse(req, "is asked only for its log on this knob");
#endif
  const std::string url = std::string(second_chip) + (req->uri + std::strlen(prefix));
  esp_http_client_config_t config{};
  config.url = url.c_str();
  config.method = req->method == HTTP_POST ? HTTP_METHOD_POST : HTTP_METHOD_GET;
  config.timeout_ms = 20000;  // It erases a firmware slot before it reads an upload, which takes some seconds.
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> client(esp_http_client_init(&config), esp_http_client_cleanup);
  if (!client) return refuse(req, "couldn't be asked: there was no memory");
  if (esp_http_client_open(client.get(), req->content_len) != ESP_OK) return refuse(req, "didn't answer");
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> open(client.get(), esp_http_client_close);

  for (size_t remaining = req->content_len; remaining > 0;) {
    const int got = httpd_req_recv(req, chunk, std::min(remaining, sizeof chunk));
    if (got == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (got <= 0) return ESP_FAIL;  // Whoever was sending went away.
    if (esp_http_client_write(client.get(), chunk, got) != got) return refuse(req, "stopped taking what was sent");
    remaining -= got;
  }

  if (esp_http_client_fetch_headers(client.get()) < 0) return refuse(req, "didn't answer properly");
  const std::string status = std::to_string(esp_http_client_get_status_code(client.get()));
  httpd_resp_set_status(req, status.c_str());
  for (;;) {
    const int got = esp_http_client_read(client.get(), chunk, sizeof chunk);
    if (got < 0) return ESP_FAIL;  // The length was not promised, so the only way to say it is short is to break off.
    if (got == 0) return httpd_resp_send_chunk(req, nullptr, 0);
    if (httpd_resp_send_chunk(req, chunk, got) != ESP_OK) return ESP_FAIL;
  }
}

#ifdef CONFIG_KNOB_DEV
// Asks the second chip for one of its pages, posting `send` bytes of nothing if there are any.
// False if it didn't answer. `answer` is the start of what it said and `received` all of it.
bool ask(const std::string &path, size_t send, std::string &answer, size_t &received) {
  const std::string url = second_chip + path;
  esp_http_client_config_t config{};
  config.url = url.c_str();
  config.method = send ? HTTP_METHOD_POST : HTTP_METHOD_GET;
  config.timeout_ms = 20000;
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> client(esp_http_client_init(&config), esp_http_client_cleanup);
  if (!client || esp_http_client_open(client.get(), send) != ESP_OK) return false;
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> open(client.get(), esp_http_client_close);

  std::memset(chunk, 'k', sizeof chunk);
  for (size_t remaining = send; remaining > 0;) {
    const int piece = std::min(remaining, sizeof chunk);
    if (esp_http_client_write(client.get(), chunk, piece) != piece) return false;
    remaining -= piece;
  }
  if (esp_http_client_fetch_headers(client.get()) < 0 || esp_http_client_get_status_code(client.get()) != 200) return false;
  answer.clear();
  received = 0;
  for (;;) {
    const int got = esp_http_client_read(client.get(), chunk, sizeof chunk);
    if (got < 0) return false;
    if (got == 0) return esp_http_client_is_complete_data_received(client.get());
    if (answer.size() < 200) answer.append(chunk, std::min(got, 200));
    received += got;
  }
}

// Both ends change speed a moment after the second chip has agreed to, so its answer leaves at the old one.
bool change(int baud) {
  std::string answer;
  size_t received;
  const bool agreed = ask("/baud?to=" + std::to_string(baud), 0, answer, received);
  vTaskDelay(pdMS_TO_TICKS(600));
  uart_set_baudrate(port, baud);
  return agreed;
}

// /link?baud=3000000&kb=1024: that much each way over TCP at that speed, how long it took, and
// what the second chip's end of the link complained of meanwhile. This chip's complaints are in /log.
esp_err_t test(httpd_req_t *req) {
  char query[64] = "", value[16] = "";
  httpd_req_get_url_query_str(req, query, sizeof query);
  const int baud = httpd_query_key_value(query, "baud", value, sizeof value) == ESP_OK ? std::clamp(atoi(value), 115200, 5000000) : usual_baud;
  const size_t bytes = 1024 * (httpd_query_key_value(query, "kb", value, sizeof value) == ESP_OK ? std::clamp(atoi(value), 1, 8192) : 1024);

  std::string result = "At " + std::to_string(baud) + " baud, " + std::to_string(bytes / 1024) + " KB each way:\n", answer;
  size_t received = 0;
  const auto timed = [&](const char *which, const std::string &path, size_t send) {
    const int64_t began = esp_timer_get_time();
    const bool went = ask(path, send, answer, received);
    const int64_t took = std::max<int64_t>(esp_timer_get_time() - began, 1);
    result += std::string("  ") + which + ": " + (went ? "" : "BROKE OFF after ") + std::to_string(took / 1000) + " ms" +
              (went ? ", " + std::to_string(static_cast<int64_t>(bytes) * 1000000 / 1024 / took) + " KB a second" : "") + "\n";
  };

  if (!change(baud)) result += "  The second chip didn't agree to change speed.\n";
  if (!ask("/counts", 0, answer, received)) result += "  The second chip doesn't answer at this speed.\n";
  timed("to the second chip", "/sink", bytes);
  timed("from the second chip", "/source?kb=" + std::to_string(bytes / 1024), 0);
  result += ask("/counts", 0, answer, received) ? "  the second chip had " + answer + "\n" : "  The second chip didn't say what went wrong at its end.\n";
  if (!change(usual_baud)) result += "  The second chip didn't hear the change back. It goes back by itself within 90 seconds.\n";

  httpd_resp_set_type(req, "text/plain; charset=utf-8");
  return httpd_resp_send(req, result.data(), result.size());
}
#endif

// What the second chip last said of itself, for about(). It has said nothing until learn() has asked.
std::mutex about_lock;
About kept{"Not answering", ""};

About ask() {
  esp_http_client_config_t config{};
  config.url = "http://10.207.31.2/about";
  config.timeout_ms = 1000;
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> client(esp_http_client_init(&config), esp_http_client_cleanup);
  if (!client || esp_http_client_open(client.get(), 0) != ESP_OK) return {"Not answering", ""};
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> open(client.get(), esp_http_client_close);
  if (esp_http_client_fetch_headers(client.get()) < 0 || esp_http_client_get_status_code(client.get()) != 200) return {"Not answering", ""};

  // Its own buffer, because this is asked from tasks other than the web server's.
  char words[128];
  const int got = esp_http_client_read_response(client.get(), words, sizeof words);
  const std::string said(words, std::max(got, 0));
  const size_t first = said.find('\n'), second = said.find('\n', first + 1);
  if (first == std::string::npos || second == std::string::npos) return {"Not answering", ""};
  return {said.substr(0, first), said.substr(first + 1, second - first - 1)};
}

}  // namespace

About about() {
  const std::lock_guard<std::mutex> guard(about_lock);
  return kept;
}

About learn() {
  const About now = ask();
  bool differs;
  {
    const std::lock_guard<std::mutex> guard(about_lock);
    differs = now.version != kept.version || now.address != kept.address;
    kept = now;
  }
  // The About page may be on the screen, drawn with what was kept before.
  if (differs) board::update_changed();
  return now;
}

bool image(std::string &into, std::string &why) {
  const std::string url = std::string(second_chip) + "/image";
  esp_http_client_config_t config{};
  config.url = url.c_str();
  config.timeout_ms = 20000;
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> client(esp_http_client_init(&config), esp_http_client_cleanup);
  if (!client || esp_http_client_open(client.get(), 0) != ESP_OK) return why = "this Knob's second chip didn't answer", false;
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> open(client.get(), esp_http_client_close);
  if (esp_http_client_fetch_headers(client.get()) < 0) return why = "this Knob's second chip didn't answer", false;
  // A second chip from before it had the page.
  if (esp_http_client_get_status_code(client.get()) != 200) return why = "this Knob's second chip is too old to give its firmware. Update it", false;

  into.clear();
  for (constexpr int piece = 4096;;) {
    const size_t had = into.size();
    into.resize(had + piece);
    const int got = esp_http_client_read(client.get(), into.data() + had, piece);
    into.resize(had + std::max(got, 0));
    if (got < 0) return why = "this Knob's second chip stopped part way through its firmware", false;
    if (got == 0) break;
  }
  if (esp_http_client_is_complete_data_received(client.get())) return true;
  return why = "this Knob's second chip stopped part way through its firmware", false;
}

bool update(const char *file, std::string &why, const std::function<void(size_t)> &sent) {
  const std::unique_ptr<FILE, int (*)(FILE *)> firmware(fopen(file, "rb"), fclose);
  if (!firmware) return why = "its firmware couldn't be read off the card", false;
  fseek(firmware.get(), 0, SEEK_END);
  const long size = ftell(firmware.get());
  rewind(firmware.get());

  const std::string url = std::string(second_chip) + "/update";
  esp_http_client_config_t config{};
  config.url = url.c_str();
  config.method = HTTP_METHOD_POST;
  config.timeout_ms = 20000;
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> client(esp_http_client_init(&config), esp_http_client_cleanup);
  if (!client || esp_http_client_open(client.get(), size) != ESP_OK) return why = "the second chip didn't answer", false;
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> open(client.get(), esp_http_client_close);

  // Its own buffer, because this is not the web server's task.
  const std::unique_ptr<char[]> piece(new char[4096]);
  for (size_t got; (got = fread(piece.get(), 1, 4096, firmware.get())) > 0;) {
    if (esp_http_client_write(client.get(), piece.get(), got) != static_cast<int>(got)) return why = "the second chip stopped taking its firmware", false;
    if (sent) sent(got);
  }

  if (esp_http_client_fetch_headers(client.get()) < 0) return why = "the second chip didn't say whether it took its firmware", false;
  if (esp_http_client_get_status_code(client.get()) == 200) return true;
  const int said = esp_http_client_read_response(client.get(), piece.get(), 200);
  why = "the second chip refused its firmware: " + std::string(piece.get(), std::max(said, 0));
  return false;
}

void start(httpd_handle_t server) {
  // Formatting the success message can overflow the EPPP ping task's stack during boot.
  esp_log_level_set("eppp_tun_netif", ESP_LOG_WARN);
  eppp_config_t config = EPPP_DEFAULT_CONFIG(ESP_IP4TOADDR(10, 207, 31, 1), ESP_IP4TOADDR(10, 207, 31, 2));
  config.uart.tx_io = pins::link_send;
  config.uart.rx_io = pins::link_receive;
  config.uart.port = port;
  config.uart.baud = usual_baud;
  config.uart.rx_buffer_size = 16384;
  // Not waited for: the addresses are fixed, so the link works whenever the second chip is there.
  if (!eppp_open(EPPP_SERVER, &config, 0)) ESP_LOGE(tag, "The link to the second chip couldn't be started");
  // The driver's own choice is to empty the UART's 128 bytes when 120 have come, which leaves
  // 40 microseconds to do it in at 2 megabaud. Measured on 2026-12-14: from 3 megabaud up this
  // chip lost bytes that way, and a megabyte from the second chip took 73 seconds at 4.
  else ESP_ERROR_CHECK(uart_set_rx_full_threshold(port, 32));
  pads::start();

  httpd_uri_t get{};
  get.uri = "/esp32/*";
  get.method = HTTP_GET;
  get.handler = relay;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &get));
#ifdef CONFIG_KNOB_DEV
  // ponytail: only a development build replaces the second chip's firmware. A released knob
  // would want the settings key for it, as its own firmware does (config.cpp).
  httpd_uri_t post = get;
  post.method = HTTP_POST;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &post));

  httpd_uri_t speed{};
  speed.uri = "/link";
  speed.method = HTTP_GET;
  speed.handler = test;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &speed));
#endif
}

}  // namespace link_to_esp32
