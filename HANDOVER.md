# Handover

Brought up to date on 2026-12-15, when it was cut down to what is open. The history of how
finished work was checked is in git (`git log -p HANDOVER.md`).
Read `CLAUDE.md` for the decisions and the commands, and a game's `DECISIONS.md` before
changing it.

## What comes next

**Release 2026.12.12 is built and waits to be tried** (2026-12-30). Everything under
"Unreleased" in `CHANGELOG.md` is committed, `tools/test` and `tools/monkey` pass, and
`build/release/` holds both firmwares as a release has them and every pack. It is not
published. A gift Knob's ring is still dead on 2026.12.11, and this release is its cure, so
it is wanted soon. Before `tools/release publish`: take the update on the TEST Knob from
`tools/release serve` and see that every pack arrives after the firmware. Why: the code that
puts a fetched pack on the card (`placed()` in `os/main/packs.cpp`) was reworked for the
upload below, an update fetches its packs through it, and it has run on no Knob. The
development Knob has Knob OS 2026.12.12-b8 by USB since 2026-12-30 and was not on the home
network then, so nothing was fetched or sent to it.

**Wi-Fi at `/config`** (2026-12-30, Knob OS 2026.12.12-b10, on the development Knob; `CLAUDE.md`
has the ruling). On that Knob, on a home network: it heard four networks in three seconds,
and with a made-up network saved as the newest it still joined its own after a restart. Not
tried: "Look for networks" on a knob that is its own Wi-Fi, where it takes a station beside
the access point for the listen, and the page on a real phone. The development Knob still
remembers the made-up "Zz Made Up", which costs it a listen at each start, and only saving
with no name forgets it, with the rest.

**Shove Off** (2026-12-29, `games/shoveoff/DECISIONS.md`) is the fifteenth game, with its
artwork. A child of seven played it on the development Knob that day, by tap and twist and
then by dragging pieces with a finger, from a pack on the GitHub prerelease `dev`, which can
go once the release is out. `BACKLOG.md` has what is left.

**A pack sent from a phone** (2026-12-29, Knob OS 2026.12.12-b8, `packs::take()`, "Choose a
pack" at `/config`) builds and its page was looked at in pictures. Not tried on a Knob.

**Big Screen on a Samsung TV, 2026-12-29.** The browser's screen saver came on at
two minutes without a film, with a tiny corner film and with one behind the page.
The full-width red test strip kept the page visible for 11 minutes 50 seconds.
The blue version is in the shared kit, and with the console's pack of 2026.12.12-b1 the
owner's TV stayed awake the same day, through a change of game in Full. Not yet tried:
switching off the Knob, where the page must stay visible and the film must stop.

**The ring's second switch** (2026-12-27, Knob OS, the second chip's firmware and the
engine, all 2026.12.12-b1; `CLAUDE.md` has the ruling). A gift Knob's ring had stopped. The
owner opened it and found one switch's lever folded over. Its console logged no detent in
either direction while he twisted. Waveshare's schematic shows two switches (SSCM110100):
SW2 to the S3's GPIO 8 and 7, which was the only one read, and SW1 to the second chip's
IO19 and IO22. The second chip now counts its own and tells the S3 ("turn <n>" on the
controllers' connection), and the S3 counts whichever works (`engine/ring.h`, with a host
test, and `os/main/switches.cpp`). Both chips of the broken Knob were flashed over USB with
development builds, and it worked: the owner twisted, the fourth click was acted on, the log
said "A switch on the ring has failed … the second chip's switch is counted from now on",
and clockwise went on through the games. Switched off and on, it twisted as before (owner).
The development Knob, whose switches both work, had slow clicks and fast spins both ways
and did not change over: its own switch counted 106 detents and the second chip's 88.
Neither was right: both chips sampled the contacts every 3 ms and lost most of a fast spin,
whose pulses are 1.3 to 3 ms. Both now count by interrupt (`Contact` in `engine/ring.h`,
`os/main/knob.cpp`; Knob OS and the second chip 2026.12.12-b4, on the development Knob over
the network), so a spin counts every detent but its second. `tools/test` passes and the rule
counts a recorded spin's 58 detents on the computer. The owner twisted it there: the two chips agreed (740 and 739 clockwise, 520 and 523
anticlockwise) and it stayed on its own switch. The games' list then moved one game for
each event, not each detent, which is changed in engine 2026.12.12-b3 (Knob OS b5, on the
development Knob), which the owner felt and liked, on the games and on Trivia's categories. `BACKLOG.md` has what is left. The broken Knob still has b1, which
samples. **That Knob has
development builds on both chips and must have a release put back before it leaves the
house.** The owner's plan (2026-12-27): there is no hurry, the next release carries this
with bug fixes he has to make, and at that release he flashes that Knob and the one
undelivered Knob with the flasher, not `tools/gift`, so that each keeps its welcome and
its record. He has asked Waveshare for a replacement Knob, not the switch. The
development Knob has both firmwares too (b1), for trying two good switches.

