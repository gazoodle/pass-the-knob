// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Up to four Xbox controllers over Bluetooth LE: ESP-IDF's NimBLE, with its HID host (esp_hidh)
// to connect, pair and find the reports, and the Xbox's report read here. This avoids bringing
// in Bluepad32 and BTstack. A controller needs BLE: a Series X|S, or
// an Xbox One S on firmware 5 or later. Its report's layout is the one in its own HID report map
// (Bluepad32's uni_hid_parser_xboxone.c has a copy).
//
// A controller is paired by holding its pair button while this chip looks for one, which it does
// for 30 seconds when the S3 asks. It then remembers it, and connects it whenever it is switched
// on. A fifth pushes out the one paired longest ago.
//
// The S3 connects to port 7000 over the link (os/main/link.h), and the two talk in lines of text.
// This chip sends, and on each new connection an "on" and a "pad" for each controller already there:
//   on <n> <name>  controller n, 0 to 3, is connected
//   off <n>        and has gone
//   pad <n> <buttons> <hat> <lx> <ly> <rx> <ry> <lt> <rt>
//                  what it is doing, whenever that changes. The buttons are the controller's own
//                  bits: A 0, B 1, X 3, Y 4, LB 6, RB 7, View 10, Menu 11, Xbox 12, the sticks'
//                  presses 13 and 14, and Share 15. The hat is the d-pad, 0 for none and 1 to 8
//                  clockwise from up. The sticks are -128 to 127, right and down positive, and the
//                  triggers 0 to 255.
//   pairing <s>    it looks for a new controller for this many seconds, and 0 when it stops
//   turn <n>       this chip's switch on the ring counted n detents, clockwise positive (main.cpp)
// It takes:
//   pair                              look for a new controller
//   forget                            forget every controller, and let go of those connected
//   rumble <n> <strong> <weak> <ms>   strengths 0 to 100
#include "pads.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include "esp_bt.h"
#include "esp_hidh.h"
#include "esp_private/esp_hidh_private.h"  // To log what esp_hidh found of a controller.
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "lwip/sockets.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

extern "C" void ble_store_config_init(void);  // NimBLE's store in NVS, which no header declares.

