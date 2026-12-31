// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The monkey: the console played at random, with the real engine, the real packs and a crowd
// of phones that do anything a page could send, and the power cut now and then as a plug
// falling out would. After every step it checks what must always hold, and at the end it lists
// what didn't, each with the seed that plays it again. tools/monkey builds and runs it.
//
// It runs the engine in this program, on a fake board, rather than driving tools/sim over its
// pipe: every step is then finished before the next is chosen, so a seed replays exactly.
//
// What must always hold:
//   - A game never fails (its module traps) and every game on the card can be started.
//   - Everything a phone is told is UTF-8, JSON, and under the 64 KB a page takes.
//   - Round the Houses' word goes to nobody but the adjudicator while a turn is played, and
//     never to a big screen until it is over, but in a practice round, which is in the open. Starts With… tells nobody another's answer
//     while the table writes. Trivia tells nobody the right answer while a question is open.
//     Pub Quiz tells nobody the answer, or another team's, until the reveal.
//     How Much of a Knob? tells nobody what was set until both scores are shown.
//     Hot Potato tells nobody anything of its fuse.
//   - From any moment of any game, a hold, then perhaps a twist and a tap, leaves it.
//   - Nothing takes more than 5 seconds, and nothing crashes.
//   - A practice round keeps nothing on the card and no record of itself (engine/practice.h).
//   - A phone that had a seat has it again after a power cut: the table is kept on the card
//     (engine/table.h). Not a seat taken in the very write the cut fell in.
//
// usage: monkey [--runs <n>] [--steps <n>] [--seed <n>] [--trace] [--hidden] <folder of packs>
// --seed plays the runs from that seed; --trace prints every step and everything logged.
// --hidden plays the hidden games too, which a knob leaves out (Colossal Cave, for now).
#include "../engine/engine.h"
#include "../engine/fake_board.h"
#include "../engine/navigator.h"
#include "../engine/test_pack.h"
#include "json.h"
#include <csignal>
#include <cstring>
#include <filesystem>
#include <functional>
#include <iostream>
#include <optional>
#include <random>
#include <set>
#include <unistd.h>

using namespace engine;
namespace fs = std::filesystem;

namespace {

// Where the monkey is, said by a crash or a hang before the program goes.
char where[96] = "starting";
void died(int signal) {
  const char *what = signal == SIGALRM ? "\nHANG: a step took over 5 s at " : "\nCRASH at ";
  (void)!write(2, what, std::strlen(what));
  (void)!write(2, where, std::strlen(where));
  (void)!write(2, "\n", 1);
  _exit(3);
}

// What went wrong, the same thing counted once with the first seed and step it happened at.
struct Finding {
  std::string first;
  int count = 0;
};
std::map<std::string, Finding> findings;
// What was reached: steps in each game, the phases its pages were told, and how it was left.
std::map<std::string, int> steps_in;
std::map<std::string, std::set<std::string>> phases;
std::map<std::string, std::map<std::string, int>> left_by;
std::map<std::string, std::set<std::string>> practices;  // The practice round's stages a page was told.
bool tracing = false, hidden = false;

// The packs, read once and given to each run's card.
std::map<std::string, std::vector<uint8_t>, std::less<>> packs;

// What phones say to a game, by the game's pack. %n is a seat or a number near one, %q a
// question, %b 0 or 1, %g a game, %s strides, %a an answer, %c a command, %p a name.
const std::map<std::string, std::vector<std::string>> said = {
    {"", {"pick", "pick %g", "start"}},
    {"yule", {"ready", "stuck", "vote %n"}},
    {"horserace", {"go %s", "go %s", "go %s", "end"}},
    {"raptors", {"m", "l", "r"}},
    // Two pairs that will do with four at the table, which random seats seldom make.
    {"describe", {"ask %n", "pair %n %n", "pair 0 1", "pair 2 3", "split %n", "out %n %b", "adjudicate %b", "start", "right %n", "foul %n", "finish"}},
    {"startswith", {"answer %q %a", "answer %q %a", "answer %q %a", "challenge %q %n", "same %q %n", "vote %q %b", "vote %q %b", "fine %q", "fine %q", "side %n %n", "length %b", "start"}},
    {"trivia", {"answer %q %n", "answer %q %n", "answer %q %n", "pick %q %n", "pick %q %n", "unpick", "length %n", "length 10"}},
    {"pubquiz", {"answer %q %a", "answer %q %a", "answer %q %a", "stick %q", "stick %q", "out %n %b", "length %n", "end"}},
    {"somebody", {"yes", "no", "yes", "no", "skip"}},
    {"bodies", {"draw 0AAAAYF", "draw 3AYFAAA.EAAAAA", "draw %a", "post 5AAAAYF", "post %a", "vote %n", "vote %n", "wipe", "end"}},
    {"colossal-cave", {"%c"}},
};
// Invented, as every name in this repository is, with the awkward ones a table might type.
const std::vector<std::string> names = {
    "Hazel", "Rowan", "Ash", "Fern", "Bramble", "Cedar", "Ivy", "Holly", "", "   ", std::string(40, 'W'),
    "Zoë Ünïcödé Ämëlïä Çhärl", "Quote\"Back\\slash", "<b>Bold</b>", "🎄🎅🦌🎁🎄🎅🦌🎁🎄"};
const std::vector<std::string> answers = {"Apple", "Ant", "", "  ", "Zoë", "O\"Brien\\", "🎄 Tree", std::string(300, 'x'), "<i>tag</i>"};
const std::vector<std::string> commands = {"look", "n", "s", "e", "w", "in", "out", "take lamp", "inventory", "xyzzy", "plugh", "light lamp", "quit", "yes", "no", "score"};

class Monkey;

struct MonkeyBoard : FakeBoard {
  Monkey &monkey;
  std::mt19937 dice;
  std::optional<std::pair<std::string, std::optional<std::vector<uint8_t>>>> last;  // The last write, and what it replaced.

