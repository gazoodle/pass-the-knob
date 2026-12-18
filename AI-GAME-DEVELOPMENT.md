# Make a game for Pass the Knob

Give Codex or Claude a checkout of this repository and the prompt below. It needs no earlier conversation. For another game, replace the design and rules tests, keeping the delivery checklist.

**Start here** · [Illustrated architecture](docs/architecture/README.md) · [SDK handbook and installation](docs/game-sdk.md) · [Working starter](examples/firstturn/main.cpp) · [Public C++ API](games/sdk/knob.h)

A game is a C++17 WebAssembly module in a single SD card pack. The engine owns the table, navigation and hardware access. A phone page is optional. The smallest useful experiment is [First Turn](docs/game-sdk.md#first-turn), which builds and plays without any changes to the firmware. Use a clean branch for the experiment.

## Paste into a fresh session

```text
Build an original, polished implementation of Reversi for Pass the Knob in this checkout.
Read AI-GAME-DEVELOPMENT.md, docs/game-sdk.md and games/sdk/knob.h first. Follow
the repository instructions. Work through implementation, testing and packaging.
Stop before publishing, installing, flashing or changing a connected device.

Create games/reversi/ with title, description, players (0), version and main.cpp.
Use the public game SDK only. See examples/firstturn for the module pattern and
games/tictactoe/web for a minimal companion page that retains the marshal controls.
Give the page its own package name and useTable('reversi'). Keep play entirely on
the dial, even with no network or seated players. Support two people sharing it,
plus one human against the Knob on Easy, Medium or Hard. Keep the rules independent
of rendering. Never add a private host call, firmware patch or engine shortcut.
If a needed capability is missing, describe the gap and use the closest public option.

Design for the round 360px display. Draw a beautiful, readable 8x8 board with all
corners visible. Use distinct discs, a selection outline, optional legal hints,
side to move, counts and a clear last move. Use original artwork. Turn to cycle
legal squares in stable order, tap to commit, hold to leave even during animation.
Show whose turn it is before handing over. Animate disc flips with time-based frames.
Make passing, the final result, a draw and a rematch unambiguous. Explain the
controls on the device. Show me simulator images of the opening and a midgame.

Start with the four central discs, dark to move. A legal placement brackets at
least one continuous opposing line with a friendly disc. Flip every bracketed
line in all eight directions. Pass only when forced. End when neither side can
move, including with empty squares. Most discs wins. Make Easy choose a random
legal move, Medium consider corners and opponent mobility, Hard look ahead with
a bounded search. Split expensive work across wakes and keep input responsive.

Run native C++ rules tests with reproducible fixtures for the four opening moves,
edge wrap, occupied squares, gaps, multi-axis flips, forced pass, early end, tie,
win, rematch and legal AI choices at each level. Give the exact command. Build
tools/pack reversi, inspect the archive and play the actual pack in tools/sim.
Check both modes, rapid twists, double taps, hold, re-entry and a phone reconnect.
Run tools/test where available. Report failures, blockers and untested cases honestly.

Return the changed paths, design decisions, test evidence, build/packs/reversi.pack
and its size. Give the owner exact install steps from docs/game-sdk.md using this
pack's name, including how to host it, fetch it in Settings, check the log, launch
and revert. Distinguish release and development Knobs. Never invent a working URL,
ask for a Settings key in chat or imply a hardware test happened in the simulator.
```

## How to judge the experiment

Hand the pack and the instructions to someone with a configured Knob. Can they install just that game, play the first turn unaided, and get back to Games? Record each place they needed help. Missing documentation belongs here or in the handbook. An actual SDK limitation deserves a small reproducible example and the affected engine version.
