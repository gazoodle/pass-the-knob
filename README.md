# Pass the Knob

A games console built on the Waveshare ESP32-S3-Knob-Touch-LCD-1.8. People at a table join the
knob from their phones and the knob runs the game. It grew out of one game, Would I Lie to Yule.

It holds the firmware's lower layer, which runs the board and shows a test screen, the first
game, brought over from the prototype, and the design notes.

## Layout

- `os/`: Knob OS, the firmware layer, on ESP-IDF.
- `engine/`: the game engine, portable C++ that is tested on a computer. So far it draws the
  screen and runs the navigator, which is the welcome and the codes that bring a phone to the
  knob.
- `tools/`: `test` runs every test that needs no knob, and `screens` draws the knob's screens
  as pictures.
- `games/`: one directory per game. Games are WebAssembly modules that live on the SD card.
- `storage/`: the format of a game pack on the SD card. Not started.
- `web/`: the phone pages that belong to the console, not to one game. Not started.
- `docs/`: design notes.

## Licence

Copyright (c) 2026 Gazoodle.

The code in this repository is under the GNU General Public License, version 3 (`LICENSE`),
because the firmware may include code from ESPHome, whose C++ is GPLv3. Some parts keep their own
licence:

- The three pictures in `games/yule/web/src/` (`christmas-room`, `christmas-train` and
  `christmas-sleigh`) are MIT licensed (`LICENSE-MIT`).
- Third-party code keeps the licence and notice it came with.