**The style guide's first build** (2026-12-24, `docs/style/`), for release 2026.12.11. The
owner tried Knob OS 2026.12.11-b5, the engine and twelve game packs on the development Knob
by hand, asked for the wheel and its dots, and said yes to the release. `tools/test` and
`tools/monkey` pass. By the dev way (`/dial`) the menu was seen on the Knob's screen, in the
round and in Trivia, with System's settings code, Restart and Abandon game working. The
phones' pages were tried by scripts and as pictures, and a few by the owner on his own
phone against the development Knob. Not tried: a table of people, and the firmware in its
release form on a Knob.

- **Release 2026.12.11 is published** (2026-12-24, the last before the 27th or 28th), and
  is what GitHub offers every Knob. The owner had said no at the tool's question earlier in
  the day, because the edge twist had not been tried, asked for more of the guide, and then
  said yes without a Knob having taken it: he has the test Knob with him and takes it
  first. The test Knob took it from GitHub that evening, away
  from home, and the owner pronounced it "good to go". Its first look found nothing only
  because it looked before the release was up. It changes Knob OS and every game together. The development Knob
  still has the development builds that came before it (Knob OS b14, console b11).
- **A Knob on 2026.12.9 or earlier can't take 2026.12.11 from its Update page** (found
  2026-12-24, the evening it was published, by every gift Knob that tried). It stops at
  "console.pack was not fetched", and one's log, freshly started with no phone and no
  game, says "there was no memory to fetch it with", with 2 KB of internal memory at its
  lowest. Nothing is changed on a Knob that fails. The test Knob took it because it was
  on 2026.12.10, which keeps games out of that memory. **The way round is on the site's
  update page, in two halves**: the settings page's "Firmware address" with "Save, and
  update now" fetches Knob OS alone (`update::firmware()`), and then the new Knob OS
  fetches the rest from its Update page. Both halves worked on one gift Knob that
  evening (owner: "It works fine"), after the second half's route had been walked on the
  development Knob by script. Every gift Knob was on 2026.12.9, so each needs both halves
  (owner). Not known: how the others got on, and why
  2026.12.9 managed its update to 2026.12.10 and not this one. The release was only
  tried from 2026.12.10. `BACKLOG.md` has trying an update from the oldest release.
- **One wheel and one chip, in the engine** (`engine/wheel.h`; owner: "done once. DRY").
  The menu, the engine's own questions and every game's lists and chips are drawn by it. A
  game reaches it through `chip`, `wheel` and `wheel_at`, whose numbers go as one block,
  because a call with more than eight arguments arrives scrambled on a Mac. So every pack
  now needs this firmware (`BACKLOG.md`, "A pack now needs the firmware it was made for").
- **Trivia has no hold of its own**, How Much of a Knob? passes with the engine's ring when
  it has no names, the pass ring fills the whole way, and Christmas Cracker's answers have
  bullets (`bulleted()` in `games/sdk/knob.h`).
- **A hold draws a ring of gold dots while the finger is down, and a twist cancels it**
  (b11; `pressed()` in `engine/engine.h`, `Gesture::pressed` from the board). It has its
  host test. Nobody has seen it on a Knob: only a finger on the glass draws it.
