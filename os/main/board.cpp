// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Everything that happens (a detent, a finger, a phone, a timer) is put on one queue, from
// whichever task or interrupt saw it, and run() takes them off one at a time. That is how the
// contract's promise of one thread is kept, and why nothing here or in the engine needs a lock.
#include "board.h"
#include "card_read.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <dirent.h>
#include <memory>
#include <mutex>
#include <set>
#include <sys/stat.h>
#include "../../engine/canvas.h"
#include "../../engine/card.h"
#include "../../engine/gestures.h"
#include "../../engine/power.h"
#include "battery.h"
#include "clone.h"
#include "config.h"
#include "diag.h"
#include "drain.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_random.h"
#include "esp_sleep.h"
#include "esp_task_wdt.h"
#include "esp_app_desc.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "haptic.h"
#include "switches.h"
#include "link.h"
#include "phones.h"
#include "screen.h"
#include "steam.h"
#include "emit.h"
#include "update.h"
#include "wifi.h"

namespace board {
namespace {

const char *const tag = "board";
const char *const fresh = ".new";  // On the end of a file's name while Board::write() is writing it.

// The first eight only say "look": at the knob, the finger, a timer, the network. One of each
// waiting is enough, however many times it happened. The next three each carry a phone, then
// a file's path on the card, as its message, a controller, by its number in `phone`, and what
// a computer told the dial to do, as its message.
enum class Kind : uint8_t { turned, finger, finger_check, hold, wake, idle, beat, rotate, network, update, joined, said, gone, card, pad, dial, settle };
// What each is called in the report after a hang (diag::doing()).
constexpr const char *handling[] = {
    "handling a turn of the knob", "handling a finger", "handling a finger's check", "handling a hold", "handling a wake",
    "handling the idle time", "handling a heartbeat", "handling the screen's turn", "handling the network's change",
    "handling an update's news", "handling a phone joining", "handling what a phone said", "handling a phone going",
    "handling what arrived for the card", "handling a controller", "handling what a computer told the dial", "handling a settle"};
static_assert(sizeof handling / sizeof *handling == static_cast<int>(Kind::settle) + 1);
constexpr int looks = static_cast<int>(Kind::update) + 1;
struct Event {
  Kind kind;
  int phone = 0;
  std::string *message = nullptr;  // Owned by the event, for `said` and `card`.
  engine::Pad pad{};
};

// Calibration: the touch controller interrupts over and over while a finger is down and goes
// quiet when it lifts. This long without an interrupt is taken for the finger coming up.
// Untried: if one touch is reported as several, raise it.
constexpr uint64_t release_ms = 80;
// With nothing done at the knob or by a phone for this long, the screen is dimmed to save the
// battery. Anything done brings it back.
constexpr uint64_t idle_ms = 2 * 60 * 1000;
constexpr uint64_t beat_ms = 5000;  // Between the heartbeats every page is sent (beat(), below).

QueueHandle_t queue = nullptr;
SemaphoreHandle_t settled = nullptr;  // Given when a `settle` event is reached (settle(), below).

// False if the queue was full and the event is lost.
bool post(const Event &event) { return xQueueSend(queue, &event, 0) == pdTRUE; }

// Which looks are waiting in the queue. A look is queued only if one isn't waiting already, so
// they can never fill the queue, however fast they come: on 2026-12-12 touch interrupts during
// start-up filled it and the network's change was lost.
std::atomic<bool> waiting[looks];
std::atomic<bool> playing{false};  // The pages served are a game's, and not the console's.

void look(Kind kind) {
  if (waiting[static_cast<int>(kind)].exchange(true)) return;
  if (post({kind})) return;
  // Only phones' events can have filled it. Not waiting after all, so the next one tries again.
  waiting[static_cast<int>(kind)] = false;
  ESP_LOGE(tag, "The event queue is full: event %d is lost", static_cast<int>(kind));
}

// From the touch controller's interrupt.
void finger_seen() {
  if (waiting[static_cast<int>(Kind::finger)].exchange(true)) return;
  const Event event{Kind::finger};
  BaseType_t higher = pdFALSE;
  // If the queue is full the look is lost, which can't be logged from an interrupt. It is not
  // left marked as waiting, so the next interrupt, or the release timer, catches up.
  if (xQueueSendFromISR(queue, &event, &higher) != pdTRUE) waiting[static_cast<int>(Kind::finger)] = false;
  portYIELD_FROM_ISR(higher);
}

// A one-shot timer that posts an event. It lasts as long as the firmware.
class Timer {
 public:
  explicit Timer(Kind kind) : kind_(kind) {}

