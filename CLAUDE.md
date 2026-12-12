# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

@AGENTS.core.md

`AGENTS.core.md` is a generated copy of the owner's shared rules. Never edit it: edit the
master, `~/Documents/AGENTS.md`, and run `~/Documents/sync-agent-rules`.

## What this is

Pass the Knob is a games console built on the Waveshare ESP32-S3-Knob-Touch-LCD-1.8. A table
of people join the knob from their phones, and the knob runs the game. It grew out of a single
game, "Would I Lie to Yule".

## State on 2026-12-12

What is here:

- `os/`: Knob OS, version 0.5.0. It implements the engine's board contract on plain ESP-IDF:
  screen, touch gestures, knob, haptics, files from the SD card, timers, Wi-Fi in one of two modes
  (`wifi.cpp`: its own open access point, "Pass the Knob", at http://192.168.4.1/, or joined to
  a home network), and a web server, also at http://pass-the-knob.local/, with the phones' WebSocket at
  `/ws` and pages served from the card's `web/` folder. Every event reaches its listener on one
  task (`board.cpp`). Until the engine exists the listener is `bench.cpp`, a test screen whose
  header says what to try. Away from a computer, http://192.168.4.1/log shows the knob's state
  and the last 32 KB of its log (`diag.cpp`). The screen turns by quarter turns, with touch following it. It
  updates itself by fetching a firmware (`update.cpp`, below). Not built: a settings screen.
- `engine/`: only the contract between the engine and a board so far. `board.h` is the
  interface, `fake_board.h` the board for host tests, and `board_test.cpp` states the contract.
  `gestures.h` turns a finger's movements into taps, double taps, holds, hold-drags, swipes
  and the movements of a drag as it goes,
  for a board to use.
  There is no table, drawing or WebAssembly host yet.
- `os/esp32/`: the second chip's firmware, version 0.1.0. It only takes a new firmware over its
  own Wi-Fi (below).

- `games/yule/`: the prototype's game as it was written for ESPHome. `game.h` is a header-only
  C++17 state machine with no board dependencies, `questions.h` is its content, and `web/` is
  its phone page (React and Vite). It is not yet a WebAssembly module.
- `docs/design-notes.md`: the prototype's notes, with the ideas not yet tried.
- `BACKLOG.md`: what the move from the prototype left unfinished.

The prototype is the sibling repository `../would-i-lie-to-yule`. The owner retired it on
2026-12-12: its tracked files are read-only and nothing there is to be changed. The copies here
are the masters. Its board knowledge is now in `os/`, except the access point's settings
(`BACKLOG.md`).

## Commands

The game's host test prints nothing and exits 0 when it passes. Run it from the repository root:

    c++ -std=c++17 -Wall -Wextra -Werror games/yule/game_test.cpp -o /tmp/yule-game-test && /tmp/yule-game-test

The board contract's test is run the same way:

    c++ -std=c++17 -Wall -Wextra -Werror engine/board_test.cpp -o /tmp/board-test && /tmp/board-test
    c++ -std=c++17 -Wall -Wextra -Werror engine/gestures_test.cpp -o /tmp/gestures-test && /tmp/gestures-test

The phone page, from `games/yule/web/`: `npm ci`, then `npm run build`, or `npm run dev` with
`?mock=briefing` (or another name from `src/mock.js`) to see a screen with made-up data. The
host's greeting is read from `VITE_GREETING` in `.env.local`, which is not in git.

The OS, from `os/`, after `. ~/esp/esp-idf/export.sh`: `idf.py build`, then
`idf.py -p /dev/cu.usbmodem<n> flash monitor`. The flash checks the chip is an ESP32-S3.
To update the knob without USB: serve the build (`python3 -m http.server 8000` in `os/build`),
hold a finger on the middle of the knob's screen, which allows updates for five minutes, then
open http://192.168.4.1/update on a phone on the knob's Wi-Fi (or
http://pass-the-knob.local/update when the knob is on the home network). Give it the firmware's
address (`http://<this computer>:8000/knob-os.bin`). The same page takes the home network's
Wi-Fi name and password and switches the knob between its two modes. They are kept in the
knob's settings, never in the repository. With the knob on the home network, its log can be
read from this computer: `curl http://pass-the-knob.local/log`. A
firmware that fails before `update::start()` is rolled back at the next start.

The second chip's firmware, from `os/esp32/`: `idf.py build`. It runs a WPA2 access point,
"Pass the Knob ESP32", whose password is in `os/esp32/sdkconfig.secrets` (not in git; the build
stops without it). Join it and upload at http://192.168.4.1/, or
`curl --data-binary @build/knob-esp32.bin http://192.168.4.1/update`. Every firmware put on it
must keep that update page, or the next change needs the plug turned over and
`idf.py -p /dev/cu.usbserial-<n> -b 460800 flash`. A firmware that fails before its update page
is up is rolled back at the next boot.

The knob's flash as it was before the OS first went on (the Yule game with its three fixes) is
backed up outside the repository in `~/esp/backups/knob-s3-yule-2026-12-12.bin`; restore it
with `esptool.py write_flash 0 <that file>`.

## Toolchains (installed 2026-12-12)

