# Handover

Last brought up to date on 2026-12-14, when Starts With… was committed. Read `CLAUDE.md` for the decisions and
the commands. This file is what the next session needs to know that those don't say.

## The Get Ready (2026-12-15, not committed, on the knob)

Engine 0.17.0 and Knob OS 0.29.0: a wheel that counts down before a game's time begins, on
the dial (`engine/ready.h`) and over every page (`GetReady` in `web/kit/Play.jsx`).
`CLAUDE.md` has the decision. A game asks with `knob::get_ready()`, a new native, so the
packs of the horse race, Ravenous Raptors, Round the Houses and Trivia need this firmware:
on an older one they will not load. Push the firmware first.

How it was checked: `tools/test`, `tools/monkey`, the dial's wheel and "Go" in
`tools/screens`, and the overlay on the specimen page in `tools/sim` by a headless browser
at 320 and 390 wide and 1920 by 1080. Not checked: a real game's page with the overlay over
it, the big screen's tick, the dial's two-step pulse on the real screen, and anything on a
knob beyond its arrival: Knob OS 0.29.0 with `console.pack` and the four games' packs went
onto the development knob on 2026-12-15, and nobody has played them there. The owner has not
seen it.

## What comes next (owner, 2026-12-15)

One look and feel for every page and dial screen, from one kit, with every page in React.
The findings, the kit and the order are in `docs/look-and-feel.md`, and the rulings in
`CLAUDE.md`. Steps 1 and 2 are built and on the knob (Knob OS 0.26.0, engine 0.14.0 and
`console.pack`, 2026-12-15): the kit in `web/kit/`, served at `/kit/` in every game, the
specimen at `/specimen.html` (`?big` for a big screen), and the console's own page moved onto
the kit. The owner judged the look on 2026-12-15 ("that's lovely") and may tweak it later in
`kit.css`. Step 3, Starts With…'s page on the kit, is built and on the knob too. All of it is
committed (`4e3441e`, 2026-12-15) and nothing is pushed to the remote. Step 4 (Round the Houses, the horse race and Ravenous Raptors) is committed too (`bb2fa37`). **Step 5 is built and on the knob (2026-12-15, not committed): Yule's page is on the kit, and so are noughts and crosses' and Colossal Cave's. Step 6, the dial's kit, is next.**

How step 5 was checked: `tools/test` and `tools/monkey`; twenty-five made-up states of Yule's
page (`games/yule/web/src/mock.js`) photographed from `npm run dev` at 320 and 390 wide, 1024
by 768 and 1920 by 1080; and in `tools/sim` by a headless browser as three phones and a big
screen, a round of Yule from the lobby to the keepsake picture, with the reading time, a
nudge and a big screen loaded again part way, then noughts and crosses' page and a command
typed into the cave's. On the knob only the packs' arrival and the console's page were
checked: nobody has played Yule there on this page. `colossal-cave.pack` (55 MB) was built
and not pushed, so the knob's cave still has its old page, which carries its own copy of the
old `table.js` and still works. Not looked at: 3840 by 2160, a real phone, the sounds.

After step 5 the owner had the nudge moved to the kit (`CLAUDE.md`, `docs/look-and-feel.md`).
Checked in `tools/sim` by a headless browser: a nudge from the console's page and one in
Yule's briefing, each read on the victim's phone. Not checked: the Nudge buttons in the
go-ahead's bar, which need a game that waits for everyone, the noise, and anything on the
knob but the packs' arrival. The eight plain taunts are the builder's.