  void start() {
    esp_timer_create_args_t args{};
    args.callback = [](void *self) { look(static_cast<Timer *>(self)->kind_); };
    args.arg = this;
    args.name = "board";
    ESP_ERROR_CHECK(esp_timer_create(&args, &timer_));
  }

  // Fires once when the clock reaches `at`, replacing any time set before. `never` only cancels.
  void set(uint64_t at, uint64_t now) {
    esp_timer_stop(timer_);  // An error only says it wasn't running.
    if (at == engine::Board::never) return;
    ESP_ERROR_CHECK(esp_timer_start_once(timer_, (at > now ? at - now : 0) * 1000));
  }

  // Fires again and again, whether or not its event was ever handled.
  void every(uint64_t ms) { ESP_ERROR_CHECK(esp_timer_start_periodic(timer_, ms * 1000)); }

 private:
  Kind kind_;
  esp_timer_handle_t timer_ = nullptr;
};

// Adds the time it lives for to a total.
class Stopwatch {
 public:
  explicit Stopwatch(int64_t &total) : total_(total) {}
  ~Stopwatch() { total_ += esp_timer_get_time() - began_; }

 private:
  int64_t &total_;
  const int64_t began_ = esp_timer_get_time();
};

class Knob : public engine::Board {
 public:
  // How long the event being handled has spent reading the card and sending frames, for run().
  int64_t reading_us = 0, sending_us = 0;

  void listen(engine::Events &events) override { events_ = &events; }

  // Closes the file read() keeps open. run() does it after every event, so a file is never
  // held while the knob waits, and the card's files can be replaced and removed then.
  void let_go() {
    kept_.reset();
    kept_size_ = 0;
    kept_path_.clear();
  }

  bool steam_available() const override { return !screen::introducing() && !dimmed_ && !update::state().installing && !clone::state().installing; }
  bool steaming() const override { return steam::active() || emit::active(); }
  bool start_emit(const engine::Frame &page) override { return emit::start(page); }
  void start_steam(const engine::Frame &page) override { steam::start(page); }
  void wipe(int steps) override { steam::turn(steps); }
  void stop_steam() override {
    emit::stop();
    steam::stop();
    if (shown_) screen::show(shown_->data());
  }

  int animate() {
    if (steaming()) {
      const int wait = emit::active() ? emit::animate() : steam::animate();
      if (wait >= 0) return wait;
      stop_steam();
    }
    if (!shown_ || !screen::introducing()) return 1000;
    const int wait = screen::animate(shown_->data(), dimmed_);
    if (!screen::introducing()) events_->intro_finished();
    return wait;
  }

  const engine::Frame *shown() const { return shown_; }

  void show(const engine::Frame &frame) override {
    static_assert(engine::screen_size == screen::size);
    shown_ = &frame;
    if (steaming()) return;
    if (screen::introducing()) {
      screen::refresh_intro();
      return;
    }
    const int64_t began = esp_timer_get_time();
    screen::show(frame.data());
    sending_us += esp_timer_get_time() - began;
    // Said once at start-up, as a measure to watch, and for every frame when debugging.
    static bool said = false;
    ESP_LOG_LEVEL(said ? ESP_LOG_DEBUG : ESP_LOG_INFO, tag, "Frame sent in %lld ms", (esp_timer_get_time() - began) / 1000);
    said = true;
  }

  void click(engine::Click click) override {
    static constexpr uint8_t effects[] = {haptic::tick, haptic::tap, haptic::faint, haptic::firm, haptic::buzz};  // In Click's order.
    haptic::play(effects[static_cast<int>(click)]);
  }

  bool send(int phone, std::string_view message) override {
    return phones_.count(phone) == 1 && phones::send(phone, message);
  }

  void drop(int phone) override {
    if (phones_.erase(phone) == 1) phones::drop(phone);
  }