- **Everything pauses under the menu** (b12; `Engine::pause()`, `web/kit/Paused.jsx`,
  console 2026.12.11-b1): the game's clock stands still and every page says "Paused", with
  "Carry on" for the marshal. Trivia's test holds a question under the menu for three
  times its length. The hold that does nothing in a horse race, Ravenous Raptors and Hot
  Potato's hand-over is still there (`BACKLOG.md`, "The hold's menu, what is left").
- **Phones have the guide's bar, More and Help** (console 2026.12.11-b2; `web/kit/Bar.jsx`,
  `docs/style/phone.md`, "Built", which lists what is not built). It is the kit's, so no
  game's pack changed. Looked at as pictures of made-up pages. No real phone has shown it.
- **Time is a bar at the top of every page, losing the knob has a page of its own, and a
  page in play can't be zoomed or pulled down** (console 2026.12.11-b3; `TimeBar` in
  `web/kit/Play.jsx`, `Trouble` in `web/kit/Page.jsx`, `web/kit/css/base.css`). Looked at
  as pictures of made-up pages. The guards have not been tried on a real phone.
- **"You are watching"** for a phone with no seat, in every game (console 2026.12.11-b4;
  `Watching` in `web/kit/Play.jsx`; `?mock=<name>&stranger` shows any made-up state to
  one). Trivia, the horse race, Ravenous Raptors and Yule lost their own "Pull up a chair".
- **"Are you one of these?"** (console 2026.12.11-b5; `web/kit/Join.jsx`): a phone with no
  seat is offered the seats whose pages are closed. It is the kit's alone: the knob
  already gave a seat back to whoever said its name.
- **A swipe back doesn't leave a game's page, and everything pressed is 48 pixels tall**
  (console 2026.12.11-b7; `connect()` in `web/table.js`, `web/kit/css/controls.css`).
- **"Leave the table"** (engine and Knob OS 2026.12.11-b14, console b9): the word `leave`
  from a seat goes through `Table::unseat()`, as the marshal's `unseat` does, and a game
  that won't give the seat up has the phone told `refused`.
- **A big screen's briefing shuts once a time is running, and its choices are plain
  panels** (console 2026.12.11-b10; `web/kit/HowTo.jsx`, `web/kit/css/said.css`).
- **The shell shows the table before the game has spoken** (console 2026.12.11-b11;
  `useHeard()` in `web/kit/useTable.js`, `web/kit/Page.jsx`). Most games' pages give
  `<Page>` no state until the game says its phase, and the practice question comes first,
  so its buttons never reached the marshal's phone. `?mock=starting` on Trivia's page.
- **A stopped game takes its time with it** (engine b13): b12's pause had left the last
  countdown told to every page after a game was abandoned.
- **A drag round the edge of the glass twists a Knob whose ring has not turned**
  (`turned()` in `engine/gestures.h`, `twisted()` in `os/main/board.cpp`; another session's,
  b6, the same day). It has its host test and is on the development Knob. Nobody had tried
  it by hand when this was written, and the dev way can't: `/dial` doesn't go through the
  board's fingers.
- **A hold opens the menu** (`engine/engine/menu.cpp`, drawn in `engine/stopping.h`), and
  System is in it with Restart (`Board::restart()`). `Game::go()` is how the menu sends the
  navigator to a page. What the guide rules and this doesn't do yet is in `BACKLOG.md`
  ("The hold's menu, what is left").
- **Choices on the knob** (`games/sdk/choice.h`): Trivia's four answers all on the screen,
  lists as chips in outline, the right answer on a green band, and a tap on no option
  buzzes. Trivia, Pub Quiz, Christmas Cracker and Safecracker use it.
- **The way on is a gold chip** (`go_on()` and `way_on()` in `games/sdk/knob.h`) in place
  of "Tap to…" in every game but Yule, Noughts and crosses and Colossal Cave.
- Release 2026.12.10 was published the same morning, and the owner's test Knob took it
  from GitHub.

