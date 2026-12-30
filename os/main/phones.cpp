// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "phones.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <set>
#include <memory>
#include <mutex>
#include <string>
#include <unistd.h>
#include "../../engine/faces.h"
#include "../../engine/pack.h"
#include "board.h"
#include "clone.h"
#include "diag.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "files.h"
#include "link.h"
#include "settings.h"
#include "provenance.h"
#include "wifi.h"

namespace phones {
namespace {

const char *const tag = "phones";

// The longest message a phone may send. Longer, and its connection is closed.
constexpr size_t longest_message = engine::longest_said;
httpd_handle_t server = nullptr;

// The pack the pages come from (storage/README.md), which the engine chooses with serve().
// The engine's task sets these and the server's task reads them.
std::mutex pages_lock;
std::string pages_path;  // On this computer's side of the card: "/sd/games/yule.pack".
engine::Pack pages;
// Held while a file from a pack is being sent, and by whoever replaces a pack on the card,
// so a pack is never swapped under a page that is half sent.
std::mutex card_lock;

using File = std::unique_ptr<FILE, int (*)(FILE *)>;

bool read_at(FILE *file, uint64_t offset, size_t size, uint8_t *into) {
  return fseek(file, static_cast<long>(offset), SEEK_SET) == 0 && fread(into, 1, size, file) == size;
}

// Which socket each phone is on. The server's task and the engine's both use it.
std::mutex lock;
std::map<int, int> sockets;  // By phone.
std::set<int> behind;        // Sockets to close, because a message found no room (the outbox, below).
std::set<int> asked;         // Sockets the server has been asked to close, until they are.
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
  ESP_LOGI(tag, "Phone %d connected%s", phone, diag::Heap().words);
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
    behind.erase(socket);
    asked.erase(socket);
  }
  if (phone != 0) {  // Not a page's connection, and not a phone the engine dropped.
    ESP_LOGI(tag, "Phone %d has gone%s", phone, diag::Heap().words);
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
             "<p id=state>Connecting to the knob...</p><p><a href=/help style='display:inline-block;padding:.7em 1.4em;border-radius:.6em;"
             "background:#ffc440;color:#1b1300;font-weight:bold;text-decoration:none'>Help</a></p><p>The knob's card has no pages for this yet. They are fetched "
             "from the knob's settings.</p>") +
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

// Where web/<path> is in a pack: as it is, or compressed, which the phone is then told.
bool find_page(const engine::Pack &pack, const std::string &path, engine::Pack::File &entry, bool &compressed) {
  for (const char *ending : {".gz", ""}) {
    const engine::Pack::File *file = pack.find("web" + path + ending);
    if (!file) continue;
    entry = *file;
    compressed = ending[0] != 0;
    return true;
  }
  return false;
}

// Sends a file out of a pack as the answer to a request. Called with card_lock held.
esp_err_t send_entry(httpd_req_t *req, const std::string &from, const engine::Pack::File &entry, bool compressed, const std::string &path) {
  const File file(fopen(from.c_str(), "rb"), fclose);
  if (!file || fseek(file.get(), static_cast<long>(entry.offset), SEEK_SET) != 0) {
    ESP_LOGE(tag, "Couldn't open %s to send %s", from.c_str(), path.c_str());
    return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "The pack couldn't be read");
  }

  httpd_resp_set_type(req, type_of(path));
  if (compressed) httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
  // A page's own files have a name that changes when they do, so a phone keeps them and is
  // sent them once. The page itself is asked for every time, as it is what names them.
  httpd_resp_set_hdr(req, "Cache-Control", path.find("/assets/") != std::string::npos ? "max-age=31536000, immutable" : "no-cache");

  static char chunk[4096];  // The server handles one request at a time.
  for (size_t left = entry.size; left > 0;) {
    const size_t got = fread(chunk, 1, std::min(left, sizeof chunk), file.get());
    if (got == 0 || httpd_resp_send_chunk(req, chunk, got) != ESP_OK) {
      ESP_LOGW(tag, "Sending %s broke off", path.c_str());
      return ESP_FAIL;
    }
    left -= got;
  }
  return httpd_resp_send_chunk(req, nullptr, 0);
}

// Sends a file from the web folder of the pack being served.
// ponytail: the path is used as it comes, so a name with a space or an accent (%20 in the URL)
// isn't found. Decode it when a page needs one.
esp_err_t file_handler(httpd_req_t *req) {
  std::string path(req->uri);
  path.resize(std::min(path.find('?'), path.size()));
  const bool home = path == "/";
  if (home) path = "/index.html";

  // A browser would otherwise hold its connection open, and there are only so many.
  httpd_resp_set_hdr(req, "Connection", "close");

  // ponytail: a pack that arrives while a page is being sent waits for the page on the engine's
  // task. A phone that takes more than ten seconds over it would bring the watchdog. Give each
  // pack a new file name and delete the old one later, if that is ever seen.
  const std::lock_guard<std::mutex> sending(card_lock);
  std::string from;
  engine::Pack::File entry{};
  bool found, compressed = false;
  {
    const std::lock_guard<std::mutex> guard(pages_lock);
    from = pages_path;
    found = find_page(pages, path, entry, compressed);
  }
  if (found) return send_entry(req, from, entry, compressed, path);
  if (!home) {
    ESP_LOGW(tag, "No %s in the pack being served", path.c_str());
    return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Not in the pack");
  }
  const std::string page = own_page();
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, page.data(), page.size());
}