  bool read(std::string_view path, uint64_t offset, size_t size, std::vector<uint8_t> &into) override {
    into.clear();
    const Stopwatch reading(reading_us);

    // The file stays open until the event is over, and its length is asked for, not sought.
    // On FAT a seek follows the file's chain from its start, and a file opened afresh starts
    // there again. Opened and sought to its end for every read, listing the 205 files of
    // Colossal Cave's 55 MB pack took over 10 seconds and the watchdog restarted the knob
    // (2026-12-13). Kept open, going through a pack's headers follows the chain once.
    if (!kept_ || kept_path_ != path) {
      let_go();
      kept_.reset(open(path));
      // A write() that the power cut off between its two steps left the whole new file here.
      if (!kept_) kept_.reset(open(std::string(path) + fresh));
      if (!kept_) return false;
      struct stat about {};
      if (fstat(fileno(kept_.get()), &about) != 0 || about.st_size < 0) return let_go(), false;
      kept_size_ = about.st_size;
      kept_path_ = path;
    }
    const uint64_t length = kept_size_;

    if (offset >= length) return true;  // Nothing there to read.
    into.resize(std::min<uint64_t>(size, length - offset));
    if (!read_at(kept_.get(), offset, into.data(), into.size())) {
      ESP_LOGE(tag, "Couldn't read all that was asked of %.*s", static_cast<int>(path.size()), path.data());
      into.clear();
      let_go();
      return false;
    }
    return true;
  }

  // The new file is written whole beside the old one and then takes its place, so the old one
  // is there until the new one is. FAT can't put one file over another in one step: between
  // the two, the new file is found by read() under its own name.
  bool write(std::string_view path, std::string_view bytes) override {
    if (path.find("..") != std::string_view::npos) return false;
    const Stopwatch writing(reading_us);
    let_go();  // FAT won't replace a file that is open.
    const std::string full = std::string(card_root) + "/" + std::string(path), arriving = full + fresh;
    const std::lock_guard<std::mutex> guard(phones::card());  // /card is not listing it meanwhile.

    if (bytes.empty()) {
      remove(arriving.c_str());
      return remove(full.c_str()) == 0 || errno == ENOENT;
    }
    for (size_t slash = full.find('/', strlen(card_root) + 1); slash != std::string::npos; slash = full.find('/', slash + 1)) {
      mkdir(full.substr(0, slash).c_str(), 0775);  // Already there, after the first time.
    }
    bool written;
    {
      const std::unique_ptr<FILE, int (*)(FILE *)> file(fopen(arriving.c_str(), "wb"), fclose);
      written = file && fwrite(bytes.data(), 1, bytes.size(), file.get()) == bytes.size() && fflush(file.get()) == 0 &&
                fsync(fileno(file.get())) == 0;
    }
    if (written) {
      remove(full.c_str());
      written = rename(arriving.c_str(), full.c_str()) == 0;
    }
    if (!written) {
      ESP_LOGE(tag, "Couldn't write %s to the card: %s", full.c_str(), strerror(errno));
      remove(arriving.c_str());
    }
    return written;
  }

  std::vector<std::string> list(std::string_view folder) override {
    std::vector<std::string> names;
    if (folder.find("..") != std::string_view::npos) return names;
    const std::string full = std::string(card_root) + "/" + std::string(folder);
    const std::unique_ptr<DIR, int (*)(DIR *)> entries(opendir(full.c_str()), closedir);
    if (!entries) return names;  // No such folder, as on a card with no games yet.
    while (const dirent *entry = readdir(entries.get()))
      if (entry->d_type == DT_REG) names.emplace_back(entry->d_name);
    std::sort(names.begin(), names.end());
    return names;
  }

  // A game is on while the pages are a game's, and the Wi-Fi may then not leave a poor
  // access point for a better one, which costs every page a few seconds (wifi.h).
  void serve(std::string_view pack) override {
    phones::serve(pack);
    playing = pack != engine::Card::own_pages;
    wifi::mend();
  }

  uint64_t now() override { return esp_timer_get_time() / 1000; }

  void wake_at(uint64_t time) override {
    wake_ = time;
    wake_timer_.set(time, now());
  }

  uint32_t random() override { return esp_random(); }

  engine::Network network() override {
    const bool own = wifi::own();
    // The home network's name stays in the OS.
    return {own, own ? wifi::own_name() : "", wifi::address(), own ? wifi::phones_joined() : 0, !wifi::network().empty()};
  }

