// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "wifi.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <vector>
#include "../../engine/networks.h"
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
engine::Networks known;  // The home networks remembered. The first is the one joined.
std::string address_text;
bool want_home = false;
// Held by whatever has the radio in a mode that isn't the knob's own for a while: a Reach
// beside the access point, and a listen for the settings page.
std::mutex radio;
// As many networks as one listen keeps, the strongest. A house full of plugs and lamps that
// are each a Wi-Fi of their own has more than a few.
constexpr uint16_t most_heard = 48;
std::string trouble;  // Why the knob isn't where its setting says, if it isn't.

void (*changed)() = nullptr;
std::atomic<int> phones{0};       // On the knob's own Wi-Fi.
std::atomic<bool> joined{false};  // The home network has given the knob an address.
std::atomic<bool> stay{false};    // Rejoin if the home network lets go.
SemaphoreHandle_t got_address = nullptr;
SemaphoreHandle_t decided = nullptr;  // There to be taken once the start has ended (wait()).

// A home network may have several access points, and the chip stays with the one it joined
// however far the knob is carried from it. On 2026-12-31 a knob switched on in one room and
// carried to the next kept the first room's, and a firmware that takes 37 seconds was
// coming at under 1 KB a second. So the chip is asked to say when the signal has fallen,
// and the knob then leaves and joins again, which takes the strongest (join()).
//
// "Fallen" is below `poor_dbm`, and at least `fallen_db` worse than it was at the join: a
// knob whose strongest access point is a poor one would otherwise leave it over and over.
// Both are to be tuned on a knob, with the signal that /log says.
constexpr int poor_dbm = -75, fallen_db = 10;
std::atomic<bool> poor{false};       // The chip has said so, and the knob hasn't yet moved.
bool (*free_to_move)() = nullptr;    // False while leaving would interrupt something.