  MonkeyBoard(Monkey &monkey, uint32_t seed) : monkey(monkey), dice(seed) {}
  bool send(int phone, std::string_view message) override;
  void drop(int phone) override;
  void log(std::string_view sentence) override;
  uint32_t random() override { return dice(); }
  void kept(std::string_view path);
  bool write(std::string_view path, std::string_view bytes) override {
    kept(path);
    const auto found = files.find(path);
    last = {std::string(path), found == files.end() ? std::nullopt : std::optional(found->second)};
    return FakeBoard::write(path, bytes);
  }
};

struct Phone {
  bool display = false;
  std::string token;
  int seat = -1;
};

class Monkey {
 public:
  Monkey(uint32_t seed) : seed_(seed), dice_(seed) {}

  void run(int steps) {
    power_on({});
    for (step_ = 0; step_ < steps; ++step_) {
      std::snprintf(where, sizeof where, "--seed %u, step %d", seed_, step_);
      alarm(5);
      const std::string did = act();
      if (tracing) std::cout << step_ << ' ' << game() << ": " << did << '\n';
      if (!game().empty()) ++steps_in[game()];
      if (game() != was_) was_ = game(), written_.clear(), phase_.clear();
      if (!game().empty() && pick(300) == 0) escape();
    }
    alarm(0);
  }

