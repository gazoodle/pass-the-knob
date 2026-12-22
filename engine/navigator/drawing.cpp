// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// How the navigator's pages look, and what their codes and words say. navigator.cpp says which
// page is showing.
#include "../navigator.h"
#include "inspector.h"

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

// How a game is played, rolling up its page as a film's credits do (owner, 2026-12-22, after
// the first person to play Christmas Cracker didn't know what to do). The page stays as it
// is, and the words come out from under the game's name and roll up over its picture, which
// is darkened behind them while they do: "coming out from underneath the game title, over the
// game artwork [with a suitable background tint so it's legible]". They are the game's own
// `description` and `how`, which its page on a phone shows too, so a game is put into words
// once. They wait pause_ms after the page is come to and roll once: a twist away and back
// rolls them again. Call it after the page is drawn. The speed, the size and the tint are the
// builder's, to be tuned on the knob.
namespace {
// The credits' numbers, to tune on the knob. The words have the picture from the top of the
// glass to the game's name, at `foot`, though the rim cuts their ends off near the top (owner).
constexpr int credits_pause_ms = 2000, credits_hand_ms = 3000, fade_ms = 400, pixels_a_second = 24, room = 262, gap = 16;
constexpr int foot = 200, feather = 56, edge = 34;
}  // namespace

// A twist while the credits roll moves them, a line a click, and they wait where they are
// put (owner, 2026-12-22, for someone who couldn't read them as fast as they rolled). With
// no twist for a while they roll on, and the twist is the games' again. False if the twist
// was not the credits'.
bool Navigator::credits_twisted(int detents) {
  const uint64_t now = console_->now();
  const int64_t end = static_cast<int64_t>(foot + credits_tall_) * 1000;
  if (credits_for_.empty() || credits_lines_.empty() || credits_let_go_ || now < credits_from_ + credits_pause_ms || credits_at_ >= end) return false;

  credits_at_ = std::clamp<int64_t>(credits_at_ + static_cast<int64_t>(detents) * small_font.line() * 1000, 0, static_cast<int64_t>(foot / 2 + credits_tall_) * 1000);
  credits_hand_ = credits_tick_ = now;
  console_->click(Click::tick);
  console_->redraw();
  return true;
}