namespace pads {
namespace {

const char *const tag = "pads";
constexpr int most = 4;
constexpr uint16_t port = 7000;
constexpr int64_t pairing_time = 30 * 1000 * 1000;  // Microseconds.
constexpr uint8_t xbox_input = 1, xbox_rumble = 3;   // Its reports' numbers.
constexpr size_t xbox_input_size = 16;

// The controllers connected and the S3's connection, under one lock, so a line is never sent
// about a controller half added.
struct Pad {
  esp_hidh_dev_t *dev = nullptr;
  std::string name, last;  // `last` is the last "pad" line sent.
};
std::mutex lock;
std::array<Pad, most> pads;
int client = -1;

std::atomic<int64_t> pairing_until{0};  // esp_timer's time, or 0 when not pairing.

// The pads task does the connecting, since esp_hidh_dev_open() waits for it. Anything else that
// changes what should be scanned for wakes it with no address.
struct Wake {
  bool found;
  ble_addr_t address;
};
QueueHandle_t wakes = nullptr;

void wake() {
  const Wake nothing{};
  xQueueSend(wakes, &nothing, 0);
}

// Sends a line to the S3, if it is there. Called with `lock` held.
void send_locked(const std::string &line) {
  if (client < 0) return;
  if (send(client, line.data(), line.size(), 0) != static_cast<int>(line.size())) {
    ESP_LOGW(tag, "The S3's connection failed while sending (%d), and is closed", errno);
    close(client);
    client = -1;
  }
}

bool pairing() {
  const int64_t until = pairing_until.load();
  return until != 0 && esp_timer_get_time() < until;
}

void stop_pairing() {
  if (pairing_until.exchange(0) != 0) say("pairing 0\n");
}

int slot_of(const esp_hidh_dev_t *dev) {
  for (int n = 0; n < most; n++)
    if (pads[n].dev == dev) return n;
  return -1;
}

bool remembered(const ble_addr_t &address) {
  std::array<ble_addr_t, MYNEWT_VAL(BLE_STORE_MAX_BONDS)> bonded;
  int count = 0;
  if (ble_store_util_bonded_peers(bonded.data(), &count, bonded.size()) != 0) return false;
  for (int each = 0; each < count; each++)
    if (ble_addr_cmp(&bonded[each], &address) == 0) return true;
  return false;
}

bool connected(const uint8_t *bda) {
  const std::lock_guard<std::mutex> guard(lock);
  for (const Pad &pad : pads) {
    const uint8_t *its = pad.dev ? esp_hidh_dev_bda_get(pad.dev) : nullptr;
    if (its && std::memcmp(its, bda, 6) == 0) return true;
  }
  return false;
}

int connected_count() {
  const std::lock_guard<std::mutex> guard(lock);
  int count = 0;
  for (const Pad &pad : pads) count += pad.dev != nullptr;
  return count;
}

// A controller in pairing mode says it is a gamepad, or at least an Xbox one.
bool looks_like_a_pad(const ble_gap_disc_desc &found) {
  ble_hs_adv_fields fields{};
  if (ble_hs_adv_parse_fields(&fields, found.data, found.length_data) != 0) return false;
  constexpr uint16_t gamepad = 0x03c4, joystick = 0x03c3;
  if (fields.appearance_is_present && (fields.appearance == gamepad || fields.appearance == joystick)) return true;
  return fields.name && fields.name_len >= 4 && std::memcmp(fields.name, "Xbox", 4) == 0;
}

// On NimBLE's own task, so it only passes what it finds on. A scan runs until it is cancelled,
// and cancelling one says it is complete, so that is not a reason to scan again.
int heard_advert(ble_gap_event *event, void *) {
  if (event->type != BLE_GAP_EVENT_DISC) return 0;

  const ble_gap_disc_desc &found = event->disc;
  const bool connectable = found.event_type == BLE_HCI_ADV_RPT_EVTYPE_ADV_IND || found.event_type == BLE_HCI_ADV_RPT_EVTYPE_DIR_IND;
  if (connected(found.addr.val)) return 0;  // A report of it would only start the scan again.
  const bool known = remembered(found.addr), pad = looks_like_a_pad(found);
  if (known || pad || found.event_type == BLE_HCI_ADV_RPT_EVTYPE_DIR_IND)
    ESP_LOGI(tag, "Heard %02x:%02x:%02x:%02x:%02x:%02x (address type %u, advert type %u)%s%s", found.addr.val[5], found.addr.val[4],
             found.addr.val[3], found.addr.val[2], found.addr.val[1], found.addr.val[0], found.addr.type, found.event_type,
             known ? ", remembered" : "", pad ? ", a gamepad" : "");
  if (!connectable) return 0;
  if (!known && !(pairing() && pad)) return 0;

  const Wake wanted{true, found.addr};
  xQueueSend(wakes, &wanted, 0);
  return 0;
}

// Scans while there is something to find: a new controller, or a remembered one not yet back.
// A scan is started afresh each time, because it reports each address only once, and a
// controller switched off and on again must be seen again.
void rescan() {
  if (!ble_hs_synced()) return;
  if (ble_gap_disc_active()) ble_gap_disc_cancel();

  int bonds = 0;
  std::array<ble_addr_t, MYNEWT_VAL(BLE_STORE_MAX_BONDS)> bonded;
  ble_store_util_bonded_peers(bonded.data(), &bonds, bonded.size());
  const int connected_now = connected_count();
  const bool wanted = connected_now < most && (pairing() || bonds > connected_now);
  if (!wanted) return;

  ble_gap_disc_params params{};
  params.filter_duplicates = 1;
  params.passive = 1;  // The advert says enough, and nothing is asked of anyone else's devices.
  params.itvl = 160;   // Every 100 ms, for 30 ms, leaving the radio to the Wi-Fi the rest of the time.
  params.window = 48;
  uint8_t own = 0;
  ble_hs_id_infer_auto(0, &own);
  const int rc = ble_gap_disc(own, BLE_HS_FOREVER, &params, heard_advert, nullptr);
  if (rc != 0) ESP_LOGE(tag, "Couldn't start looking for controllers (%d)", rc);
}

void rumble(esp_hidh_dev_t *dev, int strong, int weak, int ms) {
  // Which motors, the two triggers' strengths, the two handles', how long in 10 ms, a delay,
  // and how many times again.
  uint8_t report[8] = {0x03, 0, 0, static_cast<uint8_t>(strong), static_cast<uint8_t>(weak), static_cast<uint8_t>(std::min(ms / 10, 255)), 0, 0};
  const esp_err_t err = esp_hidh_dev_output_set(dev, 0, xbox_rumble, report, sizeof report);
  if (err != ESP_OK) ESP_LOGW(tag, "A rumble wasn't sent: %s", esp_err_to_name(err));
}

void connect(const ble_addr_t &address) {
  if (connected(address.val) || connected_count() >= most) return;
  const bool known = remembered(address);
  if (ble_gap_disc_active()) ble_gap_disc_cancel();  // NimBLE can't connect while it scans.

  ESP_LOGI(tag, "Connecting %s controller %02x:%02x:%02x:%02x:%02x:%02x", known ? "the remembered" : "a new", address.val[5],
           address.val[4], address.val[3], address.val[2], address.val[1], address.val[0]);
  esp_hidh_dev_t *dev = esp_hidh_dev_open(const_cast<uint8_t *>(address.val), ESP_HID_TRANSPORT_BLE, address.type);
  if (!dev) {
    ESP_LOGW(tag, "It didn't connect");
    return;
  }

  int n = -1;
  {
    const std::lock_guard<std::mutex> guard(lock);
    for (n = 0; n < most && pads[n].dev; n++) {
    }
    if (n == most) {
      n = -1;
    } else {
      const char *name = esp_hidh_dev_name_get(dev);
      pads[n] = Pad{dev, name ? name : "Controller", ""};
      send_locked("on " + std::to_string(n) + " " + pads[n].name + "\n");
    }
  }
  if (n < 0) {
    ESP_LOGW(tag, "Four controllers are connected already, so it is let go");
    esp_hidh_dev_close(dev);
    return;
  }
  ESP_LOGI(tag, "Controller %d is %s", n, pads[n].name.c_str());
  int count = 0;
  for (const esp_hidh_dev_report_t *report = dev->reports; report; report = report->next, count++)
    ESP_LOGI(tag, "  its report %u: type %u, mode %u, %u bytes, at %u with its switch at %u, properties %02x", report->report_id, report->report_type,
             report->protocol_mode, report->value_len, report->handle, report->ccc_handle, report->permissions);
  if (count == 0) ESP_LOGW(tag, "  It offered no reports, so nothing it does will be heard");
  if (!known) stop_pairing();
  rumble(dev, 60, 30, 300);  // So whoever holds it knows it worked.
}

// What a controller does, as a "pad" line, from its report. Little-endian: the four sticks of
// 16 bits, the two triggers of 10, the hat in 4 bits, 15 buttons, and Share alone.
std::string describe(int n, const uint8_t *report) {
  const auto u16 = [&](int at) { return report[at] | report[at + 1] << 8; };
  const auto stick = [&](int at) { return (u16(at) >> 8) - 128; };
  const unsigned buttons = (u16(13) & 0x7fff) | (report[15] & 1) << 15;
  char line[80];
  snprintf(line, sizeof line, "pad %d %u %u %d %d %d %d %d %d\n", n, buttons, report[12] & 0x0f, stick(0), stick(2), stick(4), stick(6),
           u16(8) >> 2, u16(10) >> 2);
  return line;
}

// esp_hidh's events, on its own task.
void heard(void *, esp_event_base_t, int32_t id, void *data) {
  auto *event = static_cast<esp_hidh_event_data_t *>(data);
  if (id == ESP_HIDH_INPUT_EVENT) {
    const auto &input = event->input;
    const std::lock_guard<std::mutex> guard(lock);
    const int n = slot_of(input.dev);
    if (n < 0) return;
    if (pads[n].last.empty()) ESP_LOGI(tag, "Controller %d's first report is number %u, of %u bytes", n, input.report_id, input.length);
    if (input.report_id != xbox_input || input.length < xbox_input_size) return;
    std::string line = describe(n, input.data);
    if (line == pads[n].last) return;
    pads[n].last = std::move(line);
    send_locked(pads[n].last);
  } else if (id == ESP_HIDH_CLOSE_EVENT) {
    {
      const std::lock_guard<std::mutex> guard(lock);
      const int n = slot_of(event->close.dev);
      if (n < 0) return;
      ESP_LOGI(tag, "Controller %d has gone (%d)", n, event->close.reason);
      pads[n] = Pad{};
      send_locked("off " + std::to_string(n) + "\n");
    }
    wake();
  }
}

void run(void *) {
  for (;;) {
    rescan();
    const int64_t until = pairing_until.load();
    const TickType_t wait = until ? pdMS_TO_TICKS(std::max<int64_t>(until - esp_timer_get_time(), 0) / 1000) + 1 : portMAX_DELAY;
    Wake woken;
    if (xQueueReceive(wakes, &woken, wait) == pdTRUE) {
      if (woken.found) connect(woken.address);
    } else if (!pairing()) {
      ESP_LOGI(tag, "No new controller was found");
      stop_pairing();
    }
  }
}

void pair(const char *) {
  ESP_LOGI(tag, "Looking for a new controller");
  pairing_until = esp_timer_get_time() + pairing_time;
  say("pairing " + std::to_string(pairing_time / 1000000) + "\n");
  wake();
}

void forget(const char *) {
  ESP_LOGI(tag, "Forgetting every controller");
  stop_pairing();
  std::array<esp_hidh_dev_t *, most> going{};
  {
    const std::lock_guard<std::mutex> guard(lock);
    for (int n = 0; n < most; n++) going[n] = pads[n].dev;
  }
  for (esp_hidh_dev_t *dev : going)
    if (dev) esp_hidh_dev_close(dev);
  const int rc = ble_store_clear();
  if (rc != 0) ESP_LOGE(tag, "The controllers couldn't be forgotten (%d)", rc);
  wake();
}

void rumble_command(const char *rest) {
  int n = -1, strong = 0, weak = 0, ms = 0;
  if (sscanf(rest, "%d %d %d %d", &n, &strong, &weak, &ms) != 4 || n < 0 || n >= most) return;
  esp_hidh_dev_t *dev;
  {
    const std::lock_guard<std::mutex> guard(lock);
    dev = pads[n].dev;
  }
  if (dev) rumble(dev, std::clamp(strong, 0, 100), std::clamp(weak, 0, 100), std::max(ms, 0));
}

void obey(const std::string &line) {
  static const struct {
    const char *word;
    void (*does)(const char *rest);
  } commands[] = {{"pair", pair}, {"forget", forget}, {"rumble", rumble_command}};
  const size_t space = line.find(' ');
  const std::string word = line.substr(0, space);
  for (const auto &command : commands)
    if (word == command.word) return command.does(space == std::string::npos ? "" : line.c_str() + space + 1);
  ESP_LOGW(tag, "The S3 asked for \"%s\", which isn't known", line.c_str());
}

// The S3's connection: one at a time, and a new one replaces the last.
void serve(void *) {
  const int listener = socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);
  address.sin_addr.s_addr = htonl(INADDR_ANY);
  if (listener < 0 || bind(listener, reinterpret_cast<sockaddr *>(&address), sizeof address) != 0 || listen(listener, 1) != 0) {
    ESP_LOGE(tag, "Couldn't listen for the S3 on port %d (%d)", port, errno);
    vTaskDelete(nullptr);
  }

