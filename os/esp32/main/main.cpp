// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The knob's second chip. It connects Xbox controllers over Bluetooth (pads.h), counts the ring
// with its own switch for the S3, whose switch may have broken, keeps its log and
// replaces its own firmware, and it offers the last two two ways. One is the serial link to the S3, a small network of the two chips
// (os/main/link.h), through which the S3 passes on /esp32/log and /esp32/update. The other is a
// WPA2 access point of its own with a page at http://192.168.4.1/ that takes a firmware file,
// for when the S3 can't help, or from a computer:
//   curl --data-binary @build/knob-esp32.bin http://192.168.4.1/update
// A firmware put on this way must carry this update page on, or the next change needs the USB
// plug turned over again. A release build has no access point (CONFIG_UPDATE_AP), because its
// password could be read out of a published firmware, and is updated only through the S3.
#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include "driver/uart.h"
#include "esp_app_desc.h"
#include "esp_flash.h"
#include "esp_http_server.h"
#include "esp_image_format.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "eppp_link.h"  // After esp_netif.h, which it needs and doesn't include.
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "../../main/knob.h"  // The S3's decoder, for this chip's switch.
#include "pads.h"

namespace {

const char *const tag = "esp32";
constexpr char ssid[] = "Pass the Knob ESP32";
// The link to the S3, which sends on its pin 38 and receives on its pin 48. Found on
// 2026-12-14 by a firmware that looked for them: nothing published says.
constexpr int link_receive = 18, link_send = 23;
constexpr uart_port_t link_port = UART_NUM_1;
constexpr int link_baud = 4000000;  // As the S3's end (os/main/link.cpp), which says why.
// What the link's driver has complained of since /counts was last asked: the UART's buffer
// overflowing, and packets that arrived damaged. It only says so in the log, so they are
// counted there.
std::atomic<unsigned> overflows{0}, damaged{0};

// The last of the log, for /log: this chip's console is only reached by turning the USB plug over.
constexpr size_t log_kept = 16384;
std::mutex log_lock;
std::string log_text;
vprintf_like_t console = nullptr;

int keep_log(const char *format, va_list arguments) {
  va_list again;
  va_copy(again, arguments);
  char line[256];
  const int length = vsnprintf(line, sizeof line, format, again);
  va_end(again);
  if (length > 0 && std::strstr(line, "eppp_uart")) (std::strstr(line, "UART event") ? overflows : damaged)++;
  if (length > 0) {
    const std::lock_guard<std::mutex> guard(log_lock);
    log_text.append(line, std::min<size_t>(length, sizeof line - 1));
    if (log_text.size() > log_kept) log_text.erase(0, log_text.size() - log_kept);
  }
  return console(format, arguments);
}

void start_settings() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_LOGW(tag, "Settings were unreadable (%s) and are erased", esp_err_to_name(err));
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  ESP_ERROR_CHECK(err);
}

// What the web server and the link to the S3 stand on, and the access point where there is one.
void start_network() {
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());

#ifdef CONFIG_UPDATE_AP
  static_assert(sizeof(CONFIG_UPDATE_AP_PASSWORD) > 8, "sdkconfig.secrets needs a password of eight characters or more");
  esp_netif_create_default_wifi_ap();
  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&init));

  wifi_config_t config{};
  std::strncpy(reinterpret_cast<char *>(config.ap.ssid), ssid, sizeof config.ap.ssid);
  config.ap.ssid_len = std::strlen(ssid);
  std::strncpy(reinterpret_cast<char *>(config.ap.password), CONFIG_UPDATE_AP_PASSWORD, sizeof config.ap.password);
  config.ap.authmode = WIFI_AUTH_WPA2_PSK;
  config.ap.max_connection = 2;
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &config));
  ESP_ERROR_CHECK(esp_wifi_start());
  ESP_LOGI(tag, "Access point \"%s\" is up", ssid);
#else
  ESP_LOGI(tag, "A release build, with no access point");
#endif
}

