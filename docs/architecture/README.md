# Inside the Knob

[Download the five-page illustrated tour](inside-the-knob.pdf) · [Game SDK](../game-sdk.md) · [Reversi brief for Codex or Claude](../../AI-GAME-DEVELOPMENT.md)

The little card under the display is the reason you can give someone a new game as a single file. The firmware already knows how to run it. The card holds the rules, pictures and optional pages for the rest of the table.

<img src="hardware.jpg" width="640" alt="Gary’s opened blue Knob. An orange ribbon connects the lifted circular LCD to the main board. The microSD card sits to the left.">

## On the workbench

Gary photographed this Waveshare ESP32-S3-Knob-Touch-LCD-1.8 with **no battery installed**. The view on the left shows the component side. On the right you can see the other side of the board and the separate base. The 512 MB marking belongs to this particular card. You can install a game over Wi-Fi without opening the case.

<img src="parts.jpg" width="640" alt="The component side with a 512 MB microSD card, then the back of the board above the detached base with its empty central battery bay and USB-C connector.">

The ESP32-S3 runs the console. A [second ESP32](../../os/esp32/) handles Bluetooth controllers and sends their input over a serial link. The dial, touch sensor and controllers all feed the same engine. A game can handle a controller explicitly or let it operate the dial.

## Follow a twist

<img src="layers.png" width="640" alt="A turn travels from the hardware through Knob OS and the game engine to the active game. The frame travels back to the LCD. The board contract separates hardware from the engine. The game SDK separates the engine from each pack.">

1. **Knob OS** implements the [board interface](../../engine/board.h) on [ESP-IDF](../../os/main/board.cpp). It delivers events on one engine task, handles the display and haptics, rotates touch with the screen, dims it when idle and provides timers, files and network services.
2. **The engine** runs the menu or a game. It owns navigation, the [table](../../engine/table/), handovers, clocks, scores and [drawing](../../engine/canvas.h). Its [WebAssembly host](../../engine/wasm_game.cpp) translates between portable C++ and the active game. The controller, SD and LCD drivers stay below this layer.
3. **The game** gets a signed number of steps in `turned`. In [First Turn](../../examples/firstturn/main.cpp), six clockwise steps take the digit from zero to six. The game changes one number and calls `redraw()`.
4. **Back to the glass.** After the callback the engine calls `draw()`. The game describes a complete frame through [knob.h](../../games/sdk/knob.h). The engine draws it and the board presents it. A tap checks the answer and schedules a wake for 850 ms later. The game can sit idle between events.

The [simulator](../../tools/sim.cpp) substitutes a [host board](../../engine/fake_board.h) for the electronics. It loads the same game.wasm in WAMR, the WebAssembly Micro Runtime. This lets us test the pack and controls before installing it. SD throughput, LCD transfer time and how a click feels still need a physical Knob.

## Who sees what?

<img src="table.png" width="640" alt="The dial shows a successful First Turn. In a connected game the engine sends separate views to the player, the marshal and a shared display.">

The Knob hosts its own **Pass the Knob** Wi-Fi network at [192.168.4.1](http://192.168.4.1/) or joins home Wi-Fi at [pass-the-knob.local](http://pass-the-knob.local/). The [web server](../../os/main/phones.cpp) serves the active page and the shared [React kit](../../web/kit/index.js). The browser uses [the table connection](../../web/table.js) over `/ws`. A seat token lets someone rejoin. A player can also be seated without a phone.

Imagine a quiz answer. A phone sends a choice, the game checks the seat and the phase, and only that player needs to see their selection. The TV can show how many have answered. The marshal can start the next round without seeing anyone’s answer. When no marshal is present, the engine can route a tap to the same go-ahead. The rules stay with the Knob.

The module has its own bounded memory and uses SDK calls to read its pack and replace its named saves. A slow callback can still delay everyone. A pack can also supply browser code, so install packs only from sources you trust.

## What changes when you update?

| Change | Where it lives | What to replace |
|---|---|---|
| Rules, menu picture, questions, companion page | `games/<id>.pack` | One game pack |
| Lobby, shared kit, ignition film and Steam Room assets | `console.pack` | Console pack |
| Emit Machine film | `assets/emit.pack` | Film pack |
| Game progress | `state/<id>/<name>` | Written by the game, separate from an update |
| Device drivers, engine or new native SDK call | Firmware | Compatible OS build |

A [pack](../../storage/README.md) is an indexed tar archive. The index comes first so the engine can find a file by offset. The [builder](../../tools/pack) compiles a C++17 reactor, packages optional web output, metadata, art and assets, and adds notices. The [fetcher](../../os/main/packs.cpp) stages a download on the card. The board puts it in place and the engine can reopen it. Replacing a running game can restart play.

<img src="pack.png" width="640" alt="Build firstturn.pack, inspect the archive, play in the simulator, fetch the pack from Settings and verify installation in the Knob log.">

**Try it yourself.** [Build First Turn](../game-sdk.md#first-turn), [install a single pack](../game-sdk.md#install-a-pack) or [start a new game with an AI assistant](../../AI-GAME-DEVELOPMENT.md).
