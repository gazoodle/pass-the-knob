# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

@AGENTS.core.md

`AGENTS.core.md` is a generated copy of the owner's shared rules. Never edit it: edit the
master, `~/Documents/AGENTS.md`, and run `~/Documents/sync-agent-rules`.

## What this is

Pass the Knob is a games console built on the Waveshare ESP32-S3-Knob-Touch-LCD-1.8. A table
of people join the knob from their phones, and the knob runs the game. It grew out of a single
game, "Would I Lie to Yule".

## What is here

`HANDOVER.md` says what has been tried on the knob, what is open, and what comes next.

What is here:

- `os/`: Knob OS (`tools/version` says its version, and `HANDOVER.md` what is on the knob). It implements the engine's board contract on plain ESP-IDF:
  screen, touch gestures, knob, haptics, files from the SD card, timers, Wi-Fi in one of two modes
  (`wifi.cpp`: its own open access point, "Pass the Knob", at http://192.168.4.1/, or joined to
  a home network), and a web server, also at http://pass-the-knob.local/, with the phones' WebSocket at
  `/ws` and pages served from the `web/` folder of the pack the engine names (`phones.cpp`), or
  its own page if that pack has none. It looks for a release and installs one (`update.cpp`,
  with what to fetch decided by `engine/release.h`). It fetches a pack from an address onto the card,
  or takes one that a phone sends it from `/config` (`packs.cpp`). The engine runs on a pthread, because WAMR stops the firmware on any other
  kind of task (`main.cpp`).
  Every event reaches the engine on one task (`board.cpp`), which restarts the knob if the engine
  hangs for 10 seconds and dims the screen after 2 minutes with nothing happening. `/log` shows
  the knob's state, its battery, the last 32 KB of its log, and the log saved before the last
  restart the knob made itself (`diag.cpp`). The screen turns by quarter turns, with touch
  following it. It is configured, updated and reset from `/config` (below).
