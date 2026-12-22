# One look and feel

**This is settled. Build it as written.** The owner ruled on every part of it on 2026-12-15,
over four rounds of discussion, and the rulings are in `CLAUDE.md` under Decisions ("Every
page and every dial screen has one look and feel, from one kit"). Do not reopen, revise or
argue any of it: not React, not the shared copy of React and the kit, not what is shared and
what is a game's own, not the plain pages, not the order. Ask the owner only about something
this does not cover. Where a step turns out not to work as written, stop and tell the owner
what was found, and change nothing here without their word.

Steps 1 to 5 are built (2026-12-15, Knob OS 0.27.0, engine 0.15.0). The owner judged the
look the same day and approved it, at `/specimen.html` on a phone and `/specimen.html?big` on
a television, while no game is running. When a step is done, take it out of the order at the
end and describe the result where the kit lives.

What step 1 settled in the building, which the rest must keep to:

- The knob serves `/kit/*` from `console.pack` whatever game is running
  (`os/main/settings.cpp`, and `tools/sim.mjs`). `/kit/kit.js` and `/kit/kit.css` are each
  one line naming the built file under `/kit/assets/`, whose name changes when it does, so a
  phone keeps it for good and still gets a new kit when there is one.
- `/kit/kit.js` is one module with React and the kit in it. Its list of exports is
  `web/kit/index.js`, and that list is the contract.
- A page's `vite.config.js` is the shared `vite.page.js`, which leaves React and the kit out
  of the page and puts the kit's stylesheet in its head. The specimen's page is 5 KB built.
- A big screen is `<html class="big">`, which `Page` sets. On the specimen the address asks
  for it (`?big`).
- The components take the table from a React context, `Table`, in the shape `web/table.js`
  gives a page. The specimen provides the worst table (`web/kit/worst.js`), and `Page`
  the real one.
- "Where many people share a line" is `People`, and it is done in the stylesheet alone, with
  `:has()` and container queries (Safari 16, Chrome 105 and later). On an older browser the
  chips stay chips and are cut.
- A page is `const [state, act] = useTable(page, mocks)` inside `<Page state act title>`
  (`web/src/main.jsx` is the example). `state` is what `web/table.js` gives a page, and
  `act` what its `connect()` returns, with `act.tell()` for anything else said to the table.
  They are not called `table` and `knob` because the state has both names already. `Page`
  provides both to everything inside it as `Table`, and puts the go-ahead's bar at the top
  and the marshal's part and the maker's line at the foot.
- `?mock=<name>` shows one of a page's made-up states, in a built page as well, which is how
  each state is photographed. The console's are `web/src/mock.js`. `npm run dev` in a page's
  folder serves it with the kit's source (`vite.page.js`).
- `web/table.js` makes no part of a page (step 5): it keeps the connection, the seat's token,
  the selfies' fetching and `snap()`. No pack carries a copy of it.
- A name is at most 16 characters in the engine (`Table::longest_name`, counted by
  `words::letters`) and in every box a name is typed in.
- The big screen's lobby (the joining codes, where the knob tells them, and who is at the
  table) is the kit's `Lobby` (step 5), which the console's page and Yule's use.
  Since 2026-12-15 everyone at the table wanders about it as a portrait with their name
  under it, and a shout or a thought from a phone (the kit's `Shout`) is a bubble that goes
  with them (`web/kit/Lobby.jsx`, `css/lobby.css`). `under` is what goes under the codes.
- The three kinds of text are classes in the stylesheet (`person`, `said`, `choice`, `field`,
  `score`, `headline`, `instruction`, `note`). `Said` and `Field` wrap theirs. A choice is
  `Choice` (step 5), which a vote in Yule is, with a person in it.
- `kit.css` is a list of its parts, in `web/kit/css/`, a file for each.
- A game's page is `games/startswith/web/` (step 3): a `package.json`, a `vite.config.js` of
  two lines, `src/main.jsx`, its made-up states in `src/mock.js`, and `src/play.css`, where
  every rule begins with the game's own class (`.startswith`), which wraps all that the game
  draws. That is the rule step 8's check is to enforce. The only look that game has of its
  own is its letter.
- What step 3 added: `Context` (the round, whose go it is, your points), `Countdown` (with
  `Sound`, the button that lets a big screen tick), `Dispute` (what the table is deciding)
  and `Raise` (a small button that raises one, or says what happened in play), `Said` (who
  said what, and what became of it) and `Field` (a box with its question and a hint).
- `GetReady` is the notice before a game's time begins (2026-12-15, `CLAUDE.md`): `Page` puts
  it over every page, and the specimen has a button that shows it.
- `Countdown` takes its time from the table (`countdown`), which the knob posts each second
  (`engine/countdown.h`, 2026-12-15). A game's page gives it no time. `role()` in
  `web/table.js` puts the marshal's role into words once, for the kit's `Marshal` and for
  the pages not yet moved.
- What Round the Houses added (step 4, 2026-12-15): `Turn`, the headline for whose go it is
  or who the knob is on its way to, which Starts With…'s spin uses too, and the class
  `beside`, a line with a person at its left and what is chosen or said for them at its
  right. Its page is `games/describe/web/`, and its turn's time is the engine's countdown.
  The marshal's "Finish the game" there is a `Sure`, so it now asks twice.
- What the horse race and Ravenous Raptors added (step 4, 2026-12-15): nothing to the kit but
  the seconds before a time starts, which `Countdown` now shows large in every game. Their
  play is their own (`games/horserace/web/src/play.css`, the track and the two buttons;
  `games/raptors/web/src/main.jsx`, the pen, drawn on a canvas), and a horse carries its
  rider's face. After a race or a round both show the kit's `Leaderboard` and nothing of
  their own, where the horse race had its lanes in order of points and Raptors its pen with
  crowns. Their seconds to the off and Raptors' round are the engine's countdown.
- What Yule added (step 5, 2026-12-15): `Choice` and `Lobby`. Its page is `games/yule/web/`.
- What Round the Houses added (2026-12-16): the lobby's `Floor`, for some of the table or all
  of it, and `Portrait`, which a game may stand where it likes, for a big screen that shows
  the room watching a turn.
  Its play is the tree with a bauble for each seat, the snow, the part that folds away, its
  own taunts for a nudge, the confetti and the keepsake picture (`play.css`,
  `tree.css`). The meter went: who is waited for is people, as in every game. Its scores are
  the kit's `Leaderboard`, so the crown and the wooden spoon went from the page. Its module
  tells pages people by their seats, and its eight seconds to read a part are the engine's
  countdown. Noughts and crosses' page and Colossal Cave's moved onto the kit with it, because
  they were the last to use what `web/table.js` lost.
- A nudge is the kit's (owner, 2026-12-15, `web/kit/Nudge.jsx`): `Page` shows one that comes,
  with its noise, on every player's page. `Nudge` is the button, which the go-ahead's bar has
  beside "I'm ready" for each person not ready, and `Nudges` is a button for each of the
  others, which the console's page and Yule's lobby have. The kit has eight plain taunts and a
  game adds its own after them (`<Page taunts>`), as Yule does.
- A chip is never narrower than its face and four letters because it has that least width
  itself. In a row beside something that must stay whole, the other thing is `flex: none`.

## What was found (2026-12-15)

- There is no shared stylesheet. The console's page and five games' pages each carry their
  own reset, palette, card, button and row. Four build their own leaderboard rows.
- `web/table.js` styles its helpers with inline `cssText` so that they work on pages styled
  differently.
- Every page sets `overflow-wrap: anywhere` on `body`, and `person()` gives a name
  `min-width: 0` with the same wrap. In a flex row beside something that won't shrink, a
  name is squeezed to one letter a line. Starts With…'s marking showed it. The fix of
  2026-12-15 mended one row in one game.
- Only Yule's page is React. It has its own 919-line stylesheet and no faces.
- The horse race and Ravenous Raptors cap a big screen's type at 56 pixels, and Starts With…
  caps its width at `70rem`.
- There are three countdowns (Starts With…, Round the Houses, Yule's `Meter.jsx`) and two
  ways to dispute (Starts With…'s challenge and "the same as", Round the Houses' foul).
- On the dial each game declares its own palette and places text by coordinates: 42 `text()`
  calls in Starts With…, 32 in Round the Houses, 23 in the horse race. `knob::fit()` cuts
  text with no mark that it was cut, and nothing knows that a line near the top or bottom of
  a round screen is narrower.
- A name may be 32 characters, and nothing is laid out for that.

## The kit for phones and big screens

It lives in `web/kit/`: one stylesheet, `kit.css`, and React components that use it. Every
page is a small React app built by Vite, as Yule's is now. The repository becomes one npm
workspace (`web` and `games/*/web`), with one lockfile and one shared Vite configuration, so
`tools/pack` builds every page the same way.

React and the kit are the system's (owner, 2026-12-15). There is one copy of each on the
card, in the system's pack, and the knob serves it to every page. A game's page is built
without them and asks the knob for them, so a phone fetches them once for the evening. What
the kit offers a game's page is therefore a contract between two things that arrive
separately, as the engine's natives are for a game's module: it may grow, and nothing in it
changes meaning or goes.

### What is shared and what is the game's

The kit holds what exists with no game at all, and what happens the same way in every game:
joining, selfies, the marshal, options, the big screen's lobby, people, scores and
leaderboards, go-aheads, turns and hand-offs, disputes and countdowns. A game's page takes
those from the kit and never makes its own.

What a game shows while it is played is its own, with its own styles: the horse race's track,
the raptors' pen. Two games should not look alike in play. A game's own styles apply only
inside the part of its page that is its play, so they cannot change anything of the kit's.

Noughts and crosses is played on the knob alone and stays as it is.

`web/table.js` keeps the connection, the seat's token, the selfies' fetching and `snap()`. It
loses everything that makes elements. A hook, `useTable(page)`, gives a page the table and
the game's state, made from Yule's `src/api.js`, with its `?mock=<name>` for showing any
state with made-up data.

### Three kinds of text

A player should be able to tell at a glance who said a thing, what they said, and what the
game is saying.

- **A person** is a chip: face and name on one line. The name never wraps. If it doesn't fit
  it is cut with "…", and the chip is never narrower than the face and four letters. Where
  many people share a line, the chips become faces alone.
- **What a player put in** has one look, for an answer, a choice, a vote and a box to type in.
  A score is in the same family, in numerals of equal width so that columns line up.
- **The game's own words** are a headline, an instruction or a quiet note, and nothing else.

### Components

Each replaces something two or more pages do today.

| Component | Replaces |
| --- | --- |
| `Page` | Every page's shell: phone or big screen, the game's title, the maker's line |
| `Person`, `Face` | `person()` and `face()` in `table.js` |
| `Leaderboard` | `leaderboard()` in `table.js` and four pages' own rows |
| `GoAhead` | The bar `table.js` builds for go-aheads and "I'm ready" |
| `Marshal`, `MarshalPage` | The marshal's card at a page's foot, and their chip and the page it opens (`web/kit/marshal/`) |
| `Context` | Each game's own strip: the round, whose go it is, your score |
| `Countdown` | Three countdowns |
| `Turn` | "Pass the knob to …", "It's your go", who is waited for, who is away |
| `Dispute` | Challenges, "the same as", fouls, and the table's decision |
| `Said`, `Choice`, `Field` | Answers, votes, buttons to choose with, boxes to type in |
| `Sure` | A button that asks twice, as "Back a step" and the horse race's "End the cup" do |
| `Join` | Giving a name and taking a selfie, on the console's page and Yule's |

Nothing is added to the kit for one game.

### Big screens

The root type size is a share of the screen's width and height, whichever is smaller, with
no cap. Everything else is in `em`. No width is given in pixels. A big screen's page is laid
out as a number of lines to the screen's height, so it is the same picture at any size.

### Names

- At most 16 characters, checked by the engine (`longest_name`) and the pages' inputs.
- Cut with "…" in a chip, with the face or the coloured initials to tell people apart.
- On the dial, the name someone is passed the knob by tries the largest font, then two
  lines, then "…".

Jackbox and Kahoot both limit a name where it is typed. That is from memory and was not
checked.

## The system's pages

Settings, About, Help and the landing page each have a plain page in the firmware, which
stays, and a React page on the kit in `console.pack`, with React and the kit beside it
(owner, 2026-12-15). The two are under one contract: whatever one can do or show, the other
can. For settings that contract is `os/main/settings.h`, which both already read.

The knob serves the card's page. It serves the firmware's where the card hasn't that page,
or its page can't do what is needed, and at `?plain` always. A pack and a firmware of
different versions are no reason by themselves. The firmware fetches `console.pack` with its
own update, so the two arrive together.

A knob whose card can't be read is then still set up and recovered from the plain pages.
Nothing more is built for that before Christmas 2026.

## The kit for the dial

Small, because a game's dial screens are its own (owner, 2026-12-15). It is in
`games/sdk/knob.h` and the engine's own screens.

- What is truly the same between games: the hand-over (`engine/passing.h`), the leaderboard
  (`engine/scores.h`), who is waited for (`engine/marshal.h`), and the instruction for a
  twist and a tap or a swipe and a tap, drawn one way.
- The engine's way out of any game (`BACKLOG.md`), which replaces Starts With…'s menu.
- Two tools that carry no look, for a game to use in its own layout: `room_at(baseline)`,
  how wide a line may be at that height on the round screen, and a `fit()` that marks a cut
  with "…".

## How it is kept

- A specimen page in the console's pack shows every component from the live kit, at phone
  and big-screen sizes. It is where the owner judges the look, on a phone, an iPad and a
  television.
- A worst table: twelve seats, with names from one letter to sixteen, some with selfies.
  `tools/look` photographs each state of each game's page with it, from the pages' mocks, at
  a phone's width, at 1920 by 1080 and at 3840 by 2160. It fails if any text is narrower than
  its floor or runs outside its box.
- `tools/screens` draws the dial's screens with the same table.
- `tools/test` fails if a game's stylesheet has a rule that reaches outside its play.

## The order

Each step ends with something the owner can look at.

6. The dial's kit: the shared screens and the two tools, used where a game's text is
   crushed or cut today.
7. React pages for settings, About and Help in `console.pack`, under the plain pages'
   contract. The plain pages stay as they are.
8. The worst table in `tools/look`, and the check in `tools/test`. The worst table's mock
   data is `web/kit/worst.js`, so each step is looked at with it.

The Christmas 2026 knobs need all of it.
