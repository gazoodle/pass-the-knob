// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Draws the style guide's mock-ups of the knob's screen (docs/style/knob.md), with the
// engine's own canvas and fonts, so that what is agreed can be looked at before any of it is
// built. Nothing here is the engine's or a game's: each picture is laid out by hand. From the
// repository's root:
//
//   cc -c engine/third_party/qrcodegen/qrcodegen.c -o /tmp/qrcodegen.o
//   c++ -std=c++17 -Iengine docs/style/mock.cpp engine/canvas.cpp engine/fonts/font_data.cpp /tmp/qrcodegen.o -o /tmp/mock
//   /tmp/mock <folder>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "../../engine/canvas.h"
#include "../../engine/font.h"
#include "../../engine/third_party/qrcodegen/qrcodegen.h"
#include "../../tools/picture.h"

using namespace engine;

namespace {

constexpr int middle = screen_size / 2;
constexpr double pi = 3.14159265358979;

// The four colours with a meaning (knob.md, Colour), and the grounds of the two kinds of page.
constexpr Colour gold = rgb(255, 196, 64), on_gold = rgb(27, 19, 0), good = rgb(96, 208, 128), bad = rgb(255, 96, 96), quiet = rgb(150, 150, 162);
constexpr Colour knob_ground = rgb(10, 22, 58), trivia_ground = rgb(30, 18, 66), cracker_ground = rgb(70, 8, 16);
const char *const tick = "\xE2\x9C\x94", *const cross = "\xE2\x9D\x8C", *const dots = "\xE2\x80\xA6";

Colour mix(Colour under, Colour over, int part, int of) {
  const auto channel = [&](int shift, int mask) { return (((under >> shift) & mask) * (of - part) + ((over >> shift) & mask) * part) / of; };
  return static_cast<Colour>(channel(11, 31) << 11 | channel(5, 63) << 5 | channel(0, 31));
}

struct Screen {
  Frame frame{};
  Canvas canvas{frame};
  Colour ground;
  std::string folder;

  Screen(std::string into, Colour on) : ground(on), folder(std::move(into)) { canvas.fill(ground); }

  // Any shape, said as whether a point is in it, with its edge softened.
  void shape(Colour colour, const std::function<bool(double, double)> &inside) {
    for (int y = 0; y < screen_size; ++y)
      for (int x = 0; x < screen_size; ++x) {
        int in = 0;
        for (int sub = 0; sub < 9; ++sub) in += inside(x + (sub % 3) / 3.0 + 1 / 6.0, y + (sub / 3) / 3.0 + 1 / 6.0);
        if (in) frame[y * screen_size + x] = mix(frame[y * screen_size + x], colour, in, 9);
      }
  }
  // Part of a ring, clockwise from the top, `from` and `to` being shares of the whole way round.
  void ring(int cx, int cy, double outer, double inner, double from, double to, Colour colour) {
    shape(colour, [=](double x, double y) {
      const double dx = x - cx, dy = y - cy, far = std::sqrt(dx * dx + dy * dy);
      double round = std::atan2(dx, -dy) / (2 * pi);
      if (round < 0) round += 1;
      return far <= outer && far >= inner && round >= from && round <= to;
    });
  }
  // A bar with round ends, its middle at (cx, cy).
  void pill(int cx, int cy, int wide, int tall, Colour colour) {
    shape(colour, [=](double x, double y) {
      const double half = tall / 2.0, along = std::max(std::fabs(x - cx) - (wide / 2.0 - half), 0.0), across = y - cy;
      return along * along + across * across <= half * half;
    });
  }

  std::string fitted(const Font &font, std::string words, int room) {
    if (Canvas::width(font, words) <= room) return words;
    while (!words.empty() && Canvas::width(font, words + dots) > room) {
      words.pop_back();
      while (!words.empty() && (words.back() & 0xC0) == 0x80) words.pop_back();
    }
    return words + dots;
  }
  // The largest of the fonts that the words fit the room in, or the smallest of them.
  const Font &fitting(std::initializer_list<const Font *> fonts, const std::string &said, int room) {
    for (const Font *font : fonts)
      if (Canvas::width(*font, said) <= room) return *font;
    return **(fonts.end() - 1);
  }
  void words(const Font &font, const std::string &said, int cx, int cy, Colour colour) { canvas.text(font, said, cx, cy + font.ascent * 3 / 8, colour); }

