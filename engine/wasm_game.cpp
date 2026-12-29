// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The contract with a game from the card. Everything a module may ask for is in the two tables
// near the end, `console` and `wasi`, and everything it may be told is in WasmGame's calls.
// games/sdk/knob.h declares the same things for a module to be written against: change one
// and the other must change with it.
#include "wasm_game.h"

#include <cstring>
#include "film.h"
#include "font.h"
#include "runtime_memory.h"
#include "answers.h"
#include "wheel.h"
#include "wasm_export.h"

namespace engine {
namespace {

// The module's own stack, and the most memory it may grow to, in pages of 64 KB. A game that
// asks for more is refused it and carries on, or fails, as it chooses.
constexpr uint32_t stack_bytes = 32 * 1024;
constexpr uint32_t most_pages = 64;

// The fonts a module names by number, in this order.
// A number is a font for good: packs on people's cards name them. New ones go on the end.
const Font *const fonts[] = {&title_font, &body_font,    &small_font, &large_font,  &plain_font,
                             &fine_font,  &reading_font, &note_font,  &banner_font, &giant_font,
                             &poster_font, &heading_font};

class WasmGame : public Game {
 public:
  explicit WasmGame(std::vector<uint8_t> bytes) : bytes_(std::move(bytes)) {}

  ~WasmGame() override {
    if (env_) wasm_runtime_destroy_exec_env(env_);
    if (instance_) wasm_runtime_deinstantiate(instance_);
    if (module_) wasm_runtime_unload(module_);
  }

  bool load(std::string &why) {
    char error[160] = "";
    // WAMR keeps pointers into the bytes, so they live as long as the module.
    module_ = wasm_runtime_load(bytes_.data(), static_cast<uint32_t>(bytes_.size()), error, sizeof error);
    if (module_) {
      InstantiationArgs args{};
      args.default_stack_size = stack_bytes;
      args.max_memory_pages = most_pages;
      instance_ = wasm_runtime_instantiate_ex(module_, &args, error, sizeof error);
    }
    if (instance_) env_ = wasm_runtime_create_exec_env(instance_, stack_bytes);
    if (!env_) {
      why = error[0] ? error : "there was no memory to run it";
      return false;
    }
    wasm_runtime_set_custom_data(instance_, this);

    if (!find("start") || !find("draw")) {
      why = "it has no start or no draw";
      return false;
    }
    return true;
  }

  // Game. A call the module doesn't export is one it doesn't want.
  void start(Console &console) override {
    console_ = &console;
    // What a module built as a library has for setting itself up: its C++ constructors.
    call("_initialize");
    call("start");
  }
  void turned(int detents) override { call("turned", {static_cast<uint32_t>(detents)}); }
  void touched(const Touch &touch) override {
    call("touched", {static_cast<uint32_t>(touch.gesture), static_cast<uint32_t>(touch.down.x), static_cast<uint32_t>(touch.down.y),
                     static_cast<uint32_t>(touch.up.x), static_cast<uint32_t>(touch.up.y)});
  }
  bool seated(int seat) override {
    uint32_t answer = 1;
    return !call("seated", {static_cast<uint32_t>(seat)}, &answer) || answer != 0;
  }
  void said(int seat, std::string_view message) override {
    // The message is put where the module says it has room for it.
    uint32_t address = 0;
    const uint32_t size = static_cast<uint32_t>(message.size());
    if (!call("inbox", {size}, &address) || failed_) return;
    if (!wasm_runtime_validate_app_addr(instance_, address, size)) return fail("its inbox is not in its memory");
    std::memcpy(wasm_runtime_addr_app_to_native(instance_, address), message.data(), size);
    call("said", {static_cast<uint32_t>(seat), size});
  }
  void woke() override { call("woke"); }
  bool pad(int seat, const Pad &now) override {
    uint32_t used = 0;
    const auto as = [](int value) { return static_cast<uint32_t>(value); };
    return call("pad", {as(seat), now.connected ? now.buttons : 0u, now.hat, as(now.lx), as(now.ly), as(now.rx), as(now.ry), now.lt, now.rt}, &used) &&
           used != 0;
  }
  void passed(int seat) override { call("passed", {static_cast<uint32_t>(seat)}); }
  void go() override { call("go"); }
  bool practises() override { return find("practise") != nullptr; }
  void practise() override { practising_ = true, call("practise"), practising_ = false; }
  bool undoable() override {
    uint32_t can = 0;
    return call("undoable", {}, &can) && can != 0;
  }
  void undo() override { call("undo"); }
  bool back() override {
    uint32_t went = 0;
    return call("back", {}, &went) && went != 0;
  }
  void draw(Canvas &canvas) override {
    canvas_ = &canvas;
    call("draw");
    canvas_ = nullptr;
  }

