// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
#include "packs.h"

#include <algorithm>
#include <cstdio>
#include <memory>
#include <sys/stat.h>
#include <vector>
#include "../../engine/pack.h"
#include "board.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"

namespace packs {
namespace {

const char *const tag = "packs";

using File = std::unique_ptr<FILE, int (*)(FILE *)>;

// The pack's name, from the end of its address: small letters, digits, '-' and '_', then
// ".pack". Empty if the address doesn't end in one, so nothing odd is written to the card.
std::string name_in(const std::string &url) {
  std::string name = url.substr(0, std::min(url.find('?'), url.size()));
  name = name.substr(name.rfind('/') + 1);
  static constexpr std::string_view ending = ".pack";
  if (name.size() <= ending.size() || name.size() > 40 || name.compare(name.size() - ending.size(), ending.size(), ending) != 0) return "";
  const bool plain = std::all_of(name.begin(), name.end() - ending.size(), [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
  });
  return plain ? name : "";
}

// Downloads the address into a file. False, with why, if it didn't all arrive.
bool download(const std::string &url, const char *into, std::string &why) {
  esp_http_client_config_t config{};
  config.url = url.c_str();
  config.timeout_ms = 10000;
  config.crt_bundle_attach = esp_crt_bundle_attach;
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> client(esp_http_client_init(&config), esp_http_client_cleanup);
  if (!client) return why = "the address isn't one the knob can fetch", false;

  esp_err_t err = esp_http_client_open(client.get(), 0);
  if (err != ESP_OK) return why = std::string("it couldn't be reached (") + esp_err_to_name(err) + ")", false;
  // Closed on every way out of here. The client is cleaned up after it, being declared first.
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> open(client.get(), esp_http_client_close);
  if (esp_http_client_fetch_headers(client.get()) < 0) return why = "its server didn't answer properly", false;
  const int status = esp_http_client_get_status_code(client.get());
  if (status != 200) return why = "its server answered " + std::to_string(status), false;

  const File file(fopen(into, "wb"), fclose);
  if (!file) return why = "the card couldn't be written to", false;

  // The card is written in big pieces, from memory its driver can use as it is.
  size_t piece = 64 * 1024;
  std::unique_ptr<char, void (*)(void *)> chunk(static_cast<char *>(heap_caps_malloc(piece, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)), heap_caps_free);
  if (!chunk) {
    piece = 4096;
    chunk.reset(static_cast<char *>(heap_caps_malloc(piece, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)));
    ESP_LOGW(tag, "There was no memory for big pieces: the card is written 4 KB at a time, which is slow");
  }
  if (!chunk) return why = "there was no memory to fetch it with", false;

  // Where the time goes is said at the end: the Wi-Fi and the card are both suspects when it is slow.
  int64_t fetching = 0, writing = 0, mark = esp_timer_get_time();
  const auto lap = [&](int64_t &total) {
    const int64_t now = esp_timer_get_time();
    total += now - mark;
    mark = now;
  };
  size_t size = 0, told = 0;
  const auto tell = [&] { ESP_LOGI(tag, "%u KB arrived: %lld ms fetching, %lld ms writing the card", static_cast<unsigned>(size / 1024), fetching / 1000, writing / 1000); };
  while (true) {
    const int got = esp_http_client_read(client.get(), chunk.get(), piece);
    lap(fetching);
    if (got < 0) return why = "the fetch broke off", false;
    if (got == 0) break;
    if (fwrite(chunk.get(), 1, got, file.get()) != static_cast<size_t>(got)) return why = "the card is full, or couldn't be written to", false;
    lap(writing);
    size += got;
    if (size - told >= 4 * 1024 * 1024) told = size, tell();
  }
  tell();
  if (!esp_http_client_is_complete_data_received(client.get())) return why = "the fetch broke off", false;
  return true;
}

}  // namespace

bool fetch(const std::string &url, std::string &news) {
  const std::string name = name_in(url);
  if (name.empty()) {
    news = "Not fetched: the address must end in a pack's name, such as yule.pack.";
    return false;
  }
  const bool console = name == "console.pack";
  const std::string path = console ? name : "games/" + name;

  mkdir((std::string(board::card_root) + "/games").c_str(), 0775);  // Already there, on all but a new card.
  const std::string arrival = board::arrival(path);
  std::string why;
  if (!download(url, arrival.c_str(), why)) {
    remove(arrival.c_str());
    news = "Not fetched: " + why + ".";
    return false;
  }

  // What arrived must be a whole pack with the right things in it, or the one on the card stays.
  engine::Pack pack;
  size_t size = 0;
  {
    const File file(fopen(arrival.c_str(), "rb"), fclose);
    const bool whole = file && pack.open([&](uint64_t offset, size_t length, uint8_t *into) {
      return fseek(file.get(), static_cast<long>(offset), SEEK_SET) == 0 && fread(into, 1, length, file.get()) == length;
    });
    if (whole) fseek(file.get(), 0, SEEK_END), size = ftell(file.get());
  }
  const bool right = console ? pack.find("web/index.html") || pack.find("web/index.html.gz") : pack.find("game.wasm") && pack.find("title");
  if (!right) {
    remove(arrival.c_str());
    news = "Not fetched: what is at that address is not a " + std::string(console ? "pack of the console's pages" : "game pack") + ".";
    return false;
  }

  board::card_arrived(path);
  news = "Fetched " + name + ", " + std::to_string(size / 1024) + " KB. The knob's log says when it is in place.";
  ESP_LOGI(tag, "%s", news.c_str());
  return true;
}

}  // namespace packs
