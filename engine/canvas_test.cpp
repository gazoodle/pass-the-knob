// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the drawing does. Prints nothing and exits 0 when it passes. Run it with tools/test.
#undef NDEBUG
#include <cassert>
#include <memory>
#include <string>
#include "canvas.h"
#include "third_party/qrcodegen/qrcodegen.h"

using namespace engine;

namespace {

struct Drawing {
  std::unique_ptr<Frame> frame = std::make_unique<Frame>();
  Canvas canvas{*frame};
  Colour at(int x, int y) const { return (*frame)[y * screen_size + x]; }
  int count(Colour colour) const {
    int found = 0;
    for (const Colour pixel : *frame) found += pixel == colour;
    return found;
  }
};

void shapes_are_cut_off_at_the_edges() {
  Drawing drawing;
  drawing.canvas.fill(black);
  drawing.canvas.rect(-10, -10, 20, 20, white);
  assert(drawing.count(white) == 100 && drawing.at(9, 9) == white && drawing.at(10, 10) == black);

  drawing.canvas.fill(black);
  drawing.canvas.rect(350, 350, 50, 50, white);
  assert(drawing.count(white) == 100 && drawing.at(359, 359) == white);

  drawing.canvas.fill(black);
  drawing.canvas.disc({0, 0}, 5, white);
  assert(drawing.at(5, 0) == white && drawing.at(0, 5) == white && drawing.at(5, 5) == black);
}

void text_is_centred_and_sits_on_its_baseline() {
  Drawing drawing;
  drawing.canvas.fill(black);
  drawing.canvas.text(body_font, "Hxl", 180, 100, white);

  // These letters have no tail, so nothing is below the baseline, and the ink is as wide as
  // the line is said to be, give or take the white at each end of a letter.
  int left = screen_size, right = -1, top = screen_size, bottom = -1;
  for (int y = 0; y < screen_size; ++y)
    for (int x = 0; x < screen_size; ++x)
      if (drawing.at(x, y) != black) {
        left = std::min(left, x), right = std::max(right, x);
        top = std::min(top, y), bottom = std::max(bottom, y);
      }
  const int width = Canvas::width(body_font, "Hxl");
  assert(bottom == 99 && top >= 100 - body_font.ascent);
  assert(left >= 180 - width / 2 && right <= 180 + width / 2 + 1 && right - left >= width - 8);
  assert(drawing.count(white) > 50);  // Solid ink, not only the smoothed edges.

  // A second line is a line's height lower, and a letter with a tail goes below the baseline.
  drawing.canvas.fill(black);
  drawing.canvas.text(body_font, "\ng", 180, 100, white);
  for (int x = 0; x < screen_size; ++x) assert(drawing.at(x, 99) == black);
  bool below = false;
  for (int x = 0; x < screen_size; ++x) below = below || drawing.at(x, 100 + body_font.line() + 2) != black;
  assert(below);
}

void unknown_characters_are_question_marks_and_edges_are_safe() {
  // Text is UTF-8: a character the font hasn't, such as Cyrillic's "Ж", is one '?', and so is
  // a character cut short, however many of its bytes are left.
  const int question = Canvas::width(body_font, "?");
  assert(Canvas::width(body_font, "\xD0\x96") == question);
  assert(Canvas::width(body_font, "a\xE2\x9D") == Canvas::width(body_font, "a") + question);
  assert(Canvas::width(body_font, "\x80\x80") == question);

  Drawing drawing;
  drawing.canvas.fill(black);
  drawing.canvas.text(title_font, "Off the edge", 0, 5, white);  // Half of it is off the left and the top.
  drawing.canvas.text(title_font, "Off the edge", 359, 365, white);
  assert(drawing.count(black) < screen_size * screen_size);
}

void the_fonts_have_their_extra_characters() {
  // Each is drawn as itself, not as '?', so it is found in the table by its code: a character
  // drawn as '?' would draw the same pixels as one.
  const auto utf8 = [](char32_t c) {
    if (c < 0x800) return std::string{char(0xC0 | c >> 6), char(0x80 | (c & 0x3F))};
    if (c < 0x10000) return std::string{char(0xE0 | c >> 12), char(0x80 | (c >> 6 & 0x3F)), char(0x80 | (c & 0x3F))};
    return std::string{char(0xF0 | c >> 18), char(0x80 | (c >> 12 & 0x3F)), char(0x80 | (c >> 6 & 0x3F)), char(0x80 | (c & 0x3F))};
  };
  for (const Font *font : {&fine_font, &body_font, &poster_font}) {
    Drawing question, drawing;
    question.canvas.fill(black);
    question.canvas.text(*font, "?", 180, 200, white);
    for (size_t i = 0; i < extra_count; ++i) {
      drawing.canvas.fill(black);
      drawing.canvas.text(*font, utf8(extras[i].character), 180, 200, white);
      assert(*drawing.frame != *question.frame);
    }
  }

  // A phone sends "❤" with a selector after it, asking for colour, which takes no room.
  assert(Canvas::width(body_font, "❤\xEF\xB8\x8F") == Canvas::width(body_font, "❤"));
}

void a_code_is_drawn_as_the_library_made_it() {
  Drawing drawing;
  drawing.canvas.fill(rgb(255, 0, 0));
  const std::string text = "http://192.168.4.1/config";
  assert(drawing.canvas.qr(text, {180, 180}, 200));

  uint8_t code[qrcodegen_BUFFER_LEN_MAX], scratch[qrcodegen_BUFFER_LEN_MAX];
  assert(qrcodegen_encodeText(text.c_str(), scratch, code, qrcodegen_Ecc_MEDIUM, 1, 10, qrcodegen_Mask_AUTO, true));
  const int modules = qrcodegen_getSize(code), module = 200 / (modules + 4);
  assert(module >= 5);

  // The middle of every module is the right colour, and the square round them is white.
  const int left = 180 - modules * module / 2;
  for (int y = 0; y < modules; ++y)
    for (int x = 0; x < modules; ++x)
      assert(drawing.at(left + x * module + module / 2, left + y * module + module / 2) ==
             (qrcodegen_getModule(code, x, y) ? black : white));
  assert(drawing.at(80, 80) == white && drawing.at(279, 279) == white);
  assert(drawing.at(79, 79) == rgb(255, 0, 0) && drawing.at(280, 280) == rgb(255, 0, 0));
}

void a_code_too_fine_to_scan_is_refused() {
  Drawing drawing;
  drawing.canvas.fill(black);
  assert(!drawing.canvas.qr(std::string(150, 'x'), {180, 180}, 100));  // Modules would be under 3 pixels.
  assert(!drawing.canvas.qr(std::string(400, 'x'), {180, 180}, 360));  // More than the largest code holds.
  assert(drawing.count(black) == screen_size * screen_size);
}

}  // namespace

int main() {
  shapes_are_cut_off_at_the_edges();
  text_is_centred_and_sits_on_its_baseline();
  unknown_characters_are_question_marks_and_edges_are_safe();
  the_fonts_have_their_extra_characters();
  a_code_is_drawn_as_the_library_made_it();
  a_code_too_fine_to_scan_is_refused();
}
