# Backlog

Unfinished parts of the move from the prototype, recorded on 2026-12-12.

- **The Yule page is not embedded in any firmware.** The prototype's `embed.mjs` folded it into a
  header for ESPHome and was left behind. Pages are to be served from the SD card.
- **The prototype's `docs/firmware-release.md`** was not brought over. It was not on the list the
  owner cleared.
- **The prototype was retired on 2026-12-12 but is still read.** Its files are read-only and its
  agent files point here. It can be archived once the two items above that still live only
  there (`embed.mjs` if wanted, `docs/firmware-release.md`) are moved or
  dropped.

Knob OS, recorded on 2026-12-12.

- **Firmware may be fetched over plain HTTP**, which suits a throw-away server on the bench. A
  release should be fetched over HTTPS only, and the Wi-Fi password is typed over the knob's
  open Wi-Fi. Decide both before the knob leaves the house.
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
- **`games/yule/main.cpp` is 417 lines**, past the 400 where a file gets a warning.

The games level, recorded on 2026-12-13.

- **`state/` is not built.** A game can't keep anything on the card yet. When the first one
  needs to (Colossal Cave's saved games, most likely), it goes in `state/` and the factory
  reset deletes that folder (`CLAUDE.md`).
- **A game with no page of its own strands the phones.** The knob then serves its built-in
  page, which doesn't use `table.js`, so the phones don't come back to the console's page when
  the game ends. Tic-tac-toe has a page for that reason. Serve the console's page instead.
- **A picture is read from the card each time its page is reached**, 259 KB, and nobody has
  timed that on the knob. If a twist through the games drags, draw the words first or keep
  more than one picture.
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
- **Sound through a Bluetooth speaker** (owner, 2026-12-13): the second chip is the only one
  with classic Bluetooth. A big screen can already make a game's sounds from its page, so
  this is for a table with no big screen.
- **No settings skin exists.** The firmware serves one from `web/config/` in the console's pack
  if it is there, and nothing has been written for it or tried on the knob.