Changed without the owner's say in step 5, all in Yule's page: the Bakelite meter went, as
the plan lists it among what the kit replaces; the scores are the standard leaderboard, so
the crown and the wooden spoon went (the keepsake's "Keeper of the Wooden Spoon" stays); the
bar of how far the stories have got is the words "Story 2 of 5"; a big screen has "Stop being
the big screen" only in its lobby, as in every other game; and the cave's page lost its own
button for becoming a big screen, which the console's page has. Trivia's page has two
buttons written as `className="choice"` that should be the kit's `Choice`: it was another
session's uncommitted work, so they were left.

How the horse race and Ravenous Raptors were checked: every made-up state of each
(`src/mock.js` in each page's folder) photographed from `npm run dev` at 320 and 390 wide,
1024 by 768 and 1920 by 1080, and the big screen's race at 3840 by 2160; and in `tools/sim`
by a headless browser as two phones and a big screen, a race ridden to its result and the
cup ended by the marshal, and a round of Raptors munched to its end, with a big screen
loaded again showing the same time as a phone. On the knob only the packs' arrival was
checked: nobody has played either there on these pages. Changed without the owner's say,
because scores pages are to be the same: after a race the phones and the big screen show
the standard leaderboard, not the lanes in order of points, and after a round of Raptors
the leaderboard, not the pen with a crown on the winner. A horse now carries its rider's
face. Raptors has no module test, so its countdown is checked only in `tools/sim`.

How Round the Houses was checked: twenty-two made-up states (`games/describe/web/src/mock.js`)
photographed from `npm run dev` at 320 and 390 wide, 1024 by 768, 1920 by 1080 and 3840 by
2160; and a game played in `tools/sim` by a headless browser as four phones and a big screen:
asking and saying yes, the marshal pairing two and turning adjudication on, the go-ahead, a
turn with the word on the adjudicator's phone alone, a big screen loaded again showing the
same time as a phone, the turn ending by the clock, and the marshal finishing the game.
`tools/test` and `tools/monkey` pass. On the knob only the packs' arrival was checked. Its
turn's time is now the engine's countdown, so its pages are no longer told each second.
A big screen now ticks for a turn's last ten seconds, once touched, as Starts With…'s does;
the owner has not been asked about that or about "Finish the game" asking twice. The kit
gained `Turn` and the class `beside`, and Starts With…'s spin and sides use them: its four
changed states were photographed at 320 wide, and nothing else of it was looked at again.

**The big screen's lobby is built and on the knob (2026-12-15, not committed; Knob OS 0.28.0,
engine 0.16.0 and `console.pack`).** `CLAUDE.md` has the decision and `BACKLOG.md` what it
lacks. Everyone wanders the lobby as a portrait, phones shout or think onto it, a phone sends
a larger selfie with the small one, pages are told how many big screens there are, and the
marshal is shown how to add one. How it was checked: `tools/test` and `tools/monkey`; the
console's made-up states `big`, `bigone`, `bigfew`, `bigfull` and `noscreen` photographed at
1920 by 1080, 1280 by 720, 390 and 320 wide, and Yule's `biglobby`; in `tools/sim` a script
as a phone and a big screen, for a selfie with its larger picture, both served, and a shout;
and on the knob its own big-screen page with its own table of five. Not checked: a shout, a
nudge or a new selfie on the knob itself, anyone asleep there, a real television, and the
new words of "What next", Help and the marshal's card, which the owner has yet to approve.
The firmware must go on before `console.pack`: an older engine refuses a selfie that comes
with its larger picture. The kit already had a class `portrait` (your own selfie on the
joining card), so the lobby's is `wanderer`.

**Trivia is built and on the knob (2026-12-15, committed; Knob OS 0.27.0, engine 0.15.0,
`console.pack` and `trivia.pack`).** `CLAUDE.md` has the decision and what the builder chose,
and `BACKLOG.md` what is left: teams, the owner's approval of the first 820 questions, and tuning.
How it was checked: `tools/test` (the rules, the module through the engine, the questions'
checker); `tools/monkey`, which now plays it and checks that nobody is told the right answer
while a question is open; twenty-one made-up states photographed at 320 and 390 wide, 1024
by 768 and 1920 by 1080; its dial screens from `tools/screens`; and a game of ten questions
in `tools/sim` by a headless browser as two phones and a big screen, with a pick on a phone
and one on the dial, an answer on the dial, a break asked from a phone and carried on by the
marshal, and a question left to the clock. On the knob only the firmware's version and the
packs' arrival were checked: nobody has played it there. The kit gained `Pause`, which is
not on the specimen page.

**The knob restarted itself by its watchdog on 2026-12-15** ("something hung"), when
`describe.pack` was pushed six seconds after `console.pack`. Its log from before a watchdog
restart is not kept, so nothing says what hung. It took the pack on the second push. It
restarted that way once more about half an hour later, with nothing being pushed, and then
took five packs half a minute apart with no trouble, so the pushes are probably not the cause. The firmware on it had been put there minutes before by another session.
Nobody has looked into it.

For whoever picks this up:
- Trivia, the engine's break and the fonts' European letters are committed together.
  Yule's move onto the kit (step 5) was in the working tree, uncommitted, at the same time,
  in another session's hands.
- The scripts that drove headless browsers for the checks below were throwaways outside the
  repository and are gone. They used `playwright-core` from `tools/playtest/node_modules`
  against `PORT=8091 tools/sim`, with `?player=<name>` or a browser context a phone.
- The owner asked for the marshal's controls on a page of their own, with the marshal
  overruling a player's age (`BACKLOG.md`). Not started.
- Still the owner's to rule on: "That didn't work. Try another name." for a refused name, and
  the help's reworded sentences about medals.

Built on 2026-12-15 after step 3, from the owner's play on the knob, all on the knob and none
of it played there by anyone but the owner:
- The game's time is the engine's (`engine/countdown.h`, `knob::countdown()`), posted to every
  page each second. Only Starts With… uses it. Round the Houses and the others still time
  their own pages and should move to it with their pages in steps 4 and 5.
- The marshal's role is theirs to give up, the table can overrule them, and the knob decides
  only when there is no marshal or they have gone for a minute (`engine/role.h`). Checked in
  the host tests and by a headless browser as three phones in `tools/sim`. The lapse after a
  minute and the minute's grace have only been run in the host tests.
- A long hold stops any game (`engine/stopping.h`). Checked in the host tests, by
  `tools/monkey`, and as a picture from `tools/screens`. Nobody has made a long hold on the
  knob's glass, and the board's timer for it (`os/main/board.cpp`) is untried.
- "Today" for "This evening". The help's two sentences about medals were reworded for it and
  the owner has not read them (`os/main/help.html`). The help says nothing yet of the long
  hold or of the marshal's new rules.
- `tools/sim` lost a wake when its timer fired a millisecond early, which left a game standing
  still about one run in two. Mended in `tools/sim.mjs`. A knob was never affected.
- Every page holds the knob on a lease: a heartbeat every 5 seconds from the knob's board, a
  page that says it has lost the knob after 12 and connects again, and a page that loads
  itself again when the knob has restarted or has a new pack. Checked in `tools/sim` by
  stopping the simulator where it stood and by a power cut, and the knob's own beat was
  listened to. The owner restarted the knob with four players on 2026-12-15 and it "worked
  well".
- The table is kept on the card (`tmp/table`) and comes back at a start, so phones keep
  their seats. `tools/monkey` now finds nothing at all. The scores, the medals, the marshal
  and the game in play are still lost at a restart.
- `?player=<anything>` makes a tab its own phone, for several players in one browser.
- `engine/engine.h` was over the size limit, so what it reads off the card moved to
  `engine/card.h` as it was. `engine/table.h` is 554 lines, in the warning band.

How step 3 was checked: sixteen made-up states of the page (`games/startswith/web/src/mock.js`)
photographed from `npm run dev` at 320 and 390 wide, 1024 by 768, 1920 by 1080 and 3840 by
2160; and a round played in `tools/sim` by a headless browser as two phones and a big screen,
with the engine's clock driven (`CLOCK=driver`): sides, the marshal's go-ahead, the spin, the
sheet, a hint for an answer off the letter, the big screen showing who has written and never
what, an answer typed in the last seconds being kept, the same answers paired, a challenge
decided on the knob, and the round marked. On the knob only the pack's arrival was checked:
nobody has played Starts With… there, on this page or the old one. The game's length is now
two buttons, where it was a list whose words were cut off on a phone. A made-up state of a
game's page can be looked at on a knob only while that game is running.

When that pack was fetched the knob logged "There was no memory for big pieces: the card is
written 4 KB at a time, which is slow". Nobody has looked into it.

How step 2 was checked: every made-up state of the console's page (`/?mock=<name>`, the names
in `web/src/mock.js`) photographed at 320 and 390 wide and at 1920 by 1080 and 3840 by 2160,
from `tools/sim` and from the knob; and the real page driven in `tools/sim` by a headless
browser as two phones and a big screen (joining, a name cut to 16, the marshal by a tap on
the knob, a rename, a guest seated with an age, a pick, a seat taken away). The photographing
script was a throwaway, since `tools/look` takes these pages only in step 8. Not checked:
anything on a real phone or television, a selfie from a camera through the new page, and the
go-ahead's bar with a real game, which no page on the kit has until step 3.

