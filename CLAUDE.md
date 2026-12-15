# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

@AGENTS.core.md

`AGENTS.core.md` is a generated copy of the owner's shared rules. Never edit it: edit the
master, `~/Documents/AGENTS.md`, and run `~/Documents/sync-agent-rules`.

## What this is

Pass the Knob is a games console built on the Waveshare ESP32-S3-Knob-Touch-LCD-1.8. A table
of people join the knob from their phones, and the knob runs the game. It grew out of a single
game, "Would I Lie to Yule".

## State on 2026-12-14

`HANDOVER.md` says what has been tried on the knob, what is open, and what comes next.

What is here:

- `os/`: Knob OS, version 0.29.0 (`HANDOVER.md` says what is on the knob). It implements the engine's board contract on plain ESP-IDF:
  screen, touch gestures, knob, haptics, files from the SD card, timers, Wi-Fi in one of two modes
  (`wifi.cpp`: its own open access point, "Pass the Knob", at http://192.168.4.1/, or joined to
  a home network), and a web server, also at http://pass-the-knob.local/, with the phones' WebSocket at
  `/ws` and pages served from the `web/` folder of the pack the engine names (`phones.cpp`), or
  its own page if that pack has none. It fetches a pack from an address onto the card
  (`packs.cpp`). The engine runs on a pthread, because WAMR stops the firmware on any other
  kind of task (`main.cpp`).
  Every event reaches the engine on one task (`board.cpp`), which restarts the knob if the engine
  hangs for 10 seconds and dims the screen after 2 minutes with nothing happening. `/log` shows
  the knob's state, its battery, the last 32 KB of its log, and the log saved before the last
  restart the knob made itself (`diag.cpp`). The screen turns by quarter turns, with touch
  following it. It is configured, updated and reset from `/config` (below).
- `engine/`: portable C++, tested on this computer. `board.h` is the contract with a board,
  `fake_board.h` the board for host tests, and `board_test.cpp` states the contract.
  `gestures.h` turns a finger's movements into taps, double taps, holds, hold-drags, swipes
  and the movements of a drag as it goes, for a board to use. `canvas.h` draws shapes, text
  (`font.h`: Roboto's European letters and a few emoji, drawn into `fonts/font_data.cpp` by `tools/make_font.py`) and QR codes
  (`third_party/qrcodegen`) into the frame. `game.h` is the interface between the engine and a
  game. `table.h` is the table: seats, tokens, rejoining, nudges, the marshal, the people with no
  phone whom the marshal seats, how old each has said they are, and what each phone was last
  told, built on `seats.h`, the seats alone. `pads.h` makes a controller work the knob, and a
  controller the marshal gave a seat reaches the game instead. `scores.h` is the scores: a game's leaderboard, where two seats may be a pair, and the
  evening's medals. `faces.h` keeps the selfies people take for their seats. `passing.h` is the screen shown while a game has asked for the knob to be
  passed to someone, `marshal.h` the two the engine shows for the marshal, and `stopping.h` the one for stopping a game part way. `role.h` is the marshal's role, between `seats.h` and `table.h`, `countdown.h` the game's time as every page is told it, and `card.h` what the engine reads off the card. `pack.h` reads a file out of a pack where it lies. `wasm_game.cpp` runs a game's
  WebAssembly module in WAMR, and its table of natives is the list of what a game may call.
  `engine.h` runs the navigator or one game from a pack on a board. `navigator.h` is the
  welcome, the codes that bring a phone to the knob, the games (a level of their own, with a
  page for each game on the card), the settings code and the factory reset. `picture.h` is the
  picture behind a page, and the one the engine paints where a pack has none. `guide.h` is
  the words of "What next".
- `os/esp32/`: the second chip's firmware, version 0.4.6. It keeps its log and takes a new
  firmware, over its own Wi-Fi or through the S3 (below), and pairs with up to four Xbox
  controllers over Bluetooth, whose buttons it sends the S3 (`main/pads.cpp`, and
  `os/main/pads.cpp` on the S3). The two chips are joined by a serial
  link that is a small network of the two (`os/main/link.h`), at 4 megabaud.

- `games/sdk/knob.h`: what a game's module includes to call the engine, and what most games
  do the same way (leaving on a hold, a tap, seating the table, telling everyone, drawing
  only on a change).
- `games/yule/`: Would I Lie to Yule. `game.h` is the rules, a header-only C++17 state machine,
  and `questions.h` its content. `main.cpp` is the module: the dial's screens, ported from the
  prototype's `firmware/yule.h`, and what each phone is told. `web/` is the page for phones and big
  screens, on the kit (`web/src/main.jsx`, with its made-up states in `mock.js`), where the
  tree, the snow, the nudges and the keepsake picture are its own look.
- `games/tictactoe/`: noughts and crosses against the knob (its title; the folder and pack stay `tictactoe`), the second game, there to give the games
  level something to choose between. `game.h` is the rules, `main.cpp` the module, and `web/`
  a page on the kit that says the game is on the knob.
- `games/horserace/`: the horse race, the third game, for the whole table and a big screen.
  `game.h` is the rules, with the numbers to tune at its top, `main.cpp` the module and
  `web/` the page for phones and big screens, on the kit, where the track is its own look.
- `games/raptors/`: Ravenous Raptors, the fourth game, watched on a big screen. `game.h` is
  the rules, with the numbers to tune at its top, `main.cpp` the module and `web/` the
  page, on the kit, where the pen is its own look.
- `games/describe/`: Round the Houses, the sixth game, in pairs or each for themselves, played
  on the knob alone. `game.h` is the rules, with the numbers to tune at its top, `main.cpp` the
  module, `lists/` its words and `web/` the page, on the kit (`web/src/main.jsx`, with its
  made-up states in `mock.js`), where partners are chosen and people sit out.
- `games/startswith/`: Starts With…, the seventh game: answers that start with a spun letter,
  written on phones against the clock and then marked aloud, with the knob entering the
  table's decisions. `game.h` is the rules, with the numbers to tune at its top, `questions`
  the 216 questions in twelve sets, `main.cpp` the module, and `web/` the page for phones and
  big screens, on the kit (`web/src/main.jsx`, with its made-up states in `mock.js`). Played through in `tools/sim` and not yet on a
  knob.
- `games/trivia/`: Trivia, the eighth game: a multiple-choice quiz the whole table answers at
  once, on phones, the dial and controllers. `game.h` is the rules, with the numbers to tune
  at its top, `main.cpp` the module, `questions/` the 1,173 questions in twenty-four categories
  (a `.jsonl` file each, listed in `categories`), `make-questions` what checks them and writes
  them into the pack, `questions-brief.md` the brief they were drafted to, and `web/` the
  page, on the kit. Played through in `tools/sim` and not yet by people on a knob.
- `games/sdk/deck.h`: dealing from a list so that nothing comes again until all of it has,
  kept on the card. Trivia uses it. Round the Houses still has its own (`BACKLOG.md`).
- `games/colossal-cave/`: Colossal Cave, the fifth game, hidden for now: the original 350-point adventure
  (`runtime/`, BSD Games' C, stopped for its input with Binaryen's Asyncify) behind a dial of
  paintings. `main.cpp` is the dial, and its header says how it is worked. `view.h` chooses the
  painting and what lies in it, `names.h` is the words commands are built from, `text.h` fits
  the game's words to the dial, and `journal.h` is what is kept on the card. Its pack has its
  own build (`prepare-pack`, which `tools/pack` runs) and is 55 MB, nearly all paintings.
  `README.md` there is the artwork's catalogue, and `IMPLEMENTATION-PLAN.md` the first plan.
- `web/`: the console's own page, shown while no game is running (`src/main.jsx`, on the
  kit, with its made-up states in `src/mock.js`), and `table.js`, which every
  page uses to join the table and talk to the knob (`web/table/` is what it is split into). `web/kit/` is the kit every page is to be
  built on (`docs/look-and-feel.md`): one stylesheet and React components, served with React
  at `/kit/` from `console.pack` in every game. `web/kit/index.js` is what it offers a page,
  `web/kit/worst.js` the worst table, and `web/specimen.jsx` the page that shows it all.
  `vite.page.js` at the top is how every page is built, in one npm workspace.
- `storage/README.md`: what is on the card, and what a pack is.
- `docs/design-notes.md`: the prototype's notes, with the ideas not yet tried.
- `BACKLOG.md`: what the move from the prototype left unfinished.

