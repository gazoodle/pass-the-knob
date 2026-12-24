// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "choice.h"
#include <algorithm>

using namespace knob;

namespace {
enum Phase { lobby, plan, run, end };
constexpr const char *phases[]{"lobby", "plan", "run", "end"};
constexpr const char *names[]{"Jackknife", "Bulwark", "Spitfire", "Shredder", "The Bailiff"};
constexpr const char *weapons[]{"Flip", "Plough", "Weld", "Spin", "Bailiff"};
struct Point {
  int x, y, d;
};
struct Bot : Point {
  int hp = 8, cmd = -1;
  bool active = false, hit = false, flying = false, brace = false;
};
Point ahead(Point p, int n = 1) {
  constexpr int dx[]{0, 1, 0, -1}, dy[]{-1, 0, 1, 0};
  p.x += dx[p.d] * n;
  p.y += dy[p.d] * n;
  return p;
}
int dist(Point a, Point b) { return abs(a.x - b.x) + abs(a.y - b.y); }
bool pit(Point p) { return abs(p.x - 4) == 2 && abs(p.y - 2) == 1; }
bool inside(Point p) { return p.x >= 0 && p.x < 9 && p.y >= 0 && p.y < 5; }
struct Match {
  Phase phase = lobby;
  Bot bots[5]{{{1, 0, 1}}, {{7, 4, 3}}, {{1, 4, 1}}, {{7, 0, 3}}, {{4, 2, 2}, 99}};
  std::vector<int> crew, seated;
  std::vector<Point> path;
  std::vector<std::string> events;
  std::string orders[4], result;
  int round = 1, step = 0, id = 0;
  int64_t deadline = 0;
  int at(Point p) const {
    for (int i = 0; i < 5; i++)
      if (bots[i].hp && !dist(p, bots[i]))
        return i;
    return -1;
  }
  int nearest(int i) const {
    int best = -1;
    for (int j = 0; j < 4; j++)
      if (i != j && bots[j].hp && (best < 0 || dist(bots[i], bots[j]) < dist(bots[i], bots[best])))
        best = j;
    return best;
  }
  int pilot(int who) const {
    for (size_t j = 0; j < crew.size(); j++)
      if (crew[j] == who)
        return seated[j];
    return -1;
  }
  void hit(int i, int n, const char *why) {
    auto &b = bots[i];
    b.hit = true;
    b.hp = std::max(0, b.hp - n);
    events.push_back(std::string(names[i]) + (b.hp ? " −" + std::to_string(n) + " " : " out · ") + why);
  }
  void move(int i, Point p) {
    auto &b = bots[i];
    b.x = p.x;
    b.y = p.y;
    if (pit(p))
      hit(i, b.hp, "Pit");
  }
} g;

void begin() {
  g.phase = plan;
  g.step = 0;
  g.path.clear();
  g.events.clear();
  for (auto &o : g.orders)
    o.clear();
  auto p = g.bots[4], target = g.bots[g.nearest(4)];
  for (int k = 0; k < 3 && dist(p, target); k++) {
    int best = 100;
    Point chosen = p;
    for (int d = 0; d < 4; d++) {
      Point q = ahead({p.x, p.y, d});
      if (inside(q) && !pit(q) && dist(q, target) < best) {
        chosen = q;
        best = dist(q, target);
      }
    }
    g.path.push_back(chosen);
    static_cast<Point &>(p) = chosen;
  }
  g.deadline = now() + (g.round == 1 ? 90000 : 45000);
  countdown(now(), g.deadline);
}
void cpu(int i) {
  Point b = g.bots[i], t = g.bots[g.nearest(i)];
  for (int k = 0; k < 3; k++) {
    bool fire = i == 3 ? std::max(abs(b.x - t.x), abs(b.y - t.y)) == 1 : dist(b, t) <= (i == 2 ? 3 : 1) && !dist(ahead(b, dist(b, t)), t);
    if (fire) {
      g.orders[i] += '4';
      continue;
    }
    int best = 100;
    for (int d = 0; d < 4; d++) {
      auto q = ahead({b.x, b.y, d});
      if (!inside(q) || pit(q))
        continue;
      int cost = 4 * dist(q, t) + int(knob::random() % 6);
      if (k < int(g.path.size()) && !dist(g.path[k], q))
        cost += 16;
      if (cost < best) {
        best = cost;
        b.d = d;
      }
    }
    g.orders[i] += char('0' + b.d);
    if (dist(ahead(b), t))
      b = ahead(b);
  }
}
void reveal() {
  for (int i = 0; i < 4; i++)
    if (g.bots[i].hp && g.orders[i].empty())
      cpu(i);
  g.phase = run;
  countdown(0, 0);
  g.deadline = now() + 2100;
}
void tick() {
  g.events.clear();
  bool moving[4]{};
  for (int i = 0; i < 5; i++) {
    auto &b = g.bots[i];
    b.active = b.hit = b.flying = b.brace = false;
    if (i == 4 || !b.hp)
      continue;
    int c = b.cmd = g.orders[i][g.step] - '0';
    if (c < 4)
      b.d = c;
    if (c == 6 || c == 7)
      b.d = (b.d + (c == 6 ? 3 : 1)) % 4;
    b.brace = c == 5;
    moving[i] = c < 4 || c == 8 || c == 9;
  }
  // Decide all destinations before moving anyone. A boost takes two such strides.
  for (int stride = 0; stride < 2; stride++) {
    Point dest[4]{};
    int claims[5][9]{};
    for (int i = 0; i < 4; i++)
      if (moving[i]) {
        auto p = dest[i] = ahead(g.bots[i], g.bots[i].cmd == 8 ? -1 : 1);
        if (inside(p) && g.at(p) < 0)
          claims[p.y][p.x]++;
        else
          moving[i] = false;
      }
    for (int i = 0; i < 4; i++)
      if (moving[i]) {
        auto p = dest[i];
        if (claims[p.y][p.x] == 1)
          g.move(i, p);
        else
          moving[i] = false;
        moving[i] = moving[i] && g.bots[i].hp && g.bots[i].cmd == 9;
      }
  }
  for (int j = 0; j < 4; j++) {
    int i = ((g.round - 1) * 3 + g.step + j) % 4;
    auto &b = g.bots[i];
    if (!b.hp || b.cmd != 4)
      continue;
    b.active = true;
    int target = -1;
    for (int n = 1; n <= (i == 2 ? 3 : 1) && target < 0; n++)
      target = g.at(ahead(b, n));
    for (int k = 0; k < 4; k++) {
      auto &t = g.bots[k];
      if (!t.hp || t.brace || i == k)
        continue;
      if (i == 3 ? std::max(abs(t.x - b.x), abs(t.y - b.y)) != 1 : k != target)
        continue;
      bool front = k == 1 && !dist(ahead(t, dist(t, b)), b);
      g.hit(k, front ? 1 : i == 2 ? 3 : 2, weapons[i]);
      for (int n = 0; n < 2 - i && t.hp; n++) {
        auto p = ahead({t.x, t.y, b.d});
        if (!inside(p) || g.at(p) >= 0)
          break;
        g.move(k, p);
        t.flying = i == 0;
      }
    }
  }
  if (g.step < int(g.path.size())) {
    auto p = g.path[g.step];
    auto &house = g.bots[4];
    int k = g.at(p);
    if (k >= 0 && k < 4) {
      house.active = true;
      g.hit(k, g.bots[k].brace ? 1 : 4, "Bailiff");
      if (g.bots[k].hp) {
        g.move(k, house);
        g.bots[k].flying = true;
      }
    }
    static_cast<Point &>(house) = p;
  }
  g.step++;
  int alive = 0, winner = -1;
  for (int i = 0; i < 4; i++) {
    if (g.step == 3 && g.round >= 6 && g.bots[i].hp)
      g.hit(i, 1, "Overheat");
    if (g.bots[i].hp) {
      alive++;
      winner = i;
    }
  }
  if (alive < 2) {
    g.phase = end;
    g.result = alive ? std::string(names[winner]) + " wins" : "Double scrap";
    for (int who : g.crew)
      score(who, g.pilot(who) == winner ? 1 : 0);
    if (winner >= 0 && std::find(g.seated.begin(), g.seated.end(), winner) == g.seated.end())
      score(names[winner], 1);
    finished();
  } else
    g.deadline = now() + 1900;
}
void point(Json &j, Point p) { j.open('{').key("x").value(p.x).key("y").value(p.y).key("d").value(p.d); }
void publish() {
  Json j;
  j.open('{')
      .key("phase")
      .value(phases[g.phase])
      .key("round")
      .value(g.round)
      .key("step")
      .value(g.step)
      .key("match")
      .value(g.id)
      .key("result")
      .value(g.result)
      .key("bots")
      .open('[');
  for (int i = 0; i < 5; i++) {
    auto b = g.bots[i];
    point(j, b);
    j.key("i").value(i).key("hp").value(b.hp);
    if (g.step && b.cmd >= 0)
      j.key("cmd").value(b.cmd);
    if (g.step && b.hit)
      j.key("hit").value(true);
    if (g.step && b.active)
      j.key("active").value(true);
    if (g.step && b.flying)
      j.key("flying").value(true);
    if (g.step && b.brace)
      j.key("brace").value(true);
    j.close('}');
  }
  j.close(']').key("path").open('[');
  for (auto p : g.path) {
    point(j, p);
    j.close('}');
  }
  j.close(']').key("events").open('[');
  for (auto &e : g.events)
    j.value(e);
  j.close(']').key("seats").open('[');
  for (int i : g.seated)
    j.value(i);
  j.close(']').key("crew").open('[');
  for (int who : g.crew)
    j.value(who);
  j.close(']').key("locked").open('[');
  for (int i = 0; i < 4; i++)
    if (!g.orders[i].empty())
      j.value(i);
  j.close(']');
  if (g.phase == run && g.step < 3) {
    j.key("next").open('[');
    for (auto &o : g.orders)
      j.value(o.empty() ? 0 : o[g.step] - '0');
    j.close(']');
  }
  for (int who = -2; who < seats(); who++) {
    auto view = j;
    tell(who, view.key("me").value(g.pilot(who)).close('}').text);
  }
  go_ahead(g.phase == lobby && !g.crew.empty() ? "Start fight" : g.phase == end ? "Play again" : "");
  wake_at(g.phase == plan ? std::min(g.deadline, now() + 1000) : g.phase == run ? g.deadline : -1);
  redraw();
}
} // namespace
KNOB_EXPORT(start) void start() {
  g = Match{};
  g.id = knob::random() & 0x7fffffff;
  publish();
}
KNOB_EXPORT(seated) int seated(int) {
  publish();
  return 1;
}
KNOB_EXPORT(go) void go() {
  if (g.phase == end)
    return start();
  if (g.phase != lobby || g.crew.empty())
    return;
  begin();
  publish();
}
KNOB_EXPORT(said) void said(int who, int size) {
  if (who < 0 || who >= seats())
    return;
  auto m = message(size);
  int i = g.pilot(who);
  if (m == "join" && g.phase == lobby && g.crew.size() < 4 && i < 0) {
    int free[4], n = 0;
    for (int k = 0; k < 4; k++)
      if (std::find(g.seated.begin(), g.seated.end(), k) == g.seated.end())
        free[n++] = k;
    g.crew.push_back(who);
    g.seated.push_back(free[knob::random() % n]);
    publish();
    return;
  }
  if (g.phase != plan || now() >= g.deadline || i < 0 || !g.bots[i].hp || !g.orders[i].empty())
    return;
  auto prefix = std::to_string(g.id) + " " + std::to_string(g.round) + " ";
  if (m.size() != prefix.size() + 3 || m.substr(0, prefix.size()) != prefix)
    return;
  m.remove_prefix(prefix.size());
  if (m.find_first_not_of("0123456789") != std::string_view::npos)
    return;
  g.orders[i] = std::string(m);
  for (int k : g.seated)
    if (g.bots[k].hp && g.orders[k].empty())
      return publish();
  reveal();
  publish();
}
KNOB_EXPORT(woke) void woke() {
  if (now() >= g.deadline) {
    if (g.phase == plan)
      reveal();
    else if (g.phase == run) {
      if (g.step == 3) {
        g.round++;
        begin();
        if (std::none_of(g.seated.begin(), g.seated.end(), [](int i) { return g.bots[i].hp > 0; }))
          reveal();
      } else {
        tick();
        click(Click::firm);
      }
    }
    publish();
  } else {
    redraw();
    wake_at(std::min(g.deadline, now() + 1000));
  }
}
KNOB_EXPORT(draw) void draw() {
  fill(rgb(12, 23, 36));
  text(Font::body, "Three Moves to Scrap", 180, 96, white);
  if (g.phase == lobby) {
    text(Font::title, std::to_string(g.crew.size()) + (g.crew.size() == 1 ? " pilot" : " pilots"), 180, 175, white);
    if (g.crew.empty())
      text(Font::small, "Join on your phone", 180, 240, Choice::quiet);
    else
      go_on("Start fight", 254);
  } else if (g.phase == end) {
    text(largest({Font::body, Font::title}, g.result, 320), g.result, 180, 175, white);
    go_on("Play again", 254);
  } else {
    if (g.phase == plan)
      ring(int(std::max<int64_t>(0, g.deadline - now()) * 60 / (g.round == 1 ? 90000 : 45000)), 60,
           g.deadline - now() <= 10000 ? Choice::wrong : white, Choice::quiet);
    text(Font::title, "Round " + std::to_string(g.round), 180, 171, white);
    text(Font::small, g.phase == plan ? "Choose on your phone" : "Watch the big screen", 180, 229, Choice::quiet);
  }
}
