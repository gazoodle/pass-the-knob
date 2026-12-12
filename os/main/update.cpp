// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
#include "update.h"

#include <atomic>
#include <memory>
#include <mutex>
#include "cJSON.h"
#include "esp_crt_bundle.h"
#include "esp_https_ota.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "wifi.h"

namespace update {
namespace {

const char *const tag = "update";
constexpr int64_t window_us = 5 * 60 * 1000000LL;
constexpr char settings_namespace[] = "update";

// The address, and what the update is doing, are read by the server's task and written by the
// update's.
std::mutex lock;
std::string url;
std::string status = "No update has been tried since the knob started.";

std::atomic<int64_t> allowed_until{0};
std::atomic<bool> running{false};

bool allowed() { return esp_timer_get_time() < allowed_until; }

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

// One attempt. Whatever happens, the knob ends on the network it was on, or restarts.
void attempt(void *) {
  std::string from;
  {
    const std::lock_guard<std::mutex> guard(lock);
    from = url;
  }

  {
    const wifi::Reach reach;
    if (!reach.ok()) {
      say("Not updated: " + reach.why() + ".", true);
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
        esp_restart();
      }
      say("Not updated: " + from + " couldn't be fetched or isn't firmware for this knob (" + esp_err_to_name(err) + ")", true);
    }
  }
  running = false;
  vTaskDelete(nullptr);
}

void restart_soon(void *) {
  vTaskDelay(pdMS_TO_TICKS(1000));  // Long enough for the answer to reach the page.
  esp_restart();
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

void allow() {
  allowed_until = esp_timer_get_time() + window_us;
  ESP_LOGI(tag, "Updates are allowed for five minutes, at http://192.168.4.1/update");
}

std::string page() {
  const std::string name = wifi::network();
  const bool home = wifi::home();
  const std::lock_guard<std::mutex> guard(lock);
  std::string html =
      "<!DOCTYPE html><html><head><meta name=viewport content='width=device-width'><title>The knob's upkeep</title>"
      "<style>body{font-family:sans-serif;overflow-wrap:anywhere}input{width:100%;box-sizing:border-box;"
      "font-size:1em;margin:.2em 0 .8em}button{font-size:1em;margin:0 .5em .5em 0}</style></head><body>"
      "<h1>The knob's upkeep</h1><p>" + escaped(wifi::where()) + "</p><p><a href=/log>The knob's log</a></p>";
  if (!allowed()) {
    html += "<p>Changes are not allowed at the moment. Hold a finger on the middle of the knob's screen "
            "to allow them for five minutes, then load this page again.</p></body></html>";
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
          "</p><h2>Update</h2><p>" + escaped(status) + "</p>"
          "<p>The knob fetches its firmware from this address. If the knob is on its own Wi-Fi and a home "
          "network is saved, it joins that for the update.</p>"
          "<label>Firmware address<input id=url value=\"" + escaped(url) + "\" placeholder='http://...'></label>"
          "<p><button id=go>Save, and update now</button></p><p id=result></p>"
          "<script>const post=more=>{const b={ssid:ssid.value,url:url.value,...more};"
          "if(password.value)b.password=password.value;result.textContent='...';"
          "fetch('/update',{method:'POST',body:JSON.stringify(b)}).then(r=>r.text())"
          ".then(t=>result.textContent=t,e=>result.textContent='Failed: '+e)};"
          "const on=(id,more)=>{const e=document.getElementById(id);if(e)e.onclick=()=>post(more)};"
          "on('save',{});on('go',{go:true});on('join',{home:true});on('own',{home:false})</script></body></html>";
  return html;
}

std::string post(std::string_view body, bool &accepted) {
  accepted = false;
  if (!allowed()) return "Not allowed. Hold a finger on the middle of the knob's screen first.";
  if (running) return "An update is under way.";

  const std::unique_ptr<cJSON, void (*)(cJSON *)> json(cJSON_ParseWithLength(body.data(), body.size()), cJSON_Delete);
  if (!json) return "That wasn't understood.";
  const auto text = [&](const char *key) {
    const cJSON *item = cJSON_GetObjectItem(json.get(), key);
    return cJSON_IsString(item) ? item->valuestring : nullptr;
  };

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
    if (xTaskCreate(restart_soon, "restart", 2048, nullptr, 5, nullptr) != pdPASS) return "Saved. Restart the knob to make the change.";
    accepted = true;
    return to_home ? "Saved. The knob is restarting to join that network. Find it there at http://pass-the-knob.local/ "
                     "If it can't join, it comes back as its own Wi-Fi."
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

}  // namespace update