  // What the board hears from the engine.
  void heard(int phone, std::string_view message) {
    if (message.size() > 64 * 1024) find("a message over 64 KB", message.substr(0, 60));
    if (!utf8(message)) find("a message that isn't UTF-8", message.substr(0, 60));
    else if (!Json::valid(message)) find("a message that isn't JSON", message.substr(0, 120));

    Phone &it = open_[phone];
    if (message.substr(0, 9) == "{\"table\":") it.seat = number_at(message, "you").value_or(-1), seats_ = number_at(message, "count").value_or(0), marshal_ = number_at(message, "marshal").value_or(-1);
    if (const std::string token = string_at(message, "token"); !token.empty()) it.token = token;
    if (message.substr(0, 12) == "{\"practice\":" && !game().empty())
      practices[game()].insert(string_at(message, "stage") + (message.find("\"coach\":\"") != std::string_view::npos ? " coached" : ""));
    const std::string phase = string_at(message, "phase");
    if (phase.empty() || message.substr(0, 8) != "{\"game\":") return;
    phases[game()].insert(phase);
    phase_ = phase;

    if (game() == "describe" && message.find("\"word\":") != std::string_view::npos) {
      // Everyone with a seat may see it but whoever guesses (owner, 2026-12-15).
      // A practice is in the open, and there a big screen has it too.
      const bool may = (!it.display && it.seat >= 0 && number_at(message, "guesser") != it.seat) || (it.display && engine_->practising());
      if (!(phase == "playing" && may))
        find("Round the Houses told the word to " + std::string(it.display ? "a big screen" : it.seat < 0 ? "a phone with no seat" : "whoever guesses"), phase);
    }
    if (game() == "trivia" && phase == "asking" && message.find("\"right\":") != std::string_view::npos)
      find(std::string("Trivia told ") + (it.display ? "a big screen" : "a player") + " the right answer before the time was up", phase);
    if (game() == "pubquiz" && phase != "reveal") {
      if (message.find("\"right\":") != std::string_view::npos) find(std::string("Pub Quiz told ") + (it.display ? "a big screen" : "a team") + " the answer before the reveal", phase);
      for (const auto &[seat, theirs] : written_)
        for (const std::string &answer : theirs)
          if (seat != it.seat && message.find(answer) != std::string_view::npos)
            find(std::string("Pub Quiz told ") + (it.display ? "a big screen" : "a team") + " another's answer before the reveal", answer);
    }
    if (game() == "howmuch" && phase != "reveal" && message.find("\"secret\":") != std::string_view::npos)
      find(std::string("How Much of a Knob? told ") + (it.display ? "a big screen" : "a phone") + " what was set before the reveal", phase);
    if (game() == "hotpotato" && message.find("fuse") != std::string_view::npos)
      find(std::string("Hot Potato told ") + (it.display ? "a big screen" : "a phone") + " of its fuse", phase);
    if (game() == "somebody") {
      // A phone is told its own answer while the question is out, and nobody else is told it.
      if (message.find("\"mine\":") != std::string_view::npos && (it.display || it.seat < 0 || phase != "asking"))
        find(std::string("Well, Somebody Did told ") + (it.display ? "a big screen" : it.seat < 0 ? "a phone with no seat" : "a phone") + " an answer it shouldn't have", phase);
      if (message.find("\"yeses\":") != std::string_view::npos && phase != "reveal")
        find("Well, Somebody Did told how many said yes before the reveal", phase);
    }
    if (game() == "startswith" && phase == "writing")
      for (const auto &[seat, theirs] : written_)
        for (const std::string &answer : theirs)
          if (seat != it.seat && message.find(answer) != std::string_view::npos)
            find(std::string("Starts With… told ") + (it.display ? "a big screen" : "a player") + " another's answer while writing", answer);
  }
  // The board is about to write this file.
  void writing(std::string_view path) {
    if (engine_ && engine_->practising() && path.rfind("state/", 0) == 0 && path != Practice::kept_path) find("something was kept on the card in a practice round", path);
  }
  void dropped(int phone) { closed_.push_back(open_.at(phone)), open_.erase(phone); }
  void logged(std::string_view sentence) {
    if (tracing) std::cout << "  log " << sentence << '\n';
    if (sentence.find("The game failed") != std::string_view::npos || sentence.find("couldn't be started") != std::string_view::npos)
      find("the engine logged a failure", sentence);
  }

 private:
  std::string game() const {
    const std::string &serving = board_->serving;
    return serving.rfind("games/", 0) == 0 ? serving.substr(6, serving.size() - 11) : "";
  }
  uint32_t pick(uint32_t below) { return dice_() % below; }
  template <typename T> const T &any(const std::vector<T> &from) { return from[pick(static_cast<uint32_t>(from.size()))]; }
  void find(const std::string &what, std::string_view detail) {
    Finding &finding = findings[(game().empty() ? "console" : game()) + ": " + what + " | " + std::string(detail)];
    if (finding.count++ == 0) finding.first = where;
  }

  // The knob starts, on the card as it was, and the phones that were open find it again.
  void power_on(std::map<std::string, std::vector<uint8_t>, std::less<>> card) {
    board_ = std::make_unique<MonkeyBoard>(*this, dice_());
    board_->practice = true;
    board_->net = {false, "", "http://knob.test", 0, true};
    board_->files = card.empty() ? packs : std::move(card);
    navigator_ = std::make_unique<Navigator>();
    engine_ = std::make_unique<Engine>(*board_, *navigator_, hidden);
  }
  int open(Phone phone) {
    const int id = board_->connect();
    open_[id] = phone;
    board_->say(id, phone.display ? "display" : "hello " + phone.token);
    return id;
  }
  void power_cut(bool saving) {
    engine_.reset();
    navigator_.reset();
    // A cut in the middle of writing the table itself loses the table's last change, which
    // may be a seat: that much is accepted.
    const bool torn = saving && board_->last && board_->last->first == Table::kept_path;
    if (saving && board_->last) {
      auto &[path, before] = *board_->last;
      if (before) board_->files[path] = *before;
      else board_->files.erase(path);
    }
    auto phones = std::move(open_);
    open_.clear();
    power_on(std::move(board_->files));
    for (const auto &[id, phone] : phones) {
      if (open(phone) && phone.seat >= 0 && open_.rbegin()->second.seat < 0 && !torn)
        find("a seated phone has no seat after a power cut", "");
    }
  }

