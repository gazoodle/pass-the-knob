# Handover

Written on 2026-12-13, at the end of the session that built the games level and tic-tac-toe.
The session before it built the table, the WebAssembly host, packs, and Would I Lie to Yule as
a game on the console. Read `CLAUDE.md` for the decisions and
the commands. This file is what the next session needs to know that those don't say.

## Where things stand

The knob runs Knob OS 0.12.2, a development build, on the owner's home network, with
`console.pack`, `games/tictactoe.pack` and `games/yule.pack` on its card. 0.10.0 went on over
USB on 2026-12-13, and 0.10.1 and the packs over Wi-Fi with `tools/push`, with nobody scanning
a code.

Shown on the knob so far, from its log: the engine starts on its thread, the card is listed,
packs are fetched and put in place, both games are accepted, the console's pages are served
from its pack, and an update over Wi-Fi restarts into the new firmware.

Nobody has yet touched the knob since 0.10.1 went on. Nothing below has been seen there: the
games level, a hold, tic-tac-toe, Yule, or any phone on a page.

Later on 2026-12-13 the usage modes were built, in the firmware and in `console.pack`: the round of pages follows who is
about (`engine/navigator.h`), the first at the table may pick the game on their phone, the table
empties after ten minutes with no page open, and a knob can be given its own welcome at
`/config`. A phone can be made the big screen, which Yule's page shows the lobby, the table's
progress and the leaderboard on (`engine/table.h`, `games/yule/web/src/BigScreen.jsx`); the
new `yule.pack` has it. The web server now closes a dead phone's connection by TCP keepalive within a
minute, which the emptying depends on. Those packs and 0.11.1 went onto the knob over Wi-Fi the same day; nobody has touched it since.
0.11.1 added the settings page restyled as `os/main/settings.html`, its
data at `/config/state`, a skin for it from the console's pack, twelve phones on the knob's own
Wi-Fi, and no warning for a welcome that isn't there. Its page was looked at once in a real
browser with settings showing; the locked view and the buttons were run under Node only.
0.11.2 and its packs went onto the knob on 2026-12-13: an About page
at `/about`, the maker's line at the foot of every player's page, and Yule's big-screen lobby
fitted to one screen. These were looked at in a real browser, the Chromium that Playwright
keeps in `~/Library/Caches/ms-playwright`, against `tools/sim` and a stand-in for the knob.
Host tests, `tools/screens` and the pick through
`tools/sim` with two scripted phones all pass; the settings page's new script was run under
Node only, never in a browser.

- The first fault the knob found was in `engine/pack.h`: on a 32-bit chip, stepping past an
  entry of no length (a folder in the tar) went 4 GB down the pack, so every game was left
  out. This computer's `size_t` is 64 bits, so no host test can show it. Arithmetic on
  `size_t` that subtracts is the thing to look for when the knob disagrees with the tests.
- No painting exists yet. Every picture on show is the engine's placeholder.

0.11.3 followed the same day, uncommitted like 0.11.2. The owner had found the menu stuttery,
and 0.11.2's log of slow events showed why: 500 ms to reach the games' page whenever the
welcome had been shown since, because one picture was kept and the welcome displaced it.
0.11.3 keeps every picture once made, splits a slow event's time into card and frame in the
log, and adds an About page as the last of the knob's round (`Board::version()` is new in the
contract). On 0.11.3 the games' page took 495 ms once and under 100 ms after, but every page
still took 70 to 110 ms, 46 of it sending the frame, and the owner still found it laggy.
0.11.4 runs the chip at 240 MHz and compiles for speed (`os/sdkconfig.defaults`); both had
been ESP-IDF's defaults, 160 MHz and `-Og`. A frame now sends in 23 ms. Page times on 0.11.4
are not measured: nobody has twisted it yet. `-O2` objected to two `strncpy` calls in
`os/main/wifi.cpp`, now `std::string::copy`, and the knob joined the home network with them.
The first push of 0.11.4 failed when the home network dropped the knob part-way; the knob
said so and kept 0.11.3, and the second push worked. The owner found 0.11.4 better but still
not tied to the dial's clicks, and put that in `BACKLOG.md` to move on.
0.11.5 and rebuilt packs went on the same day: a red heart drawn in the maker's line on the
knob's About page, and the line reworded to "Made with [heart] by @gazoodle" everywhere.

