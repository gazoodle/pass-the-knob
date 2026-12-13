# Colossal Cave artwork handover

This is the artwork catalogue for the Crowther & Woods 350-point edition. It covers 128 playable locations, 11 player-facing transitions, seven matched alternate room views, and 50 inventory and overlay states. The original location and inventory object IDs are preserved.

## Build the playable prototype

Use the repository's WASI SDK and Node.js. The asset build also needs Pillow, and uses `/usr/bin/python3`, which has it on a Mac. Set `CAVE_PYTHON` to use another Python. Run these commands from the repository root.

```sh
tools/pack console
tools/pack colossal-cave
tools/sim
```

The pack builder installs the pinned Binaryen dependency for the game on its first run. The output is `build/packs/colossal-cave.pack`. In the simulator, open `/dial` for the knob and `/?big-screen` in a separate browser context for a seatless display. Tap **Start exploring**, then tap **Enter the well house** or turn to choose another way. Drag across the dial to swipe between the Move and Interact lists. The top of [main.cpp](main.cpp) says how the rest of the dial is worked. Every command is kept, so leaving and starting again offers **Continue**. See the [implementation and review plan](IMPLEMENTATION-PLAN.md) and [runtime notice](runtime/NOTICE) for the upstream source and remaining integration decisions.

## Find and review the artwork

| File or directory | Contents |
| --- | --- |
| [Location gallery](index.html) | Browse by location ID. Use **Matched images** for alternate room views or **Transitions and internal entries** for transitions. |
| [Inventory and overlay gallery](assets.html) | Browse the inventory and overlay states. Each thumbnail links to its transparent PNG master. |
| [Asset manifest](art/manifest.json) | Maps location IDs and scene states to paintings, and inventory object IDs and overlay groups to sprite states. Paths are relative to this directory. |
| [Scene masters](art/masters/) and [scene previews](art/knob/) | 119 full-resolution PNGs and their 360 × 360 JPEG review copies. |
| [Sprite masters](art/sprites/masters/) and [sprite previews](art/sprites/review/) | 50 full-resolution transparent PNGs and their 192 × 192 transparent review copies. |
| [Transition prompts](art/transition-prompts.md), [early inventory prompts](art/inventory-early-prompts.md), [later inventory prompts](art/inventory-late-prompts.md), and [overlay prompts](art/overlay-prompts.md) | Generation notes and references. Individual room prompt notes are also in [art/](art/). |

Open either gallery directly in a browser, or run this from the repository root and visit [the local gallery](http://127.0.0.1:8765/).

```sh
python3 -m http.server 8765 --bind 127.0.0.1 --directory games/colossal-cave
```

For LAN review, use the same checkout directory as the server root and bind to the intended LAN address. The previous LAN preview served a temporary copy that could get out of date when this checkout changed.

## Read the manifest

- Look up the original number in `locations`. Each frame has a state and a key in `scenes`, where the master and preview paths are listed. Shared maze rooms and dead ends resolve to the same painting.
- The matched frames cover the grate from above and below (8 and 9), the crystal bridge from both fissure banks (17 and 27), the iron door (94), and the wooden bridge from both chasm sides (117 and 122).
- Transition 21 has views from both banks. Transitions 32 and 89 reuse room paintings with the snake or seedling layered over them. Internal entry 31 points to the three plant-climb outcomes and has no frame of its own.
- Look up pickups by original object ID in `inventory`, and scenery or creatures by group in `overlays`. Each state has its own ID and asset paths. Frame overlay references use those state IDs. The state IDs describe the art and can be mapped to the game’s state variables.

## Start knob integration

1. Use the manifest to select the background for the current location and game state. Keep the full-resolution masters as source art and derive the pack’s display-size assets from them.
2. Check [the pack format](../../storage/README.md), [the game SDK](../sdk/knob.h), and [the pixel drawing API](../../engine/canvas.h). The existing pack `art` entry is the menu picture. The game can read its own files with `knob::read()` and draw RGB565 pixels. Evaluate offline conversion with [tools/art](../../tools/art) for the backgrounds before choosing a runtime format for transparent sprites.
3. Author sprite anchors, scale, depth order, and occlusion per viewpoint. Keep lighting and darkness in the display logic. The two layered gallery previews are visual references for placement. Check memory and rendering in [tools/sim](../../tools/sim), then on the knob.