  // Whoever holds the knob leaves the game: a long hold, a twist and a tap, which the engine
  // gives every game (engine/stopping.h).
  void escape() {
    const std::string from = game();
    const Point middle{180, 180};
    board_->touch(Gesture::hold, middle, middle);
    if (game() != from) return void(++left_by[from]["hold"]);
    // The menu (engine/menu.cpp): two twists to "Abandon game", a tap, and a tap on "Sure?".
    board_->touch(Gesture::long_hold, middle, middle);
    board_->turn(2);
    board_->tap(180, 196);
    board_->tap(180, 196);
    if (game() != from) return void(++left_by[from]["long hold, twist, tap"]);
    find("no way out: the menu's Abandon game doesn't leave it", phase_.empty() ? "(no page open to be told a phase)" : "in " + phase_);
  }

  std::string say(int phone, const std::string &text) {
    board_->say(phone, text);
    return "phone " + std::to_string(phone) + ": " + text;
  }
  int any_phone(bool seated) {
    std::vector<int> ids;
    for (const auto &[id, phone] : open_)
      if (!phone.display && (!seated || phone.seat >= 0)) ids.push_back(id);
    return ids.empty() ? 0 : any(ids);
  }
  int host() {
    for (const auto &[id, phone] : open_)
      if (!phone.display && phone.seat >= 0 && phone.seat == marshal_) return id;
    return 0;
  }
  std::string fill(const std::string &pattern, int seat) {
    std::string out;
    for (size_t i = 0; i < pattern.size(); ++i) {
      if (pattern[i] != '%') { out += pattern[i]; continue; }
      const char kind = pattern[++i];
      // A seat at the table, mostly, and now and then one that isn't.
      if (kind == 'n') out += std::to_string(pick(10) == 0 ? any(std::vector<int>{-1, 12, 99}) : static_cast<int>(pick(static_cast<uint32_t>(seats_ + 1))));
      if (kind == 'q') out += std::to_string(pick(19));
      if (kind == 'b') out += std::to_string(pick(2));
      if (kind == 'g') out += any(std::vector<std::string>{"yule", "tictactoe", "horserace", "raptors", "describe", "startswith", "trivia", "pubquiz", "howmuch", "hotpotato", "safecracker", "shoveoff", "somebody", "cracker", "bodies", "colossal-cave", "nonesuch"});
      if (kind == 's') for (uint32_t n = 1 + pick(6); n > 0; --n) out += "lrj"[pick(3)];
      if (kind == 'c') out += any(commands);
      if (kind == 'p') out += any(names);
      if (kind == 'a') {
        // An answer of its own, to look for where it shouldn't be, or an awkward one.
        std::string answer = "zz";
        for (int k = 0; k < 6; ++k) answer += static_cast<char>('a' + pick(26));
        if (pick(3) == 0) answer = any(answers);
        else written_[seat].insert(answer);
        out += answer;
      }
    }
    return out;
  }

