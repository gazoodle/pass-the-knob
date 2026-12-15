# Backlog

Unfinished parts of the move from the prototype, recorded on 2026-12-12.

- **The prototype can be archived.** It was retired on 2026-12-12, and on 2026-12-13 the owner
  dropped the last two things that lived only there, `embed.mjs` and
  `docs/firmware-release.md`: neither is coming over. Archiving it is the owner's to do.

Round the Houses and the table, recorded on 2026-12-14.

- **Round the Houses' numbers** (`games/describe/game.h`)
  await a real table: 60 seconds, one skip, the easier words under 12.
- **Who plays Round the Houses is settled before a game and not during it.** Someone who sits
  down late plays from the next game.
- **A quizmaster's average is rounded to a whole point** in Round the Houses, because the
  engine's scores are whole numbers (`engine/scores.h`). An exact average needs the engine,
  the firmware and `web/table.js` to carry fractions. The owner has not said whether the
  rounding will do.
- **Round the Houses each for themselves has not been played by people** (built 2026-12-14).
  To judge at a real table: whether a round is too long a wait at seven or more, where each
  person guesses for one minute in six, and whether the dial should say who is quizmaster.
- **A game is not told who holds the knob except by asking for it to be passed.** The horse
  race's rider is still the one name the marshal gives (`knob <name>`), not a seat.
- **The other games' packs carry the `table.js` they were built with.** It is the same but for
  marking a pair's row as a phone's own, which only Round the Houses has. Rebuild them when next
  pushed.

Knob OS, recorded on 2026-12-12.

- **Firmware may be fetched over plain HTTP**, which suits a throw-away server on the bench. A
  release build should fetch over HTTPS only. Do it before a knob leaves the house.
- **The knob can't fetch from a GitHub release yet.** Tried on 2026-12-13 with 0.11.6 and a
  `releases/latest/download/` address: TLS worked, then `HTTP_CLIENT: Out of buffer` on the
  redirect, whose address is longer than the client's 512 bytes. Raise `buffer_size` and
  `buffer_size_tx` in `config.cpp` and `packs.cpp`, and try it again.
- **The finger-lifting time is close to the frame time**: 80 ms of silence is taken for a finger
  lifting (`os/main/board.cpp`) and a frame takes 47 ms to send. The gestures passed their tests
  on 2026-12-12, but a slower frame could split one touch into two.
- **The log was not saved across a factory reset or a change of Wi-Fi** on 2026-12-12, though it
  was across an update. The cause is not found (`HANDOVER.md`).
- **The log is saved to the card only when the knob restarts itself** (an update, a change of
  Wi-Fi, a reset). After a crash or a watchdog restart only the reason is known. Write the log
  to the card as it goes if that isn't enough.
- **The battery's divider is unconfirmed**: `os/main/battery.cpp` takes the board to halve the
  voltage, from a community project, and its percentage is a straight line. Check the voltage
  at `/log` against a meter.
- **Idle only dims the screen.** The knob does not sleep, and the second chip runs its access
  point all the time, so the battery drains while nothing is happening.
- **The knob's own page is built into the firmware** (`os/main/phones.cpp`), for a card with no
  `console.pack`. It only says that the card has no pages.
- **Updating a knob that has been reset means typing the firmware's address again** on a
  phone, because a reset forgets it and there is no release address yet.

The console and Yule, recorded on 2026-12-13.

- **The firmware is a development build** (`CONFIG_KNOB_DEV=y` in `os/sdkconfig.defaults`): its
  settings, its update and its pack fetch need no key. Turn it off before the knob leaves the
  house.
- **A phone's page shows its last state while it is disconnected**, as the prototype's did. It
  reconnects by itself, but nothing on the page says the state is old.
- **A fetched pack is not checked beyond its shape**: it must be a whole tar with a title and
  a module, and nothing says who made it.
- **A pack that arrives while a page is being sent waits for the page** on the engine's task
  (`os/main/phones.cpp`).
- **Packs can be fetched but not removed** from the settings page.
- **`games/yule/main.cpp` is 422 lines**, past the 400 where a file gets a warning.

The games level, recorded on 2026-12-13.

