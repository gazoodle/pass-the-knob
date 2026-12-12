// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The knob's second chip, for now only a way to replace its own firmware. It runs a WPA2 access
// point with a page at http://192.168.4.1/ that takes a firmware file, or from a computer:
//   curl --data-binary @build/knob-esp32.bin http://192.168.4.1/update
// A firmware put on this way must carry this update page on, or the next change needs the USB
// plug turned over again.
#include <algorithm>
#include <cstring>
#include "esp_app_desc.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

namespace {

const char *const tag = "esp32";
constexpr char ssid[] = "Pass the Knob ESP32";

void start_settings() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_LOGW(tag, "Settings were unreadable (%s) and are erased", esp_err_to_name(err));
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  ESP_ERROR_CHECK(err);
}

void start_access_point() {
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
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
}

esp_err_t page(httpd_req_t *req) {
  static char html[1024];
  snprintf(html, sizeof html,
           "<!DOCTYPE html><html><head><meta name=viewport content='width=device-width'>"
           "<title>Knob ESP32</title></head><body style='font-family:sans-serif;overflow-wrap:anywhere'>"
           "<h1>Knob ESP32</h1><p>Running %s %s from %s.</p>"
           "<p><input type=file id=file> <button id=send>Upload</button></p><p id=result></p>"
           "<script>send.onclick=()=>{if(!file.files[0])return;result.textContent='Uploading...';"
           "fetch('/update',{method:'POST',body:file.files[0]}).then(r=>r.text())"
           ".then(t=>result.textContent=t,e=>result.textContent='Failed: '+e)}</script></body></html>",
           esp_app_get_description()->project_name, esp_app_get_description()->version,
           esp_ota_get_running_partition()->label);
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_sendstr(req, html);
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
  httpd_handle_t server = nullptr;
  ESP_ERROR_CHECK(httpd_start(&server, &config));

  httpd_uri_t root{};
  root.uri = "/";
  root.method = HTTP_GET;
  root.handler = page;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &root));

  httpd_uri_t upload{};
  upload.uri = "/update";
  upload.method = HTTP_POST;
  upload.handler = update;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &upload));
}

}  // namespace

extern "C" void app_main() {
  const esp_app_desc_t *app = esp_app_get_description();
  ESP_LOGI(tag, "%s %s, running from %s", app->project_name, app->version, esp_ota_get_running_partition()->label);
  static_assert(sizeof(CONFIG_UPDATE_AP_PASSWORD) > 8, "sdkconfig.secrets needs a password of eight characters or more");

  start_settings();
  start_access_point();
  start_server();

  // The update page works, so this firmware is kept. Until now a restart would roll it back.
  const esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
  if (err != ESP_OK) ESP_LOGE(tag, "Couldn't keep this firmware past a restart: %s", esp_err_to_name(err));
  ESP_LOGI(tag, "Ready for updates at http://192.168.4.1/");
}