The prototype is the sibling repository `../would-i-lie-to-yule`. The owner retired it on
2026-12-12: its tracked files are read-only and nothing there is to be changed. The copies here
are the masters. Its board knowledge is now in `os/`, except the access point's settings
(`BACKLOG.md`).

## Commands

Every host test is built and run by one command, which prints nothing and exits 0 when they
all pass. It needs wasi-sdk (below) and WAMR's source, which `idf.py reconfigure` in `os/`
fetches into `os/managed_components/`:

    tools/test

`tools/pre-commit` runs it before every commit, on what is staged, once linked into a clone
(its header says how; this one has it since 2026-12-15). It adds about 20 seconds to a commit.

`tools/screens <folder>` draws each of the navigator's pages and each of the games' dial screens
into the folder as a `.bmp` picture, so the screens can be looked at without a knob.

`tools/look <folder>` photographs the firmware's own pages (`os/main/*.html`) on a phone and on
a computer, for a usual knob and for the longest and oddest answers a knob can give. With
`KNOB=http://pass-the-knob.local` it photographs a knob's pages with its own data.

`tools/show <picture>` puts a picture on the knob's dev page, to be judged on the real screen,
and `tools/show --clear <name>` takes it away. `tools/font-specimen <Roboto's .ttf> <folder>`
draws text at trial sizes for it, and needs Pillow, which `/usr/bin/python3` has.

`tools/pack <game>` makes `build/packs/<game>.pack`, and `tools/pack console` the console's
pages. An `art.png` in the game's folder, or in `web/` for the console, becomes the pack's
picture (`tools/art`). `tools/sim` then runs the engine and those packs on this computer: the knob's screen is
at http://localhost:8080/dial and each browser tab at http://localhost:8080/ is a phone. Try a
change there before it goes to the knob. `tools/monkey` plays every game in those packs at
random, with phones, big screens and power cuts, checks what must always hold
(`tools/monkey.cpp` lists it), and prints what didn't with a seed that plays it again
(`--seed <n> --trace`). Twenty runs take about 40 seconds. `tools/playtest/run --game <name>`
has a table of invented people, each played by Claude, meet a game on phones and the knob in
`tools/sim`, and writes a report of what confused or pleased them (`tools/playtest/README.md`). `tools/push <game>`, `tools/push console` and
`tools/push firmware` send one to a knob on the home network that runs a development build.

Every page's package is in one npm workspace: `npm ci` at the top of the repository, once.
Every page is on the kit. From its folder (`web/` and every game's `web/`): `npm run dev`, with `?mock=<name>` for one
of its made-up states (`src/mock.js`), which a built page takes too. Yule's page reads the
host's greeting from `VITE_GREETING` in `games/yule/web/.env.local`, which is not in git, so a
pack built without that file has no greeting.

The OS, from `os/`, after `. ~/esp/esp-idf/export.sh`: `idf.py build`, then
`idf.py -p /dev/cu.usbmodem<n> flash monitor`. The flash checks the chip is an ESP32-S3.
The knob's settings are all at `/config` (`config.cpp`): the home network, the screen's way up
and brightness, the firmware's address, and "Forget everything", which erases every setting
and leaves the knob as it was when new. On a knob with a home network saved the page needs the
key that `Board::config_link()` puts in its address, and the only way to get that is to scan
the settings code, which is a page on the knob's screen while nobody is about. So nothing can be changed from
this computer alone: someone holding the knob scans the code, and can then read out the eight
characters after `k=` if a change is to be posted from here. The exception is a development
build (`CONFIG_KNOB_DEV`, on in `sdkconfig.defaults`), which needs no key and says so on
`/config` and `/log`.

To update the knob without USB: serve the build (`python3 -m http.server 8000` in `os/build`),
scan the settings code, set the firmware's address on that page
(`http://<this computer>:8000/knob-os.bin`) and press "Save, and update now". From this
computer, with the knob on the home network: `curl http://pass-the-knob.local/log` reads its
log, and posting `{"key": "<key>", "go": true}` to `/config` starts the update. Wi-Fi names and
passwords are kept in the knob's settings, never in the repository. A firmware that fails
before `config::start()`, which comes after the first screen is drawn, is rolled back at the
next start.

The second chip's firmware, from `os/esp32/`: `idf.py build`. It runs a WPA2 access point,
"Pass the Knob ESP32", whose password is in `os/esp32/sdkconfig.secrets` (not in git; the build
stops without it). Join it and upload at http://192.168.4.1/, or
`curl --data-binary @build/knob-esp32.bin http://192.168.4.1/update`. Every firmware put on it
must keep that update page, or the next change needs the plug turned over and
`idf.py -p /dev/cu.usbserial-<n> -b 460800 flash`. A firmware that fails before its update page
is up is rolled back at the next boot.

Through the S3, with no Wi-Fi to join: `curl -4 http://pass-the-knob.local/esp32/log` is the
second chip's log, and a development build of Knob OS replaces its firmware with
`curl -4 --data-binary @os/esp32/build/knob-esp32.bin http://pass-the-knob.local/esp32/update`.

A development build lists the card's files at `/card`, a line each with its size, and
`/card/<path>` is that file. `curl -X DELETE` on one removes it, or a folder with all that is
in it, and on `/card` alone everything on the card. The card as it was on 2026-12-13, with the 420 MB of demo files
it shipped with, is backed up outside the repository in `~/esp/backups/knob-sd-card-2026-12-13/`.

From this computer, look the knob up with IPv4 only (`curl -4`), or use its address: a plain
lookup of `pass-the-knob.local` also asks for an IPv6 address, which the knob hasn't, and the
Mac waits five seconds for it every time. Opening the knob's USB port to read its console
restarts the knob.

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
- **All of the knob's configuration is done from a phone, at `/config`** (2026-12-12). The knob
  has no settings screens. Why: the phone has the keyboard and the browser, and settings
  screens on the knob would be a lot of work for a worse result.
- **The factory reset is a page on the knob, the one thing it changes by itself** (owner,
  2026-12-12): a page of the navigator's, the last but for the About page. It takes two taps, a twist left and a twist right,
  the instruction changes at each, and a wrong action cancels the whole thing. It is also on
  `/config`. Why: a knob whose Wi-Fi settings are wrong, or whose owner has no phone to hand,
  must still be able to start again, and it must not happen by accident.
- **The navigator is a game** (2026-12-12): the welcome and joining screens, the menu of games
  and starting one use the same interface a game uses. It is compiled into the firmware, not
  loaded from the card. Why: a clean knob with a blank card must still show its welcome.
- **Joining is two codes with an instruction between** (2026-12-12), the same for the first
  set-up and for every player: the Wi-Fi code; then, the moment a phone joins, a page of
  instructions; then a twist to the code for the landing page. No captive portal. Why: on
  2026-12-11 people scanned the Wi-Fi code and then did not scan the page's code.
- **A knob plays without ever joining a home network** (owner, 2026-12-12). On its own Wi-Fi
  it always offers the code for its page, and the settings code after it. A home network is
  only for fetching updates and for reading the knob's log from a computer. Why: the knob
  should play anywhere, straight out of the box. The settings code is in the round only while
  nobody is about (below).
- **The knob never shows or names the home network** (owner, 2026-12-13). The only Wi-Fi code
  is for the knob's own access point, and the home network's name is not passed to the engine.
  Why: anyone in the room can see the screen, so it would hand out the home network.
- **On a home network** the screen shows only the code for the page. A knob whose saved home
  network can't be joined is its own Wi-Fi, and its codes lead to the same page.
- **Permission to configure is a key in the config code** (2026-12-12): the code the knob shows
  for `/config` carries a key that changes each time, so whoever can see the screen may
  configure it. A knob with no home network saved needs no key. Its code carries one all the
  same, so the page opened from it goes on working once a network is saved. Why: anyone on the network can
  open the page, and the hold with a five-minute window was a stand-in.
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
- **The two chips talk over their serial link at 4 megabaud** (owner, 2026-12-14), as a small
  network made by Espressif's `eppp_link`, with everything on it going by TCP. Why: it was clean
  at 5 megabaud when measured (`docs/design-notes.md`), the gain from 4 to 5 is small, and
  a chip with busier interrupts than it had then needs the room. The second chip serving
  phones is in `BACKLOG.md`.
- **Each chip has its own version, and both About pages show both, with each chip's address**
  (owner, 2026-12-14, who asked whether one version flashed to both would be easier and was
  offered this instead). Why: the second chip changes rarely, the S3 is built many times a day,
  and each flash of the second chip risks the update page that saves turning the USB plug over.
  A release may still stamp both with its own number. The second chip says its version and
  address in its own words at its `/about`, and the S3 asks for them when a page is shown.
- **Selfies** (owner, 2026-12-14; built the same day, engine 0.11.0, `engine/faces.h`): a
  picture a player takes for their seat, shown on leaderboards, players' pages, handovers and
  nudges, not cropped for the dial. It is kept in a `tmp/` folder on the card, where a game's
  state for carrying on after a power cut goes too, and which is cleared when carrying on is
  declined. The marshal can take one away. On the dial later. It goes on the Christmas 2026
  knobs.
  - The phone makes a square JPEG of 256 pixels and sends it over its WebSocket. The knob
    keeps it as it came, never decodes it, and serves it at `/face/<name>`. The file's name
    is a hash of its bytes. Why: only browsers show it, so the engine needs no JPEG decoder;
    and a seat that moves when another is taken away keeps its picture, while a browser may
    keep a picture for good. These were the builder's choices, proposed in `BACKLOG.md`
    before and not agreed, so they are the owner's to overrule.
  - `web/table.js` draws people: `face()` and `person()`, with initials on a colour for
    someone with no selfie, and `leaderboard()` uses them, so a game's page has faces by
    using those. A page fetches the faces it lacks one at a time. Why: as plain pictures,
    twelve phones asking for twelve each at once had most refused (measured 2026-12-14).
  - The phone keeps its own selfie and sends it with a seat it has just taken. One the
    marshal takes away is forgotten by the phone too, so it doesn't come back.
  - The marshal sends one for someone with no phone, from their row in the marshal's
    controls or as they are seated on the console's page.
- **The big screen's lobby is a place to have some fun** (owner, 2026-12-15; built the same
  day, engine 0.16.0, Knob OS 0.28.0, `web/kit/Lobby.jsx`). Everyone at the table is a
  portrait with their name as a caption, and they wander about while they wait. A phone can
  shout or think something, which is a speech or a thought bubble that goes about with its
  portrait for 20 seconds. Someone whose page is closed is asleep, with "Zzz". "Stop being
  the big screen" is at the foot of the screen. `BACKLOG.md` says what it still lacks.
  - "Portrait" means the person: the selfie stays square. The phone makes two squares, of
    256 and 512 pixels, and sends both in one message. Why (owner): phones have the power to
    and the knob hasn't, and the pictures take no memory on the knob, which serves them from
    the card. The larger is `big-<name>` beside the selfie (`engine/faces.h`), a big screen
    asks for it once, and shows the selfie where there is none.
  - A shout goes from the phone to the knob to the big screens, is cut to 40 characters, is
    one in two seconds from a seat, and is never kept (`shout` in `engine/table.h`). A nudge
    is shown to the room too, as its giver's words. These were the builder's choices.
  - The joining codes stay still at the left and nobody wanders over them. The evening's
    medals go under them.
  - A big screen is suggested and never needed (owner). "What next" and Help say it is best
    joined first, and that every game plays without one. The marshal's page says how to add
    one while there is none, with "Not now" to put that away, and Help says how to get it
    onto a television. Pages are told how many big screens there are (`screens`).
