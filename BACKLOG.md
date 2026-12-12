# Backlog

Unfinished parts of the move from the prototype, recorded on 2026-12-12.

- **The Yule phone page still holds the console's pages.** Joining, the lobby, the meter and the
  nudges in `games/yule/web/` belong in `web/`. Split them when the engine's table is built.
- **The Yule page is not embedded in any firmware.** The prototype's `embed.mjs` folded it into a
  header for ESPHome and was left behind. Pages are to be served from the SD card.
- **The access point's settings are still only in the prototype** (`firmware/yule.yaml`,
  `firmware/yule.h`): ten phones, sixteen sockets, and forgetting any saved Wi-Fi at boot. The
  rest of the board knowledge moved into `os/` on 2026-12-12. Write these in when `os/` gets Wi-Fi.
- **The prototype's `docs/firmware-release.md`** was not brought over. It was not on the list the
  owner cleared.
- **The prototype was retired on 2026-12-12 but is still read.** Its files are read-only and its
  agent files point here. It can be archived once the three items above that still live only
  there (the access point's settings, `embed.mjs` if wanted, `docs/firmware-release.md`) are moved or
  dropped.
