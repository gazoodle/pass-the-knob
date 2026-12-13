// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
#include "phones.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unistd.h>
#include "board.h"
#include "diag.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "config.h"
#include "wifi.h"

namespace phones {
namespace {

const char *const tag = "phones";

// The longest message a phone may send. Longer, and its connection is closed.
constexpr size_t longest_message = 4096;
// Pages and pictures are served from this folder on the card.
// ponytail: a fixed folder until storage/ says how a game pack is laid out.
constexpr char pages[] = "/web";

httpd_handle_t server = nullptr;

// Which socket each phone is on. The server's task and the engine's both use it.
std::mutex lock;
std::map<int, int> sockets;  // By phone.
int next_phone = 1;          // A number is never handed out twice.

int phone_on(int socket) {
  for (const auto &[phone, its_socket] : sockets)
    if (its_socket == socket) return phone;
  return 0;
}

// A phone's WebSocket has opened. The server calls this, not socket_handler, when it has
// answered the handshake, and only because CONFIG_HTTPD_WS_POST_HANDSHAKE_CB_SUPPORT is set:
// without that it tells nobody, which is how phones went unnoticed until 2026-12-12.
esp_err_t socket_opened(httpd_req_t *req) {
  int phone;
  {
    const std::lock_guard<std::mutex> guard(lock);
    phone = next_phone++;
    sockets[phone] = httpd_req_to_sockfd(req);
  }
  ESP_LOGI(tag, "Phone %d connected", phone);
  board::phone_joined(phone);
  return ESP_OK;
}

// Each frame a phone sends.
esp_err_t socket_handler(httpd_req_t *req) {
  const int socket = httpd_req_to_sockfd(req);

  httpd_ws_frame_t frame{};
  esp_err_t err = httpd_ws_recv_frame(req, &frame, 0);  // Only its length and kind.
  if (err != ESP_OK) return err;
  if (frame.len > longest_message) {
    ESP_LOGW(tag, "A message of %u bytes is too long: closing that connection", static_cast<unsigned>(frame.len));
    return ESP_FAIL;
  }

  auto message = std::make_unique<std::string>(frame.len, '\0');
  frame.payload = reinterpret_cast<uint8_t *>(message->data());
  if (frame.len > 0) {
    err = httpd_ws_recv_frame(req, &frame, frame.len);
    if (err != ESP_OK) return err;
  }
  if (frame.type != HTTPD_WS_TYPE_TEXT) return ESP_OK;

  int phone;
  {
    const std::lock_guard<std::mutex> guard(lock);
    phone = phone_on(socket);
  }
  if (phone != 0) board::phone_said(phone, std::move(message));
  return ESP_OK;
}

// Every connection the server closes comes through here, pages and phones alike.
void closed(httpd_handle_t, int socket) {
  int phone;
  {
    const std::lock_guard<std::mutex> guard(lock);
    phone = phone_on(socket);
    sockets.erase(phone);
  }
  if (phone != 0) {  // Not a page's connection, and not a phone the engine dropped.
    ESP_LOGI(tag, "Phone %d has gone", phone);
    board::phone_gone(phone);
  }
  close(socket);
}

// The knob's own page, shown when the card has none. It holds a phone's connection open, so it
// can say whether the knob is still there.
std::string own_page() {
  return std::string(
             "<!DOCTYPE html><html><head><meta name=viewport content='width=device-width'><title>Pass the Knob</title></head>"
             "<body style='font-family:sans-serif;overflow-wrap:anywhere'><h1>Pass the Knob</h1>"
             "<p id=state>Connecting to the knob...</p><p>There are no games on the knob's card yet.</p>") +
         (wifi::network().empty()
              ? "<p>The knob plays as it is. In <a href=/config>its settings</a> it can be given your home Wi-Fi, which "
                "it needs only to fetch its updates.</p>"
              : "<p>To change the knob's settings, twist the knob to its last page and scan the settings code there.</p>") +
         "<p><a href=/log>The knob's log</a></p>"
         "<script>const ws=new WebSocket('ws://'+location.host+'/ws');"
         "ws.onopen=()=>state.textContent='Connected to the knob.';"
         "ws.onclose=()=>state.textContent='The connection to the knob has closed. Load this page again to reconnect.'"
         "</script></body></html>";
}

const char *type_of(const std::string &path) {
  static constexpr struct {
    const char *ending, *type;
  } types[] = {{".html", "text/html"},      {".js", "text/javascript"}, {".css", "text/css"},
               {".json", "application/json"}, {".png", "image/png"},      {".jpg", "image/jpeg"},
               {".webp", "image/webp"},     {".svg", "image/svg+xml"},  {".ico", "image/x-icon"},
               {".wasm", "application/wasm"}, {".mp3", "audio/mpeg"}};
  for (const auto &entry : types) {
    const size_t length = std::strlen(entry.ending);
    if (path.size() >= length && path.compare(path.size() - length, length, entry.ending) == 0) return entry.type;
  }
  return "application/octet-stream";
}

// Sends a file from the card's web folder.
// ponytail: the path is used as it comes, so a name with a space or an accent (%20 in the URL)
// isn't found. Decode it when a page needs one.
esp_err_t file_handler(httpd_req_t *req) {
  std::string path(req->uri);
  path.resize(std::min(path.find('?'), path.size()));
  if (path.find("..") != std::string::npos) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "No");
  const bool home = path == "/";
  if (home) path = "/index.html";

  // A browser would otherwise hold its connection open, and there are only so many.
  httpd_resp_set_hdr(req, "Connection", "close");