esp_err_t page(httpd_req_t *req) {
  static char html[1024];
  snprintf(html, sizeof html,
           "<!DOCTYPE html><html><head><meta name=viewport content='width=device-width'>"
           "<title>Knob ESP32</title></head><body style='font-family:sans-serif;overflow-wrap:anywhere'>"
           "<h1>Knob ESP32</h1><p>Running %s %s from %s.</p>"
           "<p><input type=file id=file> <button id=send>Upload</button></p><p id=result></p>"
           "<script>send.onclick=()=>{if(!file.files[0])return;result.textContent='Uploading...';"
           "fetch('update',{method:'POST',body:file.files[0]}).then(r=>r.text())"
           ".then(t=>result.textContent=t,e=>result.textContent='Failed: '+e)}</script></body></html>",
           esp_app_get_description()->project_name, esp_app_get_description()->version,
           esp_ota_get_running_partition()->label);
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_sendstr(req, html);
}

esp_err_t log_page(httpd_req_t *req) {
  std::string text = std::string(esp_app_get_description()->project_name) + " " + esp_app_get_description()->version + ", running from " +
                     esp_ota_get_running_partition()->label + "\nIts switch on the ring, " + knob::stats() + "\n\n";
  {
    const std::lock_guard<std::mutex> guard(log_lock);
    text += log_text;
  }
  if (const std::string edges = knob::trace(); !edges.empty()) text += "\n\nThe ring's edges, " + edges;
  httpd_resp_set_type(req, "text/plain; charset=utf-8");
  return httpd_resp_send(req, text.data(), text.size());
}

// What the S3 shows of this chip on the About pages (os/main/link.h): its version on one line
// and where its own pages are on the next, in the words to be shown.
esp_err_t about_page(httpd_req_t *req) {
#ifdef CONFIG_UPDATE_AP
  const char *const pages = "http://192.168.4.1 on its own Wi-Fi";
#else
  const char *const pages = "No Wi-Fi of its own";
#endif
  const std::string words = std::string(esp_app_get_description()->version) + "\n" + pages + "\n";
  httpd_resp_set_type(req, "text/plain; charset=utf-8");
  return httpd_resp_send(req, words.data(), words.size());
}

// The S3's speed test (os/main/link.cpp). The link's speed changes a moment after /baud?to= is
// answered, so the answer leaves at the old one, and goes back to the usual speed by itself
// after 90 seconds, in case the new one doesn't work and the S3 can't ask.
int wanted_baud = link_baud;
esp_timer_handle_t change_speed = nullptr, usual_speed = nullptr;

void set_speed(void *usual) {
  const int baud = usual ? link_baud : wanted_baud;
  const esp_err_t err = uart_set_baudrate(link_port, baud);
  ESP_LOGI(tag, "The link is at %d baud (%s)", baud, esp_err_to_name(err));
}

esp_err_t baud_page(httpd_req_t *req) {
  char query[32] = "", value[12] = "";
  httpd_req_get_url_query_str(req, query, sizeof query);
  httpd_query_key_value(query, "to", value, sizeof value);
  wanted_baud = std::clamp(atoi(value), 115200, 5000000);
  esp_timer_stop(change_speed);
  esp_timer_stop(usual_speed);
  esp_timer_start_once(change_speed, 300 * 1000);
  if (wanted_baud != link_baud) esp_timer_start_once(usual_speed, 90 * 1000 * 1000);
  return httpd_resp_sendstr(req, "Changing.\n");
}

esp_err_t counts_page(httpd_req_t *req) {
  char words[64];
  snprintf(words, sizeof words, "%u overflows and %u damaged packets", overflows.exchange(0), damaged.exchange(0));
  return httpd_resp_sendstr(req, words);
}

