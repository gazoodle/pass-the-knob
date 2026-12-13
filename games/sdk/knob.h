// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a game is written against. A game is a WebAssembly module: tools/wasm compiles one
// source file that includes this into it. The functions under "What a game may ask" are the
// module's imports, which the engine answers (engine/wasm_game.cpp), and a game exports the
// functions under "What a game is told" that it wants to hear. This file and wasm_game.cpp are
// the two ends of one contract: change them together.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>

#define KNOB_IMPORT(name) __attribute__((import_module("knob"), import_name(#name)))
// Put before a function to export it under this name: KNOB_EXPORT(start) void start() {...}
#define KNOB_EXPORT(name) extern "C" __attribute__((export_name(#name), used))

// What a game is told. Only start and draw must be there.
//   start()                     Once, before anything else. The table may have people at it.
//   turned(detents)             The knob moved this many detents, clockwise positive.
//   touched(gesture, down_x, down_y, up_x, up_y)
//                               A finger did one of the things in knob::Gesture.
//   seated(seat) -> int         Someone took a new seat, the last one. 0 refuses them.
//   said(seat, size)            A phone in this seat sent a message, which is knob::message(size).
//   woke()                      The time asked for with knob::wake_at() has come.
//   draw()                      Draw the whole screen. The drawing calls work only in here.

// What a game may ask, as the module imports it. The wrappers in `knob` below are easier.
extern "C" {
KNOB_IMPORT(redraw) void knob_redraw();
KNOB_IMPORT(click) void knob_click(int click);
KNOB_IMPORT(log) void knob_log(const char *sentence, uint32_t size);
KNOB_IMPORT(now) int64_t knob_now();
KNOB_IMPORT(wake_at) void knob_wake_at(int64_t time);
KNOB_IMPORT(random) uint32_t knob_random();
KNOB_IMPORT(seats) int knob_seats();
KNOB_IMPORT(seat_name) int knob_seat_name(int seat, char *into, uint32_t room);
KNOB_IMPORT(tell) void knob_tell(int seat, const char *state, uint32_t size);
KNOB_IMPORT(nudge) void knob_nudge(int seat);
KNOB_IMPORT(read) int knob_read(const char *name, uint32_t name_size, int64_t offset, void *into, uint32_t room);
KNOB_IMPORT(quit) void knob_quit();
KNOB_IMPORT(fill) void knob_fill(int colour);
KNOB_IMPORT(rect) void knob_rect(int left, int top, int width, int height, int colour);
KNOB_IMPORT(disc) void knob_disc(int x, int y, int radius, int colour);
KNOB_IMPORT(text) void knob_text(int font, const char *text, uint32_t size, int centre, int baseline, int colour);
KNOB_IMPORT(text_width) int knob_text_width(int font, const char *text, uint32_t size);
KNOB_IMPORT(font_ascent) int knob_font_ascent(int font);
KNOB_IMPORT(font_line) int knob_font_line(int font);
KNOB_IMPORT(pixels) void knob_pixels(int left, int top, int width, int height, const void *data, uint32_t size);
}

