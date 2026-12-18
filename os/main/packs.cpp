// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "packs.h"

#include <algorithm>
#include <cstdio>
#include <memory>
#include <sys/stat.h>
#include <vector>
#include "../../engine/card.h"
#include "../../engine/pack.h"
#include "../../engine/release.h"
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

}  // namespace

esp_http_client_config_t request(const char *url) {
  esp_http_client_config_t config{};
  config.url = url;
  config.timeout_ms = 10000;
  config.crt_bundle_attach = esp_crt_bundle_attach;
  config.buffer_size = 4096;
  config.buffer_size_tx = 4096;
  return config;
}

bool allowed(const std::string &url) {
#ifdef CONFIG_ESP_HTTPS_OTA_ALLOW_HTTP
  return true;
#else
  return engine::release::trusted(url);
#endif
}

bool download(const std::string &url, const char *into, std::string &why, const std::function<void(size_t)> &arrived) {
  if (!allowed(url)) return why = "this knob fetches only from an https address, or a 10.x one on its own network", false;
  const esp_http_client_config_t config = request(url.c_str());
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> client(esp_http_client_init(&config), esp_http_client_cleanup);
  if (!client) return why = "the address isn't one the knob can fetch", false;
  // Closed on every way out of here, which does no harm to one that never opened. The client
  // is cleaned up after it, being declared first.
  const std::unique_ptr<esp_http_client, esp_err_t (*)(esp_http_client_handle_t)> open(client.get(), esp_http_client_close);

  // A server may say the file is somewhere else, as a GitHub release does twice. Opened this
  // way the client doesn't go there by itself, as it does for the firmware.
  constexpr int most_hops = 5;
  int status = 0;
  for (int hop = 0;; ++hop) {
    const esp_err_t err = esp_http_client_open(client.get(), 0);
    if (err != ESP_OK) return why = std::string("it couldn't be reached (") + esp_err_to_name(err) + ")", false;
    if (esp_http_client_fetch_headers(client.get()) < 0) return why = "its server didn't answer properly", false;
    status = esp_http_client_get_status_code(client.get());
    if (status != 301 && status != 302 && status != 303 && status != 307 && status != 308) break;
    if (hop == most_hops) return why = "its address led on to another too many times", false;

    char rest[256];  // What the server said besides, which is in the way of the next request.
    while (esp_http_client_read(client.get(), rest, sizeof rest) > 0) {}
    if (esp_http_client_set_redirection(client.get()) != ESP_OK) return why = "its address led on to one the knob won't follow", false;
    // Closed early, to open again at the new address. The guard above closes the last.
    esp_http_client_close(client.get());
  }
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
    if (arrived) arrived(got);
    if (size - told >= 4 * 1024 * 1024) told = size, tell();
  }
  tell();
  if (!esp_http_client_is_complete_data_received(client.get())) return why = "the fetch broke off", false;
  return true;
}

bool fetch(const std::string &url, std::string &news) {
  std::string path;
  if (!stage(url, news, path)) return false;
  board::card_arrived(path);
  return true;
}

bool stage(const std::string &url, std::string &news, std::string &path, const std::function<void(size_t)> &arrived) {
  const std::string name = name_in(url);
  if (name.empty()) {
    news = "Not fetched: the address must end in a pack's name, such as yule.pack.";
    return false;
  }
  // A pack's place on the card is said by its name: the console's, the film's, or a game's.
  const std::string film = engine::Card::film;
  const bool console = name == "console.pack", asset = "assets/" + name == film;
  path = console ? name : asset ? film : "games/" + name;

  // Already there, on all but a new card.
  mkdir((std::string(board::card_root) + "/" + (asset ? "assets" : "games")).c_str(), 0775);
  const std::string arrival = board::arrival(path);
  std::string why;
  if (!download(url, arrival.c_str(), why, arrived)) {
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
  const bool right = console ? pack.find("web/index.html") || pack.find("web/index.html.gz")
                     : asset ? pack.find("emit.bin") && pack.find("version")
                             : pack.find("game.wasm") && pack.find("title");
  if (!right) {
    remove(arrival.c_str());
    news = "Not fetched: what is at that address is not a " + std::string(console ? "pack of the console's pages" : asset ? "pack of the film" : "game pack") + ".";
    return false;
  }

  news = "Fetched " + name + ", " + std::to_string(size / 1024) + " KB. The knob's log says when it is in place.";
  ESP_LOGI(tag, "%s", news.c_str());
  return true;
}

}  // namespace packs