  for (;;) {
    const int s = accept(listener, nullptr, nullptr);
    if (s < 0) continue;
    // A connection whose other end has gone is noticed within a minute, as the S3's phones are.
    const int on = 1, idle = 20, interval = 10, count = 3;
    setsockopt(s, SOL_SOCKET, SO_KEEPALIVE, &on, sizeof on);
    setsockopt(s, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof idle);
    setsockopt(s, IPPROTO_TCP, TCP_KEEPINTVL, &interval, sizeof interval);
    setsockopt(s, IPPROTO_TCP, TCP_KEEPCNT, &count, sizeof count);
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
    ESP_LOGI(tag, "The S3 is listening");
    {
      const std::lock_guard<std::mutex> guard(lock);
      if (client >= 0) close(client);
      client = s;
      for (int n = 0; n < most; n++)
        if (pads[n].dev) send_locked("on " + std::to_string(n) + " " + pads[n].name + "\n" + pads[n].last);
    }

    std::string pending;
    char buffer[128];
    for (int got; (got = recv(s, buffer, sizeof buffer, 0)) > 0;) {
      pending.append(buffer, got);
      for (size_t end; (end = pending.find('\n')) != std::string::npos; pending.erase(0, end + 1)) obey(pending.substr(0, end));
    }
    ESP_LOGI(tag, "The S3 has stopped listening");
    const std::lock_guard<std::mutex> guard(lock);
    if (client == s) {
      close(s);
      client = -1;
    }
  }
}

// What happens to every connection, for the log: esp_hidh says little about pairing.
ble_gap_event_listener watcher;
int watch(ble_gap_event *event, void *) {
  if (event->type == BLE_GAP_EVENT_ENC_CHANGE) ESP_LOGI(tag, "Encryption on connection %u: %d", event->enc_change.conn_handle, event->enc_change.status);
  else if (event->type == BLE_GAP_EVENT_DISCONNECT) ESP_LOGI(tag, "Disconnected: reason %d", event->disconnect.reason);
  else if (event->type == BLE_GAP_EVENT_CONNECT) ESP_LOGI(tag, "Connected: status %d", event->connect.status);
  else if (event->type == BLE_GAP_EVENT_NOTIFY_RX) {
    static int count = 0;
    if (++count <= 3 || count % 500 == 0)
      ESP_LOGI(tag, "Notification %d: attribute %u, %u bytes", count, event->notify_rx.attr_handle, OS_MBUF_PKTLEN(event->notify_rx.om));
  }
  return 0;
}

void host(void *) {
  nimble_port_run();  // Returns only if NimBLE is stopped, which it never is.
  nimble_port_freertos_deinit();
}

}  // namespace