void Navigator::credits(Canvas &canvas) {
  constexpr int pause_ms = credits_pause_ms;
  // With people at the table the words stop under the line that says so. The dark goes to
  // the top, and thins out towards the name.
  const int top = console_->seats() ? 64 : 0;
  const Font &font = small_font;
  const Choice &game = chosen();
  const uint64_t now = console_->now();
  if (credits_for_ != game.name) {
    credits_for_ = game.name;
    credits_from_ = now;
    credits_lines_.clear();
    if (!game.how.empty()) {
      // Each thing to know is wrapped to the glass, with a space between them.
      const std::string all = game.description + "\n" + game.how + "\nTo stop a game, press and hold the screen.";
      for (size_t at = 0; at < all.size();) {
        const size_t end = std::min(all.find('\n', at), all.size());
        std::string line;
        for (size_t word = at; word < end;) {
          const size_t space = std::min(all.find(' ', word), end);
          const std::string longer = line + (line.empty() ? "" : " ") + all.substr(word, space - word);
          if (!line.empty() && Canvas::width(font, longer) > room) {
            credits_lines_.push_back(line);
            line = all.substr(word, space - word);
          } else {
            line = longer;
          }
          word = space + 1;
        }
        if (!line.empty()) credits_lines_.push_back(line), credits_lines_.push_back("");
        at = end + 1;
      }
    }
    int tall = 0;
    for (const std::string &words : credits_lines_) tall += words.empty() ? gap : font.line();
    credits_tall_ = tall, credits_at_ = 0, credits_tick_ = now + pause_ms, credits_hand_ = 0, credits_let_go_ = false;
    credits_until_ = credits_lines_.empty() ? now : now + pause_ms + static_cast<uint64_t>(foot + tall) * 1000 / pixels_a_second;
  }
  // They roll by the clock, but for a while after a twist, when they wait where it put them.
  const int64_t end = static_cast<int64_t>(foot + credits_tall_) * 1000;
  const bool rolling = !credits_lines_.empty() && credits_at_ < end && now >= credits_from_ + pause_ms;
  const bool in_hand = credits_hand_ && now < credits_hand_ + credits_hand_ms;
  if (rolling) {
    if (credits_hand_ && !in_hand) credits_let_go_ = true;
    if (!in_hand) credits_at_ += static_cast<int64_t>(now - std::min(credits_tick_, now)) * pixels_a_second;
    credits_tick_ = now;
    credits_until_ = now + static_cast<uint64_t>(std::max<int64_t>(end - credits_at_, 0) / pixels_a_second) + (in_hand ? credits_hand_ + credits_hand_ms - now : 0);
  }
  // The eye doesn't look in while there is reading to do.
  if (eye_at_ && eye_at_ != Board::never && eye_at_ > now && eye_at_ < credits_until_ + 3000) eye_at_ = credits_until_ + 3000;
  const uint64_t eye = eye_at_ > now ? eye_at_ : Board::never;
  if (now >= credits_until_) return console_->wake_at(eye);
  if (now < credits_from_ + pause_ms) return console_->wake_at(std::min(credits_from_ + pause_ms, eye));

  // The picture is darkened where the words go, softly as it comes and goes.
  const int since = static_cast<int>(now - credits_from_) - pause_ms, left = static_cast<int>(credits_until_ - now);
  const int strength = std::min({since, left, fade_ms}) * 16 / fade_ms, into = static_cast<int>(credits_at_ / 1000);
  Frame &frame = canvas.frame();
  for (int y = 0; y < foot; ++y) {
    const int soft = std::min(foot - y, feather), keep = 16 - 12 * strength * soft / (16 * feather);
    for (int x = 0; x < screen_size; ++x) {
      uint16_t &pixel = frame[y * screen_size + x];
      pixel = static_cast<uint16_t>(((pixel >> 11) * keep / 16) << 11 | (((pixel >> 5) & 63) * keep / 16) << 5 | ((pixel & 31) * keep / 16));
    }
  }

  // What lies above and below is kept and put back, so that a line comes out from under the
  // game's name and goes in under the rim, and nothing else on the page is written over.
  const int above = std::max(top - edge, 0);
  credits_kept_.assign(frame.begin() + above * screen_size, frame.begin() + top * screen_size);
  credits_kept_.insert(credits_kept_.end(), frame.begin() + foot * screen_size, frame.begin() + (foot + edge) * screen_size);
  int baseline = foot + font.ascent - into;
  for (const std::string &words : credits_lines_) {
    if (!words.empty() && baseline > top - edge + font.ascent && baseline - font.ascent < foot) canvas.text(font, words, middle, baseline, white);
    baseline += words.empty() ? gap : font.line();
  }
  std::copy(credits_kept_.begin(), credits_kept_.begin() + (top - above) * screen_size, frame.begin() + above * screen_size);
  std::copy(credits_kept_.begin() + (top - above) * screen_size, credits_kept_.end(), frame.begin() + foot * screen_size);
  console_->wake_at(now + 50);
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
  // A game's credits begin again whenever its page is come back to.
  if (holding_welcome_ || (page() != Page::game && page() != Page::picked)) credits_for_.clear();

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
        canvas.rect(middle - 84, 280, 168, 36, button);
        canvas.text(small_font, "Acknowledge", middle, 305, white);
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
      const auto cover = [&] {
        game_page(canvas, console_->big_screens() ? "Hold for menu" : "Hold to join");
        credits(canvas);
        marker(canvas, static_cast<int>(console_->games().size()), game_);
      };
      if (!eye_at_ || now < eye_at_) return cover();
      if (now - eye_at_ >= inspector::duration || console_->seats() || !console_->fault().empty()) {
        eye_at_ = Board::never;
        return cover();
      }

      // Read both poses once, inside the cover cache's memory budget. An older
      // console pack can still be on the card when the firmware is updated.
      if (!pictures_.count("/inspector")) {
        if (pictures_.size() > most_pictures - 3) pictures_.clear();
        if (!console_->picture("", pictures_["/inspector"], "inspector") ||
            !console_->picture("", pictures_["/squint"], "squint")) {
          pictures_.erase("/inspector");
          pictures_.erase("/squint");
          eye_at_ = Board::never;
          return cover();
        }
        eye_at_ = console_->now();
      }
      const int elapsed = console_->now() - eye_at_;
      if (inspector::slide(elapsed)) cover();
      console_->wake_at(console_->now() + 50);
      return inspector::draw(canvas, elapsed, pictures_.at("/inspector"), pictures_.at("/squint"));
    }
    case Page::picked:
      game_page(canvas, "Picked by " + (console_->marshal() < 0 ? "the marshal" : leaderboard::fitted(plain_font, console_->seat_name(console_->marshal()), 130)));
      credits(canvas);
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
      const Update update = console_->update();
      // A clone goes down a cable to another knob, and both are on their batteries.
      const char *const keep = update.clone ? "Keep the cable in" : "Keep it plugged in";
      const char *const next[] = {update.clone ? "Tap twice to clone" : "Tap twice to install", "Tap once more", "Now twist left", "Now twist right", keep};
      // What the install is doing, or how the last ended, takes the place of what is new.
      const std::string words = cancelled_ ? "Cancelled" : wrapped(!update.doing.empty() ? update.doing : update.clone ? update.news : "New: " + update.news, 24);
      // Under way, with something to measure: the ring fills, and the knob can only be watched.
      if (reset_ == Reset::done && update.installing && update.percent >= 0) {
        draw_ring(canvas, 0, update.percent * 60 / 100);
        canvas.text(body_font, update.doing, middle, 112, white);
        canvas.text(giant_font, std::to_string(update.percent) + "%", middle, 212, accent);
        canvas.text(plain_font, keep, middle, 268, white);
        break;
      }
      const char *const title = update.clone ? (reset_ == Reset::done ? "Cloning" : "Clone the Knob?") : reset_ == Reset::done ? "Updating" : "Update";
      // The clone's title is the longer, and at the update's size it runs off the glass up there.
      canvas.text(update.clone ? heading_font : title_font, title, middle, 92, reset_ != Reset::idle ? accent : white);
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
      // The dial font has no ™ glyph. Set the two letters above the baseline.
      const std::string title = "Pass the Knob";
      const int mark = Canvas::width(reading_font, "TM");
      canvas.text(body_font, title, middle - mark / 2 - 1, 66, white);
      canvas.text(reading_font, "TM", middle + Canvas::width(body_font, title) / 2 + 1, 55, white);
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
      canvas.text(reading_font, "passtheknob.com", middle, 315, white);
      break;
    }
  }

  marker(canvas, static_cast<int>(pages_.size()), at_);
}

}  // namespace engine
