// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "provenance.h"

#include <mutex>

#include "esp_log.h"
#include "esp_mac.h"
#include "mbedtls/pk.h"
#include "mbedtls/sha256.h"
#include "nvs.h"
#include "phones.h"

namespace provenance {
namespace {

const char *const tag = "provenance";
constexpr char settings_namespace[] = "provenance", record_key[] = "record";

#ifdef KNOB_MAKERS_KEY
extern const unsigned char key_start[] asm("_binary_provenance_pem_start");
extern const unsigned char key_end[] asm("_binary_provenance_pem_end");
#endif

std::mutex lock;
std::string line;
engine::Origin is;

// Whether the maker's key signed these bytes: an ECDSA signature of their SHA-256, as
// `openssl dgst -sha256 -sign` writes one.
bool genuine([[maybe_unused]] std::string_view bytes, [[maybe_unused]] std::string_view signature) {
#ifdef KNOB_MAKERS_KEY
  struct Key {
    mbedtls_pk_context pk;
    Key() { mbedtls_pk_init(&pk); }
    ~Key() { mbedtls_pk_free(&pk); }
  } key;
  // The key's text ends with the zero the build puts after it, which mbedTLS wants counted.
  if (const int err = mbedtls_pk_parse_public_key(&key.pk, key_start, key_end - key_start)) {
    ESP_LOGE(tag, "The maker's key in this firmware can't be read (-0x%04x), so no record can be checked", -err);
    return false;
  }
  unsigned char hash[32];
  mbedtls_sha256(reinterpret_cast<const unsigned char *>(bytes.data()), bytes.size(), hash, 0);
  return mbedtls_pk_verify(&key.pk, MBEDTLS_MD_SHA256, hash, sizeof hash, reinterpret_cast<const unsigned char *>(signature.data()),
                           signature.size()) == 0;
#else
  ESP_LOGE(tag, "This firmware was built with no maker's key (os/main/provenance.pem), so no record can be checked");
  return false;
#endif
}

bool write(const std::string &text) {
  nvs_handle_t settings;
  esp_err_t err = nvs_open(settings_namespace, NVS_READWRITE, &settings);
  if (err == ESP_OK) {
    err = nvs_set_str(settings, record_key, text.c_str());
    if (err == ESP_OK) err = nvs_commit(settings);
    nvs_close(settings);
  }
  if (err != ESP_OK) ESP_LOGE(tag, "The record couldn't be kept: %s", esp_err_to_name(err));
  return err == ESP_OK;
}

esp_err_t say(httpd_req_t *req) {
  const engine::Origin now = origin();
  const std::string text = "mac " + mac() + "\nsays " + now.about + "\nrecord " + record() + "\n";
  httpd_resp_set_type(req, "text/plain; charset=utf-8");
  return httpd_resp_sendstr(req, text.c_str());
}

esp_err_t take(httpd_req_t *req) {
  std::string offered;
  if (!phones::receive(req, engine::provenance::longest, offered)) return ESP_FAIL;
  while (!offered.empty() && (offered.back() == '\n' || offered.back() == '\r' || offered.back() == ' ')) offered.pop_back();

  httpd_resp_set_type(req, "text/plain; charset=utf-8");
  const engine::Origin would = engine::origin(offered, mac(), genuine);
  if (would.kind != engine::Origin::Kind::made) {
    ESP_LOGW(tag, "A record was offered and refused: %s", would.about.c_str());
    httpd_resp_set_status(req, "400 Bad Request");
    return httpd_resp_sendstr(req, ("Not kept: " + would.about + ".\n").c_str());
  }
  if (!write(offered)) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "The record couldn't be kept");
  {
    const std::lock_guard<std::mutex> guard(lock);
    line = offered;
    is = would;
  }
  ESP_LOGI(tag, "Its maker's record is kept: %s", would.about.c_str());
  return httpd_resp_sendstr(req, ("Kept: " + would.about + ".\n").c_str());
}

}  // namespace

std::string mac() {
  uint8_t bytes[6] = {};
  esp_efuse_mac_get_default(bytes);
  char text[13];
  snprintf(text, sizeof text, "%02x%02x%02x%02x%02x%02x", bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5]);
  return text;
}

void start() {
  std::string kept;
  nvs_handle_t settings;
  if (nvs_open(settings_namespace, NVS_READONLY, &settings) == ESP_OK) {
    size_t size = 0;
    if (nvs_get_str(settings, record_key, nullptr, &size) == ESP_OK && size > 1) {
      kept.resize(size);
      nvs_get_str(settings, record_key, kept.data(), &size);
      kept.resize(size - 1);  // Without the terminator.
    }
    nvs_close(settings);
  }

  const engine::Origin found = engine::origin(kept, mac(), genuine);
  ESP_LOGI(tag, "The chip is %s. %s", mac().c_str(), found.about.c_str());
  const std::lock_guard<std::mutex> guard(lock);
  line = kept;
  is = found;
}

engine::Origin origin() {
  const std::lock_guard<std::mutex> guard(lock);
  return is;
}

std::string record() {
  const std::lock_guard<std::mutex> guard(lock);
  return line;
}

void restore(const std::string &kept) {
  if (!kept.empty()) write(kept);
}

void serve(httpd_handle_t server) {
  httpd_uri_t get{};
  get.uri = "/provenance";
  get.method = HTTP_GET;
  get.handler = say;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &get));

  httpd_uri_t post{};
  post.uri = "/provenance";
  post.method = HTTP_POST;
  post.handler = take;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &post));
}

}  // namespace provenance