**The sweep before Christmas** (2026-12-23). Every open session was asked what it had left
unwritten, and 19 of 24 answered. Nothing was found uncommitted but the website (`site/`,
Codex's) and the memory notes in `BACKLOG.md`. `tools/test` passes on HEAD. What follows is
what the sessions said that no file had, most important first.

What a Knob that has been given could meet in 2026.12.9, none of it seen to happen there:

- **The switch-off at 3.2 V is published and nobody has seen it work.** Not that it
  switches off, stays dark, or comes back with the switch. Nothing wakes the sleep, so a
  Knob plugged in after it stays dark until its switch is worked. Its last page says so
  for five seconds ("Charge the knob, then switch it off and on"), and Help and the leaflet
  say nothing. It needs six readings in a row at 3.2 V or under, on the battery, to happen.
  The bands were benched on a 600 mAh cell and the gift Knobs have Waveshare's.
- **Internal memory running out** (`BACKLOG.md`, The games), unexplained. A restart clears it.
- **A hold the game has no use for opens the menu** (it asked "Abandon game?" in 2026.12.9),
  and only the horse race, Ravenous Raptors and Hot Potato's hand-over were gone through for
  moments when the glass is gripped in play. Yule, Starts With…, Round the Houses, Well,
  Somebody Did, How Much of a Knob? and Safecracker were not. It opens on "Carry on", so it
  interrupts and loses nothing.
- **A charade or a thing to describe hides after 6 seconds** in Christmas Cracker
  (`games/sdk/secret.h`), with "Swipe up to look again" on the dial and nothing in Help.
  Its times are guesses.
- **A phone that joins a game started with no phones and asks to be the marshal** takes the
  knob's screen at once (`BACKLOG.md`, What the marshal left open). Mended in Trivia only.
- A phone or tablet left blank after an update, and a kept seat hiding the Update page, are
  in `BACKLOG.md` under "Before a knob leaves the house" and have not changed.

In 2026.12.9 and never tried in the hand on a Knob, by anyone who has said so: the dial's
choice chips, a twist on a game's credits, the pass screen's "the next player", Cracker's
"Would you rather…?" words and its swipe for another, the fish's seven films, the marshal's
"Start", the marshal's page on a real phone, twist and touch ignored while a firmware is
written, the low battery's warning and mark, and a practice round in any game but Cracker,
of which the owner played two. Christmas Cracker's paper crown, vote and fish on a twist were
never run in `tools/monkey` or `tools/sim`, only in `tools/test` and pictures. A firmware
update started while a game's credits roll was not tried after "Updating" was built.

Before any Knob leaves the house:

- **A Knob cloned from the development Knob is a development build on both chips**: settings
  and the card open with no key, and the second chip's access point with the password every
  such build shares. Any Knob cloned on 2026-12-22 wants both chips written with release
  builds first (`tools/gift` or the flasher).
- **A second Knob on the home network answers to `pass-the-knob.local`** and took a
  development build meant for the other (Knob OS 2026.12.9-b4, pushed by name). Push by
  address with `KNOB=`. The owner has not said whether to leave it.
- The development Knob's second chip has a development build again, with its access point
  (2026-12-22). Whether the release build goes back is the owner's to say.
- A second gift Knob was begun with the plain flasher on 2026-12-23 and wants `tools/gift`
  run over it for its record and welcome. That path is read from the code and not seen.
- `tools/gift` erases every setting on the chip as it writes the record, a saved home
  network with them. A Knob the owner has tried wants a factory reset before it is boxed,
  as No. 1 did, so that "What next" comes back.
- The leaflet as it is in git, with the softer line about fire, has not been printed.

Before the next release:

- `tools/release publish` stops on untracked files, so `site/` blocks it until it is
  committed or left out.
- The flasher's `KNOB_CARD` and `KNOB_MADE`, its sounds and its kept downloads have not been
  through a whole flash. Its download has no timeout, and its bar counts files, so the
  86 MB film looks stuck for minutes on a slow line.
- `build/packs/` holds strays (`safe.pack`, `leak.pack`, `glasstestexowyb.pack`), which
  `tools/sim` and `tools/monkey` pick up. A release makes its packs by name, so none goes out.
- The development Knob has no release address, so it can't show that 2026.12.9 is found on
  GitHub. GitHub counts three fetches of most of its packs and one of `knob-os.bin`.

Open on GitHub: 11 issues, all features from the pick-up-and-play plan of 2026-12-19 and
none a fault. #3, #4 and #7 were closed as done on 2026-12-30. #10 and #12 to #16 are built
and released, and wait only for their trials with people. Pull requests are limited
to collaborators, which is a setting on GitHub and is in no file.

Owed by the owner, beyond what is below: the email to The Pi Hut was drafted on 2026-12-21
and held, and says "ten games"; `MAKING-GAMES.md` is public and unread by him; two of
Cracker's jokes were queried (`games/cracker/jokes`, line 48, and 22 and 44 as not
Christmas ones); and a first name was taken out of three files in 9fc24eb in case it was
real. `CLAUDE.md` has no line for `product/`.

