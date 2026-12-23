# Handover

Brought up to date on 2026-12-15, when it was cut down to what is open. The history of how
finished work was checked is in git (`git log -p HANDOVER.md`).
Read `CLAUDE.md` for the decisions and the commands, and a game's `DECISIONS.md` before
changing it.

## What comes next

**The practice round, going back and one list of questions asked** (2026-12-22) are built
and have not been on a Knob or played by people. `docs/practice-round-brief.md` ends with
what was built and every choice that was the builder's, and `BACKLOG.md` has what is left.
`tools/test` passes and `tools/monkey` plays the practice round. Before a release, each
game's practice is to be tried on the development Knob, and the owner is to read the words
the knob says. How Much of a Knob?'s failure to load on 2026-12-22 is still not explained.

**2026.12.9 is published** (2026-12-23), and is what GitHub offers every Knob. It is
everything in `CHANGELOG.md` under that heading: Safecracker, the practice round, the swipe
back, "Abandon game?" on a hold, the dial's choice chips, the battery's switching off and
the rest. The practice round and Safecracker had not been played by people on a Knob when
it went, and the development Knob's running out of internal memory (`BACKLOG.md`) was not
explained. No Knob has yet been seen to find it and install it.

**Gifts, their records and two releases** (2026-12-22). 2026.12.7 and 2026.12.8 were
published that day. 2026.12.7 is everything since 2026.12.6: Christmas Cracker, Well,
Somebody Did, the cloner, the marshal's page and the hang's fix. 2026.12.8 shows a welcome a
Knob was given after the film, which no Knob with games on its card had done.

The first gift is made: Knob No. 1, one of the ten bought Knobs, on 2026.12.8 with the
owner's Christmas welcome and a signed record that says who it is for. The owner saw its
welcome on the dial. Its record survived a factory reset, which was the first time that was
tried. Everything after its first flash was done over the cable and the Knob's own Wi-Fi with
nobody touching it, and `BACKLOG.md` says how, under "Cloning a Knob, and where a Knob came
from", with what is left: the flasher keeping a record through a reflash, records for DEV
and P1 to P3, and showing a record on the Knob. The owner's welcome picture is in
`private-welcome/`, which git ignores.

`tools/gift` now does all of that in one command, on the published release and with no new
firmware (2026-12-22). It runs the flasher, and once the main chip is written it asks who the
Knob is for and its number, signs the record and writes it into the chip's settings over the
cable, then reads the Knob's log and refuses the gift unless the Knob says its own number.
The card gets the welcome. Its parts were each tried on the DEV Knob, whose settings were
put back after, but **no gift has been made with it from end to end yet**: the first one is
the test.

Owed by the owner: a backup of `~/.config/pass-the-knob/provenance.key`, which has now signed
a record on a Knob that has left. The README has four badges after Casa Mia's (owner, 2026-12-22): stars, downloads, the
release and the licence. Downloads is every file of every release, whoever fetched it
(owner: "downloads are downloads").

The development Knob has Knob OS 2026.12.9-b1 and the same welcome, put there to try it.
2026.12.9-b1 draws the About page from what the second chip last said (`learn()` in
`os/main/link.h`), not by asking it each time. Its facts came in 0.03 to 0.05 seconds over
the web where they took 0.13 to 0.26. Not yet looked at on the dial, nor tried with the
second chip stopping and starting.

