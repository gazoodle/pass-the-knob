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
- **`games/yule/main.cpp` is 417 lines**, past the 400 where a file gets a warning.

The games level, recorded on 2026-12-13.

- **`state/` is not built.** A game can't keep anything on the card yet. When the first one
  needs to (Colossal Cave's saved games, most likely), it goes in `state/` and the factory
  reset deletes that folder (`CLAUDE.md`).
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