void say(const std::string &line) {
  const std::lock_guard<std::mutex> guard(lock);
  send_locked(line);
}

void start() {
  wakes = xQueueCreate(8, sizeof(Wake));

  // Only Bluetooth LE: the controller's memory for classic Bluetooth goes back to the heap.
  ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));
  ESP_ERROR_CHECK(nimble_port_init());
  ble_hs_cfg.sync_cb = wake;  // Before esp_hidh_init(), whose own calls this one on.
  esp_hidh_config_t config{};
  config.callback = heard;
  config.event_stack_size = 4096;
  ESP_ERROR_CHECK(esp_hidh_init(&config));
  // Pairing as an Xbox controller will have it: bonding by legacy pairing, with no Secure
  // Connections, which esp_hidh switches on. With them the controller paired, encrypted and
  // rumbled, but went on advertising with its logo flashing and sent nothing (2026-12-14).
  // Bluepad32's uni_bt_le.c found the same on this chip, and asukiaaa's Xbox library for it
  // bonds this way too. esp_hidh also says it has a keyboard; a controller has neither keys nor
  // a screen, so nothing must wait for a passkey nobody can type.
  ble_hs_cfg.sm_io_cap = BLE_HS_IO_NO_INPUT_OUTPUT;
  ble_hs_cfg.sm_sc = 0;
  ble_hs_cfg.sm_mitm = 0;
  ble_hs_cfg.sm_our_key_dist = ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
  // A name, in NimBLE's GAP service, for whatever the controller asks of this side.
  ble_svc_gap_init();
  ble_svc_gatt_init();
  ble_svc_gap_device_name_set("Pass the Knob");
  ble_hs_cfg.store_status_cb = ble_store_util_status_rr;  // A fifth controller pushes out the oldest.
  ble_store_config_init();
  ble_gap_event_listener_register(&watcher, watch, nullptr);
  nimble_port_freertos_init(host);

  xTaskCreate(run, "pads", 4096, nullptr, 5, nullptr);
  xTaskCreate(serve, "pads link", 4096, nullptr, 5, nullptr);
}

}  // namespace pads
