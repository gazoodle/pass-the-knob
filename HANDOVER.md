# Handover

Cut down to what is open on 2026-12-31, as it was on 2026-12-15. The history of how
finished work was checked is in git (`git log -p HANDOVER.md`).
Read `CLAUDE.md` for the decisions and the commands, and a game's `DECISIONS.md` before
changing it.

## What comes next

**Heads, Bodies and Legs was built on 2026-12-31, for that evening** (`games/bodies/`, its
rulings in `DECISIONS.md` there). `tools/test` has its rules and its module, `tools/screens`
its dial, and a script played a round in `tools/sim` with three phones and a big screen. The
page's made-up states were looked at on a phone's width and a big screen's. The owner played
it on the development Knob with a phone that evening and asked for the changes at the head
of the "after" list in `DECISIONS.md`, which were made and tried on a computer only. Not
tried: a table of people, and a real big screen.

**Release 2026.12.13 was published on 2026-12-31** (`d0698eb`, tag `2026.12.13`), on the
owner's word, with that game and nothing else new: 30 files, every other part at its
2026.12.12 version, so a Knob fetches `bodies.pack` alone. No Knob has taken it as an update
yet. A fix to Knob OS for the battery's line, which another session had made that afternoon
and left uncommitted (`os/main/drain.cpp`, the OS at 2026.12.13-b1), was kept out because it
is untried. The owner had hoped it was in: it is still uncommitted in the working tree, with
its line under Unreleased in the changelog, for the next release.

**Release 2026.12.12 was published on 2026-12-31** (`d6d74e2`, tag `2026.12.12`), on the
owner's word, with Shove Off in it: 29 files, and its notes are the changelog's section. A
gift Knob's ring is dead on 2026.12.11, and this release is its cure. The TEST Knob took a
build of it (b10) from 2026.12.11 on 2026-12-30, from the stand-in. Both of the owner's other Knobs took the published release the
same day with nothing unfetched and "Nothing new" after: the SPARE from 2026.12.11, which
is the gift Knobs' journey, in 4 minutes 21 seconds, and the TEST from b10 in 2 minutes 13.
The TEST Knob's release address is still the stand-in's, which serves the same files. The site's
"What's new" page has the release in the working tree, not yet deployed.

