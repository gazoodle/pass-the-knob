// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "wifi.h"

#include <atomic>
#include <cstring>
#include <mutex>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "mdns.h"
#include "nvs.h"

namespace wifi {
namespace {

const char *const tag = "wifi";
constexpr char own_name_text[] = "Pass the Knob";
constexpr char host_name[] = "pass-the-knob";
// As many as the table seats (engine/table.h). The chip's limit for an access point is 15.
constexpr int most_phones = 12;
constexpr TickType_t join_deadline = pdMS_TO_TICKS(20000);
constexpr char settings_namespace[] = "wifi";

// The settings and the address are read by the server's task and written by others.
std::mutex lock;
std::string name, password, address_text;
bool want_home = false;
std::string trouble;  // Why the knob isn't where its setting says, if it isn't.

void (*changed)() = nullptr;
std::atomic<int> phones{0};       // On the knob's own Wi-Fi.
std::atomic<bool> joined{false};  // The home network has given the knob an address.
std::atomic<bool> stay{false};    // Rejoin if the home network lets go.
SemaphoreHandle_t got_address = nullptr;
SemaphoreHandle_t decided = nullptr;  // There to be taken once the start has ended (wait()).

void on_event(void *, esp_event_base_t base, int32_t id, void *data) {
  if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    const auto *event = static_cast<ip_event_got_ip_t *>(data);
    char text[16];
    esp_ip4addr_ntoa(&event->ip_info.ip, text, sizeof text);
    {
      const std::lock_guard<std::mutex> guard(lock);
      address_text = text;
    }
    joined = true;
    ESP_LOGI(tag, "On the home network at %s", text);
    xSemaphoreGive(got_address);
    if (changed) changed();
  } else if (base == WIFI_EVENT && (id == WIFI_EVENT_AP_STACONNECTED || id == WIFI_EVENT_AP_STADISCONNECTED)) {
    phones += id == WIFI_EVENT_AP_STACONNECTED ? 1 : -1;
    ESP_LOGI(tag, "A phone %s the knob's Wi-Fi: %d on it", id == WIFI_EVENT_AP_STACONNECTED ? "joined" : "left", phones.load());
    if (changed) changed();
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    const auto *event = static_cast<wifi_event_sta_disconnected_t *>(data);
    joined = false;
    ESP_LOGW(tag, "The home network let go, or wouldn't have us (reason %d)%s", event->reason,
             stay ? ": trying again" : "");
    if (stay) esp_wifi_connect();
    if (changed) changed();
  }
}

std::string load(nvs_handle_t settings, const char *key) {
  size_t size = 0;
  if (nvs_get_str(settings, key, nullptr, &size) != ESP_OK || size == 0) return "";
  std::string value(size, '\0');
  nvs_get_str(settings, key, value.data(), &size);
  value.resize(size - 1);  // Without the terminator.
  return value;
}

void set_access_point() {
  wifi_config_t config{};
  std::strncpy(reinterpret_cast<char *>(config.ap.ssid), own_name_text, sizeof config.ap.ssid);
  config.ap.ssid_len = std::strlen(own_name_text);
  config.ap.authmode = WIFI_AUTH_OPEN;
  config.ap.max_connection = most_phones;
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &config));
}

// Joins the home network; the radio is already in a mode with a station. False if it hasn't
// an address by the deadline, and then it has stopped trying.
bool join() {
  wifi_config_t config{};
  {
    const std::lock_guard<std::mutex> guard(lock);
    // A name or password that fills its field has no terminator, which is how the radio wants it.
    name.copy(reinterpret_cast<char *>(config.sta.ssid), sizeof config.sta.ssid);
    password.copy(reinterpret_cast<char *>(config.sta.password), sizeof config.sta.password);

    // A home network may have several access points. The chip joins the first it hears unless
    // told to listen on every channel and take the strongest: joined to a far one at -94 dBm,
    // a 55 MB pack came at 60 KB a second and never finished (2026-12-13).
    config.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    config.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
  }
  xSemaphoreTake(got_address, 0);  // Forget an address from an earlier join.
  stay = true;
  esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &config);
  if (err == ESP_OK) err = esp_wifi_connect();
  if (err != ESP_OK) ESP_LOGE(tag, "Couldn't start joining: %s", esp_err_to_name(err));
  if (err == ESP_OK && xSemaphoreTake(got_address, join_deadline) == pdTRUE) return true;

  stay = false;
  esp_wifi_disconnect();
  return false;
}

void announce() {
  esp_err_t err = mdns_init();
  if (err == ESP_OK) err = mdns_hostname_set(host_name);
  if (err == ESP_OK) err = mdns_service_add(nullptr, "_http", "_tcp", 80, nullptr, 0);
  if (err != ESP_OK) ESP_LOGE(tag, "The knob won't answer to %s.local: %s", host_name, esp_err_to_name(err));
}

// The end of the start: joins the home network if that is the knob's mode, and is its own
// Wi-Fi if it isn't or can't. On a task of its own when there is a join to wait for, so that
// the knob's first page is not kept waiting (owner, 2026-12-15: it was, for 3.6 seconds on a
// good day and 20 with the network gone).
void settle(void *task) {
  bool at_home = false;
  if (task) {
    ESP_LOGI(tag, "Joining the home network \"%s\"", network().c_str());
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    at_home = join();
    if (!at_home) {
      const std::lock_guard<std::mutex> guard(lock);
      trouble = "It couldn't join \"" + name + "\" within 20 seconds, so it is on its own Wi-Fi until it is restarted.";
      ESP_LOGE(tag, "%s", trouble.c_str());
    }
  }
  if (!at_home) {
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    set_access_point();
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(tag, "Access point \"%s\" is up", own_name_text);
  }
  ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
  announce();

  xSemaphoreGive(decided);
  if (!task) return;
  if (!at_home && changed) changed();  // Joining was heard of when the address came.
  vTaskDelete(nullptr);
}

}  // namespace