- **Colossal Cave is slow to answer on the knob.** Measured from its log on 2026-12-13, the
  first time it ran there (Knob OS 0.14.6): a tap that only runs a command takes 0.7 s with
  no card read, so that is the game's own code in the interpreter. A tap that brings a new
  painting takes 1.7 to 3 s, of which 0.7 to 1.6 s is reading its 259 KB: the painting lies
  deep in a 30 MB file and FAT follows the file's chain from its start to get there
  (`CONFIG_FATFS_USE_FASTSEEK` is off). Starting the game takes 1.9 s. Not yet measured:
  Continue on a long adventure, which plays the commands again 100 ms at a time. Not yet
  judged by the owner: the swipe, the 14 pixel words and the gold box on the glass.
- **A fetched pack is written beside the one it replaces**, so a card needs room for two. The
  Cave's is 55 MB of a 498 MB card.
- **The Cave's `main.cpp` is over 500 lines**, past the 400 where a file gets a warning.
- **The Cave's pack still builds the font trial** (`font-samples.cpp`, `web/font-sample.html`),
  which chose the fonts and has no use now.
- **The factory reset's emptying of `state/` has not been tried on the knob**, and nor has a
  save cut off by the power going.
- **A game with no page of its own strands the phones.** The knob then serves its built-in
  page, which doesn't use `table.js`, so the phones don't come back to the console's page when
  the game ends. Tic-tac-toe has a page for that reason. Serve the console's page instead.
- **The first visit to a page with a picture takes half a second**, measured on the knob on
  2026-12-13 for the games' page with the placeholder painted. The navigator now keeps each
  picture once made (`pictures_`), so only the first visit pays. If that still drags, draw
  the words first. Not yet timed: a picture read from a pack, and the cache on 0.11.3.
- **Turning the dial feels disconnected from its clicks** (owner, 2026-12-13, on 0.11.4):
  better than it was, but the pages don't seem tied to the detents, and the owner is not sure
  why. Measured on 0.11.4: of 320 pages shown, three took over 100 ms (184 to 211 ms, thought
  to be first visits to a picture), and a frame sends in 23 ms. Not looked at: how long a
  page takes under 100 ms, whether a fast spin shows one page for each detent or drops some,
  when the haptic tick plays against the page appearing, and whether the page should move
  with the dial. Measure before changing anything.
- **The card is 84% full of the demo files it shipped with** (found 2026-12-13): `mjpeg`,
  `music`, `clockbg`, `aida64`, `weather`, `night7`, `fonts`, `pic` and `txt`, 420 MB. They
  are backed up (`CLAUDE.md`). Deleting them is the owner's decision; the knob has no way to
  delete a file yet.
- **The card is read at 1.65 MB a second** (measured 2026-12-13: 97 MB in 59 s, in 16 KB
  pieces, through `/card`), slow for a card on four wires. Not looked into: the bus's clock,
  which is at ESP-IDF's default, and the size of the pieces read. It is now the larger part
  of a download's time.
- **The knob went silent for four minutes after a download was cut off** (2026-12-13, 0.11.8),
  to pings as well, and the cause was lost (`HANDOVER.md`). The home network had also dropped
  the knob during an update earlier that day. If it happens again, read `/log` by address
  once it is back, before anything restarts it.
- **A lookup of `pass-the-knob.local` takes five seconds on a Mac unless it asks for IPv4
  only**, because the knob gives no answer about IPv6. Not looked into: whether a phone's
  browser waits too, and whether the knob can say it has none. `tools/push` and `tools/look`
  should look it up with IPv4.
- **`tools/push` says the knob has taken a file once it has been served**, even when the
  knob's fetch then failed, as on 2026-12-13 when the home network dropped the knob part-way.
  Have it read the knob's log for "is in place", the new version, or "Not updated".
- **The settings code takes 111 ms to appear** (measured 2026-12-13), against under 100 ms for
  the page's code. The firmware logs any event over 100 ms with its time reading the card and
  sending the frame (`os/main/board.cpp`); read that before changing anything.
- **No game or page has a painting yet.** The games' page and both games show the engine's
  placeholder. A painting goes in as `web/art.png`, `games/yule/art.png` and
  `games/tictactoe/art.png`.
- **Leaving a game is each game's own business.** Tic-tac-toe leaves on a hold, and Yule from
  its lobby with a twist and a tap. If a third game does it a third way, give the engine one.
- **`engine/navigator.cpp` is close to 400 lines**, where a file gets a warning, and
  `engine/navigator_test.cpp` is 466, past it. The drawing and the games level's tests are the
  parts to split off.

Asked for by the owner, 2026-12-13.

