# Handover

Last brought up to date on 2026-12-14, when Starts With… was committed. Read `CLAUDE.md` for the decisions and
the commands. This file is what the next session needs to know that those don't say.

## Where things stand

The knob runs Knob OS 0.16.0, a development build, flashed over USB on 2026-12-14. It was
factory reset that morning, and by the afternoon it was on the home network again, so
`tools/push` reaches it at pass-the-knob.local with nothing set. If it is ever its own Wi-Fi
only, join this computer to "Pass the Knob" and use `KNOB=http://192.168.4.1 tools/push`. Its
card has `console.pack` and all seven games, with Colossal Cave hidden. Before 2026-12-14 it ran 0.15.2 on the owner's home network. 0.10.0 went on over
USB on 2026-12-13, and 0.10.1 and the packs over Wi-Fi with `tools/push`, with nobody scanning
a code.

0.16.0 with engine 0.6.0 (2026-12-14) leaves out a game whose pack has a `hidden` file, which
Colossal Cave's now has, and has what Round the Houses needs (`CLAUDE.md`): seats for people with no
phone, ages, passing the knob, and a score for a pair. The firmware and the three packs it needed (`console`, `describe`, `colossal-cave`) went on
the knob on 2026-12-14, and its log says the cave is hidden and left out. Pushing one pack
while the last is still being put in place is refused with a 409: wait and push again.

Round the Houses has been played only by its tests, in `tools/sim` by a script acting as four phones,
and looked at in pictures of its dial and pages. Nobody has played it. Later on 2026-12-14 it
gained a second way to play, each for themselves with a quizmaster who changes each round
(`CLAUDE.md`), which an odd table always gets, and sitting out. The owner had tried the game
on the knob with two and three at the table, where it could not be played. The new pack is on
the knob. It was played through in `tools/sim` with three phone pages and a big screen in a
headless browser, and its dial screens are in `tools/screens`. The words on its page and dial
for this, and its new description, "Describe it without saying it. In pairs, or each for
themselves.", are drafts the owner has not read. The owner approved its
lists (`games/describe/lists/`, 868 words and 406 easier ones) and its name on 2026-12-14.

0.14.7 (2026-12-13) turns the screen on the board's task and sends the last frame again, since
the turn used to change nothing until the next page was drawn, and adds `welcome/bare`, a
checkbox at `/config` that leaves the knob's own words off the welcome. From the log the knob
takes both; nobody has yet watched the screen turn or seen the bare welcome on it.

0.15.0 with engine 0.5.0 (2026-12-13) gives a clean knob two pages, the welcome and "What
next" (`engine/guide.h`), until the instructions are accepted, which `state/console/accepted`
on the card records. The welcome has no page marks of its own. It is counted in the
others' again from 0.15.1, after the owner tried it uncounted. `/help` is a new
firmware page (`os/main/help.html`) with a Help button to it on the landing page. The owner
has not yet approved the words of "What next" or of the help page: both are drafts.
`tools/look` now photographs whole pages, and `tools/sim` starts as an accepted knob.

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

Later on 2026-12-13 the scores went into the engine, uncommitted: 0.13.0 with engine 0.3.0
(`engine/scores.h`, and `CLAUDE.md` for what was decided). A game reports points and says
when it is over, the engine draws a leaderboard on the dial and tells the phones, and the
evening's medals have a page in the knob's round and a place on the console's page. The first
at the table says who holds the knob on the console's page, and the horse race's naming box is
gone. What the four games did the same way is in `games/sdk/knob.h`. The firmware and new
packs for the console, Yule, tic-tac-toe, the horse race and Ravenous Raptors are on the knob,
which restarted into 0.13.0 and put each pack in place. A horse race cup was played through
in `tools/sim` with two phones and a big screen in a real browser, and the screens were looked
at (`tools/screens` now draws Raptors, the evening and the longest leaderboards). Nothing of
it has been seen on the knob itself: nobody has played a game on 0.13.0. `BACKLOG.md` lists
what the scores left open, the first being that the horse race's cup and Raptors' round now
end on the standard leaderboard, which the owner has not judged. Colossal Cave was being
brought over by another session at the same time and was not touched: its pack was not
rebuilt or pushed, and it does not use the new helpers or the scores.

Colossal Cave was brought over later on 2026-12-13, uncommitted: 0.14.0 with engine 0.4.0,
and `colossal-cave.pack`. Codex had built a playable slice with two rounds of dial design
(`games/colossal-cave/IMPLEMENTATION-PLAN.md`, which is its plan and is not kept up). A review
found the object names one out from the sixth on, so the bird was "door" and the food could
not be taken, and the owner chose a third round of the dial, which `CLAUDE.md` records. What
was built:

- The dial as `games/colossal-cave/main.cpp`'s header describes it, and saving: every command
  is kept on the card and the game offers Continue. That needed the games' contract to grow by
  `knob::save()` and `knob::load()`, and the board's by `Board::write()`.
- A factory reset now empties `state/`. A development build removes files at `/card` with
  `curl -X DELETE`, and the owner had the whole card cleared that way: it was 84% full of what
  it shipped with. `console.pack` and the four other games were pushed back afterwards.
- `tools/sim`'s dial takes a drag as a swipe. `tools/screens` draws twenty of the Cave's
  screens if its pack has been built, and `tools/test` checks the Cave's words against the
  original program's vocabulary (`games/colossal-cave/cave_test.cpp`).