  std::string config_link() override { return config::link(); }
  engine::About about() override {
#ifdef CONFIG_KNOB_DEV
    const char *kind = " (development)";
#else
    const char *kind = "";
#endif
    const link_to_esp32::About second = link_to_esp32::about();
    const engine::Power level = battery::level();
    return {std::string(esp_app_get_description()->version) + kind, config::card(), engine::power_words(level), second.version,
            second.address, level};
  }

  void factory_reset() override { config::forget_everything(); }
  void restart() override { config::restart_in_a_second(); }

  // A knob found on the cable is offered before a release: it was looked for just now, by hand.
  engine::Update update() override {
    const engine::Update other = clone::state();
    engine::Update now = other.news.empty() ? update::state() : other;
    // A firmware fetched from the settings page is an install too, which the engine shows.
    now.installing = now.installing || update::writing();
    return now;
  }
  void look_for_update() override { update::look(), clone::look(); }
  void install_update() override { clone::state().news.empty() ? update::install() : clone::start(); }

  void log(std::string_view sentence) override {
    ESP_LOGI("engine", "%.*s%s", static_cast<int>(sentence.size()), sentence.data(), diag::Heap().words);
  }
  void fault(std::string_view sentence) override {  // An error, so that it is kept with the faults (diag.cpp).
    ESP_LOGE("engine", "%.*s%s", static_cast<int>(sentence.size()), sentence.data(), diag::Heap().words);
  }

  void start_timers() {
    gestures_.rim(true);  // Until the ring is seen to turn (handle()).
    wake_timer_.start();
    hold_timer_.start();
    release_timer_.start();
    idle_timer_.start();
    idle_timer_.set(now() + idle_ms, now());
    beat_timer_.start();
    beat_timer_.every(beat_ms);
  }

  // The heartbeat: every page hears from the knob every few seconds, and one that hears
  // nothing for longer knows it has lost the knob and connects again (web/table.js). A knob
  // that restarts closes no connection, and on 2026-12-15 pages sat on a game that was gone
  // until they were loaded again by hand. The beat carries a number that is new at each start
  // and each time a pack arrives, and a page that hears a number other than its first loads
  // itself again, for the knob's new pages.
  //
  // Its timer repeats by itself and is not set again from here. Why: on 2026-12-23 a build
  // that threw away the events of its first seconds threw away a beat, the timer was never
  // set again, and every page lost the knob every twelve seconds for eight hours. A beat
  // lost to a full queue would have done the same in any build.
  std::string beat() const { return "{\"beat\":\"" + std::to_string(start_) + "-" + std::to_string(packs_) + "\"}"; }
  void beat_all() {
    for (const int phone : phones_) phones::send(phone, beat());
  }

  // While a firmware is being written, the knob, the glass and a controller reach nothing,
  // however the install was started. The gestures are still followed, so that a finger that
  // is down when it ends isn't taken for a new one. Why: on 2026-12-22 a twist during an
  // install started from a computer hung the engine for nine seconds on the page it turned
  // to, and the watchdog restarted the knob on its old firmware. The knob's own update page
  // locked its twist already (engine/navigator).
  static bool locked() { return update::writing(); }
  // Nor does a touch reach the engine while the first screen waits to be twisted away.
  static bool deaf() { return locked() || screen::introducing(); }

  // The ring turned, or a finger went round the edge of the glass in its place (finger()).
  void twisted(int detents) {
    if (screen::introducing()) screen::descend(detents);
    else if (!locked()) events_->turned(detents);
  }

  // The battery is at its end (battery.cpp): the knob says so, keeps its log for the next
  // start and sleeps for good, which only its switch ends. Why: on 2026-12-22 a knob left to
  // run down took its cell to 2.6 V, which wears it, and then tried to start again and again
  // on what was left, which is how a card is spoilt part way through a write.
  [[noreturn]] void rest() {
    ESP_LOGW(tag, "%s The knob switches itself off to spare the cell", battery::report().c_str());
    const auto last = std::make_unique<engine::Frame>();
    engine::Canvas canvas(*last);
    engine::draw_spent(canvas);
    screen::idle(false);
    screen::show(last->data());
    haptic::play(haptic::buzz);

    esp_task_wdt_reset();
    vTaskDelay(pdMS_TO_TICKS(5000));  // Long enough to read, and well inside the watchdog's time.
    diag::save();
    screen::off();
    esp_deep_sleep_start();  // With nothing set to wake it.
  }