  // For the functions a module calls.
  static WasmGame &of(wasm_exec_env_t env) {
    return *static_cast<WasmGame *>(wasm_runtime_get_custom_data(wasm_runtime_get_module_inst(env)));
  }
  Console &console() { return *console_; }
  Canvas *canvas() { return canvas_; }  // Nothing outside draw(), when drawing is ignored.
  Answers &answers() { return answers_; }  // The answers the game has on the screen (answers.h).
  wasm_module_inst_t instance() { return instance_; }

  // A film in the game's pack (film.h), as tools/countdown makes one: how long it is in
  // milliseconds, or 0 if there is none the knob can play. Inside draw(), the frame for
  // `ms` into it becomes the screen. The frames' places are kept for the film last asked for.
  int32_t film(std::string_view name, int64_t ms) {
    const auto read = [&](uint64_t offset, size_t size, std::vector<uint8_t> &into) { return console_->read(name, offset, size, into); };
    if (name != film_name_) {
      film_name_ = name;
      film_starts_ = film::starts(read, most_film_frames, film_bytes_);
      if (film_starts_.empty()) console_->log("The game has no film " + film_name_ + " that the knob can play");
    }
    if (film_starts_.empty()) return 0;

    const size_t frames = film_starts_.size() - 1, index = ms < 0 ? frames : static_cast<size_t>(ms) * ReadyFilm::fps / 1000;
    if (canvas_ && index < frames) {
      const size_t size = film_starts_[index + 1] - film_starts_[index];
      Frame &frame = canvas_->frame();
      const bool have = read(film_starts_[index], size, film_bytes_) && film_bytes_.size() == size;
      const uint8_t *from = film_bytes_.data();
      if (!have || !film::unpack(from, from + size, frame.data(), static_cast<int>(frame.size()))) {
        console_->log("Frame " + std::to_string(index) + " of the film " + film_name_ + " can't be shown");
        film_starts_.clear();
        return 0;
      }
    }
    return static_cast<int32_t>(frames * 1000 / ReadyFilm::fps);
  }

 private:
  wasm_function_inst_t find(const char *name) { return wasm_runtime_lookup_function(instance_, name); }

  // Calls one of the module's functions. False if it has none of that name.
  bool call(const char *name, std::initializer_list<uint32_t> arguments = {}, uint32_t *answer = nullptr) {
    const wasm_function_inst_t function = find(name);
    if (!function) return false;
    if (failed_) return true;
    // Nothing reaches a game that hasn't started, which one waiting for the practice round's
    // question to be answered hasn't: it has no console to call yet.
    if (!console_ && !practising_) return true;

    uint32_t values[10] = {};  // The answer comes back in the first.
    std::copy(arguments.begin(), arguments.end(), values);
    if (!wasm_runtime_call_wasm(env_, function, static_cast<uint32_t>(arguments.size()), values)) {
      const char *exception = wasm_runtime_get_exception(instance_);
      fail(std::string(name) + "() stopped: " + (exception ? exception : "no reason given"));
    } else if (answer) {
      *answer = values[0];
    }
    return true;
  }

  // The module is not called again, and the navigator takes over and says why.
  void fail(const std::string &why) {
    failed_ = true;
    console_->fault("The game failed: " + why);
    console_->quit(why);
  }

  std::vector<uint8_t> bytes_;
  wasm_module_t module_ = nullptr;
  wasm_module_inst_t instance_ = nullptr;
  wasm_exec_env_t env_ = nullptr;
  Console *console_ = nullptr;
  bool practising_ = false;  // Inside practise(), the one call that comes before start().
  Canvas *canvas_ = nullptr;
  Answers answers_;
  bool failed_ = false;

