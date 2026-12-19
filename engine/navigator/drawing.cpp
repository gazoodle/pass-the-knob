// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// How the navigator's pages look, and what their codes and words say. navigator.cpp says which
// page is showing.
#include "../navigator.h"

#include <algorithm>
#include <cmath>
#include "../guide.h"
#include "../marshal.h"
#include "../picture.h"
#include "../power.h"
#include "../ready.h"
#include "../version.h"

namespace engine {
namespace {

constexpr Colour background = rgb(10, 22, 58), accent = rgb(255, 196, 64), faint = rgb(90, 104, 150);
constexpr Colour warning = rgb(255, 120, 100), button = rgb(192, 57, 43), soft = rgb(205, 210, 228);
constexpr int middle = screen_size / 2;

// Breaks text into lines of at most `width` characters, at spaces, for the round screen.
std::string wrapped(std::string text, size_t width) {
  std::string lines;
  while (!text.empty()) {
    size_t cut = text.size();
    if (cut > width) {
      cut = text.rfind(' ', width);
      if (cut == std::string::npos) cut = width;
    }
    lines += (lines.empty() ? "" : "\n") + text.substr(0, cut);
    text.erase(0, text.find_first_not_of(' ', cut));
  }
  return lines;
}

int lines(const std::string &text) { return 1 + static_cast<int>(std::count(text.begin(), text.end(), '\n')); }

// The first `most` lines of the text.
std::string at_most(std::string text, int most) {
  size_t end = 0;
  for (int line = 0; line < most && end != std::string::npos; ++line) end = text.find('\n', end + (line > 0));
  if (end != std::string::npos) text.resize(end);
  return text;
}

// Marks where a twist leads: which of `count` pages this is. A dot for each, in one row while
// seven or fewer, and then in two that are read as writing is. The upper row is always the
// longer, by one or by two, so that the two never make an even grid: ten are six over four,
// eleven six over five and twelve seven over five (owner, 2026-12-17). Beyond fourteen, a
// ring round the edge of the glass with a solid part for this page, which starts at the top
// for the first and goes round clockwise.
void marker(Canvas &canvas, int count, int at) {
  constexpr int in_a_row = 7, upper = 326, lower = 340, alone = 332;
  if (count <= 2 * in_a_row) {
    const int above = count <= in_a_row ? count : count / 2 + 1;
    for (int dot = 0; dot < count; ++dot) {
      const bool top = dot < above;
      const int row = top ? above : count - above, place = top ? dot : dot - above;
      const int down = count <= in_a_row ? alone : top ? upper : lower;
      canvas.disc({middle + (2 * place - (row - 1)) * 8, down}, dot == at ? 5 : 3, dot == at ? white : faint);
    }
    return;
  }
  constexpr double degree = 3.14159265358979 / 180;
  const auto on_ring = [](double angle) { return Point{middle + static_cast<int>(std::lround(170 * std::sin(angle))), middle - static_cast<int>(std::lround(170 * std::cos(angle)))}; };
  for (int angle = 0; angle < 360; angle += 2) canvas.disc(on_ring(angle * degree), 1, faint);
  const double part = 360.0 / count;
  for (double angle = at * part; angle <= (at + 1) * part; angle += 0.5) canvas.disc(on_ring(angle * degree), 4, white);
}

// The glass stays still while the iris darts beneath it. A blink hides each change of scene.
void eye(Canvas &canvas, int ms) {
  const auto ease = [](int elapsed, int duration) {
    const float t = std::clamp(float(elapsed) / duration, 0.f, 1.f);
    return t * t * (3 - 2 * t);
  };
  const float open = ease(ms, 400) - ease(ms - 2460, 130) + ease(ms - 2590, 210) - ease(ms - 5500, 300);
  const int gaze = -62 * ease(ms - 730, 320) + 123 * ease(ms - 1860, 270) - 65 * ease(ms - 3450, 440);
  const int lift = 21 * ease(ms - 800, 300) - 52 * ease(ms - 1850, 320) + 30 * ease(ms - 3530, 420);
  const int pupil = 50 + 16 * ease(ms - 2900, 900) - 12 * ease(ms - 4550, 630);
  uint16_t row[screen_size];
  for (int y = -middle; y < middle; ++y) {
    for (int x = -middle; x < middle; ++x) {
      const int d = x*x + y*y;
      Colour &pixel = row[x + middle];
      pixel = background;
      if (d >= 177*177) continue;
      const int lid = open * (182 - x*x / 235) - std::abs(y);
      pixel = rgb(5, 12, 22);
      if (lid <= 0) continue;
      const int u = x - gaze, v = y - lift;
      const int r2 = u*u + v*v;
      const int light = std::min(lid * 9, 255 - d / 162);
      if (r2 > 104*104) {
        pixel = rgb(light * 9/10, light, std::min(light + 18, 255));
      } else if (r2 > pupil*pupil && r2 < 100*100) {
        // Project onto concentric rings for fine radial fibres and an amber inner edge.
        const int r = std::sqrt(float(r2));
        const int ray = (u * 451 + v * 937) / r;
        const int fibre = (ray * ray / 7 + r / 5) & 63;
        const int glow = std::min({255, (100 - r) * 10, (r - pupil) * 20}) * light / 255;
        const int amber = std::max(0, 14 - (r - pupil)) * 14;
        pixel = rgb((32 + amber) * glow / 255, (169 + fibre) * glow / 255, (202 + fibre / 2 - amber) * glow / 255);
      }
      if ((x+42)*(x+42) + (y+53)*(y+53) < 16*16 || (x+16)*(x+16) + (y+67)*(y+67) < 6*6) pixel = white;
    }
    canvas.pixels(0, y + middle, screen_size, 1, reinterpret_cast<const uint8_t *>(row));
  }
}

}  // namespace

// Who a game says it is for, as the objection puts it.
std::string Navigator::made_for(const Choice &game) {
  const auto players = [](int count) { return std::to_string(count) + (count == 1 ? " player" : " players"); };
  if (game.most < 0) return "For " + std::to_string(game.fewest) + " or more players";
  if (game.fewest == 0) return "For up to " + players(game.most);
  if (game.fewest == game.most) return "For " + players(game.most);
  return "For " + std::to_string(game.fewest) + " to " + players(game.most);
}

std::string Navigator::at_the_table(int seats, const char *nobody) {
  return seats == 0 ? nobody : std::to_string(seats) + (seats == 1 ? " is at the table" : " are at the table");
}

namespace {

// A heart 17 pixels across, with its top at `top`: two discs, and a triangle below them.
void heart(Canvas &canvas, int centre, int top, Colour colour) {
  constexpr int radius = 4, height = 16;
  canvas.disc({centre - radius, top + radius}, radius, colour);
  canvas.disc({centre + radius, top + radius}, radius, colour);
  for (int y = top + radius; y <= top + height; ++y) {
    const int half = 2 * radius * (top + height - y) / (height - radius);
    canvas.rect(centre - half, y, 2 * half + 1, 1, colour);
  }
}

}  // namespace

// Draws the picture behind a game's page, behind the games' page for the name "", or behind
// the welcome for welcome_art_path. It is read and made ready once, and kept while the page is
// the one showing. Only the welcome may have none: it has the knob's own look instead.
bool Navigator::backdrop(Canvas &canvas, const std::string &of) {
  auto kept = pictures_.find(of);
  if (kept == pictures_.end()) {
    if (pictures_.size() >= most_pictures) pictures_.clear();
    kept = pictures_.emplace(of, std::vector<uint8_t>()).first;
    std::vector<uint8_t> &picture = kept->second;

    const bool welcome = of == welcome_art_path;
    const bool found = welcome ? console_->welcome_picture(picture) : console_->picture(of, picture);
    if (!found && !welcome) placeholder(of.empty() ? "the games" : of, picture);
    // A welcome with no words on it is shown as it is.
    if (!picture.empty() && !(welcome && bare_ && welcome_.empty())) behind_words(picture, background, !welcome && !of.empty());
  }
  if (kept->second.empty()) return false;
  canvas.pixels(0, 0, screen_size, screen_size, kept->second.data());
  return true;
}

// A game's page, in the games or picked: its picture, name and what it is, with `top` above.
void Navigator::game_page(Canvas &canvas, const std::string &top) {
  backdrop(canvas, chosen().name);
  // The top of the painting is clear unless the table needs attention.
  if (console_->seats()) {
    const auto away = console_->away();
    const std::string status = !browsing_ ? top : away.empty() ? at_the_table(console_->seats(), "") :
        away.size() == 1 ? away[0] + "'s page is closed" : std::to_string(away.size()) + " pages are closed";
    const auto label = leaderboard::fitted(note_font, status, 192);
    const int half = Canvas::width(note_font, label) / 2 + 10;
    canvas.rect(middle - half, 38, 2 * half, 24, background);
    canvas.text(note_font, label, middle, 56, away.empty() ? white : accent);
  }

  const auto &name = chosen().title;
  const Font *font = &body_font;
  for (auto size : {&banner_font, &title_font, &heading_font, &large_font}) {
    if (Canvas::width(*size, name) <= 304) {
      font = size;
      break;
    }
  }
  const auto title = leaderboard::fitted(*font, name, 304);
  canvas.text(*font, title, middle, 251, black);
  canvas.text(*font, title, middle, 249, white);
  if (chosen().name == played_ && !console_->fault().empty()) {
    canvas.text(note_font, at_most(wrapped("It stopped: " + console_->fault(), 25), 2), middle, 275, warning);
  } else {
    const bool browse = browsing_ && console_->games().size() > 1;
    canvas.text(small_font, browse ? "Twist to browse · Tap to play" : "Tap to play", middle, 281, accent);
    if (browsing_) canvas.text(note_font, top, middle, 305, soft);
  }
}

std::string Navigator::code() const {
  switch (page()) {
    case Page::wifi: return wifi_code(network_.wifi_name);
    case Page::page: return network_.address + "/";
    case Page::settings: return settings_link_;
    default: return "";
  }
}

void Navigator::draw(Canvas &canvas) {
  canvas.fill(background);

  // A page that is a code (marshal.h draws it). On the knob's own Wi-Fi the two joining codes
  // are numbered, as steps, and the Wi-Fi is named. A home network is not named, and no code
  // joins a phone to it: whoever is in the room can see the screen, and joining the home
  // network is not the knob's to offer.
  const auto coded = [&](bool fits) {
    if (!fits) console_->log("The code is too long to show: " + code());
  };

  switch (holding_welcome_ ? Page::welcome : page()) {
    case Page::welcome: {
      // The words the knob was given are as big as its own name when they fit in two short
      // lines, and smaller the more there are, so that all of them fit.
      const bool pictured = backdrop(canvas, welcome_art_path);
      const bool empty = console_->games().empty();
      // A bare welcome has only the words it was given, which may be none.
      const std::string big = !welcome_.empty() ? wrapped(welcome_, 12) : bare_ ? "" : empty ? "No games" : "Pass\nthe Knob", body = wrapped(welcome_, 18);
      const bool large = lines(big) <= 2, medium = !large && lines(body) <= 4;
      const Font &font = large ? title_font : medium ? body_font : small_font;
      const std::string words = large ? big : medium ? body : at_most(wrapped(welcome_, 24), 6);
      if (pictured) {
        // Low down, where the picture is darkened for them, so it shows above.
        canvas.text(font, words, middle, 250 - (lines(words) - 1) * font.line(), white);
        if (!bare_) canvas.text(small_font, empty ? "Twist for setup" : "Hold for games", middle, 303, accent);
      } else {
        canvas.text(font, words, middle, 138 - (lines(words) - 1) * font.line() / 2 + (large ? 0 : -10), white);
        if (!bare_) canvas.text(body_font, empty ? "Twist for setup" : "Hold for games", middle, 238, accent);
      }
      return;  // It has no marker of its own, though it is counted in the others'.
    }
    case Page::what_next: {
      const Step &step = what_next[step_];
      const std::string words = wrapped(step.words, 24);
      canvas.text(body_font, step.heading, middle, 84, accent);
      canvas.text(plain_font, words, middle, 196 - (lines(words) - 1) * plain_font.line() / 2, white);
      if (step_ + 1 < static_cast<int>(std::size(what_next))) {
        canvas.text(small_font, "Twist to read on", middle, 303, accent);
      } else {
        // The last is accepted with a tap, so it has a button to tap.
        canvas.rect(middle - 74, 280, 148, 36, button);
        canvas.text(small_font, "Understood", middle, 305, white);
      }
      return;  // No marker: it is the only page there is to twist to.
    }
    case Page::wifi:
      coded(draw_joining(canvas, network_, false, console_->games().empty() ? "Already on it? Twist on" : "Twist on or hold to exit"));
      break;
    case Page::joined:
      if (network_.joined == 0) {
        canvas.text(title_font, "Nobody yet", middle, 128, white);
        canvas.text(body_font, "Twist back and scan\nthe Wi-Fi code first", middle, 190, accent);
      } else {
        // Who is at the table, not how many phones are on the Wi-Fi: "4 phones have joined"
        // was read as everyone being in when one was (the playtests of 2026-12-14).
        const int unnamed = console_->unnamed();
        canvas.text(title_font, "On the Wi-Fi", middle, 104, white);
        canvas.text(body_font, at_the_table(console_->seats(), "Nobody at the table yet"), middle, 148, white);
        if (unnamed > 0) canvas.text(note_font, unnamed == 1 ? "1 phone hasn't given a name yet" : std::to_string(unnamed) + " phones haven't given a name yet", middle, 176, soft);
        canvas.text(body_font, "Twist the knob\nfor the next code", middle, 226, accent);
      }
      break;
    case Page::page:
      coded(draw_joining(canvas, network_, true, console_->games().empty() ? "Twist for games" : "Hold for games"));
      break;
    case Page::passed:
      // The Yule prototype's page, line for line and place for place. Its places are the tops
      // of its lines, and a font here is placed by its baseline.
      canvas.text(large_font, wrapped(newcomer_ + " is in!", 18), middle, 50 + large_font.ascent, white);
      canvas.text(plain_font, "Pass me to the next player", middle, 140 + plain_font.ascent, white);
      canvas.rect(60, 190, 240, 90, button);
      canvas.text(plain_font, "Passed to me,", middle, 208 + plain_font.ascent, white);
      canvas.text(plain_font, "let me in!", middle, 236 + plain_font.ascent, white);
      if (!console_->games().empty()) canvas.text(small_font, "Hold for games", middle, 305, accent);
      return;  // It is not one of the round, so it has no dots.
    case Page::directory: {
      const int games = static_cast<int>(console_->games().size());
      backdrop(canvas, "");
      canvas.text(title_font, "Games", middle, 196, white);
      canvas.text(body_font, games == 0 ? "None on the card yet" : games == 1 ? "1 game to play" : std::to_string(games) + " games to play", middle, 240, white);
      canvas.text(small_font, games == 0 ? "Fetch one in the settings" : "Tap to open", middle, 303, accent);
      break;
    }
    case Page::game: {
      const auto now = console_->now();
      if (!introducing_ && !eye_at_ && !console_->seats() && console_->fault().empty()) {
        eye_at_ = now + 15000;
        console_->wake_at(eye_at_);
      }
      if (eye_at_ && now >= eye_at_) {
        if (now - eye_at_ < 5800) {
          console_->wake_at(now + 50);
          return eye(canvas, now - eye_at_);
        }
        eye_at_ = Board::never;
      }
      game_page(canvas, console_->big_screens() ? "Hold for menu" : "Hold to join");
      return marker(canvas, static_cast<int>(console_->games().size()), game_);
    }
    case Page::picked:
      game_page(canvas, "Picked by " + (console_->marshal() < 0 ? "the marshal" : leaderboard::fitted(plain_font, console_->seat_name(console_->marshal()), 130)));
      break;
    case Page::objection:
      canvas.text(body_font, wrapped(chosen().title, 18), middle, 88, accent);
      canvas.text(body_font, made_for(chosen()) + "\n" + at_the_table(console_->seats(), "Nobody is at the table"), middle, 168, white);
      canvas.text(body_font, "Tap to play anyway", middle, 262, accent);
      canvas.text(small_font, "Twist to go back", middle, 298, faint);
      return;  // It is not one of the games' pages, so it has no marker.
    case Page::settings:
      coded(draw_code(canvas, code(), "Settings", on_the_wifi(network_), "Scan with your camera", ""));
      break;
    case Page::reset: {
      static constexpr const char *next[] = {"Tap twice to begin", "Tap once more", "Now twist left", "Now twist right", "Restarting"};
      const bool begun = reset_ != Reset::idle;
      canvas.text(title_font, reset_ == Reset::done ? "Forgetting" : "Factory reset", middle, 118, begun ? accent : white);
      canvas.text(body_font, cancelled_ ? "Cancelled" : "Forgets everything\nthe knob has saved", middle, cancelled_ ? 182 : 166, white);
      canvas.text(body_font, next[static_cast<int>(reset_)], middle, 250, accent);
      break;
    }
    case Page::update: {
      static constexpr const char *next[] = {"Tap twice to install", "Tap once more", "Now twist left", "Now twist right", "Keep it plugged in"};
      const Update update = console_->update();
      // What the install is doing, or how the last ended, takes the place of what is new.
      const std::string words = cancelled_ ? "Cancelled" : wrapped(update.doing.empty() ? "New: " + update.news : update.doing, 24);
      // Under way, with something to measure: the ring fills, and the knob can only be watched.
      if (reset_ == Reset::done && update.installing && update.percent >= 0) {
        draw_ring(canvas, 0, update.percent * 60 / 100);
        canvas.text(body_font, update.doing, middle, 112, white);
        canvas.text(giant_font, std::to_string(update.percent) + "%", middle, 212, accent);
        canvas.text(plain_font, "Keep it plugged in", middle, 268, white);
        break;
      }
      canvas.text(title_font, reset_ == Reset::done ? "Updating" : "Update", middle, 92, reset_ != Reset::idle ? accent : white);
      if (update.doing.empty() && !cancelled_) canvas.text(plain_font, update.version, middle, 124, accent);
      canvas.text(plain_font, words, middle, 156, white);
      canvas.text(body_font, next[static_cast<int>(reset_)], middle, 268, accent);
      break;
    }
    case Page::evening:
      canvas.text(body_font, "Today", middle, 76, accent);
      leaderboard::draw_evening(canvas, console_->scores(), 106, 316, white);
      break;
    case Page::dev: {
      // The picture as it is, with nothing drawn on it, since it is there to be looked at.
      const std::string key = std::string(dev_folder) + "/" + dev_[dev_at_];
      auto kept = pictures_.find(key);
      if (kept == pictures_.end()) {
        if (pictures_.size() >= most_pictures) pictures_.clear();
        kept = pictures_.emplace(key, std::vector<uint8_t>()).first;
        console_->dev_picture(dev_[dev_at_], kept->second);
      }
      if (kept->second.empty()) canvas.text(body_font, wrapped(dev_[dev_at_] + " is not a whole screen", 20), middle, 170, accent);
      else canvas.pixels(0, 0, screen_size, screen_size, kept->second.data());
      return;  // No marker either.
    }
    case Page::about: {
      // The same facts as the page at /about, in the same words. Each row is a name, quietly,
      // and what it is, with the pair centred.
      const About about = console_->about();
      int baseline = 98;
      // The power has its picture between the two (power.h).
      const auto row = [&](const std::string &name, const std::string &value, const Power *picture = nullptr) {
        // At 14 pixels, so that an address with its words fits across the glass (owner, 2026-12-14).
        const int named = Canvas::width(reading_font, name), gap = 8;
        const int drawn = picture && picture->source != Power::Source::unknown ? power_width + gap : 0;
        const int left = middle - (named + gap + drawn + Canvas::width(reading_font, value)) / 2;
        if (name == "Knob OS") {
          os_left_ = left;
          os_right_ = left + named;
        }
        canvas.text(reading_font, name, left + named / 2, baseline, soft);
        if (drawn) draw_power(canvas, left + named + gap, baseline - 12, 1, *picture);
        canvas.text(reading_font, value, left + named + gap + drawn + Canvas::width(reading_font, value) / 2, baseline, white);
        baseline += 21;
      };
      canvas.text(body_font, "Pass the Knob", middle, 66, white);
      row("Knob OS", about.version);
      row("Its address", network_.address);
      if (!about.second.empty()) row("Second chip", about.second);
      if (!about.second_address.empty()) row("Its address", about.second_address);
      row("Game engine", version);
      row("Games", std::to_string(console_->games().size()));
      row("Card", about.card);
      row("Power", about.power, &about.level);

      // "Made with [a heart] by @gazoodle": the font has no heart, so one is drawn in the gap.
      const std::string before = "Made with", after = "by @gazoodle";
      const int gap = 30, left = middle - (Canvas::width(small_font, before) + gap + Canvas::width(small_font, after)) / 2;
      canvas.text(small_font, before, left + Canvas::width(small_font, before) / 2, 270, accent);
      heart(canvas, left + Canvas::width(small_font, before) + gap / 2, 255, rgb(226, 48, 62));
      canvas.text(small_font, after, left + Canvas::width(small_font, before) + gap + Canvas::width(small_font, after) / 2, 270, accent);
      canvas.text(reading_font, "(c) 2026 PolyForm Noncommercial", middle, 294, accent);
      break;
    }
  }

  marker(canvas, static_cast<int>(pages_.size()), at_);
}

}  // namespace engine