  // Something happened that the screen should be seen for: it is given its brightness back,
  // and the time until it is dimmed starts again.
  void stir() {
    if (dimmed_) {
      dimmed_ = false;
      screen::idle(false);
      ESP_LOGI(tag, "The screen is back to its brightness");
    }
    idle_timer_.set(now() + idle_ms, now());
  }

  void handle(const Event &event) {
    const std::unique_ptr<std::string> message(event.message);
    // Cleared before looking, so that anything happening from now on queues another look.
    if (static_cast<int>(event.kind) < looks) waiting[static_cast<int>(event.kind)] = false;

    // Somebody is there if the knob, the screen, a phone or the network did something.
    if (event.kind == Kind::idle) {
      dimmed_ = true;
      screen::idle(true);
      ESP_LOGI(tag, "Nothing has happened for %llu minutes: the screen is dimmed", idle_ms / 60000);
      return;
    }
    if (event.kind != Kind::finger_check && event.kind != Kind::hold && event.kind != Kind::wake && event.kind != Kind::beat) stir();

    switch (event.kind) {
      case Kind::turned:
        if (const int detents = switches::take()) {
          // The ring works, so the edge of the glass is no longer a ring too: a hand that
          // grips the knob in play must not twist it. Until a detent is seen it is, so a
          // knob whose ring has failed gets past its first screen and can be played.
          if (!std::exchange(ring_works_, true)) ESP_LOGI(tag, "The ring turned, so a drag round the edge of the glass no longer twists the knob");
          gestures_.rim(false);
          twisted(detents);
        }
        break;
      case Kind::finger:
        finger();
        break;
      case Kind::finger_check:
        // The timer may have fired just as another interrupt came. Only a real silence counts.
        if (finger_ && now() - finger_at_ >= release_ms) lifted();
        break;
      case Kind::hold:
        if (const auto touch = gestures_.held(now()); touch && !deaf()) events_->touched(*touch);
        hold_timer_.set(gestures_.hold_at(), now());  // A finger that stays on holds long next.
        break;
      case Kind::wake:
        // A wake that was replaced or cancelled after its timer fired is not delivered.
        if (wake_ != never && now() >= wake_) {
          wake_ = never;
          events_->woke();
        }
        break;
      case Kind::idle:
        break;  // Dealt with above.
      case Kind::beat:
        // The battery is read before the beat is sent, not while the radio is busy with it.
        if (battery::changed(power_)) {
          // A beat is not somebody being there, but a battery running out is shown at the
          // screen's own brightness: a knob left on a table had its warning dimmed.
          if (engine::marked(power_, false)) stir();
          events_->power(power_);
        }
        // On the battery, a line a minute goes onto the card (drain.h), and a last one that
        // says the knob stopped itself, which a run ended by the switch hasn't.
        if (drain::due(power_)) drain::keep(power_, doing());
        if (battery::spent()) {
          drain::keep(power_, "The knob switches itself off");
          rest();
        }
        beat_all();
        break;
      case Kind::rotate:
        // The panel turns only what it is sent from now on, and the engine draws only on a
        // change, so the frame it last showed is sent again. Done here, not on the web server's
        // task, so that it can't come in the middle of a frame being sent.
        screen::rotate(screen::rotation() + 1);
        if (shown_) show(*shown_);
        break;
      case Kind::network:
        events_->network_changed();
        break;
      case Kind::joined:
        phones_.insert(event.phone);
        phones::send(event.phone, beat());  // Its first, which it keeps to tell a later one by.
        events_->joined(event.phone);
        break;
      case Kind::said:
        // Something a phone said before it was dropped may still be in the queue.
        if (phones_.count(event.phone) == 1) events_->said(event.phone, *message);
        break;
      case Kind::gone:
        if (phones_.erase(event.phone) == 1) events_->gone(event.phone);
        break;
      case Kind::update:
        events_->update_changed();
        break;
      case Kind::card:
        arrived(*message);
        break;
      case Kind::pad:
        if (!locked()) events_->pad(event.phone, event.pad);
        break;
      case Kind::dial:
        if (!locked()) dialled(*message);
        break;
      case Kind::settle:
        xSemaphoreGive(settled);
        break;
    }
  }

