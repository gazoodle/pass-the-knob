// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the table's tests play it with (table_test.cpp and table/role_test.cpp): a game that
// only writes down what it is told, and a room of phones on the fake board. Included inside
// each test's unnamed namespace.
#pragma once

struct Listener : Game {
  std::string heard;
  std::string refuses;  // A name the game won't seat.
  Console *console = nullptr;
  Table *table = nullptr;

  void start(Console &) override {}
  void turned(int) override {}
  void touched(const Touch &) override {}
  bool seated(int seat) override {
    heard += "seated" + std::to_string(seat) + " ";
    if (table->name(seat) == refuses) return false;
    table->tell(seat, "{\"hello\":" + std::to_string(seat) + "}");
    return true;
  }
  void said(int seat, std::string_view message) override { heard += std::to_string(seat) + ":" + std::string(message) + " "; }
  bool gives_up = false;  // Whether it lets a seat be taken away.
  bool unseated(int seat) override {
    heard += "unseated" + std::to_string(seat) + " ";
    return gives_up;
  }
  void woke() override {}
  void draw(Canvas &) override {}
};

// A table with a board under it. The board's events go straight to the table.
struct Room : Events {
  FakeBoard board;
  Table table{board};
  Listener game;

  Room() {
    board.listen(*this);
    game.table = &table;
  }
  void turned(int) override {}
  void touched(const Touch &) override {}
  void pad(int, const Pad &) override {}
  void joined(int phone) override { table.joined(phone); }
  void said(int phone, std::string_view message) override { table.said(phone, message, game); }
  void gone(int phone) override { table.gone(phone); }
  void network_changed() override {}
  void update_changed() override {}
  void woke() override {}
  void card_changed(std::string_view) override {}

  // A phone that has opened its page and said who it is, if it is anyone.
  int phone(const std::string &token = "") {
    const int phone = board.connect();
    board.say(phone, "hello" + (token.empty() ? "" : " " + token));
    return phone;
  }
  // A phone that has taken a seat. Its token is in what it was sent.
  int player(const std::string &name) {
    const int joiner = phone();
    board.say(joiner, "join " + name);
    return joiner;
  }
  // A player the knob has agreed is the marshal.
  int marshal(const std::string &name) {
    const int phone = player(name);
    board.say(phone, "marshal");
    table.answer(true);
    return phone;
  }
  const std::string &last(int phone) { return board.sent.at(phone).back(); }
  size_t count(int phone) { return board.sent.at(phone).size(); }
  // Whether the phone has been sent this, since `from` messages in.
  bool sent(int phone, const std::string &message, size_t from = 0) {
    const auto &all = board.sent.at(phone);
    return std::find(all.begin() + from, all.end(), message) != all.end();
  }
};
