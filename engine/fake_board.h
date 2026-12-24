// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A board for host tests. It keeps everything the engine does to it, and the test plays the
// people: turning, tapping, phones coming and going, and time passing.
#pragma once
#include <algorithm>
#include <cassert>
#include <map>
#include <memory>
#include <string>
#include "board.h"
#include "power.h"

namespace engine {

class FakeBoard : public Board {
 public:
  // What the engine did.
  int shown = 0;                                 // Frames shown.
  std::unique_ptr<Frame> frame = std::make_unique<Frame>();  // The last of them.
  std::vector<Click> clicks;
  std::map<int, std::vector<std::string>> sent;  // By phone, for the phones still connected.
  std::vector<std::string> logged;
  int resets = 0;                                // Factory resets asked for.
  int restarts = 0;                              // Restarts asked for.
  std::string serving;                           // The pack the phones' pages come from.

  // What the test supplies.
  // A knob whose first instructions were accepted, unless the test takes that file away.
  std::map<std::string, std::vector<uint8_t>, std::less<>> files{{accepted_path, {'1'}}};
  bool writable = true;      // False for a card that can't be written to.
  bool practice = false;     // Whether a game that has a practice round is asked about one first.
  bool offers_practice() const override { return practice; }
  uint32_t next_random = 1;  // random() counts up from here, so a test can know what comes.
  Network net{true, "Fake Knob", "http://knob.test", 0, false};  // Change it with change().

  // The people. Each returns after the engine has dealt with it.
  void turn(int detents) { events().turned(detents); }
  void power_is(Power::Source source, int bars) { events().power(power = {source, bars}); }
  void tap(int x, int y) { touch(Gesture::tap, {x, y}, {x, y}); }
  // The menu a hold opens (engine/menu.cpp), worked as a hand would: "Abandon game" is its
  // third line and asks "Sure?", and "Back" is its second.
  // The hold is off the middle, which on the knob's own pages is kept for something else.
  void abandon() {
    touch(Gesture::hold, {90, 180}, {90, 180});
    turn(1), turn(1);
    tap(180, 196), tap(180, 196);
  }
  void menu_back() {
    touch(Gesture::hold, {90, 180}, {90, 180});
    turn(1);
    tap(180, 196);
  }
  void pad(int controller, const Pad &now) { events().pad(controller, now); }
  void touch(Gesture gesture, Point down, Point up) { events().touched({gesture, down, up}); }
  int connect() {
    const int phone = next_phone_++;
    sent[phone];
    events().joined(phone);
    return phone;
  }
  void say(int phone, std::string_view message) {
    assert(sent.count(phone) == 1);
    events().said(phone, message);
  }
  void disconnect(int phone) {
    const auto erased = sent.erase(phone);
    assert(erased == 1);
    (void)erased;
    events().gone(phone);
  }
  // A phone joins the Wi-Fi, the home network is found, or whatever else the test makes of it.
  void change(const Network &network) {
    net = network;
    events().network_changed();
  }
  // A file arrives on the card, as a fetched pack does.
  void put(const std::string &path, std::vector<uint8_t> bytes) {
    files[path] = std::move(bytes);
    events().card_changed(path);
  }
  // Time passes, and each wake that comes due is delivered at its own time, in order.
  void advance(uint64_t ms) {
    const uint64_t end = now_ + ms;
    while (wake_ <= end) {
      now_ = std::max(now_, wake_);
      wake_ = never;
      events().woke();
    }
    now_ = end;
  }

  // Board.
  void listen(Events &events) override { events_ = &events; }
  void show(const Frame &shown_frame) override {
    *frame = shown_frame;
    ++shown;
  }
  void click(Click click) override { clicks.push_back(click); }
  bool send(int phone, std::string_view message) override {
    const auto found = sent.find(phone);
    if (found == sent.end()) return false;
    found->second.emplace_back(message);
    return true;
  }
  void drop(int phone) override { sent.erase(phone); }
  Network network() override { return net; }
  std::string config_link() override {
    return net.address + "/config?k=" + std::to_string(++keys_);
  }
  bool read(std::string_view path, uint64_t offset, size_t size, std::vector<uint8_t> &into) override {
    into.clear();
    const auto found = files.find(path);
    if (found == files.end()) return false;
    const std::vector<uint8_t> &file = found->second;
    const size_t from = static_cast<size_t>(std::min<uint64_t>(offset, file.size()));
    into.assign(file.begin() + from, file.begin() + from + std::min(size, file.size() - from));
    return true;
  }
  std::vector<std::string> list(std::string_view folder) override {
    std::vector<std::string> names;  // The map is in order already.
    const std::string under = std::string(folder) + "/";
    for (const auto &[path, bytes] : files)
      if (path.compare(0, under.size(), under) == 0 && path.find('/', under.size()) == std::string::npos)
        names.push_back(path.substr(under.size()));
    return names;
  }
  bool write(std::string_view path, std::string_view bytes) override {
    if (!writable) return false;
    if (bytes.empty()) files.erase(std::string(path));
    else files[std::string(path)].assign(bytes.begin(), bytes.end());
    return true;
  }
  void serve(std::string_view pack) override { serving = pack; }
  uint64_t now() override { return now_; }
  void wake_at(uint64_t time) override { wake_ = time; }
  void factory_reset() override { ++resets; }
  void restart() override { ++restarts; }
  Update updates;
  int looks = 0, installs = 0;
  Update update() override { return updates; }
  void look_for_update() override { ++looks; }
  void install_update() override { ++installs, updates.installing = true; }
  // The board finds an update, or an install gets further.
  void offer(const Update &update) {
    updates = update;
    events().update_changed();
  }
  Power power{Power::Source::battery, 4};  // What a test says the power is.
  About about() override {
    return {"2026.12.10-b100 (development)", "84% free of 499 MB", power_words(power), "2026.12.10-b100", "http://192.168.4.1 on its own Wi-Fi", power};
  }
  void log(std::string_view sentence) override { logged.emplace_back(sentence); }
  uint32_t random() override { return next_random++; }

 private:
  Events &events() {
    assert(events_ != nullptr);  // listen() comes first.
    return *events_;
  }

  Events *events_ = nullptr;
  int next_phone_ = 1;
  int keys_ = 0;
  uint64_t now_ = 0, wake_ = never;
};

}  // namespace engine