// Asks the chip to say when the signal has fallen, once: it says it one time for each asking.
void watch_signal() {
  wifi_ap_record_t at{};
  if (esp_wifi_sta_get_ap_info(&at) != ESP_OK) return;
  poor = false;
  if (const esp_err_t err = esp_wifi_set_rssi_threshold(std::min<int>(poor_dbm, at.rssi - fallen_db)); err != ESP_OK)
    ESP_LOGW(tag, "A falling signal won't be noticed: %s", esp_err_to_name(err));
}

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
    watch_signal();
    if (changed) changed();
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_BSS_RSSI_LOW) {
    ESP_LOGW(tag, "The home network's signal has fallen to %d dBm", static_cast<int>(static_cast<wifi_event_bss_rssi_low_t *>(data)->rssi));
    poor = true;
    mend();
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

// The network the knob joins, or one with no name if it has been given none. The caller
// holds the lock.
engine::Network joining() { return known.all().empty() ? engine::Network{} : known.all().front(); }

// Where one of a remembered network's two words is kept. The first has the names it had
// when only one was remembered, so a knob that goes back a firmware still finds it.
std::string key(const char *word, size_t which) { return which == 0 ? word : word + std::to_string(which); }

// Listens on every channel, which takes two or three seconds, and gives the networks heard,
// the strongest first. The radio must be in a mode with a station, and not joining.
esp_err_t listen(std::vector<wifi_ap_record_t> &records) {
  esp_err_t err = esp_wifi_scan_start(nullptr, true);
  if (err != ESP_OK) return err;
  uint16_t count = most_heard;
  records.resize(count);
  err = esp_wifi_scan_get_ap_records(&count, records.data());  // Which frees the radio's own list, all of it.
  records.resize(err == ESP_OK ? count : 0);
  return err;
}

std::string name_of(const wifi_ap_record_t &record) {
  const char *text = reinterpret_cast<const char *>(record.ssid);
  return std::string(text, strnlen(text, sizeof record.ssid));
}

// With more than one network remembered, finds which is here and puts it first. With one,
// nothing: the listen would only make every start a few seconds slower.
void choose_from_what_is_heard() {
  {
    const std::lock_guard<std::mutex> guard(lock);
    if (known.all().size() < 2) return;
  }
  std::vector<wifi_ap_record_t> records;
  if (const esp_err_t err = listen(records); err != ESP_OK) {
    ESP_LOGW(tag, "Couldn't listen for the networks remembered (%s), so the newest is tried", esp_err_to_name(err));
    return;
  }
  std::vector<std::string> names;
  for (const wifi_ap_record_t &record : records) names.push_back(name_of(record));

  const std::lock_guard<std::mutex> guard(lock);
  if (known.prefer(names)) ESP_LOGI(tag, "Of the %d networks remembered, \"%s\" is here", static_cast<int>(known.all().size()), joining().name.c_str());
  else ESP_LOGW(tag, "None of the %d networks remembered was heard, so the newest is tried", static_cast<int>(known.all().size()));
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
  choose_from_what_is_heard();
  wifi_config_t config{};
  {
    const std::lock_guard<std::mutex> guard(lock);
    const engine::Network network = joining();
    // A name or password that fills its field has no terminator, which is how the radio wants it.
    network.name.copy(reinterpret_cast<char *>(config.sta.ssid), sizeof config.sta.ssid);
    network.password.copy(reinterpret_cast<char *>(config.sta.password), sizeof config.sta.password);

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
      trouble = "It couldn't join \"" + joining().name + "\" within 20 seconds, so it is on its own Wi-Fi until it is restarted.";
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
    for (size_t which = 0; which < engine::Networks::most; ++which)
      known.load({load(settings, key("name", which).c_str()), load(settings, key("password", which).c_str())});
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
  ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_STA_BSS_RSSI_LOW, on_event, nullptr, nullptr));
  ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_AP_STACONNECTED, on_event, nullptr, nullptr));
  ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_AP_STADISCONNECTED, on_event, nullptr, nullptr));

  if (want_home && !known.all().empty()) {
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

void move_when(bool (*free)()) { free_to_move = free; }

void mend() {
  if (!stay || !poor || (free_to_move && !free_to_move())) return;
  if (!poor.exchange(false)) return;
  ESP_LOGW(tag, "Leaving an access point whose signal has fallen, to join the strongest");
  esp_wifi_disconnect();  // on_event() joins again, and join() said to take the strongest.
}

std::string signal() {
  wifi_ap_record_t at{};
  if (!joined || esp_wifi_sta_get_ap_info(&at) != ESP_OK) return {};
  char text[120];
  snprintf(text, sizeof text, "The home network's signal is %d dBm now, on channel %d from the access point %02x:%02x:%02x:%02x:%02x:%02x.",
           at.rssi, at.primary, at.bssid[0], at.bssid[1], at.bssid[2], at.bssid[3], at.bssid[4], at.bssid[5]);
  return text;
}

std::string where() {
  const std::lock_guard<std::mutex> guard(lock);
  const std::string name = joining().name;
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
  return joining().name;
}

std::vector<std::string> remembered() {
  const std::lock_guard<std::mutex> guard(lock);
  std::vector<std::string> names;
  for (const engine::Network &network : known.all()) names.push_back(network.name);
  return names;
}

bool has_password() {
  const std::lock_guard<std::mutex> guard(lock);
  return !joining().password.empty();
}

bool remember(const std::string &new_name, const std::string *new_password) {
  bool had_none, has_none;
  esp_err_t err;
  {
    const std::lock_guard<std::mutex> guard(lock);
    had_none = known.all().empty();
    known.remember(new_name, new_password);
    has_none = known.all().empty();

    nvs_handle_t settings;
    err = nvs_open(settings_namespace, NVS_READWRITE, &settings);
    if (err == ESP_OK) {
      for (size_t which = 0; which < engine::Networks::most && err == ESP_OK; ++which) {
        // One that is no longer remembered is written as nothing, which loads as none.
        const engine::Network network = which < known.all().size() ? known.all()[which] : engine::Network{};
        err = nvs_set_str(settings, key("name", which).c_str(), network.name.c_str());
        if (err == ESP_OK) err = nvs_set_str(settings, key("password", which).c_str(), network.password.c_str());
      }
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
  radio_ = std::unique_lock<std::mutex>(radio);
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

bool heard(std::vector<Heard> &into, std::string &why) {
  const std::unique_lock<std::mutex> alone(radio, std::try_to_lock);
  if (!alone) {
    why = "the knob is fetching something";
    return false;
  }
  if (stay && !joined) {
    why = "the knob is joining its home network";
    return false;
  }

  // As its own Wi-Fi the knob has no station to listen with, so it has one for the listen.
  // Phones on its Wi-Fi are kept, and wait while it is on other channels.
  wifi_mode_t mode = WIFI_MODE_NULL;
  esp_wifi_get_mode(&mode);
  struct Beside {
    explicit Beside(bool wanted) : on(wanted && esp_wifi_set_mode(WIFI_MODE_APSTA) == ESP_OK) {}
    ~Beside() {
      if (on) esp_wifi_set_mode(WIFI_MODE_AP);
    }
    const bool on;
  } const beside(mode == WIFI_MODE_AP);

  std::vector<wifi_ap_record_t> records;
  if (const esp_err_t err = listen(records); err != ESP_OK) {
    ESP_LOGW(tag, "Couldn't listen for networks: %s", esp_err_to_name(err));
    why = std::string("the Wi-Fi wouldn't listen (") + esp_err_to_name(err) + ")";
    return false;
  }

  const std::lock_guard<std::mutex> guard(lock);
  for (const wifi_ap_record_t &record : records) {
    const std::string name = name_of(record);
    // The strongest of a network's access points came first. One that doesn't say its name
    // can't be chosen from a list, and the knob's own is not somewhere to join.
    const bool had = std::any_of(into.begin(), into.end(), [&](const Heard &heard) { return heard.name == name; });
    if (name.empty() || name == own_name_text || had) continue;
    into.push_back({name, record.rssi >= -55 ? 4 : record.rssi >= -67 ? 3 : record.rssi >= -78 ? 2 : 1,
                    record.authmode == WIFI_AUTH_OPEN, known.knows(name)});
  }
  ESP_LOGI(tag, "Listened for networks and heard %d", static_cast<int>(into.size()));
  return true;
}

}  // namespace wifi