**The practice round, going back and one list of questions asked** (2026-12-22) are built.
All twelve packs went onto the development Knob with Knob OS 2026.12.9-b13 that day, and
the owner had played two practice rounds of Christmas Cracker. The other games' practices,
going back and the shared list have not been played by people. `docs/practice-round-brief.md` ends with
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

The development Knob had Knob OS 2026.12.9-b1 and the same welcome, put there to try it,
and has had later builds since. From 2026.12.9-b1 Knob OS draws the About page from what the second chip last said (`learn()` in
`os/main/link.h`), not by asking it each time. Its facts came in 0.03 to 0.05 seconds over
the web where they took 0.13 to 0.26. Not yet looked at on the dial, nor tried with the
second chip stopping and starting. It asks the second chip once, so both About pages may
say "Not answering" for the first 8 seconds after a start, and for longer if the second
chip takes the controllers' connection before it answers. That is in 2026.12.9, and was
only ever run as a development build.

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

A style and UX guide was begun on 2026-12-23 (`docs/style/README.md`). The census of what
exists is `docs/style/census.md`. The knob's guide (`docs/style/knob.md`) and the phone's
(`docs/style/phone.md`) each say what the owner has agreed and what is open, and the three
personalities are agreed in the README. The big screen's guide is `docs/style/big-screen.md`.
`docs/style/mock.cpp` draws mock-ups of the knob's new screens, which the owner judged on
2026-12-24 and which are on the development Knob's dev page as `mock-*`. Nothing of
the guide is applied yet, and `knob.md` ends with the rulings in `CLAUDE.md` that applying
it withdraws. It overlaps step 6 above and section 2 of the feedback, and
`docs/look-and-feel.md` still says its dial's kit is settled.

Built on 2026-12-24 ahead of the guide, and in no release: a game's page in the games no
longer rolls its words up as credits (engine 2026.12.10-b2), and a nudge's noise is
unlocked as each touch ends (console and Yule 2026.12.10-b1). Tested on this computer and
not tried on a Knob or a phone. Whatever is said of a game's credits elsewhere in this file
is of something that has gone.

Also on 2026-12-24, on the development Knob as Knob OS 2026.12.10-b6 and engine
2026.12.10-b4 and in no release:
- A development build is tapped and twisted from a computer at `/dial` and gives its screen
  at `/dial.bmp` (`CLAUDE.md` says how). With it, play was measured and the owner's jammed
  phone reproduced: a loaded game takes 23 to 36 KB of internal memory, and starting a
  second game ran the Knob out. The owner's cure is that whatever asks for memory gets the
  PSRAM first (`CLAUDE.md`), in from b4. `BACKLOG.md` has the figures and what is still to
  be tried on it before a release.
- **Why a sound game was refused now and then is found and mended**: WAMR's own way of
  growing a block of memory on ESP-IDF is wrong, the module loader uses it, and the engine
  now gives WAMR memory functions of its own (`engine/runtime_memory.h`, which says how).
  It was the "malformed" refusals from 2026-12-16 on, the practice round that ended with no
  game, and one crash of b4 while loading a game. On b6 a hundred starts of Pub Quiz by a
  script all loaded, with nothing refused. The engine still reads a refused module again
  and tries it twice, for a card that misreads.
- After a crash the next start's `/log` says where it crashed (`os/main/diag.cpp`), and
  `crash` at `/dial` makes one on purpose.
- Seen and not mended: a phone whose page doesn't load at all stays on the browser's error
  page (`BACKLOG.md`).
The firmware on the development Knob was built from a working tree that holds another
session's uncommitted engine and OS work too.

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

