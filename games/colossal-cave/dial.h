// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Colossal Cave's dial: what main.cpp draws on the knob's screen. It is part of main.cpp,
// included at the end of its unnamed namespace, so that it sees the game as main.cpp keeps it.
#pragma once

void draw_lines(const std::vector<std::string> &lines, const Panel &panel, int start) {
  const int end = std::min(int(lines.size()), start + lines_in(panel));
  int baseline = panel.top + text_inset + knob::font_ascent(reading_font);
  for (int i = start; i < end; ++i, baseline += knob::font_line(reading_font) + line_gap) {
    knob::text(reading_font, lines[i], 180, baseline, foreground);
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

// What the dial shows.
void paint() {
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
