// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "settings.h"

#include <cstring>
#include <string>
#include "../../engine/guide.h"
#include "../../engine/picture.h"
#include "../../engine/quoted.h"
#include "config.h"
#include "esp_log.h"
#include "phones.h"

namespace settings {
namespace {

// The firmware's own page, built in from settings.html (CMakeLists.txt). It ends with a zero.
extern const char own_start[] asm("_binary_settings_html_start");
extern const char own_end[] asm("_binary_settings_html_end");
extern const char about_start[] asm("_binary_about_html_start");
extern const char about_end[] asm("_binary_about_html_end");
extern const char help_start[] asm("_binary_help_html_start");
extern const char help_end[] asm("_binary_help_html_end");

constexpr char skin_pack[] = "console.pack";

// The key the request came with: ?k=...
std::string key_of(httpd_req_t *req) {
  char query[128] = "", key[32] = "";  // Room for a pack's name beside the key (pack()).
  if (httpd_req_get_url_query_str(req, query, sizeof query) == ESP_OK) httpd_query_key_value(query, "k", key, sizeof key);
  return key;
}

// Answers what the page posted, in words for the person.
esp_err_t answer(httpd_req_t *req, const std::string &answer, bool accepted) {
  httpd_resp_set_hdr(req, "Connection", "close");
  httpd_resp_set_type(req, "text/plain");
  if (!accepted) httpd_resp_set_status(req, "409 Conflict");
  return httpd_resp_send(req, answer.data(), answer.size());
}

// Sends a page: its skin from the console's pack if there is one and the address doesn't say
// ?plain, and otherwise the firmware's own, which ends with a zero that isn't sent.
esp_err_t skinned(httpd_req_t *req, const char *skin, const char *start, const char *end) {
  char query[64] = "";
  httpd_req_get_url_query_str(req, query, sizeof query);
  const bool plain = std::strcmp(query, "plain") == 0 || std::strncmp(query, "plain&", 6) == 0 || std::strstr(query, "&plain") != nullptr;

  esp_err_t sent;
  if (!plain && phones::send_page(req, skin_pack, skin, sent)) return sent;
  httpd_resp_set_hdr(req, "Connection", "close");
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, start, end - start - 1);
}

esp_err_t page(httpd_req_t *req) { return skinned(req, "/config/index.html", own_start, own_end); }
esp_err_t about(httpd_req_t *req) { return skinned(req, "/about/index.html", about_start, about_end); }
esp_err_t help(httpd_req_t *req) { return skinned(req, "/help/index.html", help_start, help_end); }

// The knob's first instructions, as its own screen shows them, for the help page.
esp_err_t help_steps(httpd_req_t *req) {
  std::string json = "[";
  for (const engine::Step &step : engine::what_next)
    json += std::string(json.size() > 1 ? "," : "") + "{\"heading\":" + engine::quoted(step.heading) + ",\"words\":" + engine::quoted(step.words) + "}";
  json += "]";
  httpd_resp_set_hdr(req, "Connection", "close");
  httpd_resp_set_type(req, "application/json");
  return httpd_resp_send(req, json.data(), json.size());
}

esp_err_t state(httpd_req_t *req) {
  const std::string json = config::state(key_of(req));
  httpd_resp_set_hdr(req, "Connection", "close");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  httpd_resp_set_type(req, "application/json");
  return httpd_resp_send(req, json.data(), json.size());
}

// One of a skin's files: /config/<file> is web/config/<file> in the console's pack, and /help/<file>
// is web/help/<file>. /kit/<file> is web/kit/<file>: React and the kit, which every page asks
// for whatever game's pack its own files come from (docs/look-and-feel.md).
esp_err_t skin_file(httpd_req_t *req) {
  std::string path(req->uri);
  path.resize(std::min(path.find('?'), path.size()));
  esp_err_t sent;
  if (phones::send_page(req, skin_pack, path, sent)) return sent;
  return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Not in the skin");
}

esp_err_t change(httpd_req_t *req) {
  std::string body;
  if (!phones::receive(req, 1024, body)) return ESP_FAIL;
  bool accepted;
  return answer(req, config::post(body, accepted), accepted);
}

// The welcome's picture, which is too big to go as JSON.
esp_err_t welcome(httpd_req_t *req) {
  std::string body;
  if (!phones::receive(req, engine::picture_bytes, body)) return ESP_FAIL;
  bool accepted;
  return answer(req, config::welcome_picture(key_of(req), body, accepted), accepted);
}

// The networks the knob can hear, which it listens for now: a JSON list, or words if it can't.
esp_err_t networks(httpd_req_t *req) {
  bool accepted;
  const std::string said = config::networks(key_of(req), accepted);
  if (!accepted) return answer(req, said, false);
  httpd_resp_set_hdr(req, "Connection", "close");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  httpd_resp_set_type(req, "application/json");
  return httpd_resp_send(req, said.data(), said.size());
}

// A pack sent from the phone that has it. It is far too big to hold, so it goes to the card
// as it comes.
esp_err_t pack(httpd_req_t *req) {
  char query[128] = "", name[48] = "";
  if (httpd_req_get_url_query_str(req, query, sizeof query) == ESP_OK) httpd_query_key_value(query, "name", name, sizeof name);
  const auto read = [req](char *into, size_t room) {
    int got;
    do got = httpd_req_recv(req, into, room);
    while (got == HTTPD_SOCK_ERR_TIMEOUT);
    return got;
  };
  bool accepted;
  return answer(req, config::pack_file(key_of(req), name, req->content_len, read, accepted), accepted);
}

}  // namespace

void serve(httpd_handle_t server) {
  // The first address that matches is the one used, so the exact ones come before the pattern.
  static const struct {
    const char *uri;
    httpd_method_t method;
    esp_err_t (*handler)(httpd_req_t *);
  } addresses[] = {{"/config", HTTP_GET, page},      {"/config/state", HTTP_GET, state}, {"/config/networks", HTTP_GET, networks},
                   {"/config/*", HTTP_GET, skin_file},
                   {"/config", HTTP_POST, change},   {"/config/welcome", HTTP_POST, welcome}, {"/config/pack", HTTP_POST, pack},
                   {"/about", HTTP_GET, about},
                   {"/help", HTTP_GET, help},        {"/help/steps", HTTP_GET, help_steps}, {"/help/*", HTTP_GET, skin_file},
                   {"/kit/*", HTTP_GET, skin_file}};
  for (const auto &address : addresses) {
    httpd_uri_t uri{};
    uri.uri = address.uri;
    uri.method = address.method;
    uri.handler = address.handler;
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &uri));
  }
}

}  // namespace settings