- This list is from 2026-12-17 and has not been gone through since. The development Knob
  has had builds up to 2026.12.9-b13, and two Knobs now answer to pass-the-knob.local.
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
- `main` is level with GitHub at 4beeb58 (2026-12-23). `.vscode/` is left out of git.

## Built and not yet tried on the knob

- The Update page's gesture, and the hold on the About page that looks again (`BACKLOG.md`).
- A long hold on the glass to stop a game, and the board's timer for it (`os/main/board.cpp`).
- The marshal's "Abandon game" (0.29.1).
- Trivia's reveal with real players: the faces flying to the answers (`?mock=bigfamily` shows
  it with a made-up table).
- Pub Quiz was played on the knob with three phones on 2026-12-21 and reworked after
  (`games/pubquiz/DECISIONS.md`). Nobody has read its questions to see that each works
  asked aloud with no choices: `games/trivia/make-questions --open` leaves out only those
  with "of these" in them and those with two answers.
- Starts With…'s challenges as a vote on the phones, its wait of 15 seconds on each
  question, "Looks fine", and the kit's pulse (2026-12-17, `games/startswith/DECISIONS.md`;
  `?mock=challenge`, `voted`, `same`, `allfine`, `bigmarking`, `bigvote`). Played through in
  `tools/sim` with three phones and a big screen, and on the knob since 2026-12-17, where
  nobody has played the vote. The wait's bar goes red for its last 10 seconds, as every
  countdown of the kit's does, which may alarm for a pause to read in.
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
- Christmas Cracker: 38 of its crowns and 38 of its votes (`decrees`, `votes`). The dial's
  choice hints ("Twist to choose, then tap", "Tap for the next question", "Swipe for
  another one", "Is that right? Tap one", "Did you get it? Tap one"), Trivia's verdicts
  ("You got it!", "Not this time", "Time's up"), "Abandon it", the credits' last line, the
  practice round's coaching, Help's "People with no phone", and the note a page shows
  when it can't start (`faults` in `vite.page.js`).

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
- **Knob OS 2026.12.1-b9 said it had "started because the firmware crashed" (reason 4)** on
  2026-12-15, at its first start after b8 installed it as an update with four packs. b8's saved
  log ends "update: Restarting", so the crash was in that restart or in b9's first start, and
  the log doesn't say which. b9 has run since. 2026.12.1-b18 said the same on 2026-12-17,
  at its second start after it was flashed over USB: its first start, which a reset over USB
  began, ended in a panic within about two minutes, with no update and no `restart_soon()`
  in it. It has run since, through a restart.
- **A gift Knob showed the red "WASM" message on 2026-12-23** (owner, which game and which
  Knob not recorded), so on a release, 2026.12.9 at the newest. Its `/log`, read before it
  is switched off, is the only thing that says why: the line has "couldn't be started" and,
  for a load that failed, the sums of two readings of the module. From Knob OS
  2026.12.10-b2 that line is kept with the warnings and errors at the top of `/log`, and
  survives a busy log. On the development Knob that day, internal memory was never under
  40 KB in 8.5 hours with the largest piece 31,744 bytes throughout, so nothing there says
  memory is short at rest.
- **How Much of a Knob? failed to load on 2026-12-22** with a red message beginning "WASM",
  which is a failure to load or start the module and not a fault in play. The log was lost
  to an update's restart. The pack on the Knob was the built one byte for byte, and it
  plays on this computer. Start it on the development Knob and read `/log` at once.
- **The development Knob changed version by itself on 2026-12-22**, from 2026.12.9-b8 to b7
  and back, and later b13 then b12. Several sessions were pushing, and it may have been a
  firmware rolled back at a start. Nobody has looked.
- **A twist while a firmware was written hung the engine for 9 seconds** (2026-12-22) and
  the watchdog put the old firmware back. Twists are ignored during an install since, and
  why the page it turned to hung was not found.
- **On USB with a flat cell charging, single readings dip to 4.27 to 4.32 V**, under the
  4.35 V taken for a charger (`os/main/battery.h`). Six in a row would be read as a full
  battery. A 2.53 V reading was logged once at a start. And "The second chip has stopped
  talking about controllers" was logged once, 271 seconds into a run, cause unknown.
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