- **Every page and every dial screen has one look and feel, from one kit** (owner, 2026-12-15;
  steps 1 to 5 of 8 built, the plan is `docs/look-and-feel.md`). Phones, big screens and the knob show
  people, what players put in, the game's own words, leaderboards, turns, hand-offs,
  disputes, countdowns and go-aheads the same way in every game, from shared components and
  one stylesheet. Every interaction that two games have belongs to the kit, not to a game.
  Game play comes first: a game may draw what its play needs, such as a selfie on a horse's
  rider. Leaderboards are the engine's and never differ. Why: each game had grown its own
  stylesheet, palette and dial layout, a shared helper squeezed names to a letter a line in
  Starts With…'s marking, and people given a knob for Christmas 2026 will have nobody there
  to explain a new layout for each game.
  - **A nudge is the kit's, in every game and in the lobby** (owner, 2026-12-15; built the
    same day, `web/kit/Nudge.jsx`). The kit has plain taunts, which the builder made up and
    the owner has not read, and a game adds its own, as Yule does. Why: the owner asked for
    it when Yule's page moved to the kit with the nudge still its own.
  - **Every page is React** (owner, 2026-12-15), as the prototype's was. Why: the owner ruled
    it for the prototype and only Yule's page came over that way.
  - **Yule is restyled with the rest** (owner, 2026-12-15). The rule of 2026-12-13 that it
    look as the prototype did is withdrawn: it was made to stop styles drifting while the OS
    and engine were written. Its game play, turns, nudges and hidden reveal panels stay, and
    the prototype's `firmware/yule.h` and `web/src/` are still the reference for those.
  - **A name is at most 16 characters** (owner, 2026-12-15; it was 32), and where it still
    doesn't fit it is cut with "…" beside the person's face.
  - **A big screen is never held to a size**: its type follows the screen, with no cap, so
    it is the same picture on a 55-inch television.
  - **A big screen has a Full chip at its top right** (owner, 2026-12-15, after Casa Mia's
    Camera Commander): small and quiet, a `.command-chip`, gold while the page has the whole
    screen. On an iPad the title and the lobby make room for Safari's own X.
  - **An iPad or iPhone big screen is best on the Home Screen** (owner, 2026-12-15, who
    tried it): opened from its icon it has no Safari, no X and no need for Full. The lobby
    shows an iPad how, but not while it is full, where Safari's bar and its Share are
    hidden, and "Got it" puts it away until a reload (`HomeScreen` in `web/kit/Lobby.jsx`).
    Why: a hint put away for good gets one chance, which is rarely taken that second.
    Opened from its icon, the lobby has no "Stop being the big screen" (owner): it didn't
    work there, and that icon is only ever the big screen.
    The icon (`web/kit/icon.svg`) is our own drawing of the knob face on, after Waveshare's
    blue case, whose photographs are theirs. Every page's head names it and the manifest
    (`vite.page.js`), which opens the icon at `/?big-screen`.
  - **A phone or tablet on its side is two panes** (owner, 2026-12-15): the play at the left
    and the kit's parts at the right, each scrolling on its own, from landscape at 40em wide
    (`useWide()` in `web/kit/Page.jsx`, which marks the page `panes`). Upright is one column
    as before. Play that wants the whole screen says `alone`: a race and a Trivia question
    do. Why: a landscape iPad used a third of its width, and a landscape iPhone showed one
    Trivia answer of four.
  - **The kit is the system's, and what is shared is what exists with no game** (owner,
    2026-12-15): joining, selfies, the marshal, options, the big screen's lobby, scores and
    leaderboards, go-aheads and hand-offs. A game's pages take those from it and never make
    their own.
  - **Play is the game's own** (owner, 2026-12-15). What a game shows while it is played has
    the game's personality, on its pages and on the dial: the horse race and Ravenous Raptors
    must not look alike in play, though their scores pages are the same. Noughts and crosses
    is a throwaway that ships as an exemplar, is played on the knob alone, and stays as it
    is. The dial's kit holds only what is truly the same between games, such as a hand-over
    and the instructions for a twist and a tap or a swipe and a tap.
  - **One copy of React and the kit, served by the system, not carried in each pack** (owner,
    2026-12-15). Why: every knob has the system, which is where they belong.
  - **Each of the system's pages has a plain one in the firmware and a React one on the
    card, under one contract** (owner, 2026-12-15, who first ruled them card-only and
    revised it the same day): settings, About, Help and the landing page. Whatever one can
    do or show, the other can, so a plain page that takes a network's name and password is
    matched by a React page that does the same more pleasantly. The knob serves the card's
    page, and the firmware's where the card hasn't that page or its page can't do what is
    needed. A difference of versions alone is no reason. The React pages, React and the kit
    are in `console.pack`. Why: a knob whose card can't be read can still be set up and
    recovered. This sharpens the ruling of 2026-12-13 below, where the card's page was
    called a skin.