**Knobs are with other people now** (owner, 2026-12-22; the ruling is the first of
`CLAUDE.md`'s decisions): no release may break what works, releases go on until 2026-12-24
and then none is published until the 27th or 28th. The owner has UX issues to raise
before then.

The Christmas box labels in product/box-labels.pdf align on Avery L4715-20 at
100% scale. On page 2, cut DEV and P1 to P3 at the grey line. Fold 09/10 and 10/10.

The leaflet and the final still after the film share the TM in tools/cold_forged.py.
The 2026-12-22 PDF uses the game list from 5c39c6a to keep the six inside
panels unchanged. Regenerating with Cracker included currently reduces the
type from 5.5 to 5 pt. Check the print size and scan the QR after printing.

When UK registration is confirmed, review the pending notices in README.md and
os/main/about.html. Keep personal details and filing documents out of the repo.

**Before handout**, complete the mandatory battery work and record the bench results
listed in `BACKLOG.md` under "Before a knob leaves the house" (feedback 5e).

**`docs/user-feedback-2026-12-15.md` is the work list**: what the owner found playing the knob
with one other adult on 2026-12-15, with a recommendation for each, six decisions still owed
by the owner, and a suggested order (the horse race's hurdles first, then updates from a
release). Take it a section at a time. The hurdles, updates, the Trivia
reveal, Round the Houses and Starts With… (sections 7, 8, 3, 6 and 5a to 5c) are done, but
for 6d: whether the adjudicator and the asking for partners go is the owner's to say.
Sections 2, 5e (the battery) and 9 are left, and the second pass of the pulse for what waits
for someone, through every game (`BACKLOG.md`), which is part of section 2.

The look and feel (`docs/look-and-feel.md`) has steps 1 to 5 built: every page is on the kit.
Steps 6 to 8 are not started; step 6 is the dial's kit. Which comes first, the feedback or
step 6, is the owner's to say.

The owner wants to revisit [The Eye and other things that live in the dial](docs/the-eye.md)
on the Mac. Add the earlier Eye ideas and any decisions there. The sketches are open for
discussion, including how a player gets back to the game.

**Cloning a Knob and the record of where it was made** (2026-12-21, uncommitted when
written): `BACKLOG.md` has the design, what is built and what is left, under "Cloning a
Knob, and where a Knob came from". On 2026-12-22 the owner cloned the development Knob
(Knob OS 2026.12.7-b18) onto a new one from the dial, main chip and card, in about four
minutes. b21 adds the second chip and makes a clone safe to do again, and the owner said the same
day that it "seemed to work fine": `BACKLOG.md` says what is left. Next: play on the clone. The About page is now always in the round (owner, the same day).

**After the second pub evening** (2026-12-20, uncommitted when written; `CHANGELOG.md` lists
it for owners). The owner's notes from the pub led to these, all on the development knob at
Knob OS 2026.12.6-b1 and none yet played by people:

- The battery's warning and the "Same table?" question are the engine's screens
  (`engine/power.h`, `engine/stopping.h`), and the board tells the engine the power at its
  heartbeat (`battery::changed()`). The knob was on USB, so no warning has been seen on a
  knob, and the voltages are still `docs/battery-bench.md`'s.
- A big screen that has the whole screen frames the next page (`frame()` in `web/table.js`).
  Seen in headless Chromium only: the owner's television and iPad are the test.
- Each game's `how` file is its briefing (`web/kit/HowTo.jsx`). The words are the builder's
  and the owner has not read them. It shuts at the first go-ahead given, which was not seen
  happening, as the one phone in the simulator had no go-ahead to give.
- Finished games are kept in `state/records` with a phone's time (`engine/records.h`, and
  `clock()` in `engine/engine.h`), and the marshal's page lists them.
- The marshal's page (2026-12-22, `web/kit/Marshal.jsx` and `web/kit/marshal/`): a Marshal chip
  at the top right of the marshal's phone opens People, Game, Knob and Records over any page.
  The cards for the knob's holder, people with no phone and picking a game are gone from the
  console's page. Looked at with the worst table at three widths, and worked in `tools/sim`
  with six people added by name and records read off the card. Not yet on a knob or a real phone.
- Pub Quiz: one spelling slip is right, a ruling needs a twist before the tap, the marshal
  overrules a mark from their phone at the reveal, and going on from an answer is a
  go-ahead (`games/pubquiz/DECISIONS.md`). The overrule was looked at on a phone
  with made-up teams and has not been played.
- A low battery asks a running game for a break, which is how Trivia shows the warning
  between two questions.
- The knob's Get Ready is a fuse round the rim (`engine/ready.h`), with clicks that grow to
  a buzz at "Go", and a film takes its place when the console's pack has one
  (`engine/film.h`). **Where the film goes:** make a video of 5 seconds, or 5.5 with its own
  "Go", with the 3 coming up at 2 seconds for the shorter Get Ready, then
  `tools/countdown <video>`, which writes `web/ready.bin`, then
  `tools/pack console && tools/push console`. The current film is Sonar, 5 seconds with
  the engine drawing "Go". The shorter countdown starts at frame 48. A stand-in played in
  `tools/sim` at every frame. Not seen on a knob: how many frames a real card manages
  (the log says "The countdown's film showed N frames" after each), and how the two new
  haptic effects feel (`os/main/haptic.h`).