One wording changed without the owner's say: a refused name now says "Try another name",
where it said "Try a shorter name", because the box no longer takes a longer one.

The knob's log on 2026-12-15 has events of 300 to 550 ms with 160 to 170 ms "sending the
frame", where a frame was 23 ms. They were about twenty minutes into the run of 0.23.0 and
nobody has looked into them.

The repository is now one npm workspace, installed once at its top (`npm ci`), and Yule's own
lockfile is gone. Yule's pack was built from it and not looked at or pushed: the knob still
has the pack of 2026-12-15.

It is settled. The owner ruled on every part of it over four rounds on 2026-12-15, so build
it as written and do not reopen or revise any of it. If a step can't be built as written,
stop and tell the owner what was found.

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

**The marshal** (`CLAUDE.md`) was designed with the owner and built on 2026-12-14, as Knob OS
0.17.0 with engine 0.7.0: a phone asks, a tap on the knob agrees, and the marshal does what
"the first at the table" did, with a name put right, a seat taken away and the joining codes
shown over a game besides. `knob::host` is gone from `games/sdk/knob.h`: a game asks
`knob::marshal()`. Its tests are `engine/marshal_test.cpp` and two in `engine/table_test.cpp`.
A test or a script that needs the marshal's powers says `marshal` from a seated phone and
taps the knob. It was played in `tools/sim` with three phone pages and looked at there;
`BACKLOG.md` lists what it left open. Another session was adding an order for the games
(`games/*/order`) in the same working tree at the same time, and the firmware built here has
that work in it as it stood.

