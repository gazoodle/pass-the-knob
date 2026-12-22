// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "update.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <dirent.h>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>
#include "../../engine/card.h"
#include "../../engine/pack.h"
#include "../../engine/release.h"
#include "battery.h"
#include "board.h"
#include "diag.h"
#include "esp_app_desc.h"
#include "esp_https_ota.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "link.h"
#include "nvs.h"
#include "packs.h"
#include "wifi.h"

namespace update {
namespace {

namespace release = engine::release;

const char *const tag = "update";
// With the firmware's address (config.cpp), so a factory reset forgets both.
constexpr char settings_namespace[] = "update";
constexpr char setting[] = "release";

using File = std::unique_ptr<FILE, int (*)(FILE *)>;

// Read by the engine's task and the web server's, and written by the task that looks or installs.
std::mutex lock;
std::string where = CONFIG_KNOB_RELEASES;  // The release's address: the build's, until one is saved.
engine::Update now;                // What the engine is told.
std::vector<release::Part> fetch;  // What the last look found to fetch.
std::string looked = "Not looked for since the knob started.";
std::atomic<bool> busy{false};     // A look or an install is running. One at a time.

// A file staged on the card, removed however the work with it ends.
struct Staged {
  const std::string path;
  explicit Staged(const char *name) : path(board::arrival(name)) {}
  ~Staged() { remove(path.c_str()); }
};

// The version a pack on the card says it is, or nothing: for a pack that isn't there, isn't
// whole, or was made before packs had versions. Any of those is older than every release.
std::string version_of(const std::string &pack_path) {
  const File file(fopen(pack_path.c_str(), "rb"), fclose);
  engine::Pack pack;
  const auto read = [&](uint64_t offset, size_t length, uint8_t *into) {
    return fseek(file.get(), static_cast<long>(offset), SEEK_SET) == 0 && fread(into, 1, length, file.get()) == length;
  };
  if (!file || !pack.open(read)) return "";
  const engine::Pack::File *version = pack.find("version");
  if (!version || version->size > 32) return "";

  std::string said(version->size, '\0');
  if (!read(version->offset, said.size(), reinterpret_cast<uint8_t *>(said.data()))) return "";
  return said.substr(0, said.find_first_of(" \r\n"));
}

// Each part the knob has, and its version. A second chip that doesn't answer is left out,
// and `second` says so, because it can't be sent a firmware either.
std::map<std::string, std::string> installed(bool &second) {
  std::map<std::string, std::string> has{{"os", esp_app_get_description()->version}};

  const link_to_esp32::About chip = link_to_esp32::learn();
  second = !chip.address.empty();
  if (second) has["esp32"] = chip.version;

  const std::string root = board::card_root;
  has["console"] = version_of(root + "/" + engine::Card::own_pages);
  has["emit"] = version_of(root + "/" + engine::Card::film);
  static constexpr std::string_view ending = ".pack";
  const std::unique_ptr<DIR, int (*)(DIR *)> games(opendir((root + "/games").c_str()), closedir);
  for (const dirent *entry = games ? readdir(games.get()) : nullptr; entry; entry = readdir(games.get())) {
    const std::string name = entry->d_name;
    if (name.size() > ending.size() && name.compare(name.size() - ending.size(), ending.size(), ending) == 0)
      has[name.substr(0, name.size() - ending.size())] = version_of(root + "/games/" + name);
  }
  return has;
}

// A file's name is put on the end of the release's address, and a pack's is its place on the
// card, so a list can name only plain files, and a pack only as its part is called.
bool plain(const release::Part &part) {
  const bool simple = !part.file.empty() && part.file[0] != '.' && std::all_of(part.file.begin(), part.file.end(), [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
  });
  return simple && (part.name == "os" || part.name == "esp32" || part.file == part.name + ".pack");
}

// Tells the engine, and the log, what an install is doing where there is nothing to measure.
void say(const std::string &doing, bool installing, bool fault = false) {
  ESP_LOG_LEVEL(fault ? ESP_LOG_ERROR : ESP_LOG_INFO, tag, "%s", doing.c_str());
  {
    const std::lock_guard<std::mutex> guard(lock);
    now.doing = doing;
    now.installing = installing;
    now.percent = -1;
  }
  board::update_changed();
}

// Reads the release's list and works out what to fetch. False, with why, if it couldn't.
bool find(const std::string &from, std::vector<release::Part> &wanted, std::string &why) {
  const Staged list(release::list_name);
  if (!packs::download(from + "/" + release::list_name, list.path.c_str(), why)) return false;

  std::string text(release::longest_list, '\0');
  {
    const File file(fopen(list.path.c_str(), "rb"), fclose);
    text.resize(file ? fread(text.data(), 1, text.size(), file.get()) : 0);
  }
  std::vector<release::Part> parts = release::listed(text);
  if (parts.empty()) return why = "what is at its address is not a release's list", false;

  bool second = false;
  const std::map<std::string, std::string> has = installed(second);
  parts.erase(std::remove_if(parts.begin(), parts.end(), [&](const release::Part &part) {
                if (!plain(part)) ESP_LOGW(tag, "The release's line for %s is passed over: %s is not a name it may give", part.name.c_str(), part.file.c_str());
                return !plain(part) || (part.name == "esp32" && !second);
              }), parts.end());
  if (!second) ESP_LOGW(tag, "The second chip isn't answering, so nothing is offered for it");
  wanted = release::wanted(parts, has);
  return true;
}

// `at_start` is the look the knob makes by itself, which is only for a knob on a home network.
void looking(void *at_start) {
  if (at_start) wifi::wait();
  std::string from, result;
  {
    const std::lock_guard<std::mutex> guard(lock);
    from = where;
  }

  std::vector<release::Part> wanted;
  if (at_start && wifi::own()) {
    // A knob that is its own Wi-Fi has people joining it, and leaves them alone unless
    // someone holds its About page.
    result = "Not looked for, because the knob is its own Wi-Fi.";
  } else if (wifi::network().empty()) {
    result = "None, because the knob has not been given a home network.";
  } else if (from.empty()) {
    result = "None, because the knob has not been given a release's address.";
  } else {
    const wifi::Reach reach;
    std::string why;
    if (!reach.ok()) result = "Couldn't look: " + reach.why() + ".";
    else if (!find(from, wanted, why)) result = "Couldn't look: " + why + ".";
    else result = wanted.empty() ? "Nothing new." : "";
  }

  const std::string news = release::news(wanted);
  ESP_LOGI(tag, "Looked for an update at %s: %s", from.c_str(), news.empty() ? result.c_str() : news.c_str());
  {
    const std::lock_guard<std::mutex> guard(lock);
    looked = result;
    fetch = wanted;
    now.news = news;
    now.version = release::version(wanted);
    now.doing.clear();
    now.percent = -1;
  }
  board::update_changed();
  busy = false;
  vTaskDelete(nullptr);
}

// Knob OS on its way into the spare slot. Left unfinished, for whatever reason, it is
// abandoned, and the knob goes on booting what it runs.
struct Slot {
  esp_https_ota_handle_t handle = nullptr;
  // While one of these lives a firmware is being written, whoever asked for it (writing()).
  inline static std::atomic<int> open{0};
  // The engine is told as one begins and ends, and shows that the knob is updating.
  Slot() {
    ++open;
    board::update_changed();
  }
  Slot(const Slot &) = delete;
  ~Slot() {
    if (handle) esp_https_ota_abort(handle);
    --open;
    board::update_changed();
  }