- Not started: one declared role for the knob in each game, and thinning what a phone shows
  during a round. `engine/engine.h` is 475 lines and `os/main/board.cpp` 597: split before
  adding to either.

**Releases and the flasher** (brought up to date on 2026-12-19). The repository is public and
`tools/release publish` has made four releases:

- 2026.12.1 (2026-12-18). Its Knob OS fails an update that wants Knob OS and any other part:
  two HTTPS connections at once run it out of memory. Fixed in 2026.12.2-b1, where Knob OS is
  fetched last.
- 2026.12.2 (2026-12-18), a prerelease now. Its Knob OS made every knob restart for ever once
  its card had been filled (`BACKLOG.md` has the cause).
- 2026.12.3 (2026-12-18), Knob OS alone, with that put right.
- 2026.12.4 (2026-12-19), the latest: Knob OS, the engine and every game changed, for the
  games' covers and Trivia without phones, and the flasher's output is drawn by Rich. A knob
  still on 2026.12.1 can't take it from its Update page and is set up with the flasher instead.

A new knob is set up by `tools/flasher/`, one line from the latest release, and the README
says how, what to expect and what has been tried. From a Mac the whole job has been done
several times: a knob as Waveshare ships it, with and without a backup, and one knob put back
from its backup (2026-12-19). From Ubuntu and Windows in virtual machines, all but the second
chip. `BACKLOG.md` has what is open there.

Next (owner, 2026-12-19): release 2026.12.5, set up two knobs from it and play,
then draft an email or post for The Pi Hut. The first-use guide and seven game
updates are committed locally. Nine visible games now work without phones.
Would I Lie to Yule? still needs three connected players. See
[the playtest notes](docs/pick-up-and-play.md) for the hand-off trial.

**The knob hung three times on 2026-12-21** (Knob OS 2026.12.6-b3, in Pub Quiz with three
phones), and after the first its pages never came back until it was switched off and on.
The owner released 2026.12.6 that night all the same (2026-12-21), as there was no release
at all, and its notes say a knob may restart itself. Later that night one way to hang was
found and mended in Knob OS 2026.12.7-b3, which is on the owner's knob and is not released:
browsers that stop reading held the web server, the engine waited behind it, and the server
could then wait on itself for ever. Whether that was the owner's hang is not known.
2026.12.7-b1 and later keep the log through a watchdog restart, which 2026.12.6 does not,
whatever its code says. `BACKLOG.md` has the evidence and what is left.

**Releases 2026.12.1 to 2026.12.5 and their tags were deleted from GitHub and from here**
(owner, 2026-12-20), because each carried the withdrawn permission to sell preloaded Knobs.
2026.12.6 is the first without it. The `film` release is kept. The commits remain: 2026.12.5
was 0d10c0e.

Not yet seen: a release build finding a release on GitHub from its Update page since
2026.12.1. The knob on the owner's USB cable on 2026-12-19 is a development build, which has
no release address until it is given one (`CONFIG_KNOB_RELEASES` is in `os/sdkconfig.release`
alone), and its log says so: "the knob has not been given a release's address". A knob set
up by the flasher is a release build, and should show an Update page for a newer release
once it has joined a home network and been switched on again.

The Emit Machine's film is not in git: `tools/film` keeps it in the release `film` on GitHub.

## Where things stand

- The knob runs Knob OS 2026.12.1-b14 (`tools/version`), a development build, on the home network,
  so `tools/push` reaches it at pass-the-knob.local with nothing set. If it is ever its own
  Wi-Fi only, join this computer to "Pass the Knob" and use `KNOB=http://192.168.4.1 tools/push`.
  Its second chip runs 2026.12.1-b1, and its card has `console.pack` and the seven games
  that are not hidden, each with its version: all of that arrived as an update from a release
  on 2026-12-15, in 39 seconds, and a second update of Knob OS and one game followed.
  Pub Quiz, the eighth, was pushed on 2026-12-16.
