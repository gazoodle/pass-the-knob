# Handover

Written on 2026-12-13, at the end of the session that built the games level and tic-tac-toe.
The session before it built the table, the WebAssembly host, packs, and Would I Lie to Yule as
a game on the console. Read `CLAUDE.md` for the decisions and
the commands. This file is what the next session needs to know that those don't say.

## Where things stand

The knob still runs Knob OS 0.8.1, flashed over USB on 2026-12-13, on the owner's home
network. Everything below was built and checked on the computer. None of it has been on the
knob.

- The engine has the table, reads packs, runs a game's module in WAMR, and the navigator has a
  page for each game on the card. `tools/test` passes.
- Yule is a module (`games/yule/main.cpp`) and a pack. Its dial screens were ported from the
  prototype's `firmware/yule.h` and looked at with `tools/screens`. Its phone page is the
  prototype's with only `src/api.js` changed, and its built stylesheet is byte for byte the one
  the page built before that change.
- A whole evening was played in `tools/sim` on 2026-12-13 with three browser phones and the
  real packs: joining on the console's page, the phones following to Yule's page, the briefing
  with both parts, a nudge from a player and from the quizmaster, a reload that kept its seat,
  the stories, the vote, the reveal, the final scores, and leaving for the menu. No page
  reported an error.
- The navigator's round now has one page for the games, and a tap opens them: a page for each
  game with its picture, name, description and the table's size. A hold goes back. The knob
  objects before a game starts if the table is the wrong size for it, and plays it on a second
  tap. Eight or more games are marked by a ring. Checked in the tests, in `tools/screens`, and
  in `tools/sim` with the real packs, where a script played the knob.
- Tic-tac-toe (`games/tictactoe/`) is the second game: played on the knob, against the knob.
- No painting exists yet. Every picture on show is the engine's placeholder. `tools/art` was
  tried on a made-up painting, which came out right behind tic-tac-toe's page in the sim.
- Knob OS 0.10.0 builds (`os/build/knob-os.bin`, 1.49 MB). It is a development build.

## The knob trial, which is next

1. Put 0.10.0 on the knob. Over USB from `os/`: `idf.py -p /dev/cu.usbmodem<n> flash monitor`.
   Or without USB, one last scan of the settings code, as `CLAUDE.md` says. After that,
   `tools/push firmware` needs no scan.
2. `tools/pack` and `tools/push` for each of `console`, `tictactoe` and `yule`.
   `/log` says when each is in place. Yule's pack needs `games/yule/web/.env.local` for the
   host's greeting. This session wrote that file from the prototype's page.
3. Play tic-tac-toe first: it needs no phones, so it tries WAMR, the card and the touch
   screen with nothing else in the way. Then play Yule with real phones.

What only the knob can show, in the order it would fail:

- WAMR starting on the engine's thread, and a module loading. On the main task it would have
  stopped the firmware (`os/main/main.cpp` says why). The thread's stack is 32 KB and WAMR
  can't check it for overflow on this chip.
- The card: listing `games/`, reading a pack in parts, long file names, and a fetched pack
  replacing one that is there.
- Pages sent compressed out of a pack. Yule's script is 208 KB compressed.
- Ten phones at once. The sim had three, and one at a time loading pages.
- Frame time with a game drawing. Yule redraws only when what it shows changes.
- A picture read from the card as a game's page is reached: 259 KB each time (`BACKLOG.md`).
- A hold on the glass: the games level and tic-tac-toe both go back on one.
- Whether the darkened pictures and the dithering look right on the real panel.

Still not seen on the knob from before: the pages on the knob's own Wi-Fi, the factory reset
page's steps, the turn and brightness controls, and the restart when the engine hangs.

## Open faults

- **The log was not saved across the factory reset or the restart that joined the home network
  afterwards.** `/log` on 2026-12-13 still showed the log saved by the update from 0.7.0. Both
  of those restarts go through `restart_soon()` in `os/main/config.cpp`, on a task of its own
  with a smaller stack than the update's, and the update's save works. The cause has not been
  found: reproduce it over USB with the serial log before changing anything. The trial's USB
  flash is the time to do it.
- **The battery reads 4.6 to 4.8 V**, which is too high for a cell. The knob may have been on
  USB power each time, or the divider in `os/main/battery.cpp` is wrong.

## Things a reader would not guess

- The three fonts that were already there were drawn again by a newer FreeType when two were
  added, and about 130 of their 150,000 values changed. The navigator's tests still pass.
- `os/sdkconfig` was made afresh from `sdkconfig.defaults` for 0.9.0. Apart from WAMR's
  options and `CONFIG_KNOB_DEV` it came out the same as the one before.
- The fake games in `engine/navigator_test.cpp` are never run, so their `game.wasm` is a few
  bytes of nothing. Only `title` and `game.wasm` being there makes a pack a game.
- A hold in `tools/sim` is the screen pressed for half a second.
- The dial page of `tools/sim` shows what the engine drew. It does not show what the knob's
  glass and touch do to it.

## For the owner to decide

- **`games/colossal-cave/` is untracked**, and stays so until the owner says (`CLAUDE.md`).
- The prototype still holds `embed.mjs` and `docs/firmware-release.md` (`BACKLOG.md`). Pages
  now come from packs, so `embed.mjs` has no use here.
- Both sessions' work is committed. Nothing has been pushed.
- The paintings: one for the games' page and one for each game, 360 by 360 (`BACKLOG.md`).

## After the trial

Colossal Cave, the second target game, and whatever the trial finds.

## Working with the knob

- Flash over USB from `os/`: `idf.py -p /dev/cu.usbmodem<n> flash`. Confirm the chip first
  with `esptool.py -p <port> chip_id`: it must be an ESP32-S3.
- `curl http://pass-the-knob.local/log` reads its state and log while it is on the home network.
- Look at a screen before it goes on the knob with `tools/screens <folder>`, and play a change
  through in `tools/sim`.

## What made this session slow

The owner found it painful, and said so. Two causes to avoid:

- Stand-ins that had to be replaced: the test screen, the hold that gave permission, the upload
  page. Each cost a round of building, loading and trying. Build the designed thing first.
- Faults found on the knob that a check on the computer would have caught: the unregistered
  WebSocket, the full event queue, the settings page locking itself out. Test on the computer,
  render the screens, and run a page's script before asking the owner to try anything.