- **A game pack is fetched from an address, as the firmware is** (owner, 2026-12-13), and while
  the console is in development a build may accept changes without the key, so a new pack or
  firmware can be sent from the computer with nobody scanning a code. Why: getting a game onto
  the knob must not be a chore. That build must not leave the house (`BACKLOG.md`).
- **A factory reset clears what the knob has learnt, not what it was given** (owner,
  2026-12-13): Wi-Fi, settings, statistics and saved states go. The OS, the engine and the
  games on the card stay, so a reset knob comes up on its own Wi-Fi with every game playable.
  Why: a reset is for a knob whose settings are wrong, and fetching the games again would need
  the very network it has just forgotten.
- **Whatever a game keeps on the card goes in `state/`** (2026-12-13), and a factory reset
  deletes that folder and nothing else on the card. A game keeps a file with `knob::save()`
  and reads it with `knob::load()`, in `state/<game>/` (engine 0.4.0). The saved log is kept
  across a reset. Why: the
  reset must not need to know each game, and the log from before a reset is the one wanted
  when the reset was the cure for a fault.
- **The games are a level of their own** (owner, 2026-12-13). The round has one page for
  them, with a picture, and a tap opens it: one page for each game, with its picture, name and
  description. A hold goes back up. A game leaves for the menu on a hold too, where it has no
  other use for one. Pages are marked by dots while there are fewer than eight and by a ring
  round the edge from eight. Why: the round stays short however many games are on the card.
- **A clean knob shows its welcome and "What next", and nothing else** (owner, 2026-12-13):
  "What next" is the knob's first instructions, read a step at a time (`engine/guide.h`), and
  the rest of the round appears once they are accepted. That is kept in `state/` on the card,
  so it survives a restart and a factory reset brings the instructions back. The landing page
  has a prominent Help button, and `/help` is those instructions and the rest of how the knob
  is used; it can be skinned as the settings page can. The owner approves the words of both.
  Why: a knob straight after a factory reset gave no idea what to do with it.
- **The welcome has no page marks of its own, but is counted in the others'** (owner,
  2026-12-13, after trying it uncounted on the knob). Why: marks on a welcome with a picture
  spoil it, and with the welcome uncounted nothing on the next page showed there was a page to
  twist back to.
- **A welcome may leave the knob's own words off** (owner, 2026-12-13): a checkbox at
  `/config`, kept as `welcome/bare`, removes "Pass the Knob" and "Twist the knob to begin".
  Why: some welcome pictures collide with the words.
- **Every page that takes a picture has one** (owner, 2026-12-13): a pack's `art` file, a whole
  screen, or else a placeholder the engine paints from the game's name (`engine/picture.h`).
  The games' own page takes its picture from `console.pack`. The engine darkens any picture
  towards the bottom so the words can be read on it.
- **The table gathers first, then whoever holds the knob chooses the game** (owner,
  2026-12-13). A game says who it is for in its pack's `players` file. The knob never prevents
  a game: if the table is the wrong size it objects once, before the game starts, and a second
  tap plays all the same. Why: the table knows better than the knob whether a game will work.
- **The round of pages follows who is about** (owner, 2026-12-13): resting, arriving, gathering
  and picked, as `engine/navigator.h` lists them. The welcome comes first at power-up, and goes
  once someone sits down. The settings code and the factory reset are there only with nobody at
  the table and no page open. "About" is counted in phones with the knob's page open, not
  phones on its Wi-Fi. Why: a knob being passed round must not offer a reset; joining the Wi-Fi
  is how the settings code is reached, and phones rejoin an open Wi-Fi they remember; an
  iPhone's page closes when its screen locks, so seats count as well as pages.
- **The first at the table may pick the game on their phone** (owner, 2026-12-13). The knob
  then offers only that game in place of the games, whoever holds it starts it, and the pick
  is used up when a game is played. Otherwise the knob chooses, as above.
- **The table empties after ten minutes with no page open** (owner, 2026-12-13), never under a
  running game, and the knob goes back to its welcome. Why: people who have gone home must stop
  counting, and the settings code and the reset must come back.
- **A big screen is a connection that is nobody** (owner, 2026-12-13): a television, a cast tab
  or an iPad for the room to watch, chosen on the console's page or opened at `/?big-screen`.
  It takes no seat and counts for nothing in the round above, so one left on doesn't keep the
  table full. A game tells big screens as seat -2, and until it does they see what a phone with
  no seat sees, so every game works on one. The pages call it "the big screen" and the code
  `display`, because "screen" there is the knob's own. Why: a leaderboard, a picture or a shared
  board on a television matters to how usable the knob is, and a game for people with no phones
  needs nothing else.
  - **While a big screen is open, the knob's round has no joining codes** (owner, 2026-12-15;
    built the same day, engine 0.15.1, `engine/navigator.h`): the big screen shows them, and
    the knob is only for choosing the game. They come back when the last big screen's
    connection goes, and the marshal can still put them on the knob. Why: the whole room joins
    at once, and only whoever held the knob could scan it in the playtests of 2026-12-14.
- **The firmware's own pages are plain but good-looking, and the card may skin them** (owner,
  2026-12-13). The settings page is built in (`os/main/settings.html`), and a skin in the
  console's pack, `web/config/`, replaces it; `/config?plain` is always the firmware's, so a
  broken skin can't shut anyone out. Both use the same data (`os/main/settings.h`). The
  phones' landing page, the games' picture and the welcome follow the same pattern. Why: a knob
  with a blank card must work and look presentable, and a card can then make it lovely.
- **Every player's page ends with the maker's line, and the knob has an About page** (owner,
  2026-12-13): "Made with a heart by @gazoodle, (c) 2026 GPLv3", put there by `web/table.js`
  so every game's page has it, and never on a big screen. `/about` shows the firmware's and
  the engine's versions (`engine/version.h`), the games on the card, the card's free space and
  the battery, and can be skinned as the settings page can. The knob's own About page is the
  last of its round (owner, 2026-12-13), after the factory reset and there only when they are:
  the same facts as `/about` and the maker's line, with a red heart drawn in it.
- **The engine's fonts are Roboto at 12, 14, 16, 20, 26, 30, 36, 40, 48, 64 and 96 pixels** (owner,
  2026-12-13, chosen on the knob's own screen): 10 is too small to read, 12 is the smallest
  that is, and 14 suits a long description. A game names a font by its number, which never
  changes meaning, so a new one goes on the end of the list (`games/sdk/knob.h`,
  `engine/wasm_game.cpp`). `tools/make_font.py` keeps the fonts already drawn and draws only
  new ones. Why: 18 and 24 were left out as too close to 20 and 26, which Yule and the
  navigator are laid out with.
  - **Beyond ASCII, every font has the letters of every European language written in the
    Latin alphabet, and ten emoji** (owner, 2026-12-15; engine 0.14.1): Latin-1 and Latin
    Extended-A, Romanian's ș and ț, curly quotes and dashes, a bullet and €, from Roboto, and
    ❤ ⭐ ✔ ❌ 🎵 ❄ 🎄 🎁 🏆 😀 from Noto Emoji. The owner asked for £ and "a handful of emojis"
    for Trivia, and the builder chose the ten. Then the owner ruled that accents stay. Why:
    dropping an accent misspells the word, which is disrespectful to a native speaker, and at
    least one family a knob goes to has one; it looks awful; and it doesn't teach children
    that spellings differ. Curly quotes are there because an iPhone types "O’Brien" with one.
    Text is UTF-8, and a character no font has, such as Greek or Cyrillic, is one '?'.
    `tools/make_font.py`'s `EXTRA` is the list, and it writes the table the engine looks
    characters up in. A new one goes on its end, and only what is new is drawn. Emoji are
    drawn in one colour at 0.8 of the font's size, and ❤ as the solid heart of the suit of
    cards, because Noto Emoji's red heart is striped. The fonts take 1.6 MB of flash.
- **The knob has a dev page** (owner, 2026-12-13): the last page of its round whenever the
  card's `dev/` folder holds a picture, each a whole screen shown with nothing drawn on it,
  and a tap goes to the next. A development build takes them at `/card/dev/<name>`. Why:
  something that has to be judged on the real screen, such as a font's size, should get there
  in one command, with no firmware change.