- Cold Forged lives in `console.pack` on the SD card from console 2026.12.1-b11.
  Run `tools/ignition > web/ignition.bin` to render it, then `tools/pack console && tools/push console`.
  For timing alone, edit `web/ignition.ms` (4900 ms), then rebuild and push just the console pack.
  OS b14 accepts 1000 to 10000 ms and defaults to 3500 ms for older packs.
  The next boot plays the new film. Keep the 84 frames and the final 720 × 720
  still with the O in the same position. The firmware draws the live welcome and the twist.
  A missing movie skips the introduction.
- The knob's release address is this computer's, port 8000. `tools/release` makes a release
  from what is built and `tools/release serve` serves it. With nothing serving, the knob says
  at each start that it couldn't look, and carries on.
- Colossal Cave's pack on the knob is from before the kit (`BACKLOG.md`).
- Nothing has been pushed to the remote. `.vscode/` is left out of git.

## Built and not yet tried on the knob

- The Update page's gesture, and the hold on the About page that looks again (`BACKLOG.md`).
- A long hold on the glass to stop a game, and the board's timer for it (`os/main/board.cpp`).
- The marshal's "Abandon game" (0.29.1).
- Trivia's reveal with real players: the faces flying to the answers (`?mock=bigfamily` shows
  it with a made-up table).
- Pub Quiz, all of it (2026-12-16, `games/pubquiz/DECISIONS.md`): its pack is on the knob
  and nobody has started it there. On this computer its tests pass, `tools/monkey` finds
  nothing, and three phones and a big screen played a game through in `tools/sim`. How
  answers are marked, who answers after the clue and the times are the builder's choices,
  for the owner to overrule after a table has played it.
- Starts With…'s challenges as a vote on the phones, its wait of 15 seconds on each
  question, "Looks fine", and the kit's pulse (2026-12-17, `games/startswith/DECISIONS.md`;
  `?mock=challenge`, `voted`, `same`, `allfine`, `bigmarking`, `bigvote`). Played through in
  `tools/sim` with three phones and a big screen; not yet pushed to the knob.
- Trivia's pad of four big buttons on a phone while a big screen is open (2026-12-16,
  feedback 2a; `?mock=pad`).
- Trivia's second set of questions, 1,302 in the 18 categories that aren't fan ones
  (2026-12-17, `games/trivia/questions-brief.md`): each looked up on the web, but the owner
  has read only a few. Nothing has been played with them yet, and the pack on the knob is older.
- Round the Houses for two, the cards that tell the two in a turn to put their phones down,
  and the covered word on everyone else's phone (2026-12-16; `?mock=twoplaying`, `watching`).
  Its skips without limit, the dial's tap and swipe labels, and the big screen's stage with
  the watchers shouting (`?mock=bigplaying`). The owner wants the same boldness on the big
  screen in other games (`games/describe/DECISIONS.md`).
- Yule on its kit page, and noughts and crosses' new page.
- In the lobby: a shout, a nudge or a new selfie, anyone asleep, a real television. The Nudge
  buttons in the go-ahead's bar.
- The big screen's tick before a Get Ready and in Round the Houses' last ten seconds. The Get
  Ready itself was played and liked (feedback, section 4).
- How Much of a Knob? (2026-12-17, `games/howmuch/DECISIONS.md`): its pack is on the knob
  and nobody has played it there. On this computer its tests pass, `tools/monkey` finds
  nothing in 20 runs, and one turn was played through `tools/sim` with the real page on a
  big screen. Carrying it on after the power is lost is not built. Since then its first
  round begins with the spin.
- Hot Potato (2026-12-17, `games/hotpotato/DECISIONS.md`) and the spin for who goes first
  (`games/sdk/spinner.h`). On this computer the tests pass, `tools/monkey` finds nothing in
  20 runs, and a fuse was played through `tools/sim` from the spin to the bang with the real
  page on a big screen. The owner tried the spin with the knob on a table on 2026-12-17:
  "works perfectly". What only a knob can still say: whether three beats of 0.8 seconds is
  the right time to hand it over; whether a gripping palm makes "Hands off!"
  impossible or sets off taps; and how the ticks and the rumble feel.