  static constexpr size_t most_film_frames = ReadyFilm::fps * 30;
  std::string film_name_;               // The film last asked for,
  std::vector<uint32_t> film_starts_;   // where each of its frames begins, empty if it can't be played,
  std::vector<uint8_t> film_bytes_;     // and the frame last read, kept so that each needs no new memory.
};

std::string_view text(const char *start, uint32_t size) { return std::string_view(start, size); }

// The Console, as a module calls it. A pointer comes with its length, and WAMR has checked
// that the whole of it lies in the module's memory before any of these is called.
void redraw(wasm_exec_env_t env) { WasmGame::of(env).console().redraw(); }
void click(wasm_exec_env_t env, int32_t click) {
  // Any of the board's clicks. A number that isn't one, from a newer game, is a tick.
  WasmGame::of(env).console().click(click >= 0 && click <= static_cast<int32_t>(Click::buzz) ? static_cast<Click>(click) : Click::tick);
}
void log(wasm_exec_env_t env, const char *sentence, uint32_t size) { WasmGame::of(env).console().log(text(sentence, size)); }
int64_t now(wasm_exec_env_t env) { return static_cast<int64_t>(WasmGame::of(env).console().now()); }
// A negative time is Board::never, which cancels the wake.
void wake_at(wasm_exec_env_t env, int64_t time) { WasmGame::of(env).console().wake_at(time < 0 ? Board::never : time); }
void countdown(wasm_exec_env_t env, int64_t begins, int64_t ends) {
  WasmGame::of(env).console().countdown(begins < 0 ? 0 : begins, ends < 0 ? 0 : ends, false);
}
void clock_felt(wasm_exec_env_t env, int32_t felt) { WasmGame::of(env).console().clock_felt(felt != 0); }
void get_ready(wasm_exec_env_t env, int64_t begins, int64_t ends) {
  WasmGame::of(env).console().countdown(begins < 0 ? 0 : begins, ends < 0 ? 0 : ends, true);
}
void pause(wasm_exec_env_t env) { WasmGame::of(env).console().pause(); }
int32_t paused(wasm_exec_env_t env) { return WasmGame::of(env).console().paused(); }
int32_t random(wasm_exec_env_t env) { return static_cast<int32_t>(WasmGame::of(env).console().random()); }
int32_t seats(wasm_exec_env_t env) { return WasmGame::of(env).console().seats(); }
// Copies as much of the name as there is room for, and says how long the whole name is.
int32_t seat_name(wasm_exec_env_t env, int32_t seat, char *into, uint32_t room) {
  const std::string name = WasmGame::of(env).console().seat_name(seat);
  std::memcpy(into, name.data(), std::min<size_t>(name.size(), room));
  return static_cast<int32_t>(name.size());
}
void tell(wasm_exec_env_t env, int32_t seat, const char *state, uint32_t size) {
  WasmGame::of(env).console().tell(seat, text(state, size));
}
void nudge(wasm_exec_env_t env, int32_t seat) { WasmGame::of(env).console().nudge(seat); }
// As seat_name(), for whoever holds the knob.
int32_t holder_name(wasm_exec_env_t env, char *into, uint32_t room) {
  const std::string name = WasmGame::of(env).console().knob_name();
  std::memcpy(into, name.data(), std::min<size_t>(name.size(), room));
  return static_cast<int32_t>(name.size());
}
void score(wasm_exec_env_t env, int32_t who, const char *name, uint32_t size, int32_t points) {
  WasmGame::of(env).console().score(who, text(name, size), points);
}
void scored(wasm_exec_env_t env, int32_t final) { WasmGame::of(env).console().scored(final != 0); }
int32_t seat_age(wasm_exec_env_t env, int32_t seat) { return WasmGame::of(env).console().seat_age(seat); }
int32_t seat_present(wasm_exec_env_t env, int32_t seat) { return WasmGame::of(env).console().seat_present(seat); }
void pass(wasm_exec_env_t env, int32_t seat) { WasmGame::of(env).console().pass(seat); }
void pass_saying(wasm_exec_env_t env, int32_t seat, const char *words, uint32_t size) { WasmGame::of(env).console().pass(seat, text(words, size)); }
int32_t marshal(wasm_exec_env_t env) { return WasmGame::of(env).console().marshal(); }
void go_ahead(wasm_exec_env_t env, const char *what, uint32_t size, int32_t everyone, int32_t back) {
  WasmGame::of(env).console().go_ahead(text(what, size), everyone != 0, back != 0);
}
void score_pair(wasm_exec_env_t env, int32_t one, int32_t other, int32_t points) {
  WasmGame::of(env).console().score_pair(one, other, points);
}
// Reads part of a file in the game's pack. How many bytes were read, or -1 if it can't be.
int32_t read(wasm_exec_env_t env, const char *name, uint32_t name_size, int64_t offset, uint8_t *into, uint32_t room) {
  std::vector<uint8_t> bytes;
  if (offset < 0 || !WasmGame::of(env).console().read(text(name, name_size), offset, room, bytes)) return -1;
  std::memcpy(into, bytes.data(), bytes.size());
  return static_cast<int32_t>(bytes.size());
}
int32_t film(wasm_exec_env_t env, const char *name, uint32_t size, int64_t ms) { return WasmGame::of(env).film(text(name, size), ms); }
void quit(wasm_exec_env_t env) { WasmGame::of(env).console().quit(""); }
// Keeps a file for the game on the card, and reads one back as read() reads from the pack.
int32_t save(wasm_exec_env_t env, const char *name, uint32_t name_size, const char *bytes, uint32_t size) {
  return WasmGame::of(env).console().save(text(name, name_size), text(bytes, size));
}
int32_t load(wasm_exec_env_t env, const char *name, uint32_t name_size, int64_t offset, uint8_t *into, uint32_t room) {
  std::vector<uint8_t> bytes;
  if (offset < 0 || !WasmGame::of(env).console().load(text(name, name_size), offset, room, bytes)) return -1;
  std::memcpy(into, bytes.data(), bytes.size());
  return static_cast<int32_t>(bytes.size());
}
void coach(wasm_exec_env_t env, const char *words, uint32_t size, const char *film, uint32_t film_size) {
  WasmGame::of(env).console().coach(text(words, size), text(film, film_size));
}
void practised(wasm_exec_env_t env) { WasmGame::of(env).console().practised(); }

// The Canvas, as a module calls it. Only inside draw().
void fill(wasm_exec_env_t env, int32_t colour) {
  if (Canvas *canvas = WasmGame::of(env).canvas()) canvas->fill(static_cast<Colour>(colour));
}
void rect(wasm_exec_env_t env, int32_t left, int32_t top, int32_t width, int32_t height, int32_t colour) {
  if (Canvas *canvas = WasmGame::of(env).canvas()) canvas->rect(left, top, width, height, static_cast<Colour>(colour));
}
void disc(wasm_exec_env_t env, int32_t x, int32_t y, int32_t radius, int32_t colour) {
  if (Canvas *canvas = WasmGame::of(env).canvas()) canvas->disc({x, y}, radius, static_cast<Colour>(colour));
}
const Font &font(int32_t number) {
  constexpr int32_t count = sizeof fonts / sizeof *fonts;
  return *fonts[number >= 0 && number < count ? number : 2];
}
void draw_text(wasm_exec_env_t env, int32_t number, const char *words, uint32_t size, int32_t centre, int32_t baseline, int32_t colour) {
  if (Canvas *canvas = WasmGame::of(env).canvas()) canvas->text(font(number), text(words, size), centre, baseline, static_cast<Colour>(colour));
}
// A chip, and a list to choose from as a wheel of them, drawn here so that they are the same
// in every game and in the engine's own menu (wheel.h). A wheel's options come a line each.
// Their numbers come as one block, because a call with more than eight arguments is passed
// differently on a Mac from what WAMR does, and the last of them arrived as each other's.
template <size_t count>
bool numbers(const int32_t *from, uint32_t size, int32_t (&into)[count]) {
  if (size != sizeof into) return false;
  std::memcpy(into, from, size);
  return true;
}
// Options that come a line each.
std::vector<std::string> lines(std::string_view left) {
  std::vector<std::string> each;
  for (; !left.empty(); left.remove_prefix(std::min(left.find('\n'), left.size() - 1) + 1)) each.emplace_back(left.substr(0, left.find('\n')));
  return each;
}
void chip(wasm_exec_env_t env, const char *words, uint32_t size, const int32_t *numbered, uint32_t numbered_size) {
  int32_t with[9];  // centre, row, half, room, wide, colour, ink, outline, ground.
  Canvas *canvas = WasmGame::of(env).canvas();
  if (!canvas || !numbers(numbered, numbered_size, with)) return;
  Chip{with[0], with[1], with[2], with[3], with[4], static_cast<Colour>(with[5]), static_cast<Colour>(with[6]), with[7] != 0, static_cast<Colour>(with[8])}.draw(*canvas, std::string(text(words, size)));
}
void wheel(wasm_exec_env_t env, const char *options, uint32_t size, const int32_t *numbered, uint32_t numbered_size) {
  int32_t with[8];  // chosen, row, pitch, room, round, ground, colour, ink.
  Canvas *canvas = WasmGame::of(env).canvas();
  if (!canvas || !numbers(numbered, numbered_size, with)) return;
  Wheel{with[1], with[2], with[3], with[4] != 0, static_cast<Colour>(with[5])}.draw(*canvas, lines(text(options, size)), with[0], static_cast<Colour>(with[6]), static_cast<Colour>(with[7]));
}
int32_t wheel_at(wasm_exec_env_t, int32_t y, int32_t count, int32_t chosen, int32_t row, int32_t pitch, int32_t round) {
  return Wheel{row, pitch, 0, round != 0}.at(y, count, chosen);
}
// A few answers on the screen, of which one is given (answers.h). The game says how many as
// they go up, passes on each twist and tap, and is told what it did: nothing, moved the
// highlight, or gave an answer. The hand feels which here, so that it is the same everywhere.
void answers_begin(wasm_exec_env_t env, int32_t count) { WasmGame::of(env).answers() = Answers::of(std::clamp<int>(count, 0, 4)); }
int32_t answers_did(wasm_exec_env_t env, Answers::Did did) {
  WasmGame::of(env).console().click(did == Answers::Did::gave ? Click::tap : did == Answers::Did::moved ? Click::tick : Click::buzz);
  return static_cast<int32_t>(did);
}
int32_t answers_turned(wasm_exec_env_t env, int32_t detents) {
  return answers_did(env, WasmGame::of(env).answers().turned(detents, WasmGame::of(env).console().now()));
}
int32_t answers_tapped(wasm_exec_env_t env, int32_t y, int32_t row, int32_t pitch) {
  return answers_did(env, WasmGame::of(env).answers().tapped(Wheel{row, pitch}, y, WasmGame::of(env).console().now()));
}
int32_t answers_given(wasm_exec_env_t env) { return WasmGame::of(env).answers().given; }
int32_t answers_unsettled(wasm_exec_env_t env) { return WasmGame::of(env).answers().unsettled(WasmGame::of(env).console().now()); }
void answers_draw(wasm_exec_env_t env, const char *options, uint32_t size, const int32_t *numbered, uint32_t numbered_size) {
  int32_t with[6];  // row, pitch, room, ground, colour, ink.
  Canvas *canvas = WasmGame::of(env).canvas();
  if (!canvas || !numbers(numbered, numbered_size, with)) return;
  WasmGame::of(env).answers().draw(*canvas, Wheel{with[0], with[1], with[2], false, static_cast<Colour>(with[3])}, lines(text(options, size)), static_cast<Colour>(with[4]), static_cast<Colour>(with[5]), WasmGame::of(env).console().now());
}
int32_t text_width(wasm_exec_env_t, int32_t number, const char *words, uint32_t size) {
  return Canvas::width(font(number), text(words, size));
}
int32_t font_ascent(wasm_exec_env_t, int32_t number) { return font(number).ascent; }
int32_t font_line(wasm_exec_env_t, int32_t number) { return font(number).line(); }
// A block of pixels, RGB565, row by row. Ignored unless all of it was handed over.
void pixels(wasm_exec_env_t env, int32_t left, int32_t top, int32_t width, int32_t height, const uint8_t *data, uint32_t size) {
  Canvas *canvas = WasmGame::of(env).canvas();
  if (!canvas || width <= 0 || height <= 0 || static_cast<uint64_t>(width) * height * 2 > size) return;
  canvas->pixels(left, top, width, height, data);
}
// The game's leaderboard (scores.h), in the rows from `top` to `bottom`.
void draw_leaderboard(wasm_exec_env_t env, int32_t top, int32_t bottom, int32_t colour, int32_t leader) {
  WasmGame &game = WasmGame::of(env);
  if (Canvas *canvas = game.canvas()) leaderboard::draw_board(*canvas, game.console().scores(), top, bottom, static_cast<Colour>(colour), static_cast<Colour>(leader));
}

// What the C library in a module asks of an operating system. There is none: what it writes
// to its standard output goes to the knob's log, and the rest say they can't be done.
constexpr int32_t not_supported = 52;  // WASI's ENOSYS.
int32_t fd_write(wasm_exec_env_t env, int32_t, uint32_t vectors, uint32_t count, uint32_t written_address) {
  WasmGame &game = WasmGame::of(env);
  const wasm_module_inst_t instance = game.instance();
  if (!wasm_runtime_validate_app_addr(instance, vectors, static_cast<uint64_t>(count) * 8) ||
      !wasm_runtime_validate_app_addr(instance, written_address, 4))
    return not_supported;

  std::string said;
  const uint32_t *vector = static_cast<const uint32_t *>(wasm_runtime_addr_app_to_native(instance, vectors));
  for (uint32_t index = 0; index < count; ++index) {
    const uint32_t address = vector[2 * index], size = vector[2 * index + 1];
    if (!wasm_runtime_validate_app_addr(instance, address, size)) return not_supported;
    said.append(static_cast<const char *>(wasm_runtime_addr_app_to_native(instance, address)), size);
  }
  const uint32_t total = static_cast<uint32_t>(said.size());
  std::memcpy(wasm_runtime_addr_app_to_native(instance, written_address), &total, 4);
  while (!said.empty() && said.back() == '\n') said.pop_back();
  if (!said.empty()) game.console().log("The game printed: " + said);
  return 0;
}
int32_t fd_close(wasm_exec_env_t, int32_t) { return not_supported; }
int32_t fd_seek(wasm_exec_env_t, int32_t, int64_t, int32_t, int32_t) { return not_supported; }
int32_t poll_oneoff(wasm_exec_env_t, int32_t, int32_t, int32_t, int32_t) { return not_supported; }
int32_t fd_fdstat_get(wasm_exec_env_t, int32_t, int32_t) { return not_supported; }

// Each function's name, and its arguments and answer as WAMR writes them: i and I are 32 and
// 64 bit numbers, and *~ is a pointer into the module's memory with its length.
#define NATIVE(name, function, signature) {name, reinterpret_cast<void *>(function), signature, nullptr}
NativeSymbol console[] = {
    NATIVE("redraw", redraw, "()"),
    NATIVE("click", click, "(i)"),
    NATIVE("log", log, "(*~)"),
    NATIVE("now", now, "()I"),
    NATIVE("wake_at", wake_at, "(I)"),
    NATIVE("random", random, "()i"),
    NATIVE("seats", seats, "()i"),
    NATIVE("seat_name", seat_name, "(i*~)i"),
    NATIVE("tell", tell, "(i*~)"),
    NATIVE("nudge", nudge, "(i)"),
    NATIVE("read", read, "(*~I*~)i"),
    NATIVE("quit", quit, "()"),
    NATIVE("fill", fill, "(i)"),
    NATIVE("rect", rect, "(iiiii)"),
    NATIVE("disc", disc, "(iiii)"),
    NATIVE("text", draw_text, "(i*~iii)"),
    NATIVE("chip", chip, "(*~*~)"),
    NATIVE("wheel", wheel, "(*~*~)"),
    NATIVE("wheel_at", wheel_at, "(iiiiii)i"),
    NATIVE("answers_begin", answers_begin, "(i)"),
    NATIVE("answers_turned", answers_turned, "(i)i"),
    NATIVE("answers_tapped", answers_tapped, "(iii)i"),
    NATIVE("answers_given", answers_given, "()i"),
    NATIVE("answers_unsettled", answers_unsettled, "()i"),
    NATIVE("answers_draw", answers_draw, "(*~*~)"),
    NATIVE("text_width", text_width, "(i*~)i"),
    NATIVE("font_ascent", font_ascent, "(i)i"),
    NATIVE("font_line", font_line, "(i)i"),
    NATIVE("pixels", pixels, "(iiii*~)"),
    // Engine 0.3.0.
    NATIVE("holder_name", holder_name, "(*~)i"),
    NATIVE("score", score, "(i*~i)"),
    NATIVE("scored", scored, "(i)"),
    NATIVE("leaderboard", draw_leaderboard, "(iiii)"),
    // Engine 0.4.0.
    NATIVE("save", save, "(*~*~)i"),
    NATIVE("load", load, "(*~I*~)i"),
    // Engine 0.6.0.
    NATIVE("seat_age", seat_age, "(i)i"),
    NATIVE("seat_present", seat_present, "(i)i"),
    NATIVE("pass", pass, "(i)"),
    NATIVE("pass_saying", pass_saying, "(i*~)"),
    NATIVE("score_pair", score_pair, "(iii)"),
    // Engine 0.7.0.
    NATIVE("marshal", marshal, "()i"),
    // Engine 0.8.0.
    NATIVE("go_ahead", go_ahead, "(*~ii)"),
    // Engine 0.12.0.
    NATIVE("countdown", countdown, "(II)"),
    // Engine 0.15.0.
    NATIVE("pause", pause, "()"),
    NATIVE("paused", paused, "()i"),
    // Engine 0.17.0.
    NATIVE("get_ready", get_ready, "(II)"),
    // Engine 2026.12.1.
    NATIVE("clock_felt", clock_felt, "(i)"),
    // Engine 2026.12.7.
    NATIVE("film", film, "(*~I)i"),
    // Engine 2026.12.9. A game calls these only once it has been told practise(), which an
    // older engine never says, so a pack that has them still plays on one.
    NATIVE("coach", coach, "(*~*~)"),
    NATIVE("practised", practised, "()"),
};
NativeSymbol wasi[] = {
    NATIVE("fd_write", fd_write, "(iiii)i"),
    NATIVE("fd_close", fd_close, "(i)i"),
    NATIVE("fd_seek", fd_seek, "(iIii)i"),
    NATIVE("poll_oneoff", poll_oneoff, "(iiii)i"),
    NATIVE("fd_fdstat_get", fd_fdstat_get, "(ii)i"),
};
#undef NATIVE

// Starts WAMR, once, for as long as the program runs. False if it couldn't be.
bool runtime() {
  static const bool started = [] {
    RuntimeInitArgs args{};
    // The C library's memory, asked for by our own three and not by WAMR's, whose way of
    // growing a block on the knob is wrong (runtime_memory.h).
    args.mem_alloc_type = Alloc_With_Allocator;
    args.mem_alloc_option.allocator.malloc_func = reinterpret_cast<void *>(static_cast<void *(*)(unsigned)>(runtime_memory::take));
    args.mem_alloc_option.allocator.realloc_func = reinterpret_cast<void *>(static_cast<void *(*)(void *, unsigned)>(runtime_memory::grow));
    args.mem_alloc_option.allocator.free_func = reinterpret_cast<void *>(static_cast<void (*)(void *)>(runtime_memory::give));
    return wasm_runtime_full_init(&args) && wasm_runtime_register_natives("knob", console, sizeof console / sizeof *console) &&
           wasm_runtime_register_natives("wasi_snapshot_preview1", wasi, sizeof wasi / sizeof *wasi);
  }();
  return started;
}

}  // namespace

std::unique_ptr<Game> load_game(std::vector<uint8_t> module, std::string &why) {
  if (!runtime()) {
    why = "the WebAssembly runtime didn't start";
    return nullptr;
  }
  auto game = std::make_unique<WasmGame>(std::move(module));
  if (!game->load(why)) return nullptr;
  return game;
}

}  // namespace engine
