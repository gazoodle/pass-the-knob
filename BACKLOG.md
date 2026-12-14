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
- **The joining form, the meter and the laggards' nudges are still Yule's** (`games/yule/web/`),
  kept so that Yule looks as it did. The table's logic moved to the engine and `web/table.js`.
  Share the visuals when a second game needs them.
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

- **The joining codes on the big screen** (owner: not in the first version). It would speed
  joining up, and works against passing the knob round.
- **A game can't ask whether a big screen is there.** Colossal Cave will want to, to choose
  where its picture goes. Add the call and the event to the games' contract with that game.
- **The web server's sockets limit the table before the Wi-Fi does**: 16 in all and 13 for
  the server, one held by each phone or big screen and one more for a moment by each page
  load. Twelve players and a big screen leave none spare. Nobody has yet tried more than three
  phones on the knob: see what ten do before changing it.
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
- **Selfies** (owner, 2026-12-14, discussed and not built). Each person may upload one on the
  landing page, and the marshal for someone with no phone. They are for the pages, not the
  dial: the leaderboard, the players' screens, handing the knob over, nudges. Decided: kept on
  the card in a `tmp/` folder, which is this evening's and is where the table, scores and a
  game in progress would go for "carry on" after a power cut; it is cleared when the table
  empties, when carrying on is declined and by a factory reset. Decided: the marshal can take
  one away. Decided: on the dial later, and it goes on the Christmas 2026 knobs. Proposed and
  not yet agreed: the phone crops to a square JPEG of about 256 pixels, which the knob stores
  and never decodes, and `web/table.js` gets one function that draws a person, so every game
  has faces on its leaderboard at once. The reasoning for those, and the rest of what was
  proposed:
  - 256 pixels is a JPEG of 10 to 15 KB, which is plenty for a face beside a name on a phone
    or a television, and twelve of them are a quick upload each over the knob's Wi-Fi. The
    owner may want it larger, which is why it goes on the card and not in memory.
  - The knob never decodes it because only browsers show it. The engine then needs no JPEG
    decoder, and the firmware only keeps bytes and serves them.
  - The welcome picture's upload (`os/main/settings.html`) is the wrong model: it crops to
    what the knob's screen shows, in the knob's pixel format.
  - The button goes under "Hello, name" on the landing page, and offers the front camera or
    the photo library. The marshal's form for someone with no phone gets the same button.
  - The function in `web/table.js` draws a face and a name, or initials on a colour for
    someone with no selfie. The leaderboard, the marshal's line and nudges use it. Each
    game's own page then swaps its name chips for it, and Yule's React page is the biggest
    of those jobs.
  - The phone keeps its own copy and sends it again when it next joins, so nobody retakes
    theirs each evening.
  - To be measured before choosing, in `tools/sim` and on the knob: how the faces reach the
    other phones. Fetching them as ordinary images is simplest, but twelve phones each
    fetching twelve faces leans on the web server's sockets (above). Sending each once over
    the WebSocket a phone already holds avoids that.
  - For the dial, later: the phone would send a second small copy in the knob's pixel format
    at the same time. The obvious place is the screen that asks for the knob to be passed.
  - "Carry on" after a power cut is not built (below), so clearing `tmp/` when it is declined
    waits for that. The other two clears don't.
- **The web server's socket limit is a setting** (found 2026-12-14): the item above reads as
  if 16 were the most there can be. `CONFIG_LWIP_MAX_SOCKETS` goes to 253 in this ESP-IDF.
- **Sound through a Bluetooth speaker** (owner, 2026-12-13): the second chip is the only one
  with classic Bluetooth. A big screen can already make a game's sounds from its page, so
  this is for a table with no big screen.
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

- **The horse race: jumps, power-ups and hazards** (owner, 2026-12-13, after the first cups were
  played). Hazards are hurdles on the track, cleared by pressing both buttons at once to jump.
  A power-up makes each left-and-right pair a double or a treble stride. A dog may run across
  the track. None of them turns up in the first race of a cup. What the knob's rider does to
  jump, having no buttons, is not decided.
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
- **Game controllers for people with no phone** (owner, 2026-12-13): the second chip connects
  to one or more Xbox controllers over Bluetooth, and each is a player. It needs the second
  chip to host the controllers, the serial link between the chips (untested,
  `docs/design-notes.md`) to carry their buttons to the OS, a place at the table that is not a
  phone, and a way for a game to hear a button. Bluepad32 is the maintained library to look at
  first. A player with a controller has no page, so they need a big screen to see the game.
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
  - Game controllers (above) would be places at the table of the same kind as the knob's.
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
  USB and the plug can fall out as it is passed. At power-up, if a game was running, the knob
  offers to carry on from the game's last save, by a twist and a tap, and every phone is then
  told the state at that point. The engine would have to keep the table (seats and tokens) on
  the card as well as the game's own save; whether it keeps any of that today has not been
  checked.
- **The first runs of `tools/playtest` with Claude** (owner, 2026-12-14; built that day and run
  only with `--dry`). They need credentials: `ant auth login`, or `ANTHROPIC_API_KEY` in the
  shell. Start with tic-tac-toe, then Yule with four newcomers, at the default caps of 400
  model calls and 45 minutes, and measure the calls, tokens and time of one before setting
  the caps for good.
- **Leaving any game part way** (owner, 2026-12-14). A long hold, a prompt, a twist and a tap,
  owned by the engine so no game can be without it. Today a game leaves on a hold only where
  it has no other use for one, and the owner has had to turn the knob off and on to get out.
  Which game that was has not been found, but `tools/monkey` finds these with no way out by
  a hold, or a hold, a twist and a tap (2026-12-14): the horse race counting down and racing,
  Ravenous Raptors counting down and playing, and Yule in its briefing, lobby and stories. It
  changes how the existing games leave, and the monkey is its test.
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
  - It is not on the knob. Firmware 0.18.0 and the packs were built and not pushed, because
    another session's firmware, "0.17.0-link", was on the knob and being tried. The packs
    can't go without the firmware: their modules import `go_ahead`, which engine 0.7.0 lacks.
    Push with `tools/push firmware`, then each pack.
  - Nobody has played it. It was played in `tools/sim` with three phone pages in the horse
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
