// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Colossal Cave on the dial. The adventure itself is runtime/, the original program, which
// is given a command and answers in words. This is what the player sees and touches:
//
//   The room      its painting, the start of what the game said, and one line to act on.
//                 It has two lists, Move and Interact, and a swipe left or right changes
//                 between them. Turning chooses from the list and a tap does it. A tap on the
//                 words reads them all, and a tap on a thing lying in the room chooses it.
//   A thing       what can be done with it: turn, tap. Things carried are chosen from the
//                 inventory, which shows each one's picture.
//   Other actions looking, the magic words learnt so far, the score, typing a command a
//                 letter at a time, and leaving.
//
// A hold reads the words in full from the room, and goes back from anywhere else. A phone at
// the table can type a command too. Every command is kept on the card as it is given
// (journal.h), so leaving, or the knob going off, loses nothing.
#include <cctype>
#include <string>

#include "dial_art.h"
#include "journal.h"
#include "names.h"
#include "text.h"

namespace {

using namespace cave;
using knob::Font;

enum class Menu { resume, replaying, main, movement, thing, inventory, other, keyboard, confirm, finish, transition, read };
struct Move { std::string command, label; int destination; };  // A destination of 0 is not named.
struct Option { std::string label, command; };
constexpr std::string_view type_option = "#type", leave_option = "#leave";  // No command starts with #.
constexpr std::string_view keyboard = "abcdefghijklmnopqrstuvwxyz0123456789 -'";
constexpr Font reading_font = Font::reading, hint_font = Font::fine;
constexpr int description_width = 230, text_inset = 6, line_gap = 2, replay_slice_ms = 100;
constexpr size_t longest_command = 60;
constexpr Panel preview_panel{51, 91, 258, 68, 14, 145};
constexpr Panel reading_panel{52, 74, 256, 183, 16, 163};
constexpr Panel prompt_panel{51, 143, 258, 88, 14, 151};
constexpr Panel controls{38, 266, 284, 84, 15, 141};
constexpr auto background = knob::rgb(19, 25, 24), foreground = knob::rgb(241, 232, 213);
constexpr auto gold = knob::rgb(244, 196, 121), warning = knob::rgb(255, 120, 100);

DialArt art;
CaveState state{};
View view;
Shelf shelf;
Journal journal;
Menu menu = Menu::main, read_from = Menu::main, thing_from = Menu::main;
int choice = 0, read_choice = 0, subject = 0;
size_t replayed = 0;
bool interacting = false, unsaved = false;
std::string text, words, told;
std::vector<std::string> preview_lines, reading_lines;
std::vector<Move> room_moves;
std::vector<Option> others;
std::vector<int> things;                     // What is here to act on, by object.
std::vector<const InventoryArt *> carried;
std::vector<std::string_view> known_words;   // The magic words learnt so far.

void select(Menu next) {
  menu = next;
  choice = 0;
}

void reading() {
  read_from = menu;
  read_choice = choice;
  select(Menu::read);
}

int lines_in(const Panel &panel) {
  return std::max(1, (panel.height - 2 * text_inset + line_gap) / (knob::font_line(reading_font) + line_gap));
}

void draw_lines(const std::vector<std::string> &lines, const Panel &panel, int start) {
  const int end = std::min(int(lines.size()), start + lines_in(panel));
  int baseline = panel.top + text_inset + knob::font_ascent(reading_font);
  for (int i = start; i < end; ++i, baseline += knob::font_line(reading_font) + line_gap) {
    knob::text(reading_font, lines[i], 180, baseline, foreground);
  }
}

std::string_view title_of(int location) {
  const auto found = std::find_if(std::begin(frames), std::end(frames),
                                  [location](const Frame &frame) { return frame.location == location; });
  return found == std::end(frames) ? std::string_view{} : found->title;
}

void suggest_moves() {
  room_moves.clear();
  if (state.opening || state.finished) return;
  if (state.dark) {
    if (state.place[lamp] == -1) room_moves.push_back({"light lamp", "Light the lamp", 0});
    room_moves.push_back({"back", "Try going back", 0});
    return;
  }
  if (state.location == 1) {
    room_moves = {{"in", "Enter the well house", 0}, {"west", "Walk up the hill", 0}, {"south", "Follow the stream", 0}};
    return;
  }
  // The obvious ways out, one for each place they lead to, under the first name that fits.
  for (const auto direction : compass) {
    const std::string command(direction);
    const int destination = cave_open_exit(command.c_str());
    const bool offered = std::any_of(room_moves.begin(), room_moves.end(),
                                     [destination](const Move &move) { return move.destination == destination; });
    if (!destination || offered) continue;
    room_moves.push_back({command, direction == "in" ? "Go inside" : direction == "out" ? "Go outside" : "Go " + command, destination});
  }
}

void learn(std::string_view said) {
  std::string lower(said);
  for (char &ch : lower) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  for (const auto word : magic_words) {
    const bool known = std::find(known_words.begin(), known_words.end(), word) != known_words.end();
    if (!known && lower.find(word) != std::string::npos) known_words.push_back(word);
  }
}

void publish() {
  const auto scene = view.frame ? view.frame->scene : std::string_view{};
  const auto title = view.frame ? view.frame->title : state.dark ? "Darkness" : "Colossal Cave";
  knob::Json packet;
  packet.open('{').key("scene").value(scene)
      .key("title").value(title).key("text").value(text).key("dark").value(bool(state.dark))
      .key("layers").open('[');
  for (const Layer &layer : view.layers) {
    packet.open('{').key("id").value(layer.sprite->id).key("x").value(layer.left).key("y").value(layer.top)
        .key("width").value(layer.width).key("height").value(layer.height)
        .key("clip").value(layer.clip_bottom).close('}');
  }
  packet.close(']').close('}');
  told = packet.text;
  knob::tell(-1, told);
  for (int seat = 0; seat < knob::seats(); ++seat) knob::tell(seat, told);
}

void show_scene(bool transition) {
  view = resolve_view(state, transition, shelf);
  art.scene(view);
  publish();
}

// The words as the dial shows them: wrapped for reading in full, and their start for the room.
void lay_out() {
  reading_lines = wrap(text, reading_font, description_width);
  const Panel &panel = menu == Menu::main ? preview_panel : prompt_panel;
  preview_lines = excerpt(reading_lines, lines_in(panel), reading_font, description_width);
}

// Takes up the game where the last command left it.
void update(std::string_view command = {}) {
  state = cave_state();
  text = cave_output();
  learn(text);
  // "OK" alone says nothing of what was done. Anything longer is the game's to say.
  const size_t from = text.find_first_not_of(" \n"), to = text.find_last_not_of(" \n");
  if (!command.empty() && from != std::string::npos && text.substr(from, to - from + 1) == "OK") {
    text = capitalised(command) + ": done.";
  }

  things.clear();
  carried.clear();
  for (int id = 1; id <= 100; ++id) {
    const auto name = object_name(id);
    const bool held = state.place[id] == -1;
    if (held && (id != cage || state.place[bird] != -1 || state.property[bird] == 0)) {
      if (const auto *asset = inventory_for(state, id)) carried.push_back(asset);
    }
    const bool named = std::any_of(things.begin(), things.end(), [name](int other) { return object_name(other) == name; });
    if (!held && !state.dark && present(state, id) && !name.empty() && !named) things.push_back(id);
  }
  others = {{"Look around", "look"}};
  for (const auto word : known_words) others.push_back({"Say " + std::string(word), std::string(word)});
  others.insert(others.end(), {{"Check the score", "score"}, {"Type a command", std::string(type_option)},
                               {"Leave the cave", std::string(leave_option)}});

  suggest_moves();
  shelf.settle(state);
  const bool transition = state.transition > 0 && !state.dark;
  select(transition ? Menu::transition : state.finished ? Menu::finish : state.confirming ? Menu::confirm : Menu::main);
  lay_out();
  show_scene(transition);
  knob::redraw();
}

// Keeps the adventure on the card. One that has ended is not kept: there is nothing to go back to.
void keep() {
  unsaved = !knob::save("journal", state.finished ? std::string_view{} : std::string_view(journal.text));
  if (unsaved) knob::log("Colossal Cave could not keep the adventure on the card");
}

void submit(std::string_view command) {
  if (command.empty()) return;
  const std::string given(command.substr(0, longest_command));
  journal.add(given);
  learn(given);
  cave_command(given.c_str());
  update(given);
  keep();
}

// Plays the kept commands again, a slice at a time so the knob is never kept waiting long.
void replay() {
  const auto began = knob::now();
  while (replayed < journal.commands.size() && knob::now() - began < replay_slice_ms) {
    learn(journal.commands[replayed]);
    cave_command(journal.commands[replayed++].c_str());
    learn(cave_output());
  }
  if (replayed < journal.commands.size()) {
    knob::wake_at(knob::now());
    knob::redraw();
  } else {
    update();
  }
}

void begin(bool kept) {
  if (!kept) journal.begin(knob::random());
  cave_begin(journal.seed);
  if (journal.commands.empty()) return update();
  replayed = 0;
  select(Menu::replaying);
  replay();
}

void open_thing(int object) {
  thing_from = menu;
  subject = object;
  select(Menu::thing);
}

// Taking it or putting it down, whichever can be done, comes before the other verbs.
std::string_view first_verb() {
  if (state.place[subject] == -1) return drop;
  return state.fixed[subject] == 0 ? take : std::string_view{};
}

std::string thing_command() {
  const auto first = first_verb();
  const auto verb = !first.empty() && choice == 0 ? first : verbs[choice - !first.empty()];
  return std::string(verb) + ' ' + std::string(object_name(subject));
}

bool showing_item() { return menu == Menu::inventory || (menu == Menu::thing && thing_from == Menu::inventory); }

void show_item() {
  if (!carried.empty()) art.inventory(carried[choice]->id);
}

int choices() {
  switch (menu) {
    case Menu::main: return interacting ? things.size() + 2 : room_moves.size() + 1;
    case Menu::movement: return std::size(compass) + 1;
    case Menu::thing: return std::size(verbs) + !first_verb().empty();
    case Menu::read: return std::max(1, int(reading_lines.size()) - lines_in(reading_panel) + 1);
    case Menu::inventory: return std::max(1, int(carried.size()));
    case Menu::other: return others.size();
    case Menu::keyboard: return keyboard.size() + 2;
    case Menu::confirm: case Menu::resume: return 2;
    case Menu::finish: case Menu::transition: case Menu::replaying: return 1;
  }
  return 1;
}

std::string selection() {
  switch (menu) {
    case Menu::main:
      if (interacting) {
        if (choice < int(things.size())) return capitalised(object_name(things[choice]));
        return choice == int(things.size()) ? "Inventory" : "Other actions";
      }
      return choice < int(room_moves.size()) ? room_moves[choice].label : "More directions";
    case Menu::movement: return std::string(choice < int(std::size(compass)) ? compass[choice] : back);
    case Menu::thing: return capitalised(thing_command());
    case Menu::read: return "Back";
    case Menu::inventory: return carried.empty() ? "Nothing carried" : std::string(carried[choice]->label);
    case Menu::other: return others[choice].label;
    case Menu::keyboard:
      if (choice == 0) return "Send";
      if (choice == 1) return "Erase";
      return keyboard[choice - 2] == ' ' ? "Space" : std::string(1, keyboard[choice - 2]);
    case Menu::confirm:
      if (state.opening) return choice == 0 ? "Start exploring" : "Read instructions";
      return choice == 0 ? "No" : "Yes";
    case Menu::resume: return choice == 0 ? "Continue" : "Start a new one";
    case Menu::finish: return "Exit game";
    case Menu::transition: return "Continue";
    case Menu::replaying: return {};
  }
  return {};
}

void accept() {
  switch (menu) {
    case Menu::main:
      if (!interacting) {
        if (choice < int(room_moves.size())) submit(room_moves[choice].command);
        else select(Menu::movement);
      } else if (choice < int(things.size())) {
        open_thing(things[choice]);
      } else if (choice == int(things.size())) {
        select(Menu::inventory);
        show_item();
      } else {
        select(Menu::other);
      }
      break;
    case Menu::movement: submit(selection()); break;
    case Menu::thing: submit(thing_command()); break;
    case Menu::read: menu = read_from; choice = read_choice; break;
    case Menu::inventory:
      if (carried.empty()) select(Menu::main);
      else open_thing(carried[choice]->object);
      break;
    case Menu::other:
      if (others[choice].command == leave_option) knob::quit();
      else if (others[choice].command == type_option) { words.clear(); select(Menu::keyboard); }
      else submit(others[choice].command);
      break;
    case Menu::keyboard:
      if (choice == 0) submit(words);
      else if (choice == 1 && !words.empty()) words.pop_back();
      else if (choice >= 2 && words.size() < 38) words.push_back(keyboard[choice - 2]);
      break;
    case Menu::confirm: {
      const bool read_instructions = state.opening && choice == 1;
      submit(choice == 0 ? "no" : "yes");
      if (read_instructions && menu == Menu::main) reading();
      break;
    }
    case Menu::resume: begin(choice == 0); break;
    case Menu::finish: knob::quit(); break;
    case Menu::transition:
      select(state.finished ? Menu::finish : state.confirming ? Menu::confirm : Menu::main);
      lay_out();
      show_scene(false);
      break;
    case Menu::replaying: break;
  }
}

// The thing lying in the room under a finger, or 0. The topmost first, and a small margin
// helps on the real glass.
int thing_at(int x, int y) {
  for (const int margin : {0, 5}) {
    for (auto layer = view.layers.rbegin(); layer != view.layers.rend(); ++layer) {
      if (object_name(layer->object).empty()) continue;
      if (x >= layer->left - margin && x < layer->left + layer->width + margin &&
          y >= layer->top - margin && y < std::min(layer->clip_bottom, layer->top + layer->height + margin)) {
        return layer->object;
      }
    }
  }
  return 0;
}

void tap(int x, int y) {
  if (menu != Menu::main) return accept();
  if (!preview_lines.empty() && x >= preview_panel.left && x < preview_panel.left + preview_panel.width &&
      y >= preview_panel.top && y < preview_panel.top + preview_panel.height) return reading();
  if (const int object = thing_at(x, y)) return open_thing(object);
  accept();
}

void go_back() {
  if (menu == Menu::read) { menu = read_from; choice = read_choice; }
  else if (menu == Menu::main || menu == Menu::finish || menu == Menu::confirm || menu == Menu::transition) reading();
  else if (menu == Menu::thing && thing_from == Menu::inventory) select(Menu::inventory);
  else if (menu != Menu::resume && menu != Menu::replaying) {
    if (menu == Menu::inventory) art.scene(view);
    select(state.finished ? Menu::finish : state.confirming ? Menu::confirm : Menu::main);
  }
}

// A gold line round the thing that the turn has chosen.
void outline(const Layer &layer) {
  const int top = layer.top - 3, bottom = std::min(layer.clip_bottom, layer.top + layer.height) + 1;
  const int left = layer.left - 3, right = layer.left + layer.width + 1;
  knob::rect(left, top, right - left + 2, 2, gold);
  knob::rect(left, bottom, right - left + 2, 2, gold);
  knob::rect(left, top, 2, bottom - top, gold);
  knob::rect(right, top, 2, bottom - top, gold);
}

void draw_room_controls() {
  knob::text(Font::small, "Move", 124, 285, interacting ? foreground : gold);
  knob::text(Font::small, "Interact", 230, 285, interacting ? gold : foreground);
  knob::rect(interacting ? 196 : 102, 289, interacting ? 68 : 44, 2, gold);
  knob::text(Font::small, selection(), 180, 315, foreground);

  if (interacting && choice < int(things.size())) {
    const auto chosen = std::find_if(view.layers.begin(), view.layers.end(),
                                     [](const Layer &layer) { return layer.object == things[choice]; });
    if (chosen != view.layers.end()) outline(*chosen);
  }
  const bool named = !interacting && choice < int(room_moves.size()) && cave_seen(room_moves[choice].destination);
  if (unsaved) knob::text(hint_font, "Not saved: the card failed", 180, 337, warning);
  else if (named) knob::text(hint_font, "to " + std::string(title_of(room_moves[choice].destination)), 180, 337, foreground);
  else knob::text(hint_font, interacting ? "Swipe for Move" : "Swipe for Interact", 180, 337, foreground);
}

}  // namespace

