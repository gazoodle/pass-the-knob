// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "config.h"

#include <atomic>
#include <cstring>
#include <dirent.h>
#include <memory>
#include <mutex>
#include <vector>
#include "../../engine/picture.h"
#include "../../engine/power.h"
#include "../../engine/version.h"
#include "battery.h"
#include "board.h"
#include "cJSON.h"
#include "diag.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "link.h"
#include "esp_random.h"
#include "esp_vfs_fat.h"
#include "esp_wifi.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "packs.h"
#include "pads.h"
#include "phones.h"
#include "provenance.h"
#include "screen.h"
#include "update.h"
#include "sdkconfig.h"
#include "wifi.h"

namespace config {
namespace {

const char *const tag = "config";
// The firmware address was first kept under this name, and a knob in use has one there.
constexpr char settings_namespace[] = "update";

// The address, and what the update is doing, are read by the server's task and written by the
// update's.
std::mutex lock;
std::string url;
std::string pack_url;  // The pack the running fetch is for. Empty when it is the firmware's.
std::string status = "No update has been tried since the knob started.";

std::string key;  // The key in the last link given out. Empty until one is.
std::atomic<bool> running{false};

// Called with the lock held.
bool allowed(std::string_view with) {
#ifdef CONFIG_KNOB_DEV
  return true;  // A development build: see Kconfig.projbuild.
#endif
  return wifi::network().empty() || (!key.empty() && with == key);
}

void say(const std::string &news, bool fault = false) {
  ESP_LOG_LEVEL(fault ? ESP_LOG_ERROR : ESP_LOG_INFO, tag, "%s", news.c_str());
  const std::lock_guard<std::mutex> guard(lock);
  status = news;
}

// Called with the lock held.
esp_err_t save() {
  nvs_handle_t settings;
  esp_err_t err = nvs_open(settings_namespace, NVS_READWRITE, &settings);
  if (err != ESP_OK) return err;
  err = nvs_set_str(settings, "url", url.c_str());
  if (err == ESP_OK) err = nvs_commit(settings);
  nvs_close(settings);
  return err;
}

// Restarts the knob, leaving its log on the card for the next start to show.
[[noreturn]] void restart() {
  diag::save();
  esp_restart();
}

// One attempt, at the firmware or at a pack. Whatever happens, the knob ends on the network it
// was on, or restarts.
void attempt(void *) {
  std::string from, pack;
  {
    const std::lock_guard<std::mutex> guard(lock);
    from = url;
    pack.swap(pack_url);
  }

  {
    const wifi::Reach reach;
    if (!reach.ok()) {
      say(std::string(pack.empty() ? "Not updated: " : "Not fetched: ") + reach.why() + ".", true);
    } else if (!pack.empty()) {
      say("Fetching " + pack + "...");
      std::string news;
      const bool fetched = packs::fetch(pack, news);
      say(news, !fetched);
    } else {
      say("Fetching " + from + "...");
      const esp_err_t err = update::firmware(from);
      if (err == ESP_OK) {
        say("Updated. Restarting into the new firmware.");
        vTaskDelay(pdMS_TO_TICKS(1000));  // Long enough for a page to read that.
        restart();
      }
      say("Not updated: " + from + " couldn't be fetched or isn't firmware for this knob (" + esp_err_to_name(err) + ")", true);
    }
  }
  running = false;
  vTaskDelete(nullptr);
}

// Room for writing the log to the card.
constexpr uint32_t restart_stack = 6144;

// A task that restarts the knob. Given `forget`, it erases every setting first, which leaves
// the knob as it was when new: its own Wi-Fi, with no home network and no key needed.
char forget;
void restart_soon(void *what) {
  vTaskDelay(pdMS_TO_TICKS(1000));  // Long enough for the answer to reach the page.
  if (what == &forget) {
    // The controllers the second chip remembers are something the knob has learnt too.
    if (!pads::forget()) ESP_LOGE(tag, "The second chip isn't listening, so it still remembers its controllers");
    esp_wifi_stop();  // It keeps settings of its own, and must not write them while they are erased.
    nvs_flash_deinit();
    const esp_err_t err = nvs_flash_erase();
    // Where the knob was made is something it was given, not something it learnt, so it is
    // put back (provenance.h).
    if (nvs_flash_init() == ESP_OK) provenance::restore(provenance::record());
    // What the games kept is something the knob has learnt, and goes too (engine/board.h).
    const std::lock_guard<std::mutex> guard(phones::card());
    if (!board::erase(std::string("/") + engine::state_folder)) ESP_LOGE(tag, "What the games kept on the card couldn't all be removed");
    if (!board::erase(std::string("/") + engine::evening_folder)) ESP_LOGE(tag, "What the evening's table kept on the card couldn't all be removed");
    if (err == ESP_OK) ESP_LOGI(tag, "Every setting is erased");
    else ESP_LOGE(tag, "The settings couldn't be erased, and are as they were: %s", esp_err_to_name(err));
  }
  restart();
}

// How many packs are in the card's games folder.
// ponytail: a pack the engine leaves out, for having no game in it, is counted all the same.
// Ask the engine, through the board, if the About page is ever seen to be wrong.
int games_on_card() {
  const std::unique_ptr<DIR, int (*)(DIR *)> folder(opendir((std::string(board::card_root) + "/games").c_str()), closedir);
  int games = 0;
  static constexpr std::string_view ending = ".pack";
  for (const dirent *entry = folder ? readdir(folder.get()) : nullptr; entry; entry = readdir(folder.get())) {
    const std::string_view name = entry->d_name;
    if (name.size() > ending.size() && name.substr(name.size() - ending.size()) == ending) ++games;
  }
  return games;
}

// The start of one of the welcome's files as it is on the card, or nothing.
std::string welcome_file(const char *path, size_t most) {
  const std::unique_ptr<FILE, int (*)(FILE *)> file(fopen((std::string(board::card_root) + "/" + path).c_str(), "rb"), fclose);
  if (!file) return "";
  std::string bytes(most, '\0');
  bytes.resize(fread(bytes.data(), 1, bytes.size(), file.get()));
  return bytes;
}

}  // namespace

void start() {
  nvs_handle_t settings;
  if (nvs_open(settings_namespace, NVS_READONLY, &settings) == ESP_OK) {
    size_t size = 0;
    if (nvs_get_str(settings, "url", nullptr, &size) == ESP_OK && size > 1) {
      const std::lock_guard<std::mutex> guard(lock);
      url.resize(size);
      nvs_get_str(settings, "url", url.data(), &size);
      url.resize(size - 1);  // Without the terminator.
    }
    nvs_close(settings);
  }

  const esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
  if (err != ESP_OK) ESP_LOGE(tag, "Couldn't keep this firmware past a restart: %s", esp_err_to_name(err));
  ESP_LOGI(tag, "Running from %s", esp_ota_get_running_partition()->label);
}

bool restart_in_a_second() {
  ESP_LOGI(tag, "Asked to restart");
  const bool started = xTaskCreate(restart_soon, "restart", restart_stack, nullptr, 5, nullptr) == pdPASS;
  if (!started) ESP_LOGE(tag, "There was no memory to start a restart: nothing is changed");
  return started;
}

bool forget_everything() {
  ESP_LOGI(tag, "Asked to forget everything");
  const bool started = xTaskCreate(restart_soon, "restart", restart_stack, &forget, 5, nullptr) == pdPASS;
  if (!started) ESP_LOGE(tag, "There was no memory to start forgetting: nothing is changed");
  return started;
}

std::string link() {
  const std::string page = wifi::address() + "/config";

  char fresh[9];
  snprintf(fresh, sizeof fresh, "%08x", static_cast<unsigned>(esp_random()));
  const std::lock_guard<std::mutex> guard(lock);
  key = fresh;
  return page + "?k=" + key;
}

std::string card() {
  uint64_t total = 0, free = 0;
  if (esp_vfs_fat_info(board::card_root, &total, &free) != ESP_OK || total == 0) return "No card";
  // A size as people say it: 120 MB, 0.5 GB.
  char size[16];
  if (total >= 500'000'000) snprintf(size, sizeof size, "%.1f GB", total / 1e9);
  else snprintf(size, sizeof size, "%d MB", static_cast<int>(total / 1'000'000));
  return std::to_string(free * 100 / total) + "% free of " + size;
}

std::string state(std::string_view with) {
  const std::string name = wifi::network();
  const std::unique_ptr<cJSON, void (*)(cJSON *)> json(cJSON_CreateObject(), cJSON_Delete);
  const auto text = [&](const char *called, const std::string &value) { cJSON_AddStringToObject(json.get(), called, value.c_str()); };

  // What anyone who can reach the knob may know.
  text("version", esp_app_get_description()->version);
  text("where", wifi::where());
  cJSON_AddBoolToObject(json.get(), "own_wifi", wifi::own());
  text("power", engine::power_words(battery::level()));
  text("update", update::words());
  text("card", card());
  text("engine", engine::version);
  text("address", wifi::address());
  const link_to_esp32::About second = link_to_esp32::about();
  text("second", second.version);
  text("second_address", second.address);
  cJSON_AddNumberToObject(json.get(), "games", games_on_card());
  uint64_t total = 0, free = 0;
  if (esp_vfs_fat_info(board::card_root, &total, &free) == ESP_OK) {
    cJSON_AddNumberToObject(json.get(), "card_bytes", static_cast<double>(total));
    cJSON_AddNumberToObject(json.get(), "card_free", static_cast<double>(free));
  }
#ifdef CONFIG_KNOB_DEV
  cJSON_AddTrueToObject(json.get(), "dev");
#else
  cJSON_AddFalseToObject(json.get(), "dev");
#endif

  const std::lock_guard<std::mutex> guard(lock);
  const bool may = allowed(with);
  cJSON_AddBoolToObject(json.get(), "allowed", may);
  if (may) {
    // The key to post with. A knob with no home network asks for none, so nothing is given
    // away by handing it over, and a page opened without it goes on working once a network
    // is saved.
    text("key", key);
    text("ssid", name);
    cJSON_AddBoolToObject(json.get(), "has_password", wifi::has_password());
    cJSON *remembered = cJSON_AddArrayToObject(json.get(), "networks");
    for (const std::string &network : wifi::remembered()) cJSON_AddItemToArray(remembered, cJSON_CreateString(network.c_str()));
    cJSON_AddBoolToObject(json.get(), "home", wifi::home());
    cJSON_AddNumberToObject(json.get(), "brightness", screen::brightness());
    text("url", url);
    text("release", update::address());
    text("status", status);
    text("welcome", welcome_file(engine::welcome_words_path, engine::longest_welcome));
    cJSON_AddBoolToObject(json.get(), "welcome_bare", !welcome_file(engine::welcome_bare_path, 1).empty());
    cJSON_AddNumberToObject(json.get(), "longest_welcome", engine::longest_welcome);
    const pads::Seen pads = pads::seen();
    cJSON_AddBoolToObject(json.get(), "pads_answering", pads.answering);
    cJSON_AddBoolToObject(json.get(), "pairing", pads.pairing);
    cJSON *names = cJSON_AddArrayToObject(json.get(), "pads");
    for (const std::string &name : pads.names) cJSON_AddItemToArray(names, name.empty() ? cJSON_CreateNull() : cJSON_CreateString(name.c_str()));
  }

  const std::unique_ptr<char, void (*)(void *)> printed(cJSON_PrintUnformatted(json.get()), cJSON_free);
  return printed ? printed.get() : "{}";
}

std::string post(std::string_view body, bool &accepted) {
  accepted = false;
  const std::unique_ptr<cJSON, void (*)(cJSON *)> json(cJSON_ParseWithLength(body.data(), body.size()), cJSON_Delete);
  if (!json) return "That wasn't understood.";
  const auto text = [&](const char *name) {
    const cJSON *item = cJSON_GetObjectItem(json.get(), name);
    return cJSON_IsString(item) ? item->valuestring : nullptr;
  };

  {
    const char *with = text("key");
    const std::lock_guard<std::mutex> guard(lock);
    if (!allowed(with ? with : "")) return "Not allowed. Scan the settings code on the knob's screen again.";
  }
  if (running) return "An update is under way.";

  if (cJSON_IsTrue(cJSON_GetObjectItem(json.get(), "reset"))) {
    if (!forget_everything()) return "The knob couldn't start forgetting.";
    accepted = true;
    return "The knob is forgetting everything and restarting as its own Wi-Fi, \"Pass the Knob\", with its welcome on "
           "the screen.";
  }

#ifdef CONFIG_KNOB_DEV
  // A development build looks for a release and installs it from here too, so that an update
  // can be tried with nobody at the knob. Anywhere else only the knob's own screen does.
  if (const char *act = text("update")) {
    const bool install = std::strcmp(act, "install") == 0;
    if (!install && std::strcmp(act, "look") != 0) return "That wasn't understood.";
    install ? update::install() : update::look();
    accepted = true;
    return "Started. The knob's log says how it goes.";
  }
#endif

  // The controllers, which change no setting here: the second chip remembers them.
  if (const char *pads = text("pads")) {
    const bool pair = std::strcmp(pads, "pair") == 0;
    if (!pair && std::strcmp(pads, "forget") != 0) return "That wasn't understood.";
    if (!(pair ? pads::pair() : pads::forget())) return "The knob's second chip, which looks after the controllers, isn't answering.";
    accepted = true;
    return pair ? "Looking for 30 seconds. Hold the pair button on the top of the controller until its Xbox button flashes "
                  "quickly. It rumbles when it has joined."
                : "Every controller is forgotten. Pair one again to use it.";
  }

  // A pack, which changes no setting.
  if (const char *pack = text("pack")) {
    if (pack[0] == 0) return "There is no pack address to fetch.";
    {
      const std::lock_guard<std::mutex> guard(lock);
      pack_url = pack;
    }
    running = true;
    if (xTaskCreate(attempt, "fetch", 8192, nullptr, 5, nullptr) != pdPASS) {
      running = false;
      say("Not fetched: there was no memory to start the fetch", true);
      return "The fetch couldn't be started.";
    }
    accepted = true;
    return "The fetch has started. Load this page again, or read the knob's log, to see how it went.";
  }

  // The welcome's words, and whether the knob's own are left off, which change nothing else.
  const char *words = text("welcome");
  const cJSON *bare = cJSON_GetObjectItem(json.get(), "welcome_bare");
  if (words || cJSON_IsBool(bare)) {
    if (words && strlen(words) > engine::longest_welcome) return "Those words are too long for the knob's screen.";
    if (words && !board::put(engine::welcome_words_path, words)) return "The words couldn't be written to the card.";
    if (cJSON_IsBool(bare) && !board::put(engine::welcome_bare_path, cJSON_IsTrue(bare) ? "1" : ""))
      return "That couldn't be written to the card.";
    accepted = true;
    return "Saved. The knob's welcome page shows it now.";
  }

  // The screen, which changes at once.
  if (cJSON_IsTrue(cJSON_GetObjectItem(json.get(), "turn"))) board::turn_screen();
  if (const cJSON *brightness = cJSON_GetObjectItem(json.get(), "brightness"); cJSON_IsNumber(brightness))
    screen::dim(brightness->valueint);

  // The settings first, whatever else was asked.
  if (const char *name = text("ssid")) {
    const char *password = text("password");
    const std::string given = password ? password : "";
    if (!wifi::remember(name, password ? &given : nullptr)) return "The home network couldn't be saved.";
  }
  if (const char *release = text("release"); release && !update::remember(release)) return "The release's address couldn't be saved.";
  std::string from;
  {
    const std::lock_guard<std::mutex> guard(lock);
    if (const char *address = text("url")) url = address;
    from = url;
    const esp_err_t err = save();
    if (err != ESP_OK) {
      ESP_LOGE(tag, "Couldn't save the firmware address: %s", esp_err_to_name(err));
      return std::string("The firmware address couldn't be saved (") + esp_err_to_name(err) + ").";
    }
  }
  ESP_LOGI(tag, "Settings saved");

  // Changing mode: saved, and the knob restarts into it.
  const cJSON *home = cJSON_GetObjectItem(json.get(), "home");
  if (cJSON_IsBool(home)) {
    const bool to_home = cJSON_IsTrue(home);
    if (to_home && wifi::network().empty()) return "Saved, but there is no Wi-Fi name to join.";
    if (!wifi::choose(to_home)) return "The change couldn't be saved.";
    if (xTaskCreate(restart_soon, "restart", restart_stack, nullptr, 5, nullptr) != pdPASS) return "Saved. Restart the knob to make the change.";
    accepted = true;
    return to_home ? "Saved. The knob is restarting to join that network. Put this phone back on that Wi-Fi, then scan "
                     "the code on the knob's screen. If the knob can't join, it comes back as its own Wi-Fi."
                   : "Saved. The knob is restarting as its own Wi-Fi, \"Pass the Knob\".";
  }

  if (!cJSON_IsTrue(cJSON_GetObjectItem(json.get(), "go"))) {
    accepted = true;
    return "Saved.";
  }
  if (from.empty()) return "Saved, but there is no firmware address to fetch.";
  running = true;
  if (xTaskCreate(attempt, "update", 8192, nullptr, 5, nullptr) != pdPASS) {
    running = false;
    say("Not updated: there was no memory to start the update", true);
    return "The update couldn't be started.";
  }
  accepted = true;
  return "Saved. The update has started: the knob restarts if it works. Load this page again to see how it went.";
}

std::string welcome_picture(std::string_view key, std::string_view bytes, bool &accepted) {
  accepted = false;
  {
    const std::lock_guard<std::mutex> guard(lock);
    if (!allowed(key)) return "Not allowed. Scan the settings code on the knob's screen again.";
  }
  if (!bytes.empty() && bytes.size() != engine::picture_bytes) return "That isn't a picture the knob can show.";
  if (!board::put(engine::welcome_art_path, bytes)) return "The picture couldn't be written to the card.";
  accepted = true;
  return bytes.empty() ? "The picture is taken away." : "Saved. The knob's welcome page shows it now.";
}

std::string networks(std::string_view key, bool &accepted) {
  accepted = false;
  {
    const std::lock_guard<std::mutex> guard(lock);
    if (!allowed(key)) return "Not allowed. Scan the settings code on the knob's screen again.";
  }
  std::vector<wifi::Heard> heard;
  std::string why;
  if (!wifi::heard(heard, why)) return "The knob can't look for networks now: " + why + ". Type the name in.";

  const std::unique_ptr<cJSON, void (*)(cJSON *)> json(cJSON_CreateArray(), cJSON_Delete);
  for (const wifi::Heard &network : heard) {
    cJSON *one = cJSON_CreateObject();
    cJSON_AddStringToObject(one, "name", network.name.c_str());
    cJSON_AddNumberToObject(one, "bars", network.bars);
    cJSON_AddBoolToObject(one, "open", network.open);
    cJSON_AddBoolToObject(one, "remembered", network.remembered);
    cJSON_AddItemToArray(json.get(), one);
  }
  const std::unique_ptr<char, void (*)(void *)> printed(cJSON_PrintUnformatted(json.get()), cJSON_free);
  if (!printed) return "The knob hasn't the memory to list the networks. Type the name in.";
  accepted = true;
  return printed.get();
}

std::string pack_file(std::string_view key, const std::string &name, size_t size, const std::function<int(char *, size_t)> &read, bool &accepted) {
  accepted = false;
  {
    const std::lock_guard<std::mutex> guard(lock);
    if (!allowed(key)) return "Not allowed. Scan the settings code on the knob's screen again.";
  }
  // One thing is written at a time, as a fetch and an update are, and it is over when this is left.
  if (running.exchange(true)) return "An update is under way.";
  const std::unique_ptr<std::atomic<bool>, void (*)(std::atomic<bool> *)> busy(&running, [](std::atomic<bool> *flag) { *flag = false; });

  std::string news;
  accepted = packs::take(name, size, read, news);
  say(news, !accepted);
  return news;
}

}  // namespace config