// Takes whatever is posted and throws it away.
esp_err_t sink_page(httpd_req_t *req) {
  static char buffer[4096];
  for (size_t remaining = req->content_len; remaining > 0;) {
    const int got = httpd_req_recv(req, buffer, std::min(remaining, sizeof buffer));
    if (got == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (got <= 0) return ESP_FAIL;
    remaining -= got;
  }
  return httpd_resp_sendstr(req, "Taken.\n");
}

// Sends as many KB of nothing as /source?kb= asks for.
esp_err_t source_page(httpd_req_t *req) {
  char query[32] = "", value[12] = "";
  httpd_req_get_url_query_str(req, query, sizeof query);
  httpd_query_key_value(query, "kb", value, sizeof value);
  static char kilobyte[1024];
  std::memset(kilobyte, 'k', sizeof kilobyte);
  for (int left = std::clamp(atoi(value), 0, 8192); left > 0; left--)
    if (httpd_resp_send_chunk(req, kilobyte, sizeof kilobyte) != ESP_OK) return ESP_FAIL;
  return httpd_resp_send_chunk(req, nullptr, 0);
}

// This chip's firmware as a new chip is given it, for a knob cloning itself onto another
// (os/main/clone.h): everything from the bootloader to the end of the firmware that is running,
// to be written from where the bootloader goes. What lies between the partition table and the
// firmware is left blank, so nothing this chip has learnt goes with it, its controllers
// included, and the clone starts from its first slot.
esp_err_t image_page(httpd_req_t *req) {
  const esp_partition_t *running = esp_ota_get_running_partition();
  const esp_partition_t *first = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr);
  const esp_partition_pos_t where = {running->address, running->size};
  esp_image_metadata_t image{};
  if (!first || esp_image_get_metadata(&where, &image) != ESP_OK) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "This firmware couldn't be read");

  static char piece[4096];
  const uint32_t learnt = CONFIG_PARTITION_TABLE_OFFSET + 0x1000, end = first->address + image.image_len;
  httpd_resp_set_type(req, "application/octet-stream");
  for (uint32_t at = CONFIG_BOOTLOADER_OFFSET_IN_FLASH; at < end; at += sizeof piece) {
    const uint32_t size = std::min<uint32_t>(end - at, sizeof piece);
    std::memset(piece, 0xff, sizeof piece);
    const uint32_t from = at < first->address ? at : running->address + (at - first->address);
    if ((at < learnt || at >= first->address) && esp_flash_read(nullptr, piece, from, size) != ESP_OK) return ESP_FAIL;
    if (httpd_resp_send_chunk(req, piece, size) != ESP_OK) return ESP_FAIL;
  }
  return httpd_resp_send_chunk(req, nullptr, 0);
}

// An update in progress. If it is left unfinished, for whatever reason, it is aborted.
struct Update {
  esp_ota_handle_t handle = 0;
  bool open = false;
  ~Update() {
    if (open) esp_ota_abort(handle);
  }
  esp_err_t finish() {
    open = false;
    return esp_ota_end(handle);  // Checks the image is whole before it can be booted.
  }
};

esp_err_t refuse(httpd_req_t *req, const char *what, esp_err_t err) {
  ESP_LOGE(tag, "Update refused: %s (%s)", what, esp_err_to_name(err));
  char reason[128];
  snprintf(reason, sizeof reason, "Not updated: %s (%s)", what, esp_err_to_name(err));
  httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, reason);
  return ESP_FAIL;
}

void restart(void *) {
  vTaskDelay(pdMS_TO_TICKS(500));  // Long enough for the answer to reach the uploader.
  esp_restart();
}

esp_err_t update(httpd_req_t *req) {
  const esp_partition_t *slot = esp_ota_get_next_update_partition(nullptr);
  ESP_LOGI(tag, "Receiving %d bytes into %s", req->content_len, slot->label);
  if (req->content_len > slot->size) return refuse(req, "the file is larger than a firmware slot", ESP_ERR_INVALID_SIZE);

  Update ota;
  esp_err_t err = esp_ota_begin(slot, OTA_SIZE_UNKNOWN, &ota.handle);
  if (err != ESP_OK) return refuse(req, "the slot couldn't be prepared", err);
  ota.open = true;

  // Static because the server's task has a small stack, and it handles one request at a time.
  static char buffer[4096];
  for (size_t remaining = req->content_len; remaining > 0;) {
    const int got = httpd_req_recv(req, buffer, std::min(remaining, sizeof buffer));
    if (got == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (got <= 0) return refuse(req, "the upload broke off", ESP_FAIL);
    err = esp_ota_write(ota.handle, buffer, got);
    if (err != ESP_OK) return refuse(req, "the firmware couldn't be written", err);
    remaining -= got;
  }

  err = ota.finish();
  if (err != ESP_OK) return refuse(req, "that is not a whole firmware for this chip", err);
  err = esp_ota_set_boot_partition(slot);
  if (err != ESP_OK) return refuse(req, "the new firmware couldn't be made the one to boot", err);

  ESP_LOGI(tag, "Updated %s; restarting into it", slot->label);
  httpd_resp_sendstr(req, "Updated. Restarting into the new firmware.");
  xTaskCreate(restart, "restart", 2048, nullptr, 5, nullptr);
  return ESP_OK;
}

void start_server() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.max_uri_handlers = 9;  // As many as are registered.
  httpd_handle_t server = nullptr;
  ESP_ERROR_CHECK(httpd_start(&server, &config));

  httpd_uri_t root{};
  root.uri = "/";
  root.method = HTTP_GET;
  root.handler = page;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &root));

  httpd_uri_t log{};
  log.uri = "/log";
  log.method = HTTP_GET;
  log.handler = log_page;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &log));

  const struct {
    const char *address;
    httpd_method_t method;
    esp_err_t (*handler)(httpd_req_t *);
  } others[] = {{"/about", HTTP_GET, about_page}, {"/baud", HTTP_GET, baud_page}, {"/counts", HTTP_GET, counts_page}, {"/sink", HTTP_POST, sink_page}, {"/source", HTTP_GET, source_page}, {"/image", HTTP_GET, image_page}};
  for (const auto &each : others) {
    httpd_uri_t other{};
    other.uri = each.address;
    other.method = each.method;
    other.handler = each.handler;
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &other));
  }

  httpd_uri_t upload{};
  upload.uri = "/update";
  upload.method = HTTP_POST;
  upload.handler = update;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &upload));
}