- **A game can be added from a file.** Someone is emailed a `.pack`, saves it on their phone,
  and adds it to their knob from the settings page with a file picker, which uploads it. It
  needs the settings key, as fetching a pack does. The knob already checks a fetched pack's
  shape, and the upload goes through the same check.

The usage modes, recorded on 2026-12-13.

- **`os/main/board.cpp` is 414 lines**, past the 400 where a file gets a warning. Its card
  half (reading, listing, arrivals) is the part to split off.

The big screen, recorded on 2026-12-13.

- **What the big screen's lobby still lacks** (2026-12-15; the lobby itself is built,
  `CLAUDE.md`):
  - The marshal can't silence someone who shouts what they shouldn't. They can take the seat
    away between games, which is when the lobby is shown. The builder left it out as not
    needed yet.
  - The box to shout from is on the console's page only. A game's page before it starts
    (Yule's lobby) shows the wanderers on its big screen and has no box: it is one line,
    `<Shout />` from the kit.
  - Twelve people cross each other as they walk, and their names cross too. Each walk heads
    for the emptiest place, which keeps them apart when they stand.
  - Not tried: a real television, a real phone's camera for the larger picture, and twelve
    phones sending selfies at once now that each is up to 110 KB.
- **A game can't ask whether a big screen is there.** Colossal Cave will want to, to choose
  where its picture goes. Add the call and the event to the games' contract with that game.
- **The second chip serving phones** (owner, 2026-12-14, not built). The link between the chips
  is up at 4 megabaud (`os/main/link.h`, and `docs/design-notes.md` for what was measured), and
  carries only the second chip's log and its firmware. The idea is that it takes connections
  off the S3: big screens, pictures and pages, at an address of its own that the S3's pages
  point at.
  - On the knob's own Wi-Fi the second chip can join it at a fixed address, 192.168.4.2.
  - On a home network the S3 has no access point, so the second chip would join the home
    network itself: the S3 gives it the name and password over the link, and it reports back
    whatever address it was given. The owner has not decided whether it may hold that password.
  - It has no card and about 200 KB of memory, so what it serves comes over the link from the
    S3, or is kept in its 4 MB of flash.
  - Before the link carries much: the S3's UART interrupt is not one that runs while its flash
    is written (`CONFIG_UART_ISR_IN_IRAM`, as `os/esp32/sdkconfig.defaults` has), and the S3
    has not been sent much while it writes its flash or card. A released knob replaces the
    second chip's firmware only in a development build; it wants the settings key.
  - `/link` on the S3 and `/baud`, `/counts`, `/sink` and `/source` on the second chip are the
    speed test. Take them out once the speed is settled.
- **Selfies: what is left** (built 2026-12-14, `CLAUDE.md` and `HANDOVER.md`).
  - Nobody has taken one with a real phone's camera. Only a headless browser and scripted
    phones have. To judge on a phone and a television: whether 256 pixels is enough, and how
    a photo taken sideways comes out.
  - The words on the landing page ("Take a selfie", "Change your selfie", "Remove it", "Their
    selfie") are drafts the owner has not read.
  - Faces are not yet in: the horse race's lanes, whose riders are told to the page by name and not by
    seat; Ravenous Raptors, which is drawn on a canvas; the go-ahead bar's "Not ready" names;
    and nudges, which only Yule's page shows.
  - On the dial, later: the phone would send a second small copy in the knob's pixel format
    at the same time. The obvious place is the screen that asks for the knob to be passed.
  - The knob clears `tmp/faces/` when it starts, because the table is lost with the power.
    When a knob that lost its power offers to carry on (below), it keeps them until carrying
    on is declined (`engine/engine.h`, the constructor).
  - A phone can send selfies as fast as it likes, and each is a write to the card. Fine among
    friends at one table.
- **A full table on the web server** (measured 2026-12-14 with twelve scripted phones on the
  home network, `HANDOVER.md`). The limits are now 40 sockets, 48 TCP connections and a queue
  of 48 messages for the phones (`os/sdkconfig.defaults`). Still to try: twelve real phones on
  the knob's own Wi-Fi, all loading a game's page at the moment it starts.
- **Sound through a Bluetooth speaker** (owner, 2026-12-13): the second chip is the only one
  with classic Bluetooth. A big screen can already make a game's sounds from its page, so
  this is for a table with no big screen.
- **The knob drives the house's sound or video, through Home Assistant or Casa Mia** (owner,
  2026-12-15, an idea only): a game could then have music, clips or pictures in it, played on
  the room's speakers or television. The decision of 2026-12-12 has the knob outside Home
  Assistant's ecosystem and says it could offer a REST API later, and a knob plays without
  ever joining a home network, so a game must still work with none of this there. Games for
  Home Assistant itself came up in the same breath, and the owner stopped the thought.
- **No settings skin exists.** The firmware serves one from `web/config/` in the console's pack
  if it is there, and nothing has been written for it or tried on the knob.

The About page, recorded on 2026-12-13.

- **The About page says whether an update is available** (owner). It needs somewhere to look:
  the releases of the console's public repository, which doesn't exist yet. Build it with
  the release address (above), and check when the page is opened, not on a timer.
- **The maker's line links to the maker's GitHub home** (`web/table.js`, `os/main/about.html`,
  `os/main/settings.html`). Point it at the console's repository once that is public.
- **The knob's built-in landing page is still plain** (`own_page()` in `os/main/phones.cpp`),
  the one a blank card gets. It should look like the settings and About pages.

- **The horse race: power-ups and hazards** (owner, 2026-12-13, after the first cups were
  played). Hurdles were built on 2026-12-14. A power-up makes each left-and-right pair a double
  or a treble stride. A dog may run across the track. None of them turns up in the first race
  of a cup. Hurdles are still to be tried on the knob, and a phone's two buttons pressed
  together have been tried only in a headless browser, not on a real phone's glass.
- **The horse race gives a phone no sign of a mistake** (owner, 2026-12-13): a press on the
  wrong side, or one that came too soon, counts for nothing and the page says nothing. It
  wants a sound or a buzz, an "oops".
- **The big screen did not change at the end of a horse race** (owner, 2026-12-13, on the
  knob). Not reproduced: in `tools/sim` it shows the result, and the knob's log for that
  session has no message that failed to queue or send. Which device the big screen was, and
  what it went on showing, are not yet known.
- **The horses move a little jerkily** (owner, 2026-12-13, on the knob). The knob tells the
  pages where they are five times a second and the page glides each for 200 ms. Not measured.
  Two things to try, measuring before and after: whether the knob's small messages are held
  back waiting for the last to be acknowledged (`TCP_NODELAY` is not set in `os/main`), and a
  glide a little longer than the gap between messages.
- **The horse race's handicap after its first evening** (2026-12-13, from the knob's log): a
  race took 20 to 23 seconds, and the knob's rider rode about 4.2 swings a second. In the last
  three cups the knob's rider won seven races of eight. `knob_stride` in
  `games/horserace/game.h` is the number, if that is too easy.