  // Fetches the firmware at the address into the slot and checks it arrived whole.
  esp_err_t fetch(const std::string &url, const std::function<void(size_t)> &arrived = {}) {
    // ESP-IDF's own refusal of plain HTTP only asks that a certificate is named, which it is.
    if (!packs::allowed(url)) return ESP_ERR_NOT_ALLOWED;
    esp_http_client_config_t http = packs::request(url.c_str());
    http.keep_alive_enable = true;
    esp_https_ota_config_t ota{};
    ota.http_config = &http;
    esp_err_t err = esp_https_ota_begin(&ota, &handle);
    if (err != ESP_OK) return handle = nullptr, err;

    int had = 0;
    while ((err = esp_https_ota_perform(handle)) == ESP_ERR_HTTPS_OTA_IN_PROGRESS) {
      const int has = esp_https_ota_get_image_len_read(handle);
      if (arrived) arrived(has - had);
      had = has;
    }
    if (err == ESP_OK && !esp_https_ota_is_complete_data_received(handle)) err = ESP_ERR_INVALID_SIZE;
    return err;
  }

  // Checks the image and makes it the one to boot.
  esp_err_t finish() { return esp_https_ota_finish(std::exchange(handle, nullptr)); }
};

// Packs that have been fetched and checked and wait to be put in place. Any still waiting
// at the end are removed, and the card is as it was.
struct Waiting {
  std::vector<std::pair<std::string, size_t>> packs;  // Each one's place on the card, and its size.
  ~Waiting() {
    for (const auto &[path, size] : packs) remove(board::arrival(path).c_str());
  }
};

// How far one of an install's two parts has got, told to the engine at each new hundredth.
class Gauge {
 public:
  Gauge(const char *doing, size_t total) : doing_(doing), total_(total) { tell(); }
  void add(size_t bytes) {
    done_ += bytes;
    const int percent = total_ == 0 ? -1 : static_cast<int>(std::min<uint64_t>(done_ * 100ull / total_, 99));
    if (percent != percent_) percent_ = percent, tell();
  }
  // All of it, whatever the sizes in the release's list came to.
  void full() {
    if (total_ != 0) percent_ = 100, tell();
  }