- `engine/`: portable C++, tested on this computer. `board.h` is the contract with a board,
  `fake_board.h` the board for host tests, and `board_test.cpp` states the contract.
  `ring.h` chooses which of the knob's two switches counts its ring, and `networks.h` which of the home networks a knob remembers it joins.
  `gestures.h` turns a finger's movements into taps, double taps, holds, hold-drags, swipes
  and the movements of a drag as it goes, for a board to use. `canvas.h` draws shapes, text
  (`font.h`: Roboto's European letters and a few emoji, drawn into `fonts/font_data.cpp` by `tools/make_font.py`) and QR codes
  (`third_party/qrcodegen`) into the frame. `game.h` is the interface between the engine and a
  game. `table.h` is the table: seats, tokens, rejoining, nudges, the marshal, the people with no
  phone whom the marshal seats, how old each has said they are, and what each phone was last
  told, built on `seats.h`, the seats alone. `pads.h` makes a controller work the knob, and a
  controller the marshal gave a seat reaches the game instead. `scores.h` is the scores: a game's leaderboard, where two seats may be a pair, and the
  evening's medals. `faces.h` keeps the selfies people take for their seats. `practice.h` is the practice round a game may have, and `back.h` the swipe to the right that undoes a choice. `passing.h` is the screen shown while a game has asked for the knob to be
  passed to someone, `marshal.h` the two the engine shows for the marshal, and `stopping.h` the menu a hold opens, which `engine/menu.cpp` works, `wheel.h` a chip and a list to choose from as a wheel of chips, the one place either is drawn, for the menu and for every game. `role.h` is the marshal's role, between `seats.h` and `table.h`, `countdown.h` the game's time as every page is told it, `ready.h` the fuse drawn for a Get Ready and `film.h` the film that takes its place when `console.pack` has a `ready.bin` (`tools/countdown <video>` makes one), and `card.h` what the engine reads off the card. `pack.h` reads a file out of a pack where it lies. `wasm_game.cpp` runs a game's
  WebAssembly module in WAMR, and its table of natives is the list of what a game may call. `runtime_memory.h` is the
  memory WAMR is given, because WAMR's own way of growing a block is wrong on the knob.
  `engine.h` runs the navigator or one game from a pack on a board. `navigator.h` is the
  welcome, the codes that bring a phone to the knob, the games (a level of their own, with a
  page for each game on the card), the settings code and the factory reset. `picture.h` is the
  picture behind a page, and the one the engine paints where a pack has none. `guide.h` is
  the words of "What next". `provenance.h` is the record of where a knob was made, which
  `tools/provenance` signs with a key kept outside the repository and `os/main/provenance.cpp`
  keeps and checks against `os/main/provenance.pem` (part built: `BACKLOG.md`).
- `os/esp32/`: the second chip's firmware. It keeps its log and takes a new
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
  written on phones against the clock and then marked aloud, with the table voting on its
  phones over a challenge. `game.h` is the rules, with the numbers to tune at its top, `questions`
  the 216 questions in twelve sets, `main.cpp` the module, `dial.h` its dial, and `web/` the page for phones and
  big screens, on the kit (`web/src/main.jsx`, with its made-up states in `mock.js`). Played by a table on
  2026-12-27.
- `games/trivia/`: Trivia, the eighth game: a multiple-choice quiz the whole table answers at
  once, on phones, the dial and controllers. `game.h` is the rules, with the numbers to tune
  at its top, `main.cpp` the module, `questions/` the 2,475 questions in twenty-four categories
  (a `.jsonl` file each, listed in `categories`), `make-questions` what checks them and writes
  them into the pack (and into Pub Quiz's, with `--open`), `questions-brief.md` the brief they were drafted to, and `web/` the
  page, on the kit. Played by people since 2026-12-23.
- `games/pubquiz/`: Pub Quiz, the ninth game: teams with a phone each, a quizmaster who reads
  Trivia's questions aloud from the knob, typed answers, and a clue once the unaided answers
  are in. `game.h` is the rules, with the numbers to tune at its top, `main.cpp` the module,
  and `web/` the page for phones and big screens, on the kit (`web/src/main.jsx`, with its
  made-up states in `mock.js`). Played on a knob with three phones on 2026-12-21.
- `games/howmuch/`: How Much of a Knob?, the tenth game, played on the knob alone as it is
  passed round: whoever holds it scores a piece of behaviour in secret, from perfectly
  reasonable to absolute knob, and the table guesses what they gave it. `game.h` is the
  rules, `main.cpp` the module, `behaviours` what it ships with, one to a line,
  `prepare-pack` what checks them and `web/` the page, on the kit
  (`web/src/main.jsx`, with its made-up states in `mock.js`). On the knob since 2026-12-17,
  and played by people since Christmas (owner, 2026-12-31).
- `games/hotpotato/`: Hot Potato, the eleventh game, played on the knob alone as it is passed
  round against a fuse nobody can see: whoever holds it does a small task and it is counted
  across to the next person, and whoever has it when the fuse goes off loses a life. One
  person alone plays against the clock. `game.h` is the rules, with the numbers to tune at
  its top, `main.cpp` the module and `web/` the page, on the kit (`web/src/main.jsx`, with
  its made-up states in `mock.js`). Played through in `tools/sim` on 2026-12-17, and
  played by people since Christmas (owner, 2026-12-31).
- `games/somebody/`: Well, Somebody Did, the twelfth game:
  a "Have you ever…?" that each phone answers yes or no in secret, and the table guesses on
  the knob how many said yes. `game.h` is the rules, with the numbers to tune at its top,
  `main.cpp` the module, `questions` its questions, `prepare-pack` what checks them and `web/`
  the page, on the kit (`web/src/main.jsx`, with its made-up states in `mock.js`). Played
  through in `tools/sim` on 2026-12-21, and played by people since Christmas (owner, 2026-12-31).
- `games/cracker/`: Christmas Cracker, the thirteenth game, played on the knob alone with no
  names: it is passed along the table, and whoever takes it has pulled a cracker, which is a
  trivia question, a charade, something to describe, a joke, the fortune fish, a paper crown
  with a rule for the table, or a vote. `game.h` is the rules, `main.cpp` the module,
  `charades`, `jokes`, `decrees` and `votes` what it ships with, a line each,
  `prepare-pack` what checks them and adds Trivia's questions and Round the Houses' words,
  and `web/` the page, on the kit. The fish's films are `fish-<move>.bin` there, and the pull's
  `pull-<name>.bin`, which `tools/countdown` makes. First played by a person on 2026-12-22.
- `games/safecracker/`: Safecracker, the fourteenth game, played on the knob alone as it is
  passed round: the knob is a safe's dial, its three numbers are found by feel, and whoever
  opens it shares the loot or pockets it in secret for the table to work out who did.
  `game.h` is the rules, with the numbers to tune at its top, `main.cpp` the module and
  `web/` the page, on the kit (`web/src/main.jsx`, with its made-up states in `mock.js`).
  Played through in `tools/test` on 2026-12-22, and
  played by people since Christmas (owner, 2026-12-31).
- `games/shoveoff/`: Shove Off, the fifteenth game, a sliding puzzle for one on the knob or
  a phone: every coloured piece is slid out through the gate of its colour. `game.h` is the
  rules, `levels.h` its 40 levels, which `make-levels.cpp` makes and `solve.h` solves,
  `main.cpp` the module and `web/` the page, on the kit (`web/src/main.jsx`, with its
  made-up states in `mock.js`). On the development Knob since 2026-12-29, and played by one child.
- `games/bodies/`: Heads, Bodies and Legs, the sixteenth game, on phones: everyone draws a
  head, then a body, then legs, seeing only the edge of the part above, each creature is
  unrolled and the table votes for the best. `game.h` is the rules, with the numbers to tune
  at its top, `main.cpp` the module and `web/` the page, on the kit (`web/src/main.jsx`, with
  `Pad.jsx` the pad that is drawn on, `sketch.js` what a drawing is and its made-up states in
  `mock.js`). Played through in `tools/sim` by a script on 2026-12-31.
- `games/sdk/spinner.h`: who has the knob first, chosen by spinning it. How Much of a Knob?,
  Hot Potato and Safecracker use it.
- `games/sdk/secret.h`: something on the dial for whoever holds the knob alone, which hides
  itself after a moment and comes back for a look on a swipe or a twist. Christmas Cracker
  uses it for a charade and for the thing to describe.
- `games/sdk/choice.h`: a choice on the dial, the same in every game: a list as a wheel of
  chips and a chip, both drawn by the engine (`engine/wheel.h`), four answers all on the
  screen, a pair side by side, and the right answer shown.
  Trivia, Pub Quiz and Christmas Cracker use it.
- `games/sdk/practice.h`: what a game with a practice round includes, to say what each step
  is. Every game but Noughts and crosses, Colossal Cave, Shove Off and Heads, Bodies and Legs uses it.
- `games/sdk/asked.h`: which of a list's things have been out in any game that deals from
  it. Trivia, Pub Quiz and Christmas Cracker use it for Trivia's questions.
- `games/sdk/deck.h`: dealing from a list so that nothing comes again until all of it has,
  kept on the card. Trivia, Pub Quiz and How Much of a Knob? use it. Round the Houses still
  has its own (`BACKLOG.md`).
- `games/sdk/typed.h`: typed answers compared as a person would, without capitals, accents,
  punctuation, a leading "the" or "and", and whether two are one slip apart. Pub Quiz and
  Starts With… use it.
- `games/sdk/words.h`: words wrapped for the dial, and in the largest font a space takes.
  How Much of a Knob? uses it. Trivia and Pub Quiz still have their own (`BACKLOG.md`).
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
  `web/kit/Page.jsx` every page's shell, with `Bar.jsx` the bar at the top of a phone's and what More and Help hold,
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

`tools/version` lists the version of every part: Knob OS (`os`), the second chip's firmware
(`esp32`), the engine, the console's pages and each game. `tools/version bump <part>...` makes
the next build of the parts a change touches, `2026.12.1-b3` to `2026.12.1-b4`: do it with
every change, in place of the bump of a build number. `tools/version release` gives the
release's version to every part built since the last release (its header says the rest).

**Keep `CHANGELOG.md` up to date as changes are made** (owner, 2026-12-20, as Casa Mia does).
With every change someone with a Knob could notice, in the same commit, add a line under
`## Unreleased`: `- **<Part or game>: what is different now.**`, then a sentence or two on what
it was like before, written for a Knob's owner and not for a developer. Say what has and
hasn't been tried. Anything an owner must do after updating goes first, as
`- **Breaking:** what changed. What to do.` Refactors, tests, tools and documents get no
line. At a release the section is gone through before it is published: lines are merged,
what no owner needs is cut, the heading becomes the release's version, and that text is
the release's notes. Why: release notes were being written from commit messages at the
last minute, and users should not be swamped with what doesn't concern them.

`tools/pre-commit` runs `tools/test` before every commit, on what is staged, once linked into a clone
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
`tools/sim`, and writes a report of what confused or pleased them (`tools/playtest/README.md`). `tools/release` makes a release in `build/release/` from the firmwares as built and the packs
made again, `tools/release build` builds both firmwares as a release has them, in
`build/firmware/` and apart from the development builds, `tools/release publish` publishes a
release on GitHub a step at a time (its header says the steps), `tools/gift` makes a Knob to give, which is the flasher's whole job with the maker's signed record and the owner's welcome (its header says how), `tools/notices` writes the third-party notices that go in
every pack and beside a release's firmwares (`docs/licensing-plan.md`), and `tools/release serve` serves it, which is the stand-in for GitHub that the
owner's knob takes its updates from: the address it prints is the knob's release address at
`/config`. `tools/push <game>`, `tools/push console` and
`tools/push firmware` send one to a knob on the home network that runs a development build.

Every page's package is in one npm workspace: `npm ci` at the top of the repository, once.
Every page is on the kit. From its folder (`web/` and every game's `web/`): `npm run dev`, with `?mock=<name>` for one
of its made-up states (`src/mock.js`), which a built page takes too. Adding `&stranger` shows that
state to a phone with no seat. Yule's page reads the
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

A development build is worked from this computer as `tools/sim`'s dial is, so that a script
can play a game on a knob: `curl -4 --data "tap 180 180" http://pass-the-knob.local/dial`, with
`turn 2`, `hold 180 180` and `longhold 180 180` the others, and `/dial.bmp` is its screen as
the engine last drew it (`os/main/files.h`). `crash` there faults on purpose, and the next
start's `/log` says where a crash was, as addresses for
`xtensa-esp32s3-elf-addr2line -pfiaC -e os/build/knob-os.elf` (`os/main/diag.cpp`).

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

- **Knobs are with other people now, and a release must not break them** (owner,
  2026-12-22, the day the first numbered Knob was given). A published release is offered to
  every Knob that is switched on at home, so nothing that works on a Knob today may stop
  working or get worse, least of all close to Christmas. Releases go on until 2026-12-24,
  and then none is published until the 27th or 28th. In those days the owner expects only
  to record what needs addressing. Why: people are given a Knob for Christmas with nobody
  there to help, and a fault sent to them then can't be put right until they update again.
  - Before a release, what changed is tried on a Knob that stays with the owner, as the
    welcome's fix of 2026.12.8 was on the development Knob. This was the builder's, not yet
    agreed.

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
- **Original Pass the Knob software uses PolyForm Noncommercial 1.0.0** (`LICENSE`).
  Use `Copyright (c) 2026 Gazoodle` and `SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0`
  in first-party source headers. Keep upstream licences and notices on third-party material.
  `PLAYING-ANYWHERE.md` permits playing anywhere, a venue that keeps a Knob for its customers
  and a paid host included (owner, 2026-12-16). Why: the README's pitch is the pub, and
  "noncommercial" did not plainly cover a pub that owns a Knob. There is no permission to
  sell Knobs with the software on them (owner, 2026-12-20, who withdrew it): don't put one back.
  The owner may sell Knobs himself, which as the copyright holder needs no permission (owner,
  2026-12-20, who is thinking about it), so nothing here says the project is not for money:
  the README's "Make memories. Not money." and "A little word about money" are gone.
- **No outside code goes into the Knob's own software** (owner, 2026-12-21): no pull requests
  into the firmware, the engine, the kit, the pages or our games, and the README says so,
  without saying anything of selling Knobs, which the owner has not decided. Why:
  a merged contribution comes under the noncommercial licence, so the owner could not sell a
  Knob that had it in, and he would rather not ask people to work for nothing on what he sells.
- **A game someone else makes is theirs** (owner, 2026-12-21; `MAKING-GAMES.md`, an
  additional permission as `PLAYING-ANYWHERE.md` is, drafted by the builder and not yet
  read through by the owner): the SDK, the example and the kit may be used to make a pack
  under any licence, sold or not, with nothing owed back. `tools/pack` puts our `LICENSE`
  only in a pack whose `main.cpp` has our copyright line and no `LICENSE` of its own.
- **Check the licence before importing code.** The panel table comes from ESPHome's MIT
  Python model. Preserve its notice. Do not import GPL-covered ESPHome C++ into the
  PolyForm firmware without separate permission. See `docs/licensing-plan.md`.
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
- **Waveshare's photograph of the board is in the repository, credited** (owner, 2026-12-17:
  `docs/twiddle/waveshare.png`). Why: the project may sell knobs for them, so they are
  unlikely to object, and if they do the owner takes a photograph to replace it. It is the
  one picture here that isn't the owner's.
- **The three Christmas pictures in Yule are the owner's, made with Codex, and follow the
  same terms as the game.**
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
  - **What waits for someone to act pulses** (owner, 2026-12-17: "it needs to be super
    obvious when you (anyone) are expected to interact, or can interact. I like stuff
    pulsing or drawing attention to itself"). The kit's `beckon` class is a gold glow that
    swells and fades, at full strength for what a phone is expected to do, such as a vote,
    and `beckon gentle` for what it may do, such as a challenge. One thing on a page beckons
    at full strength at a time, and a big screen says it too. With reduced motion it is a
    steady glow. Starts With… has it, and going through every other game is in `BACKLOG.md`.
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
  - **Every big screen plays the same silent film** (owner, 2026-12-29). Keep it in
    the kit (`Page.jsx`, `css/shell.css`, `big-screen.mp4`). It runs across the full
    width at the top, one CSS pixel high. Why: a Samsung browser started its screen
    saver after two minutes with a film in a corner or behind the page. A full-screen
    film hid the game. Keep the two blues distinct after encoding so the bar moves.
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
  - **A phone or tablet on its side is two panes** (owner, 2026-12-15; since 2026-12-24 the
    right pane is More, open: `docs/style/phone.md`): the play at the left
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
- **A pack can be sent to the knob from the phone that has it** (owner, 2026-12-29; built
  the same day, `packs::take()`, the firmware's settings page, built and not yet tried on a
  knob). "Choose a pack" under Games at `/config` sends the file over the knob's own Wi-Fi,
  and it is checked and put in place as a fetched one is. Why: in a pub that day the knob
  could reach no address that had the new game's pack, and it took a public prerelease on
  GitHub to get it on. It needs the settings code's key, as every change at `/config` does.
  The owner asked for it "as a marshal", which waits on the marshal's own way into
  `/config` (`BACKLOG.md`).
- **The knob remembers four home networks, lists those it hears, and shows the password as
  it is typed** (owner, 2026-12-30, after his knob was given a pub's Wi-Fi and had to be set
  up again at home; built the same day, `engine/networks.h`, `wifi::heard()`, the settings
  page). At a join with more than one remembered, it listens and takes the newest that is
  there. "Look for networks" lists what it hears, and only when pressed, because phones on
  the knob's own Wi-Fi wait while it listens. The password is plain text with a tick to
  hide it. Why plain: a phone offered to invent a password for a hidden box. A password is
  not typed on the knob (the builder's advice, which the owner took): it would show on a
  screen the room can see. Four, the newest first, a name given again keeping its password,
  and no name forgetting them all were the builder's.
- **A knob whose home network's signal has fallen leaves its access point and joins the
  strongest** (owner, 2026-12-31, who guessed the fault and tried it: his knob, switched on
  in one room and carried to the next, kept the first room's access point, and a firmware
  that takes 37 seconds came at under 1 KB a second; `watch_signal()` and `mend()` in
  `os/main/wifi.cpp`). The chip says when the signal has fallen, so nothing is polled. Not
  during a game or an update, where it waits for the game to end, and `/log` says the
  signal as it is now. Why: the chip stays with the access point it joined, and a home may
  have several. "Fallen" as below -75 dBm and 10 dB worse than at the join, and waiting for
  a game to end, were the builder's.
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
  other use for one. Why: the round stays short however many games are on the card.
  - **Pages are marked by dots, in two rows from eight** (owner, 2026-12-17: "the circular
    gauge instead of the dots is not the best ... permit 11 in two rows of 6 & 5"; engine
    2026.12.1-b10, `marker()` in `engine/navigator/drawing.cpp`). One row up to seven, as
    before, and two up to fourteen, read as writing is. The upper row is always the longer,
    by one or by two (owner, the same day: "try to avoid an even grid ... 10 games, show it
    as 6 & 4. 11 is 6 & 5, 12 is 7 & 5"), so eight are five over three. Beyond fourteen it is
    still a ring round the edge, which until then began at eight. Fourteen and the ring
    beyond it were the builder's. Why: with ten games the ring was hard to read, it ends
    where it begins though the pages don't wrap, and a ring round the edge is how a time and
    an install are shown.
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
- **A game is put into words once** (owner,
  2026-12-22, after the first person to play Christmas Cracker didn't know what to do, and
  after finding the README, the pack and the phones each had their own words: "DRY
  anyone?"). `games/<game>/description` is the one sentence or two that says what a game is,
  and `how` is how it is played, a line for each thing to know. The phones' list of games and
  the README's "How it goes" column say the `description` (`tools/readme-games` writes the
  column, and `tools/test` fails if they differ), and the phones' briefing says the `how`.
  A game writes no instructions of its own into its dial.
  - **Nothing rolls on a game's page** (owner, 2026-12-24; `docs/style/knob.md`). From
    2026-12-22 the knob rolled a game's `description` and `how` up its page as credits, two
    seconds after the page was come to, and a twist while they rolled moved the words. It
    confused everyone the owner showed it to, so it was taken out: a game's page is its
    picture and its name, and a twist always goes to the next game. On the knob, how a game
    is played is to go into Help when the action menu is built.
- **While a firmware is being written, the knob says "Updating" and draws nothing else**
  (2026-12-22, the builder's, after two hangs and the owner switching off a knob whose
  screen showed nothing; `busy_installing()` in `engine/engine.h`). No game or page is woken
  until it ends. The knob's own update page, with its ring, is the exception. Why: drawing
  that reads the card while the firmware is written hung the engine until the watchdog
  restarted the knob on its old firmware, and a game's credits draw all the time.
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
  - **The About page is always in the round, last** (owner, 2026-12-22). It had gone with the
    settings code and the reset, and couldn't be reached to look for an update or for a knob
    to clone onto while any phone had the page open. A knob found on a cable gets its page
    whoever is about too, which was the builder's. Not inside a game.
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
- **Every player's page ends with the maker's line, and the knob has an About page** (the
  line is at the foot of More and of Help since 2026-12-24, `docs/style/phone.md`; owner,
  2026-12-13): "Made with a heart by @gazoodle, (c) 2026" with the PolyForm Noncommercial
  credit, put there by `web/kit/Page.jsx`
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
- **The knob's About page has a picture of its battery, in bars** (owner, 2026-12-17; built the
  same day, engine 2026.12.1-b12, Knob OS 2026.12.1-b23, `engine/power.h`,
  `os/main/battery.cpp`): four bars at the factory firmware's bands of voltage
  (`docs/battery-bench.md`), the last one amber, a red empty case, and a bolt on USB power,
  where the cell can't be read. The words follow the bars ("Battery half"), and the
  percentage has gone from both About pages (owner: "Bars"). The browser's pages have the
  words alone (owner: the dial is enough for today). Why: the percentage was a straight line
  that the bench didn't support, and without the picture a knob on its battery gives no
  warning that it is about to stop. The words for each number of bars were the builder's.
  - **The bars are made from half a minute of readings, and on the battery only go down**
    (owner, 2026-12-22: "we allow a set of readings across a small time window so that it
    doesn't do weird stuff"; `Gauge` in `os/main/battery.cpp`). They follow the highest of
    the last six readings, nothing is said of the cell until there are six, and a bar that
    has gone comes back only after the knob has been plugged in. Why: that day a cell at
    3.68 V was read once more than 100 mV low and the knob warned that it was empty, and a
    cell at the edge of its last bar was warned of four times. Six, and the highest of
    them, were the builder's. The 30 mV a bar was kept for on the way down has gone.
  - **The knob switches itself off at 3.2 V** (owner, 2026-12-22; `rest()` in
    `os/main/board.cpp`), by the same half minute of readings: a last page for five seconds,
    its log saved, and then a deep sleep that only its switch ends. Why: that day a knob left
    to run down took its 600 mAh cell to 2.6 V and then tried to start again and again. It
    had run 2 hours 20 minutes idle from 4.02 V, with 50 minutes on its last bar and 52 on
    red. The second chip is not switched off (`BACKLOG.md`).
  - **On its battery, a knob writes a line a minute to the card** (owner, 2026-12-31:
    "I'd like the battery state written to the log every minute when on battery", with
    what the knob was doing; `engine/drain.h`, `os/main/drain.cpp`). The file is records of
    one width, each written in its own place (owner: "only that one write might be at
    risk"), and `/log` shows them. Why: the log is in memory, so a knob switched off by
    its switch left nothing of how its battery ran down. Eight hours of minutes, 128 bytes
    a record and a file of its own beside the saved log were the builder's.
  - **A low battery warns, and then stays as a small picture at the top of the glass**
    (owner, 2026-12-22, after the factory firmware's red empty battery got him to charge it;
    `marked()` in `engine/power.h`). The warning is a page that a tap puts away, with a buzz,
    and it brings a dimmed screen back. The picture then stays until the knob is plugged in:
    amber on the knob's own pages, and in a game only the red one (owner: "the orange view is
    not shown, but red has to be otherwise a game could simply stop mid-flow"). Play carries
    on under it. The buzz and the place at the top were the builder's.
- **Games live in the PSRAM, and internal memory is kept for what must have it** (owner,
  2026-12-24: "Games stay in PSRAM mostly unless needed"; Knob OS 2026.12.10-b4,
  `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=0` in `os/sdkconfig.defaults`, whose comment has the
  figures). Whatever asks for memory without saying which kind gets the PSRAM first. The
  Wi-Fi, the card's reads and each task's stack ask for internal memory by name. Why: a
  loaded game held 23 to 36 KB of internal memory, and with seven phones the start of a
  second game left none, so the card couldn't be read, phones were stranded on the plain
  page and one that dropped off couldn't return, which is what happened to the owner's
  phone on 2026-12-23. The table's own memory moves with the games, which the owner's words
  did not say and the builder told him. `BACKLOG.md` has what is still to be tried on it.
- **The knob's own Wi-Fi takes twelve phones** (owner, 2026-12-13), as many as the table seats.
  The chip allows 15. The web server's sockets are the tighter limit (`BACKLOG.md`).
- **A knob can be given its own welcome** (owner, 2026-12-13): words and a picture, set at
  `/config` and kept in `welcome/` on the card, so a factory reset keeps them. Why: knobs given
  to friends as presents.
- **A style and UX guide is being written, for the knob, phones and tablets, and the big
  screen, and a game differs from it only by a one-off dispensation** (owner, 2026-12-23,
  after people shown Trivia were still confused about how to work the system). The rulings
  and the order of work are in `docs/style/README.md`, and what exists today in
  `docs/style/census.md`. The look of play is still the game's own. Why: the same kind of
  thing is worked differently from game to game.
- **In a game played on phones, the knob is only for a spin, dice and cards** (owner,
  2026-12-29, after the games of 2026-12-27; `docs/style/knob.md`, "The knob when phones
  are up"). Nothing that moves such a game on needs a tap on the knob. Starts With…'s
  marking is done, and the other games are in `BACKLOG.md`.
- **Who won is said loudly, and that is the kit's** (owner, 2026-12-29, after a table on
  2026-12-27 didn't know who had won; `web/kit/Fanfare.jsx`). `<Page>` plays `Fanfare` over
  every game's page when its scores become final, and `Podium` is a result within a page,
  such as a round's. A big screen plays a film behind each where `console.pack` has one
  (`web/kit/public/fanfare.mp4`, `round.mp4`; `docs/fanfare-films-brief.md`). Phones fetch
  no film. The 5 seconds to the winner and the 20 it stays were the builder's.
- **Yule is a game like every other, and every rule applies to it** (owner, 2026-12-24:
  "Why do we keep referring to Yule like it's special?"). Why: the rule that it look and
  feel as the prototype did was to stop it changing during the move to this repository,
  which is over. So the builder's choice below, that Yule is moved on by its quizmaster and
  not by the table's go-ahead, is overruled, and moving it is in `BACKLOG.md`.
- **Each game's own rulings are in `DECISIONS.md` in its folder** (moved there word for word on 2026-12-15, to keep this file short): `games/horserace/`, `games/raptors/`, `games/colossal-cave/` (with its artwork and its being hidden), `games/describe/`, `games/startswith/`, `games/trivia/`, `games/pubquiz/`, `games/howmuch/`, `games/hotpotato/`, `games/somebody/`, `games/cracker/`, `games/safecracker/`, `games/shoveoff/`, `games/bodies/` and `games/yule/` (what its playtests changed). Read a game's before changing it. What every game shares stays here.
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
- **The games come in the order their packs give** (owner, 2026-12-14): an `order` file in each
  pack, lowest first. Yule, then the horse race and Ravenous Raptors, then Round the Houses,
  Starts With… and tic-tac-toe. Why: Yule was enjoyed by eight people on 2026-12-11, and the
  horse race and Raptors by four adults and a six-year-old, so a new knob should open with the
  games that are known to work at a table. Before this, the order was the packs' file names,
  which put Round the Houses first and Yule last.
  - **Noughts and crosses is last** (owner, 2026-12-17: "I want noughts-and-crosses last"),
    after How Much of a Knob? and Hot Potato. Its `order` is 90, so a new game goes before it.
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
- **Where a go-ahead is the marshal's, the knob says who it waits for, and who is not ready**
  (owner, 2026-12-15, who called both faults; engine 0.11.3, Knob OS 0.22.2). A game's
  screen says "Waiting for Priya" where it said "Ask the marshal" (`go_words()` in
  `games/sdk/knob.h`). When the marshal gives a go-ahead too soon, the knob lists who is not
  ready and says they say so on their phones, until it is touched or they are. Why: whoever
  held the knob in a playtest was the one not ready, looking at a knob that told her nothing.
- **Every game has a practice round, and it is the engine's** (owner, 2026-12-22, after
  someone who played alone asked for "an open or example round"; built the same day,
  `engine/practice.h`, not tried on a Knob). The knob asks "Practice round first?", says
  what each step is and waits for "Got it", doubles every timer, and keeps no points,
  medals, records or used-up questions. Why: Knobs are given as presents with nobody there
  who knows the games. `docs/practice-round-brief.md` ends with what was built and which
  choices were the builder's.
- **A choice that is not a reveal is undone with a swipe to the right** (owner,
  2026-12-22, after someone picked a Pub Quiz category and couldn't back out; built the
  same day, `engine/back.h`, not tried on a Knob). The engine draws a "<" that pulses at
  the left of the glass while a game says it can undo, and gives the swipe to the game's
  `undo()`. Trivia's and Pub Quiz's category and Christmas Cracker's charades question
  have it, and the other games' choices are in `BACKLOG.md`.
- **Games that ask the same questions share one list of those asked** (owner, 2026-12-22,
  who was asked a question in one game that he had had in another; `games/sdk/asked.h`).
  What a game keeps under a name beginning `shared-` is in `state/shared/`.
- **A press and hold opens one menu, wherever the knob is** (owner, 2026-12-23 and 24; the
  first part built 2026-12-24, `engine/engine/menu.cpp`, tried on the development Knob by a
  script). Carry on, Back, Home, Help, Joining codes and System, with Abandon game in Home's
  place in a game. System has the settings code, Look for an update, About, Restart and the
  factory reset. Abandon game and Restart turn to "Sure?" and take a second tap. No game
  leaves on a hold: `left_on_hold()` in the SDK does nothing now. The rulings, and what a
  hold is still to become, are in `docs/style/knob.md` ("Hold", "Getting about"), and what
  is not built is in `BACKLOG.md`. The two rulings below are how the menu is reached in a
  game today: on a hold the game does nothing with, and on the long hold.
- **A hold a game has no use for asks whether to stop it** (owner, 2026-12-22: "hold needs
  to work everywhere", and of the long hold, "I never knew that"). The engine asks when a
  game neither clicked, drew, paused nor left on being told a hold (`stirred_` in
  `engine/engine.h`). A game that is gripped as it is played draws again on a hold to keep
  it: a horse race, a round of Ravenous Raptors and Hot Potato's hand-over, which was the
  builder's. The long hold below still stops any game.
- **A choice on the dial is the kit's** (owner, 2026-12-22, after someone didn't see that a
  twist would show another Trivia answer; `games/sdk/choice.h`): the chosen one large in a
  chip, the others smaller above and below, and a tap on one takes it. A right answer is
  "bold and in your face": a green chip with a tick. Yule and Starts With… are not on it yet.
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
- **A game's time running down is felt on the knob, and that is the engine's** (owner,
  2026-12-15; built the same day, `engine/countdown.h`): a click every 5 seconds while more
  than 30 are left, then every second, twice a second from 5, four times a second from 2, and
  a tap at the end. Every timed game has it and clicks nothing for its time itself. Ravenous
  Raptors says not (`knob::clock_felt(false)`), and the horse race tells no time once a race
  is on. If it costs a battery too much, an options page may turn it off (owner). Why: the
  owner felt the update's clicks and wanted whoever holds the knob to know the time without
  looking.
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
  - **The dial's is a fuse round the rim, and a film may take its place** (owner,
    2026-12-20: the dial's was "nowhere near as impressive as the phone and tv", and "put
    the mechanism in to play a known countdown movie so that all we have to do is to upload
    one"). The fuse burns round the edge from gold to red, "Go" lights the whole glass, and
    the clicks grow from a tick to a tap with a buzz at "Go". A `ready.bin` in
    `console.pack` is shown in its place (`engine/film.h`, made by `tools/countdown`). One
    film of 5 seconds serves both lengths, the shorter starting part way in, which was the
    builder's in place of the owner's two films. Why a film: it is the same every time, so
    it is rendered once and not drawn by the knob.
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
  - **A page loads itself again only when it can finish** (2026-12-17, after the owner's
    iPad big screen was left a blank blue page by an update, which he confirmed it showed).
    It waits until the new number has stood for four seconds and is heard again
    (`web/table.js`), and every page's head has a check that loads the page again, once the
    knob answers, if its scripts haven't started in 20 seconds (`vite.page.js`). Why: an
    update's packs arrive one after another, each with a new number, and the knob restarts
    1.2 seconds after the last, so a page that loaded itself at the first was half loaded
    with nothing in it to try again, and a page on a Home Screen has no reload button. The
    four seconds and the twenty were the builder's.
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
  - **The marshal can start the picked game from their phone** (owner, 2026-12-22; built the
    same day, `said()` in `engine/navigator/navigator.cpp`): "Start" under the games on their
    page, with no tap on the knob. Why: they could abandon a game from the phone and not
    start one. The knob doesn't object to the table's size then, which was the builder's.
  - **The marshal's controls are a page of their own, over the game** (opened from More
    since 2026-12-24, when the chip went: `docs/style/phone.md`; owner, 2026-12-21;
    built 2026-12-22, `web/kit/Marshal.jsx`, `web/kit/marshal/`): a Marshal chip at the top
    right of the marshal's phone opens it over whatever is showing, with tab chips as Casa
    Mia has them: People, Game, Knob and Records. Each person is a line that says how they
    play and opens, one at a time, to what can be put right. Someone with no phone is added
    there by name, and the keyboard stays up for the next. Why: the marshal had become busy,
    and a fold-out at the foot of the page showed every button of every seat at once. Over
    the game and not at an address of its own (owner), so the phone never leaves the game's
    page. "Who is holding the knob?" went as a card (owner): everyone with no phone is a
    person at the table. The finished games the knob keeps are read there and nowhere else,
    and only read (owner). The four tabs and their names were the builder's.
  - A game asks who the marshal is with `knob::marshal()` and leaves to them what one person
    must settle, such as starting it.
  - **The marshal may open `/config`, all of it** (owner, 2026-12-14, not built): their phone
    has the settings link with a key of its own, beside the one in the knob's code. Parts may
    be given a password later. Why: the marshal is usually the person who owns the knob, and
    it is a game controller, not a banking appliance.
- **Xbox controllers join over Bluetooth on the second chip** (owner, 2026-12-14; built the same
  day, the second chip's 0.4.6, engine 0.10.0):
  - BLE only, by ESP-IDF's NimBLE, with the Xbox report read by our own code. Not Bluepad32.
    Bluepad32 would bring in BTstack and its separate licence terms. The current controller
    support needs BLE on a Series X|S, or an Xbox One S on firmware 5 or later.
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
- **A passed knob is locked until whoever it is for holds the glass** (owner, 2026-12-16;
  built the same day, engine 2026.12.1-b5, `engine/passing.h`). While a game has asked for
  the knob to be passed, a tap, a twist and a swipe do nothing and the game hears none of
  them. A finger held still for half a second starts a ring filling, which takes 0.7 seconds
  more, and the knob is theirs when it is full. Letting go sooner empties it. The game may
  give the screen a line of its own (`knob::pass(seat, words)`). Why: on 2026-12-15 the
  owner twisted the knob while passing it and the game acted on it, and a pass taken with a
  tap "is going to get enacted by handing it over".
  - A board says when a held finger lets go (`Gesture::released`), which only the engine
    hears. Leaving a game from the pass screen with a hold is gone: the knob is taken first.
  - The times are the builder's, to be tuned on the knob. Hold-then-twist is the fallback
    if a gripping palm takes it.
  - **The pass screen says "Press and hold the screen"** (owner, 2026-12-22; it said "Hold
    the glass to take it"). Why: the first player asked what "hold the glass" meant. "The glass" is
    our word for the screen, and nobody else's. The words were the builder's.
  - **Help films show how the knob is worked** (owner, 2026-12-22): short films, which
    Codex made, of a hold, a twist, a tap, a swipe, a pass and a spin on an open palm,
    `web/help-<name>.bin` in `console.pack`. They are for when it is clear that people don't
    know what is expected. The first is played: a tap, a twist or a swipe on a passed knob
    does nothing, so it plays `help-hold.bin`, once for each such try, and a hold takes the
    knob all the same (`show_how_to_take()` in `engine/engine.h`). A game plays one by its
    name, as it plays a film of its own (owner: "Well fix the help films then"), and
    Christmas Cracker plays `help-palm.bin` for a tap on its fish. The other four are not
    played yet (`BACKLOG.md`).
  - **Where passing the knob is all a game waits for, the pass is the go-ahead** (owner,
    2026-12-16, for Round the Houses between turns: `games/describe/DECISIONS.md`). Why: the
    go-ahead rule above was made because whoever tapped quickest drove a game on, and here
    only whoever takes the knob and whoever they describe to need be ready. The owner had to
    put the knob down and press a button on a phone between every turn.
- **Who has the knob first, in a game that is passed round, is chosen by spinning it**
  (owner, 2026-12-17; built the same day, `games/sdk/spinner.h`): "The knob is put in the
  middle of the table, someone spins it and where the arrow stops is who goes first. All
  they have to do is choose their name from the list." A pointer runs round the edge of the
  glass and slows, and whoever it stops at picks the knob up and finds their name with a
  twist and a tap. They then hold the knob, so the first turn has no pass. Why: the knob
  naming someone at random could name whoever was at the bar.
  - Where it stops is the knob's choice, at random, and not how hard it was spun, which
    could be learnt and aimed. It only chooses who is first: the knob then goes round in
    the order people sat down. It is code each game includes, so it needed no new firmware,
    and it moves to the engine when the dial's kit is built. These were the builder's.
    The owner tried it on a table the same day: "works perfectly".
- **A finger dragged round the edge of the glass twists the knob, while its ring has not
  been seen to work** (owner, 2026-12-24, after a gift Knob's ring stopped counting: it
  stayed on its first screen, which only a twist passed, and could not be played;
  `turned()` in `engine/gestures.h`, `twisted()` in `os/main/board.cpp`). The drag gives
  the same detents as the ring, clockwise and anticlockwise, so every page and game works
  until the knob is mended or replaced. Once a detent comes from the ring in a run, the
  edge stops twisting for that run. That was the builder's. Why: a hand that grips the
  glass in play would twist a knob whose ring is fine, and a release must not make a
  working Knob worse. The band (from 140 pixels out), 30 degrees for the first detent and
  15 for each after, and a tick for each, were the builder's, to be tuned on the knob.
- **The ring is counted by whichever of the knob's two switches works** (owner,
  2026-12-27, after opening a gift Knob whose ring had stopped and finding a broken lever;
  built the same day, `engine/ring.h`, `os/main/switches.cpp`, and tried on that Knob, which
  twisted again at its fourth click).
  The board has a switch for each chip (SW2 to the S3, SW1 to the second chip, on
  Waveshare's schematic), each a lever the ring's teeth push either way, and only the S3's
  was read. The second chip now sends its detents over the link ("turn"), the S3 counts one
  switch at a time, and when the one in use says nothing while the other counts four
  detents over a second or more, the other takes over, with a warning in the log, a line at
  `/log` and the choice kept in the settings. The owner had thought of a switch-over made
  from a diagnostic page and kept in NVS. Doing it automatically was the builder's, with the
  four and the second. Why: a gift Knob's owner has nobody to diagnose it, and a ring that
  is dead can't be twisted to a settings page. A Knob reporting the failure is in
  `BACKLOG.md`.
- **Every detent of the ring counts, and a cap on a spin is a setting, never built in**
  (owner, 2026-12-27; `Contact` in `engine/ring.h`, by interrupt on both chips, not yet
  felt on a Knob). Why: it had always irritated the owner that a fast spin didn't race
  along a list, which was the sampling missing pulses and not a limit of the chip, and 60
  detents a second opens games that need a fast input. He tries it uncapped first.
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
- **Releases** (owner, 2026-12-13, and 2026-12-15 where it says; updating from one is built, `os/main/update.h`, and `HANDOVER.md` says which have been published):
  - The repository goes public, and a knob looks for updates in its GitHub releases. This
    repository, not a second one that holds only builds (owner, 2026-12-15).
  - **A knob never updates by itself** (owner, 2026-12-15: "I hate auto-update"). The
    builder had proposed installing at power-up and was overruled.
  - **An update is a page in the knob's round** (owner, 2026-12-15, in place of a notice on
    the About page ruled earlier that day): it is there only while there is an update for
    any part of the system, and two taps, a twist left and a twist right install it, as the
    factory reset is worked.
    - The knob looks for an update once each time it is switched on, when it has joined a
      home network, and at no other time by itself (owner: "only under those
      circumstances"). Why: push, never poll.
    - A hold on the knob's About page looks again. It is not shown on the knob, and the help
      says it.
    - The page names the release, and an install shows how far it has got (owner,
      2026-12-15, after the first one on the knob): a ring that fills twice, for downloading
      and then installing, with the twist locked, a faint click at each hundredth, a tick at
      each tenth and a tap at the end of each.
    - The builder proposed these and the owner did not object: the page is there only with
      nobody at the table, as the settings code and the reset are; it comes straight after
      the welcome; it says what is new, in words the browser's About page shows too; and
      while installing it says to keep the knob plugged in, and won't start on a low battery.
  - **The owner's own knob takes its builds from a stand-in for GitHub on the owner's
    computer** (owner, 2026-12-15), not from prereleases, which the builder had proposed.
    The release address is therefore something a knob can be told.
  - **The second chip's firmware is part of a release, and reaches it through the S3**
    (owner, 2026-12-15), over the link between the chips, which was made fast for that.
  - **A release build of the second chip has no access point** (owner, 2026-12-17;
    `CONFIG_UPDATE_AP`, `os/esp32/sdkconfig.release`). Why: its password is compiled in, so
    anyone could read it out of a published firmware and replace the second chip's firmware
    on any knob in range. A development build keeps the access point.
  - **A release is built on the owner's Mac and published by `tools/release publish`**
    (owner, 2026-12-17), with a workflow on GitHub for later (`BACKLOG.md`). A release build
    (`os/sdkconfig.release`) has the development build's open settings off, fetches over
    HTTPS only, and looks at the repository's newest release on GitHub until it is told
    somewhere else, after a factory reset too.
    - **A plain http address at 10.x is fetched from too** (owner, 2026-12-17: "Make it take
      10.x as a local bypass"; `trusted()` in `engine/release.h`). Why: the first release
      build refused every http address, so the owner's knob could not fetch from the
      stand-in above, which is plain http on his own network, nor from anywhere else.
  - **A pack has a version** (owner, 2026-12-15).
  - **Knob OS, the second chip's firmware, the engine and every game each have a version in
    the dated style below** (owner, 2026-12-15; built the same day as `tools/version`), in
    place of numbers such as 0.29.1. A part's version is the release it last changed in.
    Versions written before then, here and in the other files, are the old numbers.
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
  - **A new knob's first flash is a one-line command** (owner, 2026-12-17), `curl … | sh` on a
    Mac or Linux and `irm … | iex` in PowerShell on Windows, fetched from the release
    (`tools/flasher/`). It puts uv in the temporary folder, which brings its own Python and
    esptool, so nothing needs installing.
  - **It does the whole job, end to end** (owner, 2026-12-18): a knob as Waveshare ships it
    becomes Pass the Knob ready to play with everything on it, needing nothing until the next
    release. Knob OS on the main chip, then the card through Knob OS over the same cable
    (`os/main/cable.h`: backed up, erased, filled with the release's packs), then the plug
    turned over and the second chip. Backing up first is the usual choice and can be left
    out, and putting a backup back is the way home. It offers another knob straight after,
    for setting up presents. Why: the owner wants a knob's owner, Pi Hut included, to try it
    without thinking and without giving up what the knob did before.
  - **The card is reached by commands over the S3's serial port, not as a USB drive**
    (owner, 2026-12-18, of the builder's two). Why: the flasher would have had to find where
    each system mounted a drive and eject it safely, which the builder can test only on a
    Mac; commands are the same on every system. The drive, to browse the card by hand, is in
    `BACKLOG.md`. While Knob OS runs it listens on the port for `knob card` and restarts into
    setting up, where only the card runs. Why: the second chip as
    Waveshare ships it doesn't speak to Knob OS, so a first flash must do both chips, and
    updating must need no downloaded tool. uv in place of a virtual environment was the
    builder's, which the owner took: a Mac or Windows may have no Python but a stub that
    opens an installer. No browser flasher.
    - **Setting up moves the USB port to the S3's own USB controller** (owner, 2026-12-18:
      "The whole reason for doing this is to be cool and 0.2MB/s isn't"), as a USB serial
      port of TinyUSB's, and gives it back to esptool's before it restarts. Why: esptool's
      port has one 64-byte buffer the processor fills, and a card went over it at 0.2 MB a
      second. The controller's buffers take 12 KB of internal RAM even while unused. On
      the owner's knob the same day a file came off the card at 0.8 MB a second and went
      onto it at 0.5, which is what USB carried each way. The card is read and written
      without C's 128-byte buffer and through internal memory, or it is the limit: it was
      read at 0.5 MB a second before that and 2.8 after.
      TinyUSB's serial port is told to take 2 KB for each transfer
      (`CFG_TUD_CDC_RX_NEED_ZLP`, `os/CMakeLists.txt`): it took one 64-byte packet, and
      filling a card ran at 0.5 MB a second through a screen's hub and 0.2 straight into the
      Mac. It is now 0.3 there, which is the Mac's own serial driver: it sends 384 bytes at
      most, once a millisecond. Coming off the card is 0.8. USB at this chip's speed carries
      1.2 at the very most.
    - **The cable's speed is good enough** (owner, 2026-12-18: "It works slowly and that's
      good enough"), after a card was backed up at 0.5 to 0.8 MB a second and filled at 0.6
      to 0.7 on a Mac and in Ubuntu. Sending the card over Wi-Fi is in `BACKLOG.md`, not built.
  - **The Emit Machine's film is kept out of git, in a store, and is a pack of its own**
    (owner, 2026-12-17 and 2026-12-18; `tools/film`). The store is the GitHub release
    `film`, a prerelease so that a knob's "latest" never finds it, with every cut kept as
    `emit-<the start of its SHA-256>.bin`. git keeps which cut is the film
    (`docs/emit/sha256`) and its version (`docs/emit/version`). `tools/pack emit` makes
    `emit.pack`, a release's part `emit`, which a knob keeps at `assets/emit.pack`. Why:
    every cut would have added 86 MB to the history, and a cut can't be rendered again
    byte for byte, as its pictures come from a model whose weights change, so it is kept
    as an original is. In the console's pack, every change to the pages fetched the film
    again. Sharding it into git (the owner's suggestion) was weighed: it passes GitHub's
    limit on a file, and still adds every cut whole to the history.
  - Christmas 2026 presents: flash the release build, then give each knob its own welcome
    and any private games. The personal welcome matters most.
- **Order:** build the OS and engine against two target games, Would I Lie to Yule and
  Colossal Cave, then add games. The prototype's three fixes (going back, the unready warning,
  rejoining by name) were tried on the knob by the owner and work (confirmed 2026-12-12), so
  that step is done.