- **What the Xbox controllers left open** (2026-12-14; built that day, `CLAUDE.md`).
  - Only the horse race hears a seat's controller (`pad()` in `games/sdk/knob.h`). Every other
    game is played with one only as the knob. Raptors is the next to want it.
  - "Forget" on `/config` says the controllers are forgotten as soon as it is sent. It should
    wait for the second chip to say so: one was lost on 2026-12-14, sent down a link that had
    just dropped as the second chip restarted.
  - The second chip still logs every advert from a gamepad it hears, and the reports' handles
    and properties when one connects (`os/esp32/main/pads.cpp`). Quieten them once pairing has
    been tried with more controllers.
  - Not yet tried: a second controller, switching one off and on with the new bond, and the
    sticks and triggers on the knob.
  - The marshal's own link to `/config`, with a key of its own (`CLAUDE.md`), is not built.
  - `tools/look` has no cases for the Controllers section of `/config`.
  - Knob OS 0.20.0 restarted once with a panic on its first start after the update, and then
    ran steadily. The knob keeps no core dump, and the owner chose on 2026-12-14 not to add one
    then. The cause is not known.
- **What the scores left open** (2026-12-13, built that day: `CLAUDE.md`, `engine/scores.h`).
  - The horse race's cup and Raptors' round now end on the engine's leaderboard on the dial,
    in place of the screens they had: the cup no longer shows the knob rider's place in big
    figures. The owner has not yet judged either on the knob.
  - The dial's leaderboards show the rows that fit, six for a game and seven for the evening.
    A phone's page shows them all.
  - Whoever holds the knob is one name for the whole evening, though the knob is passed round.
  - The horse race's and Raptors' pages keep their own look for the scores, and no game's
    page uses the standard leaderboard in `web/table.js` yet: only the console's page does.
  - Colossal Cave and tic-tac-toe report no scores.
