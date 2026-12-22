// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The other knob's card made this one's, through its Knob OS as a computer does it (cable.h),
// sending only what it hasn't already (clone.h).
#pragma once

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "board.h"
#include "card_files.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "progress.h"
#include "usb.h"

namespace clone {

// Left on a card that was filled and checked whole: the list of what was sent. A card that
// still has it as this knob would write it is taken to be done, without being read through.
inline constexpr char marker[] = "state/cloned";
inline constexpr size_t piece = 8192;

// What a knob has learnt, which doesn't go across and is left alone on the other's card: what
// a factory reset would clear, and the saved log.
inline bool learnt(const std::string &path) {
  const std::string top = path.substr(0, path.find('/'));
  const bool arriving = path.size() > 9 && path.compare(path.size() - 9, 9, ".arriving") == 0;
  return top == "state" || top == "tmp" || path == "last-run.log" || arriving;
}

// Reads a file of this knob's card and is its SHA-256, sending it down `knob` as it goes if
// there is one. Every byte said is sent, even if the card stops giving them, so the next line
// is read as one: the sum is then of other bytes, which is what says so. Nothing if the cable
// came out.
inline std::string pass(Port *knob, const std::string &path, long size, uint8_t *held, Gauge *gauge) {
  const card_files::File file(std::string(board::card_root) + "/" + path, O_RDONLY);
  card_files::Hash hash;
  for (long left = size; left > 0;) {
    const size_t want = std::min<long>(left, piece);
    const ssize_t got = file ? std::max<ssize_t>(read(file.fd(), held, want), 0) : 0;
    hash.add(held, got);
    std::fill_n(held + got, want - got, 0);
    if (knob && !knob->send(held, want)) return "";
    left -= want;
    if (gauge) gauge->add(want);
  }
  return hash.hex();
}

// Whether what was just put at `path` is on the other knob's card with this sum.
inline bool arrived(Port &knob, const std::string &path, const std::string &sum, std::string &why) {
  // Asked with an empty line, so that a file whose last packet was a full one is handed on at once.
  if (knob.ask("", 120, why).empty()) return false;
  const std::string theirs = knob.ask("sum " + path, 300, why);
  if (!theirs.empty() && theirs != sum) why = path + " isn't on the other Knob's card as it is on this one";
  return theirs == sum;
}

// Why the card of a knob that is setting up couldn't be made this one's, or nothing if it is.
inline std::string fill(Port &knob) {
  std::string why, unsaid;
  if (knob.ask("from another Knob", 30, why).empty()) return why;

  // What goes across, and the list of it that is left as the marker.
  std::vector<std::pair<std::string, long>> files;
  std::map<std::string, long> wanted;
  uint64_t total = 0;
  std::string list = std::string("Knob OS ") + esp_app_get_description()->version + "\n";
  card_files::walk(board::card_root, "", false, [&](const std::string &, const std::string &path, long size) {
    if (learnt(path)) return;
    files.emplace_back(path, size);
    wanted[path] = size;
    total += size;
    list += std::to_string(size) + " " + path + "\n";
  });
  card_files::Hash listed;
  listed.add(reinterpret_cast<const uint8_t *>(list.data()), list.size());
  const std::string done = listed.hex();
  if (knob.ask(std::string("sum ") + marker, 120, unsaid) == done) {
    ESP_LOGI(tag, "The other knob's card was filled and checked before");
    knob.ask("restart", 30, unsaid);
    return "";
  }

  // What is there. Anything of what the knob was before has the whole card erased.
  tell("Looking at the new Knob's card", true);
  std::map<std::string, long> there;
  if (!knob.send("list\n")) return "the cable came out";
  for (std::string said; (said = knob.line(60)) != "end";) {
    if (said.empty()) return "the other Knob stopped answering";
    if (const size_t gap = said.find(' '); gap != std::string::npos) there[said.substr(gap + 1)] = std::strtol(said.c_str(), nullptr, 10);
  }
  if (std::any_of(there.begin(), there.end(), [&](const auto &one) { return !learnt(one.first) && !wanted.count(one.first); })) {
    tell("Erasing the new Knob's card", true);
    if (knob.ask("erase", 600, why).empty()) return why;
    there.clear();
  }
  uint64_t kept = 0;
  for (const auto &[path, size] : files)
    if (const auto on = there.find(path); on != there.end() && on->second == size) kept += size;
  const std::string space = knob.ask("space", 30, why);
  if (space.empty()) return why;
  if (std::strtoull(space.substr(space.find(' ') + 1).c_str(), nullptr, 10) + kept < total) return "the other Knob's card hasn't room for what is on this one";

  // Internal memory, which the card's driver reads straight into (cable.cpp says why).
  const std::unique_ptr<uint8_t, void (*)(void *)> held(static_cast<uint8_t *>(heap_caps_malloc(piece, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)), free);
  if (!held) return "this Knob hasn't the memory";
  Gauge gauge{"Filling the card", total};
  gauge.add(0);
  for (const auto &[path, size] : files) {
    // A file of the right size is read by both knobs, to see whether it is the right file.
    if (const auto on = there.find(path); on != there.end() && on->second == size) {
      const std::string theirs = knob.ask("sum " + path, 300, unsaid);
      if (!theirs.empty() && theirs == pass(nullptr, path, size, held.get(), nullptr)) {
        gauge.add(size);
        continue;
      }
    }
    if (!knob.send("put " + std::to_string(size) + " " + path + "\n")) return "the cable came out";
    const std::string sum = pass(&knob, path, size, held.get(), &gauge);
    if (sum.empty()) return "the cable came out";
    if (!arrived(knob, path, sum, why)) return why;
  }
  if (!knob.send("put " + std::to_string(list.size()) + " " + marker + "\n" + list) || !arrived(knob, marker, done, why)) return why.empty() ? "the cable came out" : why;
  knob.ask("restart", 30, unsaid);
  return "";
}

// Why the other knob, which has this Knob OS, couldn't have its card made this one's, or
// nothing if it has.
inline std::string card() {
  tell("Waiting for the new Knob to start", true);
  std::optional<Port> knob;
  {
    // Knob OS takes a few seconds to start before it listens, and its first start is its longest.
    Port starting(loader_port, 10'000);
    if (!starting) return "the other Knob's port went after it was given Knob OS";
    if (knock(starting, "ok card", 30).empty()) return "Knob OS didn't start on the other Knob";
  }
  // It has restarted into setting up, where its port is another.
  knob.emplace(card_port, 30'000);
  if (!*knob) return "the other Knob didn't come back to have its card filled";
  knob->take_up();
  if (knock(*knob, "knob card ready", 5).empty()) return "the other Knob didn't answer about its card";
  return fill(*knob);
}

}  // namespace clone