  // What tools/sim takes for its dial (tools/sim.cpp), done to this one, so that one script
  // works the simulator and a knob. The engine is told the gesture as the simulator's is, with
  // no finger on the glass: a hold is told once and never lets go.
  // ponytail: no "swipe", which the simulator has. Add it when a script needs one.
  void dialled(const std::string &command) {
    static constexpr struct {
      std::string_view word;
      engine::Gesture gesture;
    } touches[] = {{"tap", engine::Gesture::tap}, {"hold", engine::Gesture::hold}, {"longhold", engine::Gesture::long_hold}};

    char word[12] = "";
    int first = 0, second = 0;
    const int got = sscanf(command.c_str(), "%11s %d %d", word, &first, &second);
    if (got == 2 && std::string_view(word) == "turn" && first != 0) return events_->turned(first);
    // "minute" writes the battery's line for this minute whatever the knob's power is, to
    // see the card's file and /log's part for it on a knob that is plugged in.
    if (std::string_view(word) == "minute") return drain::keep(power_, doing());
    // "crash" is the knob's alone: a fault made on purpose in the engine's task, to see that
    // what a crash leaves for the next start is right (diag.cpp).
    if (std::string_view(word) == "crash") {
      int *volatile nowhere = nullptr;
      *nowhere = 1;
    }
    for (const auto &touch : touches)
      if (got == 3 && touch.word == word) return events_->touched({touch.gesture, {first, second}, {first, second}});
    ESP_LOGW(tag, "A computer told the dial \"%s\", which it doesn't take", command.c_str());
  }

 private:
  // A file is waiting at arrival(path). It replaces the file at `path` here, on the engine's
  // task, where nothing can be reading the old one, and then the engine is told.
  void arrived(const std::string &path) {
    const std::string full = std::string(card_root) + "/" + path;
    {
      // Nor is a page being sent from it: the phones' server holds this while it sends one.
      const std::lock_guard<std::mutex> guard(phones::card());
      let_go();
      if (path == engine::Card::film) stop_steam();  // The film plays from the file it replaces.
      remove(full.c_str());  // There on a replacement, and not on a first arrival.
      if (rename(arrival(path).c_str(), full.c_str()) != 0) {
        ESP_LOGE(tag, "What arrived for %s couldn't be put there: the card has no such file now", full.c_str());
        remove(arrival(path).c_str());
      } else {
        ESP_LOGI(tag, "%s is in place", full.c_str());
      }
    }
    events_->card_changed(path);
    // A pack's pages may be new, and the pages showing the old ones load themselves again.
    if (path.size() > 5 && path.compare(path.size() - 5, 5, ".pack") == 0) ++packs_, beat_all();
  }

  std::unique_ptr<FILE, int (*)(FILE *)> kept_{nullptr, fclose};  // The file read() last read from.
  std::string kept_path_;
  uint64_t kept_size_ = 0;

  // Opens a file on the card for reading, or says why not and returns nullptr.
  static FILE *open(std::string_view path) {
    if (path.find("..") != std::string_view::npos) {
      ESP_LOGE(tag, "Refused to read %.*s: it climbs out of the card", static_cast<int>(path.size()), path.data());
      return nullptr;
    }
    const std::string full = std::string(card_root) + "/" + std::string(path);
    FILE *file = fopen(full.c_str(), "rb");
    // A file that isn't there is an answer, not a fault: a knob with no welcome has none.
    if (!file && errno != ENOENT) ESP_LOGW(tag, "Couldn't open %s: %s", full.c_str(), strerror(errno));
    return file;
  }