KNOB_EXPORT(start) void start() {
  std::string kept;
  char part[4096];
  for (int got; (got = knob::load("journal", kept.size(), part, sizeof part)) > 0;) kept.append(part, got);
  if (!journal.read(kept) || journal.commands.empty()) return begin(false);

  // The picture is the road the adventure starts from, with the choice to go on or start again.
  state = cave_state();
  text = "An adventure is kept here.\n\nTurns taken: " + std::to_string(journal.commands.size()) + '.';
  select(Menu::resume);
  lay_out();
  show_scene(false);
  knob::redraw();
}

KNOB_EXPORT(woke) void woke() {
  if (menu == Menu::replaying) replay();
}

KNOB_EXPORT(turned) void turned(int detents) {
  if (menu == Menu::replaying) return;
  const int count = choices();
  if (menu == Menu::read) choice = std::clamp(choice + detents, 0, count - 1);
  else choice = (choice + detents % count + count) % count;
  if (menu == Menu::inventory) show_item();
  knob::click(knob::Click::tick);
  knob::redraw();
}

KNOB_EXPORT(touched) void touched(int gesture, int x, int y, int, int) {
  const auto did = static_cast<knob::Gesture>(gesture);
  const bool sideways = did == knob::Gesture::east || did == knob::Gesture::west;
  if (menu == Menu::replaying) return;
  if (did == knob::Gesture::hold) go_back();
  else if (did == knob::Gesture::tap) tap(x, y);
  else if (menu == Menu::main && sideways) { interacting = !interacting; choice = 0; }
  // A swipe up or down reads on by a page, less a line to keep the place.
  else if (menu == Menu::read && did == knob::Gesture::north) return turned(lines_in(reading_panel) - 1);
  else if (menu == Menu::read && did == knob::Gesture::south) return turned(1 - lines_in(reading_panel));
  else return;
  knob::redraw();
}