- **Push to the development knob without asking** (owner, 2026-12-13): while the knob runs a
  development build, `tools/push` a firmware or a pack whenever the work needs it. Commits and
  anything else that leaves the machine are still asked for. Why: asking before every push
  slowed the work, and each was approved anyway.
- **A page is not done until its pictures have been looked at** (owner, 2026-12-13): every
  case from `tools/look` at both widths for a firmware page, `tools/screens` for the knob's
  screen, and after a push the knob's own page with its own data. A new field or a new page
  adds its longest and its missing value to the cases in `tools/look`. Why: the About page
  went to the knob with a label broken in two, an empty bar and a diagnostic sentence for the
  battery, because it had been checked once against made-up data that was all short.
- **A fact shown in two places is put into words once** (owner, 2026-12-13). The firmware makes
  the About page's words (`engine::About`, `config::card()`, `battery::power()`), and the
  knob's screen and the browser both show them. Why: the two About pages were built
  separately and disagreed.
- **The knob's own Wi-Fi takes twelve phones** (owner, 2026-12-13), as many as the table seats.
  The chip allows 15. The web server's sockets are the tighter limit (`BACKLOG.md`).
- **A knob can be given its own welcome** (owner, 2026-12-13): words and a picture, set at
  `/config` and kept in `welcome/` on the card, so a factory reset keeps them. Why: knobs given
  to friends as presents.
- **Track the Colossal Cave artwork, including its full-resolution masters and previews**
  (owner, 2026-12-13). Start knob integration from the
  [artwork handover](games/colossal-cave/README.md).
- **The horse race** (owner, 2026-12-13): a game a six-year-old can play with the adults.
  - Whoever holds the knob always has a horse, needs no phone, and scores as everyone else does.
  - A stride counts only on the other side from the last. A phone has a left and a right
    button, and the knob is twisted left, then right, then left. Why: plain tapping rewards
    four fingers on the glass, and a child would spin the knob one way like crazy.
  - Everyone is named on the landing page as usual. The knob's rider is whoever the first at
    the table says is holding the knob, on the console's page (scores, below).
  - A race has at least three horses. The knob makes up the number with horses of its own,
    which run at a random pace, so one person can play on the knob alone.
  - The knob's stride is longer than a phone's, as a handicap, and that and the other numbers
    at the top of `games/horserace/game.h` are to be tuned with the real child.
  - **Hurdles** (owner, 2026-12-13 and 2026-12-14, built 2026-12-14): a horse that reaches one stops
    there until its rider jumps, by pressing both buttons at once on a phone, both triggers on
    a controller, or tapping the knob. None in the first race of a cup. Why: a six-year-old
    can see what went wrong and what to do.
  - A controller rides a horse of its own (owner, 2026-12-14): LT and RT are its left and right.
- **Ravenous Raptors** (owner, 2026-12-13): the game is played on the big screen, and the
  phones and the knob are only what it is played with. A pen takes six raptors to start with,
  and more may be tried later. A lean over the fence is a step the player takes, not a chance.
  Why: six will work better at first, and a child needs to see what a press did.
- **Colossal Cave** (owner, 2026-12-13, after two rounds of its dial with Codex):
  - The room has two lists, Move and Interact, and a swipe left or right changes between
    them. Why: as tabs to tap they were 3 mm high, and a tap beside them walked into a room.
  - A way out is called by its compass direction where it has one, with the room's name under
    it once the player has been there.
  - A thing is chosen first, in the room or in the inventory, and then what to do with it.
    The same verbs are offered for every thing, so the list gives no puzzle away.
  - A thing lying in a room keeps its place while the player stays there.
  - The room shows the start of the game's words at 14 pixels, cut at a word, and the full
    text keeps the game's paragraphs. A swipe up or down reads on by a page.
  - A magic word the game has said, or the player has typed, is offered as an action from
    then on. A phone at the table can type a command, and so can the dial, a letter at a time.
  - The adventure is kept on the card after every command, and starting the game again
    offers Continue or a new one. What is kept is the seed and the commands, played again
    (`games/colossal-cave/journal.h`). Why: nothing of the game's insides is saved, so a new
    build can read an old save, and it is exact even in the middle of a question.
  - The card was cleared of everything on 2026-12-13, the demo files it shipped with
    included, to make room. Its backup is where the paragraph above on `/card` says.
- **Scores and leaderboards are engine support, not each game's own** (owner, 2026-12-13;
  built the same day, `engine/scores.h`). There is a leaderboard for each game and one for
  the evening across games. The engine draws a standard one on the dial and `web/table.js`
  shows one on phones and big screens. Whoever holds the knob has a place on them too, though
  they have no phone: the first at the table names them on the console's page, once for the
  evening. Why: three games each kept their own scores, and only the engine can keep an
  evening's.
  - The evening is ranked by medals, a gold, a silver and a bronze for each finished game,
    because one game's points don't compare with another's. It is a page in the knob's round
    and on the console's page, and it goes when the table empties.
  - An entrant a game makes up, such as the horse race's spare horses, is on the game's
    leaderboard and wins no medal.
  - A finished game is a horse race cup, Yule's final scores or a round of Ravenous Raptors.
    Tic-tac-toe gives no medals.
  - A game may keep its own look, as Yule does.
- **Colossal Cave is hidden** (owner, 2026-12-14): its pack has a `hidden` file, so a knob
  leaves it out of its games, and `tools/sim` shows it all the same. Why: it is too hard to
  play as it is, there is no time to mend it before Christmas 2026, and it can only be mended
  where it can be played.
- **The games come in the order their packs give** (owner, 2026-12-14): an `order` file in each
  pack, lowest first. Yule, then the horse race and Ravenous Raptors, then Round the Houses,
  Starts With… and tic-tac-toe. Why: Yule was enjoyed by eight people on 2026-12-11, and the
  horse race and Raptors by four adults and a six-year-old, so a new knob should open with the
  games that are known to work at a table. Before this, the order was the packs' file names,
  which put Round the Houses first and Yule last.
- **The describing game** (owner, 2026-12-14; built the same day as `games/describe/`. The
  owner named it Round the Houses on 2026-12-14, the phrase for talking about a thing without
  getting to it, after a search found only a children's board game of 1984 under that name;
  its folder and pack stay `describe`. "What's on the Knob" was turned down as too like the
  describing games "Who's in the Bag?" and "It's in the Bag!". The owner approved its lists on
  2026-12-14):
  - The words come at random, and one that has been out doesn't come again until all have,
    from one game and one evening to the next (owner, 2026-12-14). Every word shown counts as
    out: guessed, skipped, lost to a foul, or showing when the time ran out. A knob switched
    off in the middle of a turn may deal that turn's words again, and that is accepted. Why:
    picking at random alone repeats three or four words in a game of 80 from 868.
  - Teams of two, played on the knob alone. The describer holds the knob, which shows a
    famous person, a place or a thing, and describes it to their partner without saying it.
  - A turn is 60 seconds and as many things as fit. A correct guess is a point, and the
    describer may bail on one thing a turn.
  - After a turn the knob goes to the partner for theirs, and then to the next team. A round
    is one go each. The rounds go on until the table has had enough and ends the game.
  - Nobody is ever in a team of three. The game is in pairs only when everyone playing has a
    partner, and it then needs two pairs. Otherwise it is each for themselves (below).
  - **Each for themselves, with a quizmaster** (owner, 2026-12-14, built the same day): an odd
    table always plays this way, and an even one of four or more may, by not all pairing up.
    One person is quizmaster for a round: they keep the knob and describe to each of the
    others in turn, 60 seconds apiece. Then the next person is quizmaster. A guesser scores
    what they get, and the quizmaster scores the average of their round's turns. Three is the
    fewest. Medals go to people. Why: three couldn't play at all, and at five or seven one
    person sat out the whole game. The quizmaster rotates and is paid the average so that
    nobody is left with no score and describing well is rewarded.
  - The average is rounded to the nearest point, because the engine's scores are whole
    numbers (`BACKLOG.md`).
  - Anyone may sit a game out, and the first at the table may sit anyone out. Why: once
    everyone at the table plays, someone seated by mistake or gone home would be handed the
    knob as quizmaster.
  - Pairs are chosen by the people themselves, as they sit together, or by the first at the
    table.
  - The describer judges. Optionally a random person from another team adjudicates: they
    confirm each correct answer and call a foul when the word is said.
  - Teams are ranked, and both of a pair get the same medal.
  - The lists are 250 to 500 each of people, places and things, with an easier set for
    children, so a seat has an optional age (`age` in `engine/table.h`). A pair with anyone
    under 12 in it has the easier words. Words keep their accents (Pelé), as the dial's fonts
    have them (2026-12-15).
  - The big screen shows the leaderboard, the team, the describer, the countdown and whether
    the bail is still there, and never the word while a turn is played. Once the turn is over
    it may show the last word (owner, 2026-12-14), as the phones do; `tools/monkey` checks both.
  - Engine support, because other games may want it (engine 0.6.0): the first at the table
    adds people who have no phone, by name; and a game may ask for the knob to be passed to
    someone (`knob::pass()`), which is confirmed with a tap when they have it. The first at
    the table is someone the engine treats a little differently: `knob::host` to a game.
  - A seat is never given up, so someone seated by mistake stays until the table empties
    (`BACKLOG.md`).