  // The touch controller interrupted: the finger is down, has moved, or has just lifted.
  void finger() {
    int x, y;
    if (!screen::touched(x, y)) {
      if (finger_) lifted();
      return;
    }

    const uint64_t time = now();
    if (!finger_) {
      finger_ = true;
      landed_ = {x, y}, landed_at_ = time, reports_ = 0;
      gestures_.down({x, y}, time);
      // The engine is told of a finger going down, for the ring that fills as a hold is made.
      if (!deaf()) events_->touched({engine::Gesture::pressed, {x, y}, {x, y}});
#ifdef CONFIG_KNOB_DEV
      // Where fingers land while the edge may twist, so that one try says whether the edge is too narrow.
      if (!ring_works_) ESP_LOGI(tag, "A finger went down %d from the middle, and the edge that twists is from %d", static_cast<int>(std::hypot(x - 180, y - 180)), engine::Gestures::rim_from);
#endif
    } else {
      if (const int detents = gestures_.turned({x, y})) {
        if (!std::exchange(edge_twisted_, true)) ESP_LOGI(tag, "A drag round the edge of the glass twisted the knob, which its ring has not done in this run");
        // The ring clicks as it turns and the glass doesn't, so the knob ticks for it.
        if (!screen::introducing()) haptic::play(haptic::tick);  // descend() ticks for itself.
        twisted(detents);
      }
      if (const auto touch = gestures_.moved({x, y}); touch && !deaf()) events_->touched(*touch);
    }
    last_ = {x, y}, ++reports_;
    finger_at_ = time;
    release_timer_.set(time + release_ms, time);
    hold_timer_.set(gestures_.hold_at(), time);
  }

  void lifted() {
    const uint64_t time = now();
    finger_ = false;
    release_timer_.set(never, time);
    hold_timer_.set(never, time);
    const auto touch = gestures_.up(time);
#ifdef CONFIG_KNOB_DEV
    // Where a tap first landed and where the finger was last, to find out why people tap the
    // option next to the one they meant (owner, 2026-12-27). A game is told where it landed.
    if (touch && (touch->gesture == engine::Gesture::tap || touch->gesture == engine::Gesture::double_tap))
      ESP_LOGI(tag, "A tap landed at %d,%d and was last at %d,%d, over %d ms and %d reports", landed_.x, landed_.y, last_.x, last_.y,
               static_cast<int>(finger_at_ - landed_at_), reports_);
#endif
    if (touch && !deaf()) events_->touched(*touch);
  }

