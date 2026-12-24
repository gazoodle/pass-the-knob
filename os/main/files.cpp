// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "files.h"

#include <dirent.h>
#include <algorithm>
#include <sys/stat.h>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>
#include "../../engine/picture.h"
#include "board.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "phones.h"
#include "sdkconfig.h"

namespace files {
namespace {

#ifdef CONFIG_KNOB_DEV
const char *const tag = "files";

// Every file on the card, a line each: its size in bytes, a tab, and its path from the root.
// A folder that can't be opened is said, so that nothing is left out quietly.
esp_err_t list(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/plain; charset=utf-8");
  const std::lock_guard<std::mutex> guard(phones::card());  // Nothing arrives while it is read.

  std::vector<std::string> folders{""};
  while (!folders.empty()) {
    const std::string folder = folders.back();
    folders.pop_back();
    const std::string full = std::string(board::card_root) + folder;
    const std::unique_ptr<DIR, int (*)(DIR *)> open(opendir(full.c_str()), closedir);
    if (!open) {
      httpd_resp_sendstr_chunk(req, ("?\t" + folder + "/ couldn't be opened\n").c_str());
      continue;
    }
    std::string lines;
    for (const dirent *entry = readdir(open.get()); entry; entry = readdir(open.get())) {
      const std::string path = folder + "/" + entry->d_name;
      struct stat about {};
      if (entry->d_type == DT_DIR) folders.push_back(path);
      else if (stat((std::string(board::card_root) + path).c_str(), &about) == 0) lines += std::to_string(about.st_size) + "\t" + path + "\n";
      else lines += "?\t" + path + "\n";
    }
    if (!lines.empty() && httpd_resp_sendstr_chunk(req, lines.c_str()) != ESP_OK) return ESP_FAIL;
  }
  return httpd_resp_sendstr_chunk(req, nullptr);
}

// The path a request names after /card, with its %20s and the like turned back into characters.
std::string path_of(httpd_req_t *req) {
  std::string_view uri = req->uri;
  uri = uri.substr(0, uri.find('?')).substr(5);  // Past "/card".
  std::string path;
  for (size_t at = 0; at < uri.size(); ++at) {
    if (uri[at] == '%' && at + 2 < uri.size() && isxdigit(uri[at + 1]) && isxdigit(uri[at + 2])) {
      path += static_cast<char>(strtol(std::string(uri.substr(at + 1, 2)).c_str(), nullptr, 16));
      at += 2;
    } else {
      path += uri[at];
    }
  }
  return path;
}

esp_err_t file(httpd_req_t *req) {
  const std::string path = path_of(req);
  if (path.empty() || path == "/") return list(req);
  if (path.find("..") != std::string::npos) return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Not on the card");

  const std::lock_guard<std::mutex> guard(phones::card());
  const std::unique_ptr<FILE, int (*)(FILE *)> open(fopen((std::string(board::card_root) + path).c_str(), "rb"), fclose);
  if (!open) return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Not on the card");

  httpd_resp_set_type(req, "application/octet-stream");
  std::vector<char> chunk(16384);
  size_t sent = 0;
  // Where the time goes is said at the end: the card and the Wi-Fi are both suspects when it is slow.
  int64_t reading = 0, sending = 0, mark = esp_timer_get_time();
  const auto lap = [&](int64_t &total) {
    const int64_t now = esp_timer_get_time();
    total += now - mark;
    mark = now;
  };
  for (size_t got; (got = fread(chunk.data(), 1, chunk.size(), open.get())) > 0; sent += got) {
    lap(reading);
    const esp_err_t err = httpd_resp_send_chunk(req, chunk.data(), got);
    lap(sending);
    if (err != ESP_OK) {
      ESP_LOGW(tag, "Sending %s stopped after %u bytes: whoever asked went away", path.c_str(), static_cast<unsigned>(sent));
      return ESP_FAIL;
    }
  }
  ESP_LOGI(tag, "Sent %s, %u KB: %lld ms reading the card, %lld ms sending", path.c_str(), static_cast<unsigned>(sent / 1024), reading / 1000,
           sending / 1000);
  if (ferror(open.get())) {
    // The length was not promised, so the only way to say it is short is to break off.
    ESP_LOGE(tag, "Reading %s failed after %u bytes", path.c_str(), static_cast<unsigned>(sent));
    return ESP_FAIL;
  }
  return httpd_resp_send_chunk(req, nullptr, 0);
}

// Removes a file from the card, or a folder with everything in it. With no path it removes
// everything on the card, which leaves a knob with no games and no pages until they are sent again.
esp_err_t erase(httpd_req_t *req) {
  std::string path = path_of(req);
  if (path == "/") path.clear();
  if (path.find("..") != std::string::npos) return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Not on the card");

  const std::lock_guard<std::mutex> guard(phones::card());
  const bool gone = board::erase(path);
  ESP_LOGW(tag, "Asked to remove %s from the card: %s", path.empty() ? "everything" : path.c_str(), gone ? "it is gone" : "some of it is still there");
  if (!gone) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Some of it couldn't be removed");
  return httpd_resp_sendstr(req, "Removed.\n");
}

// A picture for the knob's dev page, or nothing, to take one away.
esp_err_t dev_picture(httpd_req_t *req) {
  const std::string name = path_of(req).substr(std::string_view(engine::dev_folder).size() + 2);
  if (name.empty() || name.size() > 40 || name.find('/') != std::string::npos || name.find("..") != std::string::npos)
    return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Give the picture a plain name of up to 40 characters");
  std::string body;
  if (!phones::receive(req, engine::picture_bytes, body)) return ESP_FAIL;
  if (!body.empty() && body.size() != engine::picture_bytes)
    return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "That isn't a whole screen: 360 by 360, two bytes a pixel");
  if (!board::put(std::string(engine::dev_folder) + "/" + name, body))
    return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "The card couldn't be written to");
  ESP_LOGI(tag, "%s %s the dev page", name.c_str(), body.empty() ? "is taken off" : "is on");
  return httpd_resp_sendstr(req, body.empty() ? "Taken away.\n" : "On the knob's dev page.\n");
}