- **Starts With…** (owner, 2026-12-14; built the same day as `games/startswith/`, and the
  owner approved its questions):
  - A short game unless the marshal chooses the long one (owner, 2026-12-15). Why: twelve
    rounds of eighteen is a long evening.
  - Up to 12 rounds. The knob is spun for a random letter, never the same one twice in a game
    and never Q, U, V, X, Y or Z, and every answer in the round must start with it.
  - A round has 18 questions, each under six words. There are 216 in twelve fixed sets, so a
    boy's name and a girl's name are never in the same round. Some letters have no answer to
    some questions, and that is accepted.
  - The table may choose a short game instead: up to 8 rounds of 12 questions, the first 12
    of each set.
  - Everyone has a phone and their own sheet, the same for all, written in 3 minutes (owner, 2026-12-14; it was 2½, and is still to
    be tuned in play). A box takes anything, and hints to everyone when an answer does not
    start with the letter. When the time is up the boxes can no longer be changed.
  - A point is for an answer the table judges valid and that nobody else gave.
  - Sides are only a way of scoring: any arrangement of any sizes, each person scoring for
    themselves as well. A side's score is the average of its members', so it is fractional.
    Why: with a sum the bigger side would win however badly it played.
  - Marking is a question at a time, with everyone's answers to it on the phones and the big
    screen at once (owner, 2026-12-15; built the same day). An answer stands unless a phone
    challenges it, and exact matches are paired at once, by name. A phone may say its answer
    is the same as another's. Only a challenge or such a claim comes to the knob, where the
    table's decision is a twist and a tap, and a tap alone goes on to the next question. A
    decision is put right by raising it again. Why: it was each person reading in turn with
    every answer entered on the knob, 162 taps a round for four people, and a first playtest
    got through 7 questions in 20 minutes and nobody would play again. The owner chose this
    over one tap an answer: anyone can still read theirs out, there is no ambiguity, and it
    plays as paper can't, so it uses the technology. Nothing is struck out silently, as
    before.
  - The dial shows the letter as large as it can, with a ring that starts full and empties
    with the time. The big screen shows the questions in two columns, with the names of those
    who have typed anything against each and never an answer, a bar that shortens with the
    time, and a tick for the last seconds (to be tried on a television).
  - During the game a player sees their own total and nobody else's. The leaderboard is shown
    at the end only. Why: so nobody gives up part way. The evening's medals go to people, not
    sides, and the sides' table is shown beside them.
  - A hold on the dial during a game opens a menu (carry on, end the round, end the game,
    leave), the game's own until the engine has one for every game (below).
  - It needed nothing new from the engine: the sides are the game's own, and the leaderboard
    is held back by not reporting scores until the end. The letter is drawn at 96 pixels,
    the largest font there is; a 128-pixel one is in `BACKLOG.md`.
- **Trivia** (owner, 2026-12-15; built the same day as `games/trivia/`, engine 0.15.0, without
  teams, which are in `BACKLOG.md`): a multiple-choice quiz for the
  Christmas 2026 knobs, two or more players, each for themselves or in teams, the big screen
  optional. The owner chose its name, who picks the category, famous quotes, no go-aheads
  between questions and a pause. The rest was proposed by the builder in the same discussion
  and not objected to, so it is the owner's to overrule.
  - Everyone is asked the same question at once, on the phones, the big screen and the dial,
    and has 20 seconds (to be tuned), which ends early when everyone has answered. The big
    screen shows who has answered and never what.
  - Four answers, one right. Why: a controller's A, B, X and Y are the four, a phone has them
    in a 2 by 2 grid, and the dial shows one at a time to twist through. Five wrong answers to
    a question would mostly be filler that gives the right one away. True or false is a
    question with two.
  - A right answer is a point, with no bonus for speed. Why: it would punish the child on the
    knob and anyone who reads slowly. Teams are scored as Starts With…'s sides are, by the
    average of their members, and medals go to people.
  - The category is picked by each person in turn round the table, on their phone, or on the
    knob when they have no phone, from every category that has had no round in the game, in
    a random order (owner, 2026-12-15; it was six of them at random, and the owner asked
    where the rest were). The order is random so that the first shown is not the one
    always picked. Why: everyone
    knows when their turn comes, and a child gets theirs.
  - A game is 10, 20 or 40 questions, chosen by the marshal.
  - No go-ahead between questions. Anyone may pause the game for a break, and it waits until
    everyone is ready again, so it waits for whoever went. A pause takes effect after the
    current question, so a question can't be looked up during one. The pause belongs to the
    engine, beside its countdown (`engine/countdown.h`), so every timed game has it.
  - A child plays on the knob or on a controller the marshal gives their seat. Their choice
    can be seen as they twist, and that is accepted.
  - Quotes are famous ones, asked as categories of the same format ("Who said it?", "Finish
    the line"), not a game of their own.
  - The questions are files on the card, a category each: the question, its right answer and
    three wrong ones, which are shuffled when asked, with a tag for questions that suit
    children. A table with anyone under 12 gets more of those. A question doesn't come again
    until all have been asked, across evenings, as Round the Houses' words don't. A test keeps
    an answer short enough for the dial. Every question is checked for fact and approved by
    the owner. Why: a quiz with a wrong answer in it is argued about all evening.
  - It is one game, not a platform for other quiz formats. A money-ladder quiz or a survey
    game would be a game of its own reading the same files. Its name, look and questions are
    our own, after no television quiz.
  - **As built, the builder's choices, which are the owner's to overrule:** a pick is for a
    round of 5 questions, so a game of 20 has four pickers. The right answer shows for 6
    seconds. A game is 20 questions unless the marshal chooses. A phone's answer is one press
    and can't be changed. Whoever holds the knob plays on the dial with no phone, is in the
    game from their first answer, and a question waits for the dial only if it answered the
    last one. Anyone may make the pick on the dial. A hold on the dial during a game asks for
    a break, and before and after one it leaves. The answers
    are one to a line on a phone and two by two on a big screen. It comes after Starts With…
    in the games. The marshal has no step back in it.
  - **A child's question is for a child** (owner, 2026-12-15; built the same day). A
    question of level 1 is one a seven-year-old can answer, and every general category has
    12 to 16. A table with nobody under 12 is asked none, while the category has others
    left. A table with anyone under 12 gets three in a round of five, and the phone of
    anyone who is not a child says "An easy one, for the younger players." The child's phone,
    the big screen and the dial don't say it: that was the builder's choice. Why: the owner
    met "What colour is the sky on a clear day?" and took it for a silly question, as any
    adult would who isn't told who it is for.
  - **The first 820 questions are not yet approved by the owner.** The owner added 150 more
    on 2026-12-15, in three sets on one thing each: Harry Potter, Friends, and Gavin &
    Stacey. Each of the three then got a "Fiendish" category of its own (owner, the same
    day), for a family that knows them inside out: 203 questions, all level 3, from inside
    the story only, and Harry Potter's from the books, not the films. Why a category of
    their own: mixed in, they would ambush a table that picked Friends having seen a little
    of it, and apart the table chooses its difficulty. The builder wrote them, and each
    `check` says where the fact was found. A question is known by its line in its file (HP3,
    F9, GS17), which is how the owner sends one back for more research: so a question is
    never deleted or moved, only replaced where it lies. Of the 820, GPT and Qwen drafted 325 to the
    brief and the builder checked each; the builder wrote the other 495, and the five
    categories the brief called later ones (books, Britain, space, stories, inventions).
    `make-questions` keeps an answer to 24 characters, a question to 120, every character to
    what the dial's fonts have, and no question asked twice. `tools/test` runs it.
- **A break is the engine's** (owner, 2026-12-15, with Trivia; engine 0.15.0,
  `engine/table.h`). A phone says `pause`, or a game says it for whoever holds the knob
  (`knob::pause()`). The game looks (`knob::paused()`) when it reaches a fair place to stop
  and asks for a go-ahead from everyone, and the break is over when that is given. The kit's
  `Pause` is the button. Why: a break mid-question would let it be looked up, and only the
  game knows where its questions end. No other game uses it yet.