 private:
  void tell() {
    {
      const std::lock_guard<std::mutex> guard(lock);
      now.doing = doing_;
      now.installing = true;
      now.percent = percent_;
    }
    board::update_changed();
  }
  const char *doing_;
  uint64_t total_, done_ = 0;
  int percent_ = total_ == 0 ? -1 : 0;
};

// Fetches everything, and only then installs it. Empty if all of it went, or why it stopped.
// `written` is whether the new Knob OS is the one to boot, when only a restart is left to do
// for it. Until then nothing on the knob has changed.
std::string fetch_all(const std::string &from, const std::vector<release::Part> &parts, bool &written) {
  const wifi::Reach reach;
  if (!reach.ok()) return reach.why();
  if (battery::low()) return "the battery is low. Plug the knob in";

  // The sizes are the list's, so a list without them has nothing to measure by.
  size_t total = 0;
  bool sized = true;
  for (const release::Part &part : parts) total += part.size, sized = sized && part.size != 0;
  if (!sized) total = 0;

  // Knob OS is fetched last. Its download keeps its HTTPS connection until it is installed,
  // and a second one opened beside it ran the knob out of memory in the certificate check
  // (2026-12-18, mbedTLS 0x4290, the first update from GitHub): only one may be open at once.
  std::vector<release::Part> order(parts);
  std::stable_partition(order.begin(), order.end(), [](const release::Part &part) { return part.name != "os"; });

  Slot slot;
  Waiting waiting;
  const release::Part *os = nullptr, *second = nullptr;
  const Staged chip("knob-esp32.bin");
  {
    ESP_LOGI(tag, "Downloading %u KB", static_cast<unsigned>(total / 1024));
    Gauge gauge("Downloading", total);
    const auto arrived = [&](size_t bytes) { gauge.add(bytes); };
    for (const release::Part &part : order) {
      const std::string url = from + "/" + part.file;
      std::string why, path;
      if (part.name == "os") {
        os = &part;
        const esp_err_t err = slot.fetch(url, arrived);
        if (err != ESP_OK) return std::string("Knob OS couldn't be fetched (") + esp_err_to_name(err) + ")";
      } else if (part.name == "esp32") {
        second = &part;
        if (!packs::download(url, chip.path.c_str(), why, arrived)) {
          ESP_LOGE(tag, "The second chip's firmware was not fetched: %s", why.c_str());
          return "the second chip's firmware was not fetched. The log says why";
        }
      } else {
        if (!packs::stage(url, why, path, arrived)) {
          ESP_LOGE(tag, "%s", why.c_str());
          return part.file + " was not fetched. The log says why";
        }
        waiting.packs.emplace_back(path, part.size);
      }
    }
    gauge.full();
  }

  ESP_LOGI(tag, "Installing");
  Gauge gauge("Installing", total);
  if (os) {
    const esp_err_t err = slot.finish();
    if (err != ESP_OK) return std::string("what was fetched is not a Knob OS for this knob (") + esp_err_to_name(err) + ")";
    written = true;
    gauge.add(os->size);
  }
  // A pack is put in place on the board's task, which takes a second or two for each.
  while (!waiting.packs.empty()) {
    const auto [path, size] = waiting.packs.back();
    waiting.packs.pop_back();
    board::card_arrived(path);
    if (!board::settle()) return path + " was not put in place within 30 seconds";
    gauge.add(size);
  }
  if (second) {
    std::string why;
    if (!link_to_esp32::update(chip.path.c_str(), why, [&](size_t bytes) { gauge.add(bytes); })) {
      ESP_LOGE(tag, "The second chip was not updated: %s", why.c_str());
      return "the second chip was not updated. The log says why";
    }
  }
  gauge.full();
  return "";
}

void installing(void *) {
  std::string from;
  std::vector<release::Part> parts;
  {
    const std::lock_guard<std::mutex> guard(lock);
    from = where;
    parts = fetch;
  }

  bool written = false;
  const std::string why = fetch_all(from, parts, written);
  if (written) {
    // The new Knob OS is the one to boot whatever else happened, so the knob goes to it now.
    // What failed is in the log it saves, and the look at the next start offers it again.
    vTaskDelay(pdMS_TO_TICKS(1000));  // Long enough for the full ring to be seen.
    say(why.empty() ? "Restarting" : "Restarting. Not all of it: " + why, true, !why.empty());
    vTaskDelay(pdMS_TO_TICKS(why.empty() ? 1000 : 5000));  // Long enough to be read.
    diag::save();
    esp_restart();
  }

  if (why.empty()) {
    vTaskDelay(pdMS_TO_TICKS(1000));  // Long enough for the full ring to be seen.
    const std::lock_guard<std::mutex> guard(lock);
    fetch.clear();
    now.news.clear();
    now.version.clear();
    looked = "Nothing new.";
  }
  say(why.empty() ? "Updated" : "Not updated: " + why, false, !why.empty());
  busy = false;
  vTaskDelete(nullptr);
}

// Room for TLS, which a fetch from GitHub uses.
constexpr uint32_t stack = 8192;

// Starts a look or an install on a task of its own, unless one is running. An install says
// that it has begun before its task can say anything else.
void run(TaskFunction_t task, bool install, bool at_start = false) {
  if (busy.exchange(true)) {
    if (install) say("Not started: the knob is still looking. Try again", false, true);
    else ESP_LOGW(tag, "A look or an install is running already, so another look isn't started");
    return;
  }
  if (install) say("Starting", true);
  static char start;
  if (xTaskCreate(task, install ? "install" : "look", stack, at_start ? &start : nullptr, 5, nullptr) == pdPASS) return;
  busy = false;
  say("Not started: there was no memory for it", false, true);
}

}  // namespace

void start() {
  nvs_handle_t settings;
  if (nvs_open(settings_namespace, NVS_READONLY, &settings) == ESP_OK) {
    size_t size = 0;
    if (nvs_get_str(settings, setting, nullptr, &size) == ESP_OK && size > 1) {
      const std::lock_guard<std::mutex> guard(lock);
      where.resize(size);
      nvs_get_str(settings, setting, where.data(), &size);
      where.resize(size - 1);  // Without the terminator.
    }
    nvs_close(settings);
  }

  run(looking, false, true);
}

std::string address() {
  const std::lock_guard<std::mutex> guard(lock);
  return where;
}

bool remember(std::string address) {
  while (!address.empty() && (address.back() == '/' || address.back() == ' ')) address.pop_back();

  nvs_handle_t settings;
  esp_err_t err = nvs_open(settings_namespace, NVS_READWRITE, &settings);
  if (err == ESP_OK) {
    err = nvs_set_str(settings, setting, address.c_str());
    if (err == ESP_OK) err = nvs_commit(settings);
    nvs_close(settings);
  }
  if (err != ESP_OK) {
    ESP_LOGE(tag, "Couldn't save the release's address: %s", esp_err_to_name(err));
    return false;
  }

  const std::lock_guard<std::mutex> guard(lock);
  // None saved is the build's own, now as it will be at the next start.
  where = address.empty() ? CONFIG_KNOB_RELEASES : std::move(address);
  return true;
}

engine::Update state() {
  const std::lock_guard<std::mutex> guard(lock);
  return now;
}

void look() { run(looking, false); }
void install() { run(installing, true); }

std::string words() {
  const std::lock_guard<std::mutex> guard(lock);
  if (!now.news.empty()) return "New: " + now.news + ". The Update page on the knob's screen installs it.";
  return looked;
}

bool writing() { return Slot::open > 0; }

esp_err_t firmware(const std::string &url) {
  Slot slot;
  const esp_err_t err = slot.fetch(url);
  return err == ESP_OK ? slot.finish() : err;
}

}  // namespace update
