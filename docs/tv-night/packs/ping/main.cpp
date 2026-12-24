// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "choice.h"
#include <algorithm>

using namespace knob;

namespace {
enum Phase { dock, dive, warning, eye, end };
constexpr const char *phases[]{"dock", "dive", "warning", "eye", "end"};
constexpr const char *actions[]{"ping", "left", "right", "up", "down", "grab", "light", "surface"};
constexpr int stations[]{2, 0, 0, 1, 1, 3, 4, 3};
constexpr const char *loot[]{"Ship’s bell", "Compass", "Crown", "Moon pearl"};

struct Point {
  int x, y;
};
struct Dive {
  Phase phase = dock;
  int x = 4, y = 2, hull = 3, noise = 0, count = 0, serial = 0, last = -1;
  int64_t deadline = 0, until = 0, ping = 0, light = 0, recharge = 0;
  std::vector<int> crew, cargo;
  Point targets[4]{};
  bool struck = false, won = false;
  std::string words;
  int seat(int who) const {
    auto p = std::find(crew.begin(), crew.end(), who);
    return p == crew.end() ? -1 : static_cast<int>(p - crew.begin());
  }
  bool aboard(int i) const { return std::find(cargo.begin(), cargo.end(), i) != cargo.end(); }
} s;
int voyage = 0;
int left(int64_t t) { return static_cast<int>(std::max<int64_t>(0, t - now())); }

void publish() {
  Json j;
  j.open('{')
      .key("voyage")
      .value(voyage)
      .key("phase")
      .value(phases[s.phase])
      .key("x")
      .value(s.x)
      .key("y")
      .value(s.y)
      .key("hull")
      .value(s.hull)
      .key("noise")
      .value(s.noise)
      .key("count")
      .value(static_cast<int>(s.crew.size()))
      .key("message")
      .value(s.words)
      .key("serial")
      .value(s.serial)
      .key("last")
      .value(s.last < 0 ? "" : actions[s.last])
      .key("won")
      .value(s.won)
      .key("struck")
      .value(s.struck)
      .key("ping")
      .value(left(s.ping) > 0)
      .key("light")
      .value(left(s.light) > 0)
      .key("wait")
      .value((left(s.recharge) + 999) / 1000)
      .key("remaining")
      .value(left(s.until))
      .key("cargo")
      .open('[');
  for (int i : s.cargo)
    j.value(i);
  j.close(']').key("targets").open('[');
  for (int i = 0; i < 4; i++) {
    auto p = s.targets[i];
    if (s.phase == dive && !s.aboard(i) && (left(s.ping) || (left(s.light) && abs(p.x - s.x) <= 1 && abs(p.y - s.y) <= 1)))
      j.open('{').key("x").value(p.x).key("y").value(p.y).close('}');
    else
      j.value(false);
  }
  j.close(']').key("crew").open('[');
  for (int who : s.crew)
    j.value(who);
  j.close(']');
  for (int who = -2; who < seats(); who++) {
    auto view = j;
    tell(who, view.key("seat").value(s.seat(who)).close('}').text);
  }
  go_ahead(s.phase == dock && !s.crew.empty() ? "Dive" : s.phase == end ? "Back to dock" : "");
  int64_t next = -1;
  if (s.phase != dock && s.phase != end) {
    next = std::min(s.deadline, now() + 1000);
    for (auto t : {s.until, s.ping, s.light, s.recharge})
      if (t > now())
        next = std::min(t, next);
  }
  wake_at(next);
  redraw();
}
void finish(bool won, const char *why) {
  s.phase = end;
  s.won = won;
  s.words = why;
  countdown(0, 0);
  for (int who : s.crew)
    score(who, won ? (s.count == 4 ? 800 : 300) : 0);
  finished();
}
void advance() {
  if (s.phase == dock || s.phase == end)
    return;
  if (now() >= s.deadline)
    finish(false, "Out of air");
  else if (s.phase == warning && now() >= s.until) {
    s.phase = eye;
    s.until = now() + 5200;
    s.words = "It can hear you.";
    click(Click::firm);
  } else if (s.phase == eye && now() >= s.until) {
    s.phase = dive;
    s.noise = 0;
    s.words = "It’s gone. Resume salvage.";
  }
}
void command(int a) {
  advance();
  if (s.phase == eye) {
    if (!s.struck) {
      s.struck = true;
      click(Click::buzz);
      if (--s.hull == 0)
        finish(false, "Hull breached");
      else
        s.words = "It heard you! One hull plate lost.";
    }
  } else if (s.phase == dive && a >= 0) {
    int cost = 3;
    s.words.clear();
    switch (a) {
    case 0:
      if (left(s.ping))
        return publish();
      s.ping = now() + 3000;
      cost = 42;
      s.words = "Memorise the gold positions.";
      break;
    case 1:
      s.x = std::max(0, s.x - 1);
      break;
    case 2:
      s.x = std::min(8, s.x + 1);
      break;
    case 3:
      s.y = std::max(0, s.y - 1);
      break;
    case 4:
      s.y = std::min(4, s.y + 1);
      break;
    case 5:
      cost = 18;
      s.words = "Empty claw. Try another square.";
      for (int i = 0; i < 4; i++)
        if (!s.aboard(i) && s.targets[i].x == s.x && s.targets[i].y == s.y) {
          s.cargo.push_back(i);
          s.count++;
          cost = 14;
          s.words = std::string(loot[i]) + " secured!";
          break;
        }
      break;
    case 6:
      if (left(s.recharge))
        return publish();
      cost = 0;
      s.light = now() + 3500;
      s.recharge = now() + 12000;
      s.words = "Searchlight on";
      break;
    case 7:
      if (s.count < 3)
        return publish();
      finish(true, s.count == 4 ? "All four recovered" : "Safely home");
      publish();
      return;
    }
    s.serial++;
    s.last = a;
    s.noise = std::min(100, s.noise + cost);
    if (s.noise == 100) {
      s.phase = warning;
      s.until = now() + 2000;
      s.struck = false;
      s.words = "Something is coming. Release all controls!";
    }
  }
  publish();
}
} // namespace
KNOB_EXPORT(start) void start() {
  s = Dive{};
  voyage = knob::random() & 0x7fffffff;
  publish();
}
KNOB_EXPORT(seated) int seated(int) {
  publish();
  return 1;
}
KNOB_EXPORT(go) void go() {
  if (s.phase == end)
    return start();
  if (s.phase != dock || s.crew.empty())
    return;
  for (int i = 0; i < 4; i++)
    s.targets[i] = {(i % 2 ? 5 : 1) + int(knob::random() % 3), (i < 2 ? 0 : 3) + int(knob::random() % 2)};
  s.phase = dive;
  s.deadline = now() + 150000;
  s.words = "Ping to reveal the wreck. Steer the gold sight onto a treasure.";
  countdown(now(), s.deadline);
  publish();
}
KNOB_EXPORT(woke) void woke() {
  advance();
  publish();
}
KNOB_EXPORT(said) void said(int who, int size) {
  if (who < 0 || who >= seats())
    return;
  const auto m = message(size);
  if (m == "join" && s.phase == dock && s.crew.size() < 5 && s.seat(who) < 0) {
    s.crew.push_back(who);
    publish();
    return;
  }
  if (s.seat(who) < 0 || s.phase == dock || s.phase == end)
    return;
  if (s.phase == eye && m == std::to_string(voyage) + " noise" && now() < s.until)
    return command(-1);
  for (int a = 0; a < 8; a++)
    if (stations[a] % int(s.crew.size()) == s.seat(who) && m == std::to_string(voyage) + " " + actions[a])
      return command(a);
}
KNOB_EXPORT(draw) void draw() {
  fill(rgb(2, 18, 32));
  text(Font::body, "Don’t Ping", 180, 92, white);
  if (s.phase == dock) {
    text(Font::title, std::to_string(s.crew.size()) + " aboard", 180, 172, white);
    if (s.crew.empty())
      text(Font::small, "Join on your phone", 180, 240, Choice::quiet);
    else
      go_on("Dive", 254);
  } else if (s.phase == end) {
    text(Font::title, s.won ? "Home safe" : "Lost at sea", 180, 155, white);
    text(Font::body, std::to_string(s.count) + " recovered", 180, 201, white);
    go_on("Back to dock", 254);
  } else {
    ring(left(s.deadline) / 2500, 60, left(s.deadline) <= 10000 ? Choice::wrong : white, Choice::quiet);
    text(Font::title, s.phase == dive ? std::to_string(s.noise) + "% noise" : "Hands off", 180, 170, white);
    text(Font::small, s.phase == dive ? "Use your phone" : "Watch the big screen", 180, 229, Choice::quiet);
  }
}
