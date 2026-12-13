# Colossal Cave on the knob

This is Codex's plan as it stood before the third round of the dial on 2026-12-13, and it is not kept up. The dial, saving and the build have changed since: see the top of [main.cpp](main.cpp), [journal.h](journal.h) and the repository's `CLAUDE.md` and `HANDOVER.md`. What it says of the artwork still to be placed, and of a display presence query, still stands.

Review draft updated on 2026-12-13 after Claude's review. The current build is a playable simulator slice. The dial design and any authored placements in the slice are provisional.

The slice pack is 54,690,816 bytes (52.2 MiB). Its opening movement, pickup, lamp, quit confirmation and 350-point score output matched the pinned native runtime after normalising whitespace. In `tools/sim` the pack passed opening movement, lamp pickup and drop, the grate on both sides, the cage and rod views, darkness and relighting, and late and reconnected display snapshots. The simulator served the scene and transparent sprite files with the expected MIME type. The browser access host was unavailable for visual review of that page. The physical knob's documented local address did not resolve during this check, so fetch and on-device measurements remain open.

## Review the dial first

Use the 360-pixel round dial as several views. The **room view** shows the painting and a small command strip. The **reading view** devotes the display to scrolling text. The **chooser** uses rotary selection and tap for directions, verbs, visible or carried nouns, and replies to prompts. A rotary keyboard keeps the full parser vocabulary reachable. The **inventory view** shows carried items and their current sprite state. With a big screen present, use the freed space on the dial for text and input.

Review the room, reading, chooser, confirmation and inventory screens from `tools/screens` at actual size before final placement. The preview uses the playable slice so reviewers can assess the circular safe area, typography, commands, and room art with the real renderer. The question for review is whether to keep the separate reading view or put more description on the default dial screen. Add a concise on-screen hint for the selected controls.

For the final art pass, put portable objects in a fixed pickup shelf, with a scrollable list for crowded rooms, plus a separate inventory. Dropped objects can be present in any room. Author placements only for fixed room features and encounters, including snake, dragon, troll, bear, plant, dwarves and window figure. Add occlusion masks where review shows a layering error. Check foreground contrast, sprite scale and round-screen clipping after the screen design is agreed.

## Runtime and art

The [handoff](README.md) and [manifest](art/manifest.json) at `99c941e` contain 128 playable locations, 11 player-facing transitions, one internal entry, 119 unique paintings and 50 sprite states. Use the existing BSD Games 2.17 350-point C runtime. Open Adventure, named in the older design notes, uses the 430-point edition. Record the 350-point SD-card design in the design notes after the decision is confirmed. Keep the source pins and notices with the runtime and in the pack. [Runtime notice](runtime/NOTICE) · [Open Adventure upstream](https://www.catb.org/~esr/open-adventure/) · [Debian's Adventure manual](https://manpages.debian.org/testing/open-adventure/advent.6.en.html)

The slice applies Binaryen Asyncify to suspend the terminal input path and resume the original parser and rule loop. The port adapts I/O and the Unix save interface. It keeps the source and data in the game directory so the adaptation can be compared with the pinned native source. Verify command output and score against a native build across the opening, a mid-command confirmation and a later-game branch. The multi-file C/C++ build uses the game-specific `prepare-pack` hook in `tools/pack`. Other games continue through the single-file `tools/wasm` path.

Derive the art index and both sets of images from the manifest and original masters. Use location and state for the grate (8 and 9), crystal bridge (17 and 27), iron door (94), and wooden bridge (117 and 122). Use the departure bank for transition 21, the manifest overlays at 32 and 89, and the resolved outcome for internal entry 31. Give visible transitions a way to be acknowledged, preserve darkness rules on both displays, and check carrying, dropping, creature motion and sprite variants. Room paintings that already contain a feature take precedence over duplicating it as an overlay.

## Pack and firmware

### Shared small fonts

Engine 0.2.2 exposes the new fonts through the existing SDK calls and preserves the older font IDs. Cave uses 14 px for full descriptions, 16 px for previews, 20 px for action labels and 12 px for hints. The dial measures and wraps using the selected font's metrics, including when an older engine falls back to 20 px. The font specimen page shows these styles alongside the trial sizes. Check the text over bright and dark art on the physical knob.

### Pack and platform work

Produce one plain ustar archive at `build/packs/colossal-cave.pack`. Include `game.wasm`, `title`, `description`, `players=0`, the menu picture, `web/`, dial assets and the runtime notice. Dial backgrounds are already stored as one file with fixed 259,200-byte RGB565 records. The 119 records alone total 29.4 MiB. Dither them during conversion. Compose one 259 KB frame in WASM when the view changes and issue one pixel draw per redraw. Keep pack read chunks bounded because the host allocates its own read buffer. Serve smaller compressed images to the browser. Record the actual pack size and measure fetch, pack indexing, first frame and room redraw on the knob. [Pack format](../../storage/README.md) · [SDK](../sdk/knob.h) · [WASM host](../../engine/wasm_game.cpp)

The main game web handler already looks assets up in the index cached by `serve()`. The separate function that reopens a pack per request is used for settings skins. Game discovery and game-menu artwork still open archives through the engine. Measure those paths with the Cave pack before changing the shared engine. [Game web handler](../../os/main/phones.cpp#L186) · [Settings skin helper](../../os/main/phones.cpp#L291) · [Game discovery](../../engine/engine.h#L254)

Use the table's existing big-screen mode and publish the shared view through `tell(-1, …)`. The table sends its latest state to a late or reconnecting display. The browser uses a local load counter to discard obsolete image loads and clears the art immediately when the view goes dark. Phones with existing seats can show the same read-only view if Cave starts at an occupied table.

For the first pack intended for play on the physical knob, recommend **persistent saves and big-screen presence in one firmware release**. The first simulator slice already works with the current SDK, and can also serve as the early on-device performance trial when an idle knob is available. Agree these two SDK additions with the owner before changing firmware:

- Add game-scoped save reads and writes under `state/`, including recovery to the last complete write after an interruption. Start by testing a versioned command journal with its random seed and replay without drawing. Record commands and replies that advance the game, and check resume time on the device. Use explicit checkpoints if replay fails the measured budget. Test save, exit and resume, power loss during a write and an incompatible save. Never serialize pointers or depend on a raw suspended WASM stack.
- Add a display presence query and a first-connect/last-disconnect event. Start with both views driven by the same game state, then give text and commands priority on the dial when a display is connected. Test two displays, reconnection and going back to knob-only play. Bump the firmware and SDK version for the agreed contract together.

## Verification order

1. Build the simulator slice and capture the dial views through `tools/screens`. Exercise opening movement, the lamp being taken, lit and dropped, the grate closed and open from both sides, darkness, and a late or reconnected big screen. Check that the pack's media responses load in the browser.
2. Run the current firmware's first interactive trial as described in [HANDOVER.md](../../HANDOVER.md) and try the Cave slice on the knob before completing the art pass. Record SD load times and memory headroom, WAMR and blending time, UI latency, real screen colour and alpha, and simultaneous TV loading. Use the same SD pack from the simulator.
3. Finish the reviewed dial and artwork, then verify both banks of the fissure, iron door and chasm states, snake and plant transitions, actors and representative inventory variants. Use native comparison and controlled late-game scenarios alongside the simulator play-through.
4. Verify the first hardware release, including the firmware version, the fetch of the full pack over Wi-Fi, save across exit and power cycles, and presence-driven layout changes. Report simulator and hardware results separately and list checks left open if the knob is unavailable.