**The go-ahead** (`CLAUDE.md`) was built on 2026-12-14 after the owner saw quick tappers drive
games on before the table was ready: engine 0.8.0, first on the knob in Knob OS 0.18.1. A game asks for a go-ahead
where it moves on, phones say "I'm ready", the marshal gives it from their phone (or a tap on
the knob with no marshal's page open) and can take a step back. Its tests are
`engine/go_ahead_test.cpp` and one for stepping back in each of the horse race's, Round the
Houses' and Starts With…'s. It is on the knob, and nobody has played it there yet. `BACKLOG.md` lists that and what else is open, with the
choices made here that are the owner's to overrule. In a script or a test, a game with a
marshal is started by the phones saying `ready 1` and the marshal's saying `go`.

**The second chip and the link** (2026-12-14). The knob runs Knob OS 0.18.1 with engine 0.8.1,
and its second chip `knob-esp32` 0.3.3, whose shipped firmware is gone (its backup is where
`CLAUDE.md` says). The chips are joined by a serial link, S3 pins 38 and 48 to the second
chip's 18 and 23, found by a firmware that looked for them. It runs Espressif's `eppp_link`
at 4 megabaud: 337 KB a second to the second chip and 255 back over TCP, with nothing lost,
once each end emptied its UART at 32 bytes instead of 120 (`docs/design-notes.md` has every
measurement). `/esp32/*` on the knob is the second chip's pages, so its log and its firmware
update need no Wi-Fi of its own (`CLAUDE.md`), and both About pages show both chips. The
firmware pushed for this was built from a copy of the working tree, so it has the go-ahead in
it, and the console's pack and the six games' packs built from the same tree went on after it. Not tried: the
S3 receiving over the link while it writes its flash or card, and a second chip that doesn't
answer, which should show "Not answering" a second late. The speed-test pages (`/link`, and
`/baud`, `/counts`, `/sink` and `/source` on the second chip) are still in. `BACKLOG.md` has
the second chip serving phones, and selfies.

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
- `sim.cpp` answers `sync` with `synced` once everything before it is done, for a driver
  over the WebSocket (2026-12-14). The monkey doesn't need it: it runs the engine in its own
  program on a fake board, so each step is done before the next. `sim.cpp` also takes
  `--wifi <name>`, to start as its own Wi-Fi as a knob out of the box does, with `wifi <n>`
  saying how many phones have joined it. And it says the knob's first instructions at
  startup, so `tools/sim.mjs` serves `/help` as Knob OS does.
- `tools/sim.mjs` had a race: a `power on` that came straight after `off` was ignored,
  because the old engine's process hadn't exited yet. It now switches off when the engine
  says `off`.
- `tools/monkey` was built on 2026-12-14 and replays a seed exactly. Its JSON and UTF-8 checks
  were tried on good and bad text, and its two secrecy checks were seen to fire on a copy
  made to break them. On the real games it finds no crash, hang, failed game, bad message or
  leaked answer. It finds games with no way out (`BACKLOG.md`, leaving any game part way) and
  the seats lost to a power cut (above), so it exits 1 and is not in `tools/test`: it can go
  there once those are mended, with few enough runs to keep the suite in its 15 seconds.
  It leaves out hidden games unless given `--hidden`; the Cave more than doubled its time.
  Its phones know each game's messages (`said` in `tools/monkey.cpp`): a new game wants a line
  there, or it is only twisted and tapped.
- `tools/playtest`, the personas, was built on 2026-12-14 (`tools/playtest/README.md`) and run
  with Claude four times that evening, the family table each time: tic-tac-toe three times,
  then Yule (`build/playtest/2026-12-14-*-first/`). Each run was 230 to 410 calls and $3 to $4,
  and none reached its game's end: the table gave up or the cap came first. Each showed a fault
  of the harness, mended before the next: the table could not see a held knob (`show_knob`),
  stale control numbers, hidden games shown (`sim --hidden no`), no joining from the phone's
  settings (`join_wifi`), controls lost when a page redrew (now found again by what they are),
  no Back on a phone, and a player who gave up keeping the knob. The last three have had only
  dry runs. Reading the four reports afterwards found four more, mended the same evening with
  only a dry run since: what is inside a closed `<details>` was listed as pressable and its
  `<summary>` was not, so nobody could open the marshal's controls and taps on what was in
  them timed out; the knob could be handed to someone who had stopped, which is what ended
  the Yule run, more than Yule did; and words typed into a number box failed. The reports
  blame the page or the game for all of these, so read them with that in mind. The owner then
  chose nine changes from what the runs found (`CLAUDE.md`, "What the first playtests
  changed"), built the same evening as engine 0.11.1 and Knob OS 0.22.0. They are host-tested,
  looked at in `tools/screens` and in `tools/sim` with real pages, and pushed to the knob with
  every pack, where nobody has tried them yet. The players can now scan the big screen's codes
  (`scan_television`). A dry run needs `--minutes 1`: random players never all stop, and the
  cap on calls counts none.
  A fifth run, Yule again after the nine (`build/playtest/2026-12-14-22-11-yule-first/`, 226
  calls): all four phones joined off the big screen in 30 seconds, Yule started at 2:41 where
  it had taken 15:02, and the table told four stories, voted, saw the reveal and began a
  second round before giving up. Its second half was spoilt by the simulator: someone opened
  About, which `tools/sim.mjs` answered with a bare 404, and was out for good. That answer now
  has a way back, and the players are no longer told the harness's round number. Neither has
  been run since. What that run found that is the knob's own:
  - Yule's last speaker says "Last one. Turn to vote" after three of "Tap for next", and five
    taps and a swipe went nowhere for two minutes. It is the prototype's, on purpose.
  - Yule counts someone whose page has closed in its readies and votes, and names them as
    waited for. The knob's holder can start anyway and step past them, and nothing says so.
  - After the pass-on page the knob showed the Wi-Fi code though everyone was seated, and it
    was three twists and a minute to the games.
  - Nobody was the marshal until the game was running, so nobody seated the one with no phone.
    Phones say who is waited for and not what they are to do, and Yule's taunts were taken
    for instructions.
  A sixth run, Yule once more (`build/playtest/2026-12-14-23-05-yule-first/`, 361 calls, not
  cut short): joined in 27 seconds, started at 2:02, and three whole rounds in 23 minutes
  before the table stopped as "too slow and fiddly". Both harness mends held. It found the
  first, third and fourth of those again ("Turn to vote" stalled all three rounds, for three
  holders), and these new:
  - People told their stories the moment their phone's card came, and again when the knob
    called each speaker, in two rounds of three.
  - The one with no phone never told a story, voted or scored, and thought she was skipped.
  - "Be the marshal" says nothing about the tap on the knob that it waits for; three pressed
    it and thought it had failed.
  - "Read it first (8)" looks like a button that can't be pressed, and "I've got nothing for
    this one" may have been pressed for it (not confirmed: the games log nothing).
  - "3 of 3 fell for it" on the big screen was read as disagreeing with a phone's "you got it
    wrong"; the scores were right.
  The owner had the sixth run's findings built (CLAUDE.md, "What the Yule playtests changed";
  engine 0.11.2, Knob OS 0.22.1 and Yule's pack are on the knob, untried by hand). The
  marshal finding was the players' invention: nobody pressed "Be the marshal" before 1:14,
  and the page already says what the knob then asks.
  A seventh run with those (`build/playtest/2026-12-14-23-24-yule-first/`, cut short by the
  cap of 400 calls in its fourth round) found two faults of the building's own, both mended
  since: a second tap asked for before the vote was taken for a tap that failed, so one tap
  now opens it; and the harness moved the engine's clock by the evening's time and left the
  pages' clocks on this computer's, so an 8-second countdown never ended and nobody was ever
  ready. `phones.mjs` now moves the pages' clocks too. Its other findings, not acted on:
  only the holder can read the knob, and the table spends the evening asking what it says;
  nothing says whether the knob is passed to each speaker or kept; a marshal request lands
  on the holder in the middle of Yule, which asks for no go-ahead so it is never held back;
  and two bluffers said aloud that they were.
  An eighth run (`build/playtest/2026-12-14-23-33-yule-first/`) stopped in its third round
  when the API account ran out of credit, so it has no report; a ninth stopped at once for
  the same reason.
  A tenth, with credit (`build/playtest/2026-12-14-23-49-yule-first/`, four whole rounds in
  27 minutes before the cap of 400 calls): no stall at the vote, everyone ready before each
  round, no story told twice, and the knob went to the games after the pass-on page. Open
  from it, for the owner to choose: only the holder can read the knob, and nothing says
  whether it goes to each speaker (the round where it did went best); "Nobody fell for it"
  was called a scoring fault by all five, three rounds running, though the scores were
  right; the one with no phone took "Passed to me, let me in!" for a way to join; a tap the
  moment a speaker was called skipped a story; nobody is named as quizmaster.
  The owner called a halt to running Yule on 2026-12-15, as churn, and had its big screen
  name who guessed right and who was fooled (CLAUDE.md), which is on the knob.
  Starts With… had its first run (`build/playtest/2026-12-15-00-15-startswith-first/`, cut
  short by the cap of 400 calls). Joining, the spin and the writing went well: 72 boxes in
  under three minutes. Marking then took 20 minutes of the evening for 7 of 18 questions of
  round 1, and nobody would play again. Found, none acted on but the last two:
  - Marking is about 150 knob actions a round, all by one holder whom nobody else can see.
    The owner chose a new marking for it the same day (CLAUDE.md, under Starts With…), built
    and on the knob: a tap a question, and only what a phone disputes comes to the knob. That
    also takes away the next two findings.
    Its first run (`build/playtest/2026-12-15-00-42-startswith-first/`, cut short by the cap)
    marked two rounds where the old marking managed 7 questions, and still called marking
    slow: a tap is 20 seconds in the harness, so 18 questions are 6 minutes there whatever is
    built. It found a challenge landing on the next question's answer, and a tap meant for
    "next" agreeing that two answers were the same. Both mended since: a phone names the
    question, and an untwisted tap leaves things as they were. Open from it: no join code
    once the game is on, and no way in without a phone; "Tap to start" and "Marked / Ask the
    marshal" on the knob when the go-ahead is the marshal's; a first "Start" refused because
    the knob's holder, who has no ready button in sight, was not ready; nobody found their
    points, which are under the answers on the phone.
    On 2026-12-15 the owner had these mended: the knob says who it waits for and who is not
    ready (CLAUDE.md), the short game is the default, and a phone's points are at the top.
    "Tap to start" on a marshalled knob was the harness, which looked while the pages were
    loading the game's own. The harness also made every tap cost what the slowest talker
    took, about 20 seconds, so marking looked slow whatever was built: each player now has
    their own time (`tools/playtest/README.md`), and a run covers less of an evening for the
    same calls, so the cap on calls is now 1200 (owner, 2026-12-15) and on minutes 120. Everything is on the knob, untried by hand.
    The run with that harness (`build/playtest/2026-12-15-01-08-startswith-first/`, 700 calls)
    played seven rounds of eight in 23 minutes of the evening, with ten disputes ruled on the
    knob in seconds each. Its first finding, that a round doesn't end when every box is full,
    the owner discounts: real people almost never fill a sheet in three minutes, and the
    players did in half a minute. So the players are now told to be as slow and as stuck as
    people, with the dice thrown for them each turn (`players.mjs`, `blanks` in the table).
    That prompt has not had a run yet: the owner stopped the first one on 2026-12-15.
    Mended from it: the marked answers on phones and the big screen were squeezed to a letter
    a line by a long "the same as"; the knob's "1 point as it stands" now says "1 gets a
    point, as it stands"; ending a round from the menu is logged. The harness's: the pages'
    clocks ran about a fifth fast, because they counted this computer's seconds too, so a
    phone said 0:00 while the knob had 40 seconds left. Open from it, none acted on:
    - Nobody could see who was winning or how far through the game they were, and a round's
      marks were taken for the end of the game. Scores are held back by decision.
    - The knob and the phones name people by what they typed, and a silly name ("pass the
      knob to xX_PoopLord_Xx") had the table asking who that was all evening.
    - The countdown's 3, 2, 1 under the letter has no words, and "Pass the knob to Priya"
      was held for 25 seconds by someone who thought it wanted a tap first.
    - "End this round" sits beside "End the game" and "Leave", and two people would not
      open the menu for fear of them.
    - Whoever holds the knob rules on a challenge, their own answer included.
    - Nothing on a phone says an answer is kept as it is typed.
    - Challenges went to the wrong answer four times, all one player's, probably from the
      squeezed list and the harness's like-named buttons.
    - The engine's log has a seat's age in it ("Nell is 7"), which `/log` then shows.
    - Proposed, not agreed: answers that are the same shown as one row ("Priya, Nell and
      Arthur: Jordan"), not each repeating the others' names.
  - "Snap! I had …" is pressed for answers that don't match, by mistake and for mischief,
    the game takes it, and the one who loses the point can't undo it. The holder's tap to
    move on also takes the button away before others can press it.
  - Clockwise is "Valid" and anticlockwise "Not valid", so a twist the wrong way does nothing.
  - The marshal's "Show joining codes" took the knob over in the middle of marking.
  - "Tap to start" on the knob does nothing while the go-ahead is the marshal's, and says so
    only in the log. Nobody knew what "sides" were.
  - A marshal request waits for a go-ahead, which marking never asks for, so it hung for
    fifteen minutes while phones said "a tap agrees, and a twist refuses" of a knob that was
    asking about an answer. The phones now say it asks at the next pause (words mine).
  - The marshal's "Rename" renamed the wrong seat: the harness pressed the first of several
    buttons that read the same. Mended in `phones.mjs`, not run since.
  What the earlier runs found that was not among the nine:
  - Joining: after the first phone joins, the knob leaves the Wi-Fi code, and after every
    hand-on it goes back to it. Both are as decided, and the new hint and the big screen's
    codes are meant to cover them.
  - A seated player whose phone has gone is still dealt into Yule. The marshal can now see it
    and take the seat away first, but nothing on the knob skips them once dealt.
  - The big screen shows nothing of a game played on the knob alone, and play again keeps the
    knob with one person.
  - `/help` doesn't mention the big screen's codes or the swipe. Its words are the owner's.

**Xbox controllers** (2026-12-14). The second chip, `knob-esp32` 0.4.6, pairs with up to four
over BLE through NimBLE and ESP-IDF's HID host, and sends their buttons to the S3 over the link
(TCP port 7000, a line a change, `os/esp32/main/pads.cpp`). The owner's Series X|S controller
is paired: it rumbles when it connects, its logo goes solid, and its buttons reached the S3.
It reconnected by itself after the second chip restarted. The one thing that made it work was
legacy pairing (`CLAUDE.md`). Before that, every symptom (the logo still flashing, no
reports, the link dropped after ten seconds) came from Secure Connections. A controller works
the knob on any game (`engine/pads.h`, Knob OS 0.20.0, on the knob), though nobody has yet said
whether it felt right. The marshal can now give a controller to a seat (`pad <seat> <n>`,
`engine/table.h`), and in the horse race it then rides that seat's horse, LT and RT, both to
jump. The horse race has hurdles from its second race (`games/horserace/game.h`). Its pack is
on the knob, and so are the engine side (Knob OS 0.21.2 with engine 0.11.0, pushed by the
selfie session from the same tree) and the console's pack with the marshal's controller
choice. None of it has been tried on the knob. Tried
in `tools/sim`, which now takes `pad` lines on `/dial/ws`, with a script acting as two phones
and the controller: the controller won race 1 for its seat and jumped race 2's first hurdle.
What is left is in `BACKLOG.md`.

**Selfies** (`CLAUDE.md`) were built on 2026-12-14: engine 0.11.0 and Knob OS 0.21.2, which
is on the knob with the console's, Round the Houses' and Starts With…'s packs. A phone takes
one on the landing page, the marshal sends one for someone with no phone, and they show
wherever `web/table.js` draws a person: the landing page, the big screen, the marshal's rows,
every standard leaderboard, Round the Houses' pairs and Starts With…'s read-out answers. Its
test is `a_seat_may_have_a_selfie` in `engine/table_test.cpp`. The pages were driven in
`tools/sim` by a headless browser that chose picture files, and looked at. Nobody has used a
real phone's camera, and Round the Houses' and Starts With…'s changed lines were not looked
at in a picture. `BACKLOG.md` has what is left.

**A full table was tried on the knob's web server for the first time** (2026-12-14), by
twelve scripted phones on the home network, each sending a selfie and then fetching all
twelve. Three faults came out, none of them to do with selfies, and 0.21.1 and 0.21.2 mend
them in `os/sdkconfig.defaults`:

- At 16 sockets the twelfth phone was refused, and every page with it.
- Messages for the phones were thrown away when nine or more were told at once: the web
  server's queue held 6. It holds 48 now and the engine waits for room.
- At 16 TCP connections, which are counted apart from sockets, fetches were refused and
  reset though sockets were free. It is 48 now.

With those, twelve phones each fetching the twelve faces at once, 144 fetches, all arrive
whole: in 3.3 s one at a time, which is how the pages do it, and in 4.3 s six at a time. No
WebSocket was lost. Before them, 82 of the 144 failed. `os/sdkconfig` is not in git: delete it
or change it to match when the defaults change, or the build keeps the old values.

The first push of that work, 0.21.0, restarted the knob while a horse race was being played
on it. Read the knob's log for a game in play before pushing a firmware. The log of 0.20.0
before that said it had "started because the firmware crashed", which nobody has looked into.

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