- **Text wrapped for the round screen is still each game's own** (2026-12-13). Yule wraps by
  counting characters, as the prototype did, and Colossal Cave by measuring its own text in
  pixels. Sharing one in `games/sdk/knob.h` would change where Yule's lines break, so it needs
  the owner's eye on Yule's screens. The rest of what the games repeated is in `knob.h` now
  (`is_tap`, `left_on_hold`, `table`, `tell_everyone`, `Shown`), and Yule, tic-tac-toe, the
  horse race and Ravenous Raptors use it. Colossal Cave does not yet: it was being brought
  over by another session at the time, and its `touched()` and its seats are the places.
- **The horse race's page has not been looked at when a spare horse gives way** to someone who
  sits down between races. The rules' test covers it, and the page removes the lane, but no
  picture of it was taken.
- **Carrying on after the power is lost** (owner, 2026-12-14). The owner's knob is powered by
  USB and the plug can fall out as it is passed. Half of it is built (2026-12-15): the table
  is kept on the card and comes back, and every page finds the knob again and loads itself
  afresh (`CLAUDE.md`). What is left: at power-up, if a game was running, the knob offers to
  carry on from the game's last save, by a twist and a tap, and every phone is told the state
  at that point. Each game has to keep enough to do that, and be tried with the power pulled.
  The medals, the marshal and controllers given to seats are lost at a restart too.
- **The next runs of `tools/playtest` with Claude** (owner, 2026-12-14). Five ran on 2026-12-14
  (`HANDOVER.md`). The fifth, Yule after the owner's nine changes, played a whole round and
  started a second. Run the other games, and Yule again with `--knowing`. A run is $2 to $4.
  What the runs found that is the knob's own and not yet decided is in `HANDOVER.md`.
- **Three files are near the 600-line limit** (2026-12-14): `engine/engine.h` (579),
  `engine/table.h` (567) and `tools/screens.cpp` (589). Split each before its next change:
  the marshal's doings out of the table, the Console's answers out of the engine, and a file
  for each game's screens.
- **The games say nothing in the knob's log** (2026-12-14). A game can log (`knob::log`), and
  none does but to say it is leaving, so the log of every playtest stops at "is starting" and
  could not show why Yule stalled. Each game should log what it does and why: a deal, a round
  starting, whose turn, a go-ahead, the end.
- **The marshal's controls on a page of their own** (owner, 2026-12-15). Why: at the foot of
  every page they are confusing, and they are about to grow. The page has a part that opens
  for each kind of thing the marshal does.
  - **The marshal can overrule what a player says of themselves**, their age first: the
    mischievous will say they are 3 so that a game goes easy on them. Once the marshal has
    set it, the player can no longer change it.
  - **The big screen says so**, for everyone to laugh at: what the player tried, and that
    the marshal caught them.
  - Not settled: what else is overruled this way (a name can be put right today, and a
    selfie taken away), the words on the big screen, and whether the page is the kit's
    `Marshal` moved or a page of the system's like settings and About
    (`docs/look-and-feel.md`, step 7). The marshal can set anyone's age today
    (`engine/table.h`), and the player can set it straight back.
- **Voting a player out of a game's play** (owner, 2026-12-15, deferred). The owner's idea
  for a player who holds a game up: the table votes them out. Not built, because since
  2026-12-15 only the marshal could hang a game and the table can overrule them
  (`engine/role.h`), and because each game would have to cope with a seat dropping out part
  way. Build it if a real evening shows one player hanging a game.
- **What the stop menu left open** (2026-12-15, `engine/stopping.h`). A long hold is 2 seconds
  and untried on a knob. A controller can't make one: B is a hold (`engine/pads.h`). The
  game's clock runs on while the question is up. Starts With… still has its own menu on a
  hold, with "end the round" and "end the game", which the engine's has not.