  // The highlighted chip: larger and filled. Anything else that can be tapped: an outlined chip.
  void chosen(const std::string &said, int cx, int cy, int wide, Colour fill = gold, Colour ink = on_gold, int inset = 0) {
    pill(cx, cy, wide, 48, fill);
    const Font &font = fitting({&body_font, &small_font, &note_font}, said, wide - 40 - inset);
    words(font, fitted(font, said, wide - 40 - inset), cx + inset / 2, cy, ink);
  }
  void other(const std::string &said, int cx, int cy, int wide, Colour colour = white, int inset = 0) {
    pill(cx, cy, wide, 38, colour);
    pill(cx, cy, wide - 4, 34, ground);
    const Font &font = fitting({&small_font, &note_font}, said, wide - 32 - inset);
    words(font, fitted(font, said, wide - 32 - inset), cx + inset / 2, cy, colour);
  }
  // A small round mark at a chip's left end: a letter, or the "?" of Help.
  void badge(const std::string &letter, int cx, int cy, Colour fill, Colour ink) {
    canvas.disc({cx, cy}, 15, fill);
    words(note_font, letter, cx, cy, ink);
  }
  // Where you are in a scroller: a dot for each thing, down the right of the rim.
  void place(int count, int at) {
    for (int dot = 0; dot < count; ++dot) {
      const double angle = (dot - (count - 1) / 2.0) * 0.105;
      canvas.disc({middle + static_cast<int>(std::lround(166 * std::cos(angle))), middle + static_cast<int>(std::lround(166 * std::sin(angle)))}, dot == at ? 5 : 3, dot == at ? white : quiet);
    }
  }
  // Time running down, or a hold filling: a ring at the rim.
  void rim(double share, Colour colour) {
    ring(middle, middle, 179, 172, 0, 1, mix(ground, white, 1, 8));
    ring(middle, middle, 179, 172, 0, share, colour);
  }
  // A box that is ticked or empty, for a setting that is on or off.
  void box(int cx, int cy, bool on, Colour colour, Colour under) {
    canvas.rect(cx - 12, cy - 12, 24, 24, colour);
    canvas.rect(cx - 9, cy - 9, 18, 18, under);
    if (on) words(note_font, tick, cx, cy, colour);
  }

