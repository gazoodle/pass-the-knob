# Handover

Written on 2026-12-13, at the end of the session that built Knob OS and the navigator. Read
`CLAUDE.md` for the decisions and the commands. This file is what the next session needs to
know that those don't say.

## Where things stand

Knob OS 0.8.1 is on the knob, flashed over USB on 2026-12-13, and the knob is on the owner's
home network. It starts the engine, which runs the navigator: the welcome, the Wi-Fi code, the
instruction, the page's code, the settings code and the factory reset page.

Tried on the knob and working:

- Gestures and the knob, scored from the log on 0.4.0, 0.5.0 and 0.6.1.
- Updating by fetching the firmware, from 0.3.1 to 0.8.x, and flashing over USB.
- The phones' WebSocket, from a script on the Mac on 0.6.2 (connect, say, drop, leave).
- On 0.7.0 and later, on the home network: the navigator's two codes, the key on `/config`
  (requests without it are refused), the idle dimming, and the log saved before an update.
- The factory reset. The owner did one on 2026-12-12 and reported that it works. Which of the
  two ways (the page on the knob or `/config`) is not recorded.

Built and host-tested, but not seen on the knob by this session:

- The pages on the knob's own Wi-Fi, and the screen moving on when a phone joins.
- The factory reset page's steps and its cancelling.
- The turn and brightness controls on `/config`.
- The restart when the engine hangs. It has not been provoked.
- Long file names on the card. Nothing has put a `web/index.html` there yet.
- 0.8.1's one change: the home network's name is no longer shown or passed to the engine.

## Open faults

- **The log was not saved across the factory reset or the restart that joined the home network
  afterwards.** `/log` on 2026-12-13 still showed the log saved by the update from 0.7.0. Both
  of those restarts go through `restart_soon()` in `os/main/config.cpp`, on a task of its own
  with a smaller stack than the update's, and the update's save works. The cause has not been
  found: reproduce it over USB with the serial log before changing anything.
- **The battery reads 4.6 to 4.8 V**, which is too high for a cell. The knob may have been on
  USB power each time, or the divider in `os/main/battery.cpp` is wrong.

## For the owner to decide

- **`games/colossal-cave/` is untracked.** It is 23 MB of artwork and location writing made in
  another session. It was left out of the commits here, because this session can't name the
  model that made it for the commit's credit, and its README says the art run can be resumed.
- The prototype still holds `embed.mjs` and `docs/firmware-release.md` (`BACKLOG.md`).
- Nothing has been pushed.

## Next stage

Step 4 of the agreed order, and the table that the games need:

1. The table in the engine: seats, tokens, rejoining by name and nudges, host-tested. With it
   the engine passes phones and timers on to a game, which it does not yet (`engine/engine.h`).
   Every refresh of a phone's page is a new connection to the OS, and it is the table that
   knows the person.
2. The WebAssembly host (WAMR) in the engine, with `Console` in `engine/game.h` as the list of
   imports, so host tests run real game files.
3. Game packs on the card (`storage/`), the console's phone pages (`web/`), and a menu of games
   in the navigator.
4. The two target games: Would I Lie to Yule (`games/yule/`), then Colossal Cave.

## Working with the knob

- Flash over USB from `os/`: `idf.py -p /dev/cu.usbmodem<n> flash`. Confirm the chip first
  with `esptool.py -p <port> chip_id`: it must be an ESP32-S3.
- Nothing on a configured knob can be changed from the computer alone. `/config` needs the key
  from the settings code on the knob's screen, so someone has to scan it. With the knob on USB
  and nobody to scan, flash it.
- `curl http://pass-the-knob.local/log` reads its state and log while it is on the home network.
- Look at a screen before it goes on the knob: `tools/screens <folder>`.

## What made this session slow

The owner found it painful, and said so. Two causes to avoid:

- Stand-ins that had to be replaced: the test screen, the hold that gave permission, the upload
  page. Each cost a round of building, loading and trying. Build the designed thing first.
- Faults found on the knob that a check on the computer would have caught: the unregistered
  WebSocket, the full event queue, the settings page locking itself out. Test on the computer,
  render the screens, and run a page's script before asking the owner to try anything.