- The Cave's pack builds with the Pillow that `/usr/bin/python3` has.
- The pack is on the knob, and getting it there took 0.14.1 to 0.14.4. It first came at 68 KB
  a second and broke off four times. The cause was the Wi-Fi driver's 32 receive buffers
  against a TCP window of 45 packets, so the end of every burst was dropped and sent again a
  second later. With 64 buffers (`os/sdkconfig.defaults`) all 53 MB arrived in 90 seconds.
  The knob also now joins the strongest of a network's access points (`os/main/wifi.cpp`): it
  had once joined one at -94 dBm. A fetch logs every 4 MB how long the Wi-Fi and the card
  have each taken (`os/main/packs.cpp`).

- With the Cave's pack on the card, opening the games restarted the knob: finding a file in a
  pack read every file's header, each read opened the pack afresh, and the Cave's has 205.
  0.14.5 keeps a file open for the length of one event (`os/main/board.cpp`), and 0.14.6 with
  engine 0.4.1 reads an index that `tools/pack` puts at the front of every pack
  (`tools/index-pack`, `engine/pack.h`). The games then opened in 0.3 s, where it had been
  over 10. A pack built before the index is still read the long way, about 7 s for the
  Cave's, so rebuild and push any old one.

The owner started the Cave on the knob on 2026-12-13 and it ran, slowly (`BACKLOG.md`).
Played through on this computer: the engine with the real pack in a throwaway harness
(taking, the inventory, a phone's typed command, darkness, leaving and Continue, which came
back to the same words), and in `tools/sim` with a phone and a big screen in a real browser.
Nobody has played it on the knob. `BACKLOG.md` lists what only the knob can show, first of
all how long a room takes to appear.

**Starts With…** (`games/startswith/`) was designed with the owner and built on 2026-12-14,
and has not been on a knob. Its rules and its module have host tests, its dial screens are in
`tools/screens`, and a whole round was played in `tools/sim` by a script, with two phone pages
and a big screen in a headless browser, including a phone's page opened again part way. What
only people and a knob can show: whether 150 seconds is right for 18 questions, how long the
marking takes with a full table (the owner chose reading every answer aloud over striking
duplicates silently, knowing it is slower), the tick on a real television, and the letter's
size. `BACKLOG.md` lists them. `games/sdk/knob.h` gained `fit()`, `largest()` and `ring()`,
which Round the Houses had as its own and now shares.

**Testing games without people** (owner, 2026-12-14). The owner asked for three things: a
monkey that plays every game at random and checks what must always hold; players driven by
Sonnet, each with a persona (age, attention span, a bent such as mischief), meeting each game
first as newcomers and then knowing it; and the power going because the USB plug came out,
in both. Each run has a cap on model calls and on minutes, and one cut short says so.
Personas are invented people. The order agreed: a clock the driver moves and a seed, then a
card on disk and power cuts, then the monkey, then personas on tic-tac-toe, then Yule with
four newcomers.

- Built, and checked by hand only: `tools/sim.cpp` takes `--seed` and `--card`, and `cut` or
  `cut saving` stops it as the power going would; `tools/sim.mjs` takes `SEED`,
  `CLOCK=driver` and `CARD`, a driver may say `power cut` and `power on`, and `/dial` has a
  button to pull the plug.
- What a power cut does today: the table is only in memory, so the knob comes back on its
  welcome, every phone's token is unknown (`you: -1`), and everyone types their name again.
- A `sync` line for `sim.cpp`, so that a driver over the WebSocket knew when the engine had
  finished with its input, was being added when that session crashed, and was never made.
  The monkey doesn't need it: it runs the
  engine in its own program on a fake board, so each step is done before the next.
- `tools/monkey` was built on 2026-12-14 and replays a seed exactly. Its JSON and UTF-8 checks
  were tried on good and bad text, and its two secrecy checks were seen to fire on a copy
  made to break them. On the real games it finds no crash, hang, failed game, bad message or
  leaked answer. It finds games with no way out (`BACKLOG.md`, leaving any game part way) and
  the seats lost to a power cut (above), so it exits 1 and is not in `tools/test`: it can go
  there once those are mended, with few enough runs to keep the suite in its 15 seconds.
  It leaves out hidden games unless given `--hidden`; the Cave more than doubled its time.
  Its phones know each game's messages (`said` in `tools/monkey.cpp`): a new game wants a line
  there, or it is only twisted and tapped.
- `tools/playtest`, the personas, is not started. It needs `playwright-core` in
  `tools/playtest/` and `ANTHROPIC_API_KEY` in the shell, neither of which is there. Players
  get only what a person at the table has: their own phone, the knob's screen if they can see
  it, the big screen, and what others say aloud. They don't run as Claude Code agents, which
  could read the repository.

## The knob trial, which is next

0.16.0 is on the knob, with `console.pack` and every game's pack; Starts With…'s went on in
the afternoon of 2026-12-14. Of the games, only the horse race has been played on the knob (2026-12-13, before the scores
moved into the engine), and the Cave started there once.

1. Twist to the games, tap, and play tic-tac-toe: it needs no phones, so it tries WAMR and
   the touch screen with nothing else in the way. Hold to leave it, and hold to go back up.
2. Play Round the Houses with two pairs and with three people, and Starts With… with real phones and a big screen
   (`BACKLOG.md` lists what each needs judging).
3. Play Yule with real phones. The first to join picks it on their phone; the settings code and
   the reset should be gone from the round from the first page opened. Open
   `http://pass-the-knob.local/?big-screen` on a television or an iPad first, and watch it.
4. Give the knob a welcome with words and a photo at `/config`.
5. Read `/log` afterwards, whatever happened.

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

- Everything up to Starts With… is committed (2026-12-14). Nothing has been pushed to the
  remote. `.vscode/` is left out of git.
- The paintings: one for the games' page and one for each game, 360 by 360 (`BACKLOG.md`).

## After the trial

Whatever the trial finds, and the owner playing Colossal Cave on the knob for the first time.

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