- Safecracker (2026-12-22, `games/safecracker/DECISIONS.md`), built in an evening from the
  owner's wish for the knob as a safe's tumbler. Its pack is on the development knob,
  which also needs engine 2026.12.9-b8 or later for the clicks' three strengths.
  On this computer the tests pass and its dial and page were looked at in pictures. The owner
  tried only the first dial, a throwaway: the missing click could be found by creeping. What
  only a knob and a table can say: whether tick, firm and tap are told apart, whether 30
  numbers and 25 seconds suit, whether the choice to share or pocket can be kept from a
  neighbour, and whether lying about a number is fun. It has no practice round. The
  throwaway is still on that knob's card as `games/safe.pack`, "Safe test".
- Noughts and crosses last among the games (owner, 2026-12-17: its `order` is 90). The pack
  went onto the knob from the stand-in (`tools/release serve`) with Knob OS 2026.12.1-b19.
- A page that an update leaves half loaded (2026-12-17, the lease's ruling in `CLAUDE.md`).
  Tried in `tools/sim` with a browser: three packs a second apart gave one reload, 4.4
  seconds after the last, and a page whose kit was refused once started by itself at 20
  seconds. Not tried on a knob through an update, nor in Safari, which is what the iPad
  has: the browser here was Chromium, as the installed WebKit doesn't match Playwright's.
- The pages' dots in two rows from eight, the upper always the longer (owner, 2026-12-17;
  engine 2026.12.1-b11, Knob OS 2026.12.1-b20). Tested and drawn here (`tools/screens`: 8,
  9, 10, 11, 12 and 14 pages, and the ring at 15). The owner saw b19's rows on the knob,
  where the upper was longer only for an odd count, and asked for this. b20 is in the
  stand-in, the knob has found it, and it is not installed. The
  help's sentence about the ring was changed for it, and that page was not photographed.