  const std::string full = std::string(board::card_root) + pages + path;
  const std::unique_ptr<FILE, int (*)(FILE *)> file(fopen(full.c_str(), "rb"), fclose);
  if (!file) {
    if (!home) {
      ESP_LOGW(tag, "No %s on the card", full.c_str());
      return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Not on the card");
    }
    const std::string page = own_page();
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, page.data(), page.size());
  }

  httpd_resp_set_type(req, type_of(path));
  static char chunk[4096];  // The server handles one request at a time.
  for (size_t got; (got = fread(chunk, 1, sizeof chunk, file.get())) > 0;) {
    if (httpd_resp_send_chunk(req, chunk, got) != ESP_OK) {
      ESP_LOGW(tag, "Sending %s broke off", full.c_str());
      return ESP_FAIL;
    }
  }
  return httpd_resp_send_chunk(req, nullptr, 0);
}

esp_err_t log_handler(httpd_req_t *req) {
  const std::string report = diag::report();
  httpd_resp_set_hdr(req, "Connection", "close");
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_send(req, report.data(), report.size());
}

esp_err_t config_page(httpd_req_t *req) {
  // The key, if the address has one: /config?k=...
  char query[64] = "", key[32] = "";
  if (httpd_req_get_url_query_str(req, query, sizeof query) == ESP_OK) httpd_query_key_value(query, "k", key, sizeof key);

  const std::string page = config::page(key);
  httpd_resp_set_hdr(req, "Connection", "close");
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, page.data(), page.size());
}

esp_err_t config_post(httpd_req_t *req) {
  constexpr size_t longest = 1024;
  if (req->content_len > longest) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Too long");
  std::string body(req->content_len, '\0');
  for (size_t have = 0; have < body.size();) {
    const int got = httpd_req_recv(req, body.data() + have, body.size() - have);
    if (got == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (got <= 0) return ESP_FAIL;
    have += got;
  }

  bool accepted;
  const std::string answer = config::post(body, accepted);
  httpd_resp_set_hdr(req, "Connection", "close");
  httpd_resp_set_type(req, "text/plain");
  if (!accepted) httpd_resp_set_status(req, "409 Conflict");
  return httpd_resp_send(req, answer.data(), answer.size());
}

void start_server() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.max_open_sockets = CONFIG_LWIP_MAX_SOCKETS - 3;  // The server keeps three for itself.
  config.stack_size = 8192;
  config.uri_match_fn = httpd_uri_match_wildcard;
  config.close_fn = closed;
  ESP_ERROR_CHECK(httpd_start(&server, &config));

  httpd_uri_t socket{};
  socket.uri = "/ws";
  socket.method = HTTP_GET;
  socket.handler = socket_handler;
  socket.is_websocket = true;
  socket.ws_post_handshake_cb = socket_opened;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &socket));

  httpd_uri_t log{};
  log.uri = "/log";
  log.method = HTTP_GET;
  log.handler = log_handler;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &log));

  httpd_uri_t config_get{};
  config_get.uri = "/config";
  config_get.method = HTTP_GET;
  config_get.handler = config_page;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &config_get));

  httpd_uri_t config_send{};
  config_send.uri = "/config";
  config_send.method = HTTP_POST;
  config_send.handler = config_post;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &config_send));

  httpd_uri_t files{};
  files.uri = "/*";
  files.method = HTTP_GET;
  files.handler = file_handler;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &files));
}

// A message on its way to the server's task, which is the one that may write to a socket.
struct Outgoing {
  int phone, socket;
  std::string message;
};

void deliver(void *arg) {
  const std::unique_ptr<Outgoing> outgoing(static_cast<Outgoing *>(arg));
  {
    // The phone may have gone, and its socket been given to someone else, since this was queued.
    const std::lock_guard<std::mutex> guard(lock);
    const auto found = sockets.find(outgoing->phone);
    if (found == sockets.end() || found->second != outgoing->socket) return;
  }

  httpd_ws_frame_t frame{};
  frame.type = HTTPD_WS_TYPE_TEXT;
  frame.payload = reinterpret_cast<uint8_t *>(outgoing->message.data());
  frame.len = outgoing->message.size();
  const esp_err_t err = httpd_ws_send_frame_async(server, outgoing->socket, &frame);
  if (err != ESP_OK) ESP_LOGW(tag, "Couldn't send to phone %d: %s", outgoing->phone, esp_err_to_name(err));
}

}  // namespace

void start() {
  wifi::start();
  start_server();
}

bool send(int phone, std::string_view message) {
  int socket;
  {
    const std::lock_guard<std::mutex> guard(lock);
    const auto found = sockets.find(phone);
    if (found == sockets.end()) return false;
    socket = found->second;
  }

  auto outgoing = std::make_unique<Outgoing>(Outgoing{phone, socket, std::string(message)});
  const esp_err_t err = httpd_queue_work(server, deliver, outgoing.get());
  if (err != ESP_OK) {
    ESP_LOGE(tag, "Couldn't queue a message for phone %d: %s", phone, esp_err_to_name(err));
    return false;
  }
  outgoing.release();  // deliver() has it now.
  return true;
}

void drop(int phone) {
  int socket;
  {
    const std::lock_guard<std::mutex> guard(lock);
    const auto found = sockets.find(phone);
    if (found == sockets.end()) return;
    socket = found->second;
    sockets.erase(found);
  }
  ESP_LOGI(tag, "Phone %d is dropped", phone);
  httpd_sess_trigger_close(server, socket);
}

}  // namespace phones