// A seat's picture, which the engine put on the card (engine/faces.h). Its name is a hash of
// what is in it, so a phone is told to keep it for good and asks for each picture once. A
// selfie's larger picture, for a big screen, has "big-" before the selfie's name.
esp_err_t face_handler(httpd_req_t *req) {
  std::string name(req->uri + std::strlen("/face/"));
  name.resize(std::min(name.find('?'), name.size()));
  // Nothing is looked for on the card but a name the engine gives its pictures.
  const size_t hash = name.compare(0, 4, "big-") == 0 ? 4 : 0;
  const bool named = name.size() == hash + 12 && name.compare(hash + 8, 4, ".jpg") == 0 &&
                     std::all_of(name.begin() + hash, name.begin() + hash + 8, [](unsigned char letter) { return std::isxdigit(letter) != 0; });
  const File file(named ? fopen((std::string(board::card_root) + "/" + engine::faces::path(name)).c_str(), "rb") : nullptr, fclose);

  httpd_resp_set_hdr(req, "Connection", "close");  // As for a page: there are only so many.
  if (!file) return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "No such picture");
  std::string bytes(hash ? engine::faces::longest_large : engine::faces::longest, '\0');
  bytes.resize(fread(bytes.data(), 1, bytes.size(), file.get()));
  httpd_resp_set_type(req, "image/jpeg");
  httpd_resp_set_hdr(req, "Cache-Control", "max-age=31536000, immutable");
  return httpd_resp_send(req, bytes.data(), bytes.size());
}

esp_err_t log_handler(httpd_req_t *req) {
  const std::string report = diag::report();
  httpd_resp_set_hdr(req, "Connection", "close");
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_send(req, report.data(), report.size());
}

void start_server() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  // The server keeps three for itself, and the rest of the firmware needs some: finding the
  // knob by name, the link to the second chip, fetching an update. With only the server's
  // three held back, the last connections it took found none left (measured 2026-12-14).
  config.max_open_sockets = CONFIG_LWIP_MAX_SOCKETS - 8;
  config.backlog_conn = 16;  // As many may wait to be taken as the network keeps waiting (sdkconfig.defaults).
  config.stack_size = 8192;
  config.uri_match_fn = httpd_uri_match_wildcard;
  config.close_fn = closed;
  // Twenty-seven are registered in a development build: four here, twelve by settings, five
  // by files, which a release build has none of, three by the link, the USB probe's and two
  // for the knob's record. One more than this and the knob stops as it starts, as a
  // development build did on 2026-12-30 with settings' eleventh.
  config.max_uri_handlers = 27;
  // A phone that went out of range or flat never closes its connection, and would count as
  // having a page open for ever, which keeps the table from emptying (engine/engine.h). TCP's
  // keepalive closes it within a minute.
  config.keep_alive_enable = true;
  config.keep_alive_idle = 30;
  config.keep_alive_interval = 10;
  config.keep_alive_count = 3;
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

  settings::serve(server);  // Before the pages, whose pattern would take its addresses.
  files::serve(server);     // Likewise.
  link_to_esp32::start(server);  // Likewise.
  clone::serve(server);          // Likewise.
  provenance::serve(server);     // Likewise.

  httpd_uri_t face{};
  face.uri = "/face/*";
  face.method = HTTP_GET;
  face.handler = face_handler;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &face));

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

// What the engine has said and the server's task has yet to send, in order. The engine puts a
// message here and goes on: it never waits for the server. Why: it used to hand each message
// to the server's own queue and wait for room in it, so a server held up by browsers that
// had stopped reading held the engine too, and the watchdog restarted the knob in the middle
// of a game (the owner's knob, three times on 2026-12-21; shown with eight connections that
// asked for a file and never read it).
//
// It holds no more than the server's queue did. A phone whose message finds no room is
// behind, and is closed once the rest has gone, so that its page connects again and is told
// everything afresh: a page must not go on showing what it missed the end of.
constexpr size_t outbox_room = 48;
std::deque<Outgoing> outbox;  // These two, and `behind` and `asked` above, are kept under `lock`.
bool draining = false;        // The server's task has been asked to empty it, and has not finished.

// Asks the server to close each of these, once: `asked` is who has been asked and has not
// gone yet, and nothing more is queued for them. Why once: the server's queue has room for 48
// requests, the server puts its own in it, and one that found it full used to wait for the
// room that only the server's own task makes, which stopped the server for good.
void ask_to_close(const std::set<int> &closing) {
  for (const int socket : closing) {
    const esp_err_t err = httpd_sess_trigger_close(server, socket);
    if (err == ESP_ERR_NOT_FOUND) continue;  // It has gone already.
    const std::lock_guard<std::mutex> guard(lock);
    if (err == ESP_OK) asked.insert(socket);
    else behind.insert(socket);  // No room in the server's queue: at the next emptying.
  }
}