  engine::Events *events_ = nullptr;
  const engine::Frame *shown_ = nullptr;  // The engine's one frame, which lasts as long as it does.
  std::set<int> phones_;  // The connections the engine knows and hasn't dropped.
  uint64_t wake_ = never;
  Timer wake_timer_{Kind::wake}, hold_timer_{Kind::hold}, release_timer_{Kind::finger_check}, idle_timer_{Kind::idle}, beat_timer_{Kind::beat};
  const uint32_t start_ = esp_random();  // This run of the knob, in the heartbeat.
  int packs_ = 0;                        // And how many packs have arrived in it.
  bool dimmed_ = false;
  engine::Power power_;  // As the battery was last read, at a heartbeat.
  // What the knob is doing, for the battery's record: the engine's words and the screen's.
  std::string doing() { return events_->doing() + (dimmed_ ? ", screen dimmed" : ""); }
  engine::Gestures gestures_;
  bool ring_works_ = false;  // A detent has come from the ring in this run.
  bool edge_twisted_ = false;  // And one from the edge of the glass, said once in the log.
  bool finger_ = false;
  uint64_t finger_at_ = 0;  // When the controller last reported the finger.
  engine::Point landed_{}, last_{};  // Where it went down and where it was last, for the log.
  uint64_t landed_at_ = 0;
  int reports_ = 0;
};

Knob the_knob;

}  // namespace

#ifdef CONFIG_KNOB_PHOTO_SHOOT
// For filming the startup (owner, 2026-12-23): "Tap Me" until the glass is tapped, then a
// black screen for 3 seconds, in which a camera is started, and then the film as usual.
void wait_for_the_camera() {
  const auto took = [](TickType_t wait) {
    Event event;
    if (xQueueReceive(queue, &event, wait) != pdTRUE) return Kind::settle;
    if (static_cast<int>(event.kind) < looks) waiting[static_cast<int>(event.kind)] = false;
    return event.kind;
  };

  {
    const auto frame = std::make_unique<engine::Frame>();
    engine::Canvas dial(*frame);
    dial.fill(engine::black);
    dial.text(engine::giant_font, "Tap Me", 180, 180, engine::white);
    screen::show(frame->data());
  }
  // Kept from here, and not from the first screen as other builds are: this one is switched
  // off while it waits, and was rolled back for it on 2026-12-23.
  esp_ota_mark_app_valid_cancel_rollback();

  // The touch controller interrupts once as it starts, with no finger there (seen 2026-12-23).
  for (int x, y; took(portMAX_DELAY) != Kind::finger || !screen::touched(x, y);) {}
  screen::show(nullptr);  // Black.
  vTaskDelay(pdMS_TO_TICKS(3000));
  while (took(0) != Kind::settle) {}  // The rest of that tap is not the engine's.
}
#endif

engine::Board &start(i2c_master_bus_handle_t bus) {
  queue = xQueueCreate(64, sizeof(Event));
  settled = xSemaphoreCreateBinary();
  if (queue == nullptr) abort();

  the_knob.start_timers();
  screen::start(bus, finger_seen);
#ifdef CONFIG_KNOB_PHOTO_SHOOT
  wait_for_the_camera();
#endif
  screen::ignition();
  haptic::start(bus);
  switches::start([] { look(Kind::turned); });
  wifi::on_change([] { look(Kind::network); });
  wifi::move_when([] { return !playing && !update::writing(); });
  phones::start();
  return the_knob;
}

void run() {
  // The watchdog is fed between events, at least once a second. If the engine or a game hangs
  // while it is told something, the feeding stops and the knob restarts, saying why in its log.
  ESP_ERROR_CHECK(esp_task_wdt_add(nullptr));
  while (true) {
    Event event;
    diag::doing("drawing between two events");
    const int wait_ms = the_knob.animate();
    diag::doing("waiting for an event");
    if (xQueueReceive(queue, &event, pdMS_TO_TICKS(wait_ms)) == pdTRUE) {
      // A page that is slow to appear is felt as a stutter, so each slow event is said.
      const int64_t began = esp_timer_get_time();
      const Kind kind = event.kind;
      the_knob.reading_us = the_knob.sending_us = 0;
      diag::doing(handling[static_cast<int>(kind)]);
      the_knob.handle(event);
      const int64_t took = (esp_timer_get_time() - began) / 1000;
      if (took > 100)
        ESP_LOGW(tag, "Event %d took %lld ms: %lld reading the card, %lld sending the frame", static_cast<int>(kind), took,
                 the_knob.reading_us / 1000, the_knob.sending_us / 1000);
    }
    diag::doing("letting go after an event");
    the_knob.let_go();
    esp_task_wdt_reset();
  }
}

void phone_joined(int phone) {
  if (post({Kind::joined, phone})) return;
  // The engine will never hear of this phone, so it can't stay connected.
  ESP_LOGE(tag, "The event queue is full: phone %d is turned away", phone);
  phones::drop(phone);
}

void phone_said(int phone, std::unique_ptr<std::string> message) {
  if (post({Kind::said, phone, message.get()})) {
    message.release();  // The event has it now, and handle() frees it.
    return;
  }
  ESP_LOGE(tag, "The event queue is full: a message from phone %d is lost", phone);
}

void phone_gone(int phone) {
  if (!post({Kind::gone, phone})) ESP_LOGE(tag, "The event queue is full: phone %d leaving is lost", phone);
}

void pad_changed(int controller, const engine::Pad &now) {
  if (!post({Kind::pad, controller, nullptr, now})) ESP_LOGE(tag, "The event queue is full: what controller %d did is lost", controller);
}

bool dial(std::unique_ptr<std::string> command) {
  if (!post({Kind::dial, 0, command.get()})) return false;
  command.release();  // The event has it now, and handle() frees it.
  return true;
}

const engine::Frame *shown() { return the_knob.shown(); }

void turn_screen() { look(Kind::rotate); }
void update_changed() { look(Kind::update); }

bool settle() {
  xSemaphoreTake(settled, 0);  // One left from a wait that gave up.
  return post({Kind::settle}) && xSemaphoreTake(settled, pdMS_TO_TICKS(30000)) == pdTRUE;
}

void card_arrived(const std::string &path) {
  auto message = std::make_unique<std::string>(path);
  if (post({Kind::card, 0, message.get()})) {
    message.release();  // The event has it now, and handle() frees it.
    return;
  }
  ESP_LOGE(tag, "The event queue is full: what arrived for %s is not put in place", path.c_str());
  remove(arrival(path).c_str());
}

}  // namespace board