0.11.6 went onto the knob on 2026-12-13, uncommitted. The owner found the two About pages disagreeing and the
browser's badly laid out. The firmware now makes the words once and both show them, the
battery reads "USB power" above 4.35 V, and `tools/look` photographs the firmware's pages for
a usual, a longest and a bare knob. Only the top of the settings page is in its pictures.
0.11.6 also serves the card's files at `/card` in a development build (`os/main/files.cpp`).
The card is 84% full of what it shipped with: videos, music, clock faces and fonts, 420 MB in
118 files. They were copied to `~/esp/backups/knob-sd-card-2026-12-13/` at about 0.1 MB a
second; nothing on the card has been deleted, which is the owner's to decide.
0.11.7 makes file names UTF-8 (`os/sdkconfig.defaults`): three music files with Japanese and
Chinese names were listed but couldn't be opened.
0.11.8 raises the TCP send buffer and window from ESP-IDF's 5760 bytes to 65534, lets the
network stack use the PSRAM, and logs each `/card` download's time on the card and on the
Wi-Fi. A file now leaves at 1.0 MB a second, up from 0.26: 97 MB took 59 s reading the card and
36 s sending. The backup is whole, all 118 files at their listed sizes.
One outage is unexplained: after a download was cut off at 33 MB the knob answered nothing,
not even a ping by address, for about four minutes. Reading its USB console to see why
restarted it, so the evidence went. It has not recurred in two later downloads.

0.11.9, uncommitted, adds the dev page (`CLAUDE.md`), `tools/show` and `tools/font-specimen`.
Seven pictures are on the knob for the owner to choose the small font sizes the Cave wants:
a line at each of 10, 12, 14, 16, 18 and 20 px, then a screenful at each. Codex's plan for the
sizes is in `games/colossal-cave/IMPLEMENTATION-PLAN.md`.
The owner chose, and 0.12.0 with engine 0.2.0 has them: five more fonts, 12, 14 and 16 medium
and 48 and 64 bold, as `Font::fine`, `reading`, `note`, `banner` and `giant` (`CLAUDE.md`).
0.12.1 with engine 0.2.1 adds 96 bold, `Font::poster`, and 0.12.2 with engine 0.2.2 adds 36
medium, `Font::heading`.
That is the "shared small fonts" step of Codex's plan done; its plan and the Cave's code have
not been changed to use them. Specimens of 48 and 64 are on the dev page, not yet looked at.
The five older fonts are byte for byte as they were.

The horse race (`games/horserace/`) was built on 2026-12-13 and played on the knob the same
day, five cups with four phones, a big screen and a child on the knob. It was liked. Races took
20 to 23 seconds. Two faults were seen, the big screen not changing at the end of a race and
slightly jerky horses, and neither is explained: they are in `BACKLOG.md` with what is known,
beside the handicap's numbers and the features asked for next. The owner has decided that
scores and leaderboards move into the engine (`CLAUDE.md`), and that is not started: the
design proposed, and the two questions left with the owner, are in `BACKLOG.md`, with game
controllers on the second chip, which wants the same place at the table for a player with no
phone.

## The knob trial, which is next

0.11.5 and the new `console.pack`, `yule.pack` and `tictactoe.pack` are on the knob.

1. Twist to the games, tap, and play tic-tac-toe: it needs no phones, so it tries WAMR and
   the touch screen with nothing else in the way. Hold to leave it, and hold to go back up.
2. Play Yule with real phones. The first to join picks it on their phone; the settings code and
   the reset should be gone from the round from the first page opened. Open
   `http://pass-the-knob.local/?big-screen` on a television or an iPad first, and watch it.
3. Give the knob a welcome with words and a photo at `/config`.
4. Read `/log` afterwards, whatever happened.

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
- A locked or departed phone's connection closing by keepalive, and so the table emptying ten
  minutes later. If an iPhone keeps answering keepalives while locked, its page still counts.
- The welcome's photo made in the phone's browser and posted, 259 KB in one request.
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

- The prototype still holds `embed.mjs` and `docs/firmware-release.md` (`BACKLOG.md`). Pages
  now come from packs, so `embed.mjs` has no use here.
- Both sessions' work is committed. Nothing has been pushed.
- The paintings: one for the games' page and one for each game, 360 by 360 (`BACKLOG.md`).

## After the trial

Colossal Cave, the second target game, and whatever the trial finds. The
[Colossal Cave artwork handover](games/colossal-cave/README.md) links the galleries, masters,
previews, and manifest. Knob integration is the next Colossal Cave task.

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
