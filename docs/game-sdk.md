# Pass the Knob game SDK

[Architecture](architecture/README.md) · [Prompt for a new game](../AI-GAME-DEVELOPMENT.md) · [Install a pack](#install-a-pack) · [API declarations](../games/sdk/knob.h)

Write the rules in C++17. The engine calls the game when something happens. A game can run entirely on the dial, add a companion page for players, or send a separate view to a television. Each game ships as one file.

## First Turn

Use a development checkout at the repository root. On the Mac you need a C++17 compiler, CMake, Python 3, Node with npm compatible with the locked Vite workspace, and a host build of WASI SDK. [tools/wasm](../tools/wasm) defaults to `$HOME/esp/wasi-sdk-35.0-arm64-macos`. For another installation export `WASI_SDK` pointing at the directory containing `bin/clang++`. Install the JS workspace once with `npm ci` in a fresh checkout.

The simulator also builds the WebAssembly Micro Runtime (WAMR) from the managed components in `os/`. If missing, activate the project's ESP-IDF environment and run `(cd os && idf.py reconfigure)` to fetch them. This requires network access on first setup. Leave the device disconnected.

```sh
# In a scratch checkout. Copy once, then work on the copy.
test ! -e games/firstturn && cp -R examples/firstturn games/firstturn
tools/pack console
tools/pack firstturn
tar -tf build/packs/firstturn.pack
tools/sim
```

Open [the dial](http://localhost:8080/dial). Turn with the arrow keys to **Games**, click, select **First Turn** and tap to play. At zero tap once for “Try again”. Wait a second, turn six steps clockwise and tap for “Got it!”. The target changes after 850 ms. Hold for half a second to leave. Drag to swipe in games that use it. Use `PORT=8081 tools/sim` if needed and change the URL too.

Read [main.cpp](../examples/firstturn/main.cpp) beside [rules.h](../examples/firstturn/rules.h). The compile-time checks cover wraparound and a multi-step turn. During feedback, input is locked except for leaving. The game requests a single wake and uses no idle loop. It has no phone page. For a game that keeps phones connected, add the page below.

Rebuild with `tools/pack firstturn` in a second terminal. The simulator watches existing packs in `build/packs/`. Restart it after adding a new one. Keep experiments outside `games/` when finished. Release tooling can discover a directory containing a title there.

## What to ship

Choose a unique, stable id, e.g. `firstturn`. The filename stem allows 1–35 lowercase ASCII letters, digits, hyphens or underscores. Avoid `console`, `emit`, `sdk` and existing names. Use the same id for the folder, pack and phone page. Changing it disconnects existing saves.

| In games/&lt;id&gt;/ | Purpose |
|---|---|
| `main.cpp`, `title` | Required by [tools/pack](../tools/pack). Keep the title on one line. Include `"knob.h"`. No main function, exceptions or RTTI. |
| `description`, `players` | About 70 characters for the menu. Count **seats**. Use `0` for a shared dial even with two humans, `3` for exactly three seats or `3-12` for a range. Handle an override of the table-size warning. |
| `version` | Start with a valid build such as `2026.12.1-b1`. For a subsequent build run `tools/version bump firstturn` before packing. |
| `order`, `hidden` | Lower numbers appear first. Presence of hidden, even empty, hides a game on hardware while allowing it in the simulator. |
| `art.png` | Menu painting. The builder makes a 360 × 360 RGB565 background. The engine supplies a default. |
| `web/package.json` | Optional workspace. The builder copies its built dist and compresses text assets. A loose HTML file is skipped. |
| `prepare-pack` | Optional shell script invoked with the staging directory as $1. Replaces default compilation. Run `tools/wasm games/firstturn/main.cpp "$1/game.wasm"` and copy assets into the stage. Fail on errors. |

Inspect the [archive format](../storage/README.md). Expect the index first, then entries including title, game.wasm, notices and your assets. Keep the archive intact. A game uses only the imports in [knob.h](../games/sdk/knob.h). New imports require support on the destination engine. Check the engine version on About against the header comments, especially for newer clock and pause functions.

## Callbacks

Prefix each exported function with `KNOB_EXPORT(name)`. All parameters below are int. The return type is void unless shown. Only **start** and **draw** are required. Keep callbacks short. The engine serialises them and cannot process another move while yours is running.

| Callback | Job |
|---|---|
| `start()` | Initialise once per launch, including any players already seated. Publish the initial state and request a redraw. |
| `draw()` | Paint the whole screen from the current state. Only here do drawing calls work. Keep scoring, random choices and scheduling outside it. |
| `turned(detents)` | Clockwise is positive. Preserve magnitude and handle negative wrap. |
| `touched(gesture, downX, downY, upX, upY)` | Check `if (knob::left_on_hold(gesture)) return;` first. `is_tap(gesture)` accepts both tap and double_tap. Guard against committing twice. Other Gesture values include hold_drag, moving, north, east, south and west. The engine reserves long hold. |
| `woke()` | Advance timed work and request the next wake if necessary. |
| `int seated(seat)` | A new seat was appended. Return 0 to refuse or 1 to accept. |
| `said(seat, size)` | Read `message(size)` now. Copy the string view to keep it. Validate sender, phase, length, range and legality before applying a move. |
| `passed(seat)` | The recipient acknowledged the handover. Begin their turn. |
| `go()`, `int back()` | Advance after authorisation. Return 0 from back if undo is unfair or unavailable, 1 on success. |
| `int pad(seat, buttons, hat, lx, ly, rx, ry, lt, rt)` | Return 1 if consumed, 0 for dial fallback. A/B bits 1/2, hat 0 neutral or 1–8 clockwise from up, sticks −128…127, triggers 0…255. Disconnect sends zeros. |

## Drawing and timing

All calls here are in namespace `knob`. The canvas is 360 × 360, origin top left, centre (180,180). Keep essential pixels inside the circle. A centred square of side 240 leaves a little corner clearance. For an 8 × 8 board that means 30 px per cell. At y, the available half-width is approximately sqrt(180² − (y − 180)²). Check the top and bottom of a label.

* Use `rgb(r,g,b)`, `white`, `black`, `fill(colour)`, `rect(left,top,width,height,colour)`, `disc(x,y,radius,colour)` and `ring(lit,dots,on,off)`. Blit contiguous rows with `pixels(left,top,width,height,data)` from uint16_t RGB565, low byte first. Prepare smooth edges offline or composite coverage into pixels against the actual background.
* `text(Font::body, words, centreX, baselineY, colour)` centres horizontally. Measure with `text_width(font,words)`, `font_ascent(font)` and `font_line(font)`. Use `fit(font,words,width)` or `largest({Font::title, Font::body},words,width)`. Try poster for one digit, small for guidance.
* `redraw()` requests a draw after this event. A persistent `Shown shown;` followed by `shown(phase, selection, revision)` suppresses duplicates if those integers capture every visual change. Use `click(Click::tick)` or `click(Click::tap)` for tactile feedback, `log(words)` for diagnostics and `quit()` to leave.
* `now()` returns 64-bit milliseconds since boot. `wake_at(now()+40)` schedules one wake. A second request replaces the first. Schedule the earliest pending deadline, service all due work in woke and cancel with `wake_at(-1)`. Calculate animation progress from elapsed time. Drop missed frames and land on the final pose. Use `knob::random()` for a fresh unsigned 32-bit value.
* `countdown(begin,end)` synchronises displays, with `countdown(0,0)` to clear. Use `get_ready(begin,end)` up to five seconds before an unexpected timed start. Hide clues and reject early moves until begin. Schedule the actual rules deadline separately. The engine provides countdown clicks unless disabled with `clock_felt(false)`. A phone reconnecting later needs a live clock, so omit ticking seconds from cached JSON.
* `film(name, ms)` plays a film from the game's own pack, from engine 2026.12.7. Inside draw() the frame for `ms` into the film becomes the whole screen, so draw nothing over it you want kept under it. It returns the film's length in milliseconds, or 0 if the pack has none the Knob can play, and outside draw() it only returns that. The game keeps the time: note `now()` at the start, `wake_at(now()+40)` and `redraw()` until the length has passed, then draw the next screen. A film is 24 frames a second and 30 seconds at most. Make one from any video with `tools/countdown <video> <file>` and copy it into the pack from `prepare-pack`. A game that imports `film` doesn't load on an older engine. [Christmas Cracker](../games/cracker/main.cpp) plays seven.

### Optimising on the Knob

Measure the same sequence before and after on hardware. Separate SD reads, computation, drawing and presentation where instrumentation permits. Record active and idle frame counts, slow frames, input response, peak memory and pack size. A simulator timing or a movie's frame rate cannot establish the speed of a game.

Start by eliminating unchanged work. Precompute artwork at display size, batch reads and blits, reuse buffers, and avoid a host call per pixel. One full frame costs 259,200 bytes. The board shares 8 MB of PSRAM across subsystems. [The runtime](../engine/wasm_game.cpp) caps linear memory at 64 pages of 64 KiB (4 MiB) and configures a 32 KiB execution stack. Allocation can fail sooner. Keep large buffers off the stack and search depth bounded. Check responsiveness with Wi-Fi active before accepting a speed improvement.

## Around the table

Use `seats()` or `table()` at launch. Seats are zero-based and stable during play. Read `seat_name(i)`, `seat_age(i)` (0 unknown) and `seat_present(i)` (live page). Someone without a phone can have a seat. Offer a way forward without waiting for a missing page. The physical holder has `holder_name()` and the special score id `holder`.

* Use `pass(i, "Your turn")` for an actual handover to a seated player. The engine covers the dial until acknowledgement, allowing a hold. Cancel with `pass(-1)`. Use `nudge(i)` if needed. A game with no names uses `pass(on)`, from engine 2026.12.7: the dial says "Pass the knob to the next player", whoever is next holds the glass, and the game is told `passed(on)`. An older engine takes `pass(on)` for a cancel.
* `marshal()` returns the current seat or −1. `marshalled()` also checks presence. At a shared transition set `go_ahead("Next round", true, true)`. The first flag asks everyone to be ready, with a nudge and override. The second offers Back. The marshal acts on their phone. In their absence the engine converts a tap to go(). Clear with `go_ahead("")`. Recheck authority for every privileged action. Never expose hidden answers to the marshal.
* `pause()` requests a break. Check `paused()` between rounds and offer `go_ahead("Carry on", true)`. Use `Before<Rules>` to keep a snapshot before go, restore on a fair back and forget after revealing or scoring.
* Report every entrant each time with `score(seat,points)`, `score_pair(a,b,points)` or `score(name,points)` for a fictional entrant. Publish with `scored()`. For the final list use `finished()` once instead to award medals. Draw `leaderboard(top,bottom,colour,leaderColour)` in draw.

### A companion page

Adapt the tracked files in [tictactoe/web](../games/tictactoe/web). Change the workspace name, page title, component and game id. Keep the Vite setup and Page wrapper. After adding a workspace run `npm install --package-lock-only`, review the lockfile and run `npm ci` at the root. [The kit](../web/kit/index.js) and React come from console.pack at /kit/. Check [the visual conventions](look-and-feel.md).

```jsx
import { Page, useTable } from 'kit';

function MyGame() {
  const [state, act] = useTable('mygame');
  return <Page state={state} act={act} title="My game">
    {state && <button onClick={() => act.say('pick 3')}>Pick 3</button>}
  </Page>;
}
```

The [connection](../web/table.js) supplies null initially. The action reaches said as “pick 3”. Treat it as a request. Reject invalid moves in the module. Publish a complete replacement view after each change, e.g. `tell(seat, Json().open('{').key("pick").value(3).close('}').text)`. The engine suppresses identical updates. Use `tell_everyone(json)` only for public information. For tell, −1 means unseated phones and −2 means big screens, which otherwise inherit −1. Keep private choices out of both. These meanings differ from the scoring ids.

Open [the phone page](http://localhost:8080/) in separate browser profiles to test separate seats. Check an absent marshal, reconnect, an unseated viewer and a big screen. For layout checks `useTable(id,mocks)` supports `?mock=name` without a live connection.

## Files and tests

`read(name,offset,buffer,room)` accesses your pack. `load` takes the same arguments for your saves. Check the byte count, including short reads and −1 on failure. `save(name,data)` replaces the whole file under state/&lt;id&gt;/ and returns false on failure. Empty data deletes it. Use 1–40 ASCII letters, digits, underscores or hyphens. Version and validate stored data, handle missing, newer or corrupt files safely, and save at checkpoints. A factory reset clears saves.

Keep rules in a plain header. For a new game with a standalone rules_test.cpp, run the test explicitly, e.g.

```sh
c++ -std=c++17 -Wall -Wextra -Werror games/reversi/rules_test.cpp -o build/reversi-test
build/reversi-test
tools/pack reversi
tar -tf build/packs/reversi.pack
tools/test
```

[tools/test](../tools/test) enumerates tests. A green suite alone says nothing about a new unlisted game. Check launch, rapid input, timeouts, last move, replay, hold during animation and re-entry in the compiled simulator pack. Test the actual hardware separately.

## Install a pack

This is for an already configured Pass the Knob. [Converting a stock device](../README.md#ive-bought-a-knob-now-what) is still being trialled. A game update needs no firmware build or release. Exit play first because replacing a running game can restart it. Keep the previous pack under its original name in a separate folder.

1. **Make the file reachable from the Knob.** Use a trusted direct HTTPS URL ending in the correct filename, without a sign-in page. On a trusted home LAN where the computer has a numeric 10.x.x.x address, you can instead serve only the pack. Replace the sample address with the computer’s actual LAN address and the id with your game. On a Mac check Wi-Fi details in System Settings.

   ```sh
   game=firstturn
   host=10.0.0.23
   folder=$(mktemp -d) &&
     cp "build/packs/$game.pack" "$folder/" &&
     python3 -m http.server 8765 --bind "$host" --directory "$folder"
   ```

   Leave the terminal running. This example gives `http://10.0.0.23:8765/firstturn.pack`. For Reversi use `game=reversi` and end the address with `/reversi.pack`. Release firmware permits plain HTTP only on numeric 10.x addresses. For 192.168.x or 172.16.x use HTTPS. Localhost points back to the Knob. Anyone who can reach the server can download the file.
2. **Fetch.** Put the Knob and phone on the home network. Scan the Knob’s Settings code. Keep that private URL on the phone. If the skin lacks the controls, append `&plain` to the existing `/config?k=…` URL, preserving the key. Paste the file URL into **Pack address** and choose **Fetch this pack**.
3. **Confirm.** A “Fetched” response only confirms transfer. Open `/log` on the same Knob host, e.g. [the home log](http://pass-the-knob.local/log), and look for `games/firstturn.pack is in place`. Stop the temporary server with Ctrl-C. Open **Games → First Turn**, tap to play and hold to return.
4. **Recover.** For no request, check Wi-Fi reachability, firewall, URL scheme and address. For a missing menu item check the log, free card space, filename, title and hidden flag. For a launch failure check module imports against the installed engine. To revert an update, fetch the retained pack under the same filename. Saves are separate and may need backward compatibility.

Only a development build with `CONFIG_KNOB_DEV` allows [tools/push](../tools/push) to serve and request the pack without the key. After building, run `tools/push firstturn` on the same network and perform the same log and play checks. Never put a Settings key in a report.
