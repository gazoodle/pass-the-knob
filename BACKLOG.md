# Backlog

Unfinished parts of the move from the prototype, recorded on 2026-12-12.

- **The Yule phone page still holds the console's pages.** Joining, the lobby, the meter and the
  nudges in `games/yule/web/` belong in `web/`. Split them when the engine's table is built.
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
- **Pages are served from a fixed `web/` folder on the card**, until `storage/` says how a game
  pack is laid out.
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
- **A phone that reaches the knob's page is not shown on the knob.** The engine does not pass
  phones, touches or timers on to a game until the table is built (`engine/engine.h`).
- **The knob's own page is built into the firmware** (`os/main/phones.cpp`), where it stands in
  for the console's pages in `web/`.
- **Updating a knob that has been reset means typing the firmware's address again** on a
  phone, because a reset forgets it and there is no release address yet.