  // One step: something a person at the table might do, at random.
  std::string act() {
    const Point middle{180, 180};
    const std::vector<std::pair<int, std::function<std::string()>>> acts = {
        {140, [&] { const int by = static_cast<int>(pick(7)) - 3; board_->turn(by ? by : 1); return "turn " + std::to_string(by ? by : 1); }},
        {100, [&] { const bool near = pick(4) != 0; const int x = near ? 180 : static_cast<int>(pick(360)), y = near ? 180 : static_cast<int>(pick(360)); board_->tap(x, y); return "tap " + std::to_string(x) + " " + std::to_string(y); }},
        {20, [&] { board_->touch(Gesture::hold, middle, middle); return std::string("hold"); }},
        {10, [&] { board_->touch(Gesture::double_tap, middle, middle); return std::string("double tap"); }},
        {20, [&] { const auto way = any(std::vector<Gesture>{Gesture::north, Gesture::south, Gesture::east, Gesture::west}); board_->touch(way, middle, middle); return std::string("swipe"); }},
        {140, [&] { const uint32_t ms = 50 + pick(3000); board_->advance(ms); return "wait " + std::to_string(ms); }},
        {20, [&] { const uint32_t ms = 30000 + pick(150000); board_->advance(ms); return "wait " + std::to_string(ms); }},
        {2, [&] { board_->advance(11 * 60 * 1000); return std::string("wait 11 minutes"); }},
        {30, [&] { if (open_.size() >= 12) return std::string("no room for a phone"); return "open phone " + std::to_string(open(Phone{})); }},
        {5, [&] { return "open big screen " + std::to_string(open(Phone{true, "", -1})); }},
        {20, [&] { if (open_.empty()) return std::string("no phone to close"); const int id = std::next(open_.begin(), pick(static_cast<uint32_t>(open_.size())))->first; dropped(id); board_->disconnect(id); return "close phone " + std::to_string(id); }},
        {20, [&] { if (closed_.empty()) return std::string("no page to open again"); const size_t which = pick(static_cast<uint32_t>(closed_.size())); const Phone phone = closed_[which]; closed_.erase(closed_.begin() + which); return "reopen as phone " + std::to_string(open(phone)); }},
        {40, [&] { const int phone = any_phone(false); return phone ? say(phone, "join " + any(names)) : "nobody to join"; }},
        // The marshal says a third of what is said, as only they may start a game.
        {250, [&] { const int phone = pick(3) == 0 && host() ? host() : any_phone(true); if (!phone) return std::string("nobody seated");
                    const auto found = said.find(game()); if (found == said.end()) return std::string("nothing to say to this game");
                    return say(phone, "game " + fill(any(found->second), open_[phone].seat)); }},
        {20, [&] { const int phone = any_phone(true); return phone ? say(phone, fill(any(std::vector<std::string>{"knob %p", "seat %p", "age %n 9", "age %n 40", "age %n 0", "age %n 300", "rename %n %p", "unseat %n", "codes", "marshal %n", "pad %n %b", "pad %n 3", "pad %n -1", "pad %n 9"}), 0)) : "nobody seated"; }},
        // The go-ahead: phones say they are ready or not, and the marshal gives it, mostly, or
        // takes a step back. Anyone else who tries is refused.
        {40, [&] { const int phone = any_phone(true); return phone ? say(phone, pick(4) ? "ready 1" : "ready 0") : "nobody seated"; }},
        {5, [&] { const int phone = any_phone(true); return phone ? say(phone, "pause") : "nobody seated"; }},
        // The practice round's questions and its "Got it", which are the marshal's on a phone.
        {40, [&] { const int phone = pick(8) == 0 || !host() ? any_phone(true) : host(); return phone ? say(phone, "practice " + any(std::vector<std::string>{"yes", "yes", "no", "got", "got", "got", "got", "real", "again", "leave", "nonsense"})) : "nobody seated"; }},
        {60, [&] { const int phone = pick(8) == 0 || !host() ? any_phone(true) : host(); return phone ? say(phone, pick(6) ? "go" : "back") : "nobody seated"; }},
        // Someone asks to be the marshal, and whoever holds the knob mostly agrees at once.
        {20, [&] { const int phone = any_phone(true); if (!phone) return std::string("nobody seated"); std::string did = say(phone, "marshal"); if (pick(4) != 0) board_->tap(180, 180), did += ", and a tap"; return did; }},
        {10, [&] { const int phone = any_phone(true); return phone ? say(phone, fill("nudge %n %n", 0)) : "nobody seated"; }},
        // A controller, given to a seat or working the knob, does anything at all, or goes.
        {40, [&] { Pad pad; pad.connected = pick(10) != 0; pad.buttons = static_cast<uint16_t>(pick(4) ? 0 : 1u << pick(16)); pad.hat = static_cast<Pad::Hat>(pick(9));
                   pad.lx = static_cast<int8_t>(pick(256)); pad.lt = static_cast<uint8_t>(pick(2) * 255); pad.rt = static_cast<uint8_t>(pick(256));
                   const int which = static_cast<int>(pick(5)); board_->pad(which, pad); return "controller " + std::to_string(which); }},
        {3, [&] { power_cut(false); return std::string("power cut"); }},
        {3, [&] { power_cut(true); return std::string("power cut while saving"); }},
    };
    int total = 0;
    for (const auto &entry : acts) total += entry.first;
    int roll = static_cast<int>(pick(static_cast<uint32_t>(total)));
    for (const auto &[weight, act] : acts)
      if ((roll -= weight) < 0) return act();
    return "";
  }

