# What is on the knob's card

The card holds the games and the pages the phones load. Nothing on it is firmware: the OS and
the engine are, and they run with a blank card.

    console.pack        the console's own pages, shown while no game is running
    games/<name>.pack   one game
    assets/emit.pack    the film a hold on "Knob OS" on the About page plays: `emit.bin` and
                        its `version`, a release's part `emit`. A pack of its own so that a
                        knob fetches its 86 MB only when it changes (`tools/film`)
    welcome/words       the words on the knob's first page, if it was given its own: up to
                        100 characters, on one line
    welcome/art         the picture behind them, as a pack's `art` below. Empty for none
    welcome/bare        not empty if the knob's own words are left off the first page
    dev/<name>          pictures for whoever is developing the knob, each a whole screen as
                        an `art` is, shown on the knob's dev page. Empty for one taken away
    state/<game>/<name> what a game keeps from one time it is played to the next, such as
                        Colossal Cave's `journal`
    state/console/accepted  there once the knob's first instructions have been accepted
    tmp/table             who is at the table: a line for whoever holds the knob, then one a seat
                        (`engine/seats.h`), so a knob that restarts has the same table
    tmp/faces/<name>.jpg  this evening's selfies, each a small JPEG named by a hash of what is
                        in it (`engine/faces.h`), served to the pages at `/face/<name>.jpg`
    tmp/faces/big-<name>.jpg  the same picture larger, for a big screen's lobby, where the
                        phone sent one
    last-run.log          the knob's log as it was when the knob last restarted itself, which
                        `/log` shows under the log of this run
    battery.log           a line for each minute the knob has spent on its battery, eight hours
                        of them, each written in its own place as it is made, so that they
                        are there after a switch-off (`engine/drain.h`). `/log` shows them

The welcome is set on the settings page, which makes the picture from a photo on the phone. A
factory reset keeps it, as it keeps the games. A file that is arriving is written beside its
place first, with `.arriving` added to its name, and then takes its place.

A game writes what it keeps with `knob::save()` (`games/sdk/knob.h`). The new file is written
whole beside the old one, with `.new` added to its name, and then takes its place, so a knob
that goes off part-way still has one of the two. A factory reset deletes `state/` and `tmp/`, and nothing
else on the card: they are what the knob has learnt, not what it was given. `tmp/` is this
evening's table. The engine empties `tmp/faces/` when the table empties, and when the knob starts with nobody at it.

## A pack

A pack is everything one game needs, in one file, so that a game is fetched, replaced and
removed as one thing. It is a tar archive in the plain "ustar" form, which keeps each file's
bytes as they are. The knob reads a file from where it lies in the pack and never unpacks it
(`engine/pack.h`). Its first file is an `index` of where the others lie, which `tools/pack` adds,
so the knob doesn't read every file's header to find one. A pack without it still works.

    title          one line: what the knob's menu calls the game
    description    a sentence for the game's page on the knob: about 70 characters fit
    players        who it is for: the fewest and most seats at the table, as `3-12`, or one
                   number for both. A game played on the knob alone says `0`, and suits
                   any table
    hidden         there if the game is not to be offered: the knob leaves it out of its games
                   and `tools/sim` shows it all the same. What it says is for whoever reads it
    order          a number: the game's place among the games, lowest first. A game with none
                   comes after those that have one, and games of the same number go by the
                   names of their packs. The games here are spaced by ten
    version        one line: the pack's version, such as `2026.12.1`, or `2026.12.1-b4` for
                   a build on the way to a release. It is the game's `version` file, which
                   `tools/version` changes. The knob reads it to tell whether a release
                   has a newer one (`engine/release.h`)
    art            the picture behind the game's page: the whole screen, 360 by 360, two bytes
                   a pixel of RGB565, low byte first. `tools/art` makes one from a painting
    game.wasm      the game, a WebAssembly module (`games/sdk/knob.h`)
    web/           the game's page for the phones, with `index.html` at its top
    anything else  the game's own files, which it reads with `knob::read()`

A file in `web/` may be kept compressed, with `.gz` added to its name. The knob sends it as it
is and tells the phone it is compressed, so text is sent at about a third of its size.

Only `title` and `game.wasm` must be there. A game with no `players` is for any table. If the
table is not the size a game says, the knob objects before it starts, and plays it all the
same if asked again. A game with no `art` is given a picture the engine paints from its name.

`console.pack` may have `ready.bin`, the film the knob shows for a Get Ready in place of the
fuse it draws itself: 24 frames a second for the 5 seconds before a game's time begins, and
half a second more for "Go" if the film has it. `tools/countdown <video>` makes it from a
video as `web/ready.bin`, and `tools/pack console` puts it in the pack. `engine/film.h` says
what the file is and plays it.

A game's pack may hold films of its own in the same form, which the game plays with
`knob::film()` (`games/sdk/knob.h`), 30 seconds each at most: `tools/countdown <video> <file>`
makes one. Christmas Cracker's seven are `fish-<move>.bin` in `games/cracker/`.

`console.pack` has `web/` and a `version`, and may have an `art` for the knob's page that opens the games. Its
`web/kit/` is React and the kit, which the knob serves at `/kit/` to every game's page
(`docs/look-and-feel.md`). It
may also have a skin for the settings page in `web/config/`, with `index.html` at its top,
which the knob serves at `/config` in place of the firmware's own, and one for the About page
as `web/about/index.html`, served at `/about`. A skin names its other
files from the root, as `/config/<file>`, and gets and changes the settings as
`os/main/settings.h` says. A
pack in `games/` with no `title` or no `game.wasm` is not
offered on the knob, and the knob's log says so.

The engine's name for a game is its pack's file name without `.pack`. The phones' page says the
same name when it connects (`web/table.js`), which is how a phone showing another game's page
knows to load the right one.

## Making one and getting it onto the knob

`tools/pack <name>` makes `build/packs/<name>.pack` from `games/<name>/`, or from `web/` for
`console`. A painting called `art.png` in that folder becomes the pack's `art`. A game's page
is built when it has a `web/package.json`. Loose pages are skipped.

The knob fetches a pack from an address, as it fetches its firmware: the settings page has the
address and a button. See [install a pack](../docs/game-sdk.md#install-a-pack).
On a development build only, `tools/push <name>` serves the pack from this computer
and asks the knob to fetch it over the home network. A pack that arrives for the
game that is running starts that game again, with the table as it was.

`tools/sim` runs the packs in `build/packs/` on this computer, with the knob's screen and the
phones' pages in a browser.