- **What the first playtests changed** (owner, 2026-12-14, who chose all nine from what four
  runs of `tools/playtest` found; built the same day, engine 0.11.1, Knob OS 0.22.0):
  - A big screen shows both joining codes, with the knob's Wi-Fi named, and both of the
    knob's code pages name it in words. The Wi-Fi code says "Already on it? Twist on" and
    the page's "Won't open? Twist back". The page after the Wi-Fi code counts who is at the
    table and the phones with no name given yet, not phones on the Wi-Fi. Why: only whoever
    held the knob could scan it, people scanned the page's code first, and "4 phones have
    joined" was read as everyone being in when one was. The move to that page the moment a
    phone joins stays, because it comes from the real evening of 2026-12-11.
  - A pick brings the knob to the picked game from wherever it is, but for the pass-on page.
    Why: one pick sat three twists away for nine minutes, and one was lost to a tap on the
    game being looked at.
  - A game played on the knob alone suits any table, so it never objects. Why: a table
    watching one person play is not the wrong size.
  - A swipe across the knob's pages is a twist, to the left for on. The pages still don't
    wrap. Why: three people swiped before they twisted.
  - The knob's question says what a marshal is, and in a game that asks for go-aheads it
    waits for the next of them. Why: nobody knew the word, and a seven-year-old was asked
    mid-race and tapped to agree.
  - The horse race counts a phone's strides as they are pressed and says how to gallop; the
    number by a horse is its place in a race and its points between races; and the marshal
    can end the cup from their phone between races. Why: four people pressed and could not
    tell that it worked, the cup's noughts looked like the race, and after a race the phones
    had only "I'm ready".
  - Every page is told whose phone has no page open (`away` in `engine/table.h`), and the
    marshal's controls, the console's page and a game's page on the knob say so. The marshal
    takes such a seat away between games, as before. Why: Yule dealt in someone who had left.
  - The maker's name is not a link. Why: on the knob's own Wi-Fi it led nowhere and took a
    player out of the game.
  - Tic-tac-toe is called "Noughts and crosses", as every adult called it.
- **What the Yule playtests changed** (owner, 2026-12-14, who had each finding of two more runs
  recommended on and said to build them; built the same day, engine 0.11.2, Knob OS 0.22.1):
  - On Yule's last speaker a tap opens the vote, and the twist still works. Why: "Last one.
    Turn to vote" stalled every round for a minute or two, with five holders tapping. A
    second tap on an "Open the vote" screen was tried in between and was taken, twice in one
    run, for a first tap that had failed.
  - The phone's part says "Don't tell it yet. The knob calls each of you in turn" in the
    briefing. Why: stories were told twice in two rounds of three.
  - The briefing's countdown is words, and "I've got nothing for this one" comes with "I'm
    ready" when it ends. Why: a greyed button read as one that would not press.
  - Yule's big screen names who is playing the round. Why: someone with no phone saw "story
    4 of 4" at a table of five and thought she was skipped. No seat played on the knob alone:
    too much before Christmas 2026.
  - The pass-on page leads to the games, not the Wi-Fi code, when a big screen is showing the
    codes and no phone is still to give a name. With no big screen it leads to the code as
    before, because the next person scans the knob.
  - Left as it is: the pass-on page itself.
  - Yule's big screen names who guessed right and who was fooled at the reveal: "Rowan
    guessed right. Hazel fooled Ash and Fern." (owner, 2026-12-15, who chose it from four
    wordings: "glory and shame in the same breath"). Why: "Nobody fell for it" was taken by a
    whole table, three rounds running, for a fault in the scores. The names are told to big
    screens only, and only once the bluffer is revealed. A phone's own words are unchanged.
- **Where a go-ahead is the marshal's, the knob says who it waits for, and who is not ready**
  (owner, 2026-12-15, who called both faults; engine 0.11.3, Knob OS 0.22.2). A game's
  screen says "Waiting for Priya" where it said "Ask the marshal" (`go_words()` in
  `games/sdk/knob.h`). When the marshal gives a go-ahead too soon, the knob lists who is not
  ready and says they say so on their phones, until it is touched or they are. Why: whoever
  held the knob in a playtest was the one not ready, looking at a knob that told her nothing.
- **Every game can be stopped part way, and that is the engine's job** (owner, 2026-12-14;
  built 2026-12-15, engine 0.13.0, `engine/stopping.h`): a long hold, a prompt, a twist and a
  tap. Why: the owner has had to turn the knob off and on to get out of a game. A long hold
  is 2 seconds, to be tuned on the knob (`engine/gestures.h`). It begins as an ordinary hold,
  which the game is told first, so a game that leaves on a hold has left by then. No game is
  told the long hold. `tools/monkey` checks that it leaves every game.
- **The game's time is the engine's to tell** (owner, 2026-12-15; built the same day, engine
  0.12.0, `engine/countdown.h`). A game says when its time begins and ends
  (`knob::countdown()`), and the knob posts the time left to every page each second, as a
  message of its own, and to a page as it loads. The kit's `Countdown` shows it. A game puts
  no time in what it tells. Why: what a game last told is sent again to a page that loads
  later, so a big screen loaded again showed 1:18 while the knob showed 25 seconds. The owner
  ruled that the knob posts the time as it ticks, "then there is no ambiguity".
- **A time limit that starts on people is announced with a Get Ready** (owner, 2026-12-15;
  built the same day, engine 0.17.0, Knob OS 0.29.0, `engine/ready.h`, `GetReady` in
  `web/kit/Play.jsx`). The knob's screen and every page, phones and big screens, show "Get
  Ready", the seconds to go as a big number that pulses, and a gauge round the edge. Then
  "Go" flashes for half a second over play that has begun: it is not a beat of its own. Why:
  a new question turned up suddenly and people were in the game in a panic.
  - It is the engine's and the kit's, so no game draws its own. A game asks with
    `knob::get_ready()`, which is `knob::countdown()` with the notice before it, and says how
    long by how far ahead its time begins, 5 seconds at most.
  - 5 seconds before a horse race, a round of Ravenous Raptors and a turn of Round the
    Houses, which begins when the describer's tap has been counted down. 3 before each Trivia
    question, which nobody is shown until then. The lengths were the builder's
    recommendation, which the owner took.
  - Not Starts With… (owner: everyone is waiting for the knob to be spun), which keeps its
    whirl and its own "3, 2, 1", and not Yule's briefing.
  - Only a big screen ticks (owner: phones ticking too "would be nasty"), once its sound
    button has been pressed. The knob clicks each second and at "Go".
  - On a page the number grows by `scale` and throws a green glow that feathers out, after
    the pulsing clips in Casa Mia (owner). The dial's fonts are fixed sizes, so there the
    pulse is a step from 64 pixels to 96 for the first fifth of each second.
- **Every page holds the knob on a lease** (owner, 2026-12-15; built the same day, Knob OS
  0.26.0, `os/main/board.cpp`, `web/table.js`). The knob says a heartbeat to every page every
  5 seconds. A page that hears nothing for 12 says "Lost touch with the knob" and connects
  again. The beat carries a number that is new at each start of the knob and each time a
  pack arrives, and a page that hears a different number from its first loads itself again.
  Why: a knob that restarts closes no connection, and pages sat on a game that was gone until
  they were loaded again by hand. The heartbeat is the board's, so `tools/sim` has its own.
- **The table is kept on the card and comes back at a start** (owner, 2026-12-15; built the
  same day, engine 0.14.0, `engine/table.h`, the file `tmp/table`): seats, names, ages,
  tokens, selfies and who holds the knob. A phone that connects again is in its seat with
  nothing typed. Nobody is the marshal until the knob agrees again. The scores, the medals
  and what a game was doing are not kept: carrying a game on is still in `BACKLOG.md`. A
  table nobody returns to empties after its usual ten minutes.
