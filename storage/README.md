# What is on the knob's card

The card holds the games and the pages the phones load. Nothing on it is firmware: the OS and
the engine are, and they run with a blank card.

    console.pack        the console's own pages, shown while no game is running
    games/<name>.pack   one game

## A pack

A pack is everything one game needs, in one file, so that a game is fetched, replaced and
removed as one thing. It is a tar archive in the plain "ustar" form, which keeps each file's
bytes as they are. The knob reads a file from where it lies in the pack and never unpacks it
(`engine/pack.h`).

    title          one line: what the knob's menu calls the game
    game.wasm      the game, a WebAssembly module (`games/sdk/knob.h`)
    web/           the game's page for the phones, with `index.html` at its top
    anything else  the game's own files, which it reads with `knob::read()`

A file in `web/` may be kept compressed, with `.gz` added to its name. The knob sends it as it
is and tells the phone it is compressed, so text is sent at about a third of its size.

`console.pack` has only `web/`. A pack in `games/` with no `title` or no `game.wasm` is not
offered on the knob, and the knob's log says so.

The engine's name for a game is its pack's file name without `.pack`. The phones' page says the
same name when it connects (`web/table.js`), which is how a phone showing another game's page
knows to load the right one.

## Making one and getting it onto the knob

`tools/pack <name>` makes `build/packs/<name>.pack` from `games/<name>/`, or from `web/` for
`console`.

The knob fetches a pack from an address, as it fetches its firmware: the settings page has the
address and a button. `tools/push <name>` does both ends from this computer for a knob on the
home network. It serves the pack and asks the knob to fetch it. A pack that arrives for the
game that is running starts that game again, with the table as it was.

`tools/sim` runs the packs in `build/packs/` on this computer, with the knob's screen and the
phones' pages in a browser.