  uint32_t seed_;
  std::mt19937 dice_;
  int step_ = 0;
  // In this order, so the engine goes before the navigator and the board it uses.
  std::unique_ptr<MonkeyBoard> board_;
  std::unique_ptr<Navigator> navigator_;
  std::unique_ptr<Engine> engine_;
  std::map<int, Phone> open_;
  std::vector<Phone> closed_;               // Pages closed, which keep their token to come back with.
  std::map<int, std::set<std::string>> written_;  // Starts With… and Pub Quiz answers by seat, in this game.
  std::string was_;
  std::string phase_;  // The last phase the game told a page.
  int seats_ = 0;      // How many seats the table last said it had.
  int marshal_ = -1;   // And which of them is the marshal's.
};

bool MonkeyBoard::send(int phone, std::string_view message) {
  if (!FakeBoard::send(phone, message)) return false;
  sent[phone].clear();  // Nothing looks back at them.
  monkey.heard(phone, message);
  return true;
}
void MonkeyBoard::kept(std::string_view path) { monkey.writing(path); }
void MonkeyBoard::drop(int phone) {
  if (sent.count(phone)) monkey.dropped(phone);
  FakeBoard::drop(phone);
}
void MonkeyBoard::log(std::string_view sentence) { monkey.logged(sentence); }

}  // namespace

int main(int count, char **arguments) {
  int runs = 20, steps = 2000;
  uint32_t seed = std::random_device()();
  int argument = 1;
  for (; argument < count && std::strncmp(arguments[argument], "--", 2) == 0; ++argument) {
    const std::string option = arguments[argument];
    if (option == "--trace") tracing = true;
    else if (option == "--hidden") hidden = true;
    else if (argument + 2 >= count) return std::fprintf(stderr, "monkey: %s wants a number, and the packs' folder after it\n", option.c_str()), 2;
    else if (option == "--runs") runs = std::atoi(arguments[++argument]);
    else if (option == "--steps") steps = std::atoi(arguments[++argument]);
    else if (option == "--seed") seed = static_cast<uint32_t>(std::stoul(arguments[++argument]));
    else return std::fprintf(stderr, "monkey: no such option as %s\n", option.c_str()), 2;
  }
  if (argument + 1 != count) return std::fprintf(stderr, "usage: monkey [--runs <n>] [--steps <n>] [--seed <n>] [--trace] [--hidden] <folder of packs>\n"), 2;

  for (const auto &entry : fs::directory_iterator(arguments[argument])) {
    const std::string name = entry.path().filename().string();
    if (entry.path().extension() == ".pack") packs[name == "console.pack" ? name : "games/" + name] = file_bytes(entry.path().string());
  }
  packs[accepted_path] = {'1'};
  for (const int signal : {SIGALRM, SIGABRT, SIGSEGV, SIGBUS, SIGFPE, SIGILL}) std::signal(signal, died);

  std::printf("%d runs of %d steps from seed %u\n", runs, steps, seed);
  for (int run = 0; run < runs; ++run) {
    Monkey(seed + run).run(steps);
    std::fprintf(stderr, "\rrun %d of %d", run + 1, runs);
  }
  std::fprintf(stderr, "\n");

  std::printf("\nWhere it went\n");
  for (const auto &[game, steps_there] : steps_in) {
    std::string seen, left, practised;
    for (const std::string &stage : practices[game]) practised += " " + stage;
    for (const std::string &phase : phases[game]) seen += " " + phase;
    for (const auto &[how, times] : left_by[game]) left += "  " + how + " ×" + std::to_string(times);
    std::printf("  %-14s %6d steps; phases:%s\n  %14s left by:%s\n  %14s practice:%s\n", game.c_str(), steps_there, seen.empty() ? " none" : seen.c_str(), "", left.empty() ? " never tried" : left.c_str(), "", practised.empty() ? " none" : practised.c_str());
  }
  std::printf("\n%s\n", findings.empty() ? "Nothing found" : "Found");
  for (const auto &[what, finding] : findings) std::printf("  %s\n    %d times, first at %s\n", what.c_str(), finding.count, finding.first.c_str());
  return findings.empty() ? 0 : 1;
}
