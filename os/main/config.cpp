// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
#include "config.h"

#include <atomic>
#include <memory>
#include <mutex>
#include "battery.h"
#include "cJSON.h"
#include "diag.h"
#include "esp_crt_bundle.h"
#include "esp_https_ota.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "packs.h"
#include "screen.h"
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
      esp_http_client_config_t http{};
      http.url = from.c_str();
      http.timeout_ms = 10000;
      http.crt_bundle_attach = esp_crt_bundle_attach;
      http.keep_alive_enable = true;
      esp_https_ota_config_t ota{};
      ota.http_config = &http;
      const esp_err_t err = esp_https_ota(&ota);  // Checks the image and makes it the one to boot.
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
    esp_wifi_stop();  // It keeps settings of its own, and must not write them while they are erased.
    nvs_flash_deinit();
    const esp_err_t err = nvs_flash_erase();
    if (err == ESP_OK) ESP_LOGI(tag, "Every setting is erased");
    else ESP_LOGE(tag, "The settings couldn't be erased, and are as they were: %s", esp_err_to_name(err));
  }
  restart();
}

std::string escaped(const std::string &text) {
  std::string out;
  for (const char c : text) {
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '"') out += "&quot;";
    else out += c;
  }
  return out;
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

std::string page(std::string_view with) {
  const std::string name = wifi::network();
  const bool home = wifi::home();
  const std::lock_guard<std::mutex> guard(lock);
  // The key the page posts with. Only the knob's own is ever written into a page, never what
  // came in the address. A knob with no home network asks for none, so nothing is given away
  // by handing it over, and the page goes on working once a network is saved.
  const std::string posts_with = with == key || name.empty() ? key : std::string();
  std::string html =
      "<!DOCTYPE html><html><head><meta name=viewport content='width=device-width'><title>The knob's settings</title>"
      "<style>body{font-family:sans-serif;overflow-wrap:anywhere}input{width:100%;box-sizing:border-box;"
      "font-size:1em;margin:.2em 0 .8em}button{font-size:1em;margin:0 .5em .5em 0}</style></head><body>"
      "<h1>The knob's settings</h1><p>" + escaped(wifi::where()) + "</p><p>" + battery::report() +
      "</p><p><a href=/log>The knob's log</a></p>";
#ifdef CONFIG_KNOB_DEV
  html += "<p><b>This is a development build: anyone who can reach the knob can change these settings.</b></p>";
#endif
  if (!allowed(with)) {
    html += "<p>To change the knob's settings, scan the settings code on the knob's screen. It carries a key, "
            "and this page was opened without the current one.</p></body></html>";
    return html;
  }

  html += "<h2>Home network</h2><p>The knob can join a Wi-Fi network and be reached there, in place of being its "
          "own. If it can't join, it goes back to its own Wi-Fi. The password is sent to the knob over the Wi-Fi "
          "this page came by.</p>"
          "<label>Wi-Fi name<input id=ssid value=\"" + escaped(name) + "\"></label>"
          "<label>Wi-Fi password (" + (wifi::has_password() ? "one is saved; empty keeps it" : "none saved") +
          ")<input id=password type=password></label><p><button id=save>Save</button>" +
          (home ? "<button id=own>Save, and go back to the knob's own Wi-Fi</button>"
                : "<button id=join>Save, and join this network</button>") +
          "</p><h2>Screen</h2><p><button id=turn>Turn the screen a quarter</button></p>"
          "<label>Brightness<input id=brightness type=range min=10 max=100 value=" + std::to_string(screen::brightness()) + "></label>"
          "<h2>Update</h2><p>" + escaped(status) + "</p>"
          "<p>The knob fetches its firmware from this address. If the knob is on its own Wi-Fi and a home "
          "network is saved, it joins that for the update.</p>"
          "<label>Firmware address<input id=url value=\"" + escaped(url) + "\" placeholder='http://...'></label>"
          "<p><button id=go>Save, and update now</button></p>"
          "<h2>Games</h2><p>The knob fetches a game, or the console's own pages, as a pack from this address, and "
          "puts it on its card. A game that is playing starts again.</p>"
          "<label>Pack address<input id=pack placeholder='http://.../yule.pack'></label>"
          "<p><button id=getpack>Fetch this pack</button></p>"
          "<h2>Start again</h2><p>This forgets the home network and every other setting, and leaves the knob as it "
          "was when new. Its firmware stays as it is.</p><p><button id=reset>Forget everything</button> "
          "<button id=really hidden>Yes, forget everything</button></p><p id=result></p>"
          // The screen's controls and the reset post only themselves. The rest post the form.
          "<script>const post=b=>{b.key='" + posts_with + "';result.textContent='...';"
          "fetch('/config',{method:'POST',body:JSON.stringify(b)}).then(r=>r.text())"
          ".then(t=>result.textContent=t,e=>result.textContent='Failed: '+e)};"
          "const form=more=>{const b={ssid:ssid.value,url:url.value,...more};"
          "if(password.value)b.password=password.value;return b};"
          "const on=(id,make)=>{const e=document.getElementById(id);if(e)e.onclick=()=>post(make())};"
          "on('save',()=>form({}));on('go',()=>form({go:true}));on('join',()=>form({home:true}));"
          "on('own',()=>form({home:false}));on('turn',()=>({turn:true}));on('really',()=>({reset:true}));"
          "on('getpack',()=>({pack:pack.value}));"
          "reset.onclick=()=>really.hidden=false;"
          "brightness.onchange=()=>post({brightness:+brightness.value})</script></body></html>";
  return html;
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

  // The screen, which changes at once.
  if (cJSON_IsTrue(cJSON_GetObjectItem(json.get(), "turn"))) screen::rotate(screen::rotation() + 1);
  if (const cJSON *brightness = cJSON_GetObjectItem(json.get(), "brightness"); cJSON_IsNumber(brightness))
    screen::dim(brightness->valueint);

  // The settings first, whatever else was asked.
  if (const char *name = text("ssid")) {
    const char *password = text("password");
    const std::string given = password ? password : "";
    if (!wifi::remember(name, password ? &given : nullptr)) return "The home network couldn't be saved.";
  }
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

}  // namespace config