// This chip's switch on the ring: EC2_A and EC2_B on Waveshare's schematic, pulled up on the
// board. The S3 has one of its own and counts whichever works (engine/ring.h), so every detent
// is sent on. A is clockwise, as the S3's is: confirmed on 2026-12-27 on a knob whose S3's
// switch had broken, where clockwise went on through the games.
constexpr int ring_clockwise = 19, ring_anticlockwise = 22;

void start_ring() {
  knob::start(ring_clockwise, ring_anticlockwise, [] {
    if (const int detents = knob::take()) pads::say("turn " + std::to_string(detents) + "\n");
  });
}

// The addresses are fixed, so the link works whenever the S3 is there and is not waited for.
void start_link() {
  eppp_config_t config = EPPP_DEFAULT_CONFIG(ESP_IP4TOADDR(10, 207, 31, 2), ESP_IP4TOADDR(10, 207, 31, 1));
  config.uart.tx_io = link_send;
  config.uart.rx_io = link_receive;
  config.uart.port = link_port;
  config.uart.baud = link_baud;
  config.uart.rx_buffer_size = 16384;
  if (!eppp_open(EPPP_CLIENT, &config, 0)) {
    ESP_LOGE(tag, "The link to the S3 couldn't be started");
    return;
  }
  // The driver's own choice is to empty the UART's 128 bytes when 120 have come, which at this
  // speed leaves 20 microseconds to do it in, and bytes were lost at half the speed. At 32 it has 240.
  ESP_ERROR_CHECK(uart_set_rx_full_threshold(link_port, 32));

  esp_timer_create_args_t timer{};
  timer.callback = set_speed;
  timer.name = "link speed";
  ESP_ERROR_CHECK(esp_timer_create(&timer, &change_speed));
  timer.arg = &usual_speed;  // Anything but null: back to the usual speed.
  ESP_ERROR_CHECK(esp_timer_create(&timer, &usual_speed));
}

}  // namespace

extern "C" void app_main() {
  console = esp_log_set_vprintf(keep_log);
  const esp_app_desc_t *app = esp_app_get_description();
  ESP_LOGI(tag, "%s %s, running from %s", app->project_name, app->version, esp_ota_get_running_partition()->label);

  start_settings();
  start_network();
  start_server();

  // The link and the controllers are the newest parts, so they get five seconds to stop the chip before this firmware
  // is kept. Until then a restart rolls it back to one whose update page stays up.
  start_link();
  pads::start();
  start_ring();
  vTaskDelay(pdMS_TO_TICKS(5000));
  const esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
  if (err != ESP_OK) ESP_LOGE(tag, "Couldn't keep this firmware past a restart: %s", esp_err_to_name(err));
#ifdef CONFIG_UPDATE_AP
  ESP_LOGI(tag, "Ready for updates at http://192.168.4.1/, and through the S3 at /esp32/");
#else
  ESP_LOGI(tag, "Ready for updates through the S3 at /esp32/");
#endif
}