// What tools/sim's dial takes, for this one (board::dial()).
esp_err_t dial(httpd_req_t *req) {
  auto command = std::make_unique<std::string>();
  if (!phones::receive(req, 64, *command)) return ESP_FAIL;
  ESP_LOGI(tag, "A computer told the dial: %s", command->c_str());
  if (!board::dial(std::move(command))) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "The knob is too busy to take it");
  return httpd_resp_sendstr(req, "Told.\n");
}

// The knob's screen as the engine last drew it, as a picture a browser shows: the frame as it
// lies, 16 bits a pixel from the top row down, behind a header that says so.
esp_err_t dial_picture(httpd_req_t *req) {
  const engine::Frame *frame = board::shown();
  if (!frame) return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Nothing has been drawn yet");

  constexpr uint32_t side = engine::screen_size, pixels = side * side * 2, header = 14 + 40 + 12;
  const auto four = [](uint32_t value) { return std::string{char(value), char(value >> 8), char(value >> 16), char(value >> 24)}; };
  // A file header, then an info header of 40 bytes: a negative height is top row first, one
  // plane, 16 bits, compression 3 for "the masks follow", which are red, green and blue.
  const std::string head = "BM" + four(header + pixels) + four(0) + four(header) + four(40) + four(side) + four(-side) + four(1 | 16 << 16) +
                           four(3) + four(pixels) + four(2835) + four(2835) + four(0) + four(0) + four(0xF800) + four(0x07E0) + four(0x001F);

  httpd_resp_set_type(req, "image/bmp");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  if (httpd_resp_send_chunk(req, head.data(), head.size()) != ESP_OK) return ESP_FAIL;
  const char *bytes = reinterpret_cast<const char *>(frame->data());
  for (uint32_t sent = 0, piece = 16384; sent < pixels; sent += piece)
    if (httpd_resp_send_chunk(req, bytes + sent, std::min(piece, pixels - sent)) != ESP_OK) return ESP_FAIL;
  return httpd_resp_send_chunk(req, nullptr, 0);
}
#endif

}  // namespace

void serve([[maybe_unused]] httpd_handle_t server) {
#ifdef CONFIG_KNOB_DEV
  httpd_uri_t uri{};
  uri.uri = "/card*";
  uri.method = HTTP_GET;
  uri.handler = file;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &uri));

  httpd_uri_t remove{};
  remove.uri = "/card*";
  remove.method = HTTP_DELETE;
  remove.handler = erase;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &remove));

  httpd_uri_t post{};
  post.uri = "/card/dev/*";
  post.method = HTTP_POST;
  post.handler = dev_picture;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &post));

  httpd_uri_t told{};
  told.uri = "/dial";
  told.method = HTTP_POST;
  told.handler = dial;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &told));

  httpd_uri_t picture{};
  picture.uri = "/dial.bmp";
  picture.method = HTTP_GET;
  picture.handler = dial_picture;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &picture));
#endif
}

}  // namespace files