**Built on 2026-12-31, and in that release**: every page's head tells a browser too old
for the pages that it is, at once (`faults` in `vite.page.js`; the owner's television, whose
own browser has no `fetch`, showed "This page could not start" from the head's own check).
The console's pack and every game's were bumped, built and pushed to the development Knob,
and `tools/test` passes. Tried there with a browser on a computer made to look old, and on
the television, where the owner called its size perfect (a thirty-sixth of the screen's width). `build/release/` has it since it was built again.

The same day, Knob OS b11 and engine b6: on its battery a knob writes a line a minute to
`battery.log` on the card, with what it was doing (`engine/drain.h`, `os/main/drain.cpp`,
the ruling in `CLAUDE.md`), and `/log` shows them. On the development Knob, plugged in, a
development build's `minute` at `/dial` wrote lines in their places, they were there after
a crash made on purpose, and a line named the game being played. The owner then switched it off, and on in another room away from its cable: the earlier
lines were still there and it wrote one by itself ("Battery half"). It has not run for
longer than a minute on a battery. `os/main/board.cpp` is 797 lines, and
was over the limit before this. That push, which b10 fetched, ran at
about 4 KB a second for its first three and a half minutes and 16 after. Two more the same
hour, which b11 fetched, took 37 and 35 seconds for the same 3.6 MB, one into each slot.
The owner's guess was right, and he tried it: switched on in
another room the knob joined the access point there, and carried back it kept it, and a push
ran at 17 KB a second falling to under 1 until it was stopped. A knob takes the strongest
access point at a join and never changes to another (`wifi.cpp`), and nothing at `/log`
said the signal as it was. Knob OS b12 has both (the ruling in `CLAUDE.md`): `/log` says
the signal now, which was seen on the development Knob, and a knob whose signal has fallen
leaves and joins the strongest while no game or update is on. The owner walked it again:
joined at -63 dBm in the first room, it said the signal had fallen to -77 at 27 seconds,
left, and was on the next room's access point at -53 inside 3 seconds. Not tried: a signal
that falls during a game, which is to wait for the game's end, and the numbers in any
other house. The horse race's page takes < and > to gallop (b4), not yet tried in a race.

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

**Release 2026.12.11 is published** (2026-12-24) and is what GitHub offers every Knob. It
is the style guide's first build (`docs/style/`): the hold's menu, the wheel and the chip
drawn once in the engine (`engine/wheel.h`), everything paused under the menu, the phones'
bar with More and Help, and the twist at the edge of the glass. `CHANGELOG.md` lists it for
owners. `BACKLOG.md` has what the guide rules and this doesn't do yet, under "The hold's
menu, what is left", "Choices on the knob, what is left" and "The guide for phones and the
big screen, what is left". The published releases are 2026.12.6 (2026-12-21), 2026.12.7
and 2026.12.8 (2026-12-22), 2026.12.9 (2026-12-23), and 2026.12.10 and 2026.12.11
(2026-12-24).

- **Every pack now needs that firmware**, because a game reaches the wheel and the chip
  through `chip`, `wheel` and `wheel_at` (`BACKLOG.md`, "A pack now needs the firmware it
  was made for").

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
- Not recorded as seen in the hand: the ring of gold dots a hold draws while the finger is
  down (`pressed()` in `engine/engine.h`), which only a finger on the glass draws, and the
  twist at the edge of the glass, which `/dial` can't make.

**Published and not seen to work** (from the sweep of 2026-12-23, when every open session
was asked what it had left unwritten):

- **The switch-off at 3.2 V.** Nobody has seen that it switches off, stays dark, or comes
  back with the switch. Nothing wakes the sleep, so a Knob plugged in after it stays dark
  until its switch is worked. Its last page says so for five seconds ("Charge the knob,
  then switch it off and on"), and Help and the leaflet say nothing. The bands were benched
  on a 600 mAh cell and the gift Knobs have Waveshare's.
- **A hold the game has no use for opens the menu**, and only the horse race, Ravenous
  Raptors and Hot Potato's hand-over were gone through for moments when the glass is
  gripped in play. Yule, Starts With…, Round the Houses, Well, Somebody Did, How Much of a
  Knob? and Safecracker were not. It opens on "Carry on", so it interrupts and loses nothing.
- **A charade or a thing to describe hides after 6 seconds** in Christmas Cracker
  (`games/sdk/secret.h`), with "Swipe up to look again" on the dial and nothing in Help.
  Its times are guesses. Its paper crown, vote and fish on a twist were never run in
  `tools/monkey` or `tools/sim`, only in `tools/test` and pictures.
- Knob OS draws the About page from what the second chip last said (`learn()` in
  `os/main/link.h`). Not looked at on the dial, nor tried with the second chip stopping and
  starting. Both About pages may say "Not answering" for the first 8 seconds after a start.

**Before any Knob leaves the house:**

- **The Knob whose ring was mended has development builds on both chips** (The ring's
  second switch, above), and so has any Knob cloned from the development Knob: settings and
  the card open with no key, and the second chip's access point with the password every
  such build shares. Each wants both chips written with release builds first.
- **A second Knob on the home network answers to `pass-the-knob.local`** and once took a
  development build meant for the other. Push by address with `KNOB=`.
- The development Knob's second chip has a development build, with its access point.
- `tools/gift` erases every setting on the chip as it writes the record, a saved home
  network with them. A Knob the owner has tried wants a factory reset before it is boxed,
  so that "What next" comes back.
- The battery work that was mandatory before handout (`BACKLOG.md`, "Before a knob leaves
  the house", feedback 5e) is not recorded as done, and Knobs have been given.
- The leaflet as it is in git, with the softer line about fire, is not recorded as printed.

`build/packs/` holds strays (`safe.pack`, `leak.pack`, `glasstestexowyb.pack`), which
`tools/sim` and `tools/monkey` pick up. A release makes its packs by name, so none goes out.
The throwaway `games/safe.pack`, "Safe test", is still on the development Knob's card.

Open on GitHub: 11 issues, all features from the pick-up-and-play plan of 2026-12-19
(`docs/pick-up-and-play.md`) and none a fault. #3, #4 and #7 were closed as done on
2026-12-30. #10 and #12 to #16 are built and released, and wait only for their trials with
people. Pull requests are limited to collaborators, which is a setting on GitHub and is in
no file.

Owed by the owner: a backup of `~/.config/pass-the-knob/provenance.key`, which has signed
records on Knobs that have left; the email to The Pi Hut, drafted on 2026-12-21 and held,
which says "ten games"; `MAKING-GAMES.md`, which is public and unread by him; two of
Cracker's jokes that were queried (`games/cracker/jokes`, line 48, and 22 and 44 as not
Christmas ones); and a first name taken out of three files in 9fc24eb in case it was
real. `CLAUDE.md` has no line for `product/`.

**Gifts.** The owner has made more than ten with `tools/gift` from end to end (owner,
2026-12-31), each with a welcome and a signed record that says who it is for. The ledger
and the welcome pictures are outside git. `BACKLOG.md` says what is left, under "Cloning a
Knob, and where a Knob came from": the flasher keeping a record through a reflash, records
for DEV and P1 to P3, and showing a record on the Knob.

The Christmas box labels in product/box-labels.pdf align on Avery L4715-20 at
100% scale. On page 2, cut DEV and P1 to P3 at the grey line. Fold 09/10 and 10/10.

The leaflet and the final still after the film share the TM in tools/cold_forged.py.
The 2026-12-22 PDF uses the game list from 5c39c6a to keep the six inside
panels unchanged. Regenerating with Cracker included currently reduces the
type from 5.5 to 5 pt. Check the print size and scan the QR after printing.

When UK registration is confirmed, review the pending notices in README.md and
os/main/about.html. Keep personal details and filing documents out of the repo.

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

The style and UX guide is `docs/style/` (begun 2026-12-23): `README.md` has the rulings and
the three personalities, `census.md` what existed, and `knob.md`, `phone.md` and
`big-screen.md` each say what is agreed, what is built and what is open. Its first build is
release 2026.12.11. It overlaps step 6 above and section 2 of the feedback, and
`docs/look-and-feel.md` still says its dial's kit is settled.

The owner wants to revisit [The Eye and other things that live in the dial](docs/the-eye.md)
on the Mac. Add the earlier Eye ideas and any decisions there. The sketches are open for
discussion, including how a player gets back to the game.

**Cloning a Knob and the record of where it was made** (2026-12-21, uncommitted when
written): `BACKLOG.md` has the design, what is built and what is left, under "Cloning a
Knob, and where a Knob came from". On 2026-12-22 the owner cloned the development Knob
(Knob OS 2026.12.7-b18) onto a new one from the dial, main chip and card, in about four
minutes. b21 adds the second chip and makes a clone safe to do again, and the owner said the same
day that it "seemed to work fine": `BACKLOG.md` says what is left. Next: play on the clone. The About page is now always in the round (owner, the same day).

**The Get Ready's film** (2026-12-20):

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

A new knob is set up by `tools/flasher/`, one line from the latest release, and the README
says how. `BACKLOG.md` has what is open there.

**Releases 2026.12.1 to 2026.12.5 and their tags were deleted from GitHub and from here**
(owner, 2026-12-20), because each carried the withdrawn permission to sell preloaded Knobs.
2026.12.6 is the first without it. The `film` release is kept. The commits remain: 2026.12.5
was 0d10c0e.

The Emit Machine's film is not in git: `tools/film` keeps it in the release `film` on GitHub.

## Where things stand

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

## Built and not recorded as tried

Four games the owner says have been played by people since Christmas (2026-12-31): How
Much of a Knob?, Hot Potato, Well, Somebody Did and Safecracker. Trivia, Starts With… and
Round the Houses were played by a table on 2026-12-27, and `BACKLOG.md` has what came of
it. What follows has no record of being tried:

- The marshal's "Abandon game" and "Start" from a phone, and the marshal's overrule of a
  mark in Pub Quiz.
- Nobody has read Pub Quiz's questions to see that each works asked aloud with no choices:
  `games/trivia/make-questions --open` leaves out only those with "of these" in them and
  those with two answers.
- Trivia's pad of four big buttons on a phone while a big screen is open (feedback 2a;
  `?mock=pad`).
- Yule on its kit page, and noughts and crosses' page.
- A page that an update leaves half loaded (the lease's ruling in `CLAUDE.md`): tried in
  `tools/sim` with Chromium, and not on a knob through an update, nor in Safari, which is
  what an iPad has.
- Each game's practice round but Christmas Cracker's, going back with a swipe, and the
  help films (`BACKLOG.md`).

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
  with nothing being pushed. That build kept no log through a watchdog restart, which 2026.12.7 and later do.
- **Events of 300 to 550 ms**, with 160 to 170 ms "sending the frame" where a frame takes 23 ms,
  about twenty minutes into a run of 0.23.0 on 2026-12-15.
- **"There was no memory for big pieces: the card is written 4 KB at a time"**, logged when
  Starts With…'s pack was fetched.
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