- **What Starts With… left open** (2026-12-14, built that day: `CLAUDE.md`, `games/startswith/`).
  - Nobody has played it, on a knob or off one. The numbers to tune are at the top of
    `games/startswith/game.h`: 150 seconds to write, and 5 for the spin and the count-in.
  - The marking's length with a full table has not been timed. If it drags, play fewer rounds
    or the short game before changing how it is marked.
  - The big screen's tick for the last ten seconds has only run in a headless browser. It
    needs trying on a television: cast from a Chrome tab, over AirPlay, and in a television's
    own browser, which may not make a sound at all.
  - The letter is drawn at 96 pixels. A 128-pixel font would be the twelfth in the engine's
    list (`tools/make_font.py`, `engine/wasm_game.cpp`, `games/sdk/knob.h`), and the owner is
    to judge on the knob whether 96 is big enough.
  - A short game never asks the last six questions of each set. If that matters, order each
    set with the six least wanted last.
  - Its menu on a hold is its own, until the engine has one for every game (above).
  - Its place is not kept if the knob loses power (above): the answers typed in the round
    being written come back from the phones, and everything else is lost.
  - `main.cpp` is 508 lines and `tools/screens.cpp` 531. Both are past 400, so the next
    addition to either should split it first: the drawing out of `main.cpp`, and a file for
    each game's screens.
  - `tools/test` takes 19.9 seconds (2026-12-14, with the go-ahead's two test files), over its 15. Each game adds about a second, nearly all
    of it compiling, so it wants the games' tests built in parallel.
- **What the marshal left open** (2026-12-14, built that day: `CLAUDE.md`, `engine/table.h`).
  - Nobody has tried it on a knob. It was played in `tools/sim` with three phone pages, on the
    console's page and in Round the Houses and Starts With…, and its screens and pages were
    looked at.
  - A seat is taken away only between games. A game holds seats by their numbers, and taking
    one away moves the rest down, so a game from the card refuses (`Game::unseated()`). Mending
    a game that someone has dropped out of is still each game's own business.
  - Nothing in the engine can stop a game showing the marshal an answer: the engine doesn't
    know what a game's messages mean. What holds today is that the marshal's own commands are
    all in the table and reach neither the scores nor what a game tells a seat, and that
    `games/sdk/knob.h` tells a game's author not to. `tools/monkey`'s secrecy checks could be
    made to watch the marshal's phone.
  - Handing the role to someone with no phone, or whose page is closed, does nothing, and the
    marshal's page only says they need their page open.
  - Asking to be the marshal takes the knob's screen until it is answered, in a game as well.
    A seat that was refused waits 20 seconds before it may ask again (`ask_rest_ms`). If that
    is used to spoil a game, refuse asking while a marshal's page is open.
  - Colossal Cave's pack was not rebuilt, so its page has no marshal's controls.
  - `engine/table.h` is 564 lines and `engine/engine.h` 541, past the 400 where a file gets a
    warning and near the 600 where it must be split. The marshal's commands and the go-ahead
    are the parts to split off. `games/startswith/main.cpp` (545), `games/describe/main.cpp`
    (491) and `games/yule/main.cpp` (436) are past 400 too.
  - The words on the knob's question and in the marshal's part of the pages are drafts the
    owner has not read.
- **What the go-ahead left open** (2026-12-14, built that day: `CLAUDE.md`, engine 0.8.0).
  - Nobody has played it on a knob. It went on with Knob OS 0.18.1 and has been in each
    build since (0.21.2 on 2026-12-14). It was played in `tools/sim` with three phone pages in the horse
    race, Ravenous Raptors, Round the Houses and Starts With…, its pages and screens were
    looked at, and `tools/monkey` plays it. Yule's step back has no test and its page was
    not photographed.
  - Decisions the builder made that are the owner's: Yule is left to its quizmaster, with
    only the marshal's step back; what counts as moving on is the start, the next race,
    round or turn, and playing again; marking in Starts With…, the describer's taps and the
    choices in Starts With…'s menu stay on the knob; tic-tac-toe and Colossal Cave ask for no
    go-ahead.
  - With no marshal the knob gives the go-ahead and there is no step back, as only the
    marshal's phone has it.
  - A go-ahead waits for everyone only at a game's start, and at each race or round of the
    horse race and Ravenous Raptors. Between turns of Round the Houses and rounds of Starts
    With… the marshal just gives it.
  - The words are drafts the owner has not read: "I'm ready", "Not ready after all", "Back a
    step", "Not ready yet", "Ask the marshal" on the dial, and each go-ahead's name.
  - Ravenous Raptors has no test of its module, so its go-ahead and step back are checked
    only by the monkey and by hand in `tools/sim`.
- **Made-up players** (owner, 2026-12-14, not built; the decision is in `CLAUDE.md`). Not
  before Christmas 2026.
  - The engine's part: a seat marked as made up (`engine/table.h`), which wins no medal as a
    game's made-up entrants already don't (`engine/scores.h`), is skipped by `knob::pass()`,
    and is never the first at the table or the marshal. A game says in its pack that it can
    play them, beside `players`. Where the knob objects that the table is too small for such
    a game, it offers to make up the number.
  - The games' part, each its own. The horse race's spare horses and tic-tac-toe's opponent
    are there already and would move onto the engine's seats. Ravenous Raptors is the easy
    next one. Starts With… needs answers written for its 216 questions and 20 letters. In
    Yule a made-up player could vote and could not tell a story. Round the Houses can't have
    one.
  - The knob should say which games can be played alone, in "What next" or on each game's
    page. The owner approves the words.
  - Scripted phones against a real knob, for the owner to feel a full table's game there.
    Not checked for `tools/monkey`'s players: whether they can be pointed at a knob's `/ws`.
    `tools/playtest`'s can't: the driver sets the engine's clock through `tools/sim.mjs`.

Trivia, recorded on 2026-12-15.

- **Trivia is built without teams** (2026-12-15, `games/trivia/`; the decision and what the
  builder chose are in `CLAUDE.md`). For the Christmas 2026 knobs.
  - Teams wait on the sides being lifted out of Starts With… into the kit and engine, which
    another agent is building. Until then everyone plays for themselves.
  - The owner has not approved the first 820 questions, in eighteen categories
    (`games/trivia/questions/`). The owner added three more categories on 2026-12-15, and the builder three
    "Fiendish" ones to go with them, which the owner is to read: what the web could not
    confirm is said in each question's `check`. The
    495 the builder wrote have been read by nobody else.
  - Nobody has played it on a knob. The 20 seconds, the 6 for the right answer, rounds of 5
    and the share of questions for children are to be tuned in play
    (`games/trivia/game.h`, `main.cpp`).
  - Round the Houses still deals its words with its own code. It should move onto
    `games/sdk/deck.h`, which was written from it, reading the files it has already kept on
    knobs.
  - No other timed game offers a break yet (`knob::paused()`, the kit's `Pause`). Starts
    With… between rounds and the horse race between races are the places for one.
  - `tools/playtest` has not been run on it.
  - `tools/screens.cpp` is at 599 lines, so Trivia's screens went into
    `tools/screens_trivia.h`. The file wants splitting by game.
  - `games/trivia/main.cpp` is 529 lines, in the band where a file is to be split before it
    grows: the dial's drawing would go into a file of its own.
  - Not looked at: the made-up states at 390 wide, and the lobby and picking states after the
    answers went to one a line on phones. Only the 320-wide phone states and the big screens
    were viewed since.
  - The kit's `Pause` is not on the specimen page (`web/specimen.jsx`).
- **"Go for broke" in Trivia** (owner's idea, 2026-12-15, discussed and deferred the same day
  so the project gets finished; nothing is decided or built). The question is shown first
  with no answers, and each player has about 5 seconds to choose "Go for broke" or "Give me
  the options". Going for broke is a box to type the answer into, for double points. The
  owner also liked points for a question's difficulty (every question has a `level` of 1 to
  3). What the discussion found, all of it the builder's and none of it agreed:
  - No answers may be shown anywhere (big screen, dial, other phones) until every typed
    answer is in, or whoever is typing copies the right one of four.
  - Whoever plays on the knob or a controller can't type, so can't have the double.
  - Not every question works without its answers ("which of these", "Finish the line", true
    or false). Each of the 1,173 would need a flag, drafted and then approved by the owner.
  - Marking: right at once on a match after folding case, accents, punctuation and a leading
    "the", and no fuzzy matching ("1956" for "1966"). A near miss is wrong unless the typist
    claims it, and a claim is the table's decision on the knob, as in Starts With…. Not the
    marshal, who gets nothing that changes a score. "Rowling" for "J.K. Rowling" may want a
    list of accepted answers for a question.
  - Level points on every answer make the children's questions worth least and a Fiendish
    round worth three ordinary ones. The builder proposed them in the gamble only: 1 point
    with the options, 1 plus the level for a typed answer.
  - A marshal's option, off unless chosen.
- **The kit's sound button covers the last row of a big screen's leaderboard** (seen
  2026-12-15 in Trivia's made-up states, at 1920 by 1080 with twelve at the table). It is
  the kit's, so every game's big screen has it: the button wants a place that nothing scrolls
  under, or the page room at its foot.