- **ESP-IDF v5.5.6** is in `~/esp/esp-idf`, with its tools and its own Python virtual
  environment in `~/.espressif`. `cmake` and `ninja` were added to that virtual environment
  with pip, because the installer does not supply them on a Mac. Nothing is in the shell
  start-up files, so each shell that needs `idf.py` first runs `. ~/esp/esp-idf/export.sh`.
- **wasi-sdk 35** is in `~/esp/wasi-sdk-35.0-arm64-macos`. Its `bin/clang++` compiles C and C++
  to WebAssembly. It has no exception support by default, so pass `-fno-exceptions`.
- The knob's S3 appears as `/dev/cu.usbmodem*`. Which way round the USB-C plug goes in chooses
  which of the knob's two chips the computer sees, so confirm the chip before flashing. The
  second chip (an ESP32) appears as `/dev/cu.usbserial-*`, behind a serial bridge that corrupts
  data at 921600 baud: use `-b 460800`. Its shipped firmware is backed up in
  `~/esp/backups/knob-esp32-shipped-2026-12-12.bin`.

## Decisions (owner, 2026-12-12)

- **The main line is between portable code and board code.** Knob OS is everything that
  touches the chip. Knob Engine is portable, host-tested C++ with no board headers: the table
  (seats, tokens, rejoining, nudges) and the support that games call on. A new game may need
  new engine support. Why: a new game should be a small job, and the rejoin fault on
  2026-12-11 was table logic that could only be found on the device.
- **The OS and engine are the firmware. Games are not.** New games and game fixes arrive over
  the air onto the SD card, with no reflash.
- **Plain ESP-IDF, not ESPHome.** The knob does not need to live in Home Assistant's
  ecosystem. It could offer a REST API later if wanted.
- **Games are WebAssembly modules.** The functions the engine offers a game are the module's
  imports, and that list is the engine's contract. Why: both target games keep their C and
  C++ source, and a game that arrived over the air cannot reach the OS except through it.
- **Code may be lifted from ESPHome** where we need it, keeping its attribution and crediting
  the original. ESPHome's C++ is GPLv3 and its Python is MIT.
- **The repository is GPLv3** (`LICENSE`), so lifting ESPHome's C++ is allowed. Third-party
  code and the three pictures keep their own licences. Why: the firmware as shipped becomes
  GPLv3 as soon as it holds any of ESPHome's C++, and one licence avoids deciding file by file.
  Copyright lines read "Copyright (c) 2026 Gazoodle", as in the owner's other repositories.
- **The prototype's git history is not imported, and nothing comes over from it without the
  owner's express clearance.** Files are copied, not merged. Why: the prototype holds private
  material that must not leak into this repository.
- **Layout:** `os/`, `engine/`, `games/<name>/`, `storage/`, `web/`, `docs/`. The WebAssembly
  host lives in the engine so host tests can run real game files. The engine defines the one
  interface it needs from a board; the OS implements it and a fake implements it for tests.
- **Cleared to come over (2026-12-12):** the Yule engine, questions and test as they are; the
  phone pages with the host's greeting moved out of the source and the test players renamed;
  the board knowledge, rewritten into `os/` as it is built; the design notes, rewritten
  without private detail. The prototype's README, saved builds and the knob's serial stay
  behind.
- **Comments keep their credits** to the owner's other projects by name.
- **The three painted pictures are the owner's, made with Codex, and are MIT licensed.**
- **This console is generic.** The owner's own old games go in a separate, small private
  repository, not here. Why: only the family would be interested in them.
- **One repository** for all the parts.
- **The knob's Wi-Fi has two modes** (2026-12-12): mode 1 is its own network, mode 2 is joined
  to a home network, where a computer can read its log directly. If mode 2 can't join, the
  knob falls back to mode 1 for that run. Why: the knob is developed away from the computer.
- **The knob updates by fetching its firmware from an address** (2026-12-12), not by having it
  uploaded, and only after someone holding the knob allows it. Why: the OS needs that for
  releases anyway, and the knob's Wi-Fi is open, so a request from a phone must not be enough.
- **The WebAssembly runtime is WAMR** (2026-12-12), the Bytecode Alliance's WebAssembly Micro
  Runtime. Why: it is maintained, Apache-2.0, published by Espressif as an ESP-IDF component,
  and builds on a Mac for the host tests.
- **Games draw with drawing calls, and may also hand over a block of pixels** (2026-12-12).
  The drawing code and fonts live once in the engine, which draws into a frame the board only
  shows. Why: games stay small and a test can check what a game drew, while a game that needs
  something the engine doesn't offer is not stuck.
- **State reaches the phones by push over a WebSocket** (2026-12-12), not the prototype's
  once-a-second poll. Why: core, Push, never poll; and fast games need it.
- **The second chip takes its firmware over its own Wi-Fi** (2026-12-12), from an update page on
  a WPA2 access point of its own, not through the S3. Why: it can then be replaced without
  turning the USB plug over, and without the OS being involved.
- **Order:** build the OS and engine against two target games, Would I Lie to Yule and
  Colossal Cave, then add games. The prototype's three fixes (going back, the unready warning,
  rejoining by name) were tried on the knob by the owner and work (confirmed 2026-12-12), so
  that step is done.