- **`?player=<anything>` makes a browser tab a phone of its own** (owner, 2026-12-15,
  `web/table.js`), with its own seat, selfie and choice of being a big screen. The tab
  remembers it. Why: the owner tries a table of several players in one browser on the Mac,
  where every tab shares what the browser keeps and so was the same player.
- **The leaderboard across games is called "Today"** (owner, 2026-12-15; it was "This
  evening"), on the dial, the console's page and the help. Why: a game may be played on a
  Sunday afternoon. The code still calls it `evening`.
- **Voting a player out of a game is not built** (owner, 2026-12-15, `BACKLOG.md`). Why: only
  the marshal can hang a game, which the rules below now cover, and dropping a seat part way
  is a job in every game.
- **Games are tested by players that aren't people, before people play them** (owner,
  2026-12-14): `tools/monkey` plays at random and checks what must always hold, and
  `tools/playtest` has Claude Sonnet play invented people of different ages, attention spans
  and bents, meeting a game for the first time and again knowing it. Both pull the power out,
  as a USB plug falling out of a passed knob does. Every playtest run has a cap on model calls
  and on minutes, and one cut short says so. Why: the owner wanted the games tested for
  mistakes, comprehension, usability and fun, and a plug falling out is a fault that happens.
- **The marshal keeps the session in order** (owner, 2026-12-14; built the same day, engine
  0.7.0, `engine/table.h`): usually whoever got the evening going, not a quizmaster and not
  whoever holds the knob. The marshal takes the place of "the first at the table" wherever
  these rules say it.
  - With no marshal, a phone asks for the role and a tap on the knob confirms it. Nobody is
    the marshal until that tap, after a restart as well. Why: the first at the table was
    whichever phone said hello first, and the wrong person got it twice on 2026-12-14.
  - **Once there is a marshal, the role is theirs to give up** (owner, 2026-12-15; built the
    same day, engine 0.13.0, `engine/role.h`). The marshal hands it on at once. Anyone else's
    asking goes to the marshal's phone, and the knob plays no part. A marshal who won't is
    overruled when more than half of the people with a page open back whoever asks. A
    marshal with no page open for a minute has gone, and the knob decides. An asking nobody
    answers lapses after a minute. Why: whoever asked could be holding the knob, and their
    own tap took the role from the marshal. The minute is because an iPhone's page closes
    when its screen locks, and it is to be tuned. A real game never hangs on a stroppy
    teenager, so this must not.
  - It is a maintenance role. The marshal names whoever holds the knob, seats people with no
    phone, picks the game, puts a name right, takes a seat away and puts the joining codes
    back on the knob's screen. Their controls are in `web/table.js`, so every game's page has
    them.
  - **The marshal can abandon a game at any point** (owner, 2026-12-15; built the same day,
    engine 0.17.1, Knob OS 0.29.1): "Abandon game" in their controls, under the people, asks
    "Sure?" and then stops the game as a long hold on the knob does. Why: a game the table
    has had enough of must not need the knob. They get nothing that shows an answer or changes a score.
  - A game asks who the marshal is with `knob::marshal()` and leaves to them what one person
    must settle, such as starting it.
  - **The marshal may open `/config`, all of it** (owner, 2026-12-14, not built): their phone
    has the settings link with a key of its own, beside the one in the knob's code. Parts may
    be given a password later. Why: the marshal is usually the person who owns the knob, and
    it is a game controller, not a banking appliance.
- **Xbox controllers join over Bluetooth on the second chip** (owner, 2026-12-14; built the same
  day, the second chip's 0.4.6, engine 0.10.0):
  - BLE only, by ESP-IDF's NimBLE, with the Xbox report read by our own code. Not Bluepad32.
    Why: Bluepad32 is built on BTstack, whose licence allows only personal or non-commercial
    use, and that can't be combined with GPLv3. So a controller needs BLE: a Series X|S, or
    an Xbox One S on firmware 5 or later.
  - At most four controllers.
  - Paired from `/config`. The second chip remembers them, and a factory reset forgets them.
  - A controller works the knob, so every game can be played with one: the d-pad or left stick
    twists, A taps and B holds (`engine/pads.h`, built 2026-12-14).
  - A controller may also be a player of its own (owner, 2026-12-14, built the same day): the
    marshal gives it to a seat, usually someone seated with no phone, and a game that takes
    controllers (`pad()` in `games/sdk/knob.h`) hears it as that seat. Anywhere else it goes
    on working the knob.
  - Pairing needs legacy pairing, not Secure Connections (`os/esp32/main/pads.cpp`). Why: with
    Secure Connections the controller paired, bonded and rumbled, but went on flashing and
    sent no reports.
- **A game moves on only with the table's go-ahead** (owner, 2026-12-14; built the same day,
  engine 0.8.0, Knob OS 0.18.1). Why: in play on 2026-12-14 whoever was quickest to tap
  drove a game on before everyone was ready, which is not fair.
  - At each point where a game moves on (starting, the next race, round or turn, playing
    again) it asks the engine for a go-ahead (`knob::go_ahead()`), and no longer takes a tap
    for it. Playing itself stays on the knob: galloping, a describer's taps, marking.
  - Every phone has "I'm ready" where a go-ahead waits for everyone. One given too soon names
    and nudges those who are not ready, and takes giving a second time.
  - The marshal gives it from their phone while they have a page open, and a tap on the knob
    then gives nothing. With no marshal, or the marshal's page closed, the knob gives it with
    a tap, as games were started before.
  - The marshal can take a step back, to where the last go-ahead was given, until the points
    for it are given. A game keeps what it needs for that (`knob::Before`).
  - The engine draws who is not ready (`engine/marshal.h`) and `web/table.js` the bar at the
    top of every game's page, so a game has only to ask and to answer `go()` and `back()`.
  - Yule is still moved on by its quizmaster on the dial, and the marshal has only its step
    back. That was the builder's choice, because of the rule that Yule feels as the prototype
    did, and it is the owner's to overrule (`BACKLOG.md`).
- **A knob that loses its power offers to carry on** (owner, 2026-12-14, not built,
  `BACKLOG.md`). Why: the owner's knob is powered by USB, and the plug can fall out as the
  knob is passed.
- **A made-up player is a seat the engine keeps and the game plays** (owner, 2026-12-14, not
  built, `BACKLOG.md`), so that someone given a knob can try it alone with a phone. The engine
  owns the seat: it wins no medal, is never handed the knob and is never the first at the
  table. Each game plays its own, and says in its pack whether it can. The knob offers them
  where it objects that the table is too small. Why: the engine doesn't know a game's rules,
  and Round the Houses and the telling of a story in Yule can't be played by a made-up player
  at all, so promising one for every game would give a hollow first evening. Not before
  Christmas 2026. It is not the tool for the owner to feel a full table's game on the knob:
  that wants scripted phones, which work for every game.
- **Releases** (owner, 2026-12-13; the design is still being settled, so nothing is built):
  - The repository goes public, and a knob looks for updates in its GitHub releases.
  - A game pack updates without a new firmware. The OS and the engine are one firmware build.
  - Nothing is signed, neither firmware nor packs. Why: there is nobody to protect against
    that HTTPS to GitHub and the WebAssembly sandbox don't already cover.
  - Versions are dated as Casa Mia's are: a release is `2026.12.1` (year, month, the release
    within the month) and a build between releases is `2026.12.1-b<n>`. Releasing strips the
    `-b<n>`.
  - A knob that never joins a home network gets no updates, and its page says so.
  - The home network's password is typed over the knob's open Wi-Fi, and that is accepted.
    Why: the exposure is a minute per knob, and anyone that worried can build their own.
  - The owner's private games go on from a file, not from a second release address.
  - No browser flasher yet. Updating must need no downloaded tool, with short instructions
    that work on a Mac, Windows and Linux.
  - Christmas 2026 presents: flash the release build, then give each knob its own welcome
    and any private games. The personal welcome matters most.
- **Order:** build the OS and engine against two target games, Would I Lie to Yule and
  Colossal Cave, then add games. The prototype's three fixes (going back, the unready warning,
  rejoining by name) were tried on the knob by the owner and work (confirmed 2026-12-12), so
  that step is done.