// Anyone may sit down while the adventure is on: they see what the room sees, and can type.
KNOB_EXPORT(seated) int seated(int seat) {
  knob::tell(seat, told);
  return 1;
}

// A command typed on a phone. Only what the game's own reader takes is let through.
KNOB_EXPORT(said) void said(int, int size) {
  if (menu == Menu::resume || menu == Menu::replaying || menu == Menu::finish) return;
  std::string command;
  for (const char ch : knob::message(size)) {
    const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (keyboard.find(lower) != std::string_view::npos && command.size() < longest_command) command.push_back(lower);
  }
  submit(command.substr(0, command.find_last_not_of(' ') + 1));
}

KNOB_EXPORT(draw) void draw() {
  knob::fill(background);
  if (menu == Menu::replaying) {
    knob::text(Font::small, "Returning to the cave", 180, 172, foreground);
    knob::text(hint_font, std::to_string(replayed) + " of " + std::to_string(journal.commands.size()) + " turns", 180, 200, foreground);
    return;
  }

  // The picture, with a darker panel under each block of words.
  if (menu == Menu::read) {
    art.draw({reading_panel, controls});
    draw_lines(reading_lines, reading_panel, choice);
  } else if (showing_item()) {
    if (!carried.empty()) art.draw({});
    knob::text(Font::body, "Inventory", 180, 80, foreground);
  } else {
    auto title = view.frame ? view.frame->title : state.dark ? "Darkness" : "Colossal Cave";
    if (knob::text_width(Font::small, title) > 240) title = view.frame ? "Colossal Cave" : title;
    const int title_width = knob::text_width(Font::small, title) + 30;
    const Panel heading{(360 - title_width) / 2, 50, title_width, 34, 12, 119};
    const bool prompt = menu == Menu::confirm || menu == Menu::finish || menu == Menu::resume;
    if (preview_lines.empty()) art.draw({heading, controls});
    else if (prompt) art.draw({heading, prompt_panel, controls});
    else if (menu == Menu::main) art.draw({heading, preview_panel, controls});
    else if (menu == Menu::keyboard) art.draw({heading, {53, 183, 254, 42, 13, 145}, controls});
    else art.draw({heading, controls});
    knob::text(Font::small, title, 180, 74, foreground);
    if (prompt) draw_lines(preview_lines, prompt_panel, 0);
    if (menu == Menu::main) draw_lines(preview_lines, preview_panel, 0);
    if (menu == Menu::keyboard) {
      const auto input = std::string_view(words).substr(words.size() > 22 ? words.size() - 22 : 0);
      knob::text(Font::small, input, 180, 211, foreground);
    }
  }

  // The line to act on, and how.
  if (menu == Menu::main) return draw_room_controls();
  knob::text(Font::small, selection(), 180, 289, gold);
  if (menu == Menu::read) {
    knob::text(hint_font, choices() > 1 ? "Turn or swipe to read on. Tap to return." : "Tap to return", 180, 316, foreground);
  } else if (menu == Menu::finish || menu == Menu::transition) {
    knob::text(Font::small, "Tap to go on", 180, 316, foreground);
  } else {
    knob::text(Font::small, menu == Menu::confirm || menu == Menu::resume ? "Turn to choose, tap to go" : "Turn, then tap to select", 180, 316, foreground);
    if (menu != Menu::resume) knob::text(hint_font, menu == Menu::confirm ? "Hold to read" : "Hold to go back", 180, 338, foreground);
  }
}