  void done(const std::string &name) { save(frame, folder + "/" + name + ".bmp"); }
};

// Four answers, all on the screen, so any can be tapped. With a controller playing, each has
// its button's colour on its letter and nowhere else.
void four(const std::string &folder, const std::string &name, const std::vector<std::string> &answers, int at, bool controller) {
  Screen screen(folder, trivia_ground);
  const Colour buttons[] = {rgb(110, 210, 110), rgb(245, 100, 90), rgb(96, 160, 255), rgb(250, 204, 70)};
  const char *letters[] = {"A", "B", "X", "Y"};
  screen.rim(0.62, gold);
  screen.words(note_font, "Question 7 of 10", middle, 52, quiet);
  for (int row = 0; row < 4; ++row) {
    const int cy = 102 + row * 52, wide = 270, left = middle - wide / 2 + (row == at ? 24 : 22);
    if (row == at) screen.chosen(answers[row], middle, cy, wide, gold, on_gold, 30);
    else screen.other(answers[row], middle, cy, wide, white, 30);
    if (controller) screen.badge(letters[row], left, cy, buttons[row], black);
    else screen.words(small_font, letters[row], left, cy, row == at ? on_gold : quiet);
  }
  screen.done(name);
}

// The answer shown. Nothing here is an answer to tap any more, so none of it is a chip: the
// one chip is the way on. Drawn two ways, as green words and as a green band across the glass.
void revealed(const std::string &folder, const std::string &name, bool band) {
  Screen screen(folder, trivia_ground);
  const std::string right = std::string(tick) + " Venus";
  screen.words(note_font, "Question 7 of 10", middle, 52, quiet);
  if (band) screen.canvas.rect(0, 100, screen_size, 76, good);
  screen.words(screen.fitting({&title_font, &large_font, &body_font}, right, 290), right, middle, 138, band ? black : good);
  screen.words(small_font, std::string(cross) + " You said Mars", middle, 206, bad);
  screen.chosen("Next question", middle, 268, 230);
  screen.done(name);
}

// More than four: the one chosen in the middle, its neighbours above and below, and where you
// are in them at the rim.
void scroller(const std::string &folder, const std::string &name, Colour ground, const std::string &title, const std::vector<std::string> &three, int count, int at) {
  Screen screen(folder, ground);
  screen.words(small_font, title, middle, 70, white);
  if (!three[0].empty()) screen.other(three[0], middle - 8, 128, 250);
  screen.chosen(three[1], middle - 8, 180, 262);
  if (!three[2].empty()) screen.other(three[2], middle - 8, 232, 250);
  screen.place(count, at);
  screen.done(name);
}

void number(const std::string &folder) {
  Screen screen(folder, rgb(20, 24, 34));
  screen.words(small_font, "How much of a knob?", middle, 66, white);
  screen.other("6", middle - 8, 116, 110);
  screen.pill(middle - 8, 180, 150, 72, gold);
  screen.words(giant_font, "7", middle - 8, 180, on_gold);
  screen.other("8", middle - 8, 244, 110);
  screen.place(11, 7);
  screen.done("06-number");
}

void pair(const std::string &folder) {
  Screen screen(folder, rgb(18, 44, 36));
  screen.words(note_font, "Team Tinsel wrote", middle, 84, quiet);
  screen.words(body_font, "Venis", middle, 124, white);
  screen.words(note_font, "The answer is Venus", middle, 162, quiet);
  screen.other("Wrong", middle - 72, 222, 128);
  screen.other("Right", middle + 72, 222, 128);
  screen.done("07-pair");
}

// The action menu, which a hold opens anywhere: the engine's lines, with a game's own before
// and after them.
void menu(const std::string &folder, const std::string &name, const std::vector<std::string> &three, int at, int help, bool sure) {
  Screen screen(folder, knob_ground);
  screen.words(note_font, "Paused", middle, 58, quiet);
  screen.words(small_font, "Trivia", middle, 84, white);
  const int rows[] = {132, 184, 236};
  for (int row = 0; row < 3; ++row) {
    if (three[row].empty()) continue;
    const int inset = row == help ? 30 : 0;
    if (row == 1) screen.chosen(three[row], middle - 8, rows[row], 262, sure ? bad : gold, sure ? black : on_gold, inset);
    else screen.other(three[row], middle - 8, rows[row], 250, white, inset);
    // Help's mark is a yellow "?" in a circle, turned round on the gold chip so it still shows.
    if (row == help) screen.badge("?", middle - 8 - (row == 1 ? 131 : 125) + 24, rows[row], row == 1 ? on_gold : gold, row == 1 ? gold : on_gold);
  }
  screen.place(7, at);
  screen.done(name);
}

void checks(const std::string &folder) {
  Screen screen(folder, cracker_ground);
  screen.words(small_font, "Christmas Cracker", middle, 66, white);
  screen.other("Charades", middle, 122, 250, white, -30);
  screen.box(middle + 125 - 28, 122, true, white, cracker_ground);
  screen.other("Practice round", middle, 172, 250, white, -30);
  screen.box(middle + 125 - 28, 172, false, white, cracker_ground);
  screen.chosen("Start", middle, 240, 200);
  screen.done("11-checks");
}

void go_on(const std::string &folder) {
  Screen screen(folder, trivia_ground);
  screen.words(small_font, "After 7 questions", middle, 66, white);
  const char *names[] = {"Priya", "Oluwaseun", "Bartholomew-James"};
  const char *points[] = {"6", "5", "3"};
  for (int row = 0; row < 3; ++row) {
    screen.canvas.text(body_font, screen.fitted(body_font, names[row], 170), middle - 26, 122 + row * 42, row ? white : gold);
    screen.canvas.text(body_font, points[row], middle + 104, 122 + row * 42, row ? white : gold);
  }
  screen.chosen("Next question", middle, 276, 230);
  screen.done("12-go-on");
}

void hold(const std::string &folder) {
  Screen screen(folder, knob_ground);
  screen.rim(0.62, gold);
  screen.words(small_font, "Pass the knob to", middle, 106, quiet);
  screen.words(title_font, "Priya", middle, 156, white);
  screen.words(small_font, "Press and hold the screen", middle, 222, white);
  screen.done("13-hold");
}

void waiting(const std::string &folder) {
  Screen screen(folder, trivia_ground);
  screen.words(small_font, "Waiting for", middle, 140, quiet);
  screen.words(title_font, "Priya", middle, 188, white);
  screen.words(note_font, "to choose on a phone", middle, 236, quiet);
  screen.done("14-waiting");
}

void trouble(const std::string &folder) {
  Screen screen(folder, knob_ground);
  screen.canvas.text(body_font, "The card\ncan't be read", middle, 100, white);
  screen.canvas.text(note_font, "Switch the knob off, push the\ncard in and switch it on", middle, 186, quiet);
  screen.chosen("Try again", middle, 262, 200);
  screen.done("15-trouble");
}

// A code with a coloured picture in its middle that says what it is for. It is made at the
// highest level of error correction, so that what the picture covers can be lost. Whether a
// phone scans it off a real knob has not been tried.
void code(const std::string &folder, const std::string &name, const std::string &title, const std::string &text, const std::string &under, const std::function<void(Screen &, int, int)> &picture) {
  Screen screen(folder, knob_ground);
  uint8_t made[qrcodegen_BUFFER_LEN_FOR_VERSION(10)], scratch[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
  if (!qrcodegen_encodeText(text.c_str(), scratch, made, qrcodegen_Ecc_HIGH, 1, 10, qrcodegen_Mask_AUTO, true)) return;
  const int modules = qrcodegen_getSize(made), side = 196, module = side / (modules + 4), cy = 178;
  const int left = middle - modules * module / 2, top = cy - modules * module / 2;
  screen.canvas.rect(middle - side / 2, cy - side / 2, side, side, white);
  for (int y = 0; y < modules; ++y)
    for (int x = 0; x < modules; ++x)
      if (qrcodegen_getModule(made, x, y)) screen.canvas.rect(left + x * module, top + y * module, module, module, black);
  screen.canvas.disc({middle, cy}, 27, white);
  picture(screen, middle, cy);
  screen.words(small_font, title, middle, 54, white);
  screen.words(note_font, under, middle, 304, white);
  screen.done(name);
}

void wifi_mark(Screen &screen, int cx, int cy) {
  const Colour blue = rgb(30, 120, 240);
  const int foot = cy + 15;
  screen.canvas.disc({cx, foot}, 4, blue);
  for (const double far : {12.0, 21.0, 30.0}) screen.ring(cx, foot, far, far - 5, 0.875, 1, blue), screen.ring(cx, foot, far, far - 5, 0, 0.125, blue);
}
void cog(Screen &screen, int cx, int cy) {
  const Colour steel = rgb(84, 96, 120);
  screen.shape(steel, [=](double x, double y) {
    const double dx = x - cx, dy = y - cy, far = std::sqrt(dx * dx + dy * dy), round = std::atan2(dy, dx);
    return far >= 7 && far <= (std::cos(round * 8) > 0 ? 21 : 15);
  });
}
void people(Screen &screen, int cx, int cy) {
  const Colour back = rgb(150, 110, 220), front = rgb(96, 60, 190);
  const auto person = [&](int x, int y, Colour colour) {
    screen.canvas.disc({x, y - 6}, 6, colour);
    screen.shape(colour, [=](double px, double py) { return py <= y + 14 && py >= y + 2 && (px - x) * (px - x) + (py - y - 14) * (py - y - 14) <= 12 * 12; });
  };
  person(cx - 11, cy - 2, back);
  person(cx + 11, cy - 2, back);
  person(cx, cy + 3, front);
}
void link(Screen &screen, int cx, int cy) {
  const Colour colour = rgb(96, 60, 190);
  for (const int side : {-1, 1})
    screen.shape(colour, [=](double x, double y) {
      // One link: a ring with round ends, lying along the diagonal.
      const double dx = x - cx - side * 7.5, dy = y - cy + side * 7.5, along = (dx - dy) / std::sqrt(2.0), across = (dx + dy) / std::sqrt(2.0);
      const double out = std::max(std::fabs(along) - 6, 0.0), far = std::sqrt(out * out + across * across);
      return far <= 10 && far >= 5.5;
    });
}

}  // namespace

int main(int count, char **arguments) {
  if (count != 2) return std::fprintf(stderr, "docs/style/mock <folder>\n"), 1;
  const std::string folder = arguments[1];

  four(folder, "01-four-answers", {"Mercury", "Venus", "Mars", "Jupiter"}, 1, false);
  four(folder, "02-four-answers-longest", {"Lighthouse of Alexandria", "Great Pyramid of Giza", "Colossus of Rhodes", "Temple of Artemis"}, 0, false);  // Trivia's longest answer is 24 characters
  revealed(folder, "03-revealed-words", false);
  revealed(folder, "03-revealed-band", true);
  four(folder, "04-four-answers-controller", {"Mercury", "Venus", "Mars", "Jupiter"}, 1, true);
  scroller(folder, "05-scroller", trivia_ground, "Choose a category", {"Food and drink", "Science and nature", "Sport and games"}, 9, 3);
  number(folder);
  pair(folder);
  menu(folder, "08-menu-opened", {"Choose a new category", "Carry on", "Back"}, 1, -1, false);
  menu(folder, "09-menu-help", {"Abandon game", "Help", "Joining codes"}, 4, 1, false);
  menu(folder, "10-menu-sure", {"Back", "Sure?", "Help"}, 3, 2, true);
  checks(folder);
  go_on(folder);
  hold(folder);
  waiting(folder);
  trouble(folder);
  code(folder, "16-code-wifi", "1  Join the Wi-Fi", "WIFI:T:nopass;S:Pass the Knob;;", "Pass the Knob", wifi_mark);
  code(folder, "17-code-page-people", "2  Open the page", "http://192.168.4.1/", "192.168.4.1", people);
  code(folder, "18-code-page-link", "2  Open the page", "http://192.168.4.1/", "192.168.4.1", link);
  code(folder, "19-code-settings", "Settings", "http://192.168.4.1/config?k=AB12CD34", "For whoever owns the knob", cog);
}
