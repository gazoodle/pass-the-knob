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
- **There is no settings screen.** The screen is turned by a double tap in the middle of the
  bench's test screen, and updates are allowed by a hold there. Both go when the engine replaces
  the bench, and need a home.
- **Pages are served from a fixed `web/` folder on the card**, until `storage/` says how a game
  pack is laid out.
- **The touch timings are untried guesses**: 40 pixels for a drag, 500 ms for a hold, 300 ms for
  a double tap (`engine/gestures.h`) and 80 ms of silence for a finger lifting (`os/main/board.cpp`).
- **The log at `/log` is kept in memory**, so it is lost at a restart, along with a crash's
  last lines. Only the reason for the restart is said. Keep it on the card if that isn't enough.
