// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What a game asks of the engine (game.h's Console), where it takes more than a line:
// go-aheads, passing the knob, the game's time, scores, and what is read and kept.
#include "../engine.h"

namespace engine {

void Engine::wake_at(uint64_t time) {
  game_wake_ = time;
  arm();
}

void Engine::go_ahead(std::string_view what, bool everyone, bool back) {
  // A game arrives over the air, so what it asks the phones to show is checked.
  if (what.size() > 40 || !words::utf8(what)) return board_.log("A go-ahead was not asked for: the knob can't show what it is for");
  // While the knob is saying what a step is, the go-ahead waits with the game (practice.h).
  if (practice_.on()) practice_.what = what, practice_.everyone = everyone, practice_.back = back;
  if (!practice_.coach.empty()) return;
  if (what != table_.awaited_for()) waiting_ = nudged_ = false;
  if (!what.empty()) gated_ = true;
  const bool was = asked();
  table_.go_ahead(what, everyone, back);
  if (asked() != was) stale_ = true;  // The marshal's question comes up at a go-ahead (asked()).
}

void Engine::pass(int seat, std::string_view words) {
  if (seat >= table_.seats()) return board_.log("The knob was not passed: the game named a seat nobody is in");
  passing_ = seat == on ? on : std::max(seat, Table::nobody);
  passing_words_ = words;
  take_at_ = help_from_ = Board::never;
  stale_ = true;
  if (seat >= 0) board_.log("The knob is to go to " + table_.name(seat));
  if (seat == on) board_.log("The knob is to be passed on");
}

void Engine::countdown(uint64_t begins, uint64_t ends, bool ready) {
  if (practice_.on()) {
    if (begins == practice_.begins && ends == practice_.ends && ready == practice_.ready) return;
    practice_.begins = begins, practice_.ends = ends, practice_.ready = ready;
    return time_practice();
  }
  count(begins, ends, ready);
}

// The game's time, on the board's clock.
void Engine::count(uint64_t begins, uint64_t ends, bool ready) {
  if (!countdown_.set(begins, ends, ready, board_.now())) return;
  pulse_at_ = felt_ ? countdown_.next_pulse(board_.now()) : Board::never;
  tick(), frame();
}

void Engine::clock_felt(bool felt) {
  felt_ = felt;
  pulse_at_ = felt_ ? countdown_.next_pulse(board_.now()) : Board::never;
  arm();
}

// The time running down is felt on the knob, faster towards its end, which is a tap
// (Countdown::next_pulse()).
void Engine::pulse() {
  board_.click(pulse_at_ >= countdown_.ends() ? Click::tap : Click::tick);
  pulse_at_ = felt_ ? countdown_.next_pulse(board_.now()) : Board::never;
  arm();
}

// Every page is told the game's time, and the next second of it is waited for. Each second
// of a Get Ready is felt, and so is its "Go".
void Engine::tick() {
  const uint64_t now = board_.now();
  table_.everyone(countdown_.json(now));
  tick_at_ = countdown_.next(now);
  // The seconds grow in the hand, from a tick to a tap, and "Go" is a buzz.
  if (const int count = countdown_.count(now)) board_.click(count > 3 ? Click::tick : count > 1 ? Click::firm : Click::tap), went_ = false;
  else if (countdown_.go(now) && !std::exchange(went_, true)) {
    board_.click(Click::buzz);
    if (const int shown = film_.take_shown()) board_.log("The countdown's film showed " + std::to_string(shown) + " frames");
  }
  arm();
}

// The Get Ready's wheel is drawn as it turns (ready.h), and the game's screen after its "Go".
void Engine::frame() {
  const uint64_t next = countdown_.next_frame(board_.now(), film_.have(board_, card_));
  if (frame_at_ != Board::never || next != Board::never) stale_ = true;
  frame_at_ = next;
  arm();
}

void Engine::score(int who, std::string_view name, int points) {
  // A game arrives over the air, so what it reports is checked. A name that isn't UTF-8
  // would close every phone's connection when it was told to them.
  const bool seat = who >= 0 && who < table_.seats();
  const bool made_up = who == Scores::spare && !name.empty() && words::utf8(name) && words::letters(name) <= Table::longest_name;
  if (!seat && who != Scores::knob && !made_up) return board_.log("A score was left off the leaderboard: it was for nobody the knob knows");
  scores_.score(who, seat ? table_.name(who) : who == Scores::knob ? table_.knob_name() : std::string(name), points);
}

void Engine::score_pair(int one, int other, int points) {
  const int seats = table_.seats();
  if (one < 0 || other < 0 || one >= seats || other >= seats || one == other) return board_.log("A pair's score was left off the leaderboard: they are not two seats");
  scores_.score_pair(one, table_.name(one), other, table_.name(other), points);
}

void Engine::scored(bool final) {
  final = final && !practice_.on();  // A practice gives no medals and is not kept.
  scores_.scored(final);
  if (!final) return;
  board_.log(playing_.title + " is over, and its medals are given");
  record();
}

bool Engine::read(std::string_view name, uint64_t offset, size_t size, std::vector<uint8_t> &into) {
  into.clear();
  const Pack::File *file = loaded_ ? pack_.find(name) : nullptr;
  // The help films are the console's, for every game to play (owner, 2026-12-22): a game
  // that hasn't one of that name in its own pack is given console.pack's.
  const bool ours = !file && loaded_ && name.substr(0, 5) == "help-";
  if (ours) {
    if (!std::exchange(own_looked_, true)) card_.open(Card::own_pages, own_);
    file = own_.find(name);
  }
  if (!file || offset > file->size) return false;
  return board_.read(ours ? Card::own_pages : Card::pack_path(playing_.name), file->offset + offset, std::min<uint64_t>(size, file->size - offset), into);
}

bool Engine::save(std::string_view name, std::string_view bytes) {
  // A practice keeps nothing, so that a deck doesn't move on for it.
  return loaded_ && plain(name) && bytes.size() <= most_kept && (practice_.on() || board_.write(kept_path(name), bytes));
}

bool Engine::load(std::string_view name, uint64_t offset, size_t size, std::vector<uint8_t> &into) {
  into.clear();
  return loaded_ && plain(name) && board_.read(kept_path(name), offset, size, into);
}

void Engine::quit(std::string_view fault) {
  stirred_ = true;
  leaving_ = true;
  fault_ = fault;
}

std::vector<std::string> Engine::away() {
  std::vector<std::string> names;
  for (int seat = 0; seat < table_.seats(); ++seat)
    if (table_.away(seat)) names.push_back(table_.name(seat));
  return names;
}
}  // namespace engine