void start() {
  got_address = xSemaphoreCreateBinary();
  decided = xSemaphoreCreateBinary();
  nvs_handle_t settings;
  if (nvs_open(settings_namespace, NVS_READONLY, &settings) == ESP_OK) {
    name = load(settings, "name");
    password = load(settings, "password");
    uint8_t mode = 0;
    nvs_get_u8(settings, "home", &mode);
    want_home = mode != 0;
    nvs_close(settings);
  }

  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  esp_netif_create_default_wifi_ap();
  esp_netif_set_hostname(esp_netif_create_default_wifi_sta(), host_name);
  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&init));
  ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, nullptr, nullptr));
  ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, on_event, nullptr, nullptr));
  ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_AP_STACONNECTED, on_event, nullptr, nullptr));
  ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_AP_STADISCONNECTED, on_event, nullptr, nullptr));

  if (want_home && !name.empty()) {
    // In home mode from now, though not yet joined, so that nothing takes the knob for its own Wi-Fi meanwhile.
    stay = true;
    static char joining;
    if (xTaskCreate(settle, "join", 4096, &joining, 5, nullptr) == pdPASS) return;
    ESP_LOGE(tag, "There was no memory to join the home network with, so the knob is its own Wi-Fi until it is restarted");
    stay = false;
  }
  settle(nullptr);
}

void wait() {
  // Taken and given back, so that everyone waiting gets through.
  if (xSemaphoreTake(decided, join_deadline + pdMS_TO_TICKS(5000)) == pdTRUE) xSemaphoreGive(decided);
}

void on_change(void (*fn)()) { changed = fn; }

bool own() { return !(stay && home()); }

std::string own_name() { return own_name_text; }

std::string address() {
  if (own()) return "http://192.168.4.1";
  const std::lock_guard<std::mutex> guard(lock);
  // By its name until the home network has given it an address, which takes a few seconds from the start.
  return "http://" + (address_text.empty() ? std::string(host_name) + ".local" : address_text);
}

int phones_joined() { return phones; }

std::string where() {
  const std::lock_guard<std::mutex> guard(lock);
  if (stay && want_home) {
    return joined ? "The knob is on the home network \"" + name + "\" at http://" + address_text + "/ and http://" +
                        host_name + ".local/."
                  : "The knob has lost the home network \"" + name + "\" and is trying to rejoin it.";
  }
  return std::string("The knob is its own Wi-Fi, \"") + own_name_text + "\", at http://192.168.4.1/." +
         (trouble.empty() ? "" : " " + trouble);
}

bool home() {
  const std::lock_guard<std::mutex> guard(lock);
  return want_home;
}

std::string network() {
  const std::lock_guard<std::mutex> guard(lock);
  return name;
}

bool has_password() {
  const std::lock_guard<std::mutex> guard(lock);
  return !password.empty();
}

bool remember(const std::string &new_name, const std::string *new_password) {
  bool had_none, has_none;
  esp_err_t err;
  {
    const std::lock_guard<std::mutex> guard(lock);
    had_none = name.empty();
    name = new_name;
    if (new_password != nullptr) password = *new_password;
    if (name.empty()) password.clear();
    has_none = name.empty();

    nvs_handle_t settings;
    err = nvs_open(settings_namespace, NVS_READWRITE, &settings);
    if (err == ESP_OK) {
      err = nvs_set_str(settings, "name", name.c_str());
      if (err == ESP_OK) err = nvs_set_str(settings, "password", password.c_str());
      if (err == ESP_OK) err = nvs_commit(settings);
      nvs_close(settings);
    }
  }
  if (err != ESP_OK) ESP_LOGE(tag, "Couldn't save the home network: %s", esp_err_to_name(err));

  // Whether there is a home network decides which pages the screen offers, so it has to hear.
  if (had_none != has_none && changed) changed();
  return err == ESP_OK;
}

bool choose(bool at_home) {
  nvs_handle_t settings;
  esp_err_t err = nvs_open(settings_namespace, NVS_READWRITE, &settings);
  if (err == ESP_OK) {
    err = nvs_set_u8(settings, "home", at_home);
    if (err == ESP_OK) err = nvs_commit(settings);
    nvs_close(settings);
  }
  if (err != ESP_OK) ESP_LOGE(tag, "Couldn't save the Wi-Fi mode: %s", esp_err_to_name(err));
  else ESP_LOGI(tag, "From the next start the knob is %s", at_home ? "on the home network" : "its own Wi-Fi");
  return err == ESP_OK;
}

Reach::Reach() {
  wait();
  if (joined || network().empty()) return;  // There already, or nowhere else to go.
  if (stay) {  // Home mode, between losing the network and getting it back.
    ok_ = false;
    why_ = "the home network is lost for the moment";
    return;
  }

  ESP_LOGI(tag, "Joining the home network beside the knob's own, for now");
  esp_err_t err = esp_wifi_set_mode(WIFI_MODE_APSTA);
  if (err != ESP_OK) {
    ok_ = false;
    why_ = std::string("the Wi-Fi couldn't be set up (") + esp_err_to_name(err) + ")";
    return;
  }
  joined_ = true;
  ok_ = join();
  if (!ok_) why_ = "couldn't join \"" + network() + "\" within 20 seconds. Check its name and password";
}

Reach::~Reach() {
  if (!joined_) return;
  stay = false;
  esp_wifi_disconnect();
  esp_wifi_set_mode(WIFI_MODE_AP);
}

}  // namespace wifi