void drain(void *) {
  while (true) {
    Outgoing outgoing;
    {
      std::unique_lock<std::mutex> guard(lock);
      if (outbox.empty()) {
        const std::set<int> closing = std::move(behind);
        behind.clear();
        draining = false;
        guard.unlock();
        ask_to_close(closing);
        return;
      }
      outgoing = std::move(outbox.front());
      outbox.pop_front();
      // The phone may have gone, and its socket been given to someone else, since this was said.
      const auto found = sockets.find(outgoing.phone);
      if (found == sockets.end() || found->second != outgoing.socket) continue;
    }

    httpd_ws_frame_t frame{};
    frame.type = HTTPD_WS_TYPE_TEXT;
    frame.payload = reinterpret_cast<uint8_t *>(outgoing.message.data());
    frame.len = outgoing.message.size();
    const esp_err_t err = httpd_ws_send_frame_async(server, outgoing.socket, &frame);
    if (err == ESP_OK) continue;
    // One that can't be sent to holds the server for seconds at each message, and everyone
    // else's with it: it is closed, and its page connects again if it is still there.
    ESP_LOGW(tag, "Couldn't send to phone %d: %s. Its connection is closed", outgoing.phone, esp_err_to_name(err));
    const std::lock_guard<std::mutex> guard(lock);
    behind.insert(outgoing.socket);
  }
}

}  // namespace

bool send_page(httpd_req_t *req, const std::string &pack, const std::string &path, esp_err_t &sent) {
  const std::string from = std::string(board::card_root) + "/" + pack;
  const std::lock_guard<std::mutex> sending(card_lock);

  // The pack is opened each time: it is asked for rarely, and may have been replaced.
  engine::Pack opened;
  engine::Pack::File entry{};
  bool compressed = false;
  {
    const File file(fopen(from.c_str(), "rb"), fclose);
    if (!file || !opened.open([&](uint64_t offset, size_t size, uint8_t *into) { return read_at(file.get(), offset, size, into); })) return false;
  }
  if (!find_page(opened, path, entry, compressed)) return false;

  httpd_resp_set_hdr(req, "Connection", "close");
  sent = send_entry(req, from, entry, compressed, path);
  return true;
}

void start() {
  wifi::start();
  start_server();
}

bool send(int phone, std::string_view message) {
  {
    const std::lock_guard<std::mutex> guard(lock);
    const auto found = sockets.find(phone);
    if (found == sockets.end()) return false;
    if (behind.count(found->second) || asked.count(found->second)) return false;  // It is being closed.
    if (outbox.size() >= outbox_room) {
      if (behind.insert(found->second).second) ESP_LOGW(tag, "The server is behind: phone %d misses a message, and is closed to start afresh", phone);
      return false;
    }
    outbox.push_back({phone, found->second, std::string(message)});
    if (draining) return true;
    draining = true;
  }

  // One request to empty the outbox is with the server at a time. It never waits: the queue
  // refuses what it has no room for (CONFIG_HTTPD_QUEUE_WORK_BLOCKING is off).
  const esp_err_t err = httpd_queue_work(server, drain, nullptr);
  if (err == ESP_OK) return true;
  // The message stays in the outbox, and goes when the next thing is said.
  ESP_LOGE(tag, "Couldn't ask the server to send: %s", esp_err_to_name(err));
  const std::lock_guard<std::mutex> guard(lock);
  draining = false;
  return true;
}

void serve(std::string_view pack) {
  const std::string path = std::string(board::card_root) + "/" + std::string(pack);
  engine::Pack found;
  const File file(fopen(path.c_str(), "rb"), fclose);
  // A card with no such pack, or a broken one, has no pages: the knob's own page is served.
  if (!file || !found.open([&](uint64_t offset, size_t size, uint8_t *into) { return read_at(file.get(), offset, size, into); }))
    ESP_LOGW(tag, "%s is not on the card, or is not a pack: the knob's own page is served", path.c_str());
  else
    ESP_LOGI(tag, "Pages are served from %s", path.c_str());

  const std::lock_guard<std::mutex> guard(pages_lock);
  pages_path = path;
  pages = std::move(found);
}

std::mutex &card() { return card_lock; }

// Reads a request's body, of at most `longest` bytes. False if it is longer, when the request
// has been answered, or if it broke off: the connection is then to be closed.
bool receive(httpd_req_t *req, size_t longest, std::string &body) {
  if (req->content_len > longest) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Too long"), false;
  body.assign(req->content_len, '\0');
  for (size_t have = 0; have < body.size();) {
    const int got = httpd_req_recv(req, body.data() + have, body.size() - have);
    if (got == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (got <= 0) return false;
    have += got;
  }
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
