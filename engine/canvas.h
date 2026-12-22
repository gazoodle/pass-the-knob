// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The engine's drawing. A Canvas draws into a Frame, which the board only shows, so a host
// test sees exactly the pixels the knob will. Anything that falls outside the frame is left
// out and is not an error.
#pragma once
#include <string>
#include <string_view>
#include <vector>
#include "board.h"
#include "font.h"

namespace engine {

using Colour = uint16_t;  // RGB565, as in a Frame.
constexpr Colour rgb(int red, int green, int blue) {
  return static_cast<Colour>(((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3));
}
inline constexpr Colour black = rgb(0, 0, 0), white = rgb(255, 255, 255);

class Canvas {
 public:
  explicit Canvas(Frame &frame) : frame_(frame) {}

  void fill(Colour colour) { frame_.fill(colour); }
  // The whole screen, for what draws all of it at once, as a film does.
  Frame &frame() { return frame_; }
  void rect(int left, int top, int width, int height, Colour colour);
  void disc(Point centre, int radius, Colour colour);

  // How wide one line of text is.
  static int width(const Font &font, std::string_view line);
  // Text, split into lines at '\n'. Each line is centred on the column `centre`, and the first
  // line's baseline is the row `baseline`. A character the font doesn't have is drawn as '?'.
  void text(const Font &font, std::string_view text, int centre, int baseline, Colour colour);

  // A block of pixels, `width` by `height`, with its top left corner at (left, top). `data` is
  // each pixel as two bytes, low byte first, row by row: RGB565 as a game's module holds it.
  void pixels(int left, int top, int width, int height, const uint8_t *data);

  // A QR code for `text`, black on a white square `side` pixels across, centred on `centre`.
  // False, with nothing drawn, if the text needs a code too fine to scan at that size.
  bool qr(std::string_view text, Point centre, int side);

 private:
  void blend(int x, int y, Colour colour, int coverage);

  Frame &frame_;
};

// The modules of a QR code for `text`, a row at a time from the top, each a '1' where it is
// dark and a '0' where it is not. Nothing if the text is too long for a code. For whatever
// draws a code that is not the knob's screen: a big screen's page is told these (navigator.h).
std::vector<std::string> qr_rows(std::string_view text);

}  // namespace engine