namespace knob {

// The screen is round, 360 pixels across, with (0, 0) at the top left of the square around it.
inline constexpr int screen_size = 360;

// As engine/board.h, which says exactly what each is.
enum class Gesture { tap, double_tap, hold, hold_drag, north, east, south, west, moving };
enum class Click { tick, tap };

// The engine's fonts, all Roboto: 40 pixels bold, 26 and 20 medium, 30 and 20 regular, then
// 12, 14 and 16 medium, 48, 64 and 96 bold, and 36 medium. Those seven need engine 0.2.2: an
// older engine draws the ones it doesn't have as `small`.
enum class Font { title, body, small, large, plain, fine, reading, note, banner, giant, poster, heading };

// A colour is RGB565, as the screen has it.
using Colour = uint16_t;
constexpr Colour rgb(int red, int green, int blue) {
  return static_cast<Colour>(((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3));
}
inline constexpr Colour black = rgb(0, 0, 0), white = rgb(255, 255, 255);

// Asks for draw() once the game has finished with what it is being told now.
inline void redraw() { knob_redraw(); }
// What the hand feels.
inline void click(Click click) { knob_click(static_cast<int>(click)); }
// A sentence for the knob's log: something the game did, and why.
inline void log(std::string_view sentence) { knob_log(sentence.data(), sentence.size()); }
// Milliseconds since the knob started.
inline int64_t now() { return knob_now(); }
// Asks for one woke() at this time. There is one wake: asking again replaces it, and a
// negative time cancels it.
inline void wake_at(int64_t time) { knob_wake_at(time); }
// A number nobody could guess.
inline uint32_t random() { return knob_random(); }

// The table. Seats are numbered from 0 in the order they were taken, and none is given up.
inline int seats() { return knob_seats(); }
inline std::string seat_name(int seat) {
  std::string name(64, '\0');
  name.resize(knob_seat_name(seat, name.data(), name.size()));
  return name;
}
// What the phones in a seat are to show: a JSON object, which the game's page is given as it
// is. Seat -1 is every phone with no seat, and seat -2 every big screen: a television or an
// iPad for the room to watch, which has no seat. The big screens are shown what seat -1 is
// until they are told something of their own. Telling a seat the same thing again sends nothing.
inline void tell(int seat, std::string_view state) { knob_tell(seat, state.data(), state.size()); }
// A nudge from whoever holds the knob, to a seat that is keeping the table waiting.
inline void nudge(int seat) { knob_nudge(seat); }

// Reads up to `room` bytes of a file in the game's pack, from `offset` bytes in. How many were
// read, or -1 if the file can't be read.
inline int read(std::string_view name, int64_t offset, void *into, uint32_t room) {
  return knob_read(name.data(), name.size(), offset, into, room);
}
// Ends the game, and the navigator takes over.
inline void quit() { knob_quit(); }

// Drawing, as engine/canvas.h. Text is split into lines at '\n', each centred on the column
// `centre`, with the first line's baseline on the row `baseline`.
inline void fill(Colour colour) { knob_fill(colour); }
inline void rect(int left, int top, int width, int height, Colour colour) { knob_rect(left, top, width, height, colour); }
inline void disc(int x, int y, int radius, Colour colour) { knob_disc(x, y, radius, colour); }
inline void text(Font font, std::string_view text, int centre, int baseline, Colour colour) {
  knob_text(static_cast<int>(font), text.data(), text.size(), centre, baseline, colour);
}
inline int text_width(Font font, std::string_view line) { return knob_text_width(static_cast<int>(font), line.data(), line.size()); }
inline int font_ascent(Font font) { return knob_font_ascent(static_cast<int>(font)); }  // From the baseline to the line's top.
inline int font_line(Font font) { return knob_font_line(static_cast<int>(font)); }      // From one baseline to the next.
// A block of pixels, each two bytes of RGB565 with the low byte first, row by row.
inline void pixels(int left, int top, int width, int height, const uint16_t *data) {
  knob_pixels(left, top, width, height, data, static_cast<uint32_t>(width) * height * 2);
}

// Where the engine puts a phone's message before it calls said().
inline std::string inbox;
inline std::string_view message(int size) { return std::string_view(inbox).substr(0, size); }

// Builds the JSON a seat is told. Json().open('{').key("phase").value("lobby").close('}').text
struct Json {
  std::string text;

  Json &open(char bracket) {
    separate();
    text += bracket;
    comma_ = false;
    return *this;
  }
  Json &close(char bracket) {
    text += bracket;
    comma_ = true;
    return *this;
  }
  Json &key(std::string_view name) {
    value(name);
    text += ':';
    comma_ = false;
    return *this;
  }
  Json &value(std::string_view words) {
    separate();
    text += '"';
    for (const char character : words) {
      if (character == '"' || character == '\\') {
        text += '\\';
        text += character;
      } else if (static_cast<unsigned char>(character) < 0x20) {
        static constexpr char hex[] = "0123456789abcdef";
        text += "\\u00";
        text += hex[character >> 4];
        text += hex[character & 15];
      } else {
        text += character;
      }
    }
    text += '"';
    comma_ = true;
    return *this;
  }
  Json &value(const char *words) { return value(std::string_view(words)); }
  Json &value(const std::string &words) { return value(std::string_view(words)); }
  Json &value(int number) {
    separate();
    text += std::to_string(number);
    comma_ = true;
    return *this;
  }
  Json &value(bool flag) {
    separate();
    text += flag ? "true" : "false";
    comma_ = true;
    return *this;
  }

 private:
  void separate() {
    if (comma_) text += ',';
  }
  bool comma_ = false;
};

}  // namespace knob

// The engine asks where a message of this size can go.
KNOB_EXPORT(inbox) inline char *knob_inbox(int size) {
  knob::inbox.resize(size);
  return knob::inbox.data();
}