- The battery's picture on the knob's About page (2026-12-17, the ruling in `CLAUDE.md`).
  Tested and drawn here (`tools/screens`: `about-power-*` for USB, each number of bars and
  a power that isn't known), and the browser's About page photographed with its new words.
  The battery diagnostic draws the same picture: that was compiled and not run. Knob OS
  2026.12.1-b23 is in the stand-in, built by the session making the About page's film, with
  that work in it. The owner installed it and saw the picture on the knob the same day. The
  slack that stops the bars flicking has not been tried on a cell. The picture is on the
  About page alone, which is in the round only with nobody at the table, so nothing warns
  of a low battery during a game (`BACKLOG.md`, "Warn on the dial and the marshal's phone").

## Changed without the owner's say, for the owner to overrule

- Yule's page: the Bakelite meter went; its scores are the standard leaderboard, so the crown
  and the wooden spoon went (the keepsake's "Keeper of the Wooden Spoon" stays); the bar of
  the stories' progress is "Story 2 of 5"; a big screen has "Stop being the big screen" only
  in its lobby. Colossal Cave's page lost its own button for becoming a big screen.
- After a horse race, and after a round of Ravenous Raptors, the phones and the big screen show
  the standard leaderboard, not the lanes in order of points or the pen with a crown.
- Round the Houses' big screen ticks for a turn's last ten seconds, and "Finish the game" asks
  twice.
- A refused name says "That didn't work. Try another name."
- How Much of a Knob?: everything under "The builder's choices" in its `DECISIONS.md`.
- Hot Potato: the same in its `DECISIONS.md`, and the count as the knob changes hands, which
  the owner offered as one of two ways and asked to discuss.

## Words the owner has not read

"What next" and the help (`engine/guide.h`, `os/main/help.html`), including the two sentences
about medals reworded for "Today"; the help says nothing yet of the long hold or the marshal's
new rules. The marshal's card and the knob's marshal question. The go-ahead's words ("I'm
ready", "Not ready after all", "Back a step", "Not ready yet", "Ask the marshal" and each
go-ahead's name). The selfie words ("Take a selfie", "Change your selfie", "Remove it", "Their
selfie"). The kit's eight plain taunts. Round the Houses' description and its words for each
for themselves. How Much of a Knob?'s 179 behaviours (`games/howmuch/behaviours`), its
description and every word on its dial and page. Hot Potato's description, its tasks' words
and every word on its dial and page, and the spinner's ("Who goes first?", "Put me in the
middle of the table and spin me", "Is that you?", "Pick me up, twist to your name and tap").
- Safecracker: its `description`, its `how`, and every word on its dial and page.

## Open faults nobody has looked into

- **The knob restarted itself by its watchdog twice on 2026-12-15** ("something hung"), once
  when `describe.pack` was pushed six seconds after `console.pack` and once half an hour later
  with nothing being pushed. Its log from before a watchdog restart is not kept.
- **Events of 300 to 550 ms**, with 160 to 170 ms "sending the frame" where a frame takes 23 ms,
  about twenty minutes into a run of 0.23.0 on 2026-12-15.
- **"There was no memory for big pieces: the card is written 4 KB at a time"**, logged when
  Starts With…'s pack was fetched.
- **Pages left on a game that had ended, saying "Looking for the knob…"** (owner, 2026-12-16;
  fixed the same day, console 2026.12.1-b6, `follow()` in `web/table.js`). A page follows the
  knob to another page at most once in 3 seconds, and a move refused for being too soon was
  never tried again, so a game left within 3 seconds of starting stranded every page. The
  move is now put off, not dropped. Tried in `tools/sim` and not yet by the owner on the knob.
- **A game was refused as malformed twice and started at the third tap** (2026-12-16, Knob OS
  2026.12.1-b10): "Noughts and crosses couldn't be started: WASM module load failed: type
  mismatch: br_table targets must all use same result type", twice, five seconds apart, with
  no read error logged. The runtime's check depends only on the module's bytes, so the bytes
  it was given were wrong: the card's reading or the memory. From b11 the log says the sum
  of the bytes and of a second reading, which will tell the two apart when it happens again.
- **Knob OS 2026.12.1-b9 said it had "started because the firmware crashed" (reason 4)** on
  2026-12-15, at its first start after b8 installed it as an update with four packs. b8's saved
  log ends "update: Restarting", so the crash was in that restart or in b9's first start, and
  the log doesn't say which. b9 has run since. 2026.12.1-b18 said the same on 2026-12-17,
  at its second start after it was flashed over USB: its first start, which a reset over USB
  began, ended in a panic within about two minutes, with no update and no `restart_soon()`
  in it. It has run since, through a restart.
- **Knob OS 0.20.0 said it had "started because the firmware crashed"**, and 0.21.0 restarted
  the knob while a horse race was played on it.

## Things a reader would not guess

- Push the firmware before the packs that need it: a pack that calls a native an older engine
  hasn't will not load, and an older engine refuses a selfie that comes with its larger
  picture. Read the knob's log for a game in play before pushing a firmware.
- Pushing one pack while the last is still being put in place is refused with a 409: wait and
  push again.
- `os/sdkconfig` is not in git: delete it or change it to match when `sdkconfig.defaults`
  changes, or the build keeps the old values.
- The first fault the knob found was arithmetic on `size_t` in `engine/pack.h`: on a 32-bit
  chip it went 4 GB down the pack. This computer's `size_t` is 64 bits, so no host test shows
  it. Look for subtraction on `size_t` when the knob disagrees with the tests.
- The fake games in `engine/navigator_test.cpp` are never run, so their `game.wasm` is a few
  bytes of nothing. Only `title` and `game.wasm` being there makes a pack a game.
- A hold in `tools/sim` is the screen pressed for half a second, and its dial page shows what
  the engine drew, not what the knob's glass and touch do to it.
- The kit already had a class `portrait` (your own selfie on the joining card), so the lobby's
  is `wanderer`.
- The scripts that drove headless browsers for checking pages were throwaways and are gone.
  They used `playwright-core` from `tools/playtest/node_modules` against `PORT=8091 tools/sim`,
  with `?player=<name>` or a browser context as a phone. In a script, a game with a marshal is
  started by the phones saying `ready 1` and the marshal's saying `go`; the marshal is had by
  saying `marshal` from a seated phone and tapping the knob.
- A made-up state of a game's page can be looked at on a knob only while that game is running.

## What made earlier sessions slow

The owner found it painful, and said so. Build the designed thing first, not a stand-in that
has to be replaced. Test on the computer, render the screens and run a page's script before
asking the owner to try anything on the knob.
